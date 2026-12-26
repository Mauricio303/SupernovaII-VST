#include "DSP/SupernovaEngine.h"
#include "SysEx/SupernovaSysEx.h"
#include "Presets/TrancePresets.h"

#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>

using namespace supernova;

#define REQUIRE(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[FAIL] " << msg << " (line " << __LINE__ << ")\n"; \
            return 1; \
        } \
    } while (0)

int main(int argc, char** argv)
{
    std::cout << "=== Supernova II Pro-X DSP & Hardware SysEx Verification Suite ===\n";

    // 1. Verify all 64 Factory Trance & Tech Trance Presets
    auto bank = TrancePresets::createFactoryBank();
    REQUIRE(bank.size() == 64, "Factory bank must contain 64 presets");
    REQUIRE(bank[0].name == "Trans Euro Exprs", "Preset 0 must be Trans Euro Exprs");

    SupernovaEngine engine;
    engine.prepare(48000.0);

    std::vector<float> bufL(4096, 0.0f);
    std::vector<float> bufR(4096, 0.0f);

    for (size_t i = 0; i < bank.size(); ++i)
    {
        engine.resetAllNotes();
        engine.setPatch(bank[i]);
        engine.noteOn(60, 110);
        engine.noteOn(64, 105);
        engine.noteOn(67, 100);

        double energy = 0.0;
        float peak = 0.0f;
        for (int blk = 0; blk < 6; ++blk)
        {
            engine.processBlock(bufL.data(), bufR.data(), 4096, 138.0);
            for (int s = 0; s < 4096; ++s)
            {
                REQUIRE(std::isfinite(bufL[s]) && std::isfinite(bufR[s]),
                        "NaN/Inf audio detected in preset " + bank[i].name);
                energy += bufL[s] * bufL[s] + bufR[s] * bufR[s];
                peak = std::max(peak, std::max(std::abs(bufL[s]), std::abs(bufR[s])));
            }
        }
        engine.noteOff(60);
        engine.noteOff(64);
        engine.noteOff(67);
        engine.processBlock(bufL.data(), bufR.data(), 2048, 138.0);

        REQUIRE(energy > 0.01, "Preset produced silence: " + bank[i].name);
        REQUIRE(peak <= 1.25f, "Preset exceeded output limiter headroom: " + bank[i].name);
    }
    std::cout << "[PASS] All 64 Trance & Tech Trance presets render clean, finite, stereo audio.\n";

    // 2. Verify Single Hardware SysEx Export + Byte-Accurate Round-Trip Import
    const auto& hero = bank[32]; // Marco V Simulated (uses RingMod, Comb, Distortion, Overdrive, Unison!)
    auto syx = SupernovaSysEx::exportSingleProgram(hero);
    REQUIRE(syx.size() == SupernovaSysEx::kProgMainSyxSize + SupernovaSysEx::kProgExtSyxSize,
            "Single program SysEx must be 296 + 98 = 394 bytes");
    REQUIRE(syx[0] == 0xF0 && syx[1] == 0x00 && syx[2] == 0x20 && syx[3] == 0x29 &&
            syx[4] == 0x01 && syx[5] == 0x24 && syx[7] == 0x00 && syx[295] == 0xF7,
            "ProgMain SysEx header/footer must match Novation Supernova II Rack hardware");
    REQUIRE(syx[296] == 0xF0 && syx[303] == 0x1E && syx[393] == 0xF7,
            "ProgExt SysEx header/footer must match Novation Supernova II 0x1E dump");

    auto reimported = SupernovaSysEx::importFromBytes(syx.data(), syx.size());
    REQUIRE(reimported.size() == 1, "Single SysEx import must yield 1 patch");
    const auto& r = reimported[0];
    REQUIRE(r.name == hero.name.substr(0, 16), "Patch name mismatch after SysEx round-trip");
    REQUIRE(r.filter.cutoff == hero.filter.cutoff, "Filter cutoff mismatch");
    REQUIRE(r.filter.resonance == hero.filter.resonance, "Filter resonance mismatch");
    REQUIRE(r.filter.overdrive == hero.filter.overdrive, "Filter overdrive mismatch");
    REQUIRE(r.filter.type == hero.filter.type, "Filter type mismatch");
    REQUIRE(r.filter.slope == hero.filter.slope, "Filter slope mismatch");
    REQUIRE(r.voice.unisonVoices == hero.voice.unisonVoices, "Unison voices bit-packing mismatch");
    REQUIRE(r.voice.unisonDetune == hero.voice.unisonDetune, "Unison detune mismatch");
    REQUIRE(r.fx.combBoost == hero.fx.combBoost, "Comb filter boost mismatch");
    REQUIRE(r.fx.distLevel == hero.fx.distLevel, "Distortion level mismatch");
    REQUIRE(r.ring1x3.mixLevel == hero.ring1x3.mixLevel, "RingMod 1x3 level mismatch");
    std::cout << "[PASS] Hardware Supernova II SysEx single program export & import round-trip verified.\n";

    // 3. Verify FM bits & Hardware Name 0x18 space byte decoding
    {
        auto fmPatch = bank[36]; // Marcel Woods (FM1x3 + FM2x3 + Gated Reverb)
        auto fmSyx = SupernovaSysEx::exportSingleProgram(fmPatch);
        // Inject authentic hardware 0x18 name-editor space into byte 6 of name
        fmSyx[SupernovaSysEx::kProgDataStart + 6] = 0x18;
        auto imp = SupernovaSysEx::importFromBytes(fmSyx.data(), fmSyx.size());
        REQUIRE(imp.size() == 1, "FM SysEx import failed");
        REQUIRE(imp[0].name == "Marcel Woods", "Hardware 0x18 space byte must decode to ASCII space");
        REQUIRE(imp[0].fm1x3 && imp[0].fm2x3, "FM1x3/FM2x3 extended dump bits mismatch");
        REQUIRE(imp[0].fx.reverbType == fmPatch.fx.reverbType, "ReverbType bitfield mismatch");
    }
    std::cout << "[PASS] Extended dump FM bits, ReverbType bitfield, and 0x18 hardware space verified.\n";

    // 4. Verify Full 64-Patch Bank Export & Import + SMF (.mid) extraction
    auto bankSyx = SupernovaSysEx::exportBank(bank);
    auto bankImp = SupernovaSysEx::importFromBytes(bankSyx.data(), bankSyx.size());
    REQUIRE(bankImp.size() == 64, "Full bank SysEx import must restore all 64 patches");
    for (size_t i = 0; i < 64; ++i)
        REQUIRE(bankImp[i].name == bank[i].name.substr(0, 16), "Bank patch name mismatch at index " + std::to_string(i));

    // Wrap single SysEx inside a minimal valid Standard MIDI File (.mid) and verify extraction
    {
        std::vector<uint8_t> smf = {
            'M','T','h','d', 0,0,0,6, 0,0, 0,1, 0,96,
            'M','T','r','k', 0,0,0,0
        };
        std::vector<uint8_t> track;
        track.push_back(0x00); // delta 0
        track.push_back(0xF0);
        // VLQ length of syx[1..295] (295 bytes = 0x82 0x27)
        const uint32_t payloadLen = 295;
        track.push_back(static_cast<uint8_t>(0x80 | ((payloadLen >> 7) & 0x7F)));
        track.push_back(static_cast<uint8_t>(payloadLen & 0x7F));
        track.insert(track.end(), syx.begin() + 1, syx.begin() + 296);
        // End of track
        track.push_back(0x00); track.push_back(0xFF); track.push_back(0x2F); track.push_back(0x00);
        const uint32_t tLen = static_cast<uint32_t>(track.size());
        smf[18] = static_cast<uint8_t>((tLen >> 24) & 0xFF);
        smf[19] = static_cast<uint8_t>((tLen >> 16) & 0xFF);
        smf[20] = static_cast<uint8_t>((tLen >> 8) & 0xFF);
        smf[21] = static_cast<uint8_t>(tLen & 0xFF);
        smf.insert(smf.end(), track.begin(), track.end());

        auto midImp = SupernovaSysEx::importFromBytes(smf.data(), smf.size());
        REQUIRE(midImp.size() == 1 && midImp[0].name == hero.name.substr(0, 16),
                "Standard MIDI File (.mid) SysEx extraction failed");
    }
    std::cout << "[PASS] 64-patch bank SysEx & Standard MIDI File (.mid) extraction verified.\n";

    // 5. Verify 48-Voice PRO-X Polyphony Stress Test
    engine.resetAllNotes();
    engine.setPatch(bank[63]); // Init Program (1 voice per note)
    for (int n = 36; n < 36 + 48; ++n)
        engine.noteOn(n, 90);
    REQUIRE(engine.getActiveVoiceCount() == 48, "PRO-X engine must sustain full 48 simultaneous voices");
    engine.processBlock(bufL.data(), bufR.data(), 1024, 138.0);
    std::cout << "[PASS] 48-Voice PRO-X polyphony verified.\n";

    // Optional: export factory bank .syx file if path passed on CLI
    if (argc >= 3 && std::string(argv[1]) == "--export-bank")
    {
        std::ofstream ofs(argv[2], std::ios::binary);
        ofs.write(reinterpret_cast<const char*>(bankSyx.data()), static_cast<std::streamsize>(bankSyx.size()));
        std::cout << "[INFO] Exported 64-preset hardware SysEx bank to " << argv[2]
                  << " (" << bankSyx.size() << " bytes)\n";
    }

    std::cout << "=== ALL TESTS PASSED ===\n";
    return 0;
}
