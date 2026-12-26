#pragma once

#include <JuceHeader.h>
#include "DSP/SupernovaEngine.h"
#include "SysEx/SupernovaSysEx.h"
#include "Presets/TrancePresets.h"

#include <atomic>
#include <mutex>
#include <vector>

class SupernovaAudioProcessor : public juce::AudioProcessor
{
public:
    SupernovaAudioProcessor();
    ~SupernovaAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Supernova II Pro-X"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Thread-safe access to current patch and factory/user bank
    supernova::ProgramPatch getPatchCopy() const;
    void applyPatchEdit(const std::function<void(supernova::ProgramPatch&)>& fn);
    void loadPresetIndex(int index);
    void storeCurrentPatchToSlot(int index, const std::string& newName = "");
    void toggleCompare();
    bool isCompareActive() const noexcept { return compareActive.load(); }

    const std::vector<supernova::ProgramPatch>& getPresetBank() const { return presetBank; }
    int getPresetCount() const { return static_cast<int>(presetBank.size()); }
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex.load(); }

    // Hardware SysEx import / export
    int importSysExFile(const juce::File& file, juce::String& statusOut);
    bool exportCurrentProgramSysEx(const juce::File& file);
    bool exportFullBankSysEx(const juce::File& file);

    // Master & Part performance state
    void setMasterVolume(float v);
    float getMasterVolume() const noexcept { return masterVolume.load(); }
    void setPartLevel(int part, float v);
    float getPartLevel(int part) const noexcept;
    void setPartMuted(int part, bool m);
    bool isPartMuted(int part) const noexcept;
    void setPartSolo(int part, bool s);
    bool isPartSolo(int part) const noexcept;
    int getActivePart() const noexcept { return activePart.load(); }
    void setActivePart(int p) noexcept { activePart.store(std::clamp(p, 0, 7)); }

    // Demo Trance Riff auditioner (triggered by front panel Demo Tracks)
    void setDemoPlaying(bool play) noexcept;
    bool isDemoPlaying() const noexcept { return demoPlaying.load(); }

    // Live UI telemetry
    int getActiveVoiceCount() const noexcept { return activeVoices.load(); }
    bool isOverloadLit() const noexcept { return activeVoices.load() >= 40; }

    // Virtual keyboard state for Standalone / DAW auditioning
    juce::MidiKeyboardState keyboardState;

    // Automation-exposed core DAW parameters
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void syncCoreApvtsFromPatch(const supernova::ProgramPatch& p);

    // Notifies editor when patch changes (e.g. DAW Program Change or incoming MIDI SysEx)
    std::atomic<uint64_t> patchRevision { 1 };

private:
    void syncPatchFromCoreApvts(supernova::ProgramPatch& p);
    void advanceDemoSequencer(int numSamples, double bpm);

    mutable std::mutex patchMutex;
    supernova::SupernovaEngine engine;
    supernova::ProgramPatch activePatch;
    supernova::ProgramPatch compareBackupPatch;
    std::atomic<bool> compareActive { false };
    std::vector<supernova::ProgramPatch> presetBank;
    std::atomic<int> currentPresetIndex { 0 };

    std::atomic<float> masterVolume { 0.88f };
    std::atomic<int> activePart { 0 };
    std::array<std::atomic<float>, 8> partLevels;
    std::array<std::atomic<bool>, 8> partMutes;
    std::array<std::atomic<bool>, 8> partSolos;
    std::atomic<int> activeVoices { 0 };

    // Built-in Classic Trance Demo Riff sequencer
    std::atomic<bool> demoPlaying { false };
    double currentSampleRate = 44100.0;
    double demoSampleCounter = 0.0;
    int demoStep = 0;
    int demoLastNote = -1;

    // Track last APVTS values to detect DAW automation writes
    float lastApvtsCutoff = -1.0f;
    float lastApvtsReso = -1.0f;
    float lastApvtsOverdrive = -1.0f;
    float lastApvtsEnvAmt = -1.0f;
    float lastApvtsDelay = -1.0f;
    float lastApvtsReverb = -1.0f;
    float lastApvtsChorus = -1.0f;
    float lastApvtsDist = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SupernovaAudioProcessor)
};
