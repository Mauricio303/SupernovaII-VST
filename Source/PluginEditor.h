#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/SupernovaLookAndFeel.h"

#include <array>
#include <memory>

class SupernovaAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit SupernovaAudioProcessorEditor(SupernovaAudioProcessor& processor);
    ~SupernovaAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    static constexpr int BaseWidth  = 1360;
    static constexpr int BaseHeight = 440;

private:
    void timerCallback() override;
    void syncUiFromPatch();
    void updateLcdHeader();

    // Interactive Popups & File Choosers
    void openPresetAndSysExBrowser();
    void openSysExImportChooser();
    void openSysExExportSingleChooser();
    void openSysExExportBankChooser();
    void openEffectsSubMenu(int fxIndex);
    void openArpSubMenu();

    // Helper factories
    void setupKnob(juce::Slider& s, double minV, double maxV, double step, double initV,
                   const juce::String& name, std::function<void(double)> onChange);
    void setupBtn(std::unique_ptr<sn2ui::HardwareLedButton>& btn,
                  const juce::String& text, bool smallBtn, bool hasLed,
                  std::function<void()> onClick);

    SupernovaAudioProcessor& proc;
    sn2ui::SupernovaLookAndFeel laf;

    // Front panel edit-context selectors (just like real hardware!)
    int selectedOscSource = 0; // 0=Osc1, 1=Osc2, 2=Osc3, 3=1*3, 4=2*3, 5=Noise
    int selectedOscDest   = 0; // 0=Mix, 1=Pitch, 2=Width, 3=Sync, 4=Hardness
    int selectedOscModSrc = 1; // 0=LFO1, 1=LFO2, 2=Env2, 3=Env3, 4=Wheel
    int selectedFltModSrc = 2; // 0=LFO1, 1=LFO2, 2=Env2, 3=Env3, 4=Wheel (Env2 default for instant filter env!)
    int selectedLfo       = 0; // 0=LFO1, 1=LFO2
    int selectedEnv       = 0; // 0=Env1, 1=Env2, 2=Env3
    bool perfMode         = false;
    bool showKeyboard     = false;
    bool ignoreSliderCallbacks = false;
    uint64_t lastSeenRevision  = 0;

    // Central LCD
    sn2ui::SupernovaLcd lcd;

    // Optional collapsible MIDI audition keyboard
    juce::MidiKeyboardComponent midiKeyboard;

    // Async file chooser keeper
    std::unique_ptr<juce::FileChooser> fileChooser;

    // =================== KNOBS (all 34 hardware knobs) ===================
    juce::Slider kMasterVol, kArpSpeed, kArpGate, kVocBalance;
    juce::Slider kDataEnc, kProgEnc, kPartLevel;
    juce::Slider kOscOctSemi, kOscCents, kPortamento, kOscLevel, kOscMod;
    juce::Slider kFltFreq, kFltReso, kFltOverdrive, kFltQNorm, kFltModFreq, kFltModReso;
    juce::Slider kLfoSpeed, kLfoDelay;
    juce::Slider kEnvAttack, kEnvDecay, kEnvSustain, kEnvRelease;
    juce::Slider kEnvDelay, kEnvVelocity, kEnvTrack, kProgLevel;
    juce::Slider kFxDelay, kFxDist, kFxReverb, kFxPan, kFxChorus, kFxEqComb;

    // =================== LED BUTTONS ===================
    std::unique_ptr<sn2ui::HardwareLedButton> bPower, bInputMenu;
    std::unique_ptr<sn2ui::HardwareLedButton> bPerf, bProg, bFind, bGlobal, bCompare, bWrite;
    std::unique_ptr<sn2ui::HardwareLedButton> bArpMenu, bArpOnOff, bArpLatch, bArpMute, bArpKeySync;
    std::unique_ptr<sn2ui::HardwareLedButton> bVocMenu;
    std::unique_ptr<sn2ui::HardwareLedButton> bPageUp, bPageDown, bBankUp, bBankDown, bProgUp, bProgDown;

    std::array<std::unique_ptr<sn2ui::HardwareLedButton>, 8> bParts;
    std::unique_ptr<sn2ui::HardwareLedButton> bPartTune, bPartVel, bPartOut, bPartPedal;
    std::unique_ptr<sn2ui::HardwareLedButton> bPartMidi, bPartPoly, bPartRange, bPartSpecial;
    std::unique_ptr<sn2ui::HardwareLedButton> bPartSolo, bPartMute;

    // Oscillators buttons
    std::unique_ptr<sn2ui::HardwareLedButton> bOscMenu, bOscSolo, bOscCopy, bOscUnison;
    std::array<std::unique_ptr<sn2ui::HardwareLedButton>, 6> bOscSources;
    std::unique_ptr<sn2ui::HardwareLedButton> bWaveSq, bWaveSaw, bWaveSpec, bFm1x3, bFm2x3, bFmNoise;
    std::unique_ptr<sn2ui::HardwareLedButton> bVoiceMenu;
    std::array<std::unique_ptr<sn2ui::HardwareLedButton>, 5> bOscDests;
    std::array<std::unique_ptr<sn2ui::HardwareLedButton>, 5> bOscModSrcs;

    // Filter buttons
    std::unique_ptr<sn2ui::HardwareLedButton> bFltMenu, bFlt12, bFlt18, bFlt24;
    std::unique_ptr<sn2ui::HardwareLedButton> bFltSpec, bFltLow, bFltBand, bFltHigh;
    std::array<std::unique_ptr<sn2ui::HardwareLedButton>, 5> bFltModSrcs;

    // LFO buttons
    std::unique_ptr<sn2ui::HardwareLedButton> bLfoMenu, bLfo1, bLfo2;
    std::unique_ptr<sn2ui::HardwareLedButton> bLfoSq, bLfoSaw, bLfoTri, bLfoSH;

    // Envelope buttons
    std::unique_ptr<sn2ui::HardwareLedButton> bEnvMenu, bEnvMulti, bEnvOverload;
    std::array<std::unique_ptr<sn2ui::HardwareLedButton>, 3> bEnvSelect;

    // Effects menu buttons
    std::array<std::unique_ptr<sn2ui::HardwareLedButton>, 6> bFxMenus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SupernovaAudioProcessorEditor)
};
