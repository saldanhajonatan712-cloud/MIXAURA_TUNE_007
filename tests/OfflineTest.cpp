// Offline DSP test for AUTO TUNE 007: renders synthetic vocals through TuneEngine and measures output pitch.
#include "../Source/DSP/TuneEngine.h"
#include <cstdio>
#include <vector>
#include <cmath>
#include <algorithm>

using namespace aura;

static std::vector<float> makeVoice (double sr, double hz, double seconds, double vibratoCents)
{
    std::vector<float> x ((size_t) (sr * seconds));
    double phase = 0.0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / sr;
        const double f = hz * std::pow (2.0, vibratoCents * std::sin (2 * kPi * 5.5 * t) / 1200.0);
        phase += 2 * kPi * f / sr;
        double s = 0.0;
        for (int k = 1; k <= 14; ++k)
        {
            const double hk = f * k;
            const double env = std::exp (-std::pow ((hk - 700) / 400, 2)) + 0.6 * std::exp (-std::pow ((hk - 1200) / 500, 2)) + 0.15;
            s += env * std::sin (phase * k) / k;
        }
        x[i] = (float) (0.3 * s);
    }
    return x;
}

static float measure (const std::vector<float>& x, double sr, size_t start)
{
    YinPitchDetector d;
    d.prepare (sr);
    std::vector<float> fs;
    for (size_t i = 0; i < x.size(); ++i)
        if (d.pushSample (x[i]) && i > start && d.getFrequency() > 0) fs.push_back (d.getFrequency());
    if (fs.empty()) return 0.0f;
    std::nth_element (fs.begin(), fs.begin() + (long) fs.size() / 2, fs.end());
    return fs[fs.size() / 2];
}

static int failures = 0;

static void run (const char* name, double sr, double inHz, TuneSettings s, double expectedHz, double vib = 0, TuneEngine* keep = nullptr)
{
    TuneEngine local;
    TuneEngine& e = keep ? *keep : local;
    e.prepare (sr, 2);
    e.setSettings (s);
    auto L = makeVoice (sr, inHz, 2.0, vib);
    auto R = L;
    bool bad = false;
    float peak = 0;
    for (size_t off = 0; off < L.size(); off += 512)
    {
        const int n = (int) std::min<size_t> (512, L.size() - off);
        float* ch[2] = { L.data() + off, R.data() + off };
        e.process (ch, 2, n);
    }
    for (float v : L) { if (! std::isfinite (v)) bad = true; peak = std::max (peak, std::abs (v)); }
    const float out = measure (L, sr, (size_t) (sr * 0.8));
    const double cents = out > 0 ? 1200.0 * std::log2 (out / expectedHz) : 9999;
    const bool ok = ! bad && std::abs (cents) < 15 && peak < 2.0f;
    if (! ok) ++failures;
    std::printf ("[%s] %-36s sr=%6.0f in=%7.2fHz out=%7.2fHz expected=%7.2fHz err=%+6.1fc latency=%dsmp\n",
                 ok ? "PASS" : "FAIL", name, sr, inHz, out, expectedHz, cents, e.getLatencySamples());
}

int main()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        TuneSettings chrom; chrom.scale = ScaleQuantizer::Chromatic;
        run ("Chromatic 228Hz -> A#3", sr, 228, chrom, 233.08);

        TuneSettings cmaj; cmaj.scale = ScaleQuantizer::Major;
        run ("C Major 228Hz -> A3", sr, 228, cmaj, 220.0);
        run ("C Major male 105Hz -> A2", sr, 105, cmaj, 110.0);
        run ("C Major female 505Hz -> B4", sr, 505, cmaj, 493.88);

        TuneSettings fast = cmaj; fast.retuneMs = 0.0f;
        run ("Retune 0ms 228Hz -> A3", sr, 228, fast, 220.0);

        TuneSettings byp = cmaj; byp.bypass = true;
        run ("Bypass keeps 228Hz", sr, 228, byp, 228.0);

        TuneSettings a432 = cmaj; a432.a4 = 432.0f;
        run ("A4=432 220Hz -> A3@432", sr, 220, a432, 216.0);

        TuneSettings dmin; dmin.key = 2; dmin.scale = ScaleQuantizer::Minor; // D minor: A# allowed
        run ("D Minor 228Hz -> A#3", sr, 228, dmin, 233.08);

        TuneSettings man; man.scale = ScaleQuantizer::Manual; man.manualNotes.fill (false); man.manualNotes[7] = true;
        run ("Allowed notes (only G) -> G3", sr, 228, man, 196.0);

        TuneSettings hum = cmaj; hum.humanize = 1.0f;
        run ("Humanize 100% + vibrato -> A3", sr, 228, hum, 220.0, 30.0);

        TuneSettings flex = cmaj; flex.flexTune = 1.0f;
        run ("Flex 100% near note 222Hz -> ~A3", sr, 222, flex, 221.7); // 15c off -> 30% kept
        run ("Flex 100% far bend 233Hz kept", sr, 233.08, flex, 233.08);
    }

    // key detection: sing A, C#, E (A major triad) -> A major
    std::array<float, 12> h {}; h[9] = 3; h[1] = 2; h[4] = 2; h[11] = 1; h[2] = 1;
    int key = -1, scale = -1;
    TuneEngine::estimateKey (h, key, scale);
    const bool keyOk = key == 9 && scale == 1;
    if (! keyOk) ++failures;
    std::printf ("[%s] Key detection A major triad -> key=%d scale=%d\n", keyOk ? "PASS" : "FAIL", key, scale);

    std::printf (failures == 0 ? "\nALL TESTS PASSED\n" : "\n%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
