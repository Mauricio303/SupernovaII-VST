#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <algorithm>
#include <cmath>

namespace supernova
{

enum class OscType : uint8_t
{
    Square    = 0,
    Saw       = 1,
    AudioIn1  = 2,
    AudioIn2  = 3,
    DoubleSaw = 4
};

enum class FilterSlope : uint8_t
{
    dB12 = 0,
    dB18 = 1,
    dB24 = 2
};

enum class FilterType : uint8_t
{
    LPF     = 0,
    BPF     = 1,
    HPF     = 2,
    ResLPF  = 3,
    ResBPF  = 4,
    ResHPF  = 5,
    Notch   = 6,
    LPF_LPF = 7,
    BPF_BPF = 8,
    HPF_HPF = 9,
    LPF_BPF = 10,
    BPF_HPF = 11
};

enum class LfoWave : uint8_t
{
    Square   = 0,
    Saw      = 1,
    Triangle = 2,
    SampleHold = 3
};

enum class ChorusType : uint8_t
{
    QuadChorus    = 0,
    ChorusFlanger = 1,
    Phaser        = 2
};

enum class PanType : uint8_t
{
    Autopan = 0,
    Tremolo = 1,
    LeftToRight = 2,
    RightToLeft = 3
};

// Modulation targets for Oscillators section
enum class OscModDest : uint8_t
{
    Mix = 0,
    Pitch = 1,
    Width = 2,
    Sync = 3,
    Hardness = 4
};

// Modulation sources (front panel buttons)
enum class ModSource : uint8_t
{
    Lfo1 = 0,
    Lfo2 = 1,
    Env2 = 2,
    Env3 = 3,
    Wheel = 4
};

// Oscillator source selection on front panel
enum class OscSourceSelect : uint8_t
{
    Osc1 = 0,
    Osc2 = 1,
    Osc3 = 2,
    Ring1x3 = 3,
    Ring2x3 = 4,
    Noise = 5
};

// Helper: convert 0..127 bipolar (center 64) to -1.0..+1.0
inline float bipolarToFloat(uint8_t v) noexcept
{
    return (static_cast<float>(v) - 64.0f) / 63.0f;
}

inline uint8_t floatToBipolar(float v) noexcept
{
    int iv = static_cast<int>(std::round(v * 63.0f + 64.0f));
    return static_cast<uint8_t>(std::clamp(iv, 0, 127));
}

inline float unipolarToFloat(uint8_t v) noexcept
{
    return static_cast<float>(v) / 127.0f;
}

inline uint8_t floatToUnipolar(float v) noexcept
{
    int iv = static_cast<int>(std::round(v * 127.0f));
    return static_cast<uint8_t>(std::clamp(iv, 0, 127));
}

struct OscParams
{
    uint8_t type       = 1;   // 0=Sq, 1=Saw, 2=In1, 3=In2, 4=DoubleSaw
    uint8_t octave     = 2;   // 0..4 => -2..+2
    uint8_t semitone   = 12;  // 0..24 => -12..+12
    uint8_t fineTune   = 64;  // 0..127 bipolar (-64..+63 cents)
    uint8_t bendRange  = 14;  // 0..24 => -12..+12 (default +2)
    uint8_t manPitch   = 64;  // bipolar
    uint8_t soften     = 0;   // 0=raw hard, 127=softened (Hardness inverted)
    uint8_t pulseWidth = 64;  // 0..127 (center 64 = 50% duty or 0 deg phase shift for DoubleSaw)
    uint8_t sync       = 0;   // 0..127 hard sync virtual slave ratio
    uint8_t keySync    = 0;
    uint8_t syncSkew   = 64;
    uint8_t syncFormant= 64;
    uint8_t mixLevel   = 100; // 0..127

    // Mod depths (bipolar 0..127, 64 = 0)
    // Index by ModSource: 0=Lfo1, 1=Lfo2, 2=Env2, 3=Env3, 4=Wheel
    std::array<uint8_t, 5> modMix      = {64, 64, 64, 64, 64};
    std::array<uint8_t, 5> modPitch    = {64, 64, 64, 64, 64};
    std::array<uint8_t, 5> modWidth    = {64, 64, 64, 64, 64};
    std::array<uint8_t, 5> modSync     = {64, 64, 64, 64, 64};
    std::array<uint8_t, 5> modHardness = {64, 64, 64, 64, 64};

    uint8_t whLfo1Pitch = 64;
    uint8_t atLfo1Pitch = 64;
};

struct AuxMixParams
{
    uint8_t mixLevel = 0;
    std::array<uint8_t, 5> modMix = {64, 64, 64, 64, 64};
};

struct NoiseParams
{
    uint8_t mixLevel = 0;
    uint8_t soften   = 0;
    std::array<uint8_t, 5> modMix      = {64, 64, 64, 64, 64};
    std::array<uint8_t, 5> modHardness = {64, 64, 64, 64, 64};
};

struct FilterParams
{
    uint8_t type         = 0;   // 0..11 (FilterType)
    uint8_t slope        = 2;   // 0=12dB, 1=18dB, 2=24dB
    uint8_t specialWidth = 64;  // 0..127 dual filter spacing
    uint8_t overdrive    = 0;   // 0..127
    uint8_t overdriveCurve = 0;
    uint8_t cutoff       = 115; // 0..127
    uint8_t resonance    = 0;   // 0..127
    uint8_t qNorm        = 64;  // 0..127 Q-Normalisation
    uint8_t tracking     = 64;  // 0..127 bipolar (64=0, 127=100%)
    bool    bypassOscs   = false;

    // Mod depths (bipolar 0..127, 64 = 0): 0=Lfo1, 1=Lfo2, 2=Env2, 3=Env3, 4=Wheel
    std::array<uint8_t, 5> modFreq = {64, 64, 64, 64, 64};
    std::array<uint8_t, 5> modRes  = {64, 64, 64, 64, 64};
    uint8_t atFreq = 64;
    uint8_t atRes  = 64;
};

struct EnvParams
{
    uint8_t attack     = 2;
    uint8_t decay      = 55;
    uint8_t sustain    = 127;
    uint8_t release    = 28;
    uint8_t delay      = 0;
    uint8_t velocity   = 64;   // 0..127 (64 = neutral, 127 = full vel sensitivity)
    uint8_t keyTrack   = 64;   // time key tracking
    uint8_t levelTrack = 64;
    uint8_t levelNote  = 60;
    uint8_t adRepeat   = 0;
    uint8_t sustainTime = 0;
    uint8_t sustainRate = 64;
    uint8_t wheelDepth  = 64;
    uint8_t atDepth     = 64;
};

struct LfoParams
{
    uint8_t type        = 2;   // 0=Sq, 1=Saw, 2=Tri, 3=S/H
    uint8_t speed       = 52;  // 0..127
    uint8_t delay       = 0;   // 0..127
    uint8_t offset      = 64;  // bipolar
    uint8_t sync        = 0;   // 0=Off, 1..34 tempo divisions
    uint8_t trigger     = 0;   // 0=Freewheel, 1=Keysync
    uint8_t delayTrigger= 0;   // 0=Multi, 1=Single
    uint8_t range       = 1;   // 0=Slow, 1=Normal, 2=Fast
    uint8_t soften      = 0;   // slew/soften
    uint8_t fadeMode    = 0;   // 0=In, 1=Out
    uint8_t delayMode   = 0;   // 0=Fade, 1=Gate
    uint8_t speedEnv3   = 64;
    uint8_t speedWheel  = 64;
    uint8_t speedAt     = 64;
};

struct VoiceControlParams
{
    uint8_t portamentoTime  = 0;
    uint8_t glideType       = 0;  // 0=Normal, 1=Auto...
    uint8_t portamentoType  = 0;  // 0=Porta, 1=Gliss
    uint8_t portamentoGlide = 0;  // 0=Linear, 1=Exp
    uint8_t envsTriggering  = 0;  // 0=M/M/M .. 7=S/S/S
    uint8_t progLevel       = 112;
    uint8_t oscTriggerMode  = 0;  // 0=Percussive, 1=Ensemble
    uint8_t polyMode        = 0;
    uint8_t polyphony       = 2;  // 0=Mono, 1=MonoAG, 2=Poly
    uint8_t unisonVoices    = 0;  // 0=Off, 1=On(2), 2..8
    uint8_t unisonDetune    = 24; // 0..127
    uint8_t vcoDrift        = 8;  // 0..127
    uint8_t oscStartPhase   = 0;  // 0=Free, 1..127 phase angle
    uint8_t kbdTranspose    = 64;
};

struct ArpParams
{
    bool    enabled        = false;
    uint8_t speed          = 74;  // 0..127 -> 64..191 BPM (74 = 138 BPM!)
    uint8_t gateTime       = 64;  // 0..127
    uint8_t patternBank    = 0;   // 0=Mono, 1=Poly, 2=User
    uint8_t patternSelect  = 0;   // 0..15 built-in trance/tech patterns
    uint8_t velocityMode   = 0;   // 0=Played, 1=Full, 2=Half, 3=Programmed
    bool    keysync        = true;
    uint8_t noteOrdering   = 0;   // 0=Off/Up, 1=On/Up, 2=Off/Down, 3=On/Down, 4=Off/Played, 5=On/Played
    uint8_t quantize       = 0;
    uint8_t octaveRange    = 1;   // 0..3 => 1..4 octaves
    bool    latch          = false;
    uint8_t latchType      = 0;
    bool    mute           = false;
    uint8_t sync           = 3;   // ArpSync: 3 = 16th note (classic trance!)
};

struct EffectsParams
{
    bool    bypass          = false;
    uint8_t config          = 0;    // 0=D+R+C parallel, 1=D>R>C, etc.
    uint8_t dryLevel        = 127;

    // Distortion
    uint8_t distLevel       = 0;
    uint8_t distWheel       = 64;
    uint8_t distOutLevel    = 100;
    uint8_t distGainComp    = 64;
    uint8_t distCurve       = 0;

    // EQ & Comb Filter
    uint8_t eqBass          = 64;   // bipolar
    uint8_t eqTreble        = 64;   // bipolar
    uint8_t combFreq        = 64;
    uint8_t combBoost       = 64;   // bipolar (64 = off!)
    uint8_t combSpread      = 64;
    uint8_t combSpeed       = 32;
    uint8_t combDepth       = 0;

    // Pan / Tremolo
    uint8_t pan             = 64;   // bipolar center
    uint8_t panSpeed        = 40;
    uint8_t panDepth        = 0;
    uint8_t panType         = 0;    // 0=Autopan, 1=Tremolo, 2=L-R, 3=R-L
    bool    panEffects      = false;

    // Reverb
    uint8_t reverbLevel     = 0;
    uint8_t reverbWheel     = 64;
    uint8_t reverbDecay     = 64;
    uint8_t reverbHFDamp    = 50;
    uint8_t reverbEarlyRef  = 3;
    uint8_t reverbType      = 14;   // Large Plate 1

    // Chorus / Flanger / Phaser
    uint8_t chorusLevel     = 0;
    uint8_t chorusWheel     = 64;
    uint8_t chorusSpeed     = 36;
    uint8_t chorusDepth     = 48;
    uint8_t chorusFeedback  = 64;   // bipolar
    uint8_t chorusType      = 0;    // 0=Quad Chorus, 1=Chorus/Flanger, 2=Phaser
    uint8_t chorusWidth     = 96;

    // Delay
    uint8_t delayLevel      = 0;
    uint8_t delayWheel      = 64;
    uint8_t delayTime       = 64;
    uint8_t delayFeedback   = 48;
    uint8_t delayHFDamp     = 40;
    uint8_t delayRatio      = 1;    // 1 = 1:0.75 stereo ping-pong
    uint8_t delayWidth      = 100;
    uint8_t delaySync       = 9;    // 9 = 8th dotted (classic Trance!)
};

struct VocoderParams
{
    uint8_t balance        = 0;   // 0 = pure synth, 127 = full vocoder/formant resonance
    uint8_t sibilanceLevel = 4;
    uint8_t width          = 8;
    bool    sibilanceNoise = false;
};

struct ProgramPatch
{
    std::string name     = "Init Program";
    std::string category = "Trance Lead";
    uint8_t     categoryId = 0;

    std::array<OscParams, 3> oscs;
    AuxMixParams ring1x3;
    AuxMixParams ring2x3;
    NoiseParams  noise;

    bool fm1x3   = false;
    bool fm2x3   = false;
    bool fmNoise = false;

    FilterParams       filter;
    EnvParams          env1; // Amp
    EnvParams          env2; // Filter / Mod
    EnvParams          env3; // Pitch / Mod
    LfoParams          lfo1;
    LfoParams          lfo2;
    VoiceControlParams voice;
    ArpParams          arp;
    EffectsParams      fx;
    VocoderParams      vocoder;

    ProgramPatch()
    {
        oscs[0].mixLevel = 115;
        oscs[1].mixLevel = 0;
        oscs[2].mixLevel = 0;
        env1.attack = 2; env1.decay = 40; env1.sustain = 127; env1.release = 24;
        env2.attack = 0; env2.decay = 64; env2.sustain = 40;  env2.release = 35;
        env3.attack = 0; env3.decay = 45; env3.sustain = 0;   env3.release = 25;
    }
};

// Tempo sync divisor in beats (quarter notes) for DelaySync / LfoSync (1..34)
inline double syncIndexToBeats(uint8_t syncIndex) noexcept
{
    static constexpr double table[35] = {
        0.0,            // 0 = Off
        1.0 / 12.0,     // 1 = 32nd T
        1.0 / 8.0,      // 2 = 32nd
        1.0 / 6.0,      // 3 = 16th T
        1.0 / 4.0,      // 4 = 16th
        1.0 / 3.0,      // 5 = 8th T
        3.0 / 8.0,      // 6 = 16th .
        1.0 / 2.0,      // 7 = 8th
        2.0 / 3.0,      // 8 = 4th T
        3.0 / 4.0,      // 9 = 8th .  (THE classic Trance dotted-8th!)
        1.0,            // 10 = 4th
        4.0 / 3.0,      // 11 = 2nd T
        1.5,            // 12 = 4th .
        2.0,            // 13 = 2nd
        8.0 / 3.0,      // 14 = 1 Bar T
        3.0,            // 15 = 2nd .
        4.0,            // 16 = 1 Bar
        16.0 / 3.0,     // 17 = 2 Bar T
        6.0,            // 18 = 1 Bar .
        8.0,            // 19 = 2 Bars
        32.0 / 3.0,     // 20 = 4 Bar T
        12.0,           // 21 = 3 Bars
        40.0 / 3.0,     // 22 = 5 Bar T
        16.0,           // 23 = 4 Bars
        18.0,           // 24 = 3 Bar .
        56.0 / 3.0,     // 25 = 7 Bar T
        20.0,           // 26 = 5 Bars
        64.0 / 3.0,     // 27 = 8 Bar T
        24.0,           // 28 = 6 Bars
        28.0,           // 29 = 7 Bars
        30.0,           // 30 = 5 Bar .
        32.0,           // 31 = 8 Bars
        36.0,           // 32 = 6 Bar .
        42.0,           // 33 = 7 Bar .
        48.0            // 34 = 8 Bar .
    };
    return table[std::min<uint8_t>(syncIndex, 34)];
}

} // namespace supernova
