#pragma once
#include "ScaleQuantizer.h"

namespace aura
{
/**
    Decides the target note and produces a smoothed per-sample pitch ratio.
    - Retune Speed: glide time toward the target (0 ms = instant snap).
    - Humanize: keeps a share of natural deviation (vibrato, scoops) around the note centre.
    - Flex-Tune: the further the singer is from the target, the less correction is applied,
      letting intentional expressive bends through while near-misses are fixed.
    - A4 reference: tuning reference in Hz (e.g. 440 / 432).
    Note hysteresis keeps the target from flickering between neighbouring notes.
*/
class PitchCorrector
{
public:
    void prepare (double sampleRate);
    void reset();

    void setMask (const std::array<bool, 12>& m) noexcept { quantizer.setMask (m); }
    void setParameters (float retuneMs, float humanizeAmount, float flexTuneAmount, float a4Hz) noexcept;

    void onPitchEstimate (float hz, double hopSeconds) noexcept;
    float nextRatio() noexcept;

    bool  isVoiced() const noexcept               { return voiced; }
    float getDetectedMidi() const noexcept        { return detectedMidi; }
    int   getTargetMidi() const noexcept          { return target; }
    float getCorrectionSemitones() const noexcept { return current; }

private:
    ScaleQuantizer quantizer;
    double sr = 44100.0;
    float coeff = 1.0f, humanize = 0.0f, flex = 0.0f, a4 = 440.0f;
    bool voiced = false;
    float detectedMidi = 0.0f, centreMidi = 0.0f, desired = 0.0f, current = 0.0f;
    int target = -1, unvoicedCount = 0;
};
} // namespace aura
