#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// The look of the whole app, modelled on the top panel of a small combo amp:
// an oxblood cabinet, a flat matte-brown control panel with thin cream lines
// printed on it, chicken-head knobs, small black push buttons, and amber lamps
// for anything that is on. Deliberately plain: flat surfaces, no textures.
namespace amp
{
    // ---- Palette -------------------------------------------------------------
    inline const juce::Colour tolex      { 0xff211415 };   // cabinet (oxblood, kept dark)
    inline const juce::Colour tolexHi    { 0xff2a191a };
    inline const juce::Colour panel      { 0xff2d211e };   // matte brown control panel
    inline const juce::Colour panelHi    { 0xff352723 };
    inline const juce::Colour inset      { 0xff181110 };   // recessed windows
    inline const juce::Colour line       { 0xff4a3a34 };   // hairlines
    inline const juce::Colour control    { 0xff3b2d29 };   // button body
    inline const juce::Colour brass      { 0xffc9b48f };   // printed cream line, strong
    inline const juce::Colour brassDim   { 0xff75655a };   // printed cream line, soft
    inline const juce::Colour gold       { 0xffe6d5b0 };   // badge lettering
    inline const juce::Colour cream      { 0xffe8dec8 };
    inline const juce::Colour text       { 0xffefe6d4 };
    inline const juce::Colour muted      { 0xffa8998a };
    inline const juce::Colour amber      { 0xfff39a2b };   // lit lamp
    inline const juce::Colour amberHi    { 0xffffc071 };
    inline const juce::Colour amberDeep  { 0xff8f4f17 };
    inline const juce::Colour selection  { 0xff5a3a1f };   // selected rows
    inline const juce::Colour red        { 0xffd9503a };
    inline const juce::Colour redDeep    { 0xff9a3327 };
    inline const juce::Colour green      { 0xff7cc489 };   // in tune / good
    inline const juce::Colour ink        { 0xff1a1211 };   // lettering on light surfaces
    inline const juce::Colour knobBlack  { 0xff151110 };
    inline const juce::Colour knobCream  { 0xffe6dcc6 };

    // Lettering colour that reads on the given surface.
    inline juce::Colour inkOn (juce::Colour surface)
    {
        return surface.getPerceivedBrightness() > 0.56f ? ink : text;
    }

    // The badge lettering.
    inline juce::FontOptions logoFont (float height)
    {
        return juce::FontOptions ("Georgia", height, juce::Font::bold | juce::Font::italic);
    }

    // ---- Surfaces ------------------------------------------------------------
    // The cabinet behind everything.
    inline void fillTolex (juce::Graphics& g, juce::Rectangle<int> area)
    {
        g.setColour (tolex);
        g.fillRect (area);
    }

    // A control panel: flat matte brown with a thin printed line around it.
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius = 8.0f)
    {
        if (r.isEmpty())
            return;

        radius = juce::jmin (radius, 8.0f);
        g.setColour (panel);
        g.fillRoundedRectangle (r, radius);
        g.setColour (brassDim.withAlpha (0.45f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }

    // A recessed window, darker than the panel.
    inline void drawInset (juce::Graphics& g, juce::Rectangle<float> r, float radius = 6.0f,
                           juce::Colour fill = inset)
    {
        if (r.isEmpty())
            return;

        radius = juce::jmin (radius, 6.0f);
        g.setColour (fill);
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }

    // The area the pedals stand on.
    inline void drawGrille (juce::Graphics& g, juce::Rectangle<float> r, float radius = 6.0f)
    {
        drawInset (g, r, radius, juce::Colour (0xff1d1413));
    }

    // The strip across the top: same matte panel, one printed line underneath.
    inline void drawFaceplate (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (panel);
        g.fillRect (r);
        g.setColour (brassDim.withAlpha (0.6f));
        g.fillRect (r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);
    }

    // ---- Hardware ------------------------------------------------------------
    // A small indicator lamp.
    inline void drawJewel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour, bool lit)
    {
        const float side = juce::jmin (r.getWidth(), r.getHeight()) * 0.78f;
        r = r.withSizeKeepingCentre (side, side);

        if (lit)
        {
            g.setColour (colour.withAlpha (0.22f));
            g.fillEllipse (r.expanded (side * 0.28f));
        }
        g.setColour (lit ? colour : colour.darker (1.5f).interpolatedWith (juce::Colours::black, 0.45f));
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (r, 1.0f);
    }

    // A square push button that lights up when it is on.
    inline void drawToggleSwitch (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour lamp = amber)
    {
        const float side = juce::jmin (r.getWidth(), r.getHeight()) * 0.74f;
        r = r.withSizeKeepingCentre (side, side);

        if (on)
        {
            g.setColour (lamp.withAlpha (0.20f));
            g.fillRoundedRectangle (r.expanded (2.5f), 4.5f);
        }
        g.setColour (on ? lamp : knobBlack);
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (on ? lamp.darker (0.5f) : brassDim.withAlpha (0.7f));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
    }

    // A chicken-head knob: a round base with a tapered pointer, and small dots
    // printed around it for the scale.
    inline void drawKnob (juce::Graphics& g, juce::Rectangle<float> bounds, float position,
                          float startAngle, float endAngle, bool enabled = true,
                          juce::Colour body = knobBlack)
    {
        const float side = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto centre = bounds.getCentre();
        const float radius = juce::jmax (6.0f, side * 0.5f - 9.0f);
        const float angle = startAngle + position * (endAngle - startAngle);
        const float alpha = enabled ? 1.0f : 0.45f;

        // printed scale
        g.setColour (cream.withAlpha (0.45f * alpha));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
            const float d = radius + 6.0f, dot = i % 5 == 0 ? 1.6f : 1.0f;
            g.fillEllipse (centre.x + std::sin (a) * d - dot, centre.y - std::cos (a) * d - dot, dot * 2.0f, dot * 2.0f);
        }

        const bool light = body.getPerceivedBrightness() > 0.5f;
        const auto base = juce::Rectangle<float> (radius * 1.5f, radius * 1.5f).withCentre (centre);

        g.setColour (juce::Colours::black.withAlpha (0.35f * alpha));
        g.fillEllipse (base.translated (0.0f, 2.0f));
        g.setColour (body.withMultipliedAlpha (alpha));
        g.fillEllipse (base);

        // pointer: wide at the tail, narrowing to the tip
        juce::Path pointer;
        pointer.startNewSubPath (-radius * 0.34f, radius * 0.50f);
        pointer.lineTo (radius * 0.34f, radius * 0.50f);
        pointer.lineTo (radius * 0.13f, -radius * 1.02f);
        pointer.lineTo (-radius * 0.13f, -radius * 1.02f);
        pointer.closeSubPath();
        pointer = pointer.createPathWithRoundedCorners (radius * 0.12f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

        g.setColour ((light ? body.darker (0.06f) : body.brighter (0.10f)).withMultipliedAlpha (alpha));
        g.fillPath (pointer);
        g.setColour (juce::Colours::black.withAlpha ((light ? 0.35f : 0.6f) * alpha));
        g.strokePath (pointer, juce::PathStrokeType (1.0f));

        // index line on the tip
        g.setColour ((light ? ink : cream).withMultipliedAlpha (alpha));
        g.drawLine (centre.x + std::sin (angle) * radius * 0.45f, centre.y - std::cos (angle) * radius * 0.45f,
                    centre.x + std::sin (angle) * radius * 0.94f, centre.y - std::cos (angle) * radius * 0.94f, 1.6f);
    }

    // The vent in the chassis: slanted slots with the glow of the amp behind
    // them. glow: 0 = off, 1 = driven hard.
    inline void drawVent (juce::Graphics& g, juce::Rectangle<float> r, float glow)
    {
        glow = juce::jlimit (0.0f, 1.0f, glow);
        const float slotH = 3.0f, gap = 3.0f, slant = 4.0f;
        const int rows = juce::jmax (1, (int) ((r.getHeight() + gap) / (slotH + gap)));
        const float top = r.getCentreY() - ((float) rows * (slotH + gap) - gap) * 0.5f;

        for (int i = 0; i < rows; ++i)
        {
            const float y = top + (float) i * (slotH + gap);
            // each row steps sideways, so the block of slots leans like a louvre
            const float inset = 0.0f;
            const float lean = (float) (rows - 1 - i) * 3.0f - (float) (rows - 1) * 1.5f;
            juce::Path slot;
            slot.startNewSubPath (r.getX() + inset + slant + lean, y);
            slot.lineTo (r.getRight() - inset + lean, y);
            slot.lineTo (r.getRight() - inset - slant + lean, y + slotH);
            slot.lineTo (r.getX() + inset + lean, y + slotH);
            slot.closeSubPath();

            g.setColour (knobBlack);
            g.fillPath (slot);
            g.setColour (amber.withAlpha (glow));
            g.fillPath (slot);
        }
    }

    // ---- Needle gauge --------------------------------------------------------
    // A dark dial with cream markings. The caller draws its own scale with
    // point(), then the needle on top.
    struct Dial
    {
        juce::Point<float> pivot;
        float radius = 0.0f;
        juce::Rectangle<float> face;
        static constexpr float halfSweep = 0.7854f;   // 45 degrees either side

        // t: -1 (full left) .. +1 (full right); f: fraction of the needle length
        juce::Point<float> point (float t, float f) const
        {
            const float a = juce::jlimit (-1.08f, 1.08f, t) * halfSweep;
            return { pivot.x + std::sin (a) * radius * f, pivot.y - std::cos (a) * radius * f };
        }
    };

    // Colour for markings printed on the dial.
    inline juce::Colour dialInk (float alpha = 1.0f)    { return cream.withAlpha (0.8f * alpha); }

    inline Dial drawDialFace (juce::Graphics& g, juce::Rectangle<float> r, bool = true)
    {
        drawInset (g, r, 6.0f);

        Dial d;
        d.face = r.reduced (4.0f);
        d.radius = juce::jmin ((d.face.getHeight() - 8.0f) / 1.14f, (d.face.getWidth() * 0.5f - 8.0f) / 0.7071f);
        d.pivot = { d.face.getCentreX(), d.face.getBottom() - 5.0f - d.radius * 0.10f };
        return d;
    }

    inline void drawDialNeedle (juce::Graphics& g, const Dial& d, float t, juce::Colour colour = amber)
    {
        g.setColour (colour);
        g.drawLine ({ d.point (t, 0.06f), d.point (t, 0.98f) }, 1.8f);
        g.setColour (knobBlack.brighter (0.25f));
        g.fillEllipse (juce::Rectangle<float> (d.radius * 0.2f, d.radius * 0.2f).withCentre (d.pivot));
        g.setColour (brassDim);
        g.drawEllipse (juce::Rectangle<float> (d.radius * 0.2f, d.radius * 0.2f).withCentre (d.pivot), 1.0f);
    }
}

// =============================================================================
// Application-wide look and feel built on the amp palette.
class AmpLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AmpLookAndFeel()
        : juce::LookAndFeel_V4 ({ amp::tolex, amp::control, amp::panel, amp::line, amp::text,
                                  amp::amberDeep, amp::text, amp::amber, amp::text })
    {
        using namespace juce;

        setColour (ResizableWindow::backgroundColourId, amp::tolex);
        setColour (DocumentWindow::textColourId, amp::text);
        setColour (Label::textColourId, amp::text);

        setColour (TextButton::buttonColourId, amp::control);
        setColour (TextButton::buttonOnColourId, amp::amber);
        setColour (TextButton::textColourOffId, amp::text);
        setColour (TextButton::textColourOnId, amp::ink);

        setColour (ToggleButton::textColourId, amp::text);
        setColour (ToggleButton::tickColourId, amp::amber);
        setColour (ToggleButton::tickDisabledColourId, amp::muted);

        setColour (Slider::thumbColourId, amp::knobCream);
        setColour (Slider::trackColourId, amp::amber);
        setColour (Slider::backgroundColourId, amp::inset);
        setColour (Slider::rotarySliderFillColourId, amp::knobBlack);
        setColour (Slider::rotarySliderOutlineColourId, amp::inset);
        setColour (Slider::textBoxTextColourId, amp::cream);
        setColour (Slider::textBoxBackgroundColourId, amp::inset);
        setColour (Slider::textBoxOutlineColourId, amp::line);
        setColour (Slider::textBoxHighlightColourId, amp::amberDeep);

        setColour (ComboBox::backgroundColourId, amp::inset);
        setColour (ComboBox::textColourId, amp::text);
        setColour (ComboBox::outlineColourId, amp::line);
        setColour (ComboBox::arrowColourId, amp::cream);
        setColour (ComboBox::focusedOutlineColourId, amp::brassDim);

        setColour (PopupMenu::backgroundColourId, amp::panel);
        setColour (PopupMenu::textColourId, amp::text);
        setColour (PopupMenu::headerTextColourId, amp::muted);
        setColour (PopupMenu::highlightedBackgroundColourId, amp::amber);
        setColour (PopupMenu::highlightedTextColourId, amp::ink);

        setColour (TextEditor::backgroundColourId, amp::inset);
        setColour (TextEditor::textColourId, amp::text);
        setColour (TextEditor::outlineColourId, amp::line);
        setColour (TextEditor::focusedOutlineColourId, amp::amber);
        setColour (TextEditor::highlightColourId, amp::amberDeep);
        setColour (TextEditor::highlightedTextColourId, amp::text);
        setColour (CaretComponent::caretColourId, amp::amberHi);

        setColour (ListBox::backgroundColourId, amp::inset);
        setColour (ListBox::textColourId, amp::text);
        setColour (ListBox::outlineColourId, amp::line);

        setColour (ScrollBar::thumbColourId, amp::brassDim);
        setColour (ScrollBar::trackColourId, juce::Colours::transparentBlack);

        setColour (AlertWindow::backgroundColourId, amp::panel);
        setColour (AlertWindow::textColourId, amp::text);
        setColour (AlertWindow::outlineColourId, amp::brassDim);

        setColour (TooltipWindow::backgroundColourId, amp::panelHi);
        setColour (TooltipWindow::textColourId, amp::cream);
        setColour (TooltipWindow::outlineColourId, amp::brassDim);

        setColour (ProgressBar::backgroundColourId, amp::inset);
        setColour (ProgressBar::foregroundColourId, amp::amber);

        setColour (TableHeaderComponent::backgroundColourId, amp::panelHi);
        setColour (TableHeaderComponent::textColourId, amp::cream);
        setColour (TableHeaderComponent::outlineColourId, amp::line);

        setColour (GroupComponent::outlineColourId, amp::line);
        setColour (GroupComponent::textColourId, amp::muted);
        setColour (HyperlinkButton::textColourId, amp::amberHi);
    }

    // ---- Buttons: flat caps that light amber when latched --------------------
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool highlighted, bool down) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f, 0.5f);
        const float corner = juce::jmin (4.0f, bounds.getHeight() * 0.25f);

        auto base = backgroundColour;
        if (! button.isEnabled())
            base = base.withMultipliedSaturation (0.4f).interpolatedWith (amp::panel, 0.6f);
        if (highlighted && button.isEnabled())
            base = base.brighter (0.08f);
        if (down)
            base = base.darker (0.2f);

        const bool left = button.isConnectedOnLeft(), right = button.isConnectedOnRight();
        const bool top = button.isConnectedOnTop(), bottom = button.isConnectedOnBottom();

        juce::Path shape;
        shape.addRoundedRectangle (bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                                   corner, corner, ! (left || top), ! (right || top),
                                   ! (left || bottom), ! (right || bottom));
        g.setColour (base);
        g.fillPath (shape);

        const bool dark = base.getPerceivedBrightness() < 0.3f;
        g.setColour (dark ? amp::brassDim.withAlpha (button.isEnabled() ? 0.55f : 0.25f) : base.darker (0.45f));
        g.strokePath (shape, juce::PathStrokeType (1.0f));
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool down) override
    {
        const auto font = getTextButtonFont (button, button.getHeight());
        g.setFont (font);

        const bool on = button.getToggleState();
        const auto surface = button.findColour (on ? juce::TextButton::buttonOnColourId
                                                   : juce::TextButton::buttonColourId);
        auto colour = button.findColour (on ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId);

        // Keep the lettering readable whatever colour a panel gave the button.
        if (button.isEnabled() && surface.getAlpha() > 0x80
            && std::abs (surface.getPerceivedBrightness() - colour.getPerceivedBrightness()) < 0.35f)
            colour = amp::inkOn (surface);

        g.setColour (colour.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.45f));

        const int yIndent = juce::jmin (4, button.proportionOfHeight (0.3f));
        const int cornerSize = juce::jmin (button.getHeight(), button.getWidth()) / 2;
        const int fontHeight = juce::roundToInt (font.getHeight() * 0.6f);
        const int leftIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnLeft() ? 4 : 2));
        const int rightIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnRight() ? 4 : 2));
        const int textWidth = button.getWidth() - leftIndent - rightIndent;

        if (textWidth > 0)
            g.drawFittedText (button.getButtonText(), leftIndent, yIndent + (down ? 1 : 0), textWidth,
                              button.getHeight() - yIndent * 2, juce::Justification::centred, 2);
    }

    // ---- Toggle: a square lamp button instead of a tick box ------------------
    void drawTickBox (juce::Graphics& g, juce::Component& component, float x, float y, float w, float h,
                      bool ticked, bool isEnabled, bool, bool) override
    {
        g.setOpacity (isEnabled ? 1.0f : 0.5f);
        amp::drawToggleSwitch (g, juce::Rectangle<float> (x, y, w, h), ticked,
                               component.findColour (juce::ToggleButton::tickColourId));
        g.setOpacity (1.0f);
    }

    // ---- Sliders ---------------------------------------------------------------
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical)
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minPos, maxPos, style, slider);
            return;
        }

        const bool horizontal = style == juce::Slider::LinearHorizontal;
        const float alpha = slider.isEnabled() ? 1.0f : 0.45f;
        const float trackW = 4.0f;

        const auto track = horizontal
            ? juce::Rectangle<float> ((float) x, (float) y + (float) height * 0.5f - trackW * 0.5f, (float) width, trackW)
            : juce::Rectangle<float> ((float) x + (float) width * 0.5f - trackW * 0.5f, (float) y, trackW, (float) height);

        g.setColour (slider.findColour (juce::Slider::backgroundColourId).withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (track, trackW * 0.5f);

        const auto fill = horizontal ? track.withRight (juce::jmax (track.getX() + trackW, sliderPos))
                                     : track.withTop (juce::jmin (track.getBottom() - trackW, sliderPos));
        g.setColour (slider.findColour (juce::Slider::trackColourId).withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (fill, trackW * 0.5f);

        // fader cap
        const auto cap = (horizontal ? juce::Rectangle<float> (10.0f, 16.0f).withCentre ({ sliderPos, track.getCentreY() })
                                     : juce::Rectangle<float> (16.0f, 10.0f).withCentre ({ track.getCentreX(), sliderPos }));
        const auto capColour = slider.findColour (juce::Slider::thumbColourId);
        g.setColour (capColour.withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (cap, 2.5f);
        g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
        g.drawRoundedRectangle (cap, 2.5f, 1.0f);
    }

    int getSliderThumbRadius (juce::Slider&) override { return 8; }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        amp::drawKnob (g, juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height),
                       position, startAngle, endAngle, slider.isEnabled(),
                       slider.findColour (juce::Slider::rotarySliderFillColourId));
    }

    // ---- Combo boxes -----------------------------------------------------------
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        const float corner = juce::jmin (4.0f, bounds.getHeight() * 0.25f);
        const float alpha = box.isEnabled() ? 1.0f : 0.5f;

        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (bounds, corner);
        g.setColour (box.findColour (box.hasKeyboardFocus (true) ? juce::ComboBox::focusedOutlineColourId
                                                                 : juce::ComboBox::outlineColourId).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (bounds, corner, 1.0f);

        const auto arrowZone = juce::Rectangle<float> ((float) width - 24.0f, 0.0f, 14.0f, (float) height);
        juce::Path arrow;
        arrow.startNewSubPath (arrowZone.getX() + 2.0f, arrowZone.getCentreY() - 2.0f);
        arrow.lineTo (arrowZone.getCentreX(), arrowZone.getCentreY() + 3.0f);
        arrow.lineTo (arrowZone.getRight() - 2.0f, arrowZone.getCentreY() - 2.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId).withMultipliedAlpha (0.8f * alpha));
        g.strokePath (arrow, juce::PathStrokeType (1.6f));
    }

    // ---- Popup menus -----------------------------------------------------------
    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
        g.setColour (amp::brassDim.withAlpha (0.7f));
        g.drawRect (0, 0, width, height, 1);
    }

    // ---- Scroll bars -----------------------------------------------------------
    void drawScrollbar (juce::Graphics& g, juce::ScrollBar& bar, int x, int y, int width, int height,
                        bool vertical, int thumbStart, int thumbSize, bool over, bool down) override
    {
        if (thumbSize <= 0)
            return;

        const auto thumb = (vertical ? juce::Rectangle<float> ((float) x, (float) thumbStart, (float) width, (float) thumbSize)
                                     : juce::Rectangle<float> ((float) thumbStart, (float) y, (float) thumbSize, (float) height))
                               .reduced (2.5f);
        g.setColour ((over || down) ? amp::brass : bar.findColour (juce::ScrollBar::thumbColourId));
        g.fillRoundedRectangle (thumb, juce::jmin (thumb.getWidth(), thumb.getHeight()) * 0.5f);
    }
};
