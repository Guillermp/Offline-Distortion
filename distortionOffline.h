#include <vector>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <string>
#include "AudioFile.h"

// Gives the inpulse response of a Low pass filter using the window method using the Hamming window
std::vector<float> designLowpassFIR(int taps, float cutoff); // cutoff is in normalized frequency

// Linear interpolation upsampler
std::vector<float> upsampleLinear(const std::vector<float>& input, int L);

// FIR convolution
static std::vector<float> convolveSame(const std::vector<float>& x, const std::vector<float>& h);

// Downsample by integer factor L (anti-alias FIR then decimate)
std::vector<float> downsample(const std::vector<float>& input, int L);

// Apply the Characteristic curve
std::vector<float> characteristicCurve(const std::vector<float>& input, float inputGainDecibels, int distortionType_);

// Offline distortion processor
std::vector<float> offline_distortion(const std::vector<float> & signal);
