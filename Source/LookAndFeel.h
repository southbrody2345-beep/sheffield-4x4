#pragma once
// =====================================================================
//  LookAndFeel.h  -  black / charcoal / neon-green "premium" look
//  Change the colours in the Theme block to restyle the whole plugin.
// =====================================================================
#include <juce_gui_basics/juce_gui_basics.h>

namespace s4::Theme
{
inline const juce::Colour background { 0xff050505 };   // black
inline const juce::Colour panel      { 0xff222426 };   // charcoal
inline const juce::Colour panelTop   { 0xff2a2c2f };   // charcoal (lighter, for gradients)
inline const juce::Colour panelEdge  { 0xff383b3f };
inline const juce::Colour inset      { 0xff0b0c0d };   // dark wells (displays, value boxes)
inline const juce::Colour grid       { 0xff2b2e31 };
inline const juce::Colour green      { 0xff39ff14 };   // neon green
inline const juce::Colour greenDim   { 0xff1b7a0c };
inline const juce::Colour text       { 0xffd2d5d8 };   // light grey
inline const juce::Colour textDim    { 0xff80858a };   // mid grey labels
inline const juce::Colour knobLight  { 0xff3d4044 };
inline const juce::Colour knobDark   { 0xff17181a };
}

namespace s4
{
class SheffieldLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SheffieldLookAndFeel()
    {
        using namespace juce;

        // Replace JUCE's default (blue) palette so no stray blue can ever appear
        setColourScheme (LookAndFeel_V4::ColourScheme (Theme::background, Theme::panel, Theme::panel,
                                                       Theme::panelEdge, Theme::text, Theme::green,
                                                       Colour (0xff050505), Theme::green, Theme::text));

        setColour (ResizableWindow::backgroundColourId, Theme::background);

        setColour (ComboBox::backgroundColourId, Theme::inset);
        setColour (ComboBox::textColourId,       Theme::text);
        setColour (ComboBox::outlineColourId,    Theme::panelEdge);
        setColour (ComboBox::arrowColourId,      Theme::green);
        setColour (ComboBox::focusedOutlineColourId, Theme::greenDim);

        setColour (PopupMenu::backgroundColourId,            Theme::panel);
        setColour (PopupMenu::textColourId,                  Theme::text);
        setColour (PopupMenu::highlightedBackgroundColourId, Theme::green);
        setColour (PopupMenu::highlightedTextColourId,       Colour (0xff050505));

        setColour (Label::textColourId, Theme::textDim);

        setColour (Slider::textBoxTextColourId,       Theme::text);
        setColour (Slider::textBoxOutlineColourId,    Colours::transparentBlack);
        setColour (Slider::textBoxBackgroundColourId, Theme::inset);
        setColour (Slider::textBoxHighlightColourId,  Theme::greenDim);

        setColour (TextEditor::backgroundColourId,     Theme::inset);
        setColour (TextEditor::textColourId,           Theme::text);
        setColour (TextEditor::highlightColourId,      Theme::greenDim);
        setColour (TextEditor::highlightedTextColourId, Theme::text);
        setColour (TextEditor::focusedOutlineColourId, Theme::green);
        setColour (CaretComponent::caretColourId,      Theme::green);

        setColour (TooltipWindow::backgroundColourId, Theme::panel);
        setColour (TooltipWindow::textColourId,       Theme::text);
        setColour (TooltipWindow::outlineColourId,    Theme::greenDim);

        setColour (TextButton::buttonColourId,   Theme::inset);
        setColour (TextButton::buttonOnColourId, Theme::green);
        setColour (TextButton::textColourOffId,  Theme::textDim);
        setColour (TextButton::textColourOnId,   Colour (0xff050505));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace juce;
        auto bounds = Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
        const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float lineW = 3.5f;
        const float arcR = radius - lineW * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);

        // dark track
        Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (Theme::inset);
        g.strokePath (track, PathStrokeType (lineW + 1.5f, PathStrokeType::curved, PathStrokeType::rounded));

        // glowing value arc (starts at the middle for +/- knobs)
        float fromAngle = startAngle;
        if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
            fromAngle = startAngle + (float) slider.valueToProportionOfLength (0.0) * (endAngle - startAngle);

        Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                             jmin (fromAngle, angle), jmax (fromAngle, angle), true);
        const auto glow = slider.isEnabled() ? Theme::green : Theme::greenDim;
        g.setColour (glow.withAlpha (0.14f));
        g.strokePath (value, PathStrokeType (lineW + 7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (glow.withAlpha (0.30f));
        g.strokePath (value, PathStrokeType (lineW + 3.5f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (glow);
        g.strokePath (value, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

        // knob body (brushed charcoal) + pointer
        const float bodyR = radius * 0.62f;
        g.setGradientFill (ColourGradient (Theme::knobLight, centre.x - bodyR * 0.5f, centre.y - bodyR * 0.6f,
                                           Theme::knobDark,  centre.x + bodyR * 0.6f, centre.y + bodyR * 0.7f, true));
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (Colours::black.withAlpha (0.7f));
        g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

        Path pointer;
        pointer.addRoundedRectangle (-1.6f, -bodyR + 2.0f, 3.2f, bodyR * 0.55f, 1.6f);
        const auto xf = AffineTransform::rotation (angle).translated (centre.x, centre.y);
        g.setColour (glow.withAlpha (0.35f));
        g.strokePath (pointer, PathStrokeType (3.0f), xf);
        g.setColour (glow);
        g.fillPath (pointer, xf);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle style,
                           juce::Slider& slider) override
    {
        using namespace juce;
        if (style != Slider::LinearBar)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minPos, maxPos, style, slider);
            return;
        }

        // Pitch bar inside each sequencer step
        auto r = Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (0.5f);
        g.setColour (Theme::inset);
        g.fillRoundedRectangle (r, 4.0f);

        const float zeroX = r.getX() + (float) slider.valueToProportionOfLength (0.0) * r.getWidth();
        const float valX  = r.getX() + (float) slider.valueToProportionOfLength (slider.getValue()) * r.getWidth();

        g.setColour (Theme::green.withAlpha (0.55f));
        g.fillRect (Rectangle<float> (jmin (zeroX, valX), r.getY() + 1.0f, std::abs (valX - zeroX), r.getHeight() - 2.0f));

        g.setColour (Theme::textDim);
        g.fillRect (zeroX - 0.5f, r.getY() + 2.0f, 1.0f, r.getHeight() - 4.0f);

        g.setColour (Theme::panelEdge);
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool highlighted, bool down) override
    {
        auto r = button.getLocalBounds().toFloat().reduced (0.5f);
        auto c = backgroundColour;
        if (highlighted) c = c.brighter (0.12f);
        if (down)        c = c.brighter (0.25f);

        if (button.getToggleState())   // lit-up "on" state: soft neon glow
        {
            g.setColour (Theme::green.withAlpha (0.18f));
            g.fillRoundedRectangle (r.expanded (0.0f), 6.0f);
        }
        g.setColour (c);
        g.fillRoundedRectangle (r.reduced (button.getToggleState() ? 1.0f : 0.0f), 5.0f);
        g.setColour (button.getToggleState() ? Theme::green.withAlpha (0.9f) : Theme::panelEdge);
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }
};
} // namespace s4
