// Pruebas del procesamiento del DeEsser (sin JUCE).
//   g++ -std=c++17 -O2 -Wall -Wextra -I Source tests/dsp_test.cpp -o dsp_test && ./dsp_test
#include "DeEsserDSP.h"

#include <cmath>
#include <cstdio>
#include <vector>

using LaPautaDSP::DeEsser;

static int failures = 0;
static const double kSr = 48000.0;
static const double kPi = 3.14159265358979323846;

#define CHECK(cond, ...)                                              \
    do {                                                              \
        if (cond) std::printf ("  PASS  ");                           \
        else { std::printf ("  FAIL  "); ++failures; }                \
        std::printf (__VA_ARGS__);                                    \
        std::printf ("\n");                                           \
    } while (0)

struct Tone { double freq, amp; };

static std::vector<float> makeSignal (const std::vector<Tone>& tones, int n, int offset = 0)
{
    std::vector<float> s ((size_t) n, 0.0f);
    for (int i = 0; i < n; ++i)
    {
        double v = 0.0;
        for (auto& t : tones) v += t.amp * std::sin (2.0 * kPi * t.freq * (double) (i + offset) / kSr);
        s[(size_t) i] = (float) v;
    }
    return s;
}

// Amplitud de una componente (correlacion con seno y coseno) sobre la ventana [start, start+len).
static double amplitudeAt (const std::vector<float>& s, double freq, int start, int len)
{
    double re = 0.0, im = 0.0;
    for (int i = 0; i < len; ++i)
    {
        const double ph = 2.0 * kPi * freq * (double) (start + i) / kSr;
        re += s[(size_t) (start + i)] * std::cos (ph);
        im += s[(size_t) (start + i)] * std::sin (ph);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (double) len;
}

static double toDb (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

struct Run
{
    std::vector<float> l, r;
    std::vector<float> reductionPerBlock;
    DeEsser::Meters last;
};

static Run run (DeEsser& d, std::vector<float> l, std::vector<float> r, const DeEsser::Params& p, int block = 64)
{
    Run out;
    const int n = (int) l.size();
    for (int pos = 0; pos < n; pos += block)
    {
        const int len = std::min (block, n - pos);
        out.last = d.process (l.data() + pos, r.data() + pos, len, p);
        out.reductionPerBlock.push_back (out.last.reductionDb);
    }
    out.l = std::move (l);
    out.r = std::move (r);
    return out;
}

static DeEsser makeDsp()
{
    DeEsser d;
    d.prepare (kSr);
    return d;
}

int main()
{
    const int N = 48000;          // 1 s
    const int W0 = 24000, WL = 24000;   // ventana de medida: ultimo 0.5 s (ciclos enteros)

    DeEsser::Params base;
    base.thresholdDb = -36.0f; base.frequency = 5506.0f; base.rangeDb = 8.0f;
    base.releaseMs = 120.0f; base.outputDb = 0.0f; base.split = false; base.bandPass = false;

    std::printf ("1) Wide: sibilancia fuerte (8 kHz, -10 dBFS) -> atenuacion = Range\n");
    {
        auto d = makeDsp();
        auto in = makeSignal ({ { 8000.0, 0.316 } }, N);
        auto o = run (d, in, in, base);
        const double red = toDb (amplitudeAt (in, 8000, W0, WL)) - toDb (amplitudeAt (o.l, 8000, W0, WL));
        CHECK (std::abs (red - 8.0) < 0.3, "reduccion medida %.2f dB (esperado 8.0)", red);
        CHECK (o.last.reductionDb > 7.5 && o.last.reductionDb <= 8.001, "medidor Atten %.2f dB", o.last.reductionDb);
        CHECK (o.last.energyDb > -16.0 && o.last.energyDb < -8.0, "medidor de energia %.1f dBFS", o.last.energyDb);
    }

    std::printf ("2) Por debajo del umbral no se toca el audio\n");
    {
        auto d = makeDsp();
        auto in = makeSignal ({ { 200.0, 0.1 } }, N);
        auto o = run (d, in, in, base);
        double maxDiff = 0.0;
        for (int i = 0; i < N; ++i) maxDiff = std::max (maxDiff, (double) std::abs (o.l[(size_t) i] - in[(size_t) i]));
        CHECK (maxDiff < 1.0e-6 && o.last.reductionDb == 0.0f, "diferencia maxima %.2e, atenuacion %.3f", maxDiff, o.last.reductionDb);
    }

    std::printf ("3) Split vs Wide con graves (200 Hz) + sibilancia (12 kHz)\n");
    {
        auto in = makeSignal ({ { 200.0, 0.2 }, { 12000.0, 0.3 } }, N);

        auto dw = makeDsp();
        auto w = run (dw, in, in, base);
        const double lowWide = toDb (amplitudeAt (w.l, 200, W0, WL)) - toDb (amplitudeAt (in, 200, W0, WL));
        const double highWide = toDb (amplitudeAt (w.l, 12000, W0, WL)) - toDb (amplitudeAt (in, 12000, W0, WL));
        CHECK (lowWide < -7.0 && highWide < -7.0, "Wide: graves %.2f dB, agudos %.2f dB (ambos bajan)", lowWide, highWide);

        auto ds = makeDsp();
        auto sp = base; sp.split = true;
        auto s = run (ds, in, in, sp);
        const double lowSplit = toDb (amplitudeAt (s.l, 200, W0, WL)) - toDb (amplitudeAt (in, 200, W0, WL));
        const double highSplit = toDb (amplitudeAt (s.l, 12000, W0, WL)) - toDb (amplitudeAt (in, 12000, W0, WL));
        CHECK (std::abs (lowSplit) < 0.2, "Split: graves intactos (%.3f dB)", lowSplit);
        CHECK (highSplit < -7.0, "Split: agudos atenuados (%.2f dB)", highSplit);
    }

    std::printf ("4) Split sin atenuacion es transparente en magnitud (cruce LR4)\n");
    {
        auto d = makeDsp();
        auto p = base; p.split = true; p.thresholdDb = 0.0f;
        const double freqs[] = { 100.0, 1000.0, 4000.0, 5506.0, 8000.0, 12000.0 };
        double worst = 0.0;
        for (double f : freqs)
        {
            d.reset();
            auto in = makeSignal ({ { f, 0.3 } }, N);
            auto o = run (d, in, in, p);
            worst = std::max (worst, std::abs (toDb (amplitudeAt (o.l, f, W0, WL)) - toDb (amplitudeAt (in, f, W0, WL))));
        }
        CHECK (worst < 0.1, "desviacion maxima %.3f dB", worst);
    }

    std::printf ("5) Release: la atenuacion vuelve a 0 tras la sibilancia\n");
    {
        auto d = makeDsp();
        auto p = base; p.releaseMs = 100.0f;
        auto burst = makeSignal ({ { 8000.0, 0.316 } }, 14400);          // 0.3 s
        burst.resize ((size_t) N, 0.0f);                                  // luego silencio
        auto o = run (d, burst, burst, p, 64);
        auto atTime = [&] (double sec) { return (double) o.reductionPerBlock[(size_t) (sec * kSr / 64.0)]; };
        const double r0 = atTime (0.29), r1 = atTime (0.40), r2 = atTime (0.80);
        CHECK (r0 > 7.5, "durante el burst %.2f dB", r0);
        CHECK (r1 > 2.0 && r1 < 4.5, "100 ms despues %.2f dB (~8*e^-1 = 2.9)", r1);
        CHECK (r2 < 0.1, "500 ms despues %.3f dB", r2);
    }

    std::printf ("6) Monitor S.Chain (HighPass): solo se oyen los agudos\n");
    {
        auto d = makeDsp();
        auto p = base; p.listen = true;
        auto in = makeSignal ({ { 200.0, 0.2 }, { 8000.0, 0.3 } }, N);
        auto o = run (d, in, in, p);
        const double low = toDb (amplitudeAt (o.l, 200, W0, WL)) - toDb (amplitudeAt (in, 200, W0, WL));
        const double high = toDb (amplitudeAt (o.l, 8000, W0, WL)) - toDb (amplitudeAt (in, 8000, W0, WL));
        CHECK (low < -60.0, "graves eliminados (%.1f dB)", low);
        CHECK (high > -3.0 && high < -0.8, "agudos presentes y sin atenuar (%.2f dB)", high);
    }

    std::printf ("7) Monitor S.Chain (BandPass) centrado en Frequency\n");
    {
        auto d = makeDsp();
        auto p = base; p.listen = true; p.bandPass = true;
        auto in = makeSignal ({ { 200.0, 0.2 }, { 5506.0, 0.3 } }, N);
        auto o = run (d, in, in, p);
        const double low = toDb (amplitudeAt (o.l, 200, W0, WL)) - toDb (amplitudeAt (in, 200, W0, WL));
        // 5506 Hz no cae en un numero entero de ciclos de la ventana: medimos con la ventana completa
        const double mid = toDb (amplitudeAt (o.l, 5506, 0, N)) - toDb (amplitudeAt (in, 5506, 0, N));
        CHECK (low < -20.0, "graves atenuados (%.1f dB)", low);
        CHECK (std::abs (mid) < 0.5, "Frequency pasa con ganancia unitaria (%.2f dB)", mid);
    }

    std::printf ("8) Bypass real (sin ganancia de salida) y ganancia de Output\n");
    {
        auto d = makeDsp();
        auto p = base; p.bypass = true; p.outputDb = 6.0f;
        auto in = makeSignal ({ { 8000.0, 0.316 }, { 300.0, 0.1 } }, N);
        auto o = run (d, in, in, p);
        double maxDiff = 0.0;
        for (int i = N / 2; i < N; ++i) maxDiff = std::max (maxDiff, (double) std::abs (o.l[(size_t) i] - in[(size_t) i]));
        CHECK (maxDiff < 1.0e-4, "bypass: diferencia maxima %.2e", maxDiff);

        auto d2 = makeDsp();
        auto p2 = base; p2.outputDb = 6.0f;
        auto quiet = makeSignal ({ { 200.0, 0.1 } }, N);
        auto o2 = run (d2, quiet, quiet, p2);
        const double g = toDb (amplitudeAt (o2.l, 200, W0, WL)) - toDb (amplitudeAt (quiet, 200, W0, WL));
        CHECK (std::abs (g - 6.0) < 0.05, "Output +6 dB -> %.3f dB", g);
    }

    std::printf ("9) Deteccion enlazada en estereo\n");
    {
        auto d = makeDsp();
        auto l = makeSignal ({ { 8000.0, 0.316 } }, N);
        auto r = makeSignal ({ { 8000.0, 0.01 } }, N);          // -40 dBFS, solo estaria bajo el umbral
        auto o = run (d, l, r, base);
        const double redL = toDb (amplitudeAt (l, 8000, W0, WL)) - toDb (amplitudeAt (o.l, 8000, W0, WL));
        const double redR = toDb (amplitudeAt (r, 8000, W0, WL)) - toDb (amplitudeAt (o.r, 8000, W0, WL));
        CHECK (std::abs (redL - redR) < 0.05 && redR > 7.0, "L %.2f dB, R %.2f dB (misma ganancia)", redL, redR);
    }

    std::printf ("10) Automatizar Frequency y parametros no produce NaN ni saltos enormes\n");
    {
        auto d = makeDsp();
        unsigned seed = 12345;
        bool ok = true;
        float peak = 0.0f;
        for (int b = 0; b < 2000; ++b)
        {
            std::vector<float> l (64), r (64);
            for (int i = 0; i < 64; ++i)
            {
                seed = seed * 1664525u + 1013904223u;
                l[(size_t) i] = ((float) (seed >> 8) / 8388608.0f - 1.0f) * 0.5f;
                seed = seed * 1664525u + 1013904223u;
                r[(size_t) i] = ((float) (seed >> 8) / 8388608.0f - 1.0f) * 0.5f;
            }
            auto p = base;
            p.frequency = (b % 2) ? 2000.0f : 16000.0f;
            p.split = (b / 7) % 2 == 0;
            p.listen = (b / 31) % 2 == 0;
            p.bandPass = (b / 13) % 2 == 0;
            p.thresholdDb = -60.0f;
            p.rangeDb = 24.0f;
            d.process (l.data(), r.data(), 64, p);
            for (int i = 0; i < 64; ++i)
            {
                if (! std::isfinite (l[(size_t) i]) || ! std::isfinite (r[(size_t) i])) ok = false;
                peak = std::max ({ peak, std::abs (l[(size_t) i]), std::abs (r[(size_t) i]) });
            }
        }
        CHECK (ok && peak < 4.0f, "todo finito, pico maximo %.2f", peak);
    }

    std::printf ("11) Silencio: salida cero y sin atenuacion\n");
    {
        auto d = makeDsp();
        std::vector<float> z ((size_t) N, 0.0f);
        auto o = run (d, z, z, base);
        double maxAbs = 0.0;
        for (float v : o.l) maxAbs = std::max (maxAbs, (double) std::abs (v));
        CHECK (maxAbs == 0.0 && o.last.reductionDb == 0.0f && o.last.energyDb <= -100.0f, "salida %.1e", maxAbs);
    }

    std::printf ("\n%s (%d fallo%s)\n", failures == 0 ? "TODAS LAS PRUEBAS PASARON" : "HAY FALLOS", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
