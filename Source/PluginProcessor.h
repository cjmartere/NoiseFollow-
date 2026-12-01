#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

class NoiseFollowProcessor : public juce::AudioProcessor
{
public:
    NoiseFollowProcessor();
    ~NoiseFollowProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NoiseFollow"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override { return getNumFactoryPresets(); }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override { loadFactoryPreset (index); }
    const juce::String getProgramName (int index) override { return getFactoryPresetName (index); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Sample import & waveform preview
    bool loadSampleFromFile (const juce::File& file);
    juce::String getLoadedSampleName() const;
    bool hasLoadedSample() const;
    std::vector<float> getSampleWaveformPreview (int numPoints) const;

    // Presets, A/B compare & Mutate
    static int getNumFactoryPresets();
    static juce::String getFactoryPresetName (int index);
    void loadFactoryPreset (int index);
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);
    void mutateParameters();
    void switchAB();
    void copyAB();
    bool isSlotBActive() const noexcept { return slotBActive; }
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex; }
    juce::String getCurrentPresetDisplayName() const { return currentPresetName; }

    float getEqMagnitudeDb (double freqHz) const;
    static float shapeDistortion (float x, int mode, float drive01) noexcept;
    static float evalLfoShape (int shape, float phase01, float shVal) noexcept;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Live UI telemetry
    static constexpr int scopeSize = 256;
    std::array<std::atomic<float>, scopeSize> envScope {};
    std::array<std::atomic<float>, scopeSize> noiseScope {};
    std::array<std::atomic<float>, scopeSize> inScope {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> currentEnv { 0.f };
    std::atomic<float> currentBright { 0.f };
    std::atomic<float> currentCutoff { 8500.f };
    std::atomic<float> detectedPitchHz { 0.f };
    std::atomic<int> activeMidiNote { -1 };

    // Live 8-band spectrum bars + dual meters + LFO readout
    static constexpr int numSpecBands = 8;
    std::array<std::atomic<float>, numSpecBands> specBands {};
    std::atomic<float> inMeterLevel { 0.f };
    std::atomic<float> noiseMeterLevel { 0.f };
    std::atomic<float> currentLfoVal { 0.f };
    std::atomic<float> currentLfoPhase { 0.f };
    std::atomic<float> samplePlayheadNorm { 0.f };

    // Stereo goniometer & correlation
    static constexpr int gonioSize = 160;
    std::array<std::atomic<float>, gonioSize> gonioL {};
    std::array<std::atomic<float>, gonioSize> gonioR {};
    std::atomic<int> gonioWrite { 0 };
    std::atomic<float> stereoCorrelation { 1.f };

private:
    struct SampleData
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
        juce::String name;
        juce::String filePath;
    };

    float nextNoiseSample (int ch, int type, float color, float pitchRatio,
                           const std::shared_ptr<const SampleData>& sample,
                           float smpStart, float smpEnd, bool smpRev, bool smpPingPong);
    void runPitchDetector();
    void updateEqCoefficients (double sr, float hpFreq,
                               float lowF, float lowG,
                               float midF, float midG, float midQ,
                               float hiF, float hiG);

    juce::AudioFormatManager formatManager;
    mutable juce::SpinLock sampleLock;
    std::shared_ptr<const SampleData> loadedSample;

    // Presets & A/B slots
    int currentPresetIndex = 0;
    juce::String currentPresetName { "Mid+Hi Tight" };
    juce::ValueTree slotA, slotB;
    bool slotBActive = false;

    double currentSampleRate = 44100.0;
    juce::Random rng;
    float env = 0.f, fastEnv = 0.f, slowEnv = 0.f, rmsEnv = 0.f, gateGain = 0.f;
    float highEnv = 0.f, fullEnv = 0.f, smoothBright = 0.f;
    float detHpState = 0.f, detHpPrev = 0.f;
    float detBandLp1 = 0.f, detBandHp1 = 0.f, detBandHpPrev = 0.f;
    float detSubLp1 = 0.f, detSubLp2 = 0.f;
    float highSplitPrev = 0.f, highSplitState = 0.f;

    // 8-band spectral vocoder bank
    static constexpr float specFreqs[numSpecBands] = { 120.f, 280.f, 600.f, 1200.f, 2400.f, 4800.f, 9000.f, 14500.f };
    juce::dsp::StateVariableTPTFilter<float> detBank[numSpecBands];
    juce::dsp::StateVariableTPTFilter<float> noiseBank[2][numSpecBands];
    float bandEnv[numSpecBands] {};

    // LFO state
    double lfoPhase = 0.0;
    float lfoShVal = 0.f;
    float prevLfoWrap = 0.f;

    // Real-time audio pitch detector (YIN)
    static constexpr int pitchBufSize = 2048;
    std::array<float, pitchBufSize> pitchRing {};
    std::array<float, pitchBufSize / 2> yinDiff {};
    int pitchRingWrite = 0, pitchHopCounter = 0;
    float pitchLp1 = 0.f, pitchLp2 = 0.f;
    float audioPitchSemitones = 0.f;
    float smoothPitchSt = 0.f;

    // Noise generator + pitch resampling states
    float pinkB[2][3] {};
    float brown[2] {};
    float vinylLp[2] {};
    float tiltLp[2] {};
    float airHpState[2] {}, airHpPrev[2] {};
    float digiHold[2] {};
    int   digiCount[2] {};
    double samplePos[2] {};
    int    sampleDir[2] { 1, 1 };
    bool   wasGated = true;

    double synthPhase[2] {};
    float synthPrev[2] {};
    float synthCur[2] {};

    // MIDI state
    int currentMidiNote = 60;
    float midiPitchBendSt = 0.f;

    // Main Filter (LP / BP) + Comb Delay + Dual Formant Filters
    juce::dsp::StateVariableTPTFilter<float> svf[2];
    juce::dsp::StateVariableTPTFilter<float> formant1[2];
    juce::dsp::StateVariableTPTFilter<float> formant2[2];
    static constexpr int combMaxDelay = 4096;
    std::array<float, combMaxDelay> combBuf[2] {};
    int combWriteIdx = 0;

    // Distortion tone + 4-band EQ
    juce::dsp::StateVariableTPTFilter<float> distToneFilter[2];
    juce::dsp::IIR::Filter<float> eqHp[2], eqLow[2], eqMid[2], eqHigh[2];
    juce::dsp::IIR::Coefficients<float>::Ptr coeffHp, coeffLow, coeffMid, coeffHigh;
    mutable juce::SpinLock coeffLock;
    float lastHpF = -1.f, lastLowF = -1.f, lastLowG = -999.f;
    float lastMidF = -1.f, lastMidG = -999.f, lastMidQ = -1.f;
    float lastHiF = -1.f, lastHiG = -999.f;

    // Stereo Haas + Mono-Bass + Spread
    static constexpr int haasMaxSamples = 4096;
    std::array<float, haasMaxSamples> haasBuf {};
    int haasWrite = 0;
    juce::dsp::StateVariableTPTFilter<float> sideHp;
    float spreadApState[2] {};
    float corrLL = 0.001f, corrRR = 0.001f, corrLR = 0.001f;

    // Meters & scope
    int scopeDecim = 0, gonioDecim = 0;
    float scopePeakEnv = 0.f, scopePeakNoise = 0.f, scopePeakIn = 0.f;
    float meterIn = 0.f, meterNz = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoiseFollowProcessor)
};
