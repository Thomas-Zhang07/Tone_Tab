#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PitchDetector.h"
#include "Text.h"
#include "ui/AmpTheme.h"

// ---------------------------------------------------------------------------
// Level meter: a moving-coil needle gauge, -42..0 dBFS, with a red zone above
// -6 dB and a jewel lamp that lights when the signal clips.
class LevelMeter : public juce::Component
{
public:
    explicit LevelMeter (juce::String labelText) : label (std::move (labelText)) {}

    // Call once per frame; peak is linear amplitude.
    void push (float peak, bool clipped)
    {
        const float db = juce::Decibels::gainToDecibels (peak, minDb);
        levelDb = db > levelDb ? db : juce::jmax (minDb, levelDb - 1.2f);

        // The needle has mass: it swings towards the level and overshoots a touch.
        const float target = toDial (levelDb);
        velocity = velocity * 0.55f + (target - needle) * 0.32f;
        needle = juce::jlimit (-1.06f, 1.06f, needle + velocity);

        if (clipped) clipFrames = 60;
        else if (clipFrames > 0) --clipFrames;

        if (std::abs (needle - paintedNeedle) > 0.004f || (clipFrames > 0) != paintedClip)
            repaint();
    }

    void paint (juce::Graphics& g) override
    {
        paintedNeedle = needle;
        paintedClip = clipFrames > 0;

        const auto dial = amp::drawDialFace (g, getLocalBounds().toFloat().reduced (1.0f));

        // scale arc: black up to -6 dB, red above
        const auto arc = [&] (float from, float to, juce::Colour c, float thickness)
        {
            juce::Path p;
            p.addCentredArc (dial.pivot.x, dial.pivot.y, dial.radius * 0.90f, dial.radius * 0.90f, 0.0f,
                             from * amp::Dial::halfSweep, to * amp::Dial::halfSweep, true);
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (thickness));
        };
        arc (-1.0f, toDial (-6.0f), amp::ink.withAlpha (0.85f), 1.4f);
        arc (toDial (-6.0f), 1.0f, juce::Colour (0xffb3261c), 3.2f);

        g.setFont (juce::FontOptions (juce::jlimit (8.0f, 10.5f, dial.radius * 0.15f), juce::Font::bold));
        for (float db : { -42.0f, -36.0f, -30.0f, -24.0f, -18.0f, -12.0f, -6.0f, -3.0f, 0.0f })
        {
            const float t = toDial (db);
            const bool major = db == -36.0f || db == -24.0f || db == -12.0f || db == -6.0f || db == 0.0f;
            g.setColour (db > -6.0f ? juce::Colour (0xffb3261c) : amp::ink.withAlpha (0.85f));
            g.drawLine ({ dial.point (t, 0.90f), dial.point (t, major ? 1.02f : 0.97f) }, major ? 1.5f : 1.0f);

            if (db == -24.0f || db == -12.0f || db == 0.0f)
            {
                const auto at = dial.point (t, 0.74f);
                g.drawText (juce::String (juce::roundToInt (db)),
                            juce::Rectangle<float> (26.0f, 12.0f).withCentre (at), juce::Justification::centred);
            }
        }

        g.setColour (amp::ink.withAlpha (0.8f));
        g.setFont (juce::FontOptions (juce::jlimit (9.0f, 12.0f, dial.radius * 0.17f), juce::Font::bold));
        g.drawText (label.toUpperCase(), dial.face.withTop (dial.pivot.y - dial.radius * 0.52f).withHeight (14.0f),
                    juce::Justification::centred);

        amp::drawDialNeedle (g, dial, needle);

        // clip lamp in the corner of the face
        amp::drawJewel (g, juce::Rectangle<float> (11.0f, 11.0f)
                               .withCentre ({ dial.face.getRight() - 10.0f, dial.face.getY() + 10.0f }),
                        amp::red, clipFrames > 0);
    }

private:
    static constexpr float minDb = -60.0f;

    static float toDial (float db)
    {
        return juce::jlimit (-1.06f, 1.04f, (db + 42.0f) / 42.0f * 2.0f - 1.0f);
    }

    juce::String label;
    float levelDb = minDb;
    float needle = -1.06f, velocity = 0.0f, paintedNeedle = 9.0f;
    int clipFrames = 0;
    bool paintedClip = false;
};

// ---------------------------------------------------------------------------
// Tuner: a needle gauge reading cents flat / sharp, the note name underneath.
class TunerDisplay : public juce::Component
{
public:
    void update (const PitchDetector::Result& r)
    {
        if (r.frequency > 0.0f && r.clarity > 0.6f)
        {
            const auto n = NoteInfo::fromFrequency (r.frequency);
            // light smoothing so the reading does not jitter
            smoothedCents = (n.midiNote == lastMidi) ? smoothedCents * 0.7f + n.cents * 0.3f : n.cents;
            lastMidi = n.midiNote;
            noteName = n.name;
            freq = r.frequency;
            silentFrames = 0;
        }
        else if (++silentFrames > 20)
        {
            noteName = {};
            lastMidi = -1;
        }

        // With no note the needle falls back to its rest on the left.
        const float target = noteName.isNotEmpty() ? juce::jlimit (-1.0f, 1.0f, smoothedCents / 50.0f) : -1.06f;
        velocity = velocity * 0.6f + (target - needle) * 0.22f;
        needle = juce::jlimit (-1.06f, 1.06f, needle + velocity);

        if (std::abs (needle - paintedNeedle) > 0.003f || noteName != paintedNote
            || juce::roundToInt (smoothedCents) != paintedCents)
            repaint();
    }

    void paint (juce::Graphics& g) override
    {
        paintedNeedle = needle;
        paintedNote = noteName;
        paintedCents = juce::roundToInt (smoothedCents);

        auto area = getLocalBounds().toFloat();
        const bool has = noteName.isNotEmpty();
        const bool inTune = has && std::abs (smoothedCents) < 5.0f;

        auto readout = area.removeFromBottom (juce::jlimit (48.0f, 76.0f, area.getHeight() * 0.36f));
        area.removeFromBottom (6.0f);

        const auto dial = amp::drawDialFace (g, area, true);

        // in-tune zone, then the scale
        {
            juce::Path zone;
            zone.addCentredArc (dial.pivot.x, dial.pivot.y, dial.radius * 0.90f, dial.radius * 0.90f, 0.0f,
                                -0.1f * amp::Dial::halfSweep, 0.1f * amp::Dial::halfSweep, true);
            g.setColour (juce::Colour (0xff2f8a43).withAlpha (inTune ? 1.0f : 0.75f));
            g.strokePath (zone, juce::PathStrokeType (4.5f));

            juce::Path scale;
            scale.addCentredArc (dial.pivot.x, dial.pivot.y, dial.radius * 0.90f, dial.radius * 0.90f, 0.0f,
                                 -amp::Dial::halfSweep, amp::Dial::halfSweep, true);
            g.setColour (amp::ink.withAlpha (0.8f));
            g.strokePath (scale, juce::PathStrokeType (1.2f));
        }

        g.setColour (amp::ink.withAlpha (0.85f));
        for (int c = -50; c <= 50; c += 5)
        {
            const float t = (float) c / 50.0f;
            const bool major = c % 10 == 0;
            g.drawLine ({ dial.point (t, 0.90f), dial.point (t, c == 0 ? 1.04f : major ? 1.0f : 0.95f) },
                        c == 0 ? 2.0f : major ? 1.3f : 0.9f);
        }

        g.setFont (juce::FontOptions (juce::jlimit (10.0f, 15.0f, dial.radius * 0.17f), juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("\xe2\x99\xad"),
                    juce::Rectangle<float> (20.0f, 18.0f).withCentre (dial.point (-0.82f, 0.72f)), juce::Justification::centred);
        g.drawText (juce::String::fromUTF8 ("\xe2\x99\xaf"),
                    juce::Rectangle<float> (20.0f, 18.0f).withCentre (dial.point (0.82f, 0.72f)), juce::Justification::centred);
        g.setFont (juce::FontOptions (juce::jlimit (8.5f, 11.0f, dial.radius * 0.12f), juce::Font::bold));
        g.setColour (amp::ink.withAlpha (0.6f));
        g.drawText ("CENTS", dial.face.withTop (dial.pivot.y - dial.radius * 0.50f).withHeight (13.0f),
                    juce::Justification::centred);

        amp::drawDialNeedle (g, dial, needle);

        // readout window under the gauge
        amp::drawInset (g, readout, 6.0f);
        auto text = readout.reduced (10.0f, 3.0f);
        const auto lampArea = text.removeFromRight (16.0f);
        amp::drawJewel (g, juce::Rectangle<float> (13.0f, 13.0f).withCentre (lampArea.getCentre()), amp::green, inTune);

        auto nameArea = text.removeFromLeft (juce::jmin (text.getWidth() * 0.42f, 96.0f));
        g.setColour (has ? (inTune ? amp::green : amp::amberHi) : amp::muted.withAlpha (0.5f));
        g.setFont (juce::FontOptions (juce::jmin (46.0f, nameArea.getHeight() * 0.86f), juce::Font::bold));
        g.drawText (has ? noteName : juce::String ("--"), nameArea, juce::Justification::centred);

        g.setColour (amp::muted);
        g.setFont (juce::FontOptions (13.0f));
        const auto info = has ? juce::String (freq, 1) + " Hz\n"
                                  + (smoothedCents >= 0 ? "+" : "") + juce::String (juce::roundToInt (smoothedCents)) + TR (" cents", " 音分")
                              : TR ("Play an open string", "弹一根空弦试试");
        g.drawFittedText (info, text.toNearestInt(), juce::Justification::centred, 2);
    }

private:
    juce::String noteName, paintedNote;
    float freq = 0.0f, smoothedCents = 0.0f;
    float needle = -1.06f, velocity = 0.0f, paintedNeedle = 9.0f;
    int lastMidi = -1, silentFrames = 100, paintedCents = 0;
};

// ---------------------------------------------------------------------------
// The valves, seen through a window in the chassis. They warm up when the audio
// device starts and glow harder as the output gets louder.
class TubeWindow : public juce::Component
{
public:
    // Call once per frame; peak is the linear output level.
    void push (float peak, bool running)
    {
        const float drive = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (peak, -48.0f) + 48.0f) / 48.0f);
        const float target = running ? 0.48f + 0.52f * drive : 0.0f;

        // Heaters are slow to warm and slower to cool; the signal flicker is quick.
        warmth += ((running ? 1.0f : 0.0f) - warmth) * (running ? 0.03f : 0.035f);
        glow += (target * warmth - glow) * (target * warmth > glow ? 0.35f : 0.08f);

        if (std::abs (glow - paintedGlow) > 0.012f)
            repaint();
    }

    void paint (juce::Graphics& g) override
    {
        paintedGlow = glow;
        const auto r = getLocalBounds().toFloat();

        amp::drawInset (g, r, 6.0f, juce::Colour (0xff0b0908));

        // warm light spilling on the back of the chassis
        if (glow > 0.01f)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff8a2a).withAlpha (0.20f * glow), r.getCentreX(), r.getBottom(),
                                                     juce::Colour (0x00ff8a2a), r.getCentreX(), r.getY() - r.getHeight() * 0.4f, true));
            g.fillRoundedRectangle (r, 6.0f);
        }

        const float tubeH = r.getHeight() - 10.0f;
        const float tubeW = juce::jmin (tubeH * 0.42f, r.getWidth() / 6.0f);
        const int count = r.getWidth() > 230.0f ? 4 : 3;
        const float gap = (r.getWidth() - tubeW * (float) count) / (float) (count + 1);
        for (int i = 0; i < count; ++i)
        {
            // the power valves at the right run a bit hotter than the preamp ones
            const float bias = 0.86f + 0.14f * (float) i / (float) (count - 1);
            amp::drawTube (g, { r.getX() + gap + (gap + tubeW) * (float) i, r.getY() + 6.0f, tubeW, tubeH }, glow * bias);
        }

        // chassis rail the sockets sit on
        g.setColour (amp::brassDim.withAlpha (0.5f));
        g.fillRect (r.getX() + 6.0f, r.getBottom() - 4.5f, r.getWidth() - 12.0f, 1.0f);
    }

private:
    float glow = 0.0f, warmth = 0.0f, paintedGlow = -1.0f;
};
