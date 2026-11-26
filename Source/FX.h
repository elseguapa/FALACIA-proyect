// Falacia - motor DSP (C++ puro, sin dependencias de JUCE)
// Cadena: Shaper -> Warmth -> Bit Crash -> Chorus -> Autopan -> Delay
//         -> [Reverb, en PluginProcessor] -> Air -> Mix -> Output
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace falacia
{
struct Params
{
    float shaper   = 0.0f;  // -1..1 (tilt EQ: oscuro <-> brillante)
    float warmth   = 0.0f;  // 0..1
    float bitcrash = 0.0f;  // 0..1
    float chorus   = 0.0f;  // 0..1
    float autopan  = 0.0f;  // 0..1
    float delay    = 0.0f;  // 0..1
    float reverb   = 0.0f;  // 0..1 (lo aplica el procesador)
    float air      = 0.0f;  // 0..1
    float mix      = 1.0f;  // 0..1
    float outputDb = 0.0f;  // dB
};

namespace detail
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

struct Smoother
{
    float cur = 0.0f, target = 0.0f, step = 0.0f;
    int remaining = 0;

    void reset (float v) { cur = target = v; step = 0.0f; remaining = 0; }

    void set (float t, int rampSamples)
    {
        if (t == target)
            return;
        target = t;
        remaining = std::max (1, rampSamples);
        step = (t - cur) / (float) remaining;
    }

    float next()
    {
        if (remaining > 0)
        {
            cur += step;
            if (--remaining == 0)
                cur = target;
        }
        return cur;
    }
};

struct BiquadCoefs
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;

    // Shelving de Robert Bristow-Johnson (S = 1)
    static BiquadCoefs shelf (bool high, double sr, double freq, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * 3.14159265358979323846 * std::min (freq, sr * 0.45) / sr;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / 2.0 * std::sqrt (2.0);   // S = 1 -> sqrt((A+1/A)*(1/S-1)+2) = sqrt(2)
        const double sq = 2.0 * std::sqrt (A) * alpha;
        double b0, b1, b2, a0, a1, a2;

        if (! high)
        {
            b0 = A * ((A + 1) - (A - 1) * cw + sq);
            b1 = 2 * A * ((A - 1) - (A + 1) * cw);
            b2 = A * ((A + 1) - (A - 1) * cw - sq);
            a0 = (A + 1) + (A - 1) * cw + sq;
            a1 = -2 * ((A - 1) + (A + 1) * cw);
            a2 = (A + 1) + (A - 1) * cw - sq;
        }
        else
        {
            b0 = A * ((A + 1) + (A - 1) * cw + sq);
            b1 = -2 * A * ((A - 1) + (A + 1) * cw);
            b2 = A * ((A + 1) + (A - 1) * cw - sq);
            a0 = (A + 1) - (A - 1) * cw + sq;
            a1 = 2 * ((A - 1) - (A + 1) * cw);
            a2 = (A + 1) - (A - 1) * cw - sq;
        }

        BiquadCoefs c;
        c.b0 = (float) (b0 / a0);
        c.b1 = (float) (b1 / a0);
        c.b2 = (float) (b2 / a0);
        c.a1 = (float) (a1 / a0);
        c.a2 = (float) (a2 / a0);
        return c;
    }
};

struct BiquadState
{
    float z1 = 0.0f, z2 = 0.0f;

    inline float run (const BiquadCoefs& c, float x)
    {
        const float y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0.0f; }
};

inline float readFrac (const std::vector<float>& buf, int writePos, float delaySamples)
{
    const int size = (int) buf.size();
    float rp = (float) writePos - delaySamples;
    while (rp < 0.0f)
        rp += (float) size;
    int i0 = (int) rp;
    const float f = rp - (float) i0;
    if (i0 >= size) i0 -= size;
    int i1 = i0 + 1;
    if (i1 >= size) i1 -= size;
    return buf[(size_t) i0] + f * (buf[(size_t) i1] - buf[(size_t) i0]);
}
} // namespace detail

class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize)
    {
        sr = sampleRate;
        rampSamples = std::max (1, (int) (0.03 * sr));
        dryL.assign ((size_t) std::max (maxBlockSize, 1), 0.0f);
        dryR = dryL;

        chBufL.assign ((size_t) (0.08 * sr) + 8, 0.0f);
        chBufR = chBufL;
        dlBufL.assign ((size_t) (2.7 * sr) + 8, 0.0f);
        dlBufR = dlBufL;

        dcCoef = 1.0f - detail::kTwoPi * 18.0f / (float) sr;
        fbLpK = 1.0f - std::exp (-detail::kTwoPi * 3800.0f / (float) sr);

        reset();
    }

    void reset()
    {
        std::fill (chBufL.begin(), chBufL.end(), 0.0f);
        std::fill (chBufR.begin(), chBufR.end(), 0.0f);
        std::fill (dlBufL.begin(), dlBufL.end(), 0.0f);
        std::fill (dlBufR.begin(), dlBufR.end(), 0.0f);
        chPos = dlPos = 0;
        chPhase = panPhase = 0.0f;
        holdPhase = 0.0f;
        holdL = holdR = 0.0f;
        dcX1L = dcX1R = dcY1L = dcY1R = 0.0f;
        fbLpL = fbLpR = 0.0f;
        dlTimeL = dlTimeR = 0.0f;
        for (auto* s : { &lowL, &lowR, &highL, &highR, &airL, &airR })
            s->reset();
        ctrPre = ctrPost = 0;
        initialised = false;
    }

    // Etapa 1: todo lo anterior a la reverb. Guarda internamente la señal seca.
    void processPre (float* l, float* r, int n, const Params& p, double bpm)
    {
        if ((size_t) n > dryL.size())
        {
            dryL.resize ((size_t) n);
            dryR.resize ((size_t) n);
        }

        if (! initialised)
        {
            sShaper.reset (p.shaper);   sWarm.reset (p.warmth);
            sCrash.reset (p.bitcrash);  sChorus.reset (p.chorus);
            sPan.reset (p.autopan);     sDelay.reset (p.delay);
            sAir.reset (p.air);         sMix.reset (p.mix);
            sOut.reset (std::pow (10.0f, p.outputDb / 20.0f));
            initialised = true;
        }

        sShaper.set (p.shaper, rampSamples);  sWarm.set (p.warmth, rampSamples);
        sCrash.set (p.bitcrash, rampSamples); sChorus.set (p.chorus, rampSamples);
        sPan.set (p.autopan, rampSamples);    sDelay.set (p.delay, rampSamples);

        bpm = std::clamp (bpm, 40.0, 300.0);
        const float beatSec = (float) (60.0 / bpm);
        const float maxDelay = (float) (2.6 * sr);
        const float tgtL = std::min (0.5f * beatSec * (float) sr, maxDelay);    // corchea
        const float tgtR = std::min (0.75f * beatSec * (float) sr, maxDelay);   // corchea con puntillo
        if (dlTimeL <= 0.0f) dlTimeL = tgtL;
        if (dlTimeR <= 0.0f) dlTimeR = tgtR;

        const float panRate = (float) (bpm / 60.0 / 2.0);   // 1 ciclo cada 2 pulsos
        const float panInc = panRate / (float) sr;
        const float chInc = 0.8f / (float) sr;
        const float fSr = (float) sr;
        const int chSize = (int) chBufL.size();
        const int dlSize = (int) dlBufL.size();

        for (int i = 0; i < n; ++i)
        {
            float inL = l[i], inR = r[i];
            dryL[(size_t) i] = inL;
            dryR[(size_t) i] = inR;

            const float tilt = sShaper.next();
            const float wm = sWarm.next();
            const float cr = sCrash.next();
            const float ch = sChorus.next();
            const float pn = sPan.next();
            const float dy = sDelay.next();

            // ---- Shaper (tilt EQ) ----
            if ((ctrPre++ & 31) == 0)
            {
                lowCoef  = detail::BiquadCoefs::shelf (false, sr, 180.0,  -tilt * 7.0);
                highCoef = detail::BiquadCoefs::shelf (true,  sr, 4000.0,  tilt * 7.0);
            }
            inL = highL.run (highCoef, lowL.run (lowCoef, inL));
            inR = highR.run (highCoef, lowR.run (lowCoef, inR));

            // ---- Warmth (saturacion asimetrica suave) ----
            {
                const float drive = 1.0f + 3.0f * wm;
                const float bias = 0.12f * wm;
                const float comp = 1.0f / std::sqrt (drive);
                const float blend = std::min (1.0f, wm * 2.0f);
                const float tb = std::tanh (bias);

                float wl = (std::tanh (drive * inL + bias) - tb) * comp;
                float wr = (std::tanh (drive * inR + bias) - tb) * comp;

                // bloqueo de DC (la asimetria genera continua)
                const float yl = wl - dcX1L + dcCoef * dcY1L;
                const float yr = wr - dcX1R + dcCoef * dcY1R;
                dcX1L = wl; dcY1L = yl;
                dcX1R = wr; dcY1R = yr;

                inL += (yl - inL) * blend;
                inR += (yr - inR) * blend;
            }

            // ---- Bit Crash ----
            {
                const float bits = 16.0f - 11.0f * cr;
                const float steps = std::exp2 (bits - 1.0f);
                const float hold = 1.0f + cr * cr * 30.0f;
                holdPhase += 1.0f / hold;
                if (holdPhase >= 1.0f)
                {
                    holdPhase -= 1.0f;
                    holdL = inL;
                    holdR = inR;
                }
                const float qL = std::round (holdL * steps) / steps;
                const float qR = std::round (holdR * steps) / steps;
                const float blend = std::min (1.0f, cr * 5.0f);
                inL += (qL - inL) * blend;
                inR += (qR - inR) * blend;
            }

            // ---- Chorus ----
            {
                chPhase += chInc;
                if (chPhase >= 1.0f) chPhase -= 1.0f;
                const float mL = std::sin (detail::kTwoPi * chPhase);
                const float mR = std::sin (detail::kTwoPi * (chPhase + 0.25f));

                chBufL[(size_t) chPos] = inL;
                chBufR[(size_t) chPos] = inR;

                const float dL = (0.014f + 0.0035f * mL) * fSr;
                const float dR = (0.014f + 0.0035f * mR) * fSr;
                const float cL = detail::readFrac (chBufL, chPos, dL);
                const float cR = detail::readFrac (chBufR, chPos, dR);
                if (++chPos >= chSize) chPos = 0;

                const float w = 0.5f * ch;
                inL = inL * (1.0f - w) + cL * w;
                inR = inR * (1.0f - w) + cR * w;
            }

            // ---- Autopan (sincronizado al tempo) ----
            {
                panPhase += panInc;
                if (panPhase >= 1.0f) panPhase -= 1.0f;
                const float pan = pn * std::sin (detail::kTwoPi * panPhase);   // -1..1
                const float th = (pan + 1.0f) * detail::kPi * 0.25f;
                const float gL = 1.41421356f * std::cos (th);
                const float gR = 1.41421356f * std::sin (th);
                inL *= gL;
                inR *= gR;
            }

            // ---- Delay estereo (1/8 izq, 1/8 con puntillo der, realimentacion cruzada) ----
            {
                dlTimeL += 0.0005f * (tgtL - dlTimeL);
                dlTimeR += 0.0005f * (tgtR - dlTimeR);

                const float dl = detail::readFrac (dlBufL, dlPos, std::max (dlTimeL, 1.0f));
                const float dr = detail::readFrac (dlBufR, dlPos, std::max (dlTimeR, 1.0f));

                fbLpL += fbLpK * (dr - fbLpL);
                fbLpR += fbLpK * (dl - fbLpR);

                dlBufL[(size_t) dlPos] = inL + 0.45f * fbLpL;
                dlBufR[(size_t) dlPos] = inR + 0.45f * fbLpR;
                if (++dlPos >= dlSize) dlPos = 0;

                inL += dl * dy * 0.75f;
                inR += dr * dy * 0.75f;
            }

            l[i] = inL;
            r[i] = inR;
        }
    }

    // Etapa 2: despues de la reverb. Air + mezcla seco/humedo + salida.
    void processPost (float* l, float* r, int n, const Params& p)
    {
        sAir.set (p.air, rampSamples);
        sMix.set (p.mix, rampSamples);
        sOut.set (std::pow (10.0f, p.outputDb / 20.0f), rampSamples);

        for (int i = 0; i < n; ++i)
        {
            const float a = sAir.next();
            const float mix = sMix.next();
            const float g = sOut.next();

            if ((ctrPost++ & 31) == 0)
                airCoef = detail::BiquadCoefs::shelf (true, sr, 8000.0, 9.0 * a);

            float wl = airL.run (airCoef, l[i]);
            float wr = airR.run (airCoef, r[i]);

            // un poco de ancho estereo ("espacio")
            const float m = 0.5f * (wl + wr);
            const float s = 0.5f * (wl - wr) * (1.0f + 0.5f * a);
            wl = m + s;
            wr = m - s;

            float ol = dryL[(size_t) i] * (1.0f - mix) + wl * mix;
            float or_ = dryR[(size_t) i] * (1.0f - mix) + wr * mix;

            ol *= g;
            or_ *= g;

            l[i] = std::isfinite (ol) ? ol : 0.0f;
            r[i] = std::isfinite (or_) ? or_ : 0.0f;
        }
    }

private:
    double sr = 44100.0;
    int rampSamples = 1323;
    bool initialised = false;

    std::vector<float> dryL, dryR;
    std::vector<float> chBufL, chBufR, dlBufL, dlBufR;
    int chPos = 0, dlPos = 0;

    float chPhase = 0.0f, panPhase = 0.0f, holdPhase = 0.0f;
    float holdL = 0.0f, holdR = 0.0f;
    float dcCoef = 0.999f, dcX1L = 0.0f, dcX1R = 0.0f, dcY1L = 0.0f, dcY1R = 0.0f;
    float fbLpK = 0.5f, fbLpL = 0.0f, fbLpR = 0.0f;
    float dlTimeL = 0.0f, dlTimeR = 0.0f;

    detail::Smoother sShaper, sWarm, sCrash, sChorus, sPan, sDelay, sAir, sMix, sOut;
    detail::BiquadCoefs lowCoef, highCoef, airCoef;
    detail::BiquadState lowL, lowR, highL, highR, airL, airR;
    unsigned ctrPre = 0, ctrPost = 0;
};
} // namespace falacia
