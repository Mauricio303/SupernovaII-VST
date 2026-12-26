#pragma once

#include "SupernovaParams.h"
#include <algorithm>
#include <cmath>

namespace supernova
{

// Fast, punchy Novation Supernova II Exponential ADSR Envelope with Delay & Velocity
class SupernovaEnvelope
{
public:
    enum class Stage : uint8_t { Idle, Delay, Attack, Decay, Sustain, Release };

    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(sampleRate);
    }

    void reset() noexcept
    {
        stage = Stage::Idle;
        value = 0.0f;
        delaySamples = 0;
        velScale = 1.0f;
    }

    // Hardware 0..127 -> snappy exponential time curve (0.4ms to ~12s)
    static inline float paramToSeconds(uint8_t val) noexcept
    {
        if (val == 0) return 0.0005f;
        const float n = static_cast<float>(val) / 127.0f;
        return 0.0008f * std::pow(14000.0f, n * n * 0.55f + n * 0.45f);
    }

    void noteOn(const EnvParams& p, float velocity01, int midiNote, bool legato = false) noexcept
    {
        // Velocity sensitivity: 64 = neutral (1.0), >64 = positive vel response, <64 = inverse
        const float velSens = bipolarToFloat(p.velocity);
        if (velSens >= 0.0f)
            velScale = (1.0f - velSens) + velSens * velocity01;
        else
            velScale = 1.0f + velSens * velocity01 * 0.8f;
        velScale = std::clamp(velScale, 0.05f, 1.5f);

        // Key tracking shortens decay/release slightly on higher notes when >64
        const float kt = bipolarToFloat(p.keyTrack);
        keyTimeScale = std::pow(2.0f, -kt * (static_cast<float>(midiNote) - 60.0f) / 36.0f);
        keyTimeScale = std::clamp(keyTimeScale, 0.25f, 4.0f);

        if (legato && stage != Stage::Idle && stage != Stage::Release)
            return;

        if (p.delay > 0)
        {
            delaySamples = static_cast<int>(paramToSeconds(p.delay) * 0.4f * sr);
            stage = Stage::Delay;
        }
        else
        {
            stage = Stage::Attack;
        }
    }

    void noteOff() noexcept
    {
        if (stage != Stage::Idle)
            stage = Stage::Release;
    }

    inline bool isActive() const noexcept { return stage != Stage::Idle; }
    inline float getValue() const noexcept { return value * velScale; }

    inline float process(const EnvParams& p) noexcept
    {
        const float sustainLevel = unipolarToFloat(p.sustain);

        switch (stage)
        {
            case Stage::Idle:
                value = 0.0f;
                return 0.0f;

            case Stage::Delay:
                if (--delaySamples <= 0)
                    stage = Stage::Attack;
                return value * velScale;

            case Stage::Attack:
            {
                const float atkSec = std::max(0.0005f, paramToSeconds(p.attack));
                const float coeff = 1.0f - std::exp(-2.8f / (atkSec * sr));
                value += coeff * (1.08f - value);
                if (value >= 1.0f)
                {
                    value = 1.0f;
                    stage = Stage::Decay;
                }
                break;
            }

            case Stage::Decay:
            {
                const float decSec = std::max(0.001f, paramToSeconds(p.decay) * keyTimeScale);
                const float coeff = 1.0f - std::exp(-4.5f / (decSec * sr));
                value += coeff * (sustainLevel - value);
                if (std::abs(value - sustainLevel) < 0.0005f)
                {
                    value = sustainLevel;
                    if (p.adRepeat > 0 && sustainLevel < 0.99f)
                        stage = Stage::Attack;
                    else
                        stage = Stage::Sustain;
                }
                break;
            }

            case Stage::Sustain:
                value += 0.002f * (sustainLevel - value);
                break;

            case Stage::Release:
            {
                const float relSec = std::max(0.0015f, paramToSeconds(p.release) * keyTimeScale);
                const float coeff = 1.0f - std::exp(-4.8f / (relSec * sr));
                value += coeff * (0.0f - value);
                if (value < 0.00025f)
                {
                    value = 0.0f;
                    stage = Stage::Idle;
                }
                break;
            }
        }
        return value * velScale;
    }

private:
    float sr = 44100.0f;
    Stage stage = Stage::Idle;
    float value = 0.0f;
    float velScale = 1.0f;
    float keyTimeScale = 1.0f;
    int   delaySamples = 0;
};

} // namespace supernova
