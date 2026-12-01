#include "VirtualKeyboard.h"
#include "AuraLookAndFeel.h"
#include "../Parameters.h"

using namespace juce;

namespace
{
const int whiteIndex[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
}

bool VirtualKeyboard::isBlack (int pc) { return whiteIndex[pc] < 0; }

void VirtualKeyboard::setState (int d, int t, int m)
{
    if (d == detected && t == target && m == mask) return;
    detected = d; target = t; mask = m;
    repaint();
}

Rectangle<float> VirtualKeyboard::keyRect (int pc) const
{
    const auto b = getLocalBounds().toFloat().reduced (2.0f);
    const float ww = b.getWidth() / 7.0f;
    if (! isBlack (pc))
        return { b.getX() + ww * (float) whiteIndex[pc] + 1.5f, b.getY(), ww - 3.0f, b.getHeight() };
    const float bw = ww * 0.58f;
    const float x = b.getX() + ww * (float) (whiteIndex[pc - 1] + 1) - bw * 0.5f;
    return { x, b.getY(), bw, b.getHeight() * 0.6f };
}

void VirtualKeyboard::drawKey (Graphics& g, int pc) const
{
    auto r = keyRect (pc);
    const bool black = isBlack (pc);
    const bool inScale = (mask >> pc) & 1;
    const bool lit = pc == detected;

    Colour top = black ? Colour (0xff2a2333) : Colour (0xffe9e3f2);
    Colour bottom = black ? Colour (0xff0c0a10) : Colour (0xffb7aec6);
    if (! inScale) { top = top.interpolatedWith (AuraColours::background, 0.6f); bottom = bottom.interpolatedWith (AuraColours::background, 0.6f); }
    if (lit) { top = AuraColours::neonLight; bottom = AuraColours::neon.darker (0.3f); }

    if (lit)
    {
        g.setColour (AuraColours::neon.withAlpha (0.35f));
        g.fillRoundedRectangle (r.expanded (3.0f), 7.0f);
    }
    g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 5.0f);

    if (pc == target && ! lit)
    {
        g.setColour (AuraColours::neon);
        g.drawRoundedRectangle (r.reduced (1.0f), 5.0f, 2.0f);
    }

    g.setColour (lit ? Colours::white : (black ? AuraColours::dim : Colour (0xff3b3348)).withAlpha (inScale ? 1.0f : 0.5f));
    g.setFont (Font (FontOptions (black ? 10.0f : 13.0f, Font::bold)));
    g.drawText (noteNames()[pc], r.removeFromBottom (22.0f), Justification::centred);
}

void VirtualKeyboard::paint (Graphics& g)
{
    for (int pc = 0; pc < 12; ++pc) if (! isBlack (pc)) drawKey (g, pc);
    for (int pc = 0; pc < 12; ++pc) if (isBlack (pc)) drawKey (g, pc);
}

void VirtualKeyboard::mouseDown (const MouseEvent& e)
{
    const auto p = e.position;
    for (int pc = 0; pc < 12; ++pc)
        if (isBlack (pc) && keyRect (pc).contains (p)) { if (onNoteClicked) onNoteClicked (pc); return; }
    for (int pc = 0; pc < 12; ++pc)
        if (! isBlack (pc) && keyRect (pc).contains (p)) { if (onNoteClicked) onNoteClicked (pc); return; }
}
