#pragma once
// LA PAUTA DeEsser - procesamiento de audio (C++17 puro, sin dependencias de JUCE).
// Mantenerlo independiente permite probarlo con tests/dsp_test.cpp sin compilar el plugin.
//
// Estructura (igual que el DeEsser de referencia):
//   entrada --> filtro SideChain (HighPass 24 dB/oct o BandPass) --> detector de energia
//           --> compresor de dureza fija (umbral + rango) --> ganancia de atenuacion
//   * Wide : la ganancia se aplica a toda la senal.
//   * Split: la senal se divide con un cruce Linkwitz-Riley 4 (24 dB/oct) en Frequency y la
//            ganancia se aplica solo a la banda alta.
//   * Monitor S.Chain: se escucha la senal filtrada del SideChain en lugar del audio.
// La deteccion esta enlazada en estereo (una sola ganancia para L y R) para no mover la imagen.

#include <algorithm>
#include <cmath>

namespace LaPautaDSP
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g) noexcept  { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }

// Coeficientes de un filtro de variable de estado TPT (Zavalishin / Simper).
struct SvfCoeffs
{
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 1.0f;

    static SvfCoeffs make (double sampleRate, double freq, double q) noexcept
    {
        const double f = std::min (std::max (freq, 20.0), sampleRate * 0.45);
        const double g = std::tan (kPi * f / sampleRate);
        const double k = 1.0 / q;
        SvfCoeffs c;
        c.k  = (float) k;
        c.a1 = (float) (1.0 / (1.0 + g * (g + k)));
        c.a2 = (float) (g * c.a1);
        c.a3 = (float) (g * c.a2);
        return c;
    }
};

// Estado de una etapa de filtro (un canal).
struct SvfState
{
    float ic1 = 0.0f, ic2 = 0.0f;

    void reset() noexcept { ic1 = ic2 = 0.0f; }

    inline void process (const SvfCoeffs& c, float v0, float& low, float& band, float& high) noexcept
    {
        const float v3 = v0 - ic2;
        const float v1 = c.a1 * ic1 + c.a2 * v3;
        const float v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        low = v2;
        band = v1;
        high = v0 - c.k * v1 - v2;
    }
};

class DeEsser
{
public:
    struct Params
    {
        float thresholdDb = -36.0f;   // -80 .. 0 dB (energia del SideChain)
        float frequency   = 5506.0f;  // Hz
        float rangeDb     = 8.0f;     // atenuacion maxima, 0 .. 24 dB
        float releaseMs   = 120.0f;   // 20 .. 500 ms
        float outputDb    = 0.0f;     // -12 .. +12 dB
        bool  split       = true;     // true = Split, false = Wide
        bool  bandPass    = false;    // true = SideChain BandPass, false = HighPass
        bool  listen      = false;    // true = monitor S.Chain
        bool  bypass      = false;
    };

    struct Meters
    {
        float energyDb    = -120.0f;  // maxima energia del SideChain en el bloque (dBFS)
        float reductionDb = 0.0f;     // maxima atenuacion en el bloque (dB, >= 0)
        float peakL       = 0.0f;     // pico de salida (lineal)
        float peakR       = 0.0f;
    };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate > 1000.0 ? newSampleRate : 44100.0;
        envAttack   = coefFor (0.0001);   // 0.1 ms
        envRelease  = coefFor (0.004);    // 4 ms
        gainAttack  = coefFor (0.001);    // 1 ms
        smoothCoef  = coefFor (0.005);    // 5 ms para modo / listen / bypass / salida
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            scHp1[ch].reset(); scHp2[ch].reset(); scBp[ch].reset();
            xo1[ch].reset();   xo2[ch].reset();   xo3[ch].reset();
        }
        env = 0.0f;
        reduction = 0.0f;
        needsInit = true;
    }

    // Procesa un bloque estereo in-place.
    Meters process (float* left, float* right, int numSamples, const Params& p) noexcept
    {
        Meters m;
        if (numSamples <= 0) return m;

        const float targetFreq = std::min (std::max (p.frequency, 20.0f), (float) (sampleRate * 0.45));
        if (needsInit)
        {
            freqCur = targetFreq;
            updateCoefficients();
            outGain  = dbToGain (p.outputDb);
            modeMix  = p.split ? 1.0f : 0.0f;
            listenMix = p.listen ? 1.0f : 0.0f;
            bypassMix = p.bypass ? 1.0f : 0.0f;
            needsInit = false;
        }

        const float thr       = p.thresholdDb;
        const float range     = std::max (0.0f, p.rangeDb);
        const float gainRel   = coefFor ((double) std::max (1.0f, p.releaseMs) * 0.001);
        const float outTarget = dbToGain (p.outputDb);
        const float modeT     = p.split ? 1.0f : 0.0f;
        const float listenT   = p.listen ? 1.0f : 0.0f;
        const float bypassT   = p.bypass ? 1.0f : 0.0f;
        const bool  bandPass  = p.bandPass;

        float* ch[2] = { left, right };
        float energyMax = -120.0f, redMax = 0.0f, pkL = 0.0f, pkR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            // Frecuencia suavizada: se recalculan los coeficientes cada 16 muestras mientras se mueve.
            if ((i & 15) == 0 && freqCur != targetFreq)
            {
                freqCur += 0.25f * (targetFreq - freqCur);
                if (std::abs (targetFreq - freqCur) < 0.5f) freqCur = targetFreq;
                updateCoefficients();
            }

            outGain   += smoothCoef * (outTarget - outGain);
            modeMix   += smoothCoef * (modeT - modeMix);
            listenMix += smoothCoef * (listenT - listenMix);
            bypassMix += smoothCoef * (bypassT - bypassMix);

            float in[2], sc[2], lowBand[2], highBand[2];
            float peak = 0.0f;

            for (int c = 0; c < 2; ++c)
            {
                const float x = ch[c][i];
                in[c] = x;
                float lo, bd, hi;

                // SideChain
                if (bandPass)
                {
                    scBp[c].process (cBp, x, lo, bd, hi);
                    sc[c] = bd * cBp.k;               // pico de ganancia unitaria en Frequency
                }
                else
                {
                    scHp1[c].process (cHp, x, lo, bd, hi);
                    scHp2[c].process (cHp, hi, lo, bd, hi);
                    sc[c] = hi;                       // HighPass de 4 polos
                }
                peak = std::max (peak, std::abs (sc[c]));

                // Cruce Linkwitz-Riley 4 para el modo Split
                float l1, b1, h1, l2, b2, h2, l3, b3, h3;
                xo1[c].process (cXo, x, l1, b1, h1);
                xo2[c].process (cXo, l1, l2, b2, h2);
                xo3[c].process (cXo, h1, l3, b3, h3);
                lowBand[c]  = l2;
                highBand[c] = h3;
            }

            // Detector de energia (seguidor de picos) enlazado en estereo
            env += (peak > env ? envAttack : envRelease) * (peak - env);

            float target = 0.0f;
            float envDb = -120.0f;
            if (env > 1.0e-6f)
            {
                envDb = gainToDb (env);
                const float over = envDb - thr;
                if (over > 0.0f) target = std::min (range, over * kSlope);
            }

            reduction += (target > reduction ? gainAttack : gainRel) * (target - reduction);
            if (reduction < 1.0e-5f) reduction = 0.0f;
            const float gain = reduction > 0.0f ? dbToGain (-reduction) : 1.0f;

            energyMax = std::max (energyMax, envDb);
            redMax = std::max (redMax, reduction);

            for (int c = 0; c < 2; ++c)
            {
                const float wide   = in[c] * gain;
                const float split  = lowBand[c] + highBand[c] * gain;
                const float proc   = wide + modeMix * (split - wide);
                const float wet    = proc + listenMix * (sc[c] - proc);
                float y = wet * outGain;
                y += bypassMix * (in[c] - y);
                ch[c][i] = y;

                const float a = std::abs (y);
                if (c == 0) pkL = std::max (pkL, a); else pkR = std::max (pkR, a);
            }
        }

        m.energyDb = energyMax;
        m.reductionDb = redMax;
        m.peakL = pkL;
        m.peakR = pkR;
        return m;
    }

    static constexpr float kSlope = 0.72f;   // dB de atenuacion por cada dB sobre el umbral

private:
    float coefFor (double seconds) const noexcept
    {
        return (float) (1.0 - std::exp (-1.0 / (sampleRate * seconds)));
    }

    void updateCoefficients() noexcept
    {
        cHp = SvfCoeffs::make (sampleRate, freqCur, 0.70710678);
        cBp = SvfCoeffs::make (sampleRate, freqCur, 1.2);
        cXo = cHp;
    }

    double sampleRate = 44100.0;
    float envAttack = 0.2f, envRelease = 0.005f, gainAttack = 0.02f, smoothCoef = 0.004f;

    SvfCoeffs cHp, cBp, cXo;
    SvfState scHp1[2], scHp2[2], scBp[2], xo1[2], xo2[2], xo3[2];

    float env = 0.0f, reduction = 0.0f;
    float freqCur = 5506.0f, outGain = 1.0f, modeMix = 1.0f, listenMix = 0.0f, bypassMix = 0.0f;
    bool needsInit = true;
};
} // namespace LaPautaDSP
