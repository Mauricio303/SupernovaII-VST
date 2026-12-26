#include "PluginProcessor.h"
#include "PluginEditor.h"

SupernovaAudioProcessor::SupernovaAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (int i = 0; i < 8; ++i)
    {
        partLevels[i].store(1.0f);
        partMutes[i].store(false);
        partSolos[i].store(false);
    }

    presetBank = supernova::TrancePresets::createFactoryBank();
    if (!presetBank.empty())
    {
        activePatch = presetBank[0];
        engine.setPatch(activePatch);
        syncCoreApvtsFromPatch(activePatch);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SupernovaAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterFloat>("cutoff",    "Filter Cutoff",    0.0f, 127.0f, 86.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("resonance", "Filter Resonance", 0.0f, 127.0f, 34.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("overdrive", "Filter Overdrive", 0.0f, 127.0f, 22.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("filterEnv", "Filter Env2 Depth",0.0f, 127.0f, 102.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("delayLvl",  "Delay Level",      0.0f, 127.0f, 58.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("reverbLvl", "Reverb Level",     0.0f, 127.0f, 52.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("chorusLvl", "Chorus Level",     0.0f, 127.0f, 62.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("distLvl",   "Distortion Level", 0.0f, 127.0f, 12.0f));
    return { params.begin(), params.end() };
}

void SupernovaAudioProcessor::syncCoreApvtsFromPatch(const supernova::ProgramPatch& p)
{
    auto setParam = [&](const char* id, float val, float& cache)
    {
        if (auto* param = apvts.getParameter(id))
        {
            const float norm = param->convertTo0to1(val);
            param->setValueNotifyingHost(norm);
        }
        cache = val;
    };
    setParam("cutoff",    static_cast<float>(p.filter.cutoff),      lastApvtsCutoff);
    setParam("resonance", static_cast<float>(p.filter.resonance),   lastApvtsReso);
    setParam("overdrive", static_cast<float>(p.filter.overdrive),   lastApvtsOverdrive);
    setParam("filterEnv", static_cast<float>(p.filter.modFreq[2]),  lastApvtsEnvAmt);
    setParam("delayLvl",  static_cast<float>(p.fx.delayLevel),      lastApvtsDelay);
    setParam("reverbLvl", static_cast<float>(p.fx.reverbLevel),     lastApvtsReverb);
    setParam("chorusLvl", static_cast<float>(p.fx.chorusLevel),     lastApvtsChorus);
    setParam("distLvl",   static_cast<float>(p.fx.distLevel),       lastApvtsDist);
}

void SupernovaAudioProcessor::syncPatchFromCoreApvts(supernova::ProgramPatch& p)
{
    bool changed = false;
    auto checkParam = [&](const char* id, uint8_t& dest, float& cache)
    {
        const float v = apvts.getRawParameterValue(id)->load();
        if (std::abs(v - cache) > 0.5f)
        {
            cache = v;
            dest = static_cast<uint8_t>(std::clamp(static_cast<int>(std::round(v)), 0, 127));
            changed = true;
        }
    };
    checkParam("cutoff",    p.filter.cutoff,     lastApvtsCutoff);
    checkParam("resonance", p.filter.resonance,  lastApvtsReso);
    checkParam("overdrive", p.filter.overdrive,  lastApvtsOverdrive);
    checkParam("filterEnv", p.filter.modFreq[2], lastApvtsEnvAmt);
    checkParam("delayLvl",  p.fx.delayLevel,     lastApvtsDelay);
    checkParam("reverbLvl", p.fx.reverbLevel,    lastApvtsReverb);
    checkParam("chorusLvl", p.fx.chorusLevel,    lastApvtsChorus);
    checkParam("distLvl",   p.fx.distLevel,      lastApvtsDist);
    if (changed)
        patchRevision.fetch_add(1);
}

void SupernovaAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;
    std::lock_guard<std::mutex> lock(patchMutex);
    engine.prepare(sampleRate);
    engine.setPatch(activePatch);
    engine.setMasterVolume(masterVolume.load());
}

void SupernovaAudioProcessor::releaseResources()
{
    std::lock_guard<std::mutex> lock(patchMutex);
    engine.resetAllNotes();
}

bool SupernovaAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SupernovaAudioProcessor::advanceDemoSequencer(int numSamples, double bpm)
{
    if (!demoPlaying.load())
    {
        if (demoLastNote >= 0)
        {
            engine.noteOff(demoLastNote);
            demoLastNote = -1;
        }
        return;
    }

    // Iconic 1999-2002 Euphoric Trance 16th-note melodic hook in A minor!
    static constexpr int notes[32] = {
        57, 64, 69, 72, 71, 69, 64, 67,
        65, 69, 72, 76, 74, 72, 69, 64,
        55, 62, 67, 71, 69, 67, 62, 64,
        57, 64, 69, 76, 74, 72, 71, 69
    };

    const double stepSamples = (60.0 / std::clamp(bpm, 60.0, 200.0)) * 0.25 * currentSampleRate;
    demoSampleCounter += static_cast<double>(numSamples);
    if (demoSampleCounter >= stepSamples)
    {
        demoSampleCounter -= stepSamples;
        if (demoLastNote >= 0)
            engine.noteOff(demoLastNote);

        const int n = notes[demoStep & 31];
        const int vel = ((demoStep & 3) == 0) ? 118 : 96;
        engine.noteOn(n, vel);
        demoLastNote = n;
        demoStep = (demoStep + 1) & 31;
    }
}

void SupernovaAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numOutCh   = buffer.getNumChannels();
    if (numSamples <= 0 || numOutCh <= 0)
        return;

    // Merge virtual keyboard events
    keyboardState.processNextMidiBuffer(midiMessages, 0, numSamples, true);

    double bpm = 138.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
                if (*hostBpm > 20.0) bpm = *hostBpm;
        }
    }

    std::lock_guard<std::mutex> lock(patchMutex);
    syncPatchFromCoreApvts(activePatch);
    engine.setPatch(activePatch);
    engine.setMasterVolume(masterVolume.load());

    const int ap = activePart.load();
    bool anySolo = false;
    for (int i = 0; i < 8; ++i)
        if (partSolos[i].load()) anySolo = true;
    const bool muted = partMutes[ap].load() || (anySolo && !partSolos[ap].load());
    engine.setPartMuted(muted);
    engine.setPartLevel(partLevels[ap].load());

    // Process incoming MIDI & live Hardware SysEx messages!
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            engine.noteOn(msg.getNoteNumber(), static_cast<int>(msg.getVelocity()));
        }
        else if (msg.isNoteOff())
        {
            engine.noteOff(msg.getNoteNumber());
        }
        else if (msg.isPitchWheel())
        {
            const float norm = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
            engine.setPitchBend(norm * 2.0f);
        }
        else if (msg.isController())
        {
            const int cc = msg.getControllerNumber();
            const int val = msg.getControllerValue();
            if (cc == 1)        engine.setModWheel(static_cast<float>(val) / 127.0f);
            else if (cc == 64)  engine.setSustainPedal(val >= 64);
            else if (cc == 74 || cc == 105) { activePatch.filter.cutoff = static_cast<uint8_t>(val); patchRevision.fetch_add(1); }
            else if (cc == 71 || cc == 106) { activePatch.filter.resonance = static_cast<uint8_t>(val); patchRevision.fetch_add(1); }
            else if (cc == 104) { activePatch.filter.overdrive = static_cast<uint8_t>(val); patchRevision.fetch_add(1); }
            else if (cc == 120 || cc == 123) engine.resetAllNotes();
        }
        else if (msg.isChannelPressure())
        {
            engine.setAftertouch(static_cast<float>(msg.getChannelPressureValue()) / 127.0f);
        }
        else if (msg.isProgramChange())
        {
            const int prog = msg.getProgramChangeNumber();
            if (prog >= 0 && prog < static_cast<int>(presetBank.size()))
            {
                currentPresetIndex.store(prog);
                activePatch = presetBank[static_cast<size_t>(prog)];
                engine.setPatch(activePatch);
                patchRevision.fetch_add(1);
            }
        }
        else if (msg.isSysEx())
        {
            // Live MIDI SysEx dump reception from real Novation Supernova II hardware!
            std::vector<uint8_t> raw;
            raw.reserve(static_cast<size_t>(msg.getRawDataSize()));
            raw.assign(msg.getRawData(), msg.getRawData() + msg.getRawDataSize());
            auto imported = supernova::SupernovaSysEx::importFromBytes(raw.data(), raw.size());
            if (!imported.empty())
            {
                activePatch = imported.front();
                engine.setPatch(activePatch);
                patchRevision.fetch_add(1);
            }
        }
    }

    advanceDemoSequencer(numSamples, bpm);

    // Optional external audio input for AudioIn1/AudioIn2 / Vocoder
    const float* inL = (getTotalNumInputChannels() > 0) ? buffer.getReadPointer(0) : nullptr;
    const float* inR = (getTotalNumInputChannels() > 1) ? buffer.getReadPointer(1) : inL;

    std::vector<float> tmpL(static_cast<size_t>(numSamples), 0.0f);
    std::vector<float> tmpR(static_cast<size_t>(numSamples), 0.0f);
    engine.processBlock(tmpL.data(), tmpR.data(), numSamples, bpm, inL, inR);

    if (numOutCh >= 2)
    {
        std::copy(tmpL.begin(), tmpL.end(), buffer.getWritePointer(0));
        std::copy(tmpR.begin(), tmpR.end(), buffer.getWritePointer(1));
        for (int ch = 2; ch < numOutCh; ++ch)
            buffer.clear(ch, 0, numSamples);
    }
    else
    {
        auto* dst = buffer.getWritePointer(0);
        for (int i = 0; i < numSamples; ++i)
            dst[i] = 0.5f * (tmpL[static_cast<size_t>(i)] + tmpR[static_cast<size_t>(i)]);
    }

    activeVoices.store(engine.getActiveVoiceCount());
}

supernova::ProgramPatch SupernovaAudioProcessor::getPatchCopy() const
{
    std::lock_guard<std::mutex> lock(patchMutex);
    return activePatch;
}

void SupernovaAudioProcessor::applyPatchEdit(const std::function<void(supernova::ProgramPatch&)>& fn)
{
    std::lock_guard<std::mutex> lock(patchMutex);
    fn(activePatch);
    engine.setPatch(activePatch);
    syncCoreApvtsFromPatch(activePatch);
    patchRevision.fetch_add(1);
}

void SupernovaAudioProcessor::loadPresetIndex(int index)
{
    std::lock_guard<std::mutex> lock(patchMutex);
    if (presetBank.empty()) return;
    const int safeIdx = ((index % static_cast<int>(presetBank.size())) + static_cast<int>(presetBank.size())) % static_cast<int>(presetBank.size());
    currentPresetIndex.store(safeIdx);
    activePatch = presetBank[static_cast<size_t>(safeIdx)];
    compareActive.store(false);
    engine.setPatch(activePatch);
    syncCoreApvtsFromPatch(activePatch);
    patchRevision.fetch_add(1);
}

void SupernovaAudioProcessor::storeCurrentPatchToSlot(int index, const std::string& newName)
{
    std::lock_guard<std::mutex> lock(patchMutex);
    if (!newName.empty())
        activePatch.name = newName.substr(0, 16);
    if (index >= 0 && index < static_cast<int>(presetBank.size()))
        presetBank[static_cast<size_t>(index)] = activePatch;
    else
    {
        presetBank.push_back(activePatch);
        currentPresetIndex.store(static_cast<int>(presetBank.size()) - 1);
    }
    patchRevision.fetch_add(1);
}

void SupernovaAudioProcessor::toggleCompare()
{
    std::lock_guard<std::mutex> lock(patchMutex);
    const int idx = currentPresetIndex.load();
    if (idx < 0 || idx >= static_cast<int>(presetBank.size())) return;

    if (!compareActive.load())
    {
        compareBackupPatch = activePatch;
        activePatch = presetBank[static_cast<size_t>(idx)];
        compareActive.store(true);
    }
    else
    {
        activePatch = compareBackupPatch;
        compareActive.store(false);
    }
    engine.setPatch(activePatch);
    syncCoreApvtsFromPatch(activePatch);
    patchRevision.fetch_add(1);
}

int SupernovaAudioProcessor::importSysExFile(const juce::File& file, juce::String& statusOut)
{
    juce::MemoryBlock mb;
    if (!file.loadFileAsData(mb) || mb.getSize() == 0)
    {
        statusOut = "Read Error";
        return 0;
    }

    auto imported = supernova::SupernovaSysEx::importFromBytes(
        static_cast<const uint8_t*>(mb.getData()), mb.getSize());

    if (imported.empty())
    {
        statusOut = "No SN2 SysEx Found";
        return 0;
    }

    std::lock_guard<std::mutex> lock(patchMutex);
    const int firstNewIdx = static_cast<int>(presetBank.size());
    for (auto& p : imported)
        presetBank.push_back(std::move(p));

    currentPresetIndex.store(firstNewIdx);
    activePatch = presetBank[static_cast<size_t>(firstNewIdx)];
    engine.setPatch(activePatch);
    syncCoreApvtsFromPatch(activePatch);
    patchRevision.fetch_add(1);

    statusOut = "Loaded " + juce::String(static_cast<int>(imported.size())) + " SN2 Patch" + (imported.size() > 1 ? "es" : "");
    return static_cast<int>(imported.size());
}

bool SupernovaAudioProcessor::exportCurrentProgramSysEx(const juce::File& file)
{
    auto p = getPatchCopy();
    auto bytes = supernova::SupernovaSysEx::exportSingleProgram(p);
    return file.replaceWithData(bytes.data(), bytes.size());
}

bool SupernovaAudioProcessor::exportFullBankSysEx(const juce::File& file)
{
    std::vector<supernova::ProgramPatch> copy;
    {
        std::lock_guard<std::mutex> lock(patchMutex);
        copy = presetBank;
    }
    auto bytes = supernova::SupernovaSysEx::exportBank(copy);
    return file.replaceWithData(bytes.data(), bytes.size());
}

void SupernovaAudioProcessor::setMasterVolume(float v) { masterVolume.store(std::clamp(v, 0.0f, 1.5f)); }
void SupernovaAudioProcessor::setPartLevel(int part, float v) { partLevels[std::clamp(part, 0, 7)].store(std::clamp(v, 0.0f, 1.5f)); }
float SupernovaAudioProcessor::getPartLevel(int part) const noexcept { return partLevels[std::clamp(part, 0, 7)].load(); }
void SupernovaAudioProcessor::setPartMuted(int part, bool m) { partMutes[std::clamp(part, 0, 7)].store(m); }
bool SupernovaAudioProcessor::isPartMuted(int part) const noexcept { return partMutes[std::clamp(part, 0, 7)].load(); }
void SupernovaAudioProcessor::setPartSolo(int part, bool s) { partSolos[std::clamp(part, 0, 7)].store(s); }
bool SupernovaAudioProcessor::isPartSolo(int part) const noexcept { return partSolos[std::clamp(part, 0, 7)].load(); }
void SupernovaAudioProcessor::setDemoPlaying(bool play) noexcept { demoPlaying.store(play); }

int SupernovaAudioProcessor::getNumPrograms() { return static_cast<int>(presetBank.size()); }
int SupernovaAudioProcessor::getCurrentProgram() { return currentPresetIndex.load(); }
void SupernovaAudioProcessor::setCurrentProgram(int index) { loadPresetIndex(index); }

const juce::String SupernovaAudioProcessor::getProgramName(int index)
{
    std::lock_guard<std::mutex> lock(patchMutex);
    if (index >= 0 && index < static_cast<int>(presetBank.size()))
        return presetBank[static_cast<size_t>(index)].name;
    return {};
}

void SupernovaAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    std::lock_guard<std::mutex> lock(patchMutex);
    if (index >= 0 && index < static_cast<int>(presetBank.size()))
        presetBank[static_cast<size_t>(index)].name = newName.substring(0, 16).toStdString();
}

void SupernovaAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Serialize state as genuine hardware Supernova II SysEx + metadata XML!
    auto p = getPatchCopy();
    auto syx = supernova::SupernovaSysEx::exportSingleProgram(p);
    juce::ValueTree state("SupernovaIIState");
    state.setProperty("presetIndex", currentPresetIndex.load(), nullptr);
    state.setProperty("masterVolume", masterVolume.load(), nullptr);
    state.setProperty("sysexBase64", juce::Base64::toBase64(syx.data(), syx.size()), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void SupernovaAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml(*xml);
        if (state.isValid())
        {
            masterVolume.store(static_cast<float>(state.getProperty("masterVolume", 0.88f)));
            currentPresetIndex.store(static_cast<int>(state.getProperty("presetIndex", 0)));
            const juce::String b64 = state.getProperty("sysexBase64", "");
            if (b64.isNotEmpty())
            {
                juce::MemoryOutputStream mos;
                if (juce::Base64::convertFromBase64(mos, b64))
                {
                    auto imported = supernova::SupernovaSysEx::importFromBytes(
                        static_cast<const uint8_t*>(mos.getData()), mos.getDataSize());
                    if (!imported.empty())
                    {
                        std::lock_guard<std::mutex> lock(patchMutex);
                        activePatch = imported.front();
                        engine.setPatch(activePatch);
                        syncCoreApvtsFromPatch(activePatch);
                        patchRevision.fetch_add(1);
                    }
                }
            }
        }
    }
}

juce::AudioProcessorEditor* SupernovaAudioProcessor::createEditor()
{
    return new SupernovaAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SupernovaAudioProcessor();
}
