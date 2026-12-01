#pragma once
#include "../DSP/CircularBuffer.h"
#include <vector>

namespace aura
{
/**
    Real-time YIN fundamental-frequency detector.
    Input is low-passed and decimated to ~22 kHz to keep CPU low, then analysed every hop (~5 ms).
*/
class YinPitchDetector
{
public:
    void prepare (double sampleRate, float minHz = 75.0f, float maxHz = 1100.0f);
    void reset();

    /** Feed one sample. Returns true when a new estimate is available. */
    bool pushSample (float x) noexcept;

    float getFrequency() const noexcept  { return frequency; }   // 0 = unvoiced / silence
    float getConfidence() const noexcept { return confidence; }
    double getHopSeconds() const noexcept { return (double) hopSize / decSr; }

private:
    void analyse() noexcept;

    double sr = 44100.0, decSr = 22050.0;
    int decim = 2, decimCounter = 0;
    Biquad aa1, aa2;

    std::vector<float> history, frame, diff;
    int histPos = 0, windowSize = 0, minLag = 2, maxLag = 0, frameLen = 0, hopSize = 0, hopCounter = 0;

    float frequency = 0.0f, confidence = 0.0f;
    float threshold = 0.15f;
    float silenceRms = 0.003f; // ~ -50 dBFS gate
};
} // namespace aura
