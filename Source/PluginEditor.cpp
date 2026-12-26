#include "PluginEditor.h"

namespace
{
const char* kFltTypeNames[12]  = { "Low Pass", "Band Pass", "High Pass", "Res LPF", "Res BPF", "Res HPF",
                                   "Notch", "LPF+LPF", "BPF+BPF", "HPF+HPF", "LPF+BPF", "BPF+HPF" };
const char* kLfoWaveNames[4]   = { "Square", "Saw", "Triangle", "S/H" };
const char* kOscSrcNames[6]    = { "Osc 1", "Osc 2", "Osc 3", "1*3 Ring", "2*3 Ring", "Noise" };
const char* kOscDestNames[5]   = { "Mix", "Pitch", "Width", "Sync", "Hardness" };
const char* kModSrcNames[5]    = { "LFO 1", "LFO 2", "Env 2", "Env 3", "Wheel" };
const char* kChorusNames[3]    = { "Quad Chorus", "Flanger", "Phaser" };
const char* kPanNames[4]       = { "Autopan", "Tremolo", "L -> R", "R -> L" };

juce::String formatBipolar(int v)
{
    const int d = v - 64;
    return (d >= 0 ? "+" : "") + juce::String(d);
}

juce::String formatOctSemi(int oct, int semi)
{
    const int o = oct - 2;
    const int s = semi - 12;
    return "Oct " + juce::String(o >= 0 ? "+" : "") + juce::String(o) +
           "  Semi " + juce::String(s >= 0 ? "+" : "") + juce::String(s);
}
} // namespace

SupernovaAudioProcessorEditor::SupernovaAudioProcessorEditor(SupernovaAudioProcessor& p)
    : AudioProcessorEditor(&p),
      proc(p),
      midiKeyboard(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(&laf);

    // ======================== LCD ========================
    addAndMakeVisible(lcd);
    lcd.onClick = [this] { openPresetAndSysExBrowser(); };

    // Optional virtual keyboard (toggled via Power / Find menu)
    midiKeyboard.setKeyWidth(24.0f);
    midiKeyboard.setLowestVisibleKey(36);
    addChildComponent(midiKeyboard);

    // ======================== LEFT STRIP ========================
    setupBtn(bPower, "power on/off", false, false, [this]
    {
        showKeyboard = !showKeyboard;
        midiKeyboard.setVisible(showKeyboard);
        setSize(BaseWidth, showKeyboard ? (BaseHeight + 62) : BaseHeight);
        lcd.showTempParameter("Virtual Keyboard", showKeyboard ? "ON (Audition)" : "OFF (Rack View)");
    });
    setupKnob(kMasterVol, 0, 127, 1, 112, "master volume", [this](double v)
    {
        proc.setMasterVolume(static_cast<float>(v / 127.0));
        lcd.showTempParameter("Master Volume", juce::String(static_cast<int>(v)));
    });
    setupBtn(bInputMenu, "menu", true, false, [this]
    {
        openSysExImportChooser();
    });

    // ======================== GLOBAL BAR ========================
    setupBtn(bPerf, "perf", false, true, [this]
    {
        perfMode = true;
        updateLcdHeader();
        syncUiFromPatch();
    });
    setupBtn(bProg, "prog", false, true, [this]
    {
        perfMode = false;
        updateLcdHeader();
        syncUiFromPatch();
    });
    setupBtn(bFind, "find", false, true, [this] { openPresetAndSysExBrowser(); });
    setupBtn(bGlobal, "global", false, true, [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader("Novation Supernova II Hardware SysEx");
        m.addItem(1, "Import Hardware SysEx / Bank (.syx / .mid)...");
        m.addItem(2, "Export Current Program to Hardware (.syx)...");
        m.addItem(3, "Export Full Bank to Hardware (.syx)...");
        m.addSeparator();
        m.addItem(4, proc.isDemoPlaying() ? "Stop Trance Demo Riff" : "Play Trance Demo Riff");
        m.addItem(5, showKeyboard ? "Hide Virtual MIDI Keyboard" : "Show Virtual MIDI Keyboard");
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bGlobal.get()), [this](int r)
        {
            if (r == 1) openSysExImportChooser();
            else if (r == 2) openSysExExportSingleChooser();
            else if (r == 3) openSysExExportBankChooser();
            else if (r == 4)
            {
                proc.setDemoPlaying(!proc.isDemoPlaying());
                lcd.showTempParameter("Demo Track", proc.isDemoPlaying() ? "Trance Riff ON" : "Stopped");
            }
            else if (r == 5)
            {
                showKeyboard = !showKeyboard;
                midiKeyboard.setVisible(showKeyboard);
                setSize(BaseWidth, showKeyboard ? (BaseHeight + 62) : BaseHeight);
            }
        });
    });
    setupBtn(bCompare, "compare", false, true, [this]
    {
        proc.toggleCompare();
        lcd.showTempParameter("Compare Mode", proc.isCompareActive() ? "Original Patch" : "Edited Buffer");
        syncUiFromPatch();
    });
    setupBtn(bWrite, "write", false, true, [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader("Save / Export Program");
        m.addItem(1, "Overwrite Current Preset Slot");
        m.addItem(2, "Store as New User Preset");
        m.addSeparator();
        m.addItem(3, "Export Single Hardware SysEx (.syx)...");
        m.addItem(4, "Export Full Bank Hardware SysEx (.syx)...");
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bWrite.get()), [this](int r)
        {
            if (r == 1)
            {
                proc.storeCurrentPatchToSlot(proc.getCurrentPresetIndex());
                lcd.showTempParameter("Written to Slot", juce::String(proc.getCurrentPresetIndex() + 1));
            }
            else if (r == 2)
            {
                proc.storeCurrentPatchToSlot(-1);
                lcd.showTempParameter("Stored New Prog", juce::String(proc.getPresetCount()));
            }
            else if (r == 3) openSysExExportSingleChooser();
            else if (r == 4) openSysExExportBankChooser();
        });
    });

    // ======================== ARPEGGIATOR ========================
    setupBtn(bArpMenu, "menu", true, false, [this] { openArpSubMenu(); });
    setupBtn(bArpOnOff, "on/off", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.arp.enabled = !pt.arp.enabled; });
        const auto pt = proc.getPatchCopy();
        lcd.showTempParameter("Arpeggiator", pt.arp.enabled ? "ON (16th Sync)" : "OFF");
        syncUiFromPatch();
    });
    setupBtn(bArpLatch, "latch", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.arp.latch = !pt.arp.latch; });
        lcd.showTempParameter("Arp Latch", proc.getPatchCopy().arp.latch ? "ON" : "OFF");
        syncUiFromPatch();
    });
    setupBtn(bArpMute, "mute", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.arp.mute = !pt.arp.mute; });
        lcd.showTempParameter("Arp Mute", proc.getPatchCopy().arp.mute ? "MUTED" : "ACTIVE");
        syncUiFromPatch();
    });
    setupBtn(bArpKeySync, "key sync", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.arp.keysync = !pt.arp.keysync; });
        lcd.showTempParameter("Arp KeySync", proc.getPatchCopy().arp.keysync ? "ON" : "OFF");
        syncUiFromPatch();
    });
    setupKnob(kArpSpeed, 0, 127, 1, 74, "speed", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.arp.speed = iv; });
        lcd.showTempParameter("Arp Tempo", juce::String(64 + iv) + " BPM");
    });
    setupKnob(kArpGate, 0, 127, 1, 64, "gate time", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.arp.gateTime = iv; });
        lcd.showTempParameter("Arp Gate Time", juce::String(iv));
    });

    // ======================== VOCODER ========================
    setupBtn(bVocMenu, "menu", true, false, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.vocoder.width = static_cast<uint8_t>((pt.vocoder.width + 2) & 15); });
        lcd.showTempParameter("Vocoder Formant", "Width " + juce::String(proc.getPatchCopy().vocoder.width));
    });
    setupKnob(kVocBalance, 0, 127, 1, 0, "balance", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.vocoder.balance = iv; });
        lcd.showTempParameter("Vocoder Balance", juce::String(iv));
    });

    // ======================== LCD NAVIGATION ========================
    setupBtn(bPageUp, "", true, false, [this] { openPresetAndSysExBrowser(); });
    setupBtn(bPageDown, "", true, false, [this]
    {
        proc.setDemoPlaying(!proc.isDemoPlaying());
        lcd.showTempParameter("Demo Audition", proc.isDemoPlaying() ? "Playing Trance!" : "Stopped");
    });
    setupKnob(kDataEnc, 0, 127, 1, 64, "data", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.voice.unisonDetune = iv; });
        lcd.showTempParameter("Unison Detune", juce::String(iv));
    });
    setupKnob(kProgEnc, 0, 63, 1, 0, "prog", [this](double v)
    {
        const int idx = std::clamp(static_cast<int>(std::round(v)), 0, std::max(0, proc.getPresetCount() - 1));
        if (idx != proc.getCurrentPresetIndex())
        {
            proc.loadPresetIndex(idx);
            syncUiFromPatch();
        }
    });
    setupBtn(bBankUp, "", true, true, [this]
    {
        proc.loadPresetIndex(proc.getCurrentPresetIndex() + 32);
        syncUiFromPatch();
    });
    setupBtn(bBankDown, "", true, true, [this]
    {
        proc.loadPresetIndex(proc.getCurrentPresetIndex() - 32);
        syncUiFromPatch();
    });
    setupBtn(bProgUp, "", true, true, [this]
    {
        proc.loadPresetIndex(proc.getCurrentPresetIndex() + 1);
        syncUiFromPatch();
    });
    setupBtn(bProgDown, "", true, true, [this]
    {
        proc.loadPresetIndex(proc.getCurrentPresetIndex() - 1);
        syncUiFromPatch();
    });

    // ======================== PART EDIT (1-8) ========================
    for (int i = 0; i < 8; ++i)
    {
        setupBtn(bParts[i], juce::String(i + 1), false, true, [this, i]
        {
            proc.setActivePart(i);
            lcd.showTempParameter("Part Edit", "Part " + juce::String(i + 1) + " Selected");
            syncUiFromPatch();
        });
    }
    setupBtn(bPartTune, "tune", true, false, [this] { lcd.showTempParameter("Part Tune", "0 Semi  0 Cents"); });
    setupBtn(bPartVel, "velocity", true, false, [this] { lcd.showTempParameter("Velocity Curve", "Normal"); });
    setupBtn(bPartOut, "output", true, false, [this] { lcd.showTempParameter("Part Output", "Master 1 & 2"); });
    setupBtn(bPartPedal, "pedal", true, true, [this] { lcd.showTempParameter("Sustain Pedal", "Enable"); });
    setupBtn(bPartMidi, "midi", true, false, [this] { lcd.showTempParameter("MIDI Channel", "Omni / Ch 1"); });
    setupBtn(bPartPoly, "polyphony", true, false, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.voice.polyphony = static_cast<uint8_t>((pt.voice.polyphony + 1) % 3); });
        const uint8_t m = proc.getPatchCopy().voice.polyphony;
        lcd.showTempParameter("Voice Polyphony", m == 0 ? "Mono" : (m == 1 ? "Mono AG" : "Poly 48v"));
        syncUiFromPatch();
    });
    setupBtn(bPartRange, "range", true, false, [this] { lcd.showTempParameter("Key Range", "C-2  to  G8"); });
    setupBtn(bPartSpecial, "special", true, false, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.voice.vcoDrift = (pt.voice.vcoDrift > 15) ? 6 : 36; });
        lcd.showTempParameter("Analog VCO Drift", juce::String(proc.getPatchCopy().voice.vcoDrift));
    });
    setupBtn(bPartSolo, "solo", false, true, [this]
    {
        const int ap = proc.getActivePart();
        proc.setPartSolo(ap, !proc.isPartSolo(ap));
        lcd.showTempParameter("Part " + juce::String(ap + 1) + " Solo", proc.isPartSolo(ap) ? "SOLO" : "OFF");
        syncUiFromPatch();
    });
    setupBtn(bPartMute, "mute", false, true, [this]
    {
        const int ap = proc.getActivePart();
        proc.setPartMuted(ap, !proc.isPartMuted(ap));
        lcd.showTempParameter("Part " + juce::String(ap + 1) + " Mute", proc.isPartMuted(ap) ? "MUTED" : "ACTIVE");
        syncUiFromPatch();
    });
    setupKnob(kPartLevel, 0, 127, 1, 127, "part level", [this](double v)
    {
        proc.setPartLevel(proc.getActivePart(), static_cast<float>(v / 127.0));
        lcd.showTempParameter("Part Level", juce::String(static_cast<int>(v)));
    });

    // ======================== OSCILLATORS ========================
    setupBtn(bOscMenu, "menu", true, false, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.voice.oscStartPhase = (pt.voice.oscStartPhase == 0) ? 1 : 0; });
        lcd.showTempParameter("Osc Start Phase", proc.getPatchCopy().voice.oscStartPhase ? "Phase Locked" : "Free Running");
    });
    setupBtn(bOscSolo, "solo", true, true, [this]
    {
        if (selectedOscSource < 3)
        {
            const int s = selectedOscSource;
            proc.applyPatchEdit([s](auto& pt)
            {
                for (int i = 0; i < 3; ++i)
                    pt.oscs[i].mixLevel = (i == s) ? 120 : 0;
            });
            lcd.showTempParameter("Osc Solo", juce::String(kOscSrcNames[s]) + " Only");
            syncUiFromPatch();
        }
    });
    setupBtn(bOscCopy, "copy", true, false, [this]
    {
        if (selectedOscSource < 3)
        {
            const int src = selectedOscSource;
            const int dst = (src + 1) % 3;
            proc.applyPatchEdit([src, dst](auto& pt) { pt.oscs[dst] = pt.oscs[src]; });
            lcd.showTempParameter("Osc Copy", "Osc" + juce::String(src + 1) + " -> Osc" + juce::String(dst + 1));
            syncUiFromPatch();
        }
    });
    setupBtn(bOscUnison, "unison", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt)
        {
            if (pt.voice.unisonVoices == 0) pt.voice.unisonVoices = 2;
            else if (pt.voice.unisonVoices < 8) pt.voice.unisonVoices++;
            else pt.voice.unisonVoices = 0;
            if (pt.voice.unisonVoices > 0 && pt.voice.unisonDetune < 16)
                pt.voice.unisonDetune = 28;
        });
        const int u = proc.getPatchCopy().voice.unisonVoices;
        lcd.showTempParameter("Unison Stack", u == 0 ? "OFF" : juce::String(u) + " Voices Stereo");
        syncUiFromPatch();
    });

    const char* oscLabels[6] = { "osc 1", "osc 2", "osc 3", "1*3", "2*3", "noise" };
    for (int i = 0; i < 6; ++i)
    {
        setupBtn(bOscSources[i], oscLabels[i], false, true, [this, i]
        {
            selectedOscSource = i;
            lcd.showTempParameter("Osc Source", kOscSrcNames[i]);
            syncUiFromPatch();
        });
    }

    setupBtn(bWaveSq, "square", false, true, [this]
    {
        if (selectedOscSource < 3)
        {
            const int s = selectedOscSource;
            proc.applyPatchEdit([s](auto& pt) { pt.oscs[s].type = 0; });
            lcd.showTempParameter(juce::String(kOscSrcNames[s]) + " Wave", "Square / Pulse");
            syncUiFromPatch();
        }
    });
    setupBtn(bWaveSaw, "saw", false, true, [this]
    {
        if (selectedOscSource < 3)
        {
            const int s = selectedOscSource;
            proc.applyPatchEdit([s](auto& pt) { pt.oscs[s].type = 1; });
            lcd.showTempParameter(juce::String(kOscSrcNames[s]) + " Wave", "Sawtooth");
            syncUiFromPatch();
        }
    });
    setupBtn(bWaveSpec, "special", false, true, [this]
    {
        if (selectedOscSource < 3)
        {
            const int s = selectedOscSource;
            proc.applyPatchEdit([s](auto& pt) { pt.oscs[s].type = 4; }); // Signature Double Saw!
            lcd.showTempParameter(juce::String(kOscSrcNames[s]) + " Wave", "Double Saw (SN2)");
            syncUiFromPatch();
        }
    });
    setupBtn(bFm1x3, "fm", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.fm1x3 = !pt.fm1x3; });
        lcd.showTempParameter("Osc 1*3 Mode", proc.getPatchCopy().fm1x3 ? "Audio-Rate FM" : "Ring Modulator");
        syncUiFromPatch();
    });
    setupBtn(bFm2x3, "fm", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.fm2x3 = !pt.fm2x3; });
        lcd.showTempParameter("Osc 2*3 Mode", proc.getPatchCopy().fm2x3 ? "Audio-Rate FM" : "Ring Modulator");
        syncUiFromPatch();
    });
    setupBtn(bFmNoise, "fm", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.fmNoise = !pt.fmNoise; });
        lcd.showTempParameter("Noise Mode", proc.getPatchCopy().fmNoise ? "FM Noise" : "Audio Noise");
        syncUiFromPatch();
    });

    setupKnob(kOscOctSemi, -24, 24, 1, 0, "oct/semi", [this](double v)
    {
        if (selectedOscSource < 3)
        {
            const int total = static_cast<int>(std::round(v));
            const int oct = std::clamp((total >= 0 ? (total / 12) : ((total - 11) / 12)), -2, 2);
            const int rem = std::clamp(total - oct * 12, -12, 12);
            const int s = selectedOscSource;
            proc.applyPatchEdit([s, oct, rem](auto& pt)
            {
                pt.oscs[s].octave   = static_cast<uint8_t>(oct + 2);
                pt.oscs[s].semitone = static_cast<uint8_t>(rem + 12);
            });
            lcd.showTempParameter(juce::String(kOscSrcNames[s]) + " Tune", formatOctSemi(oct + 2, rem + 12));
        }
    });
    setupKnob(kOscCents, 0, 127, 1, 64, "cents", [this](double v)
    {
        if (selectedOscSource < 3)
        {
            const int s = selectedOscSource;
            const uint8_t iv = static_cast<uint8_t>(v);
            proc.applyPatchEdit([s, iv](auto& pt) { pt.oscs[s].fineTune = iv; });
            lcd.showTempParameter(juce::String(kOscSrcNames[s]) + " Fine", formatBipolar(iv) + " cents");
        }
    });
    setupBtn(bVoiceMenu, "menu", true, false, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.voice.polyphony = static_cast<uint8_t>((pt.voice.polyphony + 1) % 3); });
        const uint8_t m = proc.getPatchCopy().voice.polyphony;
        lcd.showTempParameter("Voice Mode", m == 0 ? "Mono" : (m == 1 ? "Mono Legato" : "Poly 48 Voices"));
    });
    setupKnob(kPortamento, 0, 127, 1, 0, "portamento", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.voice.portamentoTime = iv; });
        lcd.showTempParameter("Portamento Time", juce::String(iv));
    });

    // Oscillator Modulation Matrix
    const char* destLabels[5] = { "mix", "pitch", "width", "sync", "hardness" };
    for (int i = 0; i < 5; ++i)
    {
        setupBtn(bOscDests[i], destLabels[i], true, true, [this, i]
        {
            selectedOscDest = i;
            lcd.showTempParameter("Osc Mod Dest", kOscDestNames[i]);
            syncUiFromPatch();
        });
    }
    const char* srcLabels[5] = { "lfo 1", "lfo 2", "env 2", "env 3", "wheel" };
    for (int i = 0; i < 5; ++i)
    {
        setupBtn(bOscModSrcs[i], srcLabels[i], true, true, [this, i]
        {
            selectedOscModSrc = i;
            lcd.showTempParameter("Osc Mod Source", kModSrcNames[i]);
            syncUiFromPatch();
        });
    }
    setupKnob(kOscLevel, 0, 127, 1, 100, "level", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        const int s = selectedOscSource;
        const int d = selectedOscDest;
        proc.applyPatchEdit([s, d, iv](auto& pt)
        {
            if (s < 3)
            {
                auto& o = pt.oscs[s];
                if (d == 0) o.mixLevel = iv;
                else if (d == 1) o.manPitch = iv;
                else if (d == 2) o.pulseWidth = iv;
                else if (d == 3) o.sync = iv;
                else if (d == 4) o.soften = static_cast<uint8_t>(127 - iv);
            }
            else if (s == 3) pt.ring1x3.mixLevel = iv;
            else if (s == 4) pt.ring2x3.mixLevel = iv;
            else if (s == 5) { if (d == 4) pt.noise.soften = static_cast<uint8_t>(127 - iv); else pt.noise.mixLevel = iv; }
        });
        lcd.showTempParameter(juce::String(kOscSrcNames[s]) + " " + kOscDestNames[d], juce::String(iv));
    });
    setupKnob(kOscMod, 0, 127, 1, 64, "mod", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        const int s = selectedOscSource;
        const int d = selectedOscDest;
        const int m = selectedOscModSrc;
        proc.applyPatchEdit([s, d, m, iv](auto& pt)
        {
            if (s < 3)
            {
                auto& o = pt.oscs[s];
                if (d == 0) o.modMix[m] = iv;
                else if (d == 1) o.modPitch[m] = iv;
                else if (d == 2) o.modWidth[m] = iv;
                else if (d == 3) o.modSync[m] = iv;
                else if (d == 4) o.modHardness[m] = iv;
            }
            else if (s == 3) pt.ring1x3.modMix[m] = iv;
            else if (s == 4) pt.ring2x3.modMix[m] = iv;
            else if (s == 5) { if (d == 4) pt.noise.modHardness[m] = iv; else pt.noise.modMix[m] = iv; }
        });
        lcd.showTempParameter(juce::String(kModSrcNames[m]) + " -> " + kOscDestNames[d], formatBipolar(iv));
    });

    // ======================== FILTER ========================
    setupBtn(bFltMenu, "menu", true, false, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.filter.tracking = (pt.filter.tracking >= 110) ? 64 : 127; });
        lcd.showTempParameter("Filter KeyTrack", formatBipolar(proc.getPatchCopy().filter.tracking));
    });
    setupBtn(bFlt12, "12dB", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.filter.slope = 0; });
        lcd.showTempParameter("Filter Slope", "12 dB/oct");
        syncUiFromPatch();
    });
    setupBtn(bFlt18, "18dB", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.filter.slope = 1; });
        lcd.showTempParameter("Filter Slope", "18 dB/oct (Acid)");
        syncUiFromPatch();
    });
    setupBtn(bFlt24, "24dB", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.filter.slope = 2; });
        lcd.showTempParameter("Filter Slope", "24 dB/oct");
        syncUiFromPatch();
    });
    setupBtn(bFltSpec, "special", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt)
        {
            if (pt.filter.type < 3) pt.filter.type = 3;
            else pt.filter.type = static_cast<uint8_t>((pt.filter.type + 1) % 12);
            if (pt.filter.type < 3) pt.filter.type = 3;
        });
        const uint8_t t = proc.getPatchCopy().filter.type;
        lcd.showTempParameter("Special Filter", kFltTypeNames[t % 12]);
        syncUiFromPatch();
    });
    bFltSpec->setTextColor(sn2ui::Colors::SectionCyan);

    setupBtn(bFltLow, "low", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.filter.type = 0; });
        lcd.showTempParameter("Filter Mode", "Low Pass");
        syncUiFromPatch();
    });
    setupBtn(bFltBand, "band", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.filter.type = 1; });
        lcd.showTempParameter("Filter Mode", "Band Pass");
        syncUiFromPatch();
    });
    setupBtn(bFltHigh, "high", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.filter.type = 2; });
        lcd.showTempParameter("Filter Mode", "High Pass");
        syncUiFromPatch();
    });

    setupKnob(kFltFreq, 0, 127, 1, 86, "frequency", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.filter.cutoff = iv; });
        lcd.showTempParameter("Filter Cutoff", juce::String(iv));
    });
    setupKnob(kFltReso, 0, 127, 1, 34, "resonance", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.filter.resonance = iv; });
        lcd.showTempParameter("Filter Resonance", juce::String(iv));
    });
    setupKnob(kFltOverdrive, 0, 127, 1, 22, "overdrive", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.filter.overdrive = iv; });
        lcd.showTempParameter("Filter Overdrive", juce::String(iv));
    });
    setupKnob(kFltQNorm, 0, 127, 1, 68, "Q norm", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.filter.qNorm = iv; });
        lcd.showTempParameter("Filter Q-Norm", juce::String(iv));
    });

    for (int i = 0; i < 5; ++i)
    {
        setupBtn(bFltModSrcs[i], srcLabels[i], true, true, [this, i]
        {
            selectedFltModSrc = i;
            lcd.showTempParameter("Filter Mod Src", kModSrcNames[i]);
            syncUiFromPatch();
        });
    }
    setupKnob(kFltModFreq, 0, 127, 1, 102, "freq", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        const int m = selectedFltModSrc;
        proc.applyPatchEdit([m, iv](auto& pt) { pt.filter.modFreq[m] = iv; });
        lcd.showTempParameter(juce::String(kModSrcNames[m]) + " -> Cutoff", formatBipolar(iv));
    });
    setupKnob(kFltModReso, 0, 127, 1, 64, "reso/width", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        const int m = selectedFltModSrc;
        proc.applyPatchEdit([m, iv](auto& pt)
        {
            if (pt.filter.type >= 7) pt.filter.specialWidth = iv;
            else pt.filter.modRes[m] = iv;
        });
        const bool isDual = proc.getPatchCopy().filter.type >= 7;
        lcd.showTempParameter(isDual ? "Dual Filter Width" : (juce::String(kModSrcNames[m]) + " -> Reso"),
                              isDual ? juce::String(iv) : formatBipolar(iv));
    });

    // ======================== LFOs ========================
    setupBtn(bLfoMenu, "menu", true, false, [this]
    {
        const int idx = selectedLfo;
        proc.applyPatchEdit([idx](auto& pt)
        {
            auto& l = (idx == 0) ? pt.lfo1 : pt.lfo2;
            static constexpr uint8_t syncCycle[6] = { 0, 4, 7, 9, 10, 16 };
            int next = 0;
            for (int k = 0; k < 6; ++k) if (l.sync == syncCycle[k]) { next = (k + 1) % 6; break; }
            l.sync = syncCycle[next];
        });
        const auto pt = proc.getPatchCopy();
        const uint8_t s = (idx == 0) ? pt.lfo1.sync : pt.lfo2.sync;
        const char* label = (s == 0) ? "Free" : (s == 4 ? "1/16" : (s == 7 ? "1/8" : (s == 9 ? "1/8." : (s == 10 ? "1/4" : "1 Bar"))));
        lcd.showTempParameter("LFO " + juce::String(idx + 1) + " BPM Sync", label);
    });
    setupBtn(bLfo1, "lfo 1", false, true, [this] { selectedLfo = 0; lcd.showTempParameter("Edit LFO", "LFO 1"); syncUiFromPatch(); });
    setupBtn(bLfo2, "lfo 2", false, true, [this] { selectedLfo = 1; lcd.showTempParameter("Edit LFO", "LFO 2"); syncUiFromPatch(); });

    auto setLfoWave = [this](uint8_t w)
    {
        const int idx = selectedLfo;
        proc.applyPatchEdit([idx, w](auto& pt) { ((idx == 0) ? pt.lfo1 : pt.lfo2).type = w; });
        lcd.showTempParameter("LFO " + juce::String(idx + 1) + " Wave", kLfoWaveNames[w]);
        syncUiFromPatch();
    };
    setupBtn(bLfoSq,  "square", false, true, [setLfoWave] { setLfoWave(0); });
    setupBtn(bLfoSaw, "saw",    false, true, [setLfoWave] { setLfoWave(1); });
    setupBtn(bLfoTri, "tri",    false, true, [setLfoWave] { setLfoWave(2); });
    setupBtn(bLfoSH,  "s/h",    false, true, [setLfoWave] { setLfoWave(3); });

    setupKnob(kLfoSpeed, 0, 127, 1, 46, "speed", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        const int idx = selectedLfo;
        proc.applyPatchEdit([idx, iv](auto& pt) { ((idx == 0) ? pt.lfo1 : pt.lfo2).speed = iv; });
        lcd.showTempParameter("LFO " + juce::String(idx + 1) + " Speed", juce::String(iv));
    });
    setupKnob(kLfoDelay, 0, 127, 1, 0, "delay", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        const int idx = selectedLfo;
        proc.applyPatchEdit([idx, iv](auto& pt) { ((idx == 0) ? pt.lfo1 : pt.lfo2).delay = iv; });
        lcd.showTempParameter("LFO " + juce::String(idx + 1) + " Delay", juce::String(iv));
    });

    // ======================== ENVELOPES ========================
    setupBtn(bEnvMenu, "menu", true, false, [this]
    {
        const int idx = selectedEnv;
        proc.applyPatchEdit([idx](auto& pt)
        {
            auto& e = (idx == 0) ? pt.env1 : (idx == 1 ? pt.env2 : pt.env3);
            e.adRepeat = (e.adRepeat == 0) ? 1 : 0;
        });
        const auto pt = proc.getPatchCopy();
        const auto& e = (idx == 0) ? pt.env1 : (idx == 1 ? pt.env2 : pt.env3);
        lcd.showTempParameter("Env " + juce::String(idx + 1) + " AD Loop", e.adRepeat ? "ON" : "OFF");
    });
    setupBtn(bEnvMulti, "multi", false, true, [this]
    {
        proc.applyPatchEdit([](auto& pt) { pt.voice.envsTriggering = (pt.voice.envsTriggering == 0) ? 7 : 0; });
        lcd.showTempParameter("Env Trigger", proc.getPatchCopy().voice.envsTriggering == 0 ? "Multi Trigger" : "Single Legato");
        syncUiFromPatch();
    });
    setupBtn(bEnvOverload, "overload", true, true, [this]
    {
        lcd.showTempParameter("PRO-X Polyphony", juce::String(proc.getActiveVoiceCount()) + " / 48 Voices");
    });

    const char* envNames[3] = { "env 1\n(amp)", "env 2", "env 3" };
    for (int i = 0; i < 3; ++i)
    {
        setupBtn(bEnvSelect[i], envNames[i], false, true, [this, i]
        {
            selectedEnv = i;
            lcd.showTempParameter("Edit Envelope", i == 0 ? "Env 1 (Amp)" : ("Env " + juce::String(i + 1)));
            syncUiFromPatch();
        });
    }

    auto editEnvField = [this](auto setter, const char* fieldName, double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        const int idx = selectedEnv;
        proc.applyPatchEdit([idx, iv, setter](auto& pt)
        {
            auto& e = (idx == 0) ? pt.env1 : (idx == 1 ? pt.env2 : pt.env3);
            setter(e, iv);
        });
        lcd.showTempParameter("Env " + juce::String(idx + 1) + " " + fieldName, juce::String(iv));
    };

    setupKnob(kEnvAttack,   0, 127, 1, 2,   "attack",   [editEnvField](double v) { editEnvField([](auto& e, uint8_t x){ e.attack = x; }, "Attack", v); });
    setupKnob(kEnvDecay,    0, 127, 1, 52,  "decay",    [editEnvField](double v) { editEnvField([](auto& e, uint8_t x){ e.decay = x; }, "Decay", v); });
    setupKnob(kEnvSustain,  0, 127, 1, 98,  "sustain",  [editEnvField](double v) { editEnvField([](auto& e, uint8_t x){ e.sustain = x; }, "Sustain", v); });
    setupKnob(kEnvRelease,  0, 127, 1, 42,  "release",  [editEnvField](double v) { editEnvField([](auto& e, uint8_t x){ e.release = x; }, "Release", v); });
    setupKnob(kEnvDelay,    0, 127, 1, 0,   "delay",    [editEnvField](double v) { editEnvField([](auto& e, uint8_t x){ e.delay = x; }, "Delay", v); });
    setupKnob(kEnvVelocity, 0, 127, 1, 84,  "velocity", [editEnvField](double v) { editEnvField([](auto& e, uint8_t x){ e.velocity = x; }, "Velocity", v); });
    setupKnob(kEnvTrack,    0, 127, 1, 64,  "track",    [editEnvField](double v) { editEnvField([](auto& e, uint8_t x){ e.keyTrack = x; }, "KeyTrack", v); });
    setupKnob(kProgLevel,   0, 127, 1, 112, "prog level", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.voice.progLevel = iv; });
        lcd.showTempParameter("Program Level", juce::String(iv));
    });

    // ======================== EFFECTS (6 blocks) ========================
    for (int i = 0; i < 6; ++i)
    {
        setupBtn(bFxMenus[i], "menu", true, false, [this, i] { openEffectsSubMenu(i); });
    }
    setupKnob(kFxDelay, 0, 127, 1, 58, "delay", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.fx.delayLevel = iv; });
        lcd.showTempParameter("FX Delay Send", juce::String(iv));
    });
    setupKnob(kFxDist, 0, 127, 1, 12, "distortion", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.fx.distLevel = iv; });
        lcd.showTempParameter("FX Distortion", juce::String(iv));
    });
    setupKnob(kFxReverb, 0, 127, 1, 52, "reverb", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.fx.reverbLevel = iv; });
        lcd.showTempParameter("FX Reverb Send", juce::String(iv));
    });
    setupKnob(kFxPan, 0, 127, 1, 0, "pan/trem", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.fx.panDepth = iv; });
        lcd.showTempParameter("FX Pan/Trem Depth", juce::String(iv));
    });
    setupKnob(kFxChorus, 0, 127, 1, 62, "chorus", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.fx.chorusLevel = iv; });
        lcd.showTempParameter("FX Chorus Send", juce::String(iv));
    });
    setupKnob(kFxEqComb, 0, 127, 1, 64, "eq/comb", [this](double v)
    {
        const uint8_t iv = static_cast<uint8_t>(v);
        proc.applyPatchEdit([iv](auto& pt) { pt.fx.combBoost = iv; });
        lcd.showTempParameter("FX Comb Boost", formatBipolar(iv));
    });

    setSize(BaseWidth, BaseHeight);
    syncUiFromPatch();
    startTimerHz(20);
}

SupernovaAudioProcessorEditor::~SupernovaAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void SupernovaAudioProcessorEditor::setupKnob(juce::Slider& s, double minV, double maxV, double step, double initV,
                                              const juce::String& name, std::function<void(double)> onChange)
{
    s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(minV, maxV, step);
    s.setValue(initV, juce::dontSendNotification);
    s.setDoubleClickReturnValue(true, initV);
    s.setName(name);
    s.setVelocityBasedMode(false);
    s.setMouseDragSensitivity(130);
    s.onValueChange = [this, &s, cb = std::move(onChange)]
    {
        if (!ignoreSliderCallbacks && cb)
            cb(s.getValue());
    };
    addAndMakeVisible(s);
}

void SupernovaAudioProcessorEditor::setupBtn(std::unique_ptr<sn2ui::HardwareLedButton>& btn,
                                             const juce::String& text, bool smallBtn, bool hasLed,
                                             std::function<void()> onClick)
{
    btn = std::make_unique<sn2ui::HardwareLedButton>(text, smallBtn, hasLed);
    btn->onClick = std::move(onClick);
    addAndMakeVisible(*btn);
}

void SupernovaAudioProcessorEditor::timerCallback()
{
    const uint64_t rev = proc.patchRevision.load();
    if (rev != lastSeenRevision)
    {
        lastSeenRevision = rev;
        syncUiFromPatch();
    }
    if (bEnvOverload)
        bEnvOverload->setLit(proc.isOverloadLit());
    lcd.repaint();
}

void SupernovaAudioProcessorEditor::updateLcdHeader()
{
    const auto p = proc.getPatchCopy();
    const int idx = proc.getCurrentPresetIndex();
    const char bankLetter = static_cast<char>('A' + (idx / 32) % 8);
    const int numInBank = (idx % 32) + 1;
    const juce::String numStr = juce::String(numInBank).paddedLeft('0', 3);
    const juce::String modeWord = perfMode ? "Perf " : "Prog ";
    const juce::String l1 = juce::String(p.name).substring(0, 18);
    const juce::String l2 = modeWord + juce::String::charToString(bankLetter) + numStr;
    lcd.setLines(l1, l2);
}

void SupernovaAudioProcessorEditor::syncUiFromPatch()
{
    ignoreSliderCallbacks = true;
    const auto p = proc.getPatchCopy();

    updateLcdHeader();

    kMasterVol.setValue(proc.getMasterVolume() * 127.0, juce::dontSendNotification);
    kArpSpeed.setValue(p.arp.speed, juce::dontSendNotification);
    kArpGate.setValue(p.arp.gateTime, juce::dontSendNotification);
    kVocBalance.setValue(p.vocoder.balance, juce::dontSendNotification);
    kDataEnc.setValue(p.voice.unisonDetune, juce::dontSendNotification);
    kProgEnc.setRange(0, std::max(1, proc.getPresetCount() - 1), 1);
    kProgEnc.setValue(proc.getCurrentPresetIndex(), juce::dontSendNotification);
    kPartLevel.setValue(proc.getPartLevel(proc.getActivePart()) * 127.0, juce::dontSendNotification);

    // Global LEDs
    bPerf->setLit(perfMode);
    bProg->setLit(!perfMode);
    bCompare->setLit(proc.isCompareActive());
    bBankUp->setLit(true);
    bBankDown->setLit(true);
    bProgUp->setLit(true);
    bProgDown->setLit(true);

    // Arp LEDs
    bArpOnOff->setLit(p.arp.enabled);
    bArpLatch->setLit(p.arp.latch);
    bArpMute->setLit(p.arp.mute);
    bArpKeySync->setLit(p.arp.keysync);

    // Parts 1-8
    const int ap = proc.getActivePart();
    for (int i = 0; i < 8; ++i)
        bParts[i]->setLit(i == ap);
    bPartPedal->setLit(true);
    bPartSolo->setLit(proc.isPartSolo(ap));
    bPartMute->setLit(proc.isPartMuted(ap));

    // Oscillators
    bOscUnison->setLit(p.voice.unisonVoices > 0);
    for (int i = 0; i < 6; ++i) bOscSources[i]->setLit(i == selectedOscSource);
    for (int i = 0; i < 5; ++i) bOscDests[i]->setLit(i == selectedOscDest);
    for (int i = 0; i < 5; ++i) bOscModSrcs[i]->setLit(i == selectedOscModSrc);

    if (selectedOscSource < 3)
    {
        const auto& o = p.oscs[selectedOscSource];
        bWaveSq->setLit(o.type == 0);
        bWaveSaw->setLit(o.type == 1);
        bWaveSpec->setLit(o.type == 4);
        const int totalSemi = (static_cast<int>(o.octave) - 2) * 12 + (static_cast<int>(o.semitone) - 12);
        kOscOctSemi.setValue(std::clamp(totalSemi, -24, 24), juce::dontSendNotification);
        kOscCents.setValue(o.fineTune, juce::dontSendNotification);

        uint8_t lvlVal = o.mixLevel;
        if (selectedOscDest == 1) lvlVal = o.manPitch;
        else if (selectedOscDest == 2) lvlVal = o.pulseWidth;
        else if (selectedOscDest == 3) lvlVal = o.sync;
        else if (selectedOscDest == 4) lvlVal = static_cast<uint8_t>(127 - o.soften);
        kOscLevel.setValue(lvlVal, juce::dontSendNotification);

        uint8_t modVal = 64;
        if (selectedOscDest == 0) modVal = o.modMix[selectedOscModSrc];
        else if (selectedOscDest == 1) modVal = o.modPitch[selectedOscModSrc];
        else if (selectedOscDest == 2) modVal = o.modWidth[selectedOscModSrc];
        else if (selectedOscDest == 3) modVal = o.modSync[selectedOscModSrc];
        else if (selectedOscDest == 4) modVal = o.modHardness[selectedOscModSrc];
        kOscMod.setValue(modVal, juce::dontSendNotification);
    }
    else
    {
        bWaveSq->setLit(false); bWaveSaw->setLit(false); bWaveSpec->setLit(false);
        if (selectedOscSource == 3)
        {
            kOscLevel.setValue(p.ring1x3.mixLevel, juce::dontSendNotification);
            kOscMod.setValue(p.ring1x3.modMix[selectedOscModSrc], juce::dontSendNotification);
        }
        else if (selectedOscSource == 4)
        {
            kOscLevel.setValue(p.ring2x3.mixLevel, juce::dontSendNotification);
            kOscMod.setValue(p.ring2x3.modMix[selectedOscModSrc], juce::dontSendNotification);
        }
        else
        {
            kOscLevel.setValue(selectedOscDest == 4 ? (127 - p.noise.soften) : p.noise.mixLevel, juce::dontSendNotification);
            kOscMod.setValue(selectedOscDest == 4 ? p.noise.modHardness[selectedOscModSrc] : p.noise.modMix[selectedOscModSrc], juce::dontSendNotification);
        }
    }
    bFm1x3->setLit(p.fm1x3);
    bFm2x3->setLit(p.fm2x3);
    bFmNoise->setLit(p.fmNoise);
    kPortamento.setValue(p.voice.portamentoTime, juce::dontSendNotification);

    // Filter
    bFlt12->setLit(p.filter.slope == 0);
    bFlt18->setLit(p.filter.slope == 1);
    bFlt24->setLit(p.filter.slope == 2);
    bFltLow->setLit(p.filter.type == 0 || p.filter.type == 3);
    bFltBand->setLit(p.filter.type == 1 || p.filter.type == 4);
    bFltHigh->setLit(p.filter.type == 2 || p.filter.type == 5);
    bFltSpec->setLit(p.filter.type >= 3);
    kFltFreq.setValue(p.filter.cutoff, juce::dontSendNotification);
    kFltReso.setValue(p.filter.resonance, juce::dontSendNotification);
    kFltOverdrive.setValue(p.filter.overdrive, juce::dontSendNotification);
    kFltQNorm.setValue(p.filter.qNorm, juce::dontSendNotification);
    for (int i = 0; i < 5; ++i) bFltModSrcs[i]->setLit(i == selectedFltModSrc);
    kFltModFreq.setValue(p.filter.modFreq[selectedFltModSrc], juce::dontSendNotification);
    kFltModReso.setValue(p.filter.type >= 7 ? p.filter.specialWidth : p.filter.modRes[selectedFltModSrc], juce::dontSendNotification);

    // LFOs
    bLfo1->setLit(selectedLfo == 0);
    bLfo2->setLit(selectedLfo == 1);
    const auto& l = (selectedLfo == 0) ? p.lfo1 : p.lfo2;
    bLfoSq->setLit(l.type == 0);
    bLfoSaw->setLit(l.type == 1);
    bLfoTri->setLit(l.type == 2);
    bLfoSH->setLit(l.type == 3);
    kLfoSpeed.setValue(l.speed, juce::dontSendNotification);
    kLfoDelay.setValue(l.delay, juce::dontSendNotification);

    // Envelopes
    bEnvMulti->setLit(p.voice.envsTriggering == 0);
    for (int i = 0; i < 3; ++i) bEnvSelect[i]->setLit(i == selectedEnv);
    const auto& e = (selectedEnv == 0) ? p.env1 : (selectedEnv == 1 ? p.env2 : p.env3);
    kEnvAttack.setValue(e.attack, juce::dontSendNotification);
    kEnvDecay.setValue(e.decay, juce::dontSendNotification);
    kEnvSustain.setValue(e.sustain, juce::dontSendNotification);
    kEnvRelease.setValue(e.release, juce::dontSendNotification);
    kEnvDelay.setValue(e.delay, juce::dontSendNotification);
    kEnvVelocity.setValue(e.velocity, juce::dontSendNotification);
    kEnvTrack.setValue(e.keyTrack, juce::dontSendNotification);
    kProgLevel.setValue(p.voice.progLevel, juce::dontSendNotification);

    // Effects
    kFxDelay.setValue(p.fx.delayLevel, juce::dontSendNotification);
    kFxDist.setValue(p.fx.distLevel, juce::dontSendNotification);
    kFxReverb.setValue(p.fx.reverbLevel, juce::dontSendNotification);
    kFxPan.setValue(p.fx.panDepth, juce::dontSendNotification);
    kFxChorus.setValue(p.fx.chorusLevel, juce::dontSendNotification);
    kFxEqComb.setValue(p.fx.combBoost, juce::dontSendNotification);

    ignoreSliderCallbacks = false;
}

void SupernovaAudioProcessorEditor::openPresetAndSysExBrowser()
{
    juce::PopupMenu menu;
    const auto& bank = proc.getPresetBank();
    const int curIdx = proc.getCurrentPresetIndex();

    juce::PopupMenu bankA, bankB, userBank;
    for (int i = 0; i < static_cast<int>(bank.size()); ++i)
    {
        const auto& pt = bank[static_cast<size_t>(i)];
        const juce::String label = juce::String(i + 1).paddedLeft('0', 3) + "  " + pt.name + "  [" + pt.category + "]";
        if (i < 32)
            bankA.addItem(1000 + i, label, true, i == curIdx);
        else if (i < 64)
            bankB.addItem(1000 + i, label, true, i == curIdx);
        else
            userBank.addItem(1000 + i, label, true, i == curIdx);
    }

    menu.addSectionHeader("SUPERNOVA II PRO-X  |  PRESETS & SYSEX");
    menu.addSubMenu("Bank A: Classic & Euphoric Trance (001-032)", bankA);
    menu.addSubMenu("Bank B: Tech Trance, Hard & Acid (033-064)", bankB);
    if (bank.size() > 64)
        menu.addSubMenu("Imported / User SysEx Bank (" + juce::String(static_cast<int>(bank.size() - 64)) + ")", userBank);

    menu.addSeparator();
    menu.addItem(1, "Import Hardware SysEx / MIDI Dump (.syx / .mid)...");
    menu.addItem(2, "Export Current Program as Hardware .syx...");
    menu.addItem(3, "Export Full Bank as Hardware .syx...");
    menu.addSeparator();
    menu.addItem(4, proc.isDemoPlaying() ? "Stop Trance Demo Riff" : "Audition Trance Demo Riff");
    menu.addItem(5, showKeyboard ? "Hide Virtual MIDI Keyboard" : "Show Virtual MIDI Keyboard");

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&lcd), [this](int res)
    {
        if (res >= 1000)
        {
            proc.loadPresetIndex(res - 1000);
            syncUiFromPatch();
        }
        else if (res == 1) openSysExImportChooser();
        else if (res == 2) openSysExExportSingleChooser();
        else if (res == 3) openSysExExportBankChooser();
        else if (res == 4)
        {
            proc.setDemoPlaying(!proc.isDemoPlaying());
            lcd.showTempParameter("Demo Riff", proc.isDemoPlaying() ? "Playing 138 BPM" : "Stopped");
        }
        else if (res == 5)
        {
            showKeyboard = !showKeyboard;
            midiKeyboard.setVisible(showKeyboard);
            setSize(BaseWidth, showKeyboard ? (BaseHeight + 62) : BaseHeight);
        }
    });
}

void SupernovaAudioProcessorEditor::openSysExImportChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Import Novation Supernova II / Nova SysEx (.syx, .mid)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.syx;*.mid;*.midi");

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f.existsAsFile())
            {
                juce::String status;
                const int n = proc.importSysExFile(f, status);
                lcd.showTempParameter("SysEx Import", status);
                if (n > 0) syncUiFromPatch();
            }
        });
}

void SupernovaAudioProcessorEditor::openSysExExportSingleChooser()
{
    const auto p = proc.getPatchCopy();
    juce::String safeName = juce::String(p.name).retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_- ");
    if (safeName.isEmpty()) safeName = "SupernovaII_Patch";

    fileChooser = std::make_unique<juce::FileChooser>(
        "Export Supernova II Hardware Program (.syx)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(safeName + ".syx"),
        "*.syx");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f != juce::File())
            {
                const bool ok = proc.exportCurrentProgramSysEx(f);
                lcd.showTempParameter("SysEx Export", ok ? "Saved 394B .syx" : "Save Failed");
            }
        });
}

void SupernovaAudioProcessorEditor::openSysExExportBankChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Export Full Supernova II Hardware Bank (.syx)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SupernovaII_TranceBank.syx"),
        "*.syx");

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f != juce::File())
            {
                const bool ok = proc.exportFullBankSysEx(f);
                lcd.showTempParameter("Bank SysEx Export", ok ? "Bank Saved .syx" : "Save Failed");
            }
        });
}

void SupernovaAudioProcessorEditor::openArpSubMenu()
{
    const auto p = proc.getPatchCopy();
    juce::PopupMenu m;
    m.addSectionHeader("Arpeggiator Trance Patterns");
    const char* pats[8] = {
        "01: Straight 16th Trance", "02: Ferry Uplifting Gate", "03: Tech Trance Acid",
        "04: Binary Finary Syncopated", "05: Euphoric Octave Bounce", "06: Prog Pluck Groove",
        "07: Hard Trance 140 Drive", "08: Octave Saw Machine"
    };
    for (int i = 0; i < 8; ++i)
        m.addItem(10 + i, pats[i], true, (p.arp.patternSelect & 7) == i);
    m.addSeparator();
    for (int o = 0; o < 4; ++o)
        m.addItem(30 + o, "Octave Range: " + juce::String(o + 1), true, p.arp.octaveRange == o);

    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bArpMenu.get()), [this](int r)
    {
        if (r >= 10 && r < 18)
        {
            proc.applyPatchEdit([r](auto& pt) { pt.arp.patternSelect = static_cast<uint8_t>(r - 10); });
            lcd.showTempParameter("Arp Pattern", "Pattern " + juce::String(r - 9));
        }
        else if (r >= 30 && r < 34)
        {
            proc.applyPatchEdit([r](auto& pt) { pt.arp.octaveRange = static_cast<uint8_t>(r - 30); });
            lcd.showTempParameter("Arp Octaves", juce::String(r - 29) + " Oct");
        }
    });
}

void SupernovaAudioProcessorEditor::openEffectsSubMenu(int fxIndex)
{
    const auto p = proc.getPatchCopy();
    juce::PopupMenu m;

    if (fxIndex == 0) // Delay
    {
        m.addSectionHeader("Stereo Delay Sync");
        m.addItem(1, "1/16 Note", true, p.fx.delaySync == 4);
        m.addItem(2, "1/8 Note", true, p.fx.delaySync == 7);
        m.addItem(3, "1/8 Dotted (Trance Classic)", true, p.fx.delaySync == 9);
        m.addItem(4, "1/4 Note", true, p.fx.delaySync == 10);
        m.addSeparator();
        m.addItem(5, "Feedback Low (35%)", true, p.fx.delayFeedback < 48);
        m.addItem(6, "Feedback Med (55%)", true, p.fx.delayFeedback >= 48 && p.fx.delayFeedback < 74);
        m.addItem(7, "Feedback High (78%)", true, p.fx.delayFeedback >= 74);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bFxMenus[0].get()), [this](int r)
        {
            if (r == 1) proc.applyPatchEdit([](auto& pt){ pt.fx.delaySync = 4; });
            else if (r == 2) proc.applyPatchEdit([](auto& pt){ pt.fx.delaySync = 7; });
            else if (r == 3) proc.applyPatchEdit([](auto& pt){ pt.fx.delaySync = 9; });
            else if (r == 4) proc.applyPatchEdit([](auto& pt){ pt.fx.delaySync = 10; });
            else if (r == 5) proc.applyPatchEdit([](auto& pt){ pt.fx.delayFeedback = 42; });
            else if (r == 6) proc.applyPatchEdit([](auto& pt){ pt.fx.delayFeedback = 66; });
            else if (r == 7) proc.applyPatchEdit([](auto& pt){ pt.fx.delayFeedback = 96; });
            if (r > 0) lcd.showTempParameter("Delay Updated", "Sync / Feedback");
        });
    }
    else if (fxIndex == 1) // Distortion
    {
        m.addSectionHeader("Distortion Bypass / Boost");
        m.addItem(1, p.fx.bypass ? "Enable All Effects" : "Bypass All Effects");
        m.addItem(2, "Warm Drive (30)");
        m.addItem(3, "Tech Acid Crunch (75)");
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bFxMenus[1].get()), [this](int r)
        {
            if (r == 1) proc.applyPatchEdit([](auto& pt){ pt.fx.bypass = !pt.fx.bypass; });
            else if (r == 2) proc.applyPatchEdit([](auto& pt){ pt.fx.distLevel = 30; });
            else if (r == 3) proc.applyPatchEdit([](auto& pt){ pt.fx.distLevel = 75; });
            syncUiFromPatch();
        });
    }
    else if (fxIndex == 2) // Reverb
    {
        m.addSectionHeader("Reverb Algorithm");
        m.addItem(1, "Gated Reverb (Tech)", true, p.fx.reverbType <= 3);
        m.addItem(2, "Big Room", true, p.fx.reverbType == 7);
        m.addItem(3, "Large Plate 1 (Trance)", true, p.fx.reverbType == 14);
        m.addItem(4, "Large Hall 2 (Pad)", true, p.fx.reverbType == 13);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bFxMenus[2].get()), [this](int r)
        {
            if (r == 1) proc.applyPatchEdit([](auto& pt){ pt.fx.reverbType = 2; pt.fx.reverbDecay = 64; });
            else if (r == 2) proc.applyPatchEdit([](auto& pt){ pt.fx.reverbType = 7; pt.fx.reverbDecay = 70; });
            else if (r == 3) proc.applyPatchEdit([](auto& pt){ pt.fx.reverbType = 14; pt.fx.reverbDecay = 82; });
            else if (r == 4) proc.applyPatchEdit([](auto& pt){ pt.fx.reverbType = 13; pt.fx.reverbDecay = 104; });
            if (r > 0) lcd.showTempParameter("Reverb Mode", "Updated");
        });
    }
    else if (fxIndex == 3) // Pan / Tremolo
    {
        m.addSectionHeader("Pan / Tremolo Type");
        for (int k = 0; k < 4; ++k)
            m.addItem(1 + k, kPanNames[k], true, p.fx.panType == k);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bFxMenus[3].get()), [this](int r)
        {
            if (r >= 1 && r <= 4)
            {
                proc.applyPatchEdit([r](auto& pt){ pt.fx.panType = static_cast<uint8_t>(r - 1); });
                lcd.showTempParameter("Pan Mode", kPanNames[r - 1]);
            }
        });
    }
    else if (fxIndex == 4) // Chorus / Flanger / Phaser
    {
        m.addSectionHeader("Modulation Effect Type");
        for (int k = 0; k < 3; ++k)
            m.addItem(1 + k, kChorusNames[k], true, p.fx.chorusType == k);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bFxMenus[4].get()), [this](int r)
        {
            if (r >= 1 && r <= 3)
            {
                proc.applyPatchEdit([r](auto& pt){ pt.fx.chorusType = static_cast<uint8_t>(r - 1); });
                lcd.showTempParameter("Chorus Type", kChorusNames[r - 1]);
            }
        });
    }
    else if (fxIndex == 5) // EQ / Comb
    {
        m.addSectionHeader("EQ / Comb Presets");
        m.addItem(1, "Flat EQ & Comb Off");
        m.addItem(2, "Sub Bass Boost (+Bass)");
        m.addItem(3, "Trance Air Sparkle (+Treble)");
        m.addItem(4, "Metallic Tech Comb");
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bFxMenus[5].get()), [this](int r)
        {
            if (r == 1) proc.applyPatchEdit([](auto& pt){ pt.fx.eqBass = 64; pt.fx.eqTreble = 64; pt.fx.combBoost = 64; });
            else if (r == 2) proc.applyPatchEdit([](auto& pt){ pt.fx.eqBass = 94; });
            else if (r == 3) proc.applyPatchEdit([](auto& pt){ pt.fx.eqTreble = 92; });
            else if (r == 4) proc.applyPatchEdit([](auto& pt){ pt.fx.combBoost = 104; pt.fx.combFreq = 76; pt.fx.combDepth = 54; });
            syncUiFromPatch();
        });
    }
}

void SupernovaAudioProcessorEditor::paint(juce::Graphics& g)
{
    using namespace sn2ui::Colors;

    const auto panel = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(BaseWidth), static_cast<float>(BaseHeight));

    // =========================================================================
    // 1. BRUSHED METALLIC NOVATION COBALT BLUE CHASSIS (MATCHES PHOTO!)
    // =========================================================================
    juce::ColourGradient chassisGrad(ChassisTop, 0.0f, 0.0f, ChassisBot, 0.0f, panel.getBottom(), false);
    chassisGrad.addColour(0.45, ChassisMid);
    g.setGradientFill(chassisGrad);
    g.fillRect(panel);

    // Subtle horizontal brushed-aluminum micro-grain sheen
    g.setColour(juce::Colours::white.withAlpha(0.025f));
    for (int y = 2; y < BaseHeight; y += 4)
        g.drawHorizontalLine(y, 0.0f, static_cast<float>(BaseWidth));

    // Top and bottom 3U rack aluminum bevel lips
    g.setColour(juce::Colours::white.withAlpha(0.22f));
    g.drawHorizontalLine(0, 0.0f, static_cast<float>(BaseWidth));
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawHorizontalLine(BaseHeight - 1, 0.0f, static_cast<float>(BaseWidth));
    g.drawHorizontalLine(BaseHeight - 2, 0.0f, static_cast<float>(BaseWidth));

    // =========================================================================
    // 2. RACK EARS & MOUNTING SLOTS (LEFT x=0..64, RIGHT x=1296..1360)
    // =========================================================================
    auto drawRackHole = [&](float cx, float cy)
    {
        juce::Rectangle<float> slot(cx - 12.0f, cy - 8.5f, 24.0f, 17.0f);
        g.setColour(juce::Colour(0xFF061626));
        g.fillRoundedRectangle(slot, 8.5f);
        g.setColour(juce::Colour(0xFF3976AE).withAlpha(0.45f));
        g.drawRoundedRectangle(slot.expanded(0.6f), 9.0f, 1.0f);
    };
    drawRackHole(28.0f, 128.0f);
    drawRackHole(28.0f, 314.0f);
    drawRackHole(BaseWidth - 28.0f, 128.0f);
    drawRackHole(BaseWidth - 28.0f, 314.0f);

    // Vertical ear borders
    g.setColour(DividerLine);
    g.fillRect(64.0f, 0.0f, 2.0f, static_cast<float>(BaseHeight));
    g.fillRect(1294.0f, 0.0f, 2.0f, static_cast<float>(BaseHeight));

    // =========================================================================
    // 3. DARKER SHADED MODULATION SUB-PANELS (EXACT MATCH TO PHOTO!)
    // =========================================================================
    g.setColour(ModSubPanel);
    g.fillRect(384.0f, 182.0f, 128.0f, 252.0f); // Oscillator Modulation box
    g.fillRect(654.0f, 182.0f, 108.0f, 252.0f); // Filter Modulation box
    g.fillRect(156.0f, 318.0f, 224.0f, 116.0f); // Tune + Voice Control shaded area

    // =========================================================================
    // 4. CRISP DARK NAVY HARDWARE SECTION DIVIDER LINES
    // =========================================================================
    g.setColour(DividerLine);
    auto hLine = [&](float y, float x1, float x2) { g.fillRect(x1, y, x2 - x1, 2.0f); };
    auto vLine = [&](float x, float y1, float y2) { g.fillRect(x, y1, 2.0f, y2 - y1); };

    // Left utility strip divider
    vLine(152.0f, 0.0f, 440.0f);
    hLine(258.0f, 64.0f, 152.0f);

    // Top row dividers
    hLine(62.0f, 152.0f, 384.0f);  // Under Global mode buttons
    vLine(384.0f, 0.0f, 162.0f);   // Between Arp and Vocoder
    vLine(452.0f, 0.0f, 162.0f);   // Between Vocoder and LCD section
    vLine(954.0f, 0.0f, 162.0f);   // Between LCD and Part Edit

    // Main horizontal equator line separating Top Row & Synth Engine Row
    hLine(162.0f, 152.0f, 1296.0f);

    // Bottom row section dividers
    vLine(514.0f, 162.0f, 440.0f); // Between Oscillators and Filter
    vLine(764.0f, 162.0f, 440.0f); // Between Filter and LFOs/Envelopes
    hLine(258.0f, 764.0f, 1072.0f);// Between LFOs and Envelopes
    vLine(1072.0f, 162.0f, 440.0f);// Between LFOs/Env and Effects

    // Subtle thin inner sub-dividers inside Effects (2x3 grid)
    g.setColour(DividerLine.withAlpha(0.45f));
    vLine(1184.0f, 186.0f, 434.0f);
    hLine(264.0f, 1078.0f, 1290.0f);
    hLine(348.0f, 1078.0f, 1290.0f);

    // =========================================================================
    // 5. HARDWARE BRANDING, LOGOS & PRO-X BADGE (EXACT PHOTO STYLING!)
    // =========================================================================
    // "novation" top-left bold logo
    g.setColour(LabelWhite);
    g.setFont(juce::FontOptions(17.5f, juce::Font::bold));
    g.drawText("novation", 68, 12, 82, 22, juce::Justification::centred);

    // "SUPERNOVA II" + "polyphonic synthesiser" above LCD
    g.setColour(LabelWhite);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("SUPERNOVA II", 520, 8, 256, 18, juce::Justification::centred);
    g.setColour(LabelWhite.withAlpha(0.85f));
    g.setFont(juce::FontOptions(10.0f, juce::Font::plain));
    g.drawText("p o l y p h o n i c   s y n t h e s i s e r", 500, 25, 296, 14, juce::Justification::centred);

    // "ASM" metallic logo on top-right ear
    g.setColour(LabelWhite);
    g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    g.drawText("ASM", 1298, 42, 60, 24, juce::Justification::centred);

    // Iconic angled purple/black "PRO-X 48 VOICES" badge on bottom-right ear!
    {
        juce::Rectangle<float> badge(1294.0f, 404.0f, 64.0f, 32.0f);
        g.setColour(juce::Colour(0xFF0A0D12));
        g.fillRect(badge);
        g.setColour(ProXPurple);
        g.drawRect(badge, 2.0f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("PRO-X", badge.withHeight(19.0f).toNearestInt(), juce::Justification::centred);
        g.setColour(SectionCyan);
        g.setFont(juce::FontOptions(7.5f, juce::Font::bold));
        g.drawText("48 VOICES", badge.withTrimmedTop(18.0f).toNearestInt(), juce::Justification::centred);
    }

    // =========================================================================
    // 6. SECTION HEADERS (MAGENTA & CYAN SILKSCREEN MATCHING PHOTO!)
    // =========================================================================
    auto drawHeader = [&](const char* txt, int x, int y, int w, juce::Colour c, juce::Justification j = juce::Justification::centredLeft)
    {
        g.setColour(c);
        g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
        g.drawText(txt, x, y, w, 18, j);
    };

    drawHeader("inputs",      70,  264, 70,  SectionCyan);
    drawHeader("Arpeggiator", 158, 67,  120, SectionMagenta);
    drawHeader("Vocoder",     388, 12,  62,  SectionMagenta, juce::Justification::centred);
    drawHeader("Part Edit",   964, 12,  96,  SectionCyan);
    drawHeader("Oscillators", 158, 168, 120, SectionMagenta);
    drawHeader("tune",        162, 322, 60,  SectionMagenta);
    drawHeader("voice control", 276, 322, 100, SectionMagenta);
    drawHeader("modulation",  390, 185, 118, SectionMagenta, juce::Justification::centred);
    drawHeader("Filter",      522, 168, 70,  SectionCyan);
    drawHeader("modulation",  656, 185, 104, SectionMagenta, juce::Justification::centred);
    drawHeader("LFOs",        772, 168, 60,  SectionCyan);
    drawHeader("Envelopes",   772, 265, 96,  SectionCyan);
    drawHeader("Effects",     1080, 168, 80, SectionMagenta);

    // Small silkscreen sub-headers & knob labels (matching exact cyan/white/magenta in photo!)
    auto drawSub = [&](const char* txt, int x, int y, int w, juce::Colour c, float sz = 9.5f)
    {
        g.setColour(c);
        g.setFont(juce::FontOptions(sz, juce::Font::plain));
        g.drawText(txt, x, y, w, 14, juce::Justification::centred);
    };

    // Tiny silkscreen triangles for page, bank, prog (exact hardware markings!)
    auto drawTri = [&](float cx, float cy, bool up)
    {
        juce::Path tri;
        if (up) { tri.addTriangle(cx, cy - 3.0f, cx - 3.5f, cy + 2.5f, cx + 3.5f, cy + 2.5f); }
        else    { tri.addTriangle(cx, cy + 3.0f, cx - 3.5f, cy - 2.5f, cx + 3.5f, cy - 2.5f); }
        g.setColour(LabelWhite.withAlpha(0.9f));
        g.fillPath(tri);
    };
    drawTri(482.0f, 52.0f, true);
    drawTri(482.0f, 134.0f, false);
    drawTri(912.0f, 40.0f, true);
    drawTri(912.0f, 74.0f, false);
    drawTri(912.0f, 104.0f, true);
    drawTri(912.0f, 138.0f, false);

    drawSub("demo tracks", 224, 2, 76, SectionCyan, 8.6f);
    drawSub("master volume", 68, 154, 80, SectionCyan);
    drawSub("headphones", 68, 240, 80, LabelWhite);
    drawSub("input/switch 1", 66, 336, 84, LabelWhite, 8.8f);
    drawSub("input/switch 2", 66, 404, 84, LabelWhite, 8.8f);

    drawSub("speed",     272, 142, 48, SectionCyan);
    drawSub("gate time", 326, 142, 54, SectionCyan);
    drawSub("balance",   388, 142, 60, SectionCyan);
    drawSub("page",      464, 88,  36, LabelWhite);
    drawSub("data",      812, 90,  48, SectionCyan);
    drawSub("bank",      894, 51,  36, LabelWhite);
    drawSub("prog",      894, 115, 36, LabelWhite);
    drawSub("part level", 1218, 142, 64, SectionCyan);

    // Oscillator sub-labels
    drawSub("oct / semi", 160, 418, 56, SectionCyan);
    drawSub("cents",      224, 418, 50, SectionCyan);
    drawSub("portamento", 304, 418, 66, SectionCyan);
    drawSub("destination", 384, 200, 52, SectionMagenta, 8.4f);
    drawSub("source",     464, 200, 46, SectionMagenta, 8.4f);
    drawSub("level",      426, 332, 44, SectionCyan);
    drawSub("mod",        426, 414, 44, SectionCyan);

    // Filter sub-labels
    drawSub("frequency",  522, 326, 60, SectionCyan);
    drawSub("resonance",  586, 326, 60, SectionCyan);
    drawSub("overdrive",  522, 416, 60, SectionCyan);
    drawSub("Q norm",     586, 416, 60, SectionCyan);
    drawSub("source",     716, 200, 44, SectionMagenta, 8.4f);
    drawSub("freq",       662, 326, 52, SectionCyan);
    drawSub("reso/width", 658, 416, 60, SectionCyan);

    // LFO sub-labels
    drawSub("speed", 958, 240, 48, SectionCyan);
    drawSub("delay", 1014, 240, 48, SectionCyan);

    // Envelope knob sub-labels
    drawSub("attack",     850, 326, 48, SectionCyan);
    drawSub("decay",      904, 326, 48, SectionCyan);
    drawSub("sustain",    958, 326, 48, SectionCyan);
    drawSub("release",    1012, 326, 48, SectionCyan);
    drawSub("delay",      850, 416, 48, SectionCyan);
    drawSub("velocity",   904, 416, 48, SectionCyan);
    drawSub("track",      958, 416, 48, SectionCyan);
    drawSub("prog level", 1010, 416, 54, SectionCyan);

    // Effects block titles
    drawSub("delay",      1080, 188, 52, SectionMagenta, 10.0f);
    drawSub("distortion", 1190, 188, 66, SectionMagenta, 10.0f);
    drawSub("reverb",     1080, 268, 52, SectionMagenta, 10.0f);
    drawSub("pan / trem", 1190, 268, 64, SectionMagenta, 9.6f);
    drawSub("chorus",     1080, 352, 56, SectionMagenta, 9.4f);
    drawSub("flang/phas", 1076, 363, 62, SectionMagenta, 8.2f);
    drawSub("EQ / comb",  1190, 352, 62, SectionMagenta, 9.4f);
    drawSub("special",    1190, 363, 56, SectionMagenta, 8.2f);

    // =========================================================================
    // 7. PHOTOREALISTIC 1/4" TRS METAL JACKS (HEADPHONES & INPUTS 1 & 2)
    // =========================================================================
    sn2ui::SupernovaLookAndFeel::drawRackJack(g, { 90.0f, 196.0f, 36.0f, 36.0f });
    sn2ui::SupernovaLookAndFeel::drawRackJack(g, { 90.0f, 294.0f, 36.0f, 36.0f });
    sn2ui::SupernovaLookAndFeel::drawRackJack(g, { 90.0f, 362.0f, 36.0f, 36.0f });

    // Background behind optional collapsible keyboard
    if (showKeyboard)
    {
        g.setColour(juce::Colour(0xFF0A192A));
        g.fillRect(0, BaseHeight, BaseWidth, 62);
    }
}

void SupernovaAudioProcessorEditor::resized()
{
    // Helper for placing a rotary knob centered at (cx, cy) with diameter d
    auto placeKnob = [](juce::Slider& s, int cx, int cy, int d)
    {
        s.setBounds(cx - d / 2, cy - d / 2, d, d);
    };
    auto placeBtn = [](std::unique_ptr<sn2ui::HardwareLedButton>& b, int cx, int cy, int w = 32, int h = 28)
    {
        if (b) b->setBounds(cx - w / 2, cy - h / 2, w, h);
    };

    // ======================== LEFT UTILITY STRIP ========================
    placeBtn(bPower, 108, 64, 58, 30);
    placeKnob(kMasterVol, 108, 126, 48);
    placeBtn(bInputMenu, 134, 286, 30, 26);

    // ======================== GLOBAL MODE BAR ========================
    placeBtn(bPerf,    172, 34, 34, 28);
    placeBtn(bProg,    208, 34, 34, 28);
    placeBtn(bFind,    244, 34, 34, 28);
    placeBtn(bGlobal,  280, 34, 36, 28);
    placeBtn(bCompare, 318, 34, 42, 28);
    placeBtn(bWrite,   358, 34, 34, 28);

    // ======================== ARPEGGIATOR ========================
    placeBtn(bArpMenu,    172, 102, 34, 28);
    placeBtn(bArpOnOff,   208, 102, 36, 28);
    placeBtn(bArpLatch,   246, 102, 36, 28);
    placeBtn(bArpMute,    208, 138, 36, 28);
    placeBtn(bArpKeySync, 246, 138, 44, 28);
    placeKnob(kArpSpeed,  296, 118, 44);
    placeKnob(kArpGate,   352, 118, 44);

    // ======================== VOCODER ========================
    placeBtn(bVocMenu, 418, 54, 34, 28);
    placeKnob(kVocBalance, 418, 118, 44);

    // ======================== CENTRAL LCD & NAV ========================
    placeBtn(bPageUp,   482, 74, 26, 24);
    placeBtn(bPageDown, 482, 118, 26, 24);
    lcd.setBounds(508, 44, 294, 92);
    placeKnob(kDataEnc, 836, 68, 44);
    placeKnob(kProgEnc, 836, 124, 44);
    placeBtn(bBankUp,   880, 44, 24, 22);
    placeBtn(bBankDown, 880, 74, 24, 22);
    placeBtn(bProgUp,   880, 108, 24, 22);
    placeBtn(bProgDown, 880, 138, 24, 22);

    // ======================== PART EDIT ========================
    for (int i = 0; i < 8; ++i)
        placeBtn(bParts[i], 978 + i * 40, 44, 30, 28);

    placeBtn(bPartTune,    978, 86, 36, 26);
    placeBtn(bPartVel,    1018, 86, 40, 26);
    placeBtn(bPartOut,    1058, 86, 36, 26);
    placeBtn(bPartPedal,  1098, 86, 36, 26);

    placeBtn(bPartMidi,    978, 126, 36, 26);
    placeBtn(bPartPoly,   1018, 126, 46, 26);
    placeBtn(bPartRange,  1058, 126, 36, 26);
    placeBtn(bPartSpecial,1098, 126, 38, 26);

    placeBtn(bPartSolo, 1166, 86, 36, 28);
    placeBtn(bPartMute, 1166, 128, 36, 28);
    placeKnob(kPartLevel, 1244, 116, 46);

    // ======================== OSCILLATORS ========================
    placeBtn(bOscMenu,   174, 204, 34, 26);
    placeBtn(bOscSolo,   210, 204, 34, 26);
    placeBtn(bOscCopy,   246, 204, 34, 26);
    placeBtn(bOscUnison, 326, 204, 42, 26);

    for (int i = 0; i < 6; ++i)
        placeBtn(bOscSources[i], 174 + i * 38, 246, 36, 28);

    placeBtn(bWaveSq,   174, 288, 36, 28);
    placeBtn(bWaveSaw,  212, 288, 36, 28);
    placeBtn(bWaveSpec, 250, 288, 40, 28);
    placeBtn(bFm1x3,    288, 288, 32, 28);
    placeBtn(bFm2x3,    326, 288, 32, 28);
    placeBtn(bFmNoise,  364, 288, 32, 28);

    placeKnob(kOscOctSemi, 188, 390, 44);
    placeKnob(kOscCents,   248, 390, 44);
    placeBtn(bVoiceMenu,   294, 362, 34, 26);
    placeKnob(kPortamento, 336, 390, 44);

    // Oscillator Modulation Matrix
    for (int i = 0; i < 5; ++i)
    {
        placeBtn(bOscDests[i],   406, 232 + i * 42, 42, 28);
        placeBtn(bOscModSrcs[i], 488, 232 + i * 42, 38, 28);
    }
    placeKnob(kOscLevel, 448, 304, 44);
    placeKnob(kOscMod,   448, 386, 44);

    // ======================== FILTER ========================
    placeBtn(bFltMenu, 534, 204, 34, 26);
    placeBtn(bFlt12,   570, 204, 34, 26);
    placeBtn(bFlt18,   606, 204, 34, 26);
    placeBtn(bFlt24,   640, 204, 34, 26);

    placeBtn(bFltSpec, 534, 246, 40, 26);
    placeBtn(bFltLow,  570, 246, 34, 26);
    placeBtn(bFltBand, 606, 246, 34, 26);
    placeBtn(bFltHigh, 640, 246, 34, 26);

    placeKnob(kFltFreq,      552, 298, 46);
    placeKnob(kFltReso,      616, 298, 46);
    placeKnob(kFltOverdrive, 552, 388, 46);
    placeKnob(kFltQNorm,     616, 388, 46);

    // Filter Modulation
    for (int i = 0; i < 5; ++i)
        placeBtn(bFltModSrcs[i], 738, 232 + i * 42, 38, 28);
    placeKnob(kFltModFreq, 688, 298, 46);
    placeKnob(kFltModReso, 688, 388, 46);

    // ======================== LFOs ========================
    placeBtn(bLfoMenu, 786, 202, 34, 26);
    placeBtn(bLfo1,    864, 202, 34, 26);
    placeBtn(bLfo2,    904, 202, 34, 26);

    placeBtn(bLfoSq,   826, 236, 36, 26);
    placeBtn(bLfoSaw,  864, 236, 34, 26);
    placeBtn(bLfoTri,  904, 236, 34, 26);
    placeBtn(bLfoSH,   940, 236, 32, 26);

    placeKnob(kLfoSpeed, 982, 214, 44);
    placeKnob(kLfoDelay, 1038, 214, 44);

    // ======================== ENVELOPES ========================
    placeBtn(bEnvMenu,      786, 302, 34, 26);
    placeBtn(bEnvMulti,     786, 348, 36, 28);
    placeBtn(bEnvOverload,  786, 398, 48, 28);

    placeBtn(bEnvSelect[0], 826, 302, 42, 32);
    placeBtn(bEnvSelect[1], 826, 352, 36, 28);
    placeBtn(bEnvSelect[2], 826, 398, 36, 28);

    placeKnob(kEnvAttack,   874, 298, 44);
    placeKnob(kEnvDecay,    928, 298, 44);
    placeKnob(kEnvSustain,  982, 298, 44);
    placeKnob(kEnvRelease,  1036, 298, 44);

    placeKnob(kEnvDelay,    874, 388, 44);
    placeKnob(kEnvVelocity, 928, 388, 44);
    placeKnob(kEnvTrack,    982, 388, 44);
    placeKnob(kProgLevel,   1036, 388, 44);

    // ======================== EFFECTS (2x3 grid) ========================
    placeBtn(bFxMenus[0], 1102, 238, 34, 26);
    placeKnob(kFxDelay,   1148, 224, 44);

    placeBtn(bFxMenus[1], 1212, 238, 34, 26);
    placeKnob(kFxDist,    1258, 224, 44);

    placeBtn(bFxMenus[2], 1102, 322, 34, 26);
    placeKnob(kFxReverb,  1148, 308, 44);

    placeBtn(bFxMenus[3], 1212, 322, 34, 26);
    placeKnob(kFxPan,     1258, 308, 44);

    placeBtn(bFxMenus[4], 1102, 412, 34, 26);
    placeKnob(kFxChorus,  1148, 396, 44);

    placeBtn(bFxMenus[5], 1212, 412, 34, 26);
    placeKnob(kFxEqComb,  1258, 396, 44);

    // ======================== OPTIONAL MIDI KEYBOARD ========================
    if (showKeyboard)
        midiKeyboard.setBounds(64, BaseHeight + 4, BaseWidth - 128, 54);
}
