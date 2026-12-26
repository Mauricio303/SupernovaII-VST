#pragma once

#include "SupernovaParams.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace supernova
{

class SupernovaLFO
{
public:
    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(sampleRate);
        invSr = 1.0f / sr;
    }

    void reset(bool keysync) noexcept
    {
        if (keysync)
            phase = 0.0f;
        delayGain = 0.0f;
        delayElapsedSec = 0.0f;
        slewState = 0.0f;
    }

    inline float process(const LfoParams& p, double bpm, float env3Val = 0.0f, float modWheel = 0.0f) noexcept
    {
        float freqHz = 1.0f;
        if (p.sync > 0 && p.sync <= 34)
        {
            const double beats = syncIndexToBeats(p.sync);
            const double secPerBeat = 60.0 / std::clamp(bpm, 30.0, 300.0);
            freqHz = static_cast<float>(1.0 / std::max(0.01, beats * secPerBeat));
        }
        else
        {
            const float n = unipolarToFloat(p.speed);
            // Slow: 0.03..6 Hz, Normal: 0.08..28 Hz, Fast: 0.5..120 Hz
            float minHz = 0.08f, maxHz = 28.0f;
            if (p.range == 0) { minHz = 0.03f; maxHz = 6.0f; }
            else if (p.range == 2) { minHz = 0.4f; maxHz = 110.0f; }
            freqHz = minHz * std::pow(maxHz / minHz, n);
        }

        const float speedMod = bipolarToFloat(p.speedEnv3) * env3Val * 2.0f +
                               bipolarToFloat(p.speedWheel) * modWheel * 2.0f;
        freqHz = std::clamp(freqHz * std::pow(2.0f, speedMod), 0.02f, 180.0f);

        phase += freqHz * invSr;
        bool wrapped = false;
        if (phase >= 1.0f)
        {
            phase -= std::floor(phase);
            wrapped = true;
        }

        float raw = 0.0f;
        switch (static_cast<LfoWave>(p.type & 3))
        {
            case LfoWave::Square:
                raw = (phase < 0.5f) ? 1.0f : -1.0f;
                break;
            case LfoWave::Saw:
                raw = 1.0f - 2.0f * phase;
                break;
            case LfoWave::Triangle:
                raw = (phase < 0.25f) ? (4.0f * phase)
                    : (phase < 0.75f) ? (2.0f - 4.0f * phase)
                    : (4.0f * phase - 4.0f);
                break;
            case LfoWave::SampleHold:
                if (wrapped)
                {
                    shSeed ^= shSeed << 13;
                    shSeed ^= shSeed >> 17;
                    shSeed ^= shSeed << 5;
                    shValue = (static_cast<float>(shSeed & 0xFFFF) / 32768.0f) - 1.0f;
                }
                raw = shValue;
                break;
        }

        // Offset shift
        raw = std::clamp(raw + bipolarToFloat(p.offset), -1.0f, 1.0f);

        // Slew / Soften
        const float soften01 = unipolarToFloat(p.soften);
        if (soften01 > 0.005f)
        {
            const float slewCoeff = 1.0f - std::exp(-6.2831853f * (0.6f + (1.0f - soften01) * 40.0f) * invSr);
            slewState += slewCoeff * (raw - slewState);
            raw = slewState;
        }
        else
        {
            slewState = raw;
        }

        // LFO Delay Fade-in / Gate
        if (p.delay == 0)
        {
            delayGain = 1.0f;
        }
        else
        {
            const float delaySec = 0.02f * std::pow(250.0f, unipolarToFloat(p.delay));
            delayElapsedSec += invSr;
            if (p.delayMode == 1) // Gate
                delayGain = (delayElapsedSec >= delaySec) ? 1.0f : 0.0f;
            else // Fade
                delayGain = std::clamp(delayElapsedSec / std::max(0.005f, delaySec), 0.0f, 1.0f);

            if (p.fadeMode == 1) // Fade out
                delayGain = 1.0f - delayGain;
        }

        return raw * delayGain;
    }

private:
    float sr = 44100.0f;
    float invSr = 1.0f / 44100.0f;
    float phase = 0.0f;
    float delayGain = 1.0f;
    float delayElapsedSec = 0.0f;
    float slewState = 0.0f;
    float shValue = 0.0f;
    uint32_t shSeed = 0x9E3779B9u;
};

} // namespace supernova
