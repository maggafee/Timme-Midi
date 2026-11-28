#include "PitchDetector.h"
#include <algorithm>

static constexpr double kPi = 3.14159265358979323846;

void Biquad::setLowpass (double sr, double fc, double q)
{
    const double w0 = 2.0 * kPi * std::min (fc, sr * 0.49) / sr;
    const double cs = std::cos (w0), sn = std::sin (w0);
    const double alpha = sn / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = (float) (((1.0 - cs) * 0.5) / a0);
    b1 = (float) ((1.0 - cs) / a0);
    b2 = b0;
    a1 = (float) ((-2.0 * cs) / a0);
    a2 = (float) ((1.0 - alpha) / a0);
}

void Biquad::setHighpass (double sr, double fc, double q)
{
    const double w0 = 2.0 * kPi * std::min (fc, sr * 0.49) / sr;
    const double cs = std::cos (w0), sn = std::sin (w0);
    const double alpha = sn / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = (float) (((1.0 + cs) * 0.5) / a0);
    b1 = (float) (-(1.0 + cs) / a0);
    b2 = b0;
    a1 = (float) ((-2.0 * cs) / a0);
    a2 = (float) ((1.0 - alpha) / a0);
}

void PitchDetector::prepare (double sr)
{
    hostRate = sr;
    decimation = std::max (1, (int) std::lround (sr / 16000.0));
    analysisRate = sr / decimation;
    // 4th-order Butterworth-ish anti-alias filter
    aa1.setLowpass (sr, analysisRate * 0.42, 0.5412);
    aa2.setLowpass (sr, analysisRate * 0.42, 1.3066);
    hop = std::max (16, (int) std::lround (analysisRate * 0.004)); // ~4 ms hop
    setRange (minHz, maxHz);
    reset();
}

void PitchDetector::setRange (float lo, float hi)
{
    minHz = std::max (30.0f, lo);
    maxHz = std::max (minHz * 1.5f, hi);
    const int newTauMax = (int) std::ceil (analysisRate / minHz) + 2;
    const int newTauMin = std::max (2, (int) std::floor (analysisRate / maxHz) - 1);
    if (newTauMax == tauMax && newTauMin == tauMin && ! ring.empty())
        return;
    tauMax = newTauMax;
    tauMin = std::min (newTauMin, tauMax - 2);
    window = tauMax;              // integrate over one period of the lowest note
    bufLen = window + tauMax + 2;
    ring.assign ((size_t) bufLen, 0.0f);
    frame.assign ((size_t) bufLen, 0.0f);
    diff.assign ((size_t) tauMax + 2, 0.0f);
    writePos = 0;
}

void PitchDetector::reset()
{
    aa1.reset(); aa2.reset();
    std::fill (ring.begin(), ring.end(), 0.0f);
    writePos = 0; decimCounter = 0; hopCounter = 0;
    frequency = 0.0f; confidence = 0.0f;
}

bool PitchDetector::push (float x)
{
    const float y = aa2.process (aa1.process (x));
    if (++decimCounter < decimation)
        return false;
    decimCounter = 0;

    ring[(size_t) writePos] = y;
    if (++writePos >= bufLen) writePos = 0;

    if (++hopCounter >= hop)
    {
        hopCounter = 0;
        analyse();
        return true;
    }
    return false;
}

void PitchDetector::analyse()
{
    // Unroll ring buffer into linear frame (oldest first)
    for (int i = 0; i < bufLen; ++i)
        frame[(size_t) i] = ring[(size_t) ((writePos + i) % bufLen)];

    // Silence check
    double energy = 0.0;
    for (int i = 0; i < bufLen; ++i) energy += (double) frame[(size_t) i] * frame[(size_t) i];
    if (energy / bufLen < 1.0e-9)
    {
        frequency = 0.0f; confidence = 0.0f;
        return;
    }

    const float* x = frame.data();
    // Difference function (step 2) + cumulative mean normalised difference (step 3)
    diff[0] = 1.0f;
    double running = 0.0;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        float s = 0.0f;
        const float* a = x;
        const float* b = x + tau;
        for (int j = 0; j < window; ++j)
        {
            const float d = a[j] - b[j];
            s += d * d;
        }
        running += s;
        diff[(size_t) tau] = running > 0.0 ? (float) (s * tau / running) : 1.0f;
    }

    // Absolute threshold (step 4)
    int best = -1;
    for (int tau = std::max (2, tauMin); tau < tauMax; ++tau)
    {
        if (diff[(size_t) tau] < threshold)
        {
            while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
            best = tau;
            break;
        }
    }

    if (best < 0)
    {
        // no dip below threshold: take global minimum, report low confidence
        float mn = 1.0e9f; int mi = -1;
        for (int tau = std::max (2, tauMin); tau < tauMax; ++tau)
            if (diff[(size_t) tau] < mn) { mn = diff[(size_t) tau]; mi = tau; }
        frequency = 0.0f;
        confidence = mi > 0 ? std::max (0.0f, 1.0f - mn) * 0.5f : 0.0f;
        return;
    }

    // Parabolic interpolation (step 5)
    float betterTau = (float) best;
    if (best > 1 && best < tauMax)
    {
        const float s0 = diff[(size_t) best - 1], s1 = diff[(size_t) best], s2 = diff[(size_t) best + 1];
        const float denom = 2.0f * (2.0f * s1 - s2 - s0);
        if (std::abs (denom) > 1.0e-9f)
            betterTau = (float) best + (s2 - s0) / denom;
    }

    const float f = (float) (analysisRate / betterTau);
    if (f < minHz * 0.97f || f > maxHz * 1.03f)
    {
        frequency = 0.0f; confidence = 0.0f;
        return;
    }
    frequency = f;
    confidence = std::clamp (1.0f - diff[(size_t) best], 0.0f, 1.0f);
}
