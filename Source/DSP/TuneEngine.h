#pragma once
#include <array>
#include "CircularBuffer.h"
#include "../PitchDetection/YinPitchDetector.h"
#include "../PitchCorrection/PitchCorrector.h"
#include "../PitchCorrection/PsolaShifter.h"

namespace aura
{
struct TuneSettings
{
    bool bypass = false;
    int key = 0, scale = 1;
    std::array<bool, 12> manualNotes { { true, true, true, true, true, true, true, true, true, true, true, true } };
    float retuneMs = 40.0f, humanize = 0.2f, flexTune = 0.0f, a4 = 440.0f;
};

struct TuneTelemetry
{
    float frequencyHz = 0.0f, detectedMidi = 0.0f, correctionCents = 0.0f;
    int targetMidi = -1;
    bool voiced = false;
};

/** Pitch-correction engine: YIN detection -> scale target -> PSOLA shift (timbre preserved) -> bypass crossfade. */
class TuneEngine
{
public:
    static constexpr int maxChannels = 2;
    static constexpr float minFrequency = 75.0f;

    void prepare (double sampleRate, int numChannels);
    void reset();
    void setSettings (const TuneSettings& s) noexcept;
    void process (float* const* channelData, int numChannels, int numSamples) noexcept;

    int getLatencySamples() const noexcept { return shifters[0].getLatency(); }
    TuneTelemetry getTelemetry() const noexcept { return telemetry; }
    const std::array<bool, 12>& getActiveMask() const noexcept { return activeMask; }

    /** Pitch-class histogram (seconds of voiced singing per note) used for key detection. */
    const std::array<float, 12>& getNoteHistogram() const noexcept { return histogram; }
    void clearNoteHistogram() noexcept { histogram.fill (0.0f); }

    /** Krumhansl key estimation from a histogram. Returns key 0..11 and scale (1 = Major, 2 = Minor). */
    static void estimateKey (const std::array<float, 12>& hist, int& key, int& scale) noexcept;

private:
    double sr = 44100.0;
    YinPitchDetector detector;
    PitchCorrector corrector;
    std::array<PsolaShifter, maxChannels> shifters;
    std::array<CircularBuffer, maxChannels> dryDelay;
    int64_t pos = 0;

    float targetPeriod = 0.0f, currentPeriod = 0.0f, periodCoeff = 0.01f, gainCoeff = 0.001f;
    float wetTarget = 1.0f, wetSmoothed = 1.0f, lastHz = 0.0f, a4 = 440.0f;
    double hopSeconds = 0.005;

    std::array<bool, 12> activeMask {};
    std::array<float, 12> histogram {};
    TuneTelemetry telemetry;
};
} // namespace aura
