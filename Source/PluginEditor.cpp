#include "PluginEditor.h"

using namespace juce;

namespace { constexpr float baseW = 920.0f, baseH = 600.0f; }

AutoTune007Editor::AutoTune007Editor (AutoTune007Processor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    auto& ap = proc.apvts;

    bypassButton.setClickingTogglesState (true);
    addAndMakeVisible (bypassButton);
    bypassAtt = std::make_unique<ButtonAtt> (ap, ParamIDs::bypass, bypassButton);

    addAndMakeVisible (detectKeyButton);
    detectKeyButton.onClick = [this] { onDetectKey(); };

    keyBox.addItemList (noteNames(), 1);
    scaleBox.addItemList (scaleNames(), 1);
    addAndMakeVisible (keyBox);
    addAndMakeVisible (scaleBox);
    keyAtt = std::make_unique<ComboAtt> (ap, ParamIDs::key, keyBox);
    scaleAtt = std::make_unique<ComboAtt> (ap, ParamIDs::scale, scaleBox);

    setupLabel (keyLabel, "KEY");
    setupLabel (scaleLabel, "SCALE");
    setupLabel (notesLabel, "NOTAS PERMITIDAS  (clique para ligar / desligar)");

    setupKnob (retuneKnob, retuneLabel, "RETUNE SPEED");
    setupKnob (humanizeKnob, humanizeLabel, "HUMANIZE");
    setupKnob (flexKnob, flexLabel, "FLEX-TUNE");
    setupKnob (a4Knob, a4Label, "A4 REFERENCE");
    retuneAtt = std::make_unique<SliderAtt> (ap, ParamIDs::retune, retuneKnob);
    humanizeAtt = std::make_unique<SliderAtt> (ap, ParamIDs::humanize, humanizeKnob);
    flexAtt = std::make_unique<SliderAtt> (ap, ParamIDs::flexTune, flexKnob);
    a4Att = std::make_unique<SliderAtt> (ap, ParamIDs::a4, a4Knob);

    addAndMakeVisible (meter);
    addAndMakeVisible (keyboard);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    keyboard.onNoteClicked = [this] (int pc) { onKeyboardNote (pc); };

    setResizable (true, true);
    setResizeLimits ((int) (baseW * 0.8f), (int) (baseH * 0.8f), (int) (baseW * 1.5f), (int) (baseH * 1.5f));
    if (auto* c = getConstrainer()) c->setFixedAspectRatio (baseW / baseH);
    setSize ((int) baseW, (int) baseH);

    startTimerHz (30);
}

AutoTune007Editor::~AutoTune007Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AutoTune007Editor::setupLabel (Label& l, const String& text)
{
    l.setText (text, dontSendNotification);
    l.setJustificationType (Justification::centredLeft);
    addAndMakeVisible (l);
}

void AutoTune007Editor::setupKnob (Slider& s, Label& l, const String& title)
{
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 20);
    s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    addAndMakeVisible (s);
    l.setText (title, dontSendNotification);
    l.setJustificationType (Justification::centred);
    addAndMakeVisible (l);
}

void AutoTune007Editor::setParam (const String& id, float plainValue)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
        p->endChangeGesture();
    }
}

void AutoTune007Editor::onKeyboardNote (int pc)
{
    auto& ap = proc.apvts;
    const int scale = (int) ap.getRawParameterValue (ParamIDs::scale)->load();
    bool current = ap.getRawParameterValue (ParamIDs::note (pc))->load() > 0.5f;

    if (scale != kManualScaleIndex)
    {
        const int bits = proc.telemetry.maskBits.load();
        for (int i = 0; i < 12; ++i) setParam (ParamIDs::note (i), ((bits >> i) & 1) ? 1.0f : 0.0f);
        setParam (ParamIDs::scale, (float) kManualScaleIndex);
        current = (bits >> pc) & 1;
    }
    setParam (ParamIDs::note (pc), current ? 0.0f : 1.0f);
}

void AutoTune007Editor::onDetectKey()
{
    if (! listening)
    {
        proc.startKeyListening();
        listening = true;
        detectKeyButton.setButtonText ("APLICAR TOM");
        detectKeyButton.setToggleState (true, dontSendNotification);
        return;
    }
    int key = 0, scale = 1;
    proc.getDetectedKey (key, scale);
    setParam (ParamIDs::key, (float) key);
    setParam (ParamIDs::scale, (float) scale);
    listening = false;
    detectKeyButton.setButtonText ("DETECTAR TOM");
    detectKeyButton.setToggleState (false, dontSendNotification);
}

void AutoTune007Editor::timerCallback()
{
    auto& t = proc.telemetry;
    const bool bypassed = proc.apvts.getRawParameterValue (ParamIDs::bypass)->load() > 0.5f;
    const bool voiced = t.voiced.load();
    const int target = t.target.load();

    meter.setState (t.hz.load(), t.midi.load(), target, t.cents.load(), voiced, ! bypassed);
    keyboard.setState (voiced ? ((int) std::lround (t.midi.load()) % 12 + 12) % 12 : -1, target >= 0 ? target % 12 : -1, t.maskBits.load());
    inMeter.setPeak (t.inPeak.exchange (0.0f));
    outMeter.setPeak (t.outPeak.exchange (0.0f));
    bypassButton.setButtonText (bypassed ? "BYPASSED" : "BYPASS");
}

void AutoTune007Editor::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (Colour (0xff120d1a), b.getCentreX(), 0.0f, AuraColours::background, b.getCentreX(), b.getBottom(), false));
    g.fillAll();

    const float s = getWidth() / baseW;
    g.setGradientFill (ColourGradient (AuraColours::neon.withAlpha (0.12f), centrePanel.getCentreX(), centrePanel.getY() + 140 * s,
                                       Colours::transparentBlack, centrePanel.getCentreX() + 360 * s, centrePanel.getY() + 140 * s, true));
    g.fillRect (b);

    for (auto r : { leftPanel, rightPanel, bottomPanel })
    {
        g.setColour (AuraColours::panel.withAlpha (0.85f));
        g.fillRoundedRectangle (r, 14.0f * s);
        g.setColour (AuraColours::neon.withAlpha (0.18f));
        g.drawRoundedRectangle (r, 14.0f * s, 1.0f);
    }

    g.setFont (Font (FontOptions (26.0f * s, Font::bold)));
    g.setColour (AuraColours::text);
    g.drawText ("MIX AURA AUTO TUNE", Rectangle<float> (24 * s, 14 * s, 300 * s, 34 * s), Justification::centredLeft);
    g.setColour (AuraColours::neonLight);
    g.drawText ("007", Rectangle<float> (296 * s, 14 * s, 80 * s, 34 * s), Justification::centredLeft);
    g.setColour (AuraColours::dim);
    g.setFont (Font (FontOptions (11.0f * s, Font::bold)));
    g.drawText ("REAL-TIME VOCAL PITCH CORRECTION", Rectangle<float> (24 * s, 44 * s, 300 * s, 14 * s), Justification::centredLeft);
}

void AutoTune007Editor::resized()
{
    const float s = getWidth() / baseW;
    auto R = [s] (float x, float y, float w, float h) { return Rectangle<float> (x * s, y * s, w * s, h * s); };

    bypassButton.setBounds (R (770, 18, 126, 38).toNearestInt());

    leftPanel = R (20, 72, 200, 360);
    centrePanel = R (232, 72, 576, 360);
    rightPanel = R (820, 72, 80, 360);
    bottomPanel = R (20, 444, 880, 140);

    keyLabel.setBounds (R (36, 86, 160, 20).toNearestInt());
    keyBox.setBounds (R (36, 108, 168, 36).toNearestInt());
    scaleLabel.setBounds (R (36, 154, 160, 20).toNearestInt());
    scaleBox.setBounds (R (36, 176, 168, 36).toNearestInt());
    detectKeyButton.setBounds (R (36, 226, 168, 40).toNearestInt());

    a4Label.setBounds (R (36, 286, 168, 18).toNearestInt());
    a4Knob.setBounds (R (66, 304, 108, 118).toNearestInt());

    meter.setBounds (R (232, 72, 576, 220).toNearestInt());

    Slider* knobs[] = { &retuneKnob, &humanizeKnob, &flexKnob };
    Label* labels[] = { &retuneLabel, &humanizeLabel, &flexLabel };
    for (int i = 0; i < 3; ++i)
    {
        const float x = 232.0f + 192.0f * (float) i;
        labels[i]->setBounds (R (x, 298, 192, 18).toNearestInt());
        knobs[i]->setBounds (R (x + 30, 314, 132, 116).toNearestInt());
    }

    inMeter.setBounds (R (826, 88, 34, 330).toNearestInt());
    outMeter.setBounds (R (860, 88, 34, 330).toNearestInt());

    notesLabel.setBounds (R (40, 448, 400, 18).toNearestInt());
    keyboard.setBounds (R (40, 468, 840, 108).toNearestInt());
}
