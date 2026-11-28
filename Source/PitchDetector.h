#pragma once
#include <vector>
#include <cmath>

// Simple biquad (Direct Form I/TDF II) used for anti-aliasing and filters.
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }
    inline float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void setLowpass (double sr, double fc, double q = 0.70710678);
    void setHighpass (double sr, double fc, double q = 0.70710678);
};

// YIN pitch detector working on a decimated signal (~16 kHz) for efficiency.
// Feed samples at host rate with push(); whenever a new analysis frame is
// ready, push() returns true and the result can be read.
class PitchDetector
{
public:
    void prepare (double hostSampleRate);
    void setRange (float minHz, float maxHz);
    void setThreshold (float yinThreshold) { threshold = yinThreshold; }
    void reset();

    // Returns true when a new analysis result is available (once per hop).
    bool push (float sample);

    float getFrequency() const  { return frequency; }   // 0 if unvoiced
    float getConfidence() const { return confidence; }  // 0..1
    double getHopSeconds() const { return (double) hop / analysisRate; }
    double getAnalysisRate() const { return analysisRate; }

private:
    void analyse();

    double hostRate = 48000.0, analysisRate = 16000.0;
    int decimation = 3, decimCounter = 0;
    Biquad aa1, aa2;

    float minHz = 70.0f, maxHz = 1100.0f;
    float threshold = 0.2f;

    int tauMin = 10, tauMax = 230, window = 230, bufLen = 460;
    int hop = 64, hopCounter = 0;

    std::vector<float> ring;       // circular buffer of decimated samples
    int writePos = 0;
    std::vector<float> frame, diff;

    float frequency = 0.0f, confidence = 0.0f;
};
