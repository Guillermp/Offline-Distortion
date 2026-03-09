#include <iostream>
#include <vector>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <string>
#include "AudioFile.h"

// Gives the inpulse response of a Low pass filter using the window method using the Hamming window
std::vector<float> designLowpassFIR(int taps, float cutoff) // cutoff is in normalized frequency
{
    if (taps < 3) taps = 3;
    if ((taps % 2) == 0) taps += 1; // prefer odd taps for symmetric linear-phase
    cutoff = std::clamp(cutoff, 0.0f, 0.5f);

    std::vector<float> h(taps);
    const int M = taps - 1;
    const float mid = 0.5f * float(M);

    for (int n = 0; n < taps; ++n) {
        float x = float(n) - mid;

        // sinc (ideal impulse response for a LPF)
        float s;
        if (std::abs(x) < 1e-12f) {
            s = 2.0f * cutoff;
        } else {
            s = std::sin(2.0f * float(M_PI) * cutoff * x) / (float(M_PI) * x);
        }

        // Hann window
        //float w = 0.5f - 0.5f * std::cos(2.0f * float(M_PI) * float(n) / float(M));
        // Hamming window
        float w = 0.54f - 0.46f * std::cos(2.0f * float(M_PI) * float(n) / float(M));

        h[n] = s * w;
    }

    // normalize DC gain to 1
    float sum = 0.0f;
    for (float v : h) sum += v;
    if (std::abs(sum) > 1e-12f) {
        for (float &v : h) v /= sum;
    }

    return h;
}

// Linear interpolation upsampler
std::vector<float> upsampleLinear(const std::vector<float>& input, int L)
{
    if (input.size() < 2 || L <= 1) return input;

    std::vector<float> output;
    output.reserve((input.size() - 1) * size_t(L) + 1);

    for (size_t n = 0; n + 1 < input.size(); ++n) {
        float x0 = input[n];
        float x1 = input[n + 1];

        for (int k = 0; k < L; ++k) {
            float frac = float(k) / float(L);
            float y = (1.0f - frac) * x0 + frac * x1;  // linear interp
            output.push_back(y);
        }
    }

    output.push_back(input.back());
    return output;
}


// FIR convolution
static std::vector<float> convolveSame(const std::vector<float>& x,
                                      const std::vector<float>& h)
{
    const int taps = int(h.size());
    const int half = taps / 2;

    std::vector<float> y(x.size(), 0.0f);

    for (size_t n = 0; n < x.size(); ++n) {
        float acc = 0.0f;
        for (int k = 0; k < taps; ++k) {
            int xi = int(n) - (k - half);
            if (xi >= 0 && xi < int(x.size())) {
                acc += x[size_t(xi)] * h[size_t(k)];
            }
        }
        y[n] = acc;
    }
    return y;
}


// Downsample by integer factor L (anti-alias FIR then decimate)
std::vector<float> downsample(const std::vector<float>& input, int L)
{
    if (input.size() < 2 || L <= 1) return input;

    const int taps = 63;                    // odd
    const float cutoff = 0.5f / float(L);   // normalized cutoff

    const std::vector<float> h = designLowpassFIR(taps, cutoff);
    const std::vector<float> filtered = convolveSame(input, h);

    const size_t outN = (filtered.size() + size_t(L) - 1) / size_t(L);
    std::vector<float> output;
    output.reserve(outN);

    for (size_t n = 0; n < filtered.size(); n += size_t(L)) {
        output.push_back(filtered[n]);
    }

    return output;
}

std::vector<float> characteristicCurve(const std::vector<float>& input, float inputGainDecibels, int distortionType_){
    std::vector<float> output;
    int numSamples = input.size();

    float inputGain = powf(10.0f, inputGainDecibels / 20.0f);
    output.reserve(numSamples);
    for (int i = 0; i < numSamples; ++i){
        const float in = input[i]*inputGain;
        float out;
        // Hard Clipping
        if(distortionType_ == 0){
            float threshold = 1.0f;
            if(in > threshold){ 
                out = threshold;
            }
            else if (in < -threshold){ 
                out = -threshold;
            }
            else 
                out = in;
        }
        // Soft Clipping based on quadratic function
        else if (distortionType_ == 1){
            float threshold1 = 1.0f / 3.0f;
            float threshold2 = 2.0f/ 3.0f;
            if (in > threshold2){
                out = 1.0f;
            }
            else if (in > threshold1){
                out = (3.0f - (2.0f - 3.0f * in) * (2.0f - 3.0f * in) / 3.0f);
            }
            else if (in < -threshold2){
                out = -1.0f;
            }
            else if (in < -threshold1){
                out = -(3.0f - (2.0f - 3.0f * in) * (2.0f - 3.0f * in) / 3.0f);
            }
            else
                out = 2.0f * in;
        
        }
        // Soft clipping based on exponential function
        else if (distortionType_ == 2){
            if (in > 0)
                out = 1.0f - expf(-in);
            else
                out = -1.0f + expf(in);
        }
        // Full-wave rectifier (abs())
        else if (distortionType_ == 3){
            out = fabsf(in);
        }
        // Half-wave rectifier
        else if (distortionType_ == 4){
            if (in > 0)
                out = in;
            else
                out = 0;
        }
        output.push_back(out);
    }

    return output;


}

std::vector<float> offline_distortion(const std::vector<float> & signal){
    int L = 4;
    std::vector<float> upsampledSignal = upsampleLinear(signal, L);
    upsampledSignal = characteristicCurve(upsampledSignal, 5,3);
    return downsample(upsampledSignal, L);
}

int main() {
    // 1) Load input wav
    AudioFile<float> audio;
    if (!audio.load("demo_guitar.wav")) {
        std::cerr << "Failed to load input.wav\n";
        return 1;
    }

    const int sampleRate   = audio.getSampleRate();
    const int numChannels  = audio.getNumChannels();
    const int numSamples   = audio.getNumSamplesPerChannel();

    std::cout << "Loaded input.wav"
              << " | fs: " << sampleRate
              << " | Channels: " << numChannels
              << " | Samples/ch: " << numSamples
              << "\n";

    // 2) Apply the effect
    // For now I assume that there is only one channel
    std::vector<float> inputSignal = audio.samples[0];
    std::vector<float> outputSignal =  offline_distortion(inputSignal);
    
    audio.samples[0] = std::move(outputSignal);

    // 5) Save output
    // (AudioFile supports WAV/AIFF; this saves WAV.)
    if (!audio.save("output.wav", AudioFileFormat::Wave)) {
        std::cerr << "Failed to save output.wav\n";
        return 1;
        
    }
    std::cout << "Wrote output.wav\n";
    return 0;

}
