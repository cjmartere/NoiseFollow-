#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>

class NoiseFollowProcessor : public juce::AudioProcessor
{
public:
    NoiseFollowProcessor();
    void prepareToPlay (double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "NoiseFollow"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool loadSampleFromFile (const juce::File& file);
    juce::String getLoadedSampleName() const;
    bool hasLoadedSample() const;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static constexpr int scopeSize = 256;
    std::array<std::atomic<float>, scopeSize> envScope {}, noiseScope {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> currentEnv { 0.f };
    std::atomic<float> currentCutoff { 6000.f };
    std::atomic<float> currentNoiseOut { 0.f };

private:
    struct SampleData
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
        juce::String name;
        juce::String filePath;
    };

    float nextBuiltInNoise (int type, int ch, float colorNorm);
    float sampleCustom (const SampleData& sd, int ch, double pos) const;

    juce::AudioFormatManager formatManager;
    mutable juce::SpinLock sampleLock;
    std::shared_ptr<const SampleData> activeSample;
    double samplePlayPos = 0.0;

    juce::Random rng;
    double sampleRate = 44100.0;
    float env = 0.f;

    std::array<std::array<float, 7>, 2> pink {};
    std::array<float, 2> brown {}, held {}, tiltState {};
    std::array<int, 2> holdCount {};
    std::array<float, 2> crushHeld {};
    std::array<int, 2> crushCounter {};

    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::StateVariableTPTFilter<float> hpf;

    int scopeDecim = 0;
    float scopeEnvAcc = 0.f;
    float scopeNoiseAcc = 0.f;
};
