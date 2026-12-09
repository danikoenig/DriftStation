// Misst die Qualitaet des Tape-Pfads bei Varispeed (ohne JUCE):
//   g++ -O2 -std=c++17 -I Source tests/ResampleTest.cpp Source/DriftEngine.cpp -o /tmp/resample && /tmp/resample
// Ein Sinuston wird aufgenommen und ueber den Loop wiedergegeben. Gemessen werden
//  - Fremdanteil: Energie ausserhalb +-2 % um die Tonhoehe, relativ zur Energie im Band (Spiegelfrequenzen, Aliasing)
//  - Hoehenverlust: Pegel des 1. und 4. Durchlaufs bei einem Ton nahe 10 kHz
#include "DriftEngine.h"
#include <complex>
#include <cstdio>
#include <vector>
#include <algorithm>

static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * M_PI / (double) len; std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len) { std::complex<double> w (1); for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } }
    }
}

static std::vector<float> run (double speed, double freq, float fb, double seconds, double toneSec, double toneStart = 6.0)
{
    const int sr = 48000, block = 256;
    drift::Engine e; drift::Params p; p.algo = drift::twoDelays; p.size = 1; p.fb = fb; p.blur = 0; p.drift = 0; p.speed = (float) speed;
    e.setParams (p); e.prepare (sr);
    const int total = (int) (seconds * sr);
    std::vector<float> out ((size_t) total), inL (block), inR (block), wl (block), wr (block);
    for (int pos = 0; pos < total; pos += block)
    {
        e.setParams (p);
        for (int i = 0; i < block; ++i)
        {
            const double t = (pos + i) / (double) sr;
            const double tt = t - toneStart; const double env = tt < 0 || tt > toneSec ? 0.0 : std::min (1.0, std::min (tt, toneSec - tt) / 0.05);   // 50 ms Ein-/Ausblendung
            inL[(size_t) i] = inR[(size_t) i] = (float) (0.3 * env * std::sin (2 * M_PI * freq * tt));
        }
        e.process (inL.data(), inR.data(), wl.data(), wr.data(), block);
        for (int i = 0; i < block && pos + i < total; ++i) out[(size_t) (pos + i)] = wl[(size_t) i];
    }
    return out;
}

int main()
{
    const int sr = 48000;
    std::printf ("Fremdanteil ausserhalb +-2 %% um den Ton (dB, kleiner = besser), 1 Durchlauf, fb 0.3\n%-8s", "Speed");
    const double freqs[] = { 1000, 4000, 9000 };
    for (double f : freqs) std::printf (" %8.0fHz", f);
    std::printf ("\n");
    for (double s : { 1.0, 0.92, 1.08, 1.5, 1.9 })
    {
        std::printf ("%-8.2f", s);
        for (double f : freqs)
        {
            auto o = run (s, f, 0.3f, 24.0, 2.0);
            // erstes Echo suchen (Huellkurve ueber 0.02), nur dieses Stueck analysieren
            size_t st = 0, en = 0; const size_t hop = 480;
            for (size_t i = 0; i + hop < o.size(); i += hop) { double m = 0; for (size_t k = 0; k < hop; ++k) m = std::max (m, (double) std::abs (o[i + k])); if (m > 0.02) { if (! st) st = i; en = i + hop; } else if (st && i > en + 2 * sr / 4) break; }
            const size_t N = 1 << 18; std::vector<std::complex<double>> x (N);
            const size_t len = std::min (en - st, N);
            for (size_t i = 0; i < len; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * M_PI * (double) i / (double) len); x[i] = o[st + i] * w; }
            fft (x);
            double in = 0, outE = 0; const double bin = (double) sr / (double) N;
            for (size_t k = 2; k < N / 2; ++k) { const double fr = k * bin, e = std::norm (x[k]); if (std::abs (fr - f) < 0.02 * f) in += e; else outE += e; }
            std::printf (" %10.1f", 10 * std::log10 (outE / std::max (in, 1e-30)));
        }
        std::printf ("\n");
    }

    std::printf ("\nHoehenverlust: Pegel eines 10-kHz-Tons nach 1 und 4 Durchlaeufen (fb 0.97), relativ zum Eingang in dB\n%-8s %10s %10s\n", "Speed", "1. Pass", "4. Pass");
    for (double s : { 1.0, 0.92, 1.08, 1.5 })
    {
        // Durchlaufzeit bestimmen: Hoechstwert pro Sekunde, Echo-Folge ueber Huellkurve
        auto o = run (s, 10000.0, 0.97f, 46.0, 0.4);
        std::vector<double> env; const int hop = 480;
        for (size_t i = 0; i + hop < o.size(); i += hop) { double m = 0; for (int k = 0; k < hop; ++k) m = std::max (m, (double) std::abs (o[i + k])); env.push_back (m); }
        // Echos finden: lokale Maxima der Huellkurve ueber 0.1 des Maximums, nach dem Direktsignal
        std::vector<double> echoes; size_t i = 0;
        while (i < env.size()) { if (env[i] > 0.02) { double m = 0; size_t j = i; while (j < env.size() && env[j] > 0.01) { m = std::max (m, env[j]); ++j; } echoes.push_back (m); i = j + 5; } else ++i; }
        std::printf ("%-8.2f", s);
        for (size_t k : { (size_t) 0, (size_t) 3 }) { if (k < echoes.size()) std::printf (" %10.1f", 20 * std::log10 (echoes[k] / 0.3)); else std::printf (" %10s", "-"); }
        std::printf ("   (%zu Echos erkannt)\n", echoes.size());
    }
}
