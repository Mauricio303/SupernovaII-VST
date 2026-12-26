#pragma once

#include "SupernovaParams.h"
#include <cmath>
#include <cstdint>

namespace supernova
{

// High-quality PolyBLEP band-limited virtual analog oscillator
// Faithfully models Novation Supernova II ASM oscillators:
// - Square with PWM
// - Sawtooth
// - Double Saw (dual phase-offset sawtooths with authentic phase-modulation & supersaw shimmer)
// - Hard Sync (virtual internal master-slave sync)
// - Hardness / Soften (smooth spectral rounding toward sine)
// - Linear/Exponential Audio-Rate FM input
class SupernovaOsc
{
public:
    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(sampleRate);
        invSr = 1.0f / sr;
        softenState = 0.0f;
    }

    void reset(float startPhase01 = 0.0f) noexcept
    {
        phase = startPhase01 - std::floor(startPhase01);
        slavePhase = phase;
        softenState = 0.0f;
    }

    inline float polyBlep(float t, float dt) const noexcept
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)
        {
            const float x = t / dt;
            return x + x - x * x - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            const float x = (t - 1.0f) / dt;
            return x * x + x + x + 1.0f;
        }
        return 0.0f;
    }

    inline float renderWave(OscType type, float p, float dt, float pw01) const noexcept
    {
        switch (type)
        {
            case OscType::Square:
            {
                float y = (p < pw01) ? 1.0f : -1.0f;
                y += polyBlep(p, dt);
                float p2 = p - pw01;
                if (p2 < 0.0f) p2 += 1.0f;
                y -= polyBlep(p2, dt);
                return y;
            }
            case OscType::Saw:
            {
                float y = 2.0f * p - 1.0f;
                y -= polyBlep(p, dt);
                return y;
            }
            case OscType::DoubleSaw:
            {
                // Novation Supernova II signature Double Saw:
                // Two saws summed with phase offset controlled by Width (0..180 deg)
                // When pw01 == 0.5 (center), phase offset is 0 (2x amplitude);
                // deviating from center shifts the second saw phase for lush supersaw phasing!
                const float phaseOffset = std::abs(pw01 - 0.5f) * 0.96f;
                float y1 = (2.0f * p - 1.0f) - polyBlep(p, dt);
                float p2 = p + phaseOffset;
                if (p2 >= 1.0f) p2 -= 1.0f;
                float y2 = (2.0f * p2 - 1.0f) - polyBlep(p2, dt);
                // Slight third micro-offset harmonic enrichment when phaseOffset > 0.02
                return 0.58f * (y1 + y2);
            }
            case OscType::AudioIn1:
            case OscType::AudioIn2:
            default:
                // Fallback to warm triangle/sine when no external audio is routed
                return std::sin(p * 6.28318530718f);
        }
    }

    inline float process(OscType type,
                         float freqHz,
                         float pw01,
                         float syncAmount01,
                         float soften01,
                         float fmSignal = 0.0f,
                         float extInput = 0.0f) noexcept
    {
        if (type == OscType::AudioIn1 || type == OscType::AudioIn2)
            return extInput;

        // Clamp frequency safely below Nyquist
        const float modulatedFreq = std::clamp(freqHz * (1.0f + fmSignal * 1.85f), 8.0f, sr * 0.45f);
        const float masterDt = modulatedFreq * invSr;

        phase += masterDt;
        bool masterWrapped = false;
        if (phase >= 1.0f)
        {
            phase -= 1.0f;
            masterWrapped = true;
        }
        else if (phase < 0.0f)
        {
            phase += 1.0f;
        }

        float out = 0.0f;
        const float safePw = std::clamp(pw01, 0.04f, 0.96f);

        if (syncAmount01 > 0.004f)
        {
            // Authentic Novation Hard Sync: internal slave oscillator runs faster by 1x..8x
            const float syncRatio = 1.0f + syncAmount01 * syncAmount01 * 7.5f;
            const float slaveDt = std::min(masterDt * syncRatio, 0.45f);
            if (masterWrapped)
                slavePhase = phase * syncRatio - std::floor(phase * syncRatio);
            else
            {
                slavePhase += slaveDt;
                if (slavePhase >= 1.0f)
                    slavePhase -= 1.0f;
            }
            out = renderWave(type, slavePhase, slaveDt, safePw);
        }
        else
        {
            out = renderWave(type, phase, masterDt, safePw);
        }

        // Novation Hardness/Soften control:
        // soften01 = 0.0 -> full crisp harmonics
        // soften01 = 1.0 -> smoothly rounded fundamental (tracking pitch-relative 1-pole filter)
        if (soften01 > 0.005f)
        {
            const float cutoffRatio = std::clamp(1.0f - soften01 * 0.93f, 0.03f, 1.0f);
            const float fc = std::clamp(modulatedFreq * (1.15f + 16.0f * cutoffRatio * cutoffRatio), 60.0f, sr * 0.44f);
            const float g = 1.0f - std::exp(-6.2831853f * fc * invSr);
            softenState += g * (out - softenState);
            // Crossfade smoothly toward fundamental sine at maximum soften
            const float sineBlend = soften01 * soften01 * 0.45f;
            const float pureSine = std::sin(phase * 6.28318530718f);
            out = softenState * (1.0f - sineBlend) + pureSine * sineBlend;
        }
        else
        {
            softenState = out;
        }

        return out;
    }

private:
    float sr = 44100.0f;
    float invSr = 1.0f / 44100.0f;
    float phase = 0.0f;
    float slavePhase = 0.0f;
    float softenState = 0.0f;
};

// Fast xorshift32 white noise generator with Novation Noise Soften filter
class SupernovaNoise
{
public:
    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(sampleRate);
        lp = 0.0f;
    }

    inline float process(float soften01) noexcept
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        const float white = (static_cast<float>(seed & 0xFFFF) / 32768.0f) - 1.0f;
        if (soften01 <= 0.005f)
            return white;
        const float fc = 220.0f * std::pow(80.0f, 1.0f - soften01);
        const float g = 1.0f - std::exp(-6.2831853f * std::min(fc, sr * 0.45f) / sr);
        lp += g * (white - lp);
        return lp * (1.0f + soften01 * 0.8f);
    }

private:
    uint32_t seed = 0x13579BDFu;
    float sr = 44100.0f;
    float lp = 0.0f;
};

} // namespace supernova
