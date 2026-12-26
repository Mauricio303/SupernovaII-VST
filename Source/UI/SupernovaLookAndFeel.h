#pragma once

#include <JuceHeader.h>

// Photorealistic Novation Supernova II Rack Pro-X LookAndFeel & Hardware Controls
// Matches the cobalt metallic blue chassis, fluted black glossy knobs with white pointers,
// glowing ruby-red hardware LED buttons, recessed backlit cyan-blue 2x20 LCD, and 1/4" metal jacks.
namespace sn2ui
{

// Exact color palette sampled from the attached Novation Supernova II Rack Pro-X photo
namespace Colors
{
    inline const juce::Colour ChassisTop       { 0xFF1E5689 };
    inline const juce::Colour ChassisMid       { 0xFF174572 };
    inline const juce::Colour ChassisBot       { 0xFF11355A };
    inline const juce::Colour ModSubPanel      { 0xFF143C65 };
    inline const juce::Colour DividerLine      { 0xFF071525 };
    inline const juce::Colour SectionMagenta   { 0xFFC73E5F }; // Vocoder, Arpeggiator, Oscillators, modulation, Effects
    inline const juce::Colour SectionCyan      { 0xFF39B2D8 }; // Filter, LFOs, Envelopes, Part Edit, inputs, knob sublabels
    inline const juce::Colour LabelWhite       { 0xFFEAF3FA };
    inline const juce::Colour LcdBezelOuter    { 0xFF0A1420 };
    inline const juce::Colour LcdScreenBg      { 0xFF050E1A };
    inline const juce::Colour LcdGlowBlue      { 0xFF3CB8FF };
    inline const juce::Colour LcdTextBright    { 0xFF7BE0FF };
    inline const juce::Colour LedRedOn         { 0xFFFF2436 };
    inline const juce::Colour LedRedGlow       { 0x99FF2030 };
    inline const juce::Colour LedRedOff        { 0xFF281C24 };
    inline const juce::Colour ProXPurple       { 0xFF7D2E9C };
}

class SupernovaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SupernovaLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    static void drawRackJack(juce::Graphics& g, juce::Rectangle<float> bounds);
};

// Glossy black Novation hardware button with glowing red LED (matches photo!)
class HardwareLedButton : public juce::Button
{
public:
    explicit HardwareLedButton(const juce::String& labelText = "",
                               bool isSmall = false,
                               bool showLedOnButton = true);

    void setLit(bool shouldBeLit)
    {
        if (lit != shouldBeLit)
        {
            lit = shouldBeLit;
            repaint();
        }
    }
    bool isLit() const noexcept { return lit; }
    void setTextColor(juce::Colour c) { textCol = c; repaint(); }
    void setLabelAbove(bool above) { labelAbove = above; repaint(); }

    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    bool lit = false;
    bool smallStyle = false;
    bool redLedCenter = true;
    bool labelAbove = false;
    juce::Colour textCol { Colors::LabelWhite };
};

// Authentic recessed 2x20 cyan-blue backlit Supernova II LCD Screen
class SupernovaLcd : public juce::Component
{
public:
    SupernovaLcd();

    void setLines(const juce::String& line1, const juce::String& line2);
    void showTempParameter(const juce::String& paramName, const juce::String& valueStr);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

    std::function<void()> onClick;

private:
    juce::String mainLine1 { "Trans Euro Exprs" };
    juce::String mainLine2 { "       Prog A001" };
    juce::String tempLine1;
    juce::String tempLine2;
    int64_t tempExpiryMs = 0;
};

} // namespace sn2ui
