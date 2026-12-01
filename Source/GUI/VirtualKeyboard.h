#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

/** One-octave keyboard: dims notes outside the scale, glows on the detected note, click toggles manual notes. */
class VirtualKeyboard : public juce::Component
{
public:
    std::function<void (int pitchClass)> onNoteClicked;

    void setState (int detectedPc, int targetPc, int maskBits);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    static bool isBlack (int pc);
    juce::Rectangle<float> keyRect (int pc) const;
    void drawKey (juce::Graphics&, int pc) const;

    int detected = -1, target = -1, mask = 0xFFF;
};
