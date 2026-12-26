#pragma once

#include "SupernovaParams.h"
#include "SupernovaOsc.h"
#include "SupernovaFilter.h"
#include "SupernovaEnvelopes.h"
#include "SupernovaLFO.h"
#include "SupernovaEffects.h"
#include "SupernovaArp.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace supernova
{

// Single Polyphonic Voice of the Novation Supernova II Pro-X (up to 48 voices!)
class SupernovaVoice
{
public:
    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(sampleRate);
        for (auto& o : oscs) o.prepare(sampleRate);
        noise.prepare(sampleRate);
        filter.prepare(sampleRate);
        env1.prepare(sampleRate);
        env2.prepare(sampleRate);
        env3.prepare(sampleRate);
        lfo1.prepare(sampleRate);
        lfo2.prepare(sampleRate);
        reset();
    }

    void reset() noexcept
    {
        active = false;
        held = false;
        note = 60;
        velocity = 1.0f;
        age = 0;
        unisonDetuneSemis = 0.0f;
        unisonPanL = 0.7071f;
        unisonPanR = 0.7071f;
        currentPitchNote = 60.0f;
        targetPitchNote = 60.0f;
        env1.reset();
        env2.reset();
        env3.reset();
        filter.reset();
    }

    void startNote(int midiNote,
                   float vel01,
                   const ProgramPatch& patch,
                   float detuneSemis,
                   float pan01,
                   uint64_t voiceAge,
                   bool legato,
                   float prevNote) noexcept
    {
        active = true;
        held = true;
        note = midiNote;
        velocity = vel01;
        age = voiceAge;
        unisonDetuneSemis = detuneSemis;

        // Constant-power pan for wide supersaw unison spread
        const float angle = std::clamp(pan01, 0.0f, 1.0f) * 1.5707963f;
        unisonPanL = std::cos(angle);
        unisonPanR = std::sin(angle);

        targetPitchNote = static_cast<float>(midiNote);
        if (patch.voice.portamentoTime > 0 && (legato || patch.voice.glideType == 0))
            currentPitchNote = prevNote;
        else
            currentPitchNote = targetPitchNote;

        // Small per-voice organic VCO drift offset
        driftPhase += 0.37f;
        voiceDriftCents = std::sin(driftPhase * 12.9898f) * unipolarToFloat(patch.voice.vcoDrift) * 0.12f;

        if (!legato)
        {
            const float startPh = (patch.voice.oscStartPhase == 0)
                                      ? std::fmod(static_cast<float>(voiceAge) * 0.6180339f + detuneSemis * 2.13f, 1.0f)
                                      : (static_cast<float>(patch.voice.oscStartPhase) / 127.0f);
            for (int i = 0; i < 3; ++i)
                oscs[i].reset(std::fmod(startPh + 0.31f * static_cast<float>(i), 1.0f));
            filter.reset();
        }

        const bool singleEnv1 = (patch.voice.envsTriggering >= 4);
        const bool singleEnv2 = ((patch.voice.envsTriggering & 2) != 0);
        const bool singleEnv3 = ((patch.voice.envsTriggering & 1) != 0);

        env1.noteOn(patch.env1, vel01, midiNote, legato && singleEnv1);
        env2.noteOn(patch.env2, vel01, midiNote, legato && singleEnv2);
        env3.noteOn(patch.env3, vel01, midiNote, legato && singleEnv3);

        lfo1.reset(patch.lfo1.trigger != 0);
        lfo2.reset(patch.lfo2.trigger != 0);
    }

    void stopNote() noexcept
    {
        held = false;
        env1.noteOff();
        env2.noteOff();
        env3.noteOff();
    }

    inline bool isActive() const noexcept { return active && env1.isActive(); }
    inline bool isHeld() const noexcept { return held; }
    inline int  getNote() const noexcept { return note; }
    inline uint64_t getAge() const noexcept { return age; }

    inline void renderSample(float& sumL, float& sumR,
                             const ProgramPatch& patch,
                             double bpm,
                             float pitchBendSemis,
                             float modWheel,
                             float aftertouch,
                             float extInL,
                             float extInR) noexcept
    {
        if (!active) return;

        // 1. Envelopes
        const float e1 = env1.process(patch.env1);
        if (!env1.isActive())
        {
            active = false;
            return;
        }
        const float e2 = env2.process(patch.env2);
        const float e3 = env3.process(patch.env3);

        // 2. LFOs
        const float l1 = lfo1.process(patch.lfo1, bpm, e3, modWheel);
        const float l2 = lfo2.process(patch.lfo2, bpm, e3, modWheel);

        // Modulation source array: [Lfo1, Lfo2, Env2, Env3, Wheel]
        const float srcs[5] = { l1, l2, e2, e3, modWheel };

        auto evalMod = [&](const std::array<uint8_t, 5>& depths) -> float
        {
            float m = 0.0f;
            for (int i = 0; i < 5; ++i)
                if (depths[i] != 64)
                    m += bipolarToFloat(depths[i]) * srcs[i];
            return m;
        };

        // 3. Portamento glide
        if (patch.voice.portamentoTime > 0 && std::abs(targetPitchNote - currentPitchNote) > 0.0001f)
        {
            const float glideSec = 0.004f * std::pow(450.0f, unipolarToFloat(patch.voice.portamentoTime));
            const float coeff = 1.0f - std::exp(-3.5f / (glideSec * sr));
            currentPitchNote += coeff * (targetPitchNote - currentPitchNote);
        }
        else
        {
            currentPitchNote = targetPitchNote;
        }

        const float baseNote = currentPitchNote + unisonDetuneSemis + voiceDriftCents;

        // 4. Noise first (can serve as FM Noise source!)
        const float noiseHardness = std::clamp(unipolarToFloat(patch.noise.soften) + evalMod(patch.noise.modHardness) * 0.5f, 0.0f, 1.0f);
        const float noiseVal = noise.process(noiseHardness);

        // 5. Render 3 Oscillators (Osc 3 computed first so it can FM / Ring-Mod Osc 1 & 2!)
        float oscOut[3] = {0.0f, 0.0f, 0.0f};
        static constexpr int order[3] = {2, 1, 0};

        for (int idx : order)
        {
            const auto& op = patch.oscs[idx];
            const float octSemis  = (static_cast<float>(op.octave) - 2.0f) * 12.0f;
            const float semiShift = static_cast<float>(op.semitone) - 12.0f;
            const float fineSemis = bipolarToFloat(op.fineTune) * 0.64f; // +-64 cents
            const float bendSemis = pitchBendSemis * ((static_cast<float>(op.bendRange) - 12.0f) / 2.0f);
            const float pitchMod  = evalMod(op.modPitch) * 24.0f
                                  + bipolarToFloat(op.whLfo1Pitch) * modWheel * l1 * 2.0f
                                  + bipolarToFloat(op.atLfo1Pitch) * aftertouch * l1 * 2.0f;

            const float finalNote = std::clamp(baseNote + octSemis + semiShift + fineSemis + bendSemis + pitchMod, -12.0f, 136.0f);
            const float freqHz = 440.0f * std::pow(2.0f, (finalNote - 69.0f) / 12.0f);

            const float pw01 = std::clamp(unipolarToFloat(op.pulseWidth) + evalMod(op.modWidth) * 0.45f, 0.04f, 0.96f);
            const float sync01 = std::clamp(unipolarToFloat(op.sync) + evalMod(op.modSync) * 0.9f, 0.0f, 1.0f);
            const float soften01 = std::clamp(unipolarToFloat(op.soften) + evalMod(op.modHardness) * 0.8f, 0.0f, 1.0f);

            // Audio-rate FM from Osc 3 or Noise when FM buttons are engaged!
            float fmIn = 0.0f;
            if (idx == 0 && patch.fm1x3)
                fmIn += oscOut[2] * unipolarToFloat(patch.ring1x3.mixLevel) * 1.4f;
            if (idx == 1 && patch.fm2x3)
                fmIn += oscOut[2] * unipolarToFloat(patch.ring2x3.mixLevel) * 1.4f;
            if (patch.fmNoise)
                fmIn += noiseVal * unipolarToFloat(patch.noise.mixLevel) * 1.1f;

            const float extSig = (op.type == static_cast<uint8_t>(OscType::AudioIn2)) ? extInR : extInL;
            oscOut[idx] = oscs[idx].process(static_cast<OscType>(op.type), freqHz, pw01, sync01, soften01, fmIn, extSig);
        }

        // 6. Oscillator Mixer (Osc1 + Osc2 + Osc3 + Ring1x3 + Ring2x3 + Noise)
        float mix = 0.0f;
        for (int i = 0; i < 3; ++i)
        {
            const float lvl = std::clamp(unipolarToFloat(patch.oscs[i].mixLevel) + evalMod(patch.oscs[i].modMix), 0.0f, 1.25f);
            mix += oscOut[i] * lvl;
        }
        if (!patch.fm1x3)
        {
            const float r13Lvl = std::clamp(unipolarToFloat(patch.ring1x3.mixLevel) + evalMod(patch.ring1x3.modMix), 0.0f, 1.25f);
            mix += (oscOut[0] * oscOut[2]) * r13Lvl;
        }
        if (!patch.fm2x3)
        {
            const float r23Lvl = std::clamp(unipolarToFloat(patch.ring2x3.mixLevel) + evalMod(patch.ring2x3.modMix), 0.0f, 1.25f);
            mix += (oscOut[1] * oscOut[2]) * r23Lvl;
        }
        if (!patch.fmNoise)
        {
            const float nLvl = std::clamp(unipolarToFloat(patch.noise.mixLevel) + evalMod(patch.noise.modMix), 0.0f, 1.25f);
            mix += noiseVal * nLvl;
        }

        mix *= 0.34f; // Headroom scaling before filter overdrive

        // 7. Filter (Cutoff + Keytrack + Mod Matrix + Resonance + Overdrive + Q-Norm)
        const float keyTrackSemis = bipolarToFloat(patch.filter.tracking) * (baseNote - 60.0f);
        const float cutModOctaves = evalMod(patch.filter.modFreq) * 6.5f + bipolarToFloat(patch.filter.atFreq) * aftertouch * 3.0f;
        // Cutoff 0..127 maps exponentially from 24 Hz to 19.5 kHz
        const float baseCutHz = 24.0f * std::pow(820.0f, unipolarToFloat(patch.filter.cutoff));
        const float cutoffHz  = std::clamp(baseCutHz * std::pow(2.0f, cutModOctaves + keyTrackSemis / 12.0f), 22.0f, sr * 0.44f);

        const float reso01 = std::clamp(unipolarToFloat(patch.filter.resonance) + evalMod(patch.filter.modRes) * 0.85f
                                        + bipolarToFloat(patch.filter.atRes) * aftertouch * 0.5f, 0.0f, 0.99f);

        float filtered = mix;
        if (!patch.filter.bypassOscs)
        {
            filtered = filter.process(
                mix,
                cutoffHz,
                reso01,
                unipolarToFloat(patch.filter.overdrive),
                unipolarToFloat(patch.filter.qNorm),
                static_cast<FilterType>(patch.filter.type % 12),
                static_cast<FilterSlope>(patch.filter.slope % 3),
                unipolarToFloat(patch.filter.specialWidth)
            );
        }

        // 8. Amp Envelope (Env1) + Program Level
        const float amp = e1 * unipolarToFloat(patch.voice.progLevel);
        const float out = filtered * amp;

        sumL += out * unisonPanL;
        sumR += out * unisonPanR;
    }

private:
    float sr = 44100.0f;
    bool active = false;
    bool held = false;
    int  note = 60;
    float velocity = 1.0f;
    uint64_t age = 0;

    float unisonDetuneSemis = 0.0f;
    float unisonPanL = 0.7071f;
    float unisonPanR = 0.7071f;
    float currentPitchNote = 60.0f;
    float targetPitchNote = 60.0f;
    float driftPhase = 0.1f;
    float voiceDriftCents = 0.0f;

    std::array<SupernovaOsc, 3> oscs;
    SupernovaNoise noise;
    SupernovaFilter filter;
    SupernovaEnvelope env1, env2, env3;
    SupernovaLFO lfo1, lfo2;
};

// Complete 48-Voice PRO-X Synthesis Engine (supports Program mode + 8-Part Performance state)
class SupernovaEngine
{
public:
    static constexpr int MaxVoices = 48;

    void prepare(double sampleRate)
    {
        sr = sampleRate;
        for (auto& v : voices) v.prepare(sampleRate);
        effects.prepare(sampleRate);
        arp.prepare(sampleRate);
        arpEvents.reserve(16);
    }

    void resetAllNotes()
    {
        for (auto& v : voices) v.reset();
        effects.reset();
        arp.reset();
        sustainPedal = false;
        sustainedNotes.clear();
        activeNoteCount = 0;
    }

    void setPatch(const ProgramPatch& newPatch)
    {
        patch = newPatch;
    }

    ProgramPatch& getPatch() noexcept { return patch; }
    const ProgramPatch& getPatch() const noexcept { return patch; }

    void setMasterVolume(float vol01) noexcept { masterVolume = std::clamp(vol01, 0.0f, 1.5f); }
    float getMasterVolume() const noexcept { return masterVolume; }

    void setPitchBend(float semis) noexcept { pitchBendSemis = semis; }
    void setModWheel(float mw01) noexcept { modWheel = std::clamp(mw01, 0.0f, 1.0f); }
    void setAftertouch(float at01) noexcept { aftertouch = std::clamp(at01, 0.0f, 1.0f); }

    void setSustainPedal(bool down)
    {
        sustainPedal = down;
        if (!down)
        {
            for (int n : sustainedNotes)
                triggerNoteOffDirect(n);
            sustainedNotes.clear();
        }
    }

    void noteOn(int midiNote, int velocity)
    {
        if (velocity <= 0)
        {
            noteOff(midiNote);
            return;
        }
        if (patch.arp.enabled)
            arp.noteOn(midiNote, velocity, patch.arp);
        else
            triggerNoteOnDirect(midiNote, velocity);
    }

    void noteOff(int midiNote)
    {
        if (patch.arp.enabled)
        {
            arp.noteOff(midiNote, patch.arp);
            return;
        }
        if (sustainPedal)
        {
            sustainedNotes.push_back(midiNote);
            return;
        }
        triggerNoteOffDirect(midiNote);
    }

    int getActiveVoiceCount() const noexcept
    {
        int c = 0;
        for (const auto& v : voices)
            if (v.isActive()) ++c;
        return c;
    }

    void processBlock(float* outL, float* outR, int numSamples, double bpm = 138.0,
                      const float* extInL = nullptr, const float* extInR = nullptr)
    {
        const float partGain = partMuted ? 0.0f : partLevel;

        for (int s = 0; s < numSamples; ++s)
        {
            // Advance Arpeggiator
            if (patch.arp.enabled)
            {
                arpEvents.clear();
                arp.advanceSample(patch.arp, bpm, arpEvents);
                for (const auto& ev : arpEvents)
                {
                    if (ev.isNoteOn)
                        triggerNoteOnDirect(ev.note, ev.velocity);
                    else
                        triggerNoteOffDirect(ev.note);
                }
            }

            const float inL = extInL ? extInL[s] : 0.0f;
            const float inR = extInR ? extInR[s] : 0.0f;

            float sumL = 0.0f, sumR = 0.0f;
            for (auto& v : voices)
            {
                if (v.isActive())
                    v.renderSample(sumL, sumR, patch, bpm, pitchBendSemis, modWheel, aftertouch, inL, inR);
            }

            // 7 simultaneous Supernova II FX
            effects.processSample(sumL, sumR, patch.fx, patch.vocoder, bpm, modWheel);

            // Soft master output limiter & master volume
            const float gain = masterVolume * partGain;
            outL[s] = std::tanh(sumL * gain * 0.85f) * 1.12f;
            outR[s] = std::tanh(sumR * gain * 0.85f) * 1.12f;
        }
    }

    // Performance Part controls (front panel Part Edit)
    void setPartLevel(float lvl01) noexcept { partLevel = std::clamp(lvl01, 0.0f, 1.5f); }
    void setPartMuted(bool m) noexcept { partMuted = m; }

private:
    int getUnisonCount() const noexcept
    {
        if (patch.voice.unisonVoices == 0) return 1;
        if (patch.voice.unisonVoices == 1) return 2;
        return std::clamp<int>(patch.voice.unisonVoices, 2, 8);
    }

    SupernovaVoice* allocateVoice() noexcept
    {
        // 1. Free inactive voice
        for (auto& v : voices)
            if (!v.isActive()) return &v;

        // 2. Oldest released voice
        SupernovaVoice* oldestReleased = nullptr;
        for (auto& v : voices)
            if (!v.isHeld() && (!oldestReleased || v.getAge() < oldestReleased->getAge()))
                oldestReleased = &v;
        if (oldestReleased) return oldestReleased;

        // 3. Oldest active voice (voice stealing)
        SupernovaVoice* oldest = &voices[0];
        for (auto& v : voices)
            if (v.getAge() < oldest->getAge())
                oldest = &v;
        return oldest;
    }

    void triggerNoteOnDirect(int midiNote, int velocity)
    {
        const float vel01 = std::clamp(static_cast<float>(velocity) / 127.0f, 0.01f, 1.0f);
        const bool isMono = (patch.voice.polyphony == 0 || patch.voice.polyphony == 1);
        const int uCount = getUnisonCount();
        const float maxDetuneSemis = (unipolarToFloat(patch.voice.unisonDetune) * 0.55f); // up to +-55 cents supersaw!

        bool anyHeld = false;
        for (const auto& v : voices)
            if (v.isActive() && v.isHeld()) { anyHeld = true; break; }

        if (isMono)
        {
            // Release or re-use voices in Mono mode
            for (auto& v : voices)
                if (v.isActive()) v.stopNote();
        }

        const float prevNote = lastNote;
        lastNote = static_cast<float>(midiNote);
        const float uniScale = 1.0f / std::sqrt(static_cast<float>(uCount));
        (void)uniScale;

        for (int u = 0; u < uCount; ++u)
        {
            auto* v = allocateVoice();
            float detune = 0.0f;
            float pan01 = 0.5f;
            if (uCount > 1)
            {
                const float norm = (static_cast<float>(u) / static_cast<float>(uCount - 1)) * 2.0f - 1.0f; // -1..+1
                // Slightly non-linear trance supersaw detune spread
                detune = norm * maxDetuneSemis * (0.7f + 0.3f * std::abs(norm));
                pan01  = 0.5f + norm * 0.42f; // Wide lush stereo image!
            }
            v->startNote(midiNote, vel01, patch, detune, pan01, ++voiceAgeCounter, isMono && anyHeld, prevNote);
        }
    }

    void triggerNoteOffDirect(int midiNote)
    {
        for (auto& v : voices)
            if (v.isActive() && v.isHeld() && v.getNote() == midiNote)
                v.stopNote();
    }

    double sr = 44100.0;
    ProgramPatch patch;
    std::array<SupernovaVoice, MaxVoices> voices;
    SupernovaEffects effects;
    SupernovaArpeggiator arp;
    std::vector<SupernovaArpeggiator::Event> arpEvents;

    float masterVolume = 0.88f;
    float partLevel = 1.0f;
    bool  partMuted = false;
    float pitchBendSemis = 0.0f;
    float modWheel = 0.0f;
    float aftertouch = 0.0f;
    float lastNote = 60.0f;
    uint64_t voiceAgeCounter = 0;
    bool sustainPedal = false;
    std::vector<int> sustainedNotes;
    int activeNoteCount = 0;
};

} // namespace supernova
