#pragma once

#include "SupernovaParams.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace supernova
{

// Complete Novation Supernova II 7-Effect Simultaneous Processor per Part:
// 1. Distortion (warm asymmetric tube/diode saturation + tone + level)
// 2. 2-Band Shelving EQ + Modulated Stereo Comb Filter
// 3. Stereo Pan / Autopan / Tremolo
// 4. Quad Stereo Chorus / Flanger / 6-Stage Stereo Phaser
// 5. Tempo-Synced Stereo Ping-Pong Delay (with L/R Ratio, Width, HF Damp)
// 6. 16-Mode Stereo Reverb (Schroeder/FDN Halls, Plates, Rooms, Gated Reverbs)
// 7. Vocoder Formant Resonance Filter Bank (driven by Vocoder Balance)
class SupernovaEffects
{
public:
    void prepare(double sampleRate)
    {
        sr = static_cast<float>(sampleRate);
        invSr = 1.0f / sr;

        // Allocate delay lines safely up to 2.5 seconds
        const size_t maxDelaySamples = static_cast<size_t>(sr * 2.5f) + 64;
        delayBufL.assign(maxDelaySamples, 0.0f);
        delayBufR.assign(maxDelaySamples, 0.0f);
        delayWriteIdx = 0;

        // Chorus / Flanger buffer (up to 60ms)
        const size_t chorusSamples = static_cast<size_t>(sr * 0.08f) + 64;
        chorusBufL.assign(chorusSamples, 0.0f);
        chorusBufR.assign(chorusSamples, 0.0f);
        chorusWriteIdx = 0;

        // Comb filter buffer (up to 30ms)
        const size_t combSamples = static_cast<size_t>(sr * 0.04f) + 64;
        combBufL.assign(combSamples, 0.0f);
        combBufR.assign(combSamples, 0.0f);
        combWriteIdx = 0;

        // Reverb FDN / Schroeder combs + allpasses scaled to sample rate
        const float rateScale = sr / 44100.0f;
        static constexpr int combLensL[4] = {1116, 1277, 1422, 1617};
        static constexpr int combLensR[4] = {1139, 1300, 1445, 1640};
        static constexpr int apLens[2]    = {556, 441};

        for (int i = 0; i < 4; ++i)
        {
            revCombL[i].assign(std::max<size_t>(16, static_cast<size_t>(combLensL[i] * rateScale)), 0.0f);
            revCombR[i].assign(std::max<size_t>(16, static_cast<size_t>(combLensR[i] * rateScale)), 0.0f);
            revCombIdxL[i] = revCombIdxR[i] = 0;
            revCombLpL[i] = revCombLpR[i] = 0.0f;
        }
        for (int i = 0; i < 2; ++i)
        {
            revApL[i].assign(std::max<size_t>(16, static_cast<size_t>(apLens[i] * rateScale)), 0.0f);
            revApR[i].assign(std::max<size_t>(16, static_cast<size_t>((apLens[i] + 23) * rateScale)), 0.0f);
            revApIdxL[i] = revApIdxR[i] = 0;
        }

        reset();
    }

    void reset()
    {
        std::fill(delayBufL.begin(), delayBufL.end(), 0.0f);
        std::fill(delayBufR.begin(), delayBufR.end(), 0.0f);
        std::fill(chorusBufL.begin(), chorusBufL.end(), 0.0f);
        std::fill(chorusBufR.begin(), chorusBufR.end(), 0.0f);
        std::fill(combBufL.begin(), combBufL.end(), 0.0f);
        std::fill(combBufR.begin(), combBufR.end(), 0.0f);
        for (int i = 0; i < 4; ++i)
        {
            std::fill(revCombL[i].begin(), revCombL[i].end(), 0.0f);
            std::fill(revCombR[i].begin(), revCombR[i].end(), 0.0f);
            revCombLpL[i] = revCombLpR[i] = 0.0f;
        }
        for (int i = 0; i < 2; ++i)
        {
            std::fill(revApL[i].begin(), revApL[i].end(), 0.0f);
            std::fill(revApR[i].begin(), revApR[i].end(), 0.0f);
        }
        delayDampL = delayDampR = 0.0f;
        eqLowL = eqLowR = eqHighL = eqHighR = 0.0f;
        for (int i = 0; i < 6; ++i) phaserApL[i] = phaserApR[i] = 0.0f;
        phaserFbL = phaserFbR = 0.0f;
        chorusPhase = panPhase = combPhase = 0.0f;
        gateEnv = 1.0f;
    }

    static inline float softSat(float x) noexcept
    {
        return std::tanh(x);
    }

    inline float readLinear(const std::vector<float>& buf, size_t writeIdx, float delaySamples) const noexcept
    {
        const size_t n = buf.size();
        const float maxD = static_cast<float>(n - 2);
        const float d = std::clamp(delaySamples, 1.0f, maxD);
        float readPos = static_cast<float>(writeIdx) - d;
        while (readPos < 0.0f) readPos += static_cast<float>(n);
        const size_t i0 = static_cast<size_t>(readPos) % n;
        const size_t i1 = (i0 + 1) % n;
        const float frac = readPos - std::floor(readPos);
        return buf[i0] + frac * (buf[i1] - buf[i0]);
    }

    inline void processSample(float& outL, float& outR,
                              const EffectsParams& fx,
                              const VocoderParams& voc,
                              double bpm,
                              float modWheel) noexcept
    {
        if (fx.bypass)
            return;

        float l = outL;
        float r = outR;

        // ============================================================
        // 1. DISTORTION (asymmetric crunch + tone compensation)
        // ============================================================
        const float distAmt = std::clamp(unipolarToFloat(fx.distLevel) + bipolarToFloat(fx.distWheel) * modWheel, 0.0f, 1.0f);
        if (distAmt > 0.005f)
        {
            const float drive = 1.0f + distAmt * distAmt * 22.0f;
            const float asym  = 0.12f * distAmt;
            const float wetL  = softSat((l + asym * l * l) * drive) * (1.0f / std::pow(drive, 0.36f));
            const float wetR  = softSat((r + asym * r * r) * drive) * (1.0f / std::pow(drive, 0.36f));
            const float mix   = std::min(1.0f, distAmt * 1.4f);
            l = l * (1.0f - mix) + wetL * mix;
            r = r * (1.0f - mix) + wetR * mix;
        }

        // ============================================================
        // 2. EQ (Bass & Treble shelves) + MODULATED COMB FILTER
        // ============================================================
        const float bassGain = bipolarToFloat(fx.eqBass);
        const float trebGain = bipolarToFloat(fx.eqTreble);
        if (std::abs(bassGain) > 0.01f || std::abs(trebGain) > 0.01f)
        {
            const float gLo = 1.0f - std::exp(-6.2831853f * 180.0f * invSr);
            const float gHi = 1.0f - std::exp(-6.2831853f * 3200.0f * invSr);
            eqLowL  += gLo * (l - eqLowL);
            eqLowR  += gLo * (r - eqLowR);
            eqHighL += gHi * (l - eqHighL);
            eqHighR += gHi * (r - eqHighR);
            l = l + bassGain * 1.15f * eqLowL + trebGain * 1.15f * (l - eqHighL);
            r = r + bassGain * 1.15f * eqLowR + trebGain * 1.15f * (r - eqHighR);
        }

        const float combBoost = bipolarToFloat(fx.combBoost);
        if (std::abs(combBoost) > 0.02f)
        {
            const float combRate = 0.1f + unipolarToFloat(fx.combSpeed) * 6.0f;
            combPhase += combRate * invSr;
            if (combPhase >= 1.0f) combPhase -= 1.0f;
            const float lfo = std::sin(combPhase * 6.2831853f) * unipolarToFloat(fx.combDepth);

            const float freqHz = 80.0f * std::pow(32.0f, std::clamp(unipolarToFloat(fx.combFreq) + lfo * 0.25f, 0.0f, 1.0f));
            const float delaySampsL = std::clamp(sr / freqHz, 4.0f, static_cast<float>(combBufL.size() - 4));
            const float delaySampsR = std::clamp(delaySampsL * (1.0f + bipolarToFloat(fx.combSpread) * 0.08f), 4.0f, static_cast<float>(combBufR.size() - 4));

            const float cL = readLinear(combBufL, combWriteIdx, delaySampsL);
            const float cR = readLinear(combBufR, combWriteIdx, delaySampsR);
            const float fb = std::clamp(combBoost * 0.78f, -0.82f, 0.82f);

            combBufL[combWriteIdx] = std::clamp(l + cL * fb, -4.0f, 4.0f);
            combBufR[combWriteIdx] = std::clamp(r + cR * fb, -4.0f, 4.0f);
            combWriteIdx = (combWriteIdx + 1) % combBufL.size();

            l = l * 0.75f + cL * combBoost * 0.55f;
            r = r * 0.75f + cR * combBoost * 0.55f;
        }

        // ============================================================
        // 3. VOCODER FORMANT RESONATOR (when Vocoder Balance > 0)
        // ============================================================
        const float vocBal = unipolarToFloat(voc.balance);
        if (vocBal > 0.01f)
        {
            // 3-band classic vocal formant shimmer ("A-E-O" character)
            const float monoIn = 0.5f * (l + r);
            float formSum = 0.0f;
            static constexpr float formantHz[3] = { 620.0f, 1480.0f, 2650.0f };
            const float spread = 0.75f + (static_cast<float>(voc.width) / 15.0f) * 0.5f;
            for (int b = 0; b < 3; ++b)
            {
                const float fc = std::clamp(formantHz[b] * spread, 150.0f, sr * 0.4f);
                const float g = std::tan(3.14159265f * fc * invSr);
                const float k = 0.16f;
                const float a1 = 1.0f / (1.0f + g * (g + k));
                const float a2 = g * a1;
                const float a3 = g * a2;
                const float v3 = monoIn - vocS2[b];
                const float v1 = a1 * vocS1[b] + a2 * v3;
                const float v2 = vocS2[b] + a2 * vocS1[b] + a3 * v3;
                vocS1[b] = 2.0f * v1 - vocS1[b];
                vocS2[b] = 2.0f * v2 - vocS2[b];
                formSum += v1 * 1.4f;
            }
            l = l * (1.0f - vocBal) + formSum * vocBal;
            r = r * (1.0f - vocBal) + formSum * vocBal;
        }

        // ============================================================
        // 4. PAN / AUTOPAN / TREMOLO
        // ============================================================
        const float panDepth = unipolarToFloat(fx.panDepth);
        float panPos = bipolarToFloat(fx.pan);
        float tremGain = 1.0f;

        if (panDepth > 0.005f)
        {
            const float panHz = 0.1f * std::pow(120.0f, unipolarToFloat(fx.panSpeed));
            panPhase += panHz * invSr;
            if (panPhase >= 1.0f) panPhase -= 1.0f;
            const float s = std::sin(panPhase * 6.2831853f);

            const auto pt = static_cast<PanType>(fx.panType & 3);
            if (pt == PanType::Tremolo)
                tremGain = 1.0f - panDepth * (0.5f + 0.5f * s);
            else if (pt == PanType::LeftToRight)
                panPos = std::clamp(panPos + (2.0f * panPhase - 1.0f) * panDepth, -1.0f, 1.0f);
            else if (pt == PanType::RightToLeft)
                panPos = std::clamp(panPos + (1.0f - 2.0f * panPhase) * panDepth, -1.0f, 1.0f);
            else
                panPos = std::clamp(panPos + s * panDepth, -1.0f, 1.0f);
        }

        const float panAngle = (panPos + 1.0f) * 0.78539816f; // 0 .. pi/2
        const float panGainL = std::cos(panAngle) * 1.41421356f * tremGain;
        const float panGainR = std::sin(panAngle) * 1.41421356f * tremGain;
        l *= panGainL;
        r *= panGainR;

        const float dryGain = unipolarToFloat(fx.dryLevel);
        float dryL = l * dryGain;
        float dryR = r * dryGain;

        // ============================================================
        // 5. CHORUS / FLANGER / 6-STAGE PHASER
        // ============================================================
        float chorL = 0.0f, chorR = 0.0f;
        const float chorusAmt = std::clamp(unipolarToFloat(fx.chorusLevel) + bipolarToFloat(fx.chorusWheel) * modWheel, 0.0f, 1.0f);
        if (chorusAmt > 0.004f)
        {
            const float cRate = 0.06f * std::pow(140.0f, unipolarToFloat(fx.chorusSpeed));
            chorusPhase += cRate * invSr;
            if (chorusPhase >= 1.0f) chorusPhase -= 1.0f;
            const float depth01 = unipolarToFloat(fx.chorusDepth);
            const float fb = bipolarToFloat(fx.chorusFeedback) * 0.72f;
            const auto cType = static_cast<ChorusType>(fx.chorusType % 3);

            if (cType == ChorusType::Phaser)
            {
                const float lfoL = 0.5f + 0.5f * std::sin(chorusPhase * 6.2831853f);
                const float lfoR = 0.5f + 0.5f * std::sin((chorusPhase + 0.25f) * 6.2831853f);
                const float minF = 180.0f, maxF = 3800.0f;
                const float fL = minF * std::pow(maxF / minF, lfoL * depth01 + 0.15f);
                const float fR = minF * std::pow(maxF / minF, lfoR * depth01 + 0.15f);
                const float aL = (1.0f - std::tan(3.14159265f * fL * invSr)) / (1.0f + std::tan(3.14159265f * fL * invSr));
                const float aR = (1.0f - std::tan(3.14159265f * fR * invSr)) / (1.0f + std::tan(3.14159265f * fR * invSr));

                float pL = l + phaserFbL * fb;
                float pR = r + phaserFbR * fb;
                for (int st = 0; st < 6; ++st)
                {
                    const float yL = aL * pL + phaserApL[st];
                    phaserApL[st] = pL - aL * yL;
                    pL = yL;

                    const float yR = aR * pR + phaserApR[st];
                    phaserApR[st] = pR - aR * yR;
                    pR = yR;
                }
                phaserFbL = std::clamp(pL, -2.0f, 2.0f);
                phaserFbR = std::clamp(pR, -2.0f, 2.0f);
                chorL = pL * chorusAmt * 0.75f;
                chorR = pR * chorusAmt * 0.75f;
            }
            else if (cType == ChorusType::ChorusFlanger)
            {
                const float sL = std::sin(chorusPhase * 6.2831853f);
                const float sR = std::cos(chorusPhase * 6.2831853f);
                const float dL = (2.0f + depth01 * 5.5f * (0.5f + 0.5f * sL)) * 0.001f * sr;
                const float dR = (2.0f + depth01 * 5.5f * (0.5f + 0.5f * sR)) * 0.001f * sr;
                const float tapL = readLinear(chorusBufL, chorusWriteIdx, dL);
                const float tapR = readLinear(chorusBufR, chorusWriteIdx, dR);
                chorusBufL[chorusWriteIdx] = std::clamp(l + tapL * fb, -3.0f, 3.0f);
                chorusBufR[chorusWriteIdx] = std::clamp(r + tapR * fb, -3.0f, 3.0f);
                chorusWriteIdx = (chorusWriteIdx + 1) % chorusBufL.size();
                chorL = tapL * chorusAmt * 0.75f;
                chorR = tapR * chorusAmt * 0.75f;
            }
            else // Legendary Novation Quad Chorus (4 quadrature-phased lush stereo taps!)
            {
                chorusBufL[chorusWriteIdx] = l;
                chorusBufR[chorusWriteIdx] = r;
                const float modMs = 1.5f + depth01 * 9.5f;
                const float s0 = std::sin(chorusPhase * 6.2831853f);
                const float s1 = std::sin((chorusPhase + 0.25f) * 6.2831853f);
                const float s2 = std::sin((chorusPhase + 0.50f) * 6.2831853f);
                const float s3 = std::sin((chorusPhase + 0.75f) * 6.2831853f);

                const float t0 = readLinear(chorusBufL, chorusWriteIdx, (8.0f + modMs * (0.5f + 0.5f * s0)) * 0.001f * sr);
                const float t1 = readLinear(chorusBufR, chorusWriteIdx, (11.0f + modMs * (0.5f + 0.5f * s1)) * 0.001f * sr);
                const float t2 = readLinear(chorusBufL, chorusWriteIdx, (14.5f + modMs * (0.5f + 0.5f * s2)) * 0.001f * sr);
                const float t3 = readLinear(chorusBufR, chorusWriteIdx, (18.0f + modMs * (0.5f + 0.5f * s3)) * 0.001f * sr);
                chorusWriteIdx = (chorusWriteIdx + 1) % chorusBufL.size();

                const float w = unipolarToFloat(fx.chorusWidth);
                const float sumL = 0.5f * (t0 + t2) * (0.5f + 0.5f * w) + 0.5f * (t1 + t3) * (0.5f - 0.5f * w);
                const float sumR = 0.5f * (t1 + t3) * (0.5f + 0.5f * w) + 0.5f * (t0 + t2) * (0.5f - 0.5f * w);
                chorL = sumL * chorusAmt * 0.75f;
                chorR = sumR * chorusAmt * 0.75f;
            }
        }
        else
        {
            chorusBufL[chorusWriteIdx] = l;
            chorusBufR[chorusWriteIdx] = r;
            chorusWriteIdx = (chorusWriteIdx + 1) % chorusBufL.size();
        }

        // Feed chorus into delay/reverb depending on serial/parallel EffectsConfig
        const float feedL = (fx.config == 5 || fx.config == 6) ? (dryL + chorL) : l;
        const float feedR = (fx.config == 5 || fx.config == 6) ? (dryR + chorR) : r;

        // ============================================================
        // 6. STEREO TEMPO-SYNCED PING-PONG DELAY
        // ============================================================
        float delL = 0.0f, delR = 0.0f;
        const float delayAmt = std::clamp(unipolarToFloat(fx.delayLevel) + bipolarToFloat(fx.delayWheel) * modWheel, 0.0f, 1.0f);
        {
            float baseSec = 0.32f;
            if (fx.delaySync > 0 && fx.delaySync <= 34)
            {
                const double beats = syncIndexToBeats(fx.delaySync);
                baseSec = static_cast<float>(beats * (60.0 / std::clamp(bpm, 30.0, 300.0)));
            }
            else
            {
                baseSec = 0.02f + unipolarToFloat(fx.delayTime) * 1.18f;
            }

            // Hardware DelayRatio table: 1:1, 1:0.75, 0.75:1, 1:0.66, 0.66:1, 1:0.5, 0.5:1, ...
            static constexpr float ratioL[13] = {1.0f, 1.0f, 0.75f, 1.0f, 0.667f, 1.0f, 0.5f, 1.0f, 0.333f, 1.0f, 0.25f, 1.0f, 0.0f};
            static constexpr float ratioR[13] = {1.0f, 0.75f, 1.0f, 0.667f, 1.0f, 0.5f, 1.0f, 0.333f, 1.0f, 0.25f, 1.0f, 0.0f, 1.0f};
            const uint8_t rIdx = std::min<uint8_t>(fx.delayRatio, 12);

            const float dSampsL = std::clamp(baseSec * std::max(0.05f, ratioL[rIdx]) * sr, 16.0f, static_cast<float>(delayBufL.size() - 8));
            const float dSampsR = std::clamp(baseSec * std::max(0.05f, ratioR[rIdx]) * sr, 16.0f, static_cast<float>(delayBufR.size() - 8));

            const float tapL = (ratioL[rIdx] > 0.0f) ? readLinear(delayBufL, delayWriteIdx, dSampsL) : 0.0f;
            const float tapR = (ratioR[rIdx] > 0.0f) ? readLinear(delayBufR, delayWriteIdx, dSampsR) : 0.0f;

            // HF Damping
            const float damp = 0.10f + (1.0f - unipolarToFloat(fx.delayHFDamp)) * 0.85f;
            delayDampL += damp * (tapL - delayDampL);
            delayDampR += damp * (tapR - delayDampR);

            const float fb = unipolarToFloat(fx.delayFeedback) * 0.86f;
            const float width = unipolarToFloat(fx.delayWidth);
            // Cross-feed for lush ping-pong stereo spread
            const float fbL = delayDampL * (1.0f - width * 0.55f) + delayDampR * (width * 0.55f);
            const float fbR = delayDampR * (1.0f - width * 0.55f) + delayDampL * (width * 0.55f);

            delayBufL[delayWriteIdx] = std::clamp(feedL + fbL * fb, -3.0f, 3.0f);
            delayBufR[delayWriteIdx] = std::clamp(feedR + fbR * fb, -3.0f, 3.0f);
            delayWriteIdx = (delayWriteIdx + 1) % delayBufL.size();

            delL = tapL * delayAmt * 0.85f;
            delR = tapR * delayAmt * 0.85f;
        }

        // ============================================================
        // 7. 16-MODE STEREO REVERB (Large Plates, Halls, Rooms, Gated)
        // ============================================================
        float revL = 0.0f, revR = 0.0f;
        const float revAmt = std::clamp(unipolarToFloat(fx.reverbLevel) + bipolarToFloat(fx.reverbWheel) * modWheel, 0.0f, 1.0f);
        if (revAmt > 0.004f)
        {
            const float revIn = 0.35f * (feedL + feedR + (fx.config == 1 ? (delL + delR) * 0.6f : 0.0f));
            const bool isGated = (fx.reverbType <= 3);
            const float sizeMul = (fx.reverbType >= 12) ? 0.94f : (fx.reverbType >= 8 ? 0.88f : 0.78f);
            const float fb = std::clamp(0.55f + unipolarToFloat(fx.reverbDecay) * 0.41f * sizeMul, 0.30f, 0.965f);
            const float hfDamp = 0.12f + unipolarToFloat(fx.reverbHFDamp) * 0.65f;

            float sumL = 0.0f, sumR = 0.0f;
            for (int i = 0; i < 4; ++i)
            {
                const float yL = revCombL[i][revCombIdxL[i]];
                revCombLpL[i] = yL * (1.0f - hfDamp) + revCombLpL[i] * hfDamp;
                revCombL[i][revCombIdxL[i]] = revIn + revCombLpL[i] * fb;
                if (++revCombIdxL[i] >= revCombL[i].size()) revCombIdxL[i] = 0;
                sumL += yL;

                const float yR = revCombR[i][revCombIdxR[i]];
                revCombLpR[i] = yR * (1.0f - hfDamp) + revCombLpR[i] * hfDamp;
                revCombR[i][revCombIdxR[i]] = revIn + revCombLpR[i] * fb;
                if (++revCombIdxR[i] >= revCombR[i].size()) revCombIdxR[i] = 0;
                sumR += yR;
            }

            // 2 series allpass diffusers per channel
            for (int i = 0; i < 2; ++i)
            {
                const float bufL = revApL[i][revApIdxL[i]];
                const float outApL = -sumL + bufL;
                revApL[i][revApIdxL[i]] = sumL + bufL * 0.5f;
                if (++revApIdxL[i] >= revApL[i].size()) revApIdxL[i] = 0;
                sumL = outApL;

                const float bufR = revApR[i][revApIdxR[i]];
                const float outApR = -sumR + bufR;
                revApR[i][revApIdxR[i]] = sumR + bufR * 0.5f;
                if (++revApIdxR[i] >= revApR[i].size()) revApIdxR[i] = 0;
                sumR = outApR;
            }

            if (isGated)
            {
                const float inputEnergy = std::abs(feedL) + std::abs(feedR);
                const float targetGate = (inputEnergy > 0.015f) ? 1.0f : 0.0f;
                const float coeff = (targetGate > gateEnv) ? 0.02f : (1.0f / (0.08f * sr));
                gateEnv += coeff * (targetGate - gateEnv);
                sumL *= gateEnv;
                sumR *= gateEnv;
            }

            revL = sumL * revAmt * 0.42f;
            revR = sumR * revAmt * 0.42f;
        }

        outL = dryL + chorL + delL + revL;
        outR = dryR + chorR + delR + revR;
    }

private:
    float sr = 44100.0f;
    float invSr = 1.0f / 44100.0f;

    std::vector<float> delayBufL, delayBufR;
    size_t delayWriteIdx = 0;
    float delayDampL = 0.0f, delayDampR = 0.0f;

    std::vector<float> chorusBufL, chorusBufR;
    size_t chorusWriteIdx = 0;
    float chorusPhase = 0.0f;
    float phaserApL[6] = {}, phaserApR[6] = {};
    float phaserFbL = 0.0f, phaserFbR = 0.0f;

    std::vector<float> combBufL, combBufR;
    size_t combWriteIdx = 0;
    float combPhase = 0.0f;

    std::array<std::vector<float>, 4> revCombL, revCombR;
    std::array<size_t, 4> revCombIdxL{}, revCombIdxR{};
    std::array<float, 4> revCombLpL{}, revCombLpR{};
    std::array<std::vector<float>, 2> revApL, revApR;
    std::array<size_t, 2> revApIdxL{}, revApIdxR{};
    float gateEnv = 1.0f;

    float eqLowL = 0.0f, eqLowR = 0.0f, eqHighL = 0.0f, eqHighR = 0.0f;
    float panPhase = 0.0f;
    float vocS1[3] = {}, vocS2[3] = {};
};

} // namespace supernova
