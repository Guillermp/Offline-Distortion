#include <iostream>
#include "distortionOffline.cpp"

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
