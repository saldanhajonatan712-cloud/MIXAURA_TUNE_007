#include "TuneEngine.h"
#include <algorithm>
#include <cmath>

namespace aura
{
void TuneEngine::prepare (double sampleRate, int)
{
    sr = sampleRate;
    detector.prepare (sr, minFrequency, 1100.0f);
    hopSeconds = detector.getHopSeconds();
    corrector.prepare (sr);
    for (auto& s : shifters) s.prepare (sr, minFrequency, 1.0f);
    for (auto& d : dryDelay) d.setSize (getLatencySamples() * 2 + 16);

    periodCoeff = (float) (1.0 - std::exp (-1.0 / (0.003 * sr)));
    gainCoeff = (float) (1.0 - std::exp (-1.0 / (0.015 * sr)));
    reset();
}

void TuneEngine::reset()
{
    detector.reset();
    corrector.reset();
    for (auto& s : shifters) s.reset();
    for (auto& d : dryDelay) d.clear();
    pos = 0;
    targetPeriod = currentPeriod = lastHz = 0.0f;
    wetSmoothed = wetTarget;
    telemetry = {};
}

void TuneEngine::setSettings (const TuneSettings& s) noexcept
{
    activeMask = ScaleQuantizer::buildMask (s.key, s.scale, s.manualNotes);
    corrector.setMask (activeMask);
    corrector.setParameters (s.retuneMs, s.humanize, s.flexTune, s.a4);
    a4 = s.a4;
    wetTarget = s.bypass ? 0.0f : 1.0f;
}

void TuneEngine::process (float* const* channelData, int numChannels, int numSamples) noexcept
{
    const int chans = std::clamp (numChannels, 0, maxChannels);
    if (chans == 0) return;
    const int latency = getLatencySamples();
    const float invCh = 1.0f / (float) chans;

    for (int i = 0; i < numSamples; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < chans; ++ch) mono += channelData[ch][i];
        mono *= invCh;

        if (detector.pushSample (mono))
        {
            lastHz = detector.getFrequency();
            corrector.onPitchEstimate (lastHz, hopSeconds);
            targetPeriod = lastHz > 0.0f ? (float) (sr / lastHz) : 0.0f;
            if (lastHz > 0.0f)
            {
                const int pc = ((int) std::lround (69.0f + 12.0f * std::log2 (lastHz / a4)) % 12 + 12) % 12;
                histogram[(size_t) pc] += (float) hopSeconds;
            }
        }

        const float ratio = corrector.nextRatio();
        if (targetPeriod > 0.0f)
            currentPeriod = currentPeriod > 0.0f ? currentPeriod + (targetPeriod - currentPeriod) * periodCoeff : targetPeriod;
        else
            currentPeriod = 0.0f;

        const float shiftRatio = currentPeriod > 0.0f ? ratio : 1.0f;
        wetSmoothed += (wetTarget - wetSmoothed) * gainCoeff;

        for (int ch = 0; ch < chans; ++ch)
        {
            const float x = channelData[ch][i];
            const float wet = shifters[(size_t) ch].processSample (x, currentPeriod, shiftRatio, 1.0f);
            dryDelay[(size_t) ch].write (pos, x);
            const float dry = dryDelay[(size_t) ch].read (pos - latency); // same latency -> clean A/B bypass
            channelData[ch][i] = dry + wetSmoothed * (wet - dry);
        }
        ++pos;
    }

    telemetry.voiced = corrector.isVoiced() && lastHz > 0.0f;
    telemetry.frequencyHz = telemetry.voiced ? lastHz : 0.0f;
    telemetry.detectedMidi = corrector.getDetectedMidi();
    telemetry.targetMidi = telemetry.voiced ? corrector.getTargetMidi() : -1;
    telemetry.correctionCents = corrector.getCorrectionSemitones() * 100.0f * wetTarget;
}

void TuneEngine::estimateKey (const std::array<float, 12>& h, int& key, int& scale) noexcept
{
    static const float major[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float minor[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    float best = -1e9f;
    key = 0; scale = 1;
    for (int k = 0; k < 12; ++k)
        for (int m = 0; m < 2; ++m)
        {
            const float* prof = m == 0 ? major : minor;
            float score = 0.0f;
            for (int i = 0; i < 12; ++i) score += h[(size_t) ((i + k) % 12)] * prof[i];
            if (score > best) { best = score; key = k; scale = m == 0 ? 1 : 2; }
        }
}
} // namespace aura
