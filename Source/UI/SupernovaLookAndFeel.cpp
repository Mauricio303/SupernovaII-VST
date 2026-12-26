#include "SupernovaLookAndFeel.h"

namespace sn2ui
{

SupernovaLookAndFeel::SupernovaLookAndFeel()
{
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFF0E2742));
    setColour(juce::PopupMenu::textColourId, Colors::LabelWhite);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xFF21629E));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void SupernovaLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& /*slider*/)
{
    const float radius = juce::jmin(width, height) * 0.44f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Subtle calibration tick dots around knob skirt (just like the hardware!)
    const int numTicks = 11;
    g.setColour(Colors::LabelWhite.withAlpha(0.55f));
    for (int i = 0; i < numTicks; ++i)
    {
        const float a = rotaryStartAngle + (static_cast<float>(i) / static_cast<float>(numTicks - 1)) * (rotaryEndAngle - rotaryStartAngle);
        const float tr = radius + 3.4f;
        const float tx = cx + std::sin(a) * tr;
        const float ty = cy - std::cos(a) * tr;
        g.fillEllipse(tx - 0.9f, ty - 0.9f, 1.8f, 1.8f);
    }

    // Cast shadow onto metallic panel
    g.setColour(juce::Colours::black.withAlpha(0.58f));
    g.fillEllipse(cx - radius + 1.8f, cy - radius + 3.2f, radius * 2.0f, radius * 2.0f);

    // Outer fluted glossy black skirt
    juce::ColourGradient skirtGrad(juce::Colour(0xFF2B3138), cx - radius * 0.4f, cy - radius * 0.7f,
                                   juce::Colour(0xFF080A0D), cx + radius * 0.5f, cy + radius * 0.8f, true);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Subtle fluted notches around perimeter
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    for (int f = 0; f < 16; ++f)
    {
        const float fa = angle + static_cast<float>(f) * (juce::MathConstants<float>::twoPi / 16.0f);
        const float x1 = cx + std::sin(fa) * (radius * 0.78f);
        const float y1 = cy - std::cos(fa) * (radius * 0.78f);
        const float x2 = cx + std::sin(fa) * (radius * 0.96f);
        const float y2 = cy - std::cos(fa) * (radius * 0.96f);
        g.drawLine(x1, y1, x2, y2, 1.0f);
    }

    // Top cylindrical cap with bright upper-left studio highlight (matching photo lighting!)
    const float capR = radius * 0.76f;
    juce::ColourGradient capGrad(juce::Colour(0xFF3E4752), cx - capR * 0.45f, cy - capR * 0.65f,
                                 juce::Colour(0xFF0C0F14), cx + capR * 0.4f, cy + capR * 0.6f, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Specular rim reflection
    g.setColour(juce::Colours::white.withAlpha(0.24f));
    g.drawEllipse(cx - capR + 0.5f, cy - capR + 0.5f, (capR - 0.5f) * 2.0f, (capR - 0.5f) * 2.0f, 0.9f);

    // Crisp white Supernova pointer stripe
    juce::Path ptr;
    ptr.addRoundedRectangle(-1.35f, -radius * 0.94f, 2.7f, radius * 0.62f, 1.0f);
    ptr.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(juce::Colour(0xFFF2F7FC));
    g.fillPath(ptr);
}

void SupernovaLookAndFeel::drawRackJack(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    const float r = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.46f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();

    // Outer metallic nut
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(cx - r + 1.0f, cy - r + 1.5f, r * 2.0f, r * 2.0f);

    juce::ColourGradient metal(juce::Colour(0xFFD6E2EC), cx - r * 0.5f, cy - r * 0.5f,
                               juce::Colour(0xFF536372), cx + r * 0.6f, cy + r * 0.6f, false);
    g.setGradientFill(metal);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    // Inner bevel ring
    const float r2 = r * 0.78f;
    g.setColour(juce::Colour(0xFF202A34));
    g.fillEllipse(cx - r2, cy - r2, r2 * 2.0f, r2 * 2.0f);

    // Chrome contact collar
    const float r3 = r * 0.62f;
    g.setColour(juce::Colour(0xFFBAC8D6));
    g.drawEllipse(cx - r3, cy - r3, r3 * 2.0f, r3 * 2.0f, 1.5f);

    // Dark socket hole
    const float r4 = r * 0.48f;
    g.setColour(juce::Colour(0xFF04070B));
    g.fillEllipse(cx - r4, cy - r4, r4 * 2.0f, r4 * 2.0f);
}

HardwareLedButton::HardwareLedButton(const juce::String& labelText, bool isSmall, bool showLedOnButton)
    : juce::Button(labelText), smallStyle(isSmall), redLedCenter(showLedOnButton)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void HardwareLedButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    const auto b = getLocalBounds().toFloat();
    const float btnDia = smallStyle ? 11.5f : 14.5f;
    const float cx = b.getCentreX();
    const float cy = labelAbove ? (b.getBottom() - btnDia * 0.55f) : (b.getY() + btnDia * 0.58f);
    const float r = btnDia * 0.5f;

    // Button bezel shadow
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(cx - r - 1.0f, cy - r - 0.5f, (r + 1.0f) * 2.0f, (r + 1.3f) * 2.0f);

    // Red glow halo when lit (signature Supernova II glowing red buttons!)
    if (lit && redLedCenter)
    {
        juce::ColourGradient glow(Colors::LedRedGlow, cx, cy, juce::Colours::transparentBlack, cx + r * 2.1f, cy, true);
        g.setGradientFill(glow);
        g.fillEllipse(cx - r * 2.1f, cy - r * 2.1f, r * 4.2f, r * 4.2f);
    }

    // Tactile translucent dome cap
    if (lit && redLedCenter)
    {
        juce::ColourGradient onGrad(juce::Colour(0xFFFF7A85), cx - r * 0.3f, cy - r * 0.35f,
                                    juce::Colour(0xFFBF0B1C), cx + r * 0.4f, cy + r * 0.5f, true);
        g.setGradientFill(onGrad);
    }
    else
    {
        const juce::Colour topCol = highlighted ? juce::Colour(0xFF47505B) : juce::Colour(0xFF343B44);
        const juce::Colour botCol = down ? juce::Colour(0xFF0A0D10) : juce::Colour(0xFF12161C);
        juce::ColourGradient offGrad(topCol, cx - r * 0.3f, cy - r * 0.35f,
                                     botCol, cx + r * 0.4f, cy + r * 0.5f, true);
        g.setGradientFill(offGrad);
    }
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    // Top specular glass highlight
    g.setColour(juce::Colours::white.withAlpha(lit ? 0.55f : 0.22f));
    g.fillEllipse(cx - r * 0.45f, cy - r * 0.62f, r * 0.72f, r * 0.42f);

    // Label silkscreen text
    if (getButtonText().isNotEmpty())
    {
        g.setColour(textCol);
        g.setFont(juce::FontOptions(smallStyle ? 8.8f : 9.4f, juce::Font::plain));
        auto textRect = labelAbove
                            ? juce::Rectangle<float>(b.getX() - 4.0f, b.getY(), b.getWidth() + 8.0f, b.getHeight() - btnDia - 1.0f)
                            : juce::Rectangle<float>(b.getX() - 4.0f, cy + r + 1.0f, b.getWidth() + 8.0f, b.getBottom() - (cy + r + 1.0f));
        g.drawFittedText(getButtonText(), textRect.toNearestInt(), juce::Justification::centred, 2, 0.85f);
    }
}

SupernovaLcd::SupernovaLcd()
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void SupernovaLcd::setLines(const juce::String& line1, const juce::String& line2)
{
    mainLine1 = line1;
    mainLine2 = line2;
    repaint();
}

void SupernovaLcd::showTempParameter(const juce::String& paramName, const juce::String& valueStr)
{
    tempLine1 = paramName;
    tempLine2 = valueStr;
    tempExpiryMs = juce::Time::currentTimeMillis() + 1800;
    repaint();
}

void SupernovaLcd::mouseDown(const juce::MouseEvent&)
{
    if (onClick) onClick();
}

void SupernovaLcd::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // Recessed deep dark bezel (matching photo!)
    g.setColour(juce::Colour(0xFF06111D));
    g.fillRoundedRectangle(b, 3.0f);

    // Inner bevel shadow
    const auto inner = b.reduced(6.0f, 5.5f);
    juce::ColourGradient screenBg(juce::Colour(0xFF061629), inner.getCentreX(), inner.getY(),
                                  juce::Colour(0xFF030B16), inner.getCentreX(), inner.getBottom(), false);
    g.setGradientFill(screenBg);
    g.fillRoundedRectangle(inner, 2.0f);

    // Subtle blue backlight ambient bloom inside LCD glass
    juce::ColourGradient bloom(Colors::LcdGlowBlue.withAlpha(0.18f), inner.getCentreX(), inner.getCentreY(),
                               juce::Colours::transparentBlack, inner.getRight(), inner.getBottom(), true);
    g.setGradientFill(bloom);
    g.fillRoundedRectangle(inner, 2.0f);

    // Subtle recessed top/left bezel lip
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawRoundedRectangle(inner, 2.0f, 1.5f);
    g.setColour(juce::Colour(0xFF285F91).withAlpha(0.45f));
    g.drawRoundedRectangle(b.reduced(0.5f), 3.0f, 1.0f);

    const bool showTemp = (juce::Time::currentTimeMillis() < tempExpiryMs) && tempLine1.isNotEmpty();
    const juce::String l1 = showTemp ? tempLine1 : mainLine1;
    const juce::String l2 = showTemp ? tempLine2 : mainLine2;

    const auto textArea = inner.reduced(10.0f, 8.0f);
    const float rowH = textArea.getHeight() * 0.5f;

    juce::Font lcdFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 21.0f, juce::Font::bold));

    // Glowing cyan-blue dot-matrix text (2-pass bloom + sharp foreground)
    g.setFont(lcdFont);
    g.setColour(Colors::LcdGlowBlue.withAlpha(0.45f));
    g.drawText(l1, textArea.withHeight(rowH).translated(0.0f, 0.8f), juce::Justification::centredLeft, false);
    g.drawText(l2, textArea.withTrimmedTop(rowH).translated(0.0f, 0.8f), juce::Justification::centredRight, false);

    g.setColour(Colors::LcdTextBright);
    g.drawText(l1, textArea.withHeight(rowH), juce::Justification::centredLeft, false);
    g.drawText(l2, textArea.withTrimmedTop(rowH), juce::Justification::centredRight, false);
}

} // namespace sn2ui
