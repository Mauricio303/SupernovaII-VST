#include "TrancePresets.h"

namespace supernova
{

namespace
{

ProgramPatch makeBase(const char* name, const char* category)
{
    ProgramPatch p;
    p.name = name;
    p.category = category;
    p.voice.progLevel = 112;
    p.voice.vcoDrift = 10;
    p.filter.qNorm = 68;
    p.fx.dryLevel = 127;
    return p;
}

void setOsc(OscParams& o, OscType type, int octOffset, int semiOffset, int fineOffset,
            uint8_t mix, uint8_t pw = 64, uint8_t soften = 0, uint8_t sync = 0)
{
    o.type       = static_cast<uint8_t>(type);
    o.octave     = static_cast<uint8_t>(std::clamp(octOffset + 2, 0, 4));
    o.semitone   = static_cast<uint8_t>(std::clamp(semiOffset + 12, 0, 24));
    o.fineTune   = static_cast<uint8_t>(std::clamp(fineOffset + 64, 0, 127));
    o.mixLevel   = mix;
    o.pulseWidth = pw;
    o.soften     = soften;
    o.sync       = sync;
}

void setAdsr(EnvParams& e, uint8_t a, uint8_t d, uint8_t s, uint8_t r, uint8_t vel = 76)
{
    e.attack = a; e.decay = d; e.sustain = s; e.release = r; e.velocity = vel;
}

void setTranceFX(ProgramPatch& p, uint8_t dist, uint8_t chorus, uint8_t delay, uint8_t reverb,
                 uint8_t delaySync = 9, uint8_t revDecay = 72)
{
    p.fx.distLevel = dist;
    p.fx.chorusLevel = chorus;
    p.fx.chorusType = 0; // Quad Chorus
    p.fx.chorusSpeed = 34;
    p.fx.chorusDepth = 52;
    p.fx.chorusWidth = 108;
    p.fx.delayLevel = delay;
    p.fx.delaySync = delaySync; // 9 = 8th dotted
    p.fx.delayFeedback = 52;
    p.fx.delayHFDamp = 42;
    p.fx.delayRatio = 1; // 1:0.75 stereo ping-pong
    p.fx.delayWidth = 110;
    p.fx.reverbLevel = reverb;
    p.fx.reverbDecay = revDecay;
    p.fx.reverbHFDamp = 44;
    p.fx.reverbType = 14; // Large Plate 1
}

} // namespace

std::vector<ProgramPatch> TrancePresets::createFactoryBank()
{
    std::vector<ProgramPatch> bank;
    bank.reserve(64);

    // =========================================================================
    // BANK A: CLASSIC, EUPHORIC & UPLIFTING TRANCE (001 - 032)
    // =========================================================================

    // 1. Trans Euro Exprs (Signature Supernova II Rack LCD Hero Patch!)
    {
        auto p = makeBase("Trans Euro Exprs", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -14, 118, 92);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +15, 118, 36);
        setOsc(p.oscs[2], OscType::Saw,       1, 0,  +4,  76, 64);
        p.oscs[0].modWidth[0] = 84; // LFO1 liquid phase shimmer
        p.oscs[1].modWidth[1] = 44;
        p.lfo1.type = 2; p.lfo1.speed = 46;
        p.lfo2.type = 2; p.lfo2.speed = 38;
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 86; p.filter.resonance = 34; p.filter.overdrive = 22;
        p.filter.modFreq[2] = 102; // Env2 punchy open
        setAdsr(p.env1, 2, 52, 98, 42, 84);
        setAdsr(p.env2, 1, 56, 38, 48, 86);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 28;
        setTranceFX(p, 12, 62, 58, 52, 9, 76);
        bank.push_back(p);
    }

    // 2. Ferry System F (Out of the Blue / Gouryella Supersaw Anthem Lead)
    {
        auto p = makeBase("Ferry System F", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -22, 122, 98);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +23, 122, 30);
        setOsc(p.oscs[2], OscType::DoubleSaw, 1, 0,  -8,  88, 84);
        p.oscs[0].modWidth[0] = 88; p.oscs[1].modWidth[0] = 40;
        p.lfo1.type = 2; p.lfo1.speed = 54;
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 108; p.filter.resonance = 20; p.filter.overdrive = 18;
        p.filter.modFreq[2] = 88;
        setAdsr(p.env1, 1, 44, 114, 48, 72);
        setAdsr(p.env2, 0, 48, 66, 44, 72);
        p.voice.unisonVoices = 6; p.voice.unisonDetune = 36;
        setTranceFX(p, 10, 74, 62, 60, 9, 82);
        bank.push_back(p);
    }

    // 3. Adagio Strings (Euphoric Uplifting Trance Super-String Pad)
    {
        auto p = makeBase("Adagio Strings", "Trance Pad");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -16, 112, 94, 12);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +16, 112, 34, 12);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  72, 64, 24);
        p.oscs[0].modWidth[0] = 82; p.oscs[1].modWidth[1] = 46;
        p.lfo1.type = 2; p.lfo1.speed = 32;
        p.lfo2.type = 2; p.lfo2.speed = 24;
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 72; p.filter.resonance = 16;
        p.filter.modFreq[2] = 98;
        setAdsr(p.env1, 56, 78, 116, 74, 70);
        setAdsr(p.env2, 64, 82, 82, 72, 70);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 26;
        setTranceFX(p, 0, 82, 46, 86, 9, 98);
        p.fx.reverbType = 15; // Large Plate 2
        bank.push_back(p);
    }

    // 4. Rank1 Airwave (Cutting Detuned Saw Anthem Lead with Pitch Snap)
    {
        auto p = makeBase("Rank1 Airwave", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -18, 124, 96);
        setOsc(p.oscs[1], OscType::Saw,       0, 0, +19, 116, 64);
        setOsc(p.oscs[2], OscType::Square,    1, 0,  +6,  64, 48);
        p.oscs[0].modPitch[3] = 74; // Crisp Env3 attack transient
        p.oscs[1].modPitch[3] = 74;
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 98; p.filter.resonance = 26; p.filter.overdrive = 24;
        p.filter.modFreq[2] = 96;
        setAdsr(p.env1, 0, 42, 108, 38, 76);
        setAdsr(p.env2, 0, 46, 48, 38, 78);
        setAdsr(p.env3, 0, 10, 0, 10, 64);
        p.voice.unisonVoices = 5; p.voice.unisonDetune = 34;
        setTranceFX(p, 16, 64, 60, 56, 9, 78);
        bank.push_back(p);
    }

    // 5. Binary Finary 99 (Classic Piercing 1999 Trance Sequence Lead)
    {
        auto p = makeBase("Binary Finary 99", "Trance Lead");
        setOsc(p.oscs[0], OscType::Saw,       0, 0, -10, 120, 64);
        setOsc(p.oscs[1], OscType::Square,    0, 0, +11, 104, 34);
        setOsc(p.oscs[2], OscType::Saw,       1, 0,  -4,  78, 64);
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 74; p.filter.resonance = 54; p.filter.overdrive = 28;
        p.filter.modFreq[2] = 112;
        setAdsr(p.env1, 0, 48, 64, 34, 88);
        setAdsr(p.env2, 0, 44, 24, 32, 92);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 22;
        setTranceFX(p, 18, 48, 72, 48, 9, 70);
        p.fx.delayFeedback = 66;
        bank.push_back(p);
    }

    // 6. PvD For An Angel (Warm Percussive Trance Pluck/Bell)
    {
        auto p = makeBase("PvD For An Angel", "Trance Pluck");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0,  -8, 116, 86, 14);
        setOsc(p.oscs[1], OscType::Square,    1, 0,  +7,  88, 52, 26);
        setOsc(p.oscs[2], OscType::Saw,       0, 0,  +9,  92, 64, 10);
        p.filter.type = 0; p.filter.slope = 1; p.filter.cutoff = 48; p.filter.resonance = 28;
        p.filter.modFreq[2] = 118;
        setAdsr(p.env1, 0, 48, 14, 44, 92);
        setAdsr(p.env2, 0, 38,  8, 36, 98);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 18;
        setTranceFX(p, 0, 56, 68, 64, 9, 80);
        bank.push_back(p);
    }

    // 7. Tiesto Suburbia (Massive Epic Minor Supersaw Stack)
    {
        auto p = makeBase("Tiesto Suburbia", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -24, 124, 100);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +24, 124,  28);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  86,  64);
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 104; p.filter.resonance = 18; p.filter.overdrive = 20;
        p.filter.modFreq[2] = 90;
        setAdsr(p.env1, 2, 54, 116, 52, 76);
        setAdsr(p.env2, 1, 56, 62, 48, 76);
        p.voice.unisonVoices = 7; p.voice.unisonDetune = 42;
        setTranceFX(p, 12, 72, 62, 68, 9, 88);
        bank.push_back(p);
    }

    // 8. Gouryella Dream (Silky Euphoric PWM Double-Saw Lead)
    {
        auto p = makeBase("Gouryella Dream", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -14, 118, 90, 8);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +14, 118, 38, 8);
        setOsc(p.oscs[2], OscType::Square,    0, 0,   0,  72, 58, 20);
        p.oscs[0].modPitch[0] = 68; // Gentle LFO1 vibrato
        p.oscs[1].modPitch[0] = 68;
        p.lfo1.type = 2; p.lfo1.speed = 68; p.lfo1.delay = 42;
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 96; p.filter.resonance = 22;
        p.filter.modFreq[2] = 94;
        setAdsr(p.env1, 4, 52, 112, 54, 78);
        setAdsr(p.env2, 2, 54, 58, 52, 78);
        p.voice.unisonVoices = 5; p.voice.unisonDetune = 30;
        setTranceFX(p, 0, 76, 64, 72, 9, 86);
        bank.push_back(p);
    }

    // 9. Armin Comm Pad (Atmospheric Evolving Breakdown Pad)
    {
        auto p = makeBase("Armin Comm Pad", "Trance Pad");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -18, 108, 96, 22);
        setOsc(p.oscs[1], OscType::Square,    0, 7, +12,  82, 42, 28); // Fifth layer!
        setOsc(p.oscs[2], OscType::DoubleSaw,-1, 0,  +8,  96, 32, 30);
        p.oscs[1].modWidth[0] = 92;
        p.lfo1.type = 2; p.lfo1.speed = 26;
        p.lfo2.type = 2; p.lfo2.speed = 18;
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 62; p.filter.resonance = 30;
        p.filter.modFreq[1] = 84; p.filter.modFreq[2] = 96;
        setAdsr(p.env1, 68, 86, 118, 84, 68);
        setAdsr(p.env2, 72, 88, 74, 80, 68);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 32;
        setTranceFX(p, 0, 78, 54, 92, 9, 104);
        p.fx.chorusType = 2; // Lush 6-stage Phaser!
        p.fx.chorusSpeed = 24;
        p.fx.chorusDepth = 68;
        bank.push_back(p);
    }

    // 10. Push Universal (Huge Detuned Fifths Anthem Lead)
    {
        auto p = makeBase("Push Universal", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -16, 120, 94);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 7, +14,  96, 34); // Iconic +7 Fifth!
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,  -6,  84, 64);
        p.filter.type = 0; p.filter.slope = 1; p.filter.cutoff = 92; p.filter.resonance = 32; p.filter.overdrive = 26;
        p.filter.modFreq[2] = 96;
        setAdsr(p.env1, 1, 48, 108, 42, 74);
        setAdsr(p.env2, 0, 48, 52, 42, 76);
        p.voice.unisonVoices = 5; p.voice.unisonDetune = 34;
        setTranceFX(p, 18, 60, 62, 58, 9, 80);
        bank.push_back(p);
    }

    // 11. Sasha Xpander (Warm Progressive Trance Analog Chord/Pad)
    {
        auto p = makeBase("Sasha Xpander", "Prog Trance");
        setOsc(p.oscs[0], OscType::Saw,       0, 0, -10, 112, 64, 18);
        setOsc(p.oscs[1], OscType::Square,    0, 0, +10,  96, 46, 22);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,  +4,  78, 64, 26);
        p.lfo2.type = 2; p.lfo2.speed = 28;
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 66; p.filter.resonance = 42; p.filter.overdrive = 14;
        p.filter.modFreq[1] = 80; p.filter.modFreq[2] = 104;
        setAdsr(p.env1, 16, 68, 96, 62, 82);
        setAdsr(p.env2, 14, 64, 46, 58, 86);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 20;
        setTranceFX(p, 6, 66, 62, 68, 9, 84);
        bank.push_back(p);
    }

    // 12. Chicane Saltwtr (Dreamy Ibiza Bell-Pluck)
    {
        auto p = makeBase("Chicane Saltwtr", "Trance Pluck");
        setOsc(p.oscs[0], OscType::Square,    0, 0,  -6, 112, 58, 36);
        setOsc(p.oscs[1], OscType::Saw,       1, 0,  +8,  84, 64, 32);
        setOsc(p.oscs[2], OscType::Square,    0, 7,  -4,  48, 50, 48);
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 52; p.filter.resonance = 22;
        p.filter.modFreq[2] = 116;
        setAdsr(p.env1, 0, 56,  8, 56, 94);
        setAdsr(p.env2, 0, 42,  6, 46, 98);
        p.voice.unisonVoices = 2; p.voice.unisonDetune = 14;
        setTranceFX(p, 0, 62, 74, 76, 9, 92);
        p.fx.delayFeedback = 64;
        bank.push_back(p);
    }

    // 13. Veracocha Carte (Hypnotic Trance Hook Lead)
    {
        auto p = makeBase("Veracocha Carte", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -14, 120, 88);
        setOsc(p.oscs[1], OscType::Saw,       0, 0, +14, 116, 64);
        setOsc(p.oscs[2], OscType::Square,    1, 0,   0,  70, 36);
        p.filter.type = 0; p.filter.slope = 1; p.filter.cutoff = 78; p.filter.resonance = 42; p.filter.overdrive = 22;
        p.filter.modFreq[2] = 110;
        setAdsr(p.env1, 0, 42, 78, 36, 86);
        setAdsr(p.env2, 0, 38, 22, 34, 92);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 26;
        setTranceFX(p, 14, 52, 68, 52, 9, 74);
        bank.push_back(p);
    }

    // 14. Delerium Silence (Ethereal Dual-Filter Formant Pad)
    {
        auto p = makeBase("Delerium Silence", "Trance Pad");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -12, 114, 96, 16);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +12, 114, 32, 16);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,   0,  78, 50, 32);
        p.filter.type = 11; // Special BPF+HPF Dual Formant!
        p.filter.slope = 0; p.filter.cutoff = 70; p.filter.resonance = 46; p.filter.specialWidth = 84;
        p.lfo1.type = 2; p.lfo1.speed = 20;
        p.filter.modFreq[0] = 78;
        p.vocoder.balance = 38; p.vocoder.width = 10;
        setAdsr(p.env1, 66, 82, 118, 82, 70);
        setAdsr(p.env2, 70, 84, 72, 78, 70);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 24;
        setTranceFX(p, 0, 74, 58, 94, 9, 106);
        bank.push_back(p);
    }

    // 15. ATB Pitch Pluck (Classic Pitch-Glide Guitar/Pluck Lead)
    {
        auto p = makeBase("ATB Pitch Pluck", "Trance Pluck");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -6, 116, 64, 14);
        setOsc(p.oscs[1], OscType::Square,    0, 0,  +6,  98, 28, 18);
        setOsc(p.oscs[2], OscType::Saw,       1, 0,   0,  64, 64, 24);
        p.oscs[0].modPitch[3] = 52; // Signature slight pitch scoop up!
        p.oscs[1].modPitch[3] = 52;
        p.filter.type = 0; p.filter.slope = 1; p.filter.cutoff = 56; p.filter.resonance = 26;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 52, 18, 42, 92);
        setAdsr(p.env2, 0, 40, 12, 38, 96);
        setAdsr(p.env3, 0, 22,  0, 16, 64);
        p.voice.polyphony = 0; p.voice.portamentoTime = 28;
        p.voice.unisonVoices = 2; p.voice.unisonDetune = 14;
        setTranceFX(p, 8, 52, 66, 56, 9, 76);
        bank.push_back(p);
    }

    // 16. Cosmic Gate Lead (Aggressive Hard-Uplifting Screamer)
    {
        auto p = makeBase("Cosmic Gate Lead", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -24, 124, 104);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +24, 124,  24);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,   0,  96,  42);
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 96; p.filter.resonance = 38; p.filter.overdrive = 48;
        p.filter.modFreq[2] = 98;
        setAdsr(p.env1, 0, 44, 114, 36, 72);
        setAdsr(p.env2, 0, 42, 54, 34, 76);
        p.voice.unisonVoices = 6; p.voice.unisonDetune = 44;
        setTranceFX(p, 38, 58, 62, 54, 9, 78);
        bank.push_back(p);
    }

    // 17. Solarstone Arp (Sparkling 16th Uplifting Trance Arpeggiator)
    {
        auto p = makeBase("Solarstone Arp", "Trance Arp");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -10, 118, 92);
        setOsc(p.oscs[1], OscType::Saw,       0, 0, +10, 112, 64);
        setOsc(p.oscs[2], OscType::Square,    1, 0,   0,  68, 44, 18);
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 48; p.filter.resonance = 44; p.filter.overdrive = 18;
        p.filter.modFreq[2] = 122;
        setAdsr(p.env1, 0, 36, 12, 28, 90);
        setAdsr(p.env2, 0, 30,  6, 26, 98);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 20;
        p.arp.enabled = true; p.arp.speed = 74; p.arp.sync = 3; p.arp.octaveRange = 1; p.arp.gateTime = 56; p.arp.patternSelect = 1;
        setTranceFX(p, 8, 54, 72, 62, 9, 82);
        bank.push_back(p);
    }

    // 18. A&B Ocean Pluck (Crisp Progressive Trance Pluck)
    {
        auto p = makeBase("A&B Ocean Pluck", "Trance Pluck");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -14, 120, 92);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +14, 120, 36);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  64, 64, 18);
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 40; p.filter.resonance = 26; p.filter.overdrive = 12;
        p.filter.modFreq[2] = 120;
        setAdsr(p.env1, 0, 44,  6, 38, 96);
        setAdsr(p.env2, 0, 34,  4, 34, 102);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 24;
        setTranceFX(p, 0, 58, 66, 62, 9, 80);
        bank.push_back(p);
    }

    // 19. BT Flaming June (Rhythmic 16th Gated Trance Pad)
    {
        auto p = makeBase("BT Flaming June", "Trance Gate");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -16, 118, 94);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +16, 118, 34);
        setOsc(p.oscs[2], OscType::Square,    1, 0,  +4,  74, 48);
        p.lfo1.type = 0; p.lfo1.sync = 4; // Square LFO synced to 16ths!
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 68; p.filter.resonance = 34;
        p.filter.modFreq[0] = 112; // Rhythmic trance gate on filter!
        setAdsr(p.env1, 4, 60, 120, 54, 72);
        setAdsr(p.env2, 4, 60, 64, 52, 72);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 28;
        setTranceFX(p, 0, 68, 66, 74, 9, 86);
        p.fx.panType = 1; p.fx.panSpeed = 84; p.fx.panDepth = 76; // Rhythmic tremolo gate!
        bank.push_back(p);
    }

    // 20. Paul Oakenfold (Goa / Classic Trance Resonant 24dB Lead)
    {
        auto p = makeBase("Paul Oakenfold", "Trance Lead");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -8, 120, 64);
        setOsc(p.oscs[1], OscType::Saw,       0, 0,  +8, 114, 64);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,   0,  72, 32);
        p.lfo2.type = 2; p.lfo2.sync = 10;
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 62; p.filter.resonance = 74; p.filter.overdrive = 34;
        p.filter.modFreq[1] = 84; p.filter.modFreq[2] = 106;
        setAdsr(p.env1, 0, 44, 92, 36, 84);
        setAdsr(p.env2, 0, 40, 28, 36, 88);
        p.voice.polyphony = 0; p.voice.portamentoTime = 22;
        setTranceFX(p, 20, 44, 76, 54, 9, 76);
        p.fx.delayFeedback = 68;
        bank.push_back(p);
    }

    // 21. Nu NRG Dreamland (Ultra-Bright 8-Voice Italian Uplifting Supersaw)
    {
        auto p = makeBase("Nu NRG Dreamland", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -26, 124, 102);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +26, 124,  26);
        setOsc(p.oscs[2], OscType::DoubleSaw, 1, 0,  +6,  92,  86);
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 114; p.filter.resonance = 16; p.filter.overdrive = 22;
        p.filter.modFreq[2] = 86;
        setAdsr(p.env1, 0, 46, 118, 46, 70);
        setAdsr(p.env2, 0, 44, 68, 44, 72);
        p.voice.unisonVoices = 8; p.voice.unisonDetune = 46;
        setTranceFX(p, 14, 72, 64, 64, 9, 86);
        p.fx.eqTreble = 86;
        bank.push_back(p);
    }

    // 22. Super8 Euphoria (Warm Detuned Trance Chord Stab)
    {
        auto p = makeBase("Super8 Euphoria", "Trance Stab");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -14, 120, 92);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +14, 120, 36);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  80, 64);
        p.filter.type = 0; p.filter.slope = 1; p.filter.cutoff = 54; p.filter.resonance = 30; p.filter.overdrive = 18;
        p.filter.modFreq[2] = 116;
        setAdsr(p.env1, 0, 50, 22, 42, 92);
        setAdsr(p.env2, 0, 42, 16, 38, 96);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 26;
        setTranceFX(p, 10, 62, 68, 66, 9, 82);
        bank.push_back(p);
    }

    // 23. Thrillseekers (Floating Emotional Synaesthesia Lead)
    {
        auto p = makeBase("Thrillseekers", "Trance Lead");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -12, 116, 88, 14);
        setOsc(p.oscs[1], OscType::Square,    0, 0, +12,  96, 44, 22);
        setOsc(p.oscs[2], OscType::Saw,       1, 0,  -4,  72, 64, 24);
        p.oscs[1].modWidth[0] = 86;
        p.lfo1.type = 2; p.lfo1.speed = 42;
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 88; p.filter.resonance = 24;
        p.filter.modFreq[2] = 98;
        setAdsr(p.env1, 4, 54, 108, 56, 78);
        setAdsr(p.env2, 2, 52, 50, 52, 82);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 24;
        setTranceFX(p, 0, 72, 68, 74, 9, 90);
        bank.push_back(p);
    }

    // 24. Ferry Moonman (Punchy Square/Saw Melodic Hook)
    {
        auto p = makeBase("Ferry Moonman", "Trance Lead");
        setOsc(p.oscs[0], OscType::Square,    0, 0, -10, 118, 36);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +10, 114, 90);
        setOsc(p.oscs[2], OscType::Saw,       1, 0,  +4,  74, 64);
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 82; p.filter.resonance = 34; p.filter.overdrive = 24;
        p.filter.modFreq[2] = 104;
        setAdsr(p.env1, 0, 44, 88, 36, 84);
        setAdsr(p.env2, 0, 40, 32, 34, 88);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 24;
        setTranceFX(p, 16, 56, 62, 52, 9, 76);
        bank.push_back(p);
    }

    // 25. Energy 52 Cafe (Iconic Cafe del Mar Sync Sequence)
    {
        auto p = makeBase("Energy 52 Cafe", "Trance Seq");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -8, 120, 64, 0, 38);
        setOsc(p.oscs[1], OscType::Saw,       0, 0,  +8, 110, 64, 0, 24);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,   0,  64, 50);
        p.oscs[0].modSync[2] = 96; // Env2 sync sweep!
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 64; p.filter.resonance = 52; p.filter.overdrive = 22;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 42, 44, 34, 88);
        setAdsr(p.env2, 0, 38, 16, 32, 94);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 18;
        setTranceFX(p, 14, 48, 74, 56, 9, 76);
        bank.push_back(p);
    }

    // 26. Gated Trance Pad (Synced 16th Stutter Pad)
    {
        auto p = makeBase("Gated Trance Pad", "Trance Gate");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -18, 114, 96);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +18, 114, 32);
        setOsc(p.oscs[2], OscType::Saw,       1, 0,   0,  72, 64);
        p.filter.type = 0; p.filter.slope = 1; p.filter.cutoff = 82; p.filter.resonance = 28;
        p.filter.modFreq[2] = 94;
        setAdsr(p.env1, 0, 32, 16, 20, 74);
        setAdsr(p.env2, 0, 28, 10, 20, 78);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 30;
        p.arp.enabled = true; p.arp.speed = 74; p.arp.sync = 3; p.arp.octaveRange = 0; p.arp.gateTime = 44; p.arp.patternSelect = 1;
        setTranceFX(p, 0, 72, 66, 78, 9, 88);
        bank.push_back(p);
    }

    // 27. Euphoric PianoLd (FM-Bell + Saw Breakdown Anthem)
    {
        auto p = makeBase("Euphoric PianoLd", "Trance Keys");
        setOsc(p.oscs[0], OscType::Square,    0, 0,  -4, 116, 56, 38);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0,  +8,  92, 86, 16);
        setOsc(p.oscs[2], OscType::Square,    1, 0,   0,  56, 50, 74);
        p.fm1x3 = true; p.ring1x3.mixLevel = 34; // Subtle glassy FM chime!
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 72; p.filter.resonance = 16;
        p.filter.modFreq[2] = 104;
        setAdsr(p.env1, 0, 62, 34, 54, 96);
        setAdsr(p.env2, 0, 48, 20, 46, 98);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 14;
        setTranceFX(p, 0, 64, 58, 76, 9, 88);
        bank.push_back(p);
    }

    // 28. Ibiza Dawn Pad (Warm Wide Sunset Pad)
    {
        auto p = makeBase("Ibiza Dawn Pad", "Trance Pad");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -14, 108, 92, 24);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +14, 108, 36, 24);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,   0,  86, 50, 48);
        p.lfo1.type = 2; p.lfo1.speed = 22;
        p.filter.type = 0; p.filter.slope = 0; p.filter.cutoff = 58; p.filter.resonance = 22;
        p.filter.modFreq[0] = 76; p.filter.modFreq[2] = 92;
        setAdsr(p.env1, 74, 88, 120, 88, 66);
        setAdsr(p.env2, 76, 88, 78, 84, 66);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 26;
        setTranceFX(p, 0, 82, 54, 96, 10, 108);
        bank.push_back(p);
    }

    // 29. Rolling 16th Bs (Classic Pumping Trance Rolling Bassline)
    {
        auto p = makeBase("Rolling 16th Bs", "Trance Bass");
        setOsc(p.oscs[0], OscType::Saw,      -1, 0,  -4, 124, 64);
        setOsc(p.oscs[1], OscType::Saw,      -1, 0,  +5, 114, 64);
        setOsc(p.oscs[2], OscType::Square,   -2, 0,   0,  96, 50, 32); // Tight sub foundation
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 30; p.filter.resonance = 34; p.filter.overdrive = 30; p.filter.qNorm = 98;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 36, 22, 16, 86);
        setAdsr(p.env2, 0, 28,  4, 14, 94);
        p.voice.polyphony = 0; // Mono tight bass!
        p.voice.oscStartPhase = 1; // Consistent punchy phase start!
        setTranceFX(p, 16, 0, 0, 0);
        p.fx.eqBass = 84;
        bank.push_back(p);
    }

    // 30. Offbeat Sub Bass (Punchy Classic Offbeat Trance Bass)
    {
        auto p = makeBase("Offbeat Sub Bass", "Trance Bass");
        setOsc(p.oscs[0], OscType::Square,   -1, 0,   0, 120, 50, 42);
        setOsc(p.oscs[1], OscType::Saw,      -1, 0,  +6, 104, 64, 10);
        setOsc(p.oscs[2], OscType::Square,   -2, 0,   0, 102, 50, 58);
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 34; p.filter.resonance = 26; p.filter.overdrive = 24; p.filter.qNorm = 104;
        p.filter.modFreq[2] = 104;
        setAdsr(p.env1, 0, 42, 48, 18, 82);
        setAdsr(p.env2, 0, 32, 10, 18, 88);
        p.voice.polyphony = 0; p.voice.oscStartPhase = 1;
        setTranceFX(p, 12, 0, 0, 0);
        p.fx.eqBass = 90;
        bank.push_back(p);
    }

    // 31. Trance Uplifter (Resonant Noise + Sync Pitch Riser)
    {
        auto p = makeBase("Trance Uplifter", "Trance FX");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,   0,  86, 64, 0, 40);
        setOsc(p.oscs[1], OscType::Saw,       0, 0, +16,  80, 64, 0, 52);
        setOsc(p.oscs[2], OscType::Square,    1, 0,   0,  40, 50);
        p.noise.mixLevel = 114;
        p.oscs[0].modPitch[2] = 112; p.oscs[1].modPitch[2] = 112;
        p.filter.type = 4; // Res BPF
        p.filter.slope = 2; p.filter.cutoff = 24; p.filter.resonance = 86; p.filter.overdrive = 28;
        p.filter.modFreq[2] = 124;
        setAdsr(p.env1, 96, 80, 127, 68, 64);
        setAdsr(p.env2, 104, 90, 127, 68, 64);
        setTranceFX(p, 18, 52, 74, 84, 7, 96);
        bank.push_back(p);
    }

    // 32. Nova Choir Pad (Lush Dual-BPF Formant Choir)
    {
        auto p = makeBase("Nova Choir Pad", "Trance Pad");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -14, 114, 92, 18);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +14, 114, 36, 18);
        setOsc(p.oscs[2], OscType::Saw,       1, 0,   0,  62, 64, 34);
        p.filter.type = 8; // Special BPF+BPF Vocal Formant!
        p.filter.slope = 0; p.filter.cutoff = 68; p.filter.resonance = 52; p.filter.specialWidth = 88;
        p.vocoder.balance = 54; p.vocoder.width = 9;
        setAdsr(p.env1, 62, 82, 120, 78, 70);
        setAdsr(p.env2, 66, 82, 74, 76, 70);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 22;
        setTranceFX(p, 0, 78, 48, 92, 9, 104);
        bank.push_back(p);
    }

    // =========================================================================
    // BANK B: TECH TRANCE, HARD TRANCE & ACID (033 - 064)
    // =========================================================================

    // 33. Marco V Simulated (Iconic Metallic Tech-Trance RingMod/Comb Stab!)
    {
        auto p = makeBase("Marco V Simulated", "Tech Trance");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -8, 116, 64);
        setOsc(p.oscs[1], OscType::Square,    0, 7, +12, 102, 34);
        setOsc(p.oscs[2], OscType::Saw,       1, 3,  +6,  86, 64);
        p.ring1x3.mixLevel = 84; // Metallic Ring Mod grit!
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 66; p.filter.resonance = 56; p.filter.overdrive = 64; p.filter.qNorm = 92;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 38, 28, 24, 92);
        setAdsr(p.env2, 0, 34, 14, 22, 96);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 32;
        setTranceFX(p, 58, 34, 62, 44, 9, 64);
        p.fx.combBoost = 98; p.fx.combFreq = 72; // Signature Tech-Trance Comb bite!
        bank.push_back(p);
    }

    // 34. Mauro Picotto (Lizard/Komodo Driving Tech-Trance Hook)
    {
        auto p = makeBase("Mauro Picotto", "Tech Trance");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -18, 124, 98);
        setOsc(p.oscs[1], OscType::Square,    0, 0, +16, 112, 28);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  94, 64);
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 58; p.filter.resonance = 62; p.filter.overdrive = 56; p.filter.qNorm = 96;
        p.filter.modFreq[2] = 118;
        setAdsr(p.env1, 0, 34, 48, 22, 90);
        setAdsr(p.env2, 0, 30, 12, 22, 96);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 30;
        setTranceFX(p, 48, 36, 58, 42, 7, 58);
        bank.push_back(p);
    }

    // 35. Sander vD Riff (Dirty Distorted FM Tech-Trance Riff)
    {
        auto p = makeBase("Sander vD Riff", "Tech Trance");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -6, 122, 64);
        setOsc(p.oscs[1], OscType::Square,    0, 0,  +8, 108, 36);
        setOsc(p.oscs[2], OscType::Square,    1, 7,   0,  64, 50);
        p.fm1x3 = true; p.ring1x3.mixLevel = 68; // Dirty audio-rate FM edge!
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 62; p.filter.resonance = 48; p.filter.overdrive = 72; p.filter.qNorm = 96;
        p.filter.modFreq[2] = 112;
        setAdsr(p.env1, 0, 36, 42, 20, 88);
        setAdsr(p.env2, 0, 30, 14, 18, 94);
        p.voice.polyphony = 0; p.voice.portamentoTime = 18;
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 26;
        setTranceFX(p, 66, 28, 56, 36, 9, 54);
        bank.push_back(p);
    }

    // 36. Bryan Kearney (140 BPM Relentless Tech-Trance Acid Lead)
    {
        auto p = makeBase("Bryan Kearney", "Tech Trance");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -20, 124, 100);
        setOsc(p.oscs[1], OscType::Saw,       0, 0, +20, 120, 64);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,   0,  92, 30);
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 52; p.filter.resonance = 78; p.filter.overdrive = 68; p.filter.qNorm = 104;
        p.filter.modFreq[2] = 122;
        setAdsr(p.env1, 0, 38, 68, 24, 88);
        setAdsr(p.env2, 0, 34, 18, 22, 96);
        p.voice.polyphony = 0; p.voice.portamentoTime = 24;
        p.voice.unisonVoices = 5; p.voice.unisonDetune = 36;
        setTranceFX(p, 62, 42, 64, 48, 9, 66);
        bank.push_back(p);
    }

    // 37. Marcel Woods (Industrial Metallic FM Stab + Gated Reverb)
    {
        auto p = makeBase("Marcel Woods", "Tech Trance");
        setOsc(p.oscs[0], OscType::Square,    0, 0,  -6, 118, 40);
        setOsc(p.oscs[1], OscType::Saw,       0, 6,  +8, 102, 64); // Tritone industrial tension!
        setOsc(p.oscs[2], OscType::Square,    1, 5,   0,  78, 50);
        p.fm1x3 = true; p.fm2x3 = true;
        p.ring1x3.mixLevel = 76; p.ring2x3.mixLevel = 58;
        p.filter.type = 10; // Special LPF+BPF!
        p.filter.slope = 2; p.filter.cutoff = 68; p.filter.resonance = 58; p.filter.overdrive = 70; p.filter.specialWidth = 94;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 30, 10, 22, 92);
        setAdsr(p.env2, 0, 26,  6, 20, 96);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 28;
        setTranceFX(p, 64, 30, 52, 62, 7, 58);
        p.fx.reverbType = 2; // Gated Gentle Reverb!
        bank.push_back(p);
    }

    // 38. 303 Acid Squelch (Classic High-Resonance 18dB Acid Line)
    {
        auto p = makeBase("303 Acid Squelch", "Acid 303");
        setOsc(p.oscs[0], OscType::Saw,      -1, 0,   0, 126, 64);
        setOsc(p.oscs[1], OscType::Square,   -1, 0,   0,  34, 44);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,   0, 64);
        p.filter.type = 3; // Res LPF
        p.filter.slope = 1; // Classic 18dB/oct 303 diode ladder slope!
        p.filter.cutoff = 30; p.filter.resonance = 96; p.filter.overdrive = 52; p.filter.qNorm = 108;
        p.filter.modFreq[2] = 122;
        setAdsr(p.env1, 0, 42, 34, 18, 92);
        setAdsr(p.env2, 0, 32,  4, 18, 112);
        p.voice.polyphony = 0; p.voice.portamentoTime = 34; p.voice.glideType = 1; // Auto-glide!
        setTranceFX(p, 38, 0, 54, 24, 9, 52);
        bank.push_back(p);
    }

    // 39. 303 Distorted (Screaming Hard-Acid 303 Tech Line)
    {
        auto p = makeBase("303 Distorted", "Acid 303");
        setOsc(p.oscs[0], OscType::Saw,      -1, 0,   0, 126, 64);
        setOsc(p.oscs[1], OscType::Square,   -1, 0,   0,  58, 38);
        setOsc(p.oscs[2], OscType::Saw,       0, 0,   0,   0, 64);
        p.filter.type = 3; p.filter.slope = 1; p.filter.cutoff = 26; p.filter.resonance = 104; p.filter.overdrive = 88; p.filter.qNorm = 114;
        p.filter.modFreq[2] = 126;
        setAdsr(p.env1, 0, 38, 44, 16, 94);
        setAdsr(p.env2, 0, 30,  6, 16, 116);
        p.voice.polyphony = 0; p.voice.portamentoTime = 36; p.voice.glideType = 1;
        setTranceFX(p, 88, 0, 48, 22, 9, 48);
        bank.push_back(p);
    }

    // 40. Tech Hoover (Classic Dominator / Alpha-Juno PWM Pitch Hoover)
    {
        auto p = makeBase("Tech Hoover", "Tech Trance");
        setOsc(p.oscs[0], OscType::Square,    0, 0, -18, 120, 26);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +18, 118, 96);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,  -8,  98, 34);
        p.oscs[0].modWidth[0] = 108; p.oscs[2].modWidth[0] = 98;
        p.oscs[0].modPitch[3] = 36;  p.oscs[1].modPitch[3] = 36; p.oscs[2].modPitch[3] = 36; // Classic pitch bend-up sweep!
        p.lfo1.type = 2; p.lfo1.speed = 66;
        p.filter.type = 0; p.filter.slope = 1; p.filter.cutoff = 96; p.filter.resonance = 34; p.filter.overdrive = 54;
        setAdsr(p.env1, 4, 52, 120, 34, 70);
        setAdsr(p.env3, 0, 46, 0, 30, 64);
        p.voice.polyphony = 0; p.voice.portamentoTime = 42;
        p.voice.unisonVoices = 5; p.voice.unisonDetune = 48;
        setTranceFX(p, 46, 82, 48, 44, 7, 64);
        p.fx.chorusType = 1; // Flanger/Chorus thickness!
        bank.push_back(p);
    }

    // 41. Rave Horn Stab (Huge Hard-Trance / Rave Chord Stab)
    {
        auto p = makeBase("Rave Horn Stab", "Hard Trance");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -16, 120, 96);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 3, +12, 108, 34); // Minor 3rd!
        setOsc(p.oscs[2], OscType::DoubleSaw, 0, 7,  -8, 104, 88); // Perfect 5th -> instant minor rave stab!
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 62; p.filter.resonance = 42; p.filter.overdrive = 58;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 40, 26, 28, 86);
        setAdsr(p.env2, 0, 36, 14, 24, 90);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 36;
        setTranceFX(p, 52, 54, 62, 56, 9, 72);
        bank.push_back(p);
    }

    // 42. Hard Sync Lead (Aggressive Sync Screamer)
    {
        auto p = makeBase("Hard Sync Lead", "Tech Trance");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -8, 124, 64, 0, 56);
        setOsc(p.oscs[1], OscType::Square,    0, 0,  +8, 114, 42, 0, 48);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  78, 64);
        p.oscs[0].modSync[2] = 118; p.oscs[1].modSync[2] = 112;
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 92; p.filter.resonance = 44; p.filter.overdrive = 52;
        p.filter.modFreq[2] = 96;
        setAdsr(p.env1, 0, 44, 104, 34, 82);
        setAdsr(p.env2, 0, 48, 22, 34, 88);
        p.voice.polyphony = 0; p.voice.portamentoTime = 24;
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 24;
        setTranceFX(p, 44, 42, 60, 46, 9, 68);
        bank.push_back(p);
    }

    // 43. FM Metallic Stab (Dark Warehouse Tech Stab)
    {
        auto p = makeBase("FM Metallic Stab", "Tech Trance");
        setOsc(p.oscs[0], OscType::Square,    0, 0,   0, 120, 50, 24);
        setOsc(p.oscs[1], OscType::Saw,       0, 0, +14,  96, 64, 16);
        setOsc(p.oscs[2], OscType::Square,    1, 10,  0,  74, 50, 40);
        p.fm1x3 = true; p.ring1x3.mixLevel = 88;
        p.filter.type = 4; // Res BPF
        p.filter.slope = 2; p.filter.cutoff = 66; p.filter.resonance = 60; p.filter.overdrive = 64;
        p.filter.modFreq[2] = 118;
        setAdsr(p.env1, 0, 28,  8, 22, 94);
        setAdsr(p.env2, 0, 24,  4, 18, 98);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 22;
        setTranceFX(p, 56, 38, 64, 58, 9, 72);
        bank.push_back(p);
    }

    // 44. Tech Roller Bass (Snappy Saturated 16th Tech-Trance Bass)
    {
        auto p = makeBase("Tech Roller Bass", "Tech Bass");
        setOsc(p.oscs[0], OscType::Saw,      -1, 0,  -4, 126, 64);
        setOsc(p.oscs[1], OscType::Square,   -1, 0,  +4, 108, 38);
        setOsc(p.oscs[2], OscType::Square,   -2, 0,   0, 104, 50, 42);
        p.oscs[0].modPitch[3] = 80; // Ultra-snappy transient click!
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 28; p.filter.resonance = 42; p.filter.overdrive = 54; p.filter.qNorm = 112;
        p.filter.modFreq[2] = 118;
        setAdsr(p.env1, 0, 32, 16, 12, 84);
        setAdsr(p.env2, 0, 24,  2, 12, 92);
        setAdsr(p.env3, 0,  6,  0,  6, 64);
        p.voice.polyphony = 0; p.voice.oscStartPhase = 1;
        setTranceFX(p, 38, 0, 0, 0);
        p.fx.eqBass = 88; p.fx.eqTreble = 76;
        bank.push_back(p);
    }

    // 45. Reese Dark Bass (Thick Phasing Neuro/Tech Reese Bass)
    {
        auto p = makeBase("Reese Dark Bass", "Tech Bass");
        setOsc(p.oscs[0], OscType::DoubleSaw,-1, 0, -24, 122, 98);
        setOsc(p.oscs[1], OscType::DoubleSaw,-1, 0, +24, 122, 30);
        setOsc(p.oscs[2], OscType::Square,   -2, 0,   0,  94, 50, 50);
        p.lfo1.type = 2; p.lfo1.speed = 36;
        p.filter.type = 7; // Special LPF+LPF dual moving resonance!
        p.filter.slope = 2; p.filter.cutoff = 48; p.filter.resonance = 52; p.filter.overdrive = 64; p.filter.specialWidth = 86; p.filter.qNorm = 104;
        p.filter.modFreq[0] = 88;
        setAdsr(p.env1, 4, 54, 122, 32, 74);
        p.voice.polyphony = 0; p.voice.portamentoTime = 38;
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 42;
        setTranceFX(p, 58, 48, 0, 18);
        p.fx.chorusType = 2; // Phaser movement
        p.fx.eqBass = 88;
        bank.push_back(p);
    }

    // 46. Acid Arp 140 (Synced 16th Hypnotic Tech-Acid Arpeggio)
    {
        auto p = makeBase("Acid Arp 140", "Acid Arp");
        setOsc(p.oscs[0], OscType::Saw,      -1, 0,   0, 124, 64);
        setOsc(p.oscs[1], OscType::Square,    0, 0,  +6,  86, 32);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,  -6,  72, 64);
        p.filter.type = 3; p.filter.slope = 1; p.filter.cutoff = 36; p.filter.resonance = 88; p.filter.overdrive = 60; p.filter.qNorm = 106;
        p.filter.modFreq[2] = 122;
        setAdsr(p.env1, 0, 34, 12, 18, 92);
        setAdsr(p.env2, 0, 28,  4, 16, 108);
        p.voice.polyphony = 0; p.voice.portamentoTime = 24;
        p.arp.enabled = true; p.arp.speed = 76; p.arp.sync = 3; p.arp.octaveRange = 1; p.arp.gateTime = 52; p.arp.patternSelect = 2;
        setTranceFX(p, 52, 24, 66, 36, 9, 60);
        bank.push_back(p);
    }

    // 47. Psybass Triplet (Ultra-Tight Psy/Tech Triplet Bass)
    {
        auto p = makeBase("Psybass Triplet", "Tech Bass");
        setOsc(p.oscs[0], OscType::Saw,      -1, 0,   0, 126, 64);
        setOsc(p.oscs[1], OscType::Saw,      -2, 0,   0,  48, 64, 48);
        setOsc(p.oscs[2], OscType::Square,   -1, 0,   0,   0, 50);
        p.oscs[0].modPitch[3] = 86; // Laser-tight psy click!
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 24; p.filter.resonance = 48; p.filter.overdrive = 34; p.filter.qNorm = 114;
        p.filter.modFreq[2] = 124;
        setAdsr(p.env1, 0, 26,  8, 10, 82);
        setAdsr(p.env2, 0, 22,  0, 10, 90);
        setAdsr(p.env3, 0,  4,  0,  4, 64);
        p.voice.polyphony = 0; p.voice.oscStartPhase = 1;
        setTranceFX(p, 22, 0, 0, 0);
        p.fx.eqBass = 86;
        bank.push_back(p);
    }

    // 48. RingMod Scream (Gritty Industrial Tech Lead)
    {
        auto p = makeBase("RingMod Scream", "Tech Trance");
        setOsc(p.oscs[0], OscType::Saw,       0, 0, -10, 110, 64);
        setOsc(p.oscs[1], OscType::Square,    0, 0, +10,  96, 32);
        setOsc(p.oscs[2], OscType::Saw,       1, 7,   0,  78, 64);
        p.ring1x3.mixLevel = 116; p.ring2x3.mixLevel = 84;
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 72; p.filter.resonance = 62; p.filter.overdrive = 76;
        p.filter.modFreq[2] = 110;
        setAdsr(p.env1, 0, 44, 92, 30, 82);
        setAdsr(p.env2, 0, 38, 28, 28, 88);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 34;
        setTranceFX(p, 74, 38, 60, 48, 9, 68);
        bank.push_back(p);
    }

    // 49. Comb Screamer (Wild Modulated Comb-Filter Tech Screech)
    {
        auto p = makeBase("Comb Screamer", "Tech Trance");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -18, 120, 96);
        setOsc(p.oscs[1], OscType::Saw,       0, 0, +18, 114, 64, 0, 44);
        setOsc(p.oscs[2], OscType::Square,    1, 0,   0,  72, 28);
        p.filter.type = 5; // Res HPF
        p.filter.slope = 2; p.filter.cutoff = 54; p.filter.resonance = 72; p.filter.overdrive = 72;
        p.filter.modFreq[2] = 108;
        setAdsr(p.env1, 0, 42, 86, 30, 84);
        setAdsr(p.env2, 0, 38, 24, 28, 88);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 36;
        setTranceFX(p, 68, 44, 62, 50, 9, 68);
        p.fx.combBoost = 116; p.fx.combFreq = 82; p.fx.combSpeed = 48; p.fx.combDepth = 74;
        bank.push_back(p);
    }

    // 50. Gated Acid Seq (Rhythmic Gated Acid-Saw Sequence)
    {
        auto p = makeBase("Gated Acid Seq", "Tech Arp");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -8, 122, 64);
        setOsc(p.oscs[1], OscType::Square,    0, 0,  +8, 102, 34);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  80, 64);
        p.lfo1.type = 0; p.lfo1.sync = 4;
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 42; p.filter.resonance = 82; p.filter.overdrive = 60; p.filter.qNorm = 104;
        p.filter.modFreq[0] = 108; p.filter.modFreq[2] = 112;
        setAdsr(p.env1, 0, 44, 94, 24, 84);
        setAdsr(p.env2, 0, 34, 18, 22, 90);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 24;
        setTranceFX(p, 56, 32, 68, 42, 9, 62);
        bank.push_back(p);
    }

    // 51. Hard Trance Saw (Scot Project / Yoji Hyper-Unison Screamer)
    {
        auto p = makeBase("Hard Trance Saw", "Hard Trance");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -28, 126, 104);
        setOsc(p.oscs[1], OscType::DoubleSaw, 0, 0, +28, 126,  22);
        setOsc(p.oscs[2], OscType::DoubleSaw, 1, 0,   0,  98,  88);
        p.filter.type = 3; p.filter.slope = 1; p.filter.cutoff = 106; p.filter.resonance = 34; p.filter.overdrive = 76;
        p.filter.modFreq[2] = 94;
        setAdsr(p.env1, 0, 42, 118, 36, 70);
        setAdsr(p.env2, 0, 38, 60, 34, 72);
        p.voice.unisonVoices = 8; p.voice.unisonDetune = 56;
        setTranceFX(p, 72, 62, 64, 58, 9, 76);
        bank.push_back(p);
    }

    // 52. Sub Kick Bass (Deep Dark Tech Sub Foundation)
    {
        auto p = makeBase("Sub Kick Bass", "Tech Bass");
        setOsc(p.oscs[0], OscType::Square,   -2, 0,   0, 126, 50, 96); // Pure warm sub
        setOsc(p.oscs[1], OscType::Square,   -1, 0,   0,  74, 50, 72);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,   0, 64);
        p.oscs[0].modPitch[3] = 88;
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 36; p.filter.resonance = 16; p.filter.overdrive = 22; p.filter.qNorm = 110;
        setAdsr(p.env1, 0, 46, 58, 22, 82);
        setAdsr(p.env3, 0,  8,  0,  8, 64);
        p.voice.polyphony = 0; p.voice.oscStartPhase = 1;
        setTranceFX(p, 16, 0, 0, 0);
        p.fx.eqBass = 96;
        bank.push_back(p);
    }

    // 53. Dark Tech Pluck (Short Dry Percussive Resonant Pluck)
    {
        auto p = makeBase("Dark Tech Pluck", "Tech Pluck");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,  -8, 120, 64);
        setOsc(p.oscs[1], OscType::Square,    0, 7,  +8,  92, 32);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  68, 64);
        p.filter.type = 4; // Res BPF
        p.filter.slope = 2; p.filter.cutoff = 46; p.filter.resonance = 62; p.filter.overdrive = 44;
        p.filter.modFreq[2] = 118;
        setAdsr(p.env1, 0, 30,  4, 22, 94);
        setAdsr(p.env2, 0, 24,  2, 18, 102);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 22;
        setTranceFX(p, 38, 26, 58, 38, 9, 54);
        bank.push_back(p);
    }

    // 54. Siren FX Riser (Club Tech-Trance Pitch Siren)
    {
        auto p = makeBase("Siren FX Riser", "Tech FX");
        setOsc(p.oscs[0], OscType::Square,    1, 0,  -6, 118, 42);
        setOsc(p.oscs[1], OscType::Saw,       1, 0,  +6, 108, 64);
        setOsc(p.oscs[2], OscType::Square,    0, 0,   0,  64, 50);
        p.lfo1.type = 2; p.lfo1.speed = 62;
        p.oscs[0].modPitch[0] = 98; p.oscs[1].modPitch[0] = 98;
        p.filter.type = 4; p.filter.slope = 2; p.filter.cutoff = 76; p.filter.resonance = 72; p.filter.overdrive = 58;
        setAdsr(p.env1, 10, 60, 124, 58, 64);
        setTranceFX(p, 52, 48, 82, 76, 7, 94);
        p.fx.delayFeedback = 86;
        bank.push_back(p);
    }

    // 55. Noise Sweeper (High-Resonance White Noise Build-Up)
    {
        auto p = makeBase("Noise Sweeper", "Tech FX");
        setOsc(p.oscs[0], OscType::Saw,       0, 0,   0,   0, 64);
        setOsc(p.oscs[1], OscType::Saw,       0, 0,   0,   0, 64);
        setOsc(p.oscs[2], OscType::Saw,       0, 0,   0,   0, 64);
        p.noise.mixLevel = 126;
        p.filter.type = 4; // Res BPF
        p.filter.slope = 2; p.filter.cutoff = 20; p.filter.resonance = 92; p.filter.overdrive = 36;
        p.filter.modFreq[2] = 126;
        setAdsr(p.env1, 90, 80, 127, 66, 64);
        setAdsr(p.env2, 98, 90, 127, 66, 64);
        setTranceFX(p, 24, 60, 70, 82, 7, 94);
        bank.push_back(p);
    }

    // 56. Electro Tech Bs (Dirty PWM Square + Sub Electro Bass)
    {
        auto p = makeBase("Electro Tech Bs", "Tech Bass");
        setOsc(p.oscs[0], OscType::Square,   -1, 0,  -6, 122, 22);
        setOsc(p.oscs[1], OscType::Saw,      -1, 0,  +8, 114, 64);
        setOsc(p.oscs[2], OscType::Square,   -2, 0,   0, 100, 50, 36);
        p.oscs[0].modWidth[0] = 94;
        p.lfo1.type = 2; p.lfo1.speed = 48;
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 42; p.filter.resonance = 54; p.filter.overdrive = 68; p.filter.qNorm = 104;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 40, 62, 18, 86);
        setAdsr(p.env2, 0, 34, 14, 18, 94);
        p.voice.polyphony = 0; p.voice.portamentoTime = 20;
        setTranceFX(p, 62, 24, 0, 14);
        p.fx.eqBass = 84;
        bank.push_back(p);
    }

    // 57. Bleep Tech Seq (Minimal Hypnotic FM Percussion/Bleep)
    {
        auto p = makeBase("Bleep Tech Seq", "Tech Seq");
        setOsc(p.oscs[0], OscType::Square,    1, 0,   0, 118, 50, 84);
        setOsc(p.oscs[1], OscType::Square,    1, 7,   0,  72, 50, 78);
        setOsc(p.oscs[2], OscType::Square,    2, 0,   0,  64, 50, 64);
        p.fm1x3 = true; p.ring1x3.mixLevel = 54;
        p.filter.type = 4; p.filter.slope = 2; p.filter.cutoff = 78; p.filter.resonance = 48; p.filter.overdrive = 26;
        p.filter.modFreq[2] = 104;
        setAdsr(p.env1, 0, 20,  0, 16, 94);
        setAdsr(p.env2, 0, 16,  0, 14, 98);
        setTranceFX(p, 20, 22, 74, 46, 9, 64);
        p.fx.delayFeedback = 72;
        bank.push_back(p);
    }

    // 58. Warehouse Chord (Dark Detuned Dub-Tech Stab)
    {
        auto p = makeBase("Warehouse Chord", "Tech Stab");
        setOsc(p.oscs[0], OscType::Saw,       0, 0, -14, 116, 64, 10);
        setOsc(p.oscs[1], OscType::Saw,       0, 3, +10, 106, 64, 10);
        setOsc(p.oscs[2], OscType::Saw,       0, 7,  -6, 102, 64, 10);
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 42; p.filter.resonance = 56; p.filter.overdrive = 46;
        p.filter.modFreq[2] = 114;
        setAdsr(p.env1, 0, 36, 14, 34, 92);
        setAdsr(p.env2, 0, 32,  8, 28, 98);
        p.voice.unisonVoices = 3; p.voice.unisonDetune = 26;
        setTranceFX(p, 36, 52, 78, 72, 9, 86);
        p.fx.delayFeedback = 76;
        bank.push_back(p);
    }

    // 59. Laser Zap FX (Fast Pitch-Drop Sci-Fi Zap)
    {
        auto p = makeBase("Laser Zap FX", "Tech FX");
        setOsc(p.oscs[0], OscType::Saw,       1, 0,   0, 122, 64);
        setOsc(p.oscs[1], OscType::Square,    1, 0,  +8,  96, 36);
        setOsc(p.oscs[2], OscType::Saw,       0, 0,   0,  64, 64);
        p.oscs[0].modPitch[3] = 126; p.oscs[1].modPitch[3] = 126;
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 84; p.filter.resonance = 68; p.filter.overdrive = 48;
        setAdsr(p.env1, 0, 32,  0, 26, 64);
        setAdsr(p.env3, 0, 24,  0, 20, 64);
        setTranceFX(p, 38, 36, 76, 60, 7, 74);
        p.fx.delayFeedback = 78;
        bank.push_back(p);
    }

    // 60. Distorted Arp (Overdriven 140 BPM Tech-Trance Arp Hook)
    {
        auto p = makeBase("Distorted Arp", "Tech Arp");
        setOsc(p.oscs[0], OscType::DoubleSaw, 0, 0, -16, 122, 96);
        setOsc(p.oscs[1], OscType::Square,    0, 0, +16, 112, 32);
        setOsc(p.oscs[2], OscType::Saw,      -1, 0,   0,  84, 64);
        p.filter.type = 3; p.filter.slope = 2; p.filter.cutoff = 48; p.filter.resonance = 68; p.filter.overdrive = 74; p.filter.qNorm = 102;
        p.filter.modFreq[2] = 120;
        setAdsr(p.env1, 0, 32, 16, 18, 88);
        setAdsr(p.env2, 0, 26,  6, 16, 96);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 30;
        p.arp.enabled = true; p.arp.speed = 76; p.arp.sync = 3; p.arp.octaveRange = 1; p.arp.gateTime = 50; p.arp.patternSelect = 6;
        setTranceFX(p, 68, 34, 62, 44, 9, 64);
        bank.push_back(p);
    }

    // 61. Dark Drone Pad (Menacing Breakdown Tension Drone)
    {
        auto p = makeBase("Dark Drone Pad", "Tech Pad");
        setOsc(p.oscs[0], OscType::DoubleSaw,-1, 0, -22, 116, 98, 12);
        setOsc(p.oscs[1], OscType::DoubleSaw,-1, 1, +20,  92, 30, 16); // Dissonant minor 2nd tension!
        setOsc(p.oscs[2], OscType::Square,   -2, 0,   0,  96, 42, 24);
        p.ring1x3.mixLevel = 46;
        p.lfo1.type = 2; p.lfo1.speed = 18;
        p.filter.type = 7; p.filter.slope = 2; p.filter.cutoff = 48; p.filter.resonance = 58; p.filter.overdrive = 42; p.filter.specialWidth = 92;
        p.filter.modFreq[0] = 88;
        setAdsr(p.env1, 72, 86, 122, 86, 68);
        p.voice.unisonVoices = 4; p.voice.unisonDetune = 38;
        setTranceFX(p, 38, 72, 62, 92, 10, 106);
        p.fx.chorusType = 2; // Deep Phaser
        bank.push_back(p);
    }

    // 62. Vortex Downlift (Filtered Noise + Pitch Drop Impact)
    {
        auto p = makeBase("Vortex Downlift", "Tech FX");
        setOsc(p.oscs[0], OscType::Saw,      -1, 0,  -8,  98, 64);
        setOsc(p.oscs[1], OscType::Square,   -1, 0,  +8,  88, 42);
        setOsc(p.oscs[2], OscType::Saw,      -2, 0,   0,  92, 64);
        p.noise.mixLevel = 118;
        p.oscs[0].modPitch[2] = 118; p.oscs[1].modPitch[2] = 118;
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 18; p.filter.resonance = 78; p.filter.overdrive = 48;
        p.filter.modFreq[2] = 126;
        setAdsr(p.env1, 0, 96, 0, 74, 64);
        setAdsr(p.env2, 0, 92, 0, 70, 64);
        setTranceFX(p, 42, 48, 68, 86, 9, 98);
        bank.push_back(p);
    }

    // 63. Trance SnareRoll (Synthesized Noise+Body Snare Build)
    {
        auto p = makeBase("Trance SnareRoll", "Tech FX");
        setOsc(p.oscs[0], OscType::Square,   -1, 0,   0,  98, 50, 82);
        setOsc(p.oscs[1], OscType::Saw,       0, 0,   0,   0, 64);
        setOsc(p.oscs[2], OscType::Saw,       0, 0,   0,   0, 64);
        p.noise.mixLevel = 124;
        p.oscs[0].modPitch[3] = 98;
        p.filter.type = 2; // HPF crisp snare snap
        p.filter.slope = 0; p.filter.cutoff = 42; p.filter.resonance = 26; p.filter.overdrive = 36;
        setAdsr(p.env1, 0, 28, 0, 20, 88);
        setAdsr(p.env3, 0,  8, 0,  8, 64);
        p.arp.enabled = true; p.arp.speed = 74; p.arp.sync = 3; p.arp.octaveRange = 0; p.arp.gateTime = 42; p.arp.patternSelect = 0;
        setTranceFX(p, 28, 0, 24, 54, 4, 68);
        bank.push_back(p);
    }

    // 64. Init Program (Clean Single Saw Hardware Init)
    {
        auto p = makeBase("Init Program", "Init");
        setOsc(p.oscs[0], OscType::Saw, 0, 0, 0, 118, 64);
        setOsc(p.oscs[1], OscType::Saw, 0, 0, 0,   0, 64);
        setOsc(p.oscs[2], OscType::Saw, 0, 0, 0,   0, 64);
        p.filter.type = 0; p.filter.slope = 2; p.filter.cutoff = 118; p.filter.resonance = 0; p.filter.overdrive = 0;
        setAdsr(p.env1, 1, 40, 127, 24, 64);
        setAdsr(p.env2, 0, 50, 64, 30, 64);
        setAdsr(p.env3, 0, 40,  0, 20, 64);
        p.voice.unisonVoices = 0; p.voice.unisonDetune = 0; p.voice.vcoDrift = 4;
        setTranceFX(p, 0, 0, 0, 0);
        bank.push_back(p);
    }

    return bank;
}

} // namespace supernova
