#include "PluginProcessor.h"
#include "PluginEditor.h"

AutoTune007Processor::AutoTune007Processor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AutoTune007State", createParameterLayout())
{
    pBypass   = apvts.getRawParameterValue (ParamIDs::bypass);
    pKey      = apvts.getRawParameterValue (ParamIDs::key);
    pScale    = apvts.getRawParameterValue (ParamIDs::scale);
    pRetune   = apvts.getRawParameterValue (ParamIDs::retune);
    pHumanize = apvts.getRawParameterValue (ParamIDs::humanize);
    pFlex     = apvts.getRawParameterValue (ParamIDs::flexTune);
    pA4       = apvts.getRawParameterValue (ParamIDs::a4);
    for (int i = 0; i < 12; ++i)
        pNotes[(size_t) i] = apvts.getRawParameterValue (ParamIDs::note (i));
}

void AutoTune007Processor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, 2);
    setLatencySamples (engine.getLatencySamples());
}

bool AutoTune007Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void AutoTune007Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midi);

    const int numIn = getTotalNumInputChannels();
    const int numSamples = buffer.getNumSamples();
    for (int ch = numIn; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    aura::TuneSettings s;
    s.bypass = pBypass->load() > 0.5f;
    s.key = (int) pKey->load();
    s.scale = (int) pScale->load();
    s.retuneMs = pRetune->load();
    s.humanize = pHumanize->load();
    s.flexTune = pFlex->load();
    s.a4 = pA4->load();
    for (size_t i = 0; i < 12; ++i) s.manualNotes[i] = pNotes[i]->load() > 0.5f;
    engine.setSettings (s);

    if (clearHistogram.exchange (false)) engine.clearNoteHistogram();

    const int numCh = juce::jmin (numIn, 2);
    float inPeak = 0.0f;
    for (int ch = 0; ch < numCh; ++ch) inPeak = juce::jmax (inPeak, buffer.getMagnitude (ch, 0, numSamples));

    engine.process (buffer.getArrayOfWritePointers(), numCh, numSamples);

    float outPeak = 0.0f;
    for (int ch = 0; ch < numCh; ++ch) outPeak = juce::jmax (outPeak, buffer.getMagnitude (ch, 0, numSamples));

    if (inPeak > telemetry.inPeak.load()) telemetry.inPeak.store (inPeak);
    if (outPeak > telemetry.outPeak.load()) telemetry.outPeak.store (outPeak);

    const auto t = engine.getTelemetry();
    telemetry.hz.store (t.frequencyHz);
    telemetry.midi.store (t.detectedMidi);
    telemetry.cents.store (t.correctionCents);
    telemetry.target.store (t.targetMidi);
    telemetry.voiced.store (t.voiced);

    int bits = 0;
    const auto& mask = engine.getActiveMask();
    for (int i = 0; i < 12; ++i) if (mask[(size_t) i]) bits |= (1 << i);
    telemetry.maskBits.store (bits);

    const auto& h = engine.getNoteHistogram();
    for (size_t i = 0; i < 12; ++i) telemetry.histogram[i].store (h[i]);
}

void AutoTune007Processor::getDetectedKey (int& key, int& scale) const
{
    std::array<float, 12> h {};
    for (size_t i = 0; i < 12; ++i) h[i] = telemetry.histogram[i].load();
    aura::TuneEngine::estimateKey (h, key, scale);
}

juce::AudioProcessorEditor* AutoTune007Processor::createEditor()
{
    return new AutoTune007Editor (*this);
}

void AutoTune007Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AutoTune007Processor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoTune007Processor();
}
