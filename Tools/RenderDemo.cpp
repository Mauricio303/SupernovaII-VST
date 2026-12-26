#include "DSP/SupernovaEngine.h"
#include "Presets/TrancePresets.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace supernova;

static void writeWav16Stereo(const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sampleRate)
{
    const uint32_t numFrames = static_cast<uint32_t>(L.size());
    const uint32_t dataBytes = numFrames * 4;
    const uint32_t riffSize  = 36 + dataBytes;

    std::ofstream f(path, std::ios::binary);
    auto u32 = [&](uint32_t v) { f.write(reinterpret_cast<const char*>(&v), 4); };
    auto u16 = [&](uint16_t v) { f.write(reinterpret_cast<const char*>(&v), 2); };

    f.write("RIFF", 4); u32(riffSize); f.write("WAVE", 4);
    f.write("fmt ", 4); u32(16); u16(1); u16(2); u32(static_cast<uint32_t>(sampleRate));
    u32(static_cast<uint32_t>(sampleRate * 4)); u16(4); u16(16);
    f.write("data", 4); u32(dataBytes);

    // Peak normalize softly to -0.8 dBFS so every demo sounds studio-loud and punchy
    float peak = 0.001f;
    for (size_t i = 0; i < L.size(); ++i)
        peak = std::max(peak, std::max(std::abs(L[i]), std::abs(R[i])));
    const float gain = std::min(2.2f, 0.90f / peak);

    for (size_t i = 0; i < L.size(); ++i)
    {
        // Fade out last 80ms cleanly
        float env = 1.0f;
        const size_t tail = static_cast<size_t>(sampleRate * 0.08);
        if (i + tail > L.size())
            env = static_cast<float>(L.size() - i) / static_cast<float>(tail);

        const float sl = std::clamp(L[i] * gain * env, -1.0f, 1.0f);
        const float sr = std::clamp(R[i] * gain * env, -1.0f, 1.0f);
        const int16_t il = static_cast<int16_t>(sl * 32767.0f);
        const int16_t ir = static_cast<int16_t>(sr * 32767.0f);
        f.write(reinterpret_cast<const char*>(&il), 2);
        f.write(reinterpret_cast<const char*>(&ir), 2);
    }
}

struct NoteEvent {
    double startBeat;
    double durBeats;
    int note;
    int vel;
};

static void renderClip(const std::string& outPath,
                       const ProgramPatch& basePatch,
                       const std::vector<NoteEvent>& events,
                       double bpm,
                       double totalBeats,
                       int cutoffStartDelta = 0,
                       int cutoffEndDelta = 0)
{
    constexpr int kSR = 44100;
    const double secPerBeat = 60.0 / bpm;
    const int totalSamples = static_cast<int>(totalBeats * secPerBeat * kSR);

    SupernovaEngine eng;
    eng.prepare(kSR);
    eng.setMasterVolume(0.95f);
    ProgramPatch patch = basePatch;
    patch.arp.enabled = false; // Sequenced notes directly for tight musical demo phrases
    eng.setPatch(patch);

    struct MidiOp { int sample; int note; int vel; bool on; };
    std::vector<MidiOp> ops;
    for (const auto& e : events)
    {
        const int sOn  = static_cast<int>(e.startBeat * secPerBeat * kSR);
        const int sOff = static_cast<int>((e.startBeat + e.durBeats) * secPerBeat * kSR);
        ops.push_back({sOn, e.note, e.vel, true});
        ops.push_back({sOff, e.note, 0, false});
    }
    std::sort(ops.begin(), ops.end(), [](const MidiOp& a, const MidiOp& b) {
        if (a.sample != b.sample) return a.sample < b.sample;
        return !a.on && b.on; // noteOff before noteOn at exact same sample
    });

    std::vector<float> outL(static_cast<size_t>(totalSamples), 0.0f);
    std::vector<float> outR(static_cast<size_t>(totalSamples), 0.0f);

    size_t opIdx = 0;
    constexpr int kBlock = 128;
    for (int pos = 0; pos < totalSamples; pos += kBlock)
    {
        const int n = std::min(kBlock, totalSamples - pos);

        // Live hardware filter cutoff sweep!
        if (cutoffStartDelta != 0 || cutoffEndDelta != 0)
        {
            const double t = std::clamp(static_cast<double>(pos) / static_cast<double>(totalSamples * 0.85), 0.0, 1.0);
            const double delta = cutoffStartDelta + (cutoffEndDelta - cutoffStartDelta) * t;
            const int cut = std::clamp(static_cast<int>(std::round(basePatch.filter.cutoff + delta)), 12, 127);
            eng.getPatch().filter.cutoff = static_cast<uint8_t>(cut);
        }

        while (opIdx < ops.size() && ops[opIdx].sample < pos + n)
        {
            const auto& op = ops[opIdx++];
            if (op.on) eng.noteOn(op.note, op.vel);
            else       eng.noteOff(op.note);
        }

        eng.processBlock(outL.data() + pos, outR.data() + pos, n, bpm);
    }

    writeWav16Stereo(outPath, outL, outR, kSR);
    std::cout << "Rendered " << outPath << " (" << basePatch.name << ", " << (totalSamples / kSR) << "s)\n";
}

int main(int argc, char** argv)
{
    const std::string outDir = (argc >= 2) ? argv[1] : ".";
    auto bank = TrancePresets::createFactoryBank();

    // 1. Trans Euro Exprs (Bank A 001) — Iconic 138 BPM Euphoric Trance Lead
    {
        std::vector<NoteEvent> seq = {
            {0.0,0.45,69,115}, {0.5,0.45,72,108}, {1.0,0.70,76,120}, {1.75,0.22,74,100},
            {2.0,0.45,72,112}, {2.5,0.45,71,105}, {3.0,0.90,69,118},
            {4.0,0.45,65,115}, {4.5,0.45,69,108}, {5.0,0.70,72,120}, {5.75,0.22,76,112},
            {6.0,0.45,74,116}, {6.5,0.45,72,108}, {7.0,0.90,71,118},
            {8.0,0.45,67,115}, {8.5,0.45,71,110}, {9.0,0.70,74,122}, {9.75,0.22,76,112},
            {10.0,0.45,79,124},{10.5,0.45,76,114},{11.0,1.40,76,122}
        };
        renderClip(outDir + "/01_trans_euro_exprs.wav", bank[0], seq, 138.0, 15.0, -28, +16);
    }

    // 2. Ferry System F (Bank A 002) — Anthem Supersaw Chords + Hook
    {
        std::vector<NoteEvent> seq;
        auto addChord = [&](double b, double d, std::initializer_list<int> ns, int v) {
            for (int n : ns) seq.push_back({b, d, n, v});
        };
        addChord(0.0, 0.70, {57, 64, 69, 72}, 112);
        addChord(0.75,0.70, {57, 64, 69, 72}, 105);
        addChord(1.5, 0.45, {57, 64, 69, 76}, 118);
        addChord(2.0, 1.40, {53, 60, 65, 72}, 115);
        addChord(4.0, 0.70, {55, 62, 67, 71}, 112);
        addChord(4.75,0.70, {55, 62, 67, 74}, 110);
        addChord(5.5, 0.45, {55, 62, 67, 76}, 118);
        addChord(6.0, 1.60, {57, 64, 69, 76}, 122);
        addChord(8.0, 0.70, {60, 67, 72, 76}, 118);
        addChord(8.75,0.70, {60, 67, 72, 79}, 122);
        addChord(9.5, 2.20, {57, 64, 69, 76}, 120);
        renderClip(outDir + "/02_ferry_system_f.wav", bank[1], seq, 138.0, 15.0, -22, +10);
    }

    // 3. Adagio Strings (Bank A 003) — Lush Uplifting Breakdown Pad
    {
        std::vector<NoteEvent> seq;
        auto addChord = [&](double b, double d, std::initializer_list<int> ns) {
            for (int n : ns) seq.push_back({b, d, n, 104});
        };
        addChord(0.0, 3.8, {45, 57, 60, 64, 69}); // Am
        addChord(4.0, 3.8, {41, 53, 57, 60, 65}); // F
        addChord(8.0, 3.8, {48, 55, 60, 64, 67}); // C
        addChord(12.0,3.2, {43, 55, 59, 62, 67}); // G
        renderClip(outDir + "/03_adagio_strings.wav", bank[2], seq, 134.0, 18.0, -18, +26);
    }

    // 4. PvD For An Angel (Bank A 006) — Classic Trance Pluck Hook
    {
        std::vector<NoteEvent> seq;
        const int mel[24] = {
            69, 72, 76, 72, 69, 72, 76, 79,
            65, 69, 72, 69, 65, 69, 72, 76,
            67, 71, 74, 71, 67, 71, 74, 79
        };
        for (int i = 0; i < 24; ++i)
            seq.push_back({i * 0.5, 0.35, mel[i], (i % 4 == 0) ? 122 : 100});
        renderClip(outDir + "/04_pvd_angel_pluck.wav", bank[5], seq, 138.0, 15.0, -12, +24);
    }

    // 5. Rolling 16th Bs (Bank A 029) — Classic Pumping 16th Trance Rolling Bass
    {
        std::vector<NoteEvent> seq;
        const int roots[4] = {45, 45, 41, 43}; // A1, A1, F1, G1
        for (int bar = 0; bar < 4; ++bar)
        {
            for (int st = 0; st < 16; ++st)
            {
                if (st % 4 == 0) continue; // Off-kick rolling 16th trance groove! (- x x x)
                const int n = roots[bar] + ((st == 15) ? 12 : 0);
                const int vel = (st % 4 == 2) ? 120 : 96;
                seq.push_back({bar * 4.0 + st * 0.25, 0.19, n, vel});
            }
        }
        renderClip(outDir + "/05_rolling_16th_bass.wav", bank[28], seq, 138.0, 17.0, -4, +14);
    }

    // 6. Marco V Simulated (Bank B 033) — Dark Metallic Tech-Trance Stab Riff
    {
        std::vector<NoteEvent> seq = {
            {0.0,0.35,57,122},{0.75,0.35,57,112},{1.5,0.45,60,124},{2.25,0.30,57,110},{2.75,0.35,55,118},
            {4.0,0.35,57,122},{4.75,0.35,57,112},{5.5,0.45,63,126},{6.25,0.30,60,115},{6.75,0.45,57,120},
            {8.0,0.35,57,122},{8.75,0.35,57,112},{9.5,0.45,64,126},{10.25,0.30,63,118},{10.75,0.65,60,124}
        };
        renderClip(outDir + "/06_marco_v_tech.wav", bank[32], seq, 140.0, 14.5, -14, +24);
    }

    // 7. 303 Acid Squelch (Bank B 038) — Sizzling 18dB Resonant Acid 303 Line!
    {
        std::vector<NoteEvent> seq;
        const int notes[16] = {45,45,57,45, 48,45,55,45, 52,45,57,60, 45,55,48,43};
        const bool slide[16] = {0,1,0,0, 1,0,0,0, 0,0,1,0, 0,1,0,0};
        for (int rep = 0; rep < 3; ++rep)
        {
            for (int st = 0; st < 16; ++st)
            {
                const double b = rep * 4.0 + st * 0.25;
                const double dur = slide[st] ? 0.30 : 0.16;
                const int vel = (st == 2 || st == 8 || st == 11) ? 127 : 92;
                seq.push_back({b, dur, notes[st], vel});
            }
        }
        renderClip(outDir + "/07_303_acid_squelch.wav", bank[37], seq, 140.0, 14.0, -8, +38);
    }

    // 8. Hard Trance Saw (Bank B 051) — Massive 8-Voice Unison Overdriven Anthem
    {
        std::vector<NoteEvent> seq = {
            {0.0,0.65,69,124},{0.75,0.65,69,118},{1.5,0.45,72,124},{2.0,0.90,71,122},{3.0,0.90,67,120},
            {4.0,0.65,69,124},{4.75,0.65,72,122},{5.5,0.45,76,127},{6.0,1.70,74,126},
            {8.0,0.65,72,122},{8.75,0.65,71,120},{9.5,0.45,74,126},{10.0,2.20,76,127}
        };
        renderClip(outDir + "/08_hard_trance_saw.wav", bank[50], seq, 140.0, 15.0, -24, +14);
    }

    return 0;
}
