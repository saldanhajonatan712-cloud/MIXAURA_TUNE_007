#include "TuneMeter.h"
#include "AuraLookAndFeel.h"
#include "../Parameters.h"

using namespace juce;

String TuneMeter::noteName (int m)
{
    if (m < 0) return "--";
    return noteNames()[m % 12] + String (m / 12 - 1);
}

void TuneMeter::setState (float newHz, float newMidi, int newTarget, float corrCents, bool isVoiced, bool isActive)
{
    voiced = isVoiced;
    active = isActive;
    if (voiced) { hz = newHz; midi = newMidi; target = newTarget; }

    const float targetNeedle = (voiced && target >= 0) ? jlimit (-50.0f, 50.0f, (midi - (float) target) * 100.0f) : 0.0f;
    needle += (targetNeedle - needle) * 0.35f;               // smooth, light animation
    correction += ((voiced ? corrCents : 0.0f) - correction) * 0.3f;
    repaint();
}

void TuneMeter::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (4.0f);
    g.setGradientFill (ColourGradient (Colour (0xff1b1426), b.getCentreX(), b.getY(),
                                       Colour (0xff0b0910), b.getCentreX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 16.0f);
    g.setColour (AuraColours::neon.withAlpha (0.3f));
    g.drawRoundedRectangle (b, 16.0f, 1.2f);

    const float range = 1.0472f; // +-60 degrees
    const float cx = b.getCentreX();
    const float cy = b.getY() + b.getHeight() * 0.56f;
    const float R = jmin (b.getWidth() * 0.36f, b.getHeight() * 0.46f);
    const Point<float> c (cx, cy);

    Path arc;
    arc.addCentredArc (cx, cy, R + 8.0f, R + 8.0f, 0.0f, -range, range, true);
    g.setColour (AuraColours::track);
    g.strokePath (arc, PathStrokeType (3.0f));

    for (int cents = -50; cents <= 50; cents += 5)
    {
        const float a = (float) cents / 50.0f * range;
        const bool major = cents % 25 == 0;
        g.setColour (cents == 0 ? AuraColours::neonLight : AuraColours::dim.withAlpha (major ? 0.9f : 0.45f));
        g.drawLine ({ c.getPointOnCircumference (R, a), c.getPointOnCircumference (R - (major ? 16.0f : 8.0f), a) },
                    major ? 2.0f : 1.0f);
    }

    g.setColour (AuraColours::dim);
    g.setFont (Font (FontOptions (12.0f, Font::bold)));
    for (int cents : { -50, 0, 50 })
    {
        const auto p = c.getPointOnCircumference (R + 22.0f, (float) cents / 50.0f * range);
        g.drawText (cents > 0 ? "+50" : String (cents), Rectangle<float> (40.0f, 16.0f).withCentre (p), Justification::centred);
    }

    // needle
    const bool inTune = voiced && std::abs (needle) < 5.0f;
    const float a = needle / 50.0f * range;
    const auto tip = c.getPointOnCircumference (R - 4.0f, a);
    const auto col = active ? (inTune ? AuraColours::neonLight : AuraColours::neon) : AuraColours::dim;
    g.setColour (col.withAlpha (voiced ? 0.25f : 0.08f));
    g.drawLine ({ c, tip }, 9.0f);
    g.setColour (col.withAlpha (voiced ? 1.0f : 0.35f));
    g.drawLine ({ c, tip }, 2.5f);
    g.fillEllipse (Rectangle<float> (12.0f, 12.0f).withCentre (c));

    // readouts
    const float textTop = cy + 14.0f;
    g.setColour (voiced ? AuraColours::text : AuraColours::dim);
    g.setFont (Font (FontOptions (b.getHeight() * 0.16f, Font::bold)));
    g.drawText (voiced ? noteName (target) : "--", Rectangle<float> (b.getX(), textTop, b.getWidth(), b.getHeight() * 0.17f),
                Justification::centred);

    g.setFont (Font (FontOptions (14.0f, Font::bold)));
    g.setColour (AuraColours::neonLight);
    const String info = voiced ? String (hz, 1) + " Hz   |   sung " + noteName ((int) std::lround (midi))
                                     + "   " + (needle >= 0 ? "+" : "") + String ((int) std::lround (needle)) + " c"
                               : "waiting for voice...";
    g.drawText (info, Rectangle<float> (b.getX(), textTop + b.getHeight() * 0.17f, b.getWidth(), 18.0f), Justification::centred);

    // correction bar (+-100 cents)
    auto bar = Rectangle<float> (b.getWidth() * 0.5f, 6.0f).withCentre ({ cx, b.getBottom() - 16.0f });
    g.setColour (AuraColours::track);
    g.fillRoundedRectangle (bar, 3.0f);
    const float amt = jlimit (-1.0f, 1.0f, correction / 100.0f);
    auto fill = amt >= 0 ? bar.withLeft (cx).withWidth (bar.getWidth() * 0.5f * amt)
                         : bar.withRight (cx).withLeft (cx + bar.getWidth() * 0.5f * amt);
    g.setColour (AuraColours::neon);
    g.fillRoundedRectangle (fill, 3.0f);
    g.setColour (AuraColours::dim);
    g.setFont (Font (FontOptions (10.0f, Font::bold)));
    g.drawText ("CORRECTION", bar.translated (0.0f, -14.0f).withHeight (12.0f), Justification::centred);
}
