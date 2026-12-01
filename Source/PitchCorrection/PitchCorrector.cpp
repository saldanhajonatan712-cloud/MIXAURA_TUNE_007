#include "PitchCorrector.h"
#include <cmath>
#include <algorithm>

namespace aura
{
void PitchCorrector::prepare (double sampleRate)
{
    sr = sampleRate;
    reset();
}

void PitchCorrector::reset()
{
    voiced = false;
    detectedMidi = centreMidi = desired = current = 0.0f;
    target = -1;
    unvoicedCount = 0;
}

void PitchCorrector::setParameters (float retuneMs, float humanizeAmount, float flexTuneAmount, float a4Hz) noexcept
{
    humanize = std::clamp (humanizeAmount, 0.0f, 1.0f);
    flex = std::clamp (flexTuneAmount, 0.0f, 1.0f);
    a4 = std::clamp (a4Hz, 400.0f, 480.0f);
    coeff = retuneMs < 0.5f ? 1.0f : (float) (1.0 - std::exp (-1.0 / (retuneMs * 0.001 * sr)));
}

void PitchCorrector::onPitchEstimate (float hz, double hopSeconds) noexcept
{
    if (hz <= 0.0f)
    {
        if (++unvoicedCount > 4) { voiced = false; target = -1; desired = 0.0f; }
        return;
    }
    unvoicedCount = 0;

    const float midi = 69.0f + 12.0f * std::log2 (hz / a4);
    if (! voiced) centreMidi = midi;
    voiced = true;

    const float a = (float) (1.0 - std::exp (-hopSeconds / 0.12));
    centreMidi += (midi - centreMidi) * a;
    if (std::abs (midi - centreMidi) > 1.0f) centreMidi = midi;

    const bool keep = target >= 0 && quantizer.isAllowed (target) && std::abs (centreMidi - (float) target) < 0.65f;
    if (! keep) target = quantizer.nearest (centreMidi);

    if (target < 0) desired = 0.0f;
    else
    {
        float d = (float) target - midi + humanize * (midi - centreMidi);
        const float distCents = std::abs ((float) target - centreMidi) * 100.0f;
        d *= 1.0f - flex * std::min (1.0f, distCents / 50.0f); // Flex-Tune
        desired = std::clamp (d, -12.0f, 12.0f);
    }
    detectedMidi = midi;
}

float PitchCorrector::nextRatio() noexcept
{
    current += (desired - current) * coeff;
    return std::exp2 (current / 12.0f);
}
} // namespace aura
