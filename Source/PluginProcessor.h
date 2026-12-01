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
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "NoiseFollow"; }
    bool acceptsMidi() const override { return true; }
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

    static float shapeDistortion (float x, int mode, float drive01);
    static float evalLfoShape (int shape, float phase01, float shVal);
    float getEqMagnitudeDb (double freqHz) const;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Live UI telemetry
    static constexpr int scopeSize = 256;
    static constexpr int gonioSize = 128;
    static constexpr int numSpecBands = 8;
    std::array<std::atomic<float>, scopeSize> envScope {}, noiseScope {}, inScope {};
    std::array<std::atomic<float>, gonioSize> gonioL {}, gonioR {};
    std::array<std::atomic<float>, numSpecBands> specBands {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<int> gonioWrite { 0 };
    std::atomic<float> currentEnv { 0.f };
    std::atomic<float> currentBright { 0.f };
    std::atomic<float> currentCutoff { 8000.f };
    std::atomic<float> stereoCorrelation { 1.f };
    std::atomic<float> detectedPitchHz { 0.f };
    std::atomic<float> currentLfoPhase { 0.f };
    std::atomic<float> currentLfoVal { 0.f };
    std::atomic<float> inMeterLevel { 0.f };
    std::atomic<float> noiseMeterLevel { 0.f };
    std::atomic<int> activeMidiNote { -1 };

private:
    struct SampleData
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
        juce::String name;
        juce::String filePath;
    };

    float nextBuiltInNoise (int type, int ch, float toneNorm);
    float sampleCustom (const SampleData& sd, int ch, double pos) const;
    void updateEqCoefficients (double sr);
    void runPitchDetector();

    juce::AudioFormatManager formatManager;
    mutable juce::SpinLock sampleLock;
    std::shared_ptr<const SampleData> activeSample;
    double samplePlayPosL = 0.0;
    double samplePlayPosR = 0.0;

    juce::Random rng;
    double sampleRate = 44100.0;
    float env = 0.f;
    float brightEnv = 0.f;
    float detHpState = 0.f;
    float detHpPrev = 0.f;
    float detLpState = 0.f;
    float brightLpState = 0.f;

    // 8-Band Spectral Tightness / Vocoder Engine
    static constexpr std::array<float, numSpecBands> bandFreqs { 160.f, 320.f, 640.f, 1250.f, 2500.f, 4800.f, 8500.f, 14000.f };
    std::array<juce::dsp::StateVariableTPTFilter<float>, numSpecBands> detBandFilter;
    std::array<juce::dsp::StateVariableTPTFilter<float>, numSpecBands> nzBandFilter;
    std::array<float, numSpecBands> bandEnv {};

    // LFO state
    double lfoPhaseAcc = 0.0;
    float lfoShHeld = 0.f;

    // MIDI & Audio Pitch Tracking
    int lastMidiNote = 60;
    float midiBendSt = 0.f;
    float smoothedAudioSemitones = 0.f;
    float targetAudioSemitones = 0.f;
    float pitchLpState = 0.f;
    static constexpr int pitchBufSize = 1024;
    std::array<float, pitchBufSize> pitchRing {};
    std::array<float, pitchBufSize> pitchWork {};
    int pitchWriteIdx = 0;
    int pitchHopCount = 0;

    // Pitchable noise phase state
    std::array<double, 2> noisePhase {};
    std::array<float, 2> prevNoise {}, currNoise {};
    std::array<std::array<float, 7>, 2> pink {};
    std::array<float, 2> brown {}, held {}, tiltState {}, airHpState {};
    std::array<int, 2> holdCount {};

    // Distortion
    std::array<float, 2> crushHeld {};
    std::array<int, 2> crushCounter {};
    juce::dsp::StateVariableTPTFilter<float> distToneFilter;

    // Main envelope filter
    juce::dsp::StateVariableTPTFilter<float> mainFilter;

    // 4-Band Parametric EQ
    std::array<juce::dsp::IIR::Filter<float>, 2> eqHp, eqLow, eqMid, eqHigh;
    juce::dsp::IIR::Coefficients<float>::Ptr coeffHp, coeffLow, coeffMid, coeffHigh;
    mutable juce::SpinLock eqLock;

    // Stereo Width Engine
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> haasDelay { 4800 };
    std::array<float, 2> monoLpState {};
    float corrNum = 0.f, corrDenL = 1e-6f, corrDenR = 1e-6f;

    int scopeDecim = 0;
    int gonioDecim = 0;
    float scopeEnvAcc = 0.f;
    float scopeNoiseAcc = 0.f;
    float scopeInAcc = 0.f;
    float meterInSmooth = 0.f;
    float meterNzSmooth = 0.f;
};
