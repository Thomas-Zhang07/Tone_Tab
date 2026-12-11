#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// The look of the whole app: a vintage tube amplifier. Black tolex for the
// background, a brass-trimmed control panel, cream lettering, amber valve
// glow for anything that is "on", jewel pilot lamps and chicken-head style
// knobs. Every panel takes its colours and its hardware drawing from here.
namespace amp
{
    // ---- Palette -------------------------------------------------------------
    inline const juce::Colour tolex      { 0xff131110 };   // cabinet covering
    inline const juce::Colour tolexHi    { 0xff1b1816 };
    inline const juce::Colour panel      { 0xff201b18 };   // raised panels
    inline const juce::Colour panelHi    { 0xff2b2521 };
    inline const juce::Colour inset      { 0xff0f0d0c };   // recessed windows
    inline const juce::Colour line       { 0xff3a312a };   // hairlines
    inline const juce::Colour control    { 0xff352d27 };   // button body
    inline const juce::Colour brass      { 0xffb8975a };
    inline const juce::Colour brassDim   { 0xff6e5a38 };
    inline const juce::Colour gold       { 0xffdcb86c };
    inline const juce::Colour cream      { 0xffefe4c8 };
    inline const juce::Colour text       { 0xfff1e9d6 };
    inline const juce::Colour muted      { 0xffa69c8a };
    inline const juce::Colour amber      { 0xfff0a43a };   // valve glow
    inline const juce::Colour amberHi    { 0xffffc978 };
    inline const juce::Colour amberDeep  { 0xff9a5a1c };
    inline const juce::Colour selection  { 0xff5a3d1c };   // selected rows
    inline const juce::Colour red        { 0xffd2452f };   // record / jewel lamp
    inline const juce::Colour redDeep    { 0xff9c2f22 };
    inline const juce::Colour green      { 0xff6fc27a };   // in tune / good
    inline const juce::Colour ink        { 0xff1a1410 };   // lettering on light surfaces

    // Lettering colour that reads on the given surface.
    inline juce::Colour inkOn (juce::Colour surface)
    {
        return surface.getPerceivedBrightness() > 0.56f ? ink : text;
    }

    // The amp badge: an italic serif, like a script logo plate.
    inline juce::FontOptions logoFont (float height)
    {
        return juce::FontOptions ("Georgia", height, juce::Font::bold | juce::Font::italic);
    }

    // ---- Textures ------------------------------------------------------------
    // Fine pebbled grain of amp tolex.
    inline const juce::Image& tolexTile()
    {
        static const juce::Image tile = []
        {
            juce::Image img (juce::Image::RGB, 128, 128, false);
            juce::Random rng (0x70fe);
            juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < 128; ++y)
                for (int x = 0; x < 128; ++x)
                {
                    const int v = rng.nextInt (11) - 5 + (rng.nextInt (24) == 0 ? 7 : 0);
                    data.setPixelColour (x, y, juce::Colour ((juce::uint8) juce::jlimit (0, 255, 0x13 + v),
                                                            (juce::uint8) juce::jlimit (0, 255, 0x11 + v),
                                                            (juce::uint8) juce::jlimit (0, 255, 0x10 + v)));
                }
            return img;
        }();
        return tile;
    }

    // Woven speaker grille cloth, kept dark so things on top stay readable.
    inline const juce::Image& grilleTile()
    {
        static const juce::Image tile = []
        {
            juce::Image img (juce::Image::RGB, 12, 12, false);
            juce::Graphics g (img);
            g.fillAll (juce::Colour (0xff171310));
            g.setColour (juce::Colour (0xff2a231b));
            g.fillRect (0, 1, 7, 3);
            g.fillRect (6, 7, 6, 3);
            g.fillRect (0, 7, 1, 3);
            g.setColour (juce::Colour (0xff332a1f));
            g.fillRect (8, 0, 3, 5);
            g.fillRect (2, 6, 3, 5);
            g.setColour (juce::Colour (0xff4a3c26));
            g.fillRect (0, 2, 7, 1);
            g.fillRect (6, 8, 6, 1);
            g.setColour (juce::Colour (0xff5b4a2d));
            g.fillRect (9, 1, 1, 3);
            g.fillRect (3, 7, 1, 3);
            return img;
        }();
        return tile;
    }

    inline void fillTolex (juce::Graphics& g, juce::Rectangle<int> area)
    {
        g.setTiledImageFill (tolexTile(), 0, 0, 1.0f);
        g.fillRect (area);
    }

    // ---- Surfaces ------------------------------------------------------------
    // A raised panel: soft drop shadow, a little top light, brass hairline.
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius = 10.0f)
    {
        if (r.isEmpty())
            return;

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), radius);

        g.setGradientFill (juce::ColourGradient (panelHi, 0.0f, r.getY(), panel, 0.0f, r.getY() + 140.0f, false));
        g.fillRoundedRectangle (r, radius);

        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawRoundedRectangle (r.reduced (1.5f), radius - 1.0f, 1.0f);
        g.setColour (brassDim.withAlpha (0.55f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }

    // A recessed window: darker than the panel, shaded along the top edge.
    inline void drawInset (juce::Graphics& g, juce::Rectangle<float> r, float radius = 6.0f,
                           juce::Colour fill = inset)
    {
        if (r.isEmpty())
            return;

        g.setColour (fill);
        g.fillRoundedRectangle (r, radius);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.45f), 0.0f, r.getY(),
                                                 juce::Colours::transparentBlack, 0.0f, r.getY() + 10.0f, false));
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawLine (r.getX() + radius, r.getBottom() + 0.5f, r.getRight() - radius, r.getBottom() + 0.5f, 1.0f);
    }

    // Speaker cloth behind the pedal board and other "cabinet" areas.
    inline void drawGrille (juce::Graphics& g, juce::Rectangle<float> r, float radius = 8.0f)
    {
        if (r.isEmpty())
            return;

        g.setTiledImageFill (grilleTile(), (int) r.getX(), (int) r.getY(), 1.0f);
        g.fillRoundedRectangle (r, radius);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.55f), 0.0f, r.getY(),
                                                 juce::Colours::transparentBlack, 0.0f, r.getY() + 26.0f, false));
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
        g.setColour (brassDim.withAlpha (0.45f));
        g.drawRoundedRectangle (r.expanded (1.0f), radius + 1.0f, 1.0f);
    }

    // The control panel strip across the top of the amp.
    inline void drawFaceplate (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2722), 0.0f, r.getY(),
                                                 juce::Colour (0xff1a1614), 0.0f, r.getBottom(), false));
        g.fillRect (r);

        // brushed metal: faint horizontal streaks
        juce::Random rng (0xfa3e);
        for (float y = r.getY() + 1.0f; y < r.getBottom() - 3.0f; y += 2.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.012f + 0.02f * rng.nextFloat()));
            g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
        }

        // brass trim along the bottom edge
        const auto trim = r.withTop (r.getBottom() - 3.0f);
        g.setGradientFill (juce::ColourGradient (gold, 0.0f, trim.getY(), brassDim, 0.0f, trim.getBottom(), false));
        g.fillRect (trim);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.5f), 0.0f, r.getBottom(),
                                                 juce::Colours::transparentBlack, 0.0f, r.getBottom() + 8.0f, false));
        g.fillRect (r.getX(), r.getBottom(), r.getWidth(), 8.0f);
    }

    // ---- Hardware ------------------------------------------------------------
    inline void drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius = 3.5f)
    {
        const auto r = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9d4c8), r.getX(), r.getY(),
                                                 juce::Colour (0xff4d4a45), r.getRight(), r.getBottom(), false));
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (r, 0.8f);
        g.drawLine (centre.x - radius * 0.6f, centre.y + radius * 0.35f,
                    centre.x + radius * 0.6f, centre.y - radius * 0.35f, 1.0f);
    }

    // A jewel pilot lamp in a chrome bezel.
    inline void drawJewel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour, bool lit)
    {
        const float side = juce::jmin (r.getWidth(), r.getHeight());
        r = r.withSizeKeepingCentre (side, side);

        if (lit)
        {
            g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.45f), r.getCentreX(), r.getCentreY(),
                                                     colour.withAlpha (0.0f), r.getCentreX(), r.getCentreY() - side * 1.1f, true));
            g.fillEllipse (r.expanded (side * 0.6f));
        }

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe2ddd2), r.getX(), r.getY(),
                                                 juce::Colour (0xff55514b), r.getRight(), r.getBottom(), false));
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (r, 0.8f);

        const auto lens = r.reduced (side * 0.17f);
        if (lit)
            g.setGradientFill (juce::ColourGradient (colour.brighter (1.1f), lens.getCentreX(), lens.getCentreY(),
                                                     colour.darker (0.35f), lens.getCentreX(), lens.getY(), true));
        else
            g.setGradientFill (juce::ColourGradient (colour.darker (1.4f).interpolatedWith (juce::Colours::black, 0.35f),
                                                     lens.getCentreX(), lens.getCentreY(),
                                                     juce::Colours::black, lens.getCentreX(), lens.getY() - 2.0f, true));
        g.fillEllipse (lens);

        g.setColour (juce::Colours::white.withAlpha (lit ? 0.6f : 0.22f));
        g.fillEllipse (lens.getX() + lens.getWidth() * 0.2f, lens.getY() + lens.getHeight() * 0.14f,
                       lens.getWidth() * 0.32f, lens.getHeight() * 0.22f);
    }

    // An amp knob: fluted black skirt, brass cap, cream pointer, and a ring of
    // scale marks that light up amber as far as the current setting.
    inline void drawKnob (juce::Graphics& g, juce::Rectangle<float> bounds, float position,
                          float startAngle, float endAngle, bool enabled = true)
    {
        const float side = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto centre = bounds.getCentre();
        const float radius = juce::jmax (6.0f, side * 0.5f - 8.0f);
        const float angle = startAngle + position * (endAngle - startAngle);
        const float alpha = enabled ? 1.0f : 0.45f;

        // scale marks
        const int marks = 11;
        for (int i = 0; i < marks; ++i)
        {
            const float t = (float) i / (float) (marks - 1);
            const float a = startAngle + t * (endAngle - startAngle);
            const bool on = t <= position + 0.001f;
            const float inner = radius + 3.0f, outer = radius + (i % 5 == 0 ? 7.5f : 6.0f);
            g.setColour ((on ? amber : cream.withAlpha (0.32f)).withMultipliedAlpha (alpha));
            g.drawLine (centre.x + std::sin (a) * inner, centre.y - std::cos (a) * inner,
                        centre.x + std::sin (a) * outer, centre.y - std::cos (a) * outer,
                        i % 5 == 0 ? 1.8f : 1.2f);
        }

        const auto body = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);

        g.setColour (juce::Colours::black.withAlpha (0.5f * alpha));
        g.fillEllipse (body.translated (0.0f, 2.5f).expanded (1.0f));

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff403832).withMultipliedAlpha (alpha), centre.x, body.getY(),
                                                 juce::Colour (0xff12100e).withMultipliedAlpha (alpha), centre.x, body.getBottom(), false));
        g.fillEllipse (body);

        // fluting on the skirt
        for (int i = 0; i < 28; ++i)
        {
            const float a = angle + juce::MathConstants<float>::twoPi * (float) i / 28.0f;
            g.setColour ((i % 2 == 0 ? juce::Colours::black.withAlpha (0.45f)
                                     : juce::Colours::white.withAlpha (0.07f)).withMultipliedAlpha (alpha));
            g.drawLine (centre.x + std::sin (a) * radius * 0.76f, centre.y - std::cos (a) * radius * 0.76f,
                        centre.x + std::sin (a) * radius * 0.97f, centre.y - std::cos (a) * radius * 0.97f, 1.3f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.8f * alpha));
        g.drawEllipse (body, 1.0f);

        // brass cap
        const auto cap = body.reduced (radius * 0.30f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffecd08c).withMultipliedAlpha (alpha), centre.x, cap.getY(),
                                                 juce::Colour (0xff8a6a30).withMultipliedAlpha (alpha), centre.x, cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.18f * alpha));
        g.drawEllipse (cap.reduced (cap.getWidth() * 0.16f), 0.8f);
        g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
        g.drawEllipse (cap, 1.0f);

        // pointer: dark on the cap, cream on the skirt
        const auto pointAt = [&] (float f)
        {
            return juce::Point<float> (centre.x + std::sin (angle) * radius * f, centre.y - std::cos (angle) * radius * f);
        };
        g.setColour (ink.withMultipliedAlpha (alpha));
        g.drawLine ({ pointAt (0.22f), pointAt (0.66f) }, 2.4f);
        g.setColour (cream.withMultipliedAlpha (alpha));
        g.drawLine ({ pointAt (0.74f), pointAt (0.98f) }, 2.4f);
    }

    // A mini bat-handle toggle switch: lever up = on.
    inline void drawToggleSwitch (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour lamp = amber)
    {
        const float side = juce::jmin (r.getWidth(), r.getHeight());
        r = r.withSizeKeepingCentre (side, side);
        const auto c = r.getCentre();

        if (on)
        {
            g.setGradientFill (juce::ColourGradient (lamp.withAlpha (0.35f), c.x, c.y,
                                                     lamp.withAlpha (0.0f), c.x, c.y - side * 0.75f, true));
            g.fillEllipse (r.expanded (side * 0.25f));
        }

        // mounting nut
        const auto nut = r.reduced (side * 0.16f);
        juce::Path hex;
        hex.addPolygon (c, 6, nut.getWidth() * 0.5f, juce::MathConstants<float>::pi / 6.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d3c8), nut.getX(), nut.getY(),
                                                 juce::Colour (0xff59554f), nut.getRight(), nut.getBottom(), false));
        g.fillPath (hex);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.strokePath (hex, juce::PathStrokeType (0.8f));
        g.setColour (juce::Colour (0xff141210));
        g.fillEllipse (nut.reduced (nut.getWidth() * 0.27f));

        // lever, thrown up or down
        const float dir = on ? -1.0f : 1.0f;
        const juce::Point<float> tip (c.x + side * 0.10f, c.y + dir * side * 0.44f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawLine (c.x + 1.0f, c.y + 1.5f, tip.x + 1.0f, tip.y + 1.5f, side * 0.20f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2eee4), c.x - side * 0.1f, 0.0f,
                                                 juce::Colour (0xff7d7870), c.x + side * 0.2f, 0.0f, false));
        juce::Path lever;
        lever.startNewSubPath (c);
        lever.lineTo (tip);
        g.strokePath (lever, juce::PathStrokeType (side * 0.17f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, tip.x - 1.5f, tip.y - 1.5f,
                                                 juce::Colour (0xff8d8880), tip.x + side * 0.12f, tip.y + side * 0.12f, true));
        g.fillEllipse (juce::Rectangle<float> (side * 0.26f, side * 0.26f).withCentre (tip));
    }

    // ---- Moving-coil meter ---------------------------------------------------
    // A backlit cream meter face in a black bezel. The caller draws its own
    // scale with point(), then the needle on top.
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

    inline Dial drawDialFace (juce::Graphics& g, juce::Rectangle<float> r, bool lit = true)
    {
        // bezel
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 6.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2622), 0.0f, r.getY(),
                                                 juce::Colour (0xff0c0b0a), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (brassDim.withAlpha (0.7f));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

        Dial d;
        d.face = r.reduced (5.0f);
        const auto top = lit ? juce::Colour (0xfff6ebc9) : juce::Colour (0xffb9ad8e);
        const auto bottom = lit ? juce::Colour (0xffdcc98f) : juce::Colour (0xff958a6c);
        g.setGradientFill (juce::ColourGradient (top, 0.0f, d.face.getY(), bottom, 0.0f, d.face.getBottom(), false));
        g.fillRoundedRectangle (d.face, 3.0f);
        if (lit)
        {
            // lamp behind the scale
            g.setGradientFill (juce::ColourGradient (juce::Colour (0x66fff3c4), d.face.getCentreX(), d.face.getBottom(),
                                                     juce::Colour (0x00fff3c4), d.face.getCentreX(), d.face.getY(), true));
            g.fillRoundedRectangle (d.face, 3.0f);
        }
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.35f), 0.0f, d.face.getY(),
                                                 juce::Colours::transparentBlack, 0.0f, d.face.getY() + 8.0f, false));
        g.fillRoundedRectangle (d.face, 3.0f);

        d.radius = juce::jmin ((d.face.getHeight() - 8.0f) / 1.2f, (d.face.getWidth() * 0.5f - 8.0f) / 0.7071f);
        d.pivot = { d.face.getCentreX(), d.face.getBottom() - 4.0f - d.radius * 0.18f };
        return d;
    }

    inline void drawDialNeedle (juce::Graphics& g, const Dial& d, float t, juce::Colour colour = juce::Colour (0xff7a1c14))
    {
        const auto from = d.point (t, 0.10f), to = d.point (t, 0.98f);
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.drawLine (from.x + 1.5f, from.y + 2.0f, to.x + 1.5f, to.y + 2.0f, 1.6f);
        g.setColour (colour);
        g.drawLine ({ from, to }, 1.7f);

        const auto cap = juce::Rectangle<float> (d.radius * 0.36f, d.radius * 0.36f).withCentre (d.pivot);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a443e), cap.getX(), cap.getY(),
                                                 juce::Colour (0xff0d0c0b), cap.getRight(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillEllipse (cap.reduced (cap.getWidth() * 0.36f).translated (-cap.getWidth() * 0.08f, -cap.getWidth() * 0.08f));

        // glass reflection across the face
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.16f), d.face.getX(), d.face.getY(),
                                                 juce::Colours::transparentWhite, d.face.getX() + d.face.getWidth() * 0.45f,
                                                 d.face.getY() + d.face.getHeight() * 0.6f, false));
        g.fillRoundedRectangle (d.face, 3.0f);
    }

    // A vacuum tube. glow: 0 = cold, 1 = driven hard.
    inline void drawTube (juce::Graphics& g, juce::Rectangle<float> r, float glow)
    {
        glow = juce::jlimit (0.0f, 1.0f, glow);
        const float w = r.getWidth(), h = r.getHeight();
        const float cx = r.getCentreX();

        // base and pins
        auto base = r.withTop (r.getBottom() - h * 0.17f).reduced (w * 0.04f, 0.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a342f), base.getX(), 0.0f,
                                                 juce::Colour (0xff15120f), base.getRight(), 0.0f, false));
        g.fillRoundedRectangle (base, 2.0f);
        g.setColour (brassDim);
        g.fillRect (base.getX(), base.getY(), base.getWidth(), 1.5f);

        // glass envelope
        auto glass = r.withBottom (base.getY() + 1.0f).withTrimmedTop (h * 0.05f).reduced (w * 0.08f, 0.0f);
        juce::Path envelope;
        envelope.addRoundedRectangle (glass.getX(), glass.getY(), glass.getWidth(), glass.getHeight(),
                                      glass.getWidth() * 0.5f, glass.getWidth() * 0.5f, true, true, false, false);
        // tip
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.fillRoundedRectangle (cx - w * 0.06f, r.getY(), w * 0.12f, h * 0.08f, w * 0.05f);

        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.10f), 0.0f, glass.getY(),
                                                 juce::Colours::white.withAlpha (0.03f), 0.0f, glass.getBottom(), false));
        g.fillPath (envelope);

        // heater glow
        if (glow > 0.01f)
        {
            const float gy = glass.getBottom() - glass.getHeight() * 0.30f;
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffb04a).withAlpha (0.25f + 0.65f * glow), cx, gy,
                                                     juce::Colour (0xffff7a1a).withAlpha (0.0f), cx, gy - glass.getHeight() * (0.45f + 0.35f * glow), true));
            g.fillPath (envelope);
        }

        // getter flash at the top of the bulb
        g.setColour (juce::Colour (0xff9ea3a8).withAlpha (0.30f));
        g.fillEllipse (cx - glass.getWidth() * 0.28f, glass.getY() + glass.getHeight() * 0.03f,
                       glass.getWidth() * 0.56f, glass.getHeight() * 0.14f);

        // plate structure
        const auto plate = juce::Rectangle<float> (glass.getWidth() * 0.48f, glass.getHeight() * 0.44f)
                               .withCentre ({ cx, glass.getY() + glass.getHeight() * 0.56f });
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff77726a), plate.getX(), 0.0f,
                                                 juce::Colour (0xff35322e), plate.getRight(), 0.0f, false));
        g.fillRoundedRectangle (plate, 1.5f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        for (int i = 1; i < 4; ++i)
            g.fillRect (plate.getX(), plate.getY() + plate.getHeight() * (float) i / 4.0f, plate.getWidth(), 1.0f);
        g.setColour (juce::Colour (0xffffa040).withAlpha (0.15f + 0.75f * glow));
        g.fillRect (cx - 0.75f, plate.getY() - glass.getHeight() * 0.07f, 1.5f, plate.getHeight() + glass.getHeight() * 0.12f);
        g.setColour (juce::Colour (0xffffc070).withAlpha (0.55f * glow));
        g.drawRoundedRectangle (plate, 1.5f, 1.0f);

        // glass edge and reflection
        g.setColour (juce::Colours::white.withAlpha (0.26f));
        g.strokePath (envelope, juce::PathStrokeType (1.0f));
        g.setColour (juce::Colours::white.withAlpha (0.20f));
        g.fillRoundedRectangle (glass.getX() + glass.getWidth() * 0.14f, glass.getY() + glass.getHeight() * 0.22f,
                                glass.getWidth() * 0.09f, glass.getHeight() * 0.52f, 1.5f);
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

        setColour (Slider::thumbColourId, amp::cream);
        setColour (Slider::trackColourId, amp::amber);
        setColour (Slider::backgroundColourId, amp::inset);
        setColour (Slider::rotarySliderFillColourId, amp::amber);
        setColour (Slider::rotarySliderOutlineColourId, amp::inset);
        setColour (Slider::textBoxTextColourId, amp::cream);
        setColour (Slider::textBoxBackgroundColourId, amp::inset);
        setColour (Slider::textBoxOutlineColourId, amp::line);
        setColour (Slider::textBoxHighlightColourId, amp::amberDeep);

        setColour (ComboBox::backgroundColourId, amp::inset);
        setColour (ComboBox::textColourId, amp::text);
        setColour (ComboBox::outlineColourId, amp::brassDim);
        setColour (ComboBox::arrowColourId, amp::amber);
        setColour (ComboBox::focusedOutlineColourId, amp::brass);

        setColour (PopupMenu::backgroundColourId, amp::panel);
        setColour (PopupMenu::textColourId, amp::text);
        setColour (PopupMenu::headerTextColourId, amp::gold);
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

        setColour (TooltipWindow::backgroundColourId, juce::Colour (0xff2b2521));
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

    // ---- Buttons: control-panel push buttons ---------------------------------
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool highlighted, bool down) override
    {
        // The cap sits 2 px proud of the panel and sinks when pressed or latched.
        const bool sunk = down || button.getToggleState();
        auto bounds = button.getLocalBounds().toFloat().reduced (0.5f, 0.5f);
        const float corner = juce::jmin (6.0f, bounds.getHeight() * 0.3f);
        const float travel = bounds.getHeight() >= 20.0f ? 2.0f : 1.0f;

        auto base = backgroundColour.withMultipliedSaturation (button.hasKeyboardFocus (true) ? 1.15f : 1.0f);
        if (! button.isEnabled())
            base = base.withMultipliedSaturation (0.4f).interpolatedWith (amp::panel, 0.55f);
        if (highlighted && button.isEnabled())
            base = base.brighter (0.10f);
        if (down)
            base = base.darker (0.18f);

        const bool left = button.isConnectedOnLeft(), right = button.isConnectedOnRight();
        const bool top = button.isConnectedOnTop(), bottom = button.isConnectedOnBottom();

        // the well the button moves in
        juce::Path well;
        well.addRoundedRectangle (bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                                  corner, corner, ! (left || top), ! (right || top),
                                  ! (left || bottom), ! (right || bottom));
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillPath (well);

        bounds = sunk ? bounds.withTrimmedTop (travel) : bounds.withTrimmedBottom (travel);
        juce::Path shape;
        shape.addRoundedRectangle (bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                                   corner, corner, ! (left || top), ! (right || top),
                                   ! (left || bottom), ! (right || bottom));

        const auto hi = down ? base.darker (0.12f) : base.brighter (0.16f);
        const auto lo = down ? base.brighter (0.04f) : base.darker (0.22f);
        g.setGradientFill (juce::ColourGradient (hi, 0.0f, bounds.getY(), lo, 0.0f, bounds.getBottom(), false));
        g.fillPath (shape);

        // top light on the bevel
        if (! down)
        {
            g.setColour (juce::Colours::white.withAlpha (base.getPerceivedBrightness() > 0.5f ? 0.30f : 0.09f));
            g.fillRect (bounds.getX() + corner, bounds.getY() + 1.0f, bounds.getWidth() - corner * 2.0f, 1.0f);
        }

        // lit buttons glow a little, like a lamp behind the cap
        const bool lit = button.getToggleState() && button.isEnabled();
        const auto edge = lit ? amp::amberHi.withAlpha (0.9f)
                              : base.getPerceivedBrightness() > 0.3f ? base.darker (0.55f)
                                                                     : amp::brassDim.withAlpha (button.isEnabled() ? 0.85f : 0.4f);
        g.setColour (edge);
        g.strokePath (shape, juce::PathStrokeType (1.0f));
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool) override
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

        // the lettering rides on the cap
        const int ride = (button.isDown() || on) ? 1 : -1;
        const int yIndent = juce::jmin (4, button.proportionOfHeight (0.3f));
        const int cornerSize = juce::jmin (button.getHeight(), button.getWidth()) / 2;
        const int fontHeight = juce::roundToInt (font.getHeight() * 0.6f);
        const int leftIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnLeft() ? 4 : 2));
        const int rightIndent = juce::jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnRight() ? 4 : 2));
        const int textWidth = button.getWidth() - leftIndent - rightIndent;

        if (textWidth > 0)
            g.drawFittedText (button.getButtonText(), leftIndent, yIndent + ride, textWidth,
                              button.getHeight() - yIndent * 2, juce::Justification::centred, 2);
    }

    // ---- Toggle: a bat-handle switch instead of a tick box -------------------
    void drawTickBox (juce::Graphics& g, juce::Component& component, float x, float y, float w, float h,
                      bool ticked, bool isEnabled, bool, bool) override
    {
        g.setOpacity (isEnabled ? 1.0f : 0.5f);
        amp::drawToggleSwitch (g, juce::Rectangle<float> (x, y, w, h).expanded (2.0f), ticked,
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
        const float trackW = 6.0f;

        const auto track = horizontal
            ? juce::Rectangle<float> ((float) x, (float) y + (float) height * 0.5f - trackW * 0.5f, (float) width, trackW)
            : juce::Rectangle<float> ((float) x + (float) width * 0.5f - trackW * 0.5f, (float) y, trackW, (float) height);

        // engraved scale marks beside the slot
        if (horizontal && height >= 22 && width >= 60)
        {
            g.setColour (amp::cream.withAlpha (0.20f * alpha));
            for (int i = 0; i <= 10; ++i)
            {
                const float tx = (float) x + (float) width * (float) i / 10.0f;
                g.fillRect (tx - 0.5f, track.getBottom() + 4.0f, 1.0f, i % 5 == 0 ? 5.0f : 3.0f);
            }
        }

        // slot cut into the panel
        g.setColour (slider.findColour (juce::Slider::backgroundColourId).withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (track, trackW * 0.5f);
        g.setColour (juce::Colours::black.withAlpha (0.6f * alpha));
        g.drawRoundedRectangle (track, trackW * 0.5f, 1.0f);

        const auto fill = horizontal ? track.withRight (juce::jmax (track.getX() + trackW, sliderPos))
                                     : track.withTop (juce::jmin (track.getBottom() - trackW, sliderPos));
        const auto fillColour = slider.findColour (juce::Slider::trackColourId);
        g.setGradientFill (juce::ColourGradient (fillColour.brighter (0.25f).withMultipliedAlpha (alpha), track.getX(), track.getY(),
                                                 fillColour.darker (0.25f).withMultipliedAlpha (alpha),
                                                 horizontal ? track.getX() : track.getRight(),
                                                 horizontal ? track.getBottom() : track.getY(), false));
        g.fillRoundedRectangle (fill.reduced (1.0f), trackW * 0.5f - 1.0f);

        // fader cap: ivory with a centre line
        const float capLong = 18.0f, capShort = 12.0f;
        const auto cap = horizontal
            ? juce::Rectangle<float> (capShort, capLong).withCentre ({ sliderPos, track.getCentreY() })
            : juce::Rectangle<float> (capLong, capShort).withCentre ({ track.getCentreX(), sliderPos });
        const auto capColour = slider.findColour (juce::Slider::thumbColourId);

        g.setColour (juce::Colours::black.withAlpha (0.45f * alpha));
        g.fillRoundedRectangle (cap.translated (0.0f, 1.5f), 3.0f);
        g.setGradientFill (juce::ColourGradient (capColour.brighter (0.15f).withMultipliedAlpha (alpha), cap.getX(), cap.getY(),
                                                 capColour.darker (0.35f).withMultipliedAlpha (alpha),
                                                 horizontal ? cap.getX() : cap.getRight(),
                                                 horizontal ? cap.getBottom() : cap.getY(), false));
        g.fillRoundedRectangle (cap, 3.0f);
        g.setColour (juce::Colours::black.withAlpha (0.65f * alpha));
        g.drawRoundedRectangle (cap, 3.0f, 1.0f);
        g.setColour (amp::inkOn (capColour).withAlpha (0.75f * alpha));
        if (horizontal)
            g.fillRect (cap.getCentreX() - 0.75f, cap.getY() + 3.0f, 1.5f, cap.getHeight() - 6.0f);
        else
            g.fillRect (cap.getX() + 3.0f, cap.getCentreY() - 0.75f, cap.getWidth() - 6.0f, 1.5f);
    }

    int getSliderThumbRadius (juce::Slider&) override { return 8; }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        amp::drawKnob (g, juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height),
                       position, startAngle, endAngle, slider.isEnabled());
    }

    // ---- Combo boxes: a recessed readout with a brass rim --------------------
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        const float corner = juce::jmin (5.0f, bounds.getHeight() * 0.3f);
        const float alpha = box.isEnabled() ? 1.0f : 0.5f;

        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (bounds, corner);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.4f), 0.0f, bounds.getY(),
                                                 juce::Colours::transparentBlack, 0.0f, bounds.getY() + 7.0f, false));
        g.fillRoundedRectangle (bounds, corner);
        g.setColour (box.findColour (box.hasKeyboardFocus (true) ? juce::ComboBox::focusedOutlineColourId
                                                                 : juce::ComboBox::outlineColourId).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (bounds, corner, 1.0f);

        const auto arrowZone = juce::Rectangle<float> ((float) width - 26.0f, 0.0f, 16.0f, (float) height);
        juce::Path arrow;
        arrow.addTriangle (arrowZone.getX() + 2.0f, arrowZone.getCentreY() - 2.5f,
                           arrowZone.getRight() - 2.0f, arrowZone.getCentreY() - 2.5f,
                           arrowZone.getCentreX(), arrowZone.getCentreY() + 3.5f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId).withMultipliedAlpha (alpha));
        g.fillPath (arrow);
    }

    // ---- Popup menus -----------------------------------------------------------
    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
        g.setColour (amp::brassDim.withAlpha (0.8f));
        g.drawRect (0, 0, width, height, 1);
    }

    // ---- Scroll bars -----------------------------------------------------------
    void drawScrollbar (juce::Graphics& g, juce::ScrollBar& bar, int x, int y, int width, int height,
                        bool vertical, int thumbStart, int thumbSize, bool over, bool down) override
    {
        const auto track = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (track.reduced (1.0f), juce::jmin (width, height) * 0.5f);

        if (thumbSize <= 0)
            return;

        const auto thumb = (vertical ? juce::Rectangle<float> ((float) x, (float) thumbStart, (float) width, (float) thumbSize)
                                     : juce::Rectangle<float> ((float) thumbStart, (float) y, (float) thumbSize, (float) height))
                               .reduced (2.0f);
        auto colour = bar.findColour (juce::ScrollBar::thumbColourId);
        if (over || down)
            colour = amp::brass;
        g.setColour (colour);
        g.fillRoundedRectangle (thumb, juce::jmin (thumb.getWidth(), thumb.getHeight()) * 0.5f);
    }
};
