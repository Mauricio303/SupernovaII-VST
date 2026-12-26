#include "SupernovaSysEx.h"

#include <algorithm>
#include <cstring>

namespace supernova
{

namespace
{
inline uint8_t clamp7(uint8_t v) noexcept { return static_cast<uint8_t>(v & 0x7F); }

inline bool isSupportedNovationModel(uint8_t m) noexcept
{
    return m == SupernovaSysEx::kModelSn1   ||
           m == SupernovaSysEx::kModelNova  ||
           m == SupernovaSysEx::kModelSn2Kb ||
           m == SupernovaSysEx::kModelNova2Kb ||
           m == SupernovaSysEx::kModelSn2Rack;
}

inline bool isNovationSysExHeader(const uint8_t* msg, size_t len) noexcept
{
    return len >= 10 &&
           msg[0] == SupernovaSysEx::kSysExStart &&
           msg[1] == SupernovaSysEx::kNovationManufA &&
           msg[2] == SupernovaSysEx::kNovationManufB &&
           msg[3] == SupernovaSysEx::kNovationManufC &&
           msg[4] == SupernovaSysEx::kNovaFamily &&
           isSupportedNovationModel(msg[5]) &&
           msg[len - 1] == SupernovaSysEx::kSysExEnd;
}

std::string readHardwareName(const uint8_t* data, size_t len)
{
    std::string out;
    out.reserve(16);
    const size_t n = std::min<size_t>(16, len);
    for (size_t i = 0; i < n; ++i)
    {
        uint8_t ch = data[i] & 0x7F;
        if (ch == 0x18) ch = ' '; // Hardware name-editor space byte!
        if (ch < 0x20 || ch > 0x7E) ch = ' ';
        out.push_back(static_cast<char>(ch));
    }
    while (!out.empty() && out.back() == ' ')
        out.pop_back();
    if (out.empty())
        out = "SysEx Program";
    return out;
}

void writeHardwareName(uint8_t* data, const std::string& name)
{
    for (size_t i = 0; i < 16; ++i)
    {
        char c = (i < name.size()) ? name[i] : ' ';
        if (c < 0x20 || c > 0x7E) c = '?';
        data[i] = static_cast<uint8_t>(c);
    }
}

uint32_t readVLQ(const uint8_t* data, size_t size, size_t& pos)
{
    uint32_t val = 0;
    for (int i = 0; i < 4 && pos < size; ++i)
    {
        uint8_t b = data[pos++];
        val = (val << 7) | (b & 0x7F);
        if ((b & 0x80) == 0)
            break;
    }
    return val;
}

// Extract all F0 ... F7 SysEx messages from either a raw .syx buffer or a Standard MIDI File (.mid)
std::vector<std::vector<uint8_t>> extractSysExMessages(const uint8_t* data, size_t size)
{
    std::vector<std::vector<uint8_t>> msgs;
    if (!data || size < 10)
        return msgs;

    // Detect Standard MIDI File ("MThd")
    if (size >= 14 && std::memcmp(data, "MThd", 4) == 0)
    {
        size_t pos = 14;
        while (pos + 8 <= size)
        {
            const bool isTrack = (std::memcmp(data + pos, "MTrk", 4) == 0);
            const uint32_t chunkLen = (static_cast<uint32_t>(data[pos + 4]) << 24) |
                                      (static_cast<uint32_t>(data[pos + 5]) << 16) |
                                      (static_cast<uint32_t>(data[pos + 6]) << 8)  |
                                      (static_cast<uint32_t>(data[pos + 7]));
            pos += 8;
            const size_t trackEnd = std::min(size, pos + static_cast<size_t>(chunkLen));
            if (isTrack)
            {
                uint8_t runningStatus = 0;
                while (pos < trackEnd)
                {
                    readVLQ(data, trackEnd, pos); // delta time
                    if (pos >= trackEnd) break;
                    uint8_t status = data[pos];
                    if (status == 0xF0 || status == 0xF7)
                    {
                        ++pos;
                        const uint32_t syxLen = readVLQ(data, trackEnd, pos);
                        if (pos + syxLen <= trackEnd)
                        {
                            std::vector<uint8_t> m;
                            m.reserve(syxLen + 2);
                            if (status == 0xF0) m.push_back(0xF0);
                            m.insert(m.end(), data + pos, data + pos + syxLen);
                            if (m.empty() || m.back() != 0xF7) m.push_back(0xF7);
                            if (m.size() >= 10 && m.front() == 0xF0)
                                msgs.push_back(std::move(m));
                        }
                        pos = std::min(trackEnd, pos + static_cast<size_t>(syxLen));
                        runningStatus = 0;
                    }
                    else if (status == 0xFF)
                    {
                        ++pos;
                        if (pos >= trackEnd) break;
                        ++pos; // meta type
                        const uint32_t metaLen = readVLQ(data, trackEnd, pos);
                        pos = std::min(trackEnd, pos + static_cast<size_t>(metaLen));
                        runningStatus = 0;
                    }
                    else
                    {
                        if (status & 0x80)
                        {
                            runningStatus = status;
                            ++pos;
                        }
                        else
                        {
                            status = runningStatus;
                        }
                        const uint8_t hi = status & 0xF0;
                        if (hi == 0xC0 || hi == 0xD0) pos = std::min(trackEnd, pos + 1);
                        else if (hi >= 0x80 && hi <= 0xE0) pos = std::min(trackEnd, pos + 2);
                        else ++pos;
                    }
                }
            }
            pos = trackEnd;
        }
        return msgs;
    }

    // Raw .syx stream scan
    size_t i = 0;
    while (i < size)
    {
        if (data[i] == 0xF0)
        {
            size_t j = i + 1;
            while (j < size && data[j] != 0xF7)
                ++j;
            if (j < size && data[j] == 0xF7)
            {
                msgs.emplace_back(data + i, data + j + 1);
                i = j + 1;
                continue;
            }
        }
        ++i;
    }
    return msgs;
}
} // namespace

uint8_t SupernovaSysEx::encodeUnisonBits(uint8_t unisonVoices) noexcept
{
    if (unisonVoices == 0)
        return 16; // bit 4 const set, bit 3 off
    const uint8_t count = (unisonVoices <= 2) ? 0 : static_cast<uint8_t>(std::min<uint8_t>(unisonVoices - 2, 6));
    return static_cast<uint8_t>(16 | 8 | count);
}

uint8_t SupernovaSysEx::decodeUnisonBits(uint8_t field5Bit) noexcept
{
    if (((field5Bit >> 3) & 1) == 0)
        return 0;
    const uint8_t count = field5Bit & 0x07;
    return (count == 0) ? 1 : static_cast<uint8_t>(std::min<int>(count + 2, 8));
}

std::vector<uint8_t> SupernovaSysEx::exportSingleProgram(const ProgramPatch& p,
                                                         uint8_t deviceChannel,
                                                         uint8_t bufferId)
{
    std::vector<uint8_t> out;
    out.reserve(kProgMainSyxSize + kProgExtSyxSize);

    // =========================================================================
    // MESSAGE 1: Program Main Dump (0x00, 286 data bytes, 296 total bytes)
    // =========================================================================
    std::vector<uint8_t> mainMsg(kProgMainSyxSize, 0x00);
    mainMsg[0] = kSysExStart;
    mainMsg[1] = kNovationManufA;
    mainMsg[2] = kNovationManufB;
    mainMsg[3] = kNovationManufC;
    mainMsg[4] = kNovaFamily;
    mainMsg[5] = kModelSn2Rack;
    mainMsg[6] = clamp7(deviceChannel);
    mainMsg[7] = kMsgProgMain;
    mainMsg[8] = clamp7(bufferId);
    mainMsg[kProgMainSyxSize - 1] = kSysExEnd;

    uint8_t* d = mainMsg.data() + kProgDataStart;

    writeHardwareName(d, p.name);
    d[16] = clamp7(p.vocoder.balance);
    d[17] = clamp7(p.categoryId);

    // Oscillators 1..3 (34 bytes per oscillator starting at offsets 22, 56, 90)
    for (int i = 0; i < 3; ++i)
    {
        const auto& o = p.oscs[i];
        const size_t base = 22 + static_cast<size_t>(i) * 34;
        d[base + 0]  = clamp7(o.type);
        d[base + 1]  = clamp7(o.octave);
        d[base + 2]  = clamp7(o.semitone);
        d[base + 3]  = clamp7(o.fineTune);
        d[base + 4]  = clamp7(o.bendRange);
        d[base + 5]  = clamp7(o.manPitch);
        d[base + 6]  = clamp7(o.modPitch[4]);    // Wheel
        d[base + 7]  = clamp7(o.modPitch[2]);    // Env2
        d[base + 8]  = clamp7(o.modPitch[3]);    // Env3
        d[base + 9]  = clamp7(o.modPitch[0]);    // LFO1
        d[base + 10] = clamp7(o.modPitch[1]);    // LFO2
        d[base + 11] = clamp7(o.whLfo1Pitch);
        d[base + 12] = clamp7(o.atLfo1Pitch);
        d[base + 13] = clamp7(o.soften);
        d[base + 14] = clamp7(o.modHardness[4]); // Wheel
        d[base + 15] = clamp7(o.modHardness[2]); // Env2
        d[base + 16] = clamp7(o.modHardness[3]); // Env3
        d[base + 17] = clamp7(o.modHardness[0]); // LFO1
        d[base + 18] = clamp7(o.modHardness[1]); // LFO2
        d[base + 19] = clamp7(o.pulseWidth);
        d[base + 20] = clamp7(o.modWidth[4]);    // Wheel
        d[base + 21] = clamp7(o.modWidth[2]);    // Env2
        d[base + 22] = clamp7(o.modWidth[3]);    // Env3
        d[base + 23] = clamp7(o.modWidth[0]);    // LFO1
        d[base + 24] = clamp7(o.modWidth[1]);    // LFO2
        d[base + 25] = clamp7(o.sync);
        d[base + 26] = clamp7(o.modSync[4]);     // Wheel
        d[base + 27] = clamp7(o.modSync[2]);     // Env2
        d[base + 28] = clamp7(o.modSync[3]);     // Env3
        d[base + 29] = clamp7(o.modSync[0]);     // LFO1
        d[base + 30] = clamp7(o.modSync[1]);     // LFO2
        d[base + 31] = clamp7(o.keySync);
        d[base + 32] = clamp7(o.syncSkew);
        d[base + 33] = clamp7(o.syncFormant);
    }

    // Mixer levels & mod depths (offsets 124..159)
    auto writeMixBlock = [&](size_t off, uint8_t level, const std::array<uint8_t, 5>& mods)
    {
        d[off + 0] = clamp7(level);
        d[off + 1] = clamp7(mods[4]); // Wheel
        d[off + 2] = clamp7(mods[2]); // Env2
        d[off + 3] = clamp7(mods[3]); // Env3
        d[off + 4] = clamp7(mods[0]); // LFO1
        d[off + 5] = clamp7(mods[1]); // LFO2
    };
    writeMixBlock(124, p.oscs[0].mixLevel, p.oscs[0].modMix);
    writeMixBlock(130, p.oscs[1].mixLevel, p.oscs[1].modMix);
    writeMixBlock(136, p.oscs[2].mixLevel, p.oscs[2].modMix);
    writeMixBlock(142, p.ring1x3.mixLevel, p.ring1x3.modMix);
    writeMixBlock(148, p.ring2x3.mixLevel, p.ring2x3.modMix);
    writeMixBlock(154, p.noise.mixLevel,   p.noise.modMix);

    // LFO 1 (160..169) & LFO 2 (170..179) & Ranges (180..181)
    auto writeLfo = [&](size_t off, const LfoParams& l)
    {
        d[off + 0] = clamp7(l.delay);
        d[off + 1] = clamp7(l.type);
        d[off + 2] = clamp7(l.offset);
        d[off + 3] = clamp7(l.speed);
        d[off + 4] = clamp7(l.speedEnv3);
        d[off + 5] = clamp7(l.speedWheel);
        d[off + 6] = clamp7(l.speedAt);
        d[off + 7] = clamp7(l.sync);
        d[off + 8] = clamp7(l.trigger);
        d[off + 9] = clamp7(l.delayTrigger);
    };
    writeLfo(160, p.lfo1);
    writeLfo(170, p.lfo2);
    d[180] = clamp7(p.lfo1.range);
    d[181] = clamp7(p.lfo2.range);

    // Envelopes: Env3 (182..187), Env2 (188..193), Env1 (194..200)
    d[182] = clamp7(p.env3.attack);
    d[183] = clamp7(p.env3.decay);
    d[184] = clamp7(p.env3.sustain);
    d[185] = clamp7(p.env3.release);
    d[186] = clamp7(p.env3.velocity);
    d[187] = clamp7(p.env3.delay);

    d[188] = clamp7(p.env2.attack);
    d[189] = clamp7(p.env2.decay);
    d[190] = clamp7(p.env2.sustain);
    d[191] = clamp7(p.env2.release);
    d[192] = clamp7(p.env2.velocity);
    d[193] = clamp7(p.env2.delay);

    d[194] = clamp7(p.env1.attack);
    d[195] = clamp7(p.env1.decay);
    d[196] = clamp7(p.env1.sustain);
    d[197] = clamp7(p.env1.release);
    d[198] = clamp7(p.env1.velocity);
    d[199] = clamp7(p.env1.wheelDepth);
    d[200] = clamp7(p.env1.atDepth);

    // Noise soften & hardness mods (201..206)
    d[201] = clamp7(p.noise.soften);
    d[202] = clamp7(p.noise.modHardness[4]);
    d[203] = clamp7(p.noise.modHardness[2]);
    d[204] = clamp7(p.noise.modHardness[3]);
    d[205] = clamp7(p.noise.modHardness[0]);
    d[206] = clamp7(p.noise.modHardness[1]);

    // Filter (207..230)
    d[207] = clamp7(p.filter.type);
    d[208] = clamp7(p.filter.slope);
    d[209] = static_cast<uint8_t>(((p.filter.specialWidth >> 4) & 0x07) | ((p.vocoder.sibilanceNoise ? 1 : 0) << 4));
    d[210] = clamp7(p.filter.overdrive);
    d[211] = clamp7(p.filter.cutoff);
    d[212] = clamp7(p.filter.modFreq[4]);
    d[213] = clamp7(p.filter.atFreq);
    d[214] = clamp7(p.filter.modFreq[2]);
    d[215] = clamp7(p.filter.modFreq[3]);
    d[216] = clamp7(p.filter.modFreq[0]);
    d[217] = clamp7(p.filter.modFreq[1]);
    d[218] = 64;
    d[219] = 64;
    d[220] = clamp7(p.filter.tracking);
    d[221] = clamp7(p.filter.resonance);
    d[222] = clamp7(p.filter.modRes[4]);
    d[223] = clamp7(p.filter.atRes);
    d[224] = clamp7(p.filter.modRes[2]);
    d[225] = clamp7(p.filter.modRes[3]);
    d[226] = clamp7(p.filter.modRes[0]);
    d[227] = clamp7(p.filter.modRes[1]);
    d[228] = 64;
    d[229] = 64;
    d[230] = clamp7(p.filter.qNorm);

    // Voice control (231..238)
    d[231] = clamp7(p.voice.portamentoTime);
    d[232] = clamp7(p.voice.glideType);
    d[233] = clamp7(p.voice.portamentoType);
    d[234] = clamp7(p.voice.portamentoGlide);
    d[235] = clamp7(p.voice.envsTriggering);
    d[236] = clamp7(p.voice.progLevel);
    d[237] = static_cast<uint8_t>((p.voice.oscTriggerMode & 1) | ((p.voice.polyMode & 1) << 1));
    d[238] = static_cast<uint8_t>((p.voice.polyphony & 0x03) | ((encodeUnisonBits(p.voice.unisonVoices) & 0x1F) << 2));

    // Arpeggiator & Vocoder bits (239..253)
    d[239] = clamp7(p.arp.speed);
    d[240] = clamp7(p.arp.patternBank);
    d[241] = clamp7(p.arp.patternSelect);
    d[242] = clamp7(p.arp.velocityMode);
    d[243] = p.arp.keysync ? 0 : 1; // hardware: 0=On, 1=Off
    d[244] = clamp7(p.arp.noteOrdering);
    d[245] = clamp7(p.arp.quantize);
    d[246] = static_cast<uint8_t>((p.arp.octaveRange & 0x07) | ((p.vocoder.sibilanceLevel & 0x0F) << 3));
    d[247] = p.arp.latch ? 1 : 0;
    d[248] = clamp7(p.arp.latchType);
    d[249] = p.arp.mute ? 1 : 0;
    d[250] = p.arp.enabled ? 0 : 1; // hardware arpEnabled: 0=On, 1=Off
    d[251] = 0;
    d[252] = clamp7(p.arp.sync);
    d[253] = static_cast<uint8_t>((p.vocoder.width & 0x0F) << 2);

    // Effects block (254..285)
    d[254] = clamp7(p.fx.distLevel);
    d[255] = clamp7(p.fx.distWheel);
    d[256] = clamp7(p.fx.eqBass);
    d[257] = clamp7(p.fx.eqTreble);
    d[258] = clamp7(p.fx.combFreq);
    d[259] = clamp7(p.fx.combBoost);
    d[260] = clamp7(p.fx.dryLevel);
    d[261] = clamp7(p.fx.pan);
    d[262] = clamp7(p.fx.panSpeed);
    d[263] = clamp7(p.fx.panDepth);
    d[264] = clamp7(p.fx.panType);
    d[265] = clamp7(p.fx.reverbLevel);
    d[266] = clamp7(p.fx.reverbWheel);
    d[267] = clamp7(p.fx.reverbDecay);
    d[268] = clamp7(p.fx.reverbHFDamp);
    d[269] = static_cast<uint8_t>((p.fx.reverbEarlyRef & 0x07) | ((p.fx.reverbType & 0x0F) << 3));
    d[270] = clamp7(p.fx.chorusLevel);
    d[271] = clamp7(p.fx.chorusWheel);
    d[272] = clamp7(p.fx.chorusSpeed);
    d[273] = clamp7(p.fx.chorusDepth);
    d[274] = clamp7(p.fx.chorusFeedback);
    d[275] = static_cast<uint8_t>((p.fx.chorusType & 0x03) | ((p.fx.panEffects ? 1 : 0) << 4));
    d[276] = clamp7(p.fx.delayLevel);
    d[277] = clamp7(p.fx.delayWheel);
    d[278] = clamp7(p.fx.delayTime);
    d[279] = clamp7(p.fx.delayFeedback);
    d[280] = clamp7(p.fx.delayHFDamp);
    d[281] = clamp7(p.fx.delayRatio);
    d[282] = clamp7(p.fx.delayWidth);
    d[283] = clamp7(p.fx.delaySync);
    d[284] = static_cast<uint8_t>(p.fx.config & 0x1F);
    d[285] = 0;

    // =========================================================================
    // MESSAGE 2: Program Extended Dump (0x1E, 88 data bytes, 98 total bytes)
    // =========================================================================
    std::vector<uint8_t> extMsg(kProgExtSyxSize, 0x00);
    extMsg[0] = kSysExStart;
    extMsg[1] = kNovationManufA;
    extMsg[2] = kNovationManufB;
    extMsg[3] = kNovationManufC;
    extMsg[4] = kNovaFamily;
    extMsg[5] = kModelSn2Rack;
    extMsg[6] = clamp7(deviceChannel);
    extMsg[7] = kMsgProgExt;
    extMsg[8] = clamp7(bufferId);
    extMsg[kProgExtSyxSize - 1] = kSysExEnd;

    uint8_t* e = extMsg.data() + kProgDataStart;
    e[0]  = clamp7(p.lfo1.soften);
    e[1]  = clamp7(p.lfo2.soften);
    e[2]  = clamp7(p.voice.unisonDetune);
    e[3]  = static_cast<uint8_t>((p.fm1x3 ? 1 : 0) |
                                 ((p.fm2x3 ? 1 : 0) << 1) |
                                 ((p.fmNoise ? 1 : 0) << 2) |
                                 ((p.lfo1.fadeMode & 1) << 3) |
                                 ((p.lfo2.fadeMode & 1) << 4) |
                                 ((p.filter.bypassOscs ? 1 : 0) << 5));
    e[4]  = clamp7(p.env1.keyTrack);
    e[5]  = clamp7(p.env2.keyTrack);
    e[6]  = clamp7(p.env3.keyTrack);
    e[7]  = clamp7(p.filter.specialWidth);
    e[8]  = clamp7(p.voice.vcoDrift);
    e[9]  = clamp7(p.voice.kbdTranspose);
    e[13] = clamp7(p.env1.adRepeat);
    e[14] = clamp7(p.env2.adRepeat);
    e[15] = clamp7(p.env3.adRepeat);
    e[16] = clamp7(p.env1.sustainTime);
    e[17] = clamp7(p.env2.sustainTime);
    e[18] = clamp7(p.env3.sustainTime);
    e[19] = clamp7(p.env1.sustainRate);
    e[20] = clamp7(p.env2.sustainRate);
    e[21] = clamp7(p.env3.sustainRate);
    e[22] = clamp7(p.env1.levelTrack);
    e[23] = clamp7(p.env2.levelTrack);
    e[24] = clamp7(p.env3.levelTrack);
    e[25] = clamp7(p.env1.levelNote);
    e[26] = clamp7(p.env2.levelNote);
    e[27] = clamp7(p.env3.levelNote);
    e[28] = clamp7(p.voice.oscStartPhase);
    e[30] = clamp7(p.filter.overdriveCurve);
    e[32] = clamp7(p.arp.gateTime);
    e[56] = static_cast<uint8_t>(p.fx.bypass ? 1 : 0);
    e[58] = clamp7(p.fx.distOutLevel);
    e[59] = clamp7(p.fx.distGainComp);
    e[60] = clamp7(p.fx.distCurve);
    e[63] = clamp7(p.fx.combSpread);
    e[64] = clamp7(p.fx.combSpeed);
    e[65] = clamp7(p.fx.combDepth);
    e[68] = clamp7(p.fx.chorusWidth);
    e[72] = clamp7(p.lfo1.delayMode);
    e[73] = clamp7(p.lfo2.delayMode);

    out.insert(out.end(), mainMsg.begin(), mainMsg.end());
    out.insert(out.end(), extMsg.begin(), extMsg.end());
    return out;
}

std::vector<uint8_t> SupernovaSysEx::exportBank(const std::vector<ProgramPatch>& patches,
                                                uint8_t deviceChannel)
{
    std::vector<uint8_t> bank;
    bank.reserve(patches.size() * (kProgMainSyxSize + kProgExtSyxSize));
    for (const auto& p : patches)
    {
        auto single = exportSingleProgram(p, deviceChannel, 0x08);
        bank.insert(bank.end(), single.begin(), single.end());
    }
    return bank;
}

bool SupernovaSysEx::decodeProgramMessages(const uint8_t* mainMsg, size_t mainLen,
                                           const uint8_t* extMsg,  size_t extLen,
                                           ProgramPatch& p)
{
    if (!mainMsg || !isNovationSysExHeader(mainMsg, mainLen))
        return false;
    if (mainMsg[7] != kMsgProgMain)
        return false;
    if (mainLen < kProgDataStart + kProgMainDataLen + 1)
        return false;

    p = ProgramPatch{};
    const uint8_t* d = mainMsg + kProgDataStart;

    p.name               = readHardwareName(d, 16);
    p.category           = "Imported SysEx";
    p.vocoder.balance    = clamp7(d[16]);
    p.categoryId         = clamp7(d[17]);

    for (int i = 0; i < 3; ++i)
    {
        auto& o = p.oscs[i];
        const size_t base = 22 + static_cast<size_t>(i) * 34;
        o.type           = std::min<uint8_t>(d[base + 0], 4);
        o.octave         = std::min<uint8_t>(d[base + 1], 4);
        o.semitone       = std::min<uint8_t>(d[base + 2], 24);
        o.fineTune       = clamp7(d[base + 3]);
        o.bendRange      = std::min<uint8_t>(d[base + 4], 24);
        o.manPitch       = clamp7(d[base + 5]);
        o.modPitch[4]    = clamp7(d[base + 6]);
        o.modPitch[2]    = clamp7(d[base + 7]);
        o.modPitch[3]    = clamp7(d[base + 8]);
        o.modPitch[0]    = clamp7(d[base + 9]);
        o.modPitch[1]    = clamp7(d[base + 10]);
        o.whLfo1Pitch    = clamp7(d[base + 11]);
        o.atLfo1Pitch    = clamp7(d[base + 12]);
        o.soften         = clamp7(d[base + 13]);
        o.modHardness[4] = clamp7(d[base + 14]);
        o.modHardness[2] = clamp7(d[base + 15]);
        o.modHardness[3] = clamp7(d[base + 16]);
        o.modHardness[0] = clamp7(d[base + 17]);
        o.modHardness[1] = clamp7(d[base + 18]);
        o.pulseWidth     = clamp7(d[base + 19]);
        o.modWidth[4]    = clamp7(d[base + 20]);
        o.modWidth[2]    = clamp7(d[base + 21]);
        o.modWidth[3]    = clamp7(d[base + 22]);
        o.modWidth[0]    = clamp7(d[base + 23]);
        o.modWidth[1]    = clamp7(d[base + 24]);
        o.sync           = clamp7(d[base + 25]);
        o.modSync[4]     = clamp7(d[base + 26]);
        o.modSync[2]     = clamp7(d[base + 27]);
        o.modSync[3]     = clamp7(d[base + 28]);
        o.modSync[0]     = clamp7(d[base + 29]);
        o.modSync[1]     = clamp7(d[base + 30]);
        o.keySync        = clamp7(d[base + 31]);
        o.syncSkew       = clamp7(d[base + 32]);
        o.syncFormant    = clamp7(d[base + 33]);
    }

    auto readMixBlock = [&](size_t off, uint8_t& level, std::array<uint8_t, 5>& mods)
    {
        level   = clamp7(d[off + 0]);
        mods[4] = clamp7(d[off + 1]);
        mods[2] = clamp7(d[off + 2]);
        mods[3] = clamp7(d[off + 3]);
        mods[0] = clamp7(d[off + 4]);
        mods[1] = clamp7(d[off + 5]);
    };
    readMixBlock(124, p.oscs[0].mixLevel, p.oscs[0].modMix);
    readMixBlock(130, p.oscs[1].mixLevel, p.oscs[1].modMix);
    readMixBlock(136, p.oscs[2].mixLevel, p.oscs[2].modMix);
    readMixBlock(142, p.ring1x3.mixLevel, p.ring1x3.modMix);
    readMixBlock(148, p.ring2x3.mixLevel, p.ring2x3.modMix);
    readMixBlock(154, p.noise.mixLevel,   p.noise.modMix);

    auto readLfo = [&](size_t off, LfoParams& l)
    {
        l.delay        = clamp7(d[off + 0]);
        l.type         = d[off + 1] & 0x03;
        l.offset       = clamp7(d[off + 2]);
        l.speed        = clamp7(d[off + 3]);
        l.speedEnv3    = clamp7(d[off + 4]);
        l.speedWheel   = clamp7(d[off + 5]);
        l.speedAt      = clamp7(d[off + 6]);
        l.sync         = std::min<uint8_t>(d[off + 7], 34);
        l.trigger      = d[off + 8] & 0x01;
        l.delayTrigger = d[off + 9] & 0x01;
    };
    readLfo(160, p.lfo1);
    readLfo(170, p.lfo2);
    p.lfo1.range = std::min<uint8_t>(d[180], 2);
    p.lfo2.range = std::min<uint8_t>(d[181], 2);

    p.env3.attack   = clamp7(d[182]);
    p.env3.decay    = clamp7(d[183]);
    p.env3.sustain  = clamp7(d[184]);
    p.env3.release  = clamp7(d[185]);
    p.env3.velocity = clamp7(d[186]);
    p.env3.delay    = clamp7(d[187]);

    p.env2.attack   = clamp7(d[188]);
    p.env2.decay    = clamp7(d[189]);
    p.env2.sustain  = clamp7(d[190]);
    p.env2.release  = clamp7(d[191]);
    p.env2.velocity = clamp7(d[192]);
    p.env2.delay    = clamp7(d[193]);

    p.env1.attack     = clamp7(d[194]);
    p.env1.decay      = clamp7(d[195]);
    p.env1.sustain    = clamp7(d[196]);
    p.env1.release    = clamp7(d[197]);
    p.env1.velocity   = clamp7(d[198]);
    p.env1.wheelDepth = clamp7(d[199]);
    p.env1.atDepth    = clamp7(d[200]);

    p.noise.soften         = clamp7(d[201]);
    p.noise.modHardness[4] = clamp7(d[202]);
    p.noise.modHardness[2] = clamp7(d[203]);
    p.noise.modHardness[3] = clamp7(d[204]);
    p.noise.modHardness[0] = clamp7(d[205]);
    p.noise.modHardness[1] = clamp7(d[206]);

    p.filter.type          = std::min<uint8_t>(d[207], 11);
    p.filter.slope         = std::min<uint8_t>(d[208], 2);
    p.filter.specialWidth  = static_cast<uint8_t>((d[209] & 0x07) << 4);
    p.vocoder.sibilanceNoise = ((d[209] >> 4) & 1) != 0;
    p.filter.overdrive     = clamp7(d[210]);
    p.filter.cutoff        = clamp7(d[211]);
    p.filter.modFreq[4]    = clamp7(d[212]);
    p.filter.atFreq        = clamp7(d[213]);
    p.filter.modFreq[2]    = clamp7(d[214]);
    p.filter.modFreq[3]    = clamp7(d[215]);
    p.filter.modFreq[0]    = clamp7(d[216]);
    p.filter.modFreq[1]    = clamp7(d[217]);
    p.filter.tracking      = clamp7(d[220]);
    p.filter.resonance     = clamp7(d[221]);
    p.filter.modRes[4]     = clamp7(d[222]);
    p.filter.atRes         = clamp7(d[223]);
    p.filter.modRes[2]     = clamp7(d[224]);
    p.filter.modRes[3]     = clamp7(d[225]);
    p.filter.modRes[0]     = clamp7(d[226]);
    p.filter.modRes[1]     = clamp7(d[227]);
    p.filter.qNorm         = clamp7(d[230]);

    p.voice.portamentoTime  = clamp7(d[231]);
    p.voice.glideType       = clamp7(d[232]);
    p.voice.portamentoType  = d[233] & 1;
    p.voice.portamentoGlide = d[234] & 1;
    p.voice.envsTriggering  = d[235] & 7;
    p.voice.progLevel       = clamp7(d[236]);
    p.voice.oscTriggerMode  = d[237] & 1;
    p.voice.polyMode        = (d[237] >> 1) & 1;
    p.voice.polyphony       = d[238] & 0x03;
    p.voice.unisonVoices    = decodeUnisonBits((d[238] >> 2) & 0x1F);

    p.arp.speed             = clamp7(d[239]);
    p.arp.patternBank       = d[240] & 3;
    p.arp.patternSelect     = clamp7(d[241]);
    p.arp.velocityMode      = d[242] & 3;
    p.arp.keysync           = (d[243] == 0);
    p.arp.noteOrdering      = d[244] % 6;
    p.arp.quantize          = d[245] & 7;
    p.arp.octaveRange       = d[246] & 0x03;
    p.vocoder.sibilanceLevel = (d[246] >> 3) & 0x0F;
    p.arp.latch             = (d[247] != 0);
    p.arp.latchType         = d[248] & 1;
    p.arp.mute              = (d[249] & 1) != 0;
    p.arp.enabled           = (d[250] == 0);
    p.arp.sync              = std::min<uint8_t>(d[252], 33);
    p.vocoder.width         = (d[253] >> 2) & 0x0F;

    p.fx.distLevel       = clamp7(d[254]);
    p.fx.distWheel       = clamp7(d[255]);
    p.fx.eqBass          = clamp7(d[256]);
    p.fx.eqTreble        = clamp7(d[257]);
    p.fx.combFreq        = clamp7(d[258]);
    p.fx.combBoost       = clamp7(d[259]);
    p.fx.dryLevel        = clamp7(d[260]);
    p.fx.pan             = clamp7(d[261]);
    p.fx.panSpeed        = clamp7(d[262]);
    p.fx.panDepth        = clamp7(d[263]);
    p.fx.panType         = d[264] & 3;
    p.fx.reverbLevel     = clamp7(d[265]);
    p.fx.reverbWheel     = clamp7(d[266]);
    p.fx.reverbDecay     = clamp7(d[267]);
    p.fx.reverbHFDamp    = clamp7(d[268]);
    p.fx.reverbEarlyRef  = d[269] & 0x07;
    p.fx.reverbType      = (d[269] >> 3) & 0x0F;
    p.fx.chorusLevel     = clamp7(d[270]);
    p.fx.chorusWheel     = clamp7(d[271]);
    p.fx.chorusSpeed     = clamp7(d[272]);
    p.fx.chorusDepth     = clamp7(d[273]);
    p.fx.chorusFeedback  = clamp7(d[274]);
    p.fx.chorusType      = std::min<uint8_t>(d[275] & 0x03, 2);
    p.fx.panEffects      = ((d[275] >> 4) & 1) != 0;
    p.fx.delayLevel      = clamp7(d[276]);
    p.fx.delayWheel      = clamp7(d[277]);
    p.fx.delayTime       = clamp7(d[278]);
    p.fx.delayFeedback   = clamp7(d[279]);
    p.fx.delayHFDamp     = clamp7(d[280]);
    p.fx.delayRatio      = std::min<uint8_t>(d[281], 12);
    p.fx.delayWidth      = clamp7(d[282]);
    p.fx.delaySync       = std::min<uint8_t>(d[283], 34);
    p.fx.config          = d[284] & 0x1F;

    // Apply optional Supernova II Extended Program Dump (0x1E)
    if (extMsg && isNovationSysExHeader(extMsg, extLen) &&
        extMsg[7] == kMsgProgExt && extLen >= kProgDataStart + kProgExtDataLen + 1)
    {
        const uint8_t* e = extMsg + kProgDataStart;
        p.lfo1.soften          = clamp7(e[0]);
        p.lfo2.soften          = clamp7(e[1]);
        p.voice.unisonDetune   = clamp7(e[2]);
        p.fm1x3                = (e[3] & 0x01) != 0;
        p.fm2x3                = (e[3] & 0x02) != 0;
        p.fmNoise              = (e[3] & 0x04) != 0;
        p.lfo1.fadeMode        = (e[3] >> 3) & 1;
        p.lfo2.fadeMode        = (e[3] >> 4) & 1;
        p.filter.bypassOscs    = (e[3] & 0x20) != 0;
        p.env1.keyTrack        = clamp7(e[4]);
        p.env2.keyTrack        = clamp7(e[5]);
        p.env3.keyTrack        = clamp7(e[6]);
        p.filter.specialWidth  = clamp7(e[7]);
        p.voice.vcoDrift       = clamp7(e[8]);
        p.voice.kbdTranspose   = clamp7(e[9]);
        p.env1.adRepeat        = clamp7(e[13]);
        p.env2.adRepeat        = clamp7(e[14]);
        p.env3.adRepeat        = clamp7(e[15]);
        p.env1.sustainTime     = clamp7(e[16]);
        p.env2.sustainTime     = clamp7(e[17]);
        p.env3.sustainTime     = clamp7(e[18]);
        p.env1.sustainRate     = clamp7(e[19]);
        p.env2.sustainRate     = clamp7(e[20]);
        p.env3.sustainRate     = clamp7(e[21]);
        p.env1.levelTrack      = clamp7(e[22]);
        p.env2.levelTrack      = clamp7(e[23]);
        p.env3.levelTrack      = clamp7(e[24]);
        p.env1.levelNote       = clamp7(e[25]);
        p.env2.levelNote       = clamp7(e[26]);
        p.env3.levelNote       = clamp7(e[27]);
        p.voice.oscStartPhase  = clamp7(e[28]);
        p.filter.overdriveCurve = clamp7(e[30]);
        p.arp.gateTime         = clamp7(e[32]);
        p.fx.bypass            = (e[56] & 0x01) != 0;
        p.fx.distOutLevel      = clamp7(e[58]);
        p.fx.distGainComp      = clamp7(e[59]);
        p.fx.distCurve         = clamp7(e[60]);
        p.fx.combSpread        = clamp7(e[63]);
        p.fx.combSpeed         = clamp7(e[64]);
        p.fx.combDepth         = clamp7(e[65]);
        p.fx.chorusWidth       = clamp7(e[68]);
        p.lfo1.delayMode       = e[72] & 1;
        p.lfo2.delayMode       = e[73] & 1;
    }

    return true;
}

std::vector<ProgramPatch> SupernovaSysEx::importFromBytes(const uint8_t* data, size_t size)
{
    std::vector<ProgramPatch> patches;
    auto msgs = extractSysExMessages(data, size);

    for (size_t i = 0; i < msgs.size(); ++i)
    {
        const auto& m = msgs[i];
        if (!isNovationSysExHeader(m.data(), m.size()))
            continue;

        if (m[7] == kMsgProgMain && m.size() >= kProgMainSyxSize)
        {
            const uint8_t* extPtr = nullptr;
            size_t extLen = 0;
            if (i + 1 < msgs.size() &&
                isNovationSysExHeader(msgs[i + 1].data(), msgs[i + 1].size()) &&
                msgs[i + 1][7] == kMsgProgExt)
            {
                extPtr = msgs[i + 1].data();
                extLen = msgs[i + 1].size();
                ++i;
            }

            ProgramPatch patch;
            if (decodeProgramMessages(m.data(), m.size(), extPtr, extLen, patch))
                patches.push_back(std::move(patch));
        }
    }

    return patches;
}

} // namespace supernova
