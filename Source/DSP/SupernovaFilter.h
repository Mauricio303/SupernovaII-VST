#pragma once

#include "SupernovaParams.h"
#include <algorithm>
#include <cmath>

namespace supernova
{

// Authentic Novation Supernova II ASM Zero-Delay-Feedback (TPT) Multi-Mode Filter
// Supports:
// - 12dB, 18dB, 24dB slopes (4-stage TPT ladder + SVF dual core)
// - All 12 hardware FilterType modes (LPF, BPF, HPF, Res LPF/BPF/HPF, Notch,
//   and Dual Special filters LPF+LPF, BPF+BPF, HPF+HPF, LPF+BPF, BPF+HPF with SpecialWidth)
// - Pre-filter Overdrive saturation (warm analog clipping)
// - Q-Normalisation (maintains bass punch at high resonance, signature Novation trait!)
class SupernovaFilter
{
public:
    void prepare(double sampleRate) noexcept
    {
        sr = static_cast<float>(sampleRate);
        invSr = 1.0f / sr;
        reset();
    }

    void reset() noexcept
    {
        for (auto& s : st) s = 0.0f;
        ic1 = ic2 = ic3 = ic4 = 0.0f;
    }

    static inline float fastTanh(float x) noexcept
    {
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    inline float processSVF(float in, float g, float k, float& s1, float& s2, int mode) noexcept
    {
        // Cytomic / Andy Simper TPT State Variable Filter
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = in - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;

        // Soft limit internal states to prevent blowup under extreme self-oscillation
        s1 = std::clamp(s1, -6.0f, 6.0f);
        s2 = std::clamp(s2, -6.0f, 6.0f);

        switch (mode)
        {
            case 0: return v2;                        // LPF
            case 1: return v1;                        // BPF
            case 2: return in - k * v1 - v2;          // HPF
            case 3: return in - k * v1;               // Notch
            default: return v2;
        }
    }

    inline float processLadder(float in, float cutoffHz, float reso01, FilterSlope slope, float qNorm01) noexcept
    {
        // Zero-delay feedback 4-pole TPT transistor ladder with selectable 12/18/24 dB tap
        const float fc = std::clamp(cutoffHz, 20.0f, sr * 0.44f);
        const float g = std::tan(3.14159265359f * fc * invSr);
        const float G = g / (1.0f + g);

        const float G2 = G * G;
        const float G3 = G2 * G;
        const float G4 = G2 * G2;

        // Resonance feedback scaling (approaches self-oscillation at reso01 -> 1.0)
        const float kMax = (slope == FilterSlope::dB12) ? 2.4f : (slope == FilterSlope::dB18 ? 3.25f : 3.92f);
        const float k = reso01 * kMax;

        // Q-Normalisation: boosts input proportionally to k so low-end doesn't vanish at high Q
        const float qComp = 1.0f + k * (0.20f + 0.55f * qNorm01);
        const float xIn = in * qComp;

        float S = 0.0f;
        float denom = 1.0f;
        if (slope == FilterSlope::dB12)
        {
            S = G * st[0] + st[1];
            denom = 1.0f + k * G2;
        }
        else if (slope == FilterSlope::dB18)
        {
            S = G2 * st[0] + G * st[1] + st[2];
            denom = 1.0f + k * G3;
        }
        else
        {
            S = G3 * st[0] + G2 * st[1] + G * st[2] + st[3];
            denom = 1.0f + k * G4;
        }

        const float u = fastTanh((xIn - k * S) / denom);

        float v = (u - st[0]) * G;
        const float y1 = v + st[0];
        st[0] = y1 + v;

        v = (y1 - st[1]) * G;
        const float y2 = v + st[1];
        st[1] = y2 + v;

        v = (y2 - st[2]) * G;
        const float y3 = v + st[2];
        st[2] = y3 + v;

        v = (y3 - st[3]) * G;
        const float y4 = v + st[3];
        st[3] = y4 + v;

        if (slope == FilterSlope::dB12) return y2;
        if (slope == FilterSlope::dB18) return y3;
        return y4;
    }

    inline float process(float input,
                         float cutoffHz,
                         float reso01,
                         float overdrive01,
                         float qNorm01,
                         FilterType type,
                         FilterSlope slope,
                         float specialWidth01) noexcept
    {
        // Pre-filter Overdrive stage (Supernova II aggressive acid/tech-trance crunch!)
        float x = input;
        if (overdrive01 > 0.005f)
        {
            const float drive = 1.0f + overdrive01 * overdrive01 * 11.0f;
            x = fastTanh(x * drive) / std::sqrt(drive * 0.55f + 0.45f);
        }

        const float fc = std::clamp(cutoffHz, 20.0f, sr * 0.44f);
        const float r = std::clamp(reso01, 0.0f, 0.99f);

        // Standard LPF / Res LPF uses the rich ZDF ladder for authentic Novation low-pass creaminess
        if (type == FilterType::LPF || type == FilterType::ResLPF)
        {
            const float resBoost = (type == FilterType::ResLPF) ? std::min(0.99f, r * 1.12f + 0.08f) : r;
            return processLadder(x, fc, resBoost, slope, qNorm01);
        }

        const float g1 = std::tan(3.14159265359f * fc * invSr);
        const float resBoost = (type == FilterType::ResBPF || type == FilterType::ResHPF)
                                   ? std::min(0.985f, r * 1.12f + 0.08f)
                                   : r;
        const float k = std::clamp(2.0f - 1.94f * std::pow(resBoost, 0.72f), 0.04f, 2.0f);
        const float qComp = 1.0f + (1.0f - k * 0.5f) * (0.35f + 0.65f * qNorm01);

        // Dual Special filter second frequency offset
        const float spreadSemis = (specialWidth01 - 0.5f) * 36.0f;
        const float fc2 = std::clamp(fc * std::pow(2.0f, spreadSemis / 12.0f), 25.0f, sr * 0.44f);
        const float g2 = std::tan(3.14159265359f * fc2 * invSr);

        switch (type)
        {
            case FilterType::BPF:
            case FilterType::ResBPF:
            {
                float y = processSVF(x * qComp, g1, k, ic1, ic2, 1);
                if (slope != FilterSlope::dB12)
                    y = processSVF(y, g1, std::min(2.0f, k + 0.45f), ic3, ic4, 1);
                return y;
            }
            case FilterType::HPF:
            case FilterType::ResHPF:
            {
                float y = processSVF(x * qComp, g1, k, ic1, ic2, 2);
                if (slope == FilterSlope::dB24)
                    y = processSVF(y, g1, std::min(2.0f, k + 0.35f), ic3, ic4, 2);
                else if (slope == FilterSlope::dB18)
                    y = 0.5f * y + 0.5f * processSVF(y, g1, 1.4f, ic3, ic4, 2);
                return y;
            }
            case FilterType::Notch:
                return processSVF(x, g1, k, ic1, ic2, 3);

            case FilterType::LPF_LPF:
                return 0.55f * (processSVF(x * qComp, g1, k, ic1, ic2, 0) +
                                processSVF(x * qComp, g2, k, ic3, ic4, 0));

            case FilterType::BPF_BPF:
                return 0.65f * (processSVF(x * qComp, g1, k, ic1, ic2, 1) +
                                processSVF(x * qComp, g2, k, ic3, ic4, 1));

            case FilterType::HPF_HPF:
                return 0.55f * (processSVF(x * qComp, g1, k, ic1, ic2, 2) +
                                processSVF(x * qComp, g2, k, ic3, ic4, 2));

            case FilterType::LPF_BPF:
                return 0.55f * (processSVF(x * qComp, g1, k, ic1, ic2, 0) +
                                processSVF(x * qComp, g2, k, ic3, ic4, 1));

            case FilterType::BPF_HPF:
                return 0.55f * (processSVF(x * qComp, g1, k, ic1, ic2, 1) +
                                processSVF(x * qComp, g2, k, ic3, ic4, 2));

            default:
                return processLadder(x, fc, r, slope, qNorm01);
        }
    }

private:
    float sr = 44100.0f;
    float invSr = 1.0f / 44100.0f;
    float st[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    float ic1 = 0.0f, ic2 = 0.0f, ic3 = 0.0f, ic4 = 0.0f;
};

} // namespace supernova
