#pragma once

#include "../DSP/SupernovaParams.h"
#include <cstdint>
#include <string>
#include <vector>

namespace supernova
{

class SupernovaSysEx
{
public:
    static constexpr uint8_t kSysExStart      = 0xF0;
    static constexpr uint8_t kSysExEnd        = 0xF7;
    static constexpr uint8_t kNovationManufA  = 0x00;
    static constexpr uint8_t kNovationManufB  = 0x20;
    static constexpr uint8_t kNovationManufC  = 0x29;
    static constexpr uint8_t kNovaFamily      = 0x01;
    static constexpr uint8_t kModelSn1        = 0x20;
    static constexpr uint8_t kModelNova       = 0x21;
    static constexpr uint8_t kModelSn2Kb      = 0x22;
    static constexpr uint8_t kModelNova2Kb    = 0x23;
    static constexpr uint8_t kModelSn2Rack    = 0x24;
    static constexpr uint8_t kMsgProgMain     = 0x00;
    static constexpr uint8_t kMsgProgExt      = 0x1E;

    static constexpr size_t  kProgMainDataLen = 286;
    static constexpr size_t  kProgExtDataLen  = 88;
    static constexpr size_t  kProgDataStart   = 9;
    static constexpr size_t  kProgMainSyxSize = kProgDataStart + kProgMainDataLen + 1; // 296
    static constexpr size_t  kProgExtSyxSize  = kProgDataStart + kProgExtDataLen  + 1; // 98

    // Export a single ProgramPatch as genuine Novation Supernova II Rack SysEx
    // (296-byte ProgMain 0x00 + 98-byte ProgExt 0x1E = 394 bytes total)
    static std::vector<uint8_t> exportSingleProgram(const ProgramPatch& patch,
                                                    uint8_t deviceChannel = 0x7F,
                                                    uint8_t bufferId = 0x08);

    // Export an entire bank of ProgramPatches into one concatenated .syx buffer
    static std::vector<uint8_t> exportBank(const std::vector<ProgramPatch>& patches,
                                           uint8_t deviceChannel = 0x7F);

    // Import one or many ProgramPatches from raw .syx OR Standard MIDI File (.mid) bytes
    // Automatically supports Supernova II Rack/KB, Nova II, Nova, and Supernova I dumps!
    static std::vector<ProgramPatch> importFromBytes(const uint8_t* data, size_t size);

    // Decode a single ProgMain (+ optional ProgExt) directly into a ProgramPatch
    static bool decodeProgramMessages(const uint8_t* mainMsg, size_t mainLen,
                                      const uint8_t* extMsg,  size_t extLen,
                                      ProgramPatch& outPatch);

    // Hardware bit-packing helpers for UnisonVoices (ProgMain byte 238 bits 2-6)
    static uint8_t encodeUnisonBits(uint8_t unisonVoices) noexcept;
    static uint8_t decodeUnisonBits(uint8_t field5Bit) noexcept;
};

} // namespace supernova
