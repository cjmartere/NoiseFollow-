#include "PluginProcessor.h"
#include "PluginEditor.h"

using P = juce::AudioParameterFloat;
using R = juce::NormalisableRange<float>;

juce::AudioProcessorValueTreeState::ParameterLayout NoiseFollowProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Global / Noise
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"type", 1}, "Noise Type",
        juce::StringArray { "White", "Pink", "Brown", "Crackle", "Digital", "Vinyl", "Sample" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"source", 1}, "Follow Source",
        juce::StringArray { "Main Input", "Sidechain" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID{"audioPitch", 1}, "Audio Pitch", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID{"solo", 1}, "Solo Noise", false));

    // Pitch now spans -24 to +48 semitones (4 full octaves up)
    p.push_back (std::make_unique<P> (juce::ParameterID{"pitch", 1},    "Pitch",         R (-24.f, 48.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"keytrack", 1}, "Pitch Track",   R (0.f, 100.f, 0.1f), 45.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"color", 1},    "Tone",          R (-100.f, 100.f, 0.1f), 0.f));

    // Hyper-Tight Follower (1 ms min release + Spectral 8-Band Lock + Audio-Rate Glue)
    p.push_back (std::make_unique<P> (juce::ParameterID{"attack", 1},   "Attack",        R (0.0f, 150.f, 0.f, 0.35f), 0.2f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"release", 1},  "Release",       R (1.0f, 800.f, 0.f, 0.35f), 32.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"sens", 1},     "Sensitivity",   R (-24.f, 24.f, 0.1f), 6.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"gate", 1},     "Gate",          R (-80.f, 0.f, 0.1f), -58.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"glue", 1},     "Audio Glue",    R (0.f, 100.f, 0.1f), 35.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"spectral", 1}, "Spectral Lock", R (0.f, 100.f, 0.1f), 30.f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"detMode", 1}, "Detector Band",
        juce::StringArray { "Full", "Mid+Hi", "Highs", "Sub" }, 1));
    p.push_back (std::make_unique<P> (juce::ParameterID{"detHp", 1},    "Detector HP",   R (20.f, 2000.f, 0.f, 0.3f), 80.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"depth", 1},    "Follow",        R (0.f, 100.f, 0.1f), 100.f));

    // Adaptive Filter
    p.push_back (std::make_unique<P> (juce::ParameterID{"cutoff", 1},   "Cutoff",        R (40.f, 20000.f, 0.f, 0.25f), 8500.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"track", 1},    "Filter Follow", R (-100.f, 100.f, 0.1f), 55.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"bright", 1},   "Brightness",    R (0.f, 100.f, 0.1f), 50.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"reso", 1},     "Resonance",     R (0.5f, 8.f, 0.f, 0.5f), 0.9f));

    // LFO Module
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"lfoShape", 1}, "LFO Shape",
        juce::StringArray { "Sine", "Tri", "Saw", "Square", "S&H" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID{"lfoSync", 1}, "LFO Sync", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"lfoDiv", 1}, "LFO Sync Rate",
        juce::StringArray { "1/32", "1/16", "1/16T", "1/8", "1/8T", "1/4", "1/2", "1 Bar", "2 Bar" }, 3));
    p.push_back (std::make_unique<P> (juce::ParameterID{"lfoHz", 1},    "LFO Rate Hz",   R (0.1f, 30.f, 0.f, 0.4f), 4.0f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"lfoPhase", 1}, "LFO Phase",     R (0.f, 360.f, 1.f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"lfoAmp", 1},   "LFO to Amp",    R (0.f, 100.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"lfoFlt", 1},   "LFO to Filter", R (-100.f, 100.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"lfoPitch", 1}, "LFO to Pitch",  R (-12.f, 12.f, 0.1f), 0.f));

    // Distortion
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"distMode", 1}, "Distortion Mode",
        juce::StringArray { "Soft", "Hard", "Fold", "Bit", "Rect" }, 0));
    p.push_back (std::make_unique<P> (juce::ParameterID{"distDrive", 1},"Dist Drive",    R (0.f, 100.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"distTone", 1}, "Dist Tone",     R (200.f, 18000.f, 0.f, 0.3f), 12000.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"distMix", 1},  "Dist Mix",      R (0.f, 100.f, 0.1f), 100.f));

    // 4-Band Parametric EQ
    p.push_back (std::make_unique<P> (juce::ParameterID{"hp", 1},        "HP Freq",       R (20.f, 2000.f, 0.f, 0.3f), 120.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"eqLowFreq", 1}, "Low Freq",      R (40.f, 800.f, 0.f, 0.35f), 200.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"eqLowGain", 1}, "Low Gain",      R (-15.f, 15.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"eqMidFreq", 1}, "Mid Freq",      R (150.f, 8000.f, 0.f, 0.3f), 1400.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"eqMidGain", 1}, "Mid Gain",      R (-15.f, 15.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"eqMidQ", 1},    "Mid Q",         R (0.4f, 8.f, 0.f, 0.5f), 1.2f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"eqHighFreq", 1},"High Freq",     R (1500.f, 18000.f, 0.f, 0.35f), 6500.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"eqHighGain", 1},"High Gain",     R (-15.f, 15.f, 0.1f), 0.f));

    // Stereo Width Engine
    p.push_back (std::make_unique<P> (juce::ParameterID{"width", 1},     "Width",         R (0.f, 200.f, 0.1f), 100.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"haas", 1},      "Haas",          R (0.f, 25.f, 0.05f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"monoBass", 1},  "Mono Below",    R (20.f, 600.f, 0.f, 0.4f), 120.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"spread", 1},    "Spread",        R (0.f, 100.f, 0.1f), 25.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"pan", 1},       "Pan",           R (-100.f, 100.f, 0.1f), 0.f));

    // Output
    p.push_back (std::make_unique<P> (juce::ParameterID{"noise", 1},     "Noise Level",   R (-60.f, 6.f, 0.1f), -12.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"dry", 1},       "Dry Level",     R (-60.f, 6.f, 0.1f), 0.f));

    return { p.begin(), p.end() };
}

NoiseFollowProcessor::NoiseFollowProcessor()
  : AudioProcessor (BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
        .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
    apvts (*this, nullptr, "PARAMS", createLayout())
{
    formatManager.registerBasicFormats();
    for (auto& a : envScope) a = 0.f;
    for (auto& a : noiseScope) a = 0.f;
    for (auto& a : inScope) a = 0.f;
    for (auto& a : gonioL) a = 0.f;
    for (auto& a : gonioR) a = 0.f;
    for (auto& a : specBands) a = 0.f;
    updateEqCoefficients (44100.0);
}

bool NoiseFollowProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == out;
}

void NoiseFollowProcessor::prepareToPlay (double sr, int block)
{
    sampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 2 };
    juce::dsp::ProcessSpec monoSpec { sr, (juce::uint32) block, 1 };

    mainFilter.prepare (spec);
    mainFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

    distToneFilter.prepare (spec);
    distToneFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

    haasDelay.prepare (monoSpec);
    haasDelay.setMaximumDelayInSamples (std::max (128, (int) std::ceil (0.03 * sr)));
    haasDelay.reset();

    for (int b = 0; b < numSpecBands; ++b)
    {
        const float f = std::min (bandFreqs[(size_t) b], (float) (sr * 0.44));
        detBandFilter[(size_t) b].prepare (monoSpec);
        detBandFilter[(size_t) b].setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        detBandFilter[(size_t) b].setCutoffFrequency (f);
        detBandFilter[(size_t) b].setResonance (2.0f);

        nzBandFilter[(size_t) b].prepare (spec);
        nzBandFilter[(size_t) b].setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        nzBandFilter[(size_t) b].setCutoffFrequency (f);
        nzBandFilter[(size_t) b].setResonance (2.0f);
        bandEnv[(size_t) b] = 0.f;
    }

    for (int c = 0; c < 2; ++c)
    {
        eqHp[(size_t) c].prepare (monoSpec);
        eqLow[(size_t) c].prepare (monoSpec);
        eqMid[(size_t) c].prepare (monoSpec);
        eqHigh[(size_t) c].prepare (monoSpec);
    }

    updateEqCoefficients (sr);

    env = 0.f;
    brightEnv = 0.f;
    detHpState = 0.f;
    detHpPrev = 0.f;
    detLpState = 0.f;
    brightLpState = 0.f;
    pitchLpState = 0.f;
    pitchRing = {};
    pitchWriteIdx = 0;
    pitchHopCount = 0;
    smoothedAudioSemitones = 0.f;
    targetAudioSemitones = 0.f;
    tiltState = {};
    airHpState = {};
    crushHeld = {};
    crushCounter = {};
    monoLpState = {};
    noisePhase = {};
    prevNoise = {};
    currNoise = {};
    corrNum = 0.f;
    corrDenL = 1e-6f;
    corrDenR = 1e-6f;
    meterInSmooth = 0.f;
    meterNzSmooth = 0.f;
}

float NoiseFollowProcessor::evalLfoShape (int shape, float phase01, float shVal)
{
    const float p = phase01 - std::floor (phase01);
    switch (shape)
    {
        case 1: return 1.f - 4.f * std::abs (p - 0.5f);                     // Tri
        case 2: return 1.f - 2.f * p;                                       // Saw down
        case 3: return p < 0.5f ? 1.f : -1.f;                               // Square
        case 4: return shVal;                                               // S&H
        default: return std::sin (p * juce::MathConstants<float>::twoPi);   // Sine
    }
}

void NoiseFollowProcessor::runPitchDetector()
{
    for (int i = 0; i < pitchBufSize; ++i)
        pitchWork[(size_t) i] = pitchRing[(size_t) ((pitchWriteIdx + i) % pitchBufSize)];

    float energy = 0.f;
    for (int i = 0; i < pitchBufSize; ++i)
        energy += pitchWork[(size_t) i] * pitchWork[(size_t) i];
    if (energy / (float) pitchBufSize < 1e-5f)
    {
        detectedPitchHz = 0.f;
        return;
    }

    const int halfN = pitchBufSize / 2;
    const int minLag = std::max (8, (int) (sampleRate / 650.0));
    const int maxLag = std::min (halfN - 2, (int) (sampleRate / 32.0));
    if (maxLag <= minLag + 2) return;

    float runningSum = 0.f;
    int bestLag = -1;
    float bestCmnd = 1.f;
    std::array<float, pitchBufSize / 2> cmnd {};
    cmnd[0] = 1.f;

    for (int tau = 1; tau <= maxLag; ++tau)
    {
        float diff = 0.f;
        for (int j = 0; j < halfN; j += 2)
        {
            const float d = pitchWork[(size_t) j] - pitchWork[(size_t) (j + tau)];
            diff += d * d;
        }
        runningSum += diff;
        cmnd[(size_t) tau] = (runningSum > 1e-9f) ? (diff * (float) tau / runningSum) : 1.f;
    }

    for (int tau = minLag; tau < maxLag; ++tau)
    {
        if (cmnd[(size_t) tau] < 0.22f)
        {
            while (tau + 1 < maxLag && cmnd[(size_t) (tau + 1)] < cmnd[(size_t) tau]) ++tau;
            bestLag = tau;
            bestCmnd = cmnd[(size_t) tau];
            break;
        }
        if (cmnd[(size_t) tau] < bestCmnd)
        {
            bestCmnd = cmnd[(size_t) tau];
            bestLag = tau;
        }
    }

    if (bestLag > minLag && bestLag < maxLag - 1 && bestCmnd < 0.38f)
    {
        const float cmndPrev = cmnd[(size_t) (bestLag - 1)];
        const float cmndBest = cmnd[(size_t) bestLag];
        const float cmndNext = cmnd[(size_t) (bestLag + 1)];
        const float denom = 2.f * (cmndPrev - 2.f * cmndBest + cmndNext);
        const float shift = (std::abs (denom) > 1e-6f) ? juce::jlimit (-0.5f, 0.5f, (cmndPrev - cmndNext) / denom) : 0.f;
        const float hz = (float) (sampleRate / (double) ((float) bestLag + shift));

        if (hz >= 30.f && hz <= 680.f)
        {
            detectedPitchHz = hz;
            targetAudioSemitones = juce::jlimit (-24.f, 36.f, 12.f * std::log2 (hz / 87.307f));
        }
    }
}

void NoiseFollowProcessor::updateEqCoefficients (double sr)
{
    if (sr <= 0.0) sr = 44100.0;
    const float hpF   = juce::jlimit (20.f, (float) (sr * 0.45), apvts.getRawParameterValue ("hp")->load());
    const float lowF  = juce::jlimit (30.f, (float) (sr * 0.45), apvts.getRawParameterValue ("eqLowFreq")->load());
    const float lowG  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("eqLowGain")->load());
    const float midF  = juce::jlimit (60.f, (float) (sr * 0.45), apvts.getRawParameterValue ("eqMidFreq")->load());
    const float midG  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("eqMidGain")->load());
    const float midQ  = juce::jlimit (0.3f, 10.f, apvts.getRawParameterValue ("eqMidQ")->load());
    const float highF = juce::jlimit (500.f, (float) (sr * 0.45), apvts.getRawParameterValue ("eqHighFreq")->load());
    const float highG = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("eqHighGain")->load());

    auto cHp   = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, hpF, 0.7071f);
    auto cLow  = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, lowF, 0.7071f, lowG);
    auto cMid  = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, midF, midQ, midG);
    auto cHigh = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, highF, 0.7071f, highG);

    {
        const juce::SpinLock::ScopedLockType lk (eqLock);
        coeffHp = cHp; coeffLow = cLow; coeffMid = cMid; coeffHigh = cHigh;
    }

    for (int c = 0; c < 2; ++c)
    {
        eqHp[(size_t) c].coefficients   = cHp;
        eqLow[(size_t) c].coefficients  = cLow;
        eqMid[(size_t) c].coefficients  = cMid;
        eqHigh[(size_t) c].coefficients = cHigh;
    }
}

float NoiseFollowProcessor::getEqMagnitudeDb (double freqHz) const
{
    juce::dsp::IIR::Coefficients<float>::Ptr cHp, cLow, cMid, cHigh;
    {
        const juce::SpinLock::ScopedLockType lk (eqLock);
        cHp = coeffHp; cLow = coeffLow; cMid = coeffMid; cHigh = coeffHigh;
    }
    const double sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    double mag = 1.0;
    if (cHp)   mag *= cHp->getMagnitudeForFrequency (freqHz, sr);
    if (cLow)  mag *= cLow->getMagnitudeForFrequency (freqHz, sr);
    if (cMid)  mag *= cMid->getMagnitudeForFrequency (freqHz, sr);
    if (cHigh) mag *= cHigh->getMagnitudeForFrequency (freqHz, sr);
    return (float) juce::Decibels::gainToDecibels (std::max (mag, 1e-4));
}

float NoiseFollowProcessor::shapeDistortion (float x, int mode, float drive01)
{
    if (drive01 <= 0.001f) return x;
    const float g = 1.f + drive01 * 11.f;
    switch (mode)
    {
        case 1: return juce::jlimit (-1.f, 1.f, x * g) * (1.f / (1.f + drive01 * 0.25f));
        case 2: return std::sin (x * g * 1.45f);
        case 3: {
            const float steps = std::pow (2.f, juce::jmap (drive01, 0.f, 1.f, 12.f, 2.5f));
            return juce::jlimit (-1.f, 1.f, std::round (x * (1.f + drive01 * 2.f) * steps) / steps);
        }
        case 4: {
            const float d = std::tanh (x * g);
            return juce::jmap (drive01, 0.f, 1.f, d, (std::abs (d) * 1.6f - 0.55f));
        }
        default: return std::tanh (x * g) / std::tanh (g);
    }
}

bool NoiseFollowProcessor::loadSampleFromFile (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0) return false;

    const auto maxSamples = (juce::int64) std::min<double> ((double) reader->lengthInSamples, reader->sampleRate * 60.0);
    const int numSamples = (int) maxSamples;
    const int srcCh = (int) reader->numChannels;

    juce::AudioBuffer<float> temp (srcCh, numSamples);
    reader->read (&temp, 0, numSamples, 0, true, true);

    auto data = std::make_shared<SampleData>();
    data->buffer.setSize (2, numSamples);
    data->sampleRate = reader->sampleRate;
    data->name = file.getFileNameWithoutExtension();
    data->filePath = file.getFullPathName();

    float peak = 0.f;
    for (int c = 0; c < 2; ++c)
    {
        const int sc = juce::jmin (c, srcCh - 1);
        data->buffer.copyFrom (c, 0, temp, sc, 0, numSamples);
        peak = std::max (peak, data->buffer.getMagnitude (c, 0, numSamples));
    }
    if (peak > 0.0001f) data->buffer.applyGain (0.85f / peak);

    const int xfade = std::min (256, numSamples / 8);
    if (xfade > 8)
    {
        for (int c = 0; c < 2; ++c)
        {
            auto* d = data->buffer.getWritePointer (c);
            for (int i = 0; i < xfade; ++i)
            {
                const float t = (float) i / (float) xfade;
                d[i] = d[i] * t + d[numSamples - xfade + i] * (1.f - t);
            }
        }
        data->buffer.setSize (2, numSamples - xfade, true, false, true);
    }

    {
        const juce::SpinLock::ScopedLockType lock (sampleLock);
        activeSample = std::move (data);
        samplePlayPosL = 0.0;
        samplePlayPosR = 0.0;
    }

    if (auto* typeParam = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("type")))
    {
        typeParam->beginChangeGesture();
        *typeParam = 6;
        typeParam->endChangeGesture();
    }

    apvts.state.setProperty ("samplePath", file.getFullPathName(), nullptr);
    return true;
}

juce::String NoiseFollowProcessor::getLoadedSampleName() const
{
    const juce::SpinLock::ScopedLockType lock (sampleLock);
    return activeSample ? activeSample->name : juce::String();
}

bool NoiseFollowProcessor::hasLoadedSample() const
{
    const juce::SpinLock::ScopedLockType lock (sampleLock);
    return activeSample != nullptr;
}

float NoiseFollowProcessor::sampleCustom (const SampleData& sd, int ch, double pos) const
{
    const int len = sd.buffer.getNumSamples();
    if (len <= 1) return 0.f;
    int i0 = (int) pos;
    if (i0 < 0) i0 = 0;
    i0 %= len;
    const int i1 = (i0 + 1) % len;
    const float frac = (float) (pos - std::floor (pos));
    const auto* d = sd.buffer.getReadPointer (ch);
    return d[i0] + frac * (d[i1] - d[i0]);
}

float NoiseFollowProcessor::nextBuiltInNoise (int type, int ch, float toneNorm)
{
    const float w = rng.nextFloat() * 2.f - 1.f;
    float out = 0.f;

    switch (type)
    {
        case 1: {
            auto& b = pink[(size_t) ch];
            b[0] = 0.99886f*b[0] + w*0.0555179f; b[1] = 0.99332f*b[1] + w*0.0750759f;
            b[2] = 0.96900f*b[2] + w*0.1538520f; b[3] = 0.86650f*b[3] + w*0.3104856f;
            b[4] = 0.55000f*b[4] + w*0.5329522f; b[5] = -0.7616f*b[5] - w*0.0168980f;
            out = (b[0]+b[1]+b[2]+b[3]+b[4]+b[5]+b[6] + w*0.5362f) * 0.2f;
            b[6] = w*0.115926f;
            break;
        }
        case 2: {
            auto& b = brown[(size_t) ch];
            const float leak = juce::jmap (toneNorm, -1.f, 1.f, 0.008f, 0.06f);
            b = (b + leak * w) / (1.f + leak);
            out = b * 3.5f;
            break;
        }
        case 3: {
            const float prob = juce::jmap (toneNorm, -1.f, 1.f, 0.0005f, 0.008f);
            out = rng.nextFloat() < prob ? w * 3.2f : w * 0.03f;
            break;
        }
        case 4: {
            if (--holdCount[(size_t) ch] <= 0)
            {
                held[(size_t) ch] = std::round (w * 5.f) / 5.f;
                const int minHold = (int) juce::jmap (toneNorm, -1.f, 1.f, 22.f, 2.f);
                holdCount[(size_t) ch] = std::max (1, minHold + rng.nextInt (std::max (2, minHold)));
            }
            out = held[(size_t) ch] * 0.8f;
            break;
        }
        case 5: {
            auto& b = pink[(size_t) ch];
            b[0] = 0.97f * b[0] + 0.03f * w;
            const float popProb = juce::jmap (toneNorm, -1.f, 1.f, 0.00015f, 0.0018f);
            out = b[0] * 2.f + (rng.nextFloat() < popProb ? w * 2.2f : 0.f);
            break;
        }
        default: out = w * 0.55f; break;
    }

    if (std::abs (toneNorm) > 0.01f)
    {
        auto& st = tiltState[(size_t) ch];
        st = st + 0.15f * (out - st);
        out = (toneNorm < 0.f) ? juce::jmap (-toneNorm, 0.f, 1.f, out, st * 1.4f)
                               : juce::jmap (toneNorm, 0.f, 1.f, out, (out - st) * 1.5f);
    }
    return out;
}

void NoiseFollowProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
        {
            lastMidiNote = msg.getNoteNumber();
            activeMidiNote = lastMidiNote;
        }
        else if (msg.isPitchWheel())
        {
            midiBendSt = ((float) msg.getPitchWheelValue() - 8192.f) / 8192.f * 12.f;
        }
    }

    updateEqCoefficients (sampleRate);

    auto main = getBusBuffer (buffer, true, 0);
    auto out  = getBusBuffer (buffer, false, 0);
    const int n = buffer.getNumSamples();
    const int nch = out.getNumChannels();

    const bool useSC = apvts.getRawParameterValue ("source")->load() > 0.5f
                       && getBusCount (true) > 1
                       && getBus (true, 1)->isEnabled()
                       && getBusBuffer (buffer, true, 1).getNumChannels() > 0;
    auto sc = useSC ? getBusBuffer (buffer, true, 1) : main;

    const int type         = (int) apvts.getRawParameterValue ("type")->load();
    const bool useAudPitch = apvts.getRawParameterValue ("audioPitch")->load() > 0.5f;
    const bool soloNoise   = apvts.getRawParameterValue ("solo")->load() > 0.5f;
    const float pitchSt    = apvts.getRawParameterValue ("pitch")->load();
    const float pitchTrk   = apvts.getRawParameterValue ("keytrack")->load() * 0.01f;
    const float toneNorm   = apvts.getRawParameterValue ("color")->load() * 0.01f;

    const float atkMs = apvts.getRawParameterValue ("attack")->load();
    const float relMs = apvts.getRawParameterValue ("release")->load();
    const float atk   = atkMs <= 0.02f ? 0.f : std::exp (-1.f / (0.001f * atkMs * (float) sampleRate));
    const float rel   = std::exp (-1.f / (0.001f * relMs * (float) sampleRate));
    const float gateSnapRel = std::exp (-1.f / (0.004f * (float) sampleRate));
    const float sens  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("sens")->load());
    const float gate  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gate")->load());
    const float glue  = apvts.getRawParameterValue ("glue")->load() * 0.01f;
    const float specAmt = apvts.getRawParameterValue ("spectral")->load() * 0.01f;
    const int detMode = (int) apvts.getRawParameterValue ("detMode")->load();
    const float detHp = apvts.getRawParameterValue ("detHp")->load();
    const float foll  = apvts.getRawParameterValue ("depth")->load() * 0.01f;

    const float cut    = apvts.getRawParameterValue ("cutoff")->load();
    const float trk    = apvts.getRawParameterValue ("track")->load() * 0.01f;
    const float bright = apvts.getRawParameterValue ("bright")->load() * 0.01f;
    mainFilter.setResonance (apvts.getRawParameterValue ("reso")->load());

    // LFO params + host BPM sync
    const int lfoShape    = (int) apvts.getRawParameterValue ("lfoShape")->load();
    const bool lfoSync    = apvts.getRawParameterValue ("lfoSync")->load() > 0.5f;
    const int lfoDivIdx   = (int) apvts.getRawParameterValue ("lfoDiv")->load();
    const float lfoHzFree = apvts.getRawParameterValue ("lfoHz")->load();
    const float lfoPhaseOff = apvts.getRawParameterValue ("lfoPhase")->load() / 360.f;
    const float lfoAmp    = apvts.getRawParameterValue ("lfoAmp")->load() * 0.01f;
    const float lfoFlt    = apvts.getRawParameterValue ("lfoFlt")->load() * 0.01f;
    const float lfoPitch  = apvts.getRawParameterValue ("lfoPitch")->load();

    double bpm = 128.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                if (*b > 20.0 && *b < 400.0) bpm = *b;

    static constexpr double divBeats[9] = { 0.125, 0.25, 1.0 / 6.0, 0.5, 1.0 / 3.0, 1.0, 2.0, 4.0, 8.0 };
    const double lfoFreqHz = lfoSync
        ? (bpm / 60.0) / divBeats[juce::jlimit (0, 8, lfoDivIdx)]
        : (double) lfoHzFree;
    const double lfoInc = lfoFreqHz / std::max (1.0, sampleRate);

    const int distMode  = (int) apvts.getRawParameterValue ("distMode")->load();
    const float distDrv = apvts.getRawParameterValue ("distDrive")->load() * 0.01f;
    const float distMix = apvts.getRawParameterValue ("distMix")->load() * 0.01f;
    distToneFilter.setCutoffFrequency (apvts.getRawParameterValue ("distTone")->load());

    const float width   = apvts.getRawParameterValue ("width")->load() * 0.01f;
    const float haasMs  = apvts.getRawParameterValue ("haas")->load();
    const float monoHz  = apvts.getRawParameterValue ("monoBass")->load();
    const float spread  = apvts.getRawParameterValue ("spread")->load() * 0.01f;
    const float pan     = apvts.getRawParameterValue ("pan")->load() * 0.01f;

    const float nGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("noise")->load(), -59.9f);
    const float dGain = soloNoise ? 0.f : juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("dry")->load(), -59.9f);

    std::shared_ptr<const SampleData> localSample;
    if (type == 6)
    {
        const juce::SpinLock::ScopedTryLockType tryLock (sampleLock);
        if (tryLock.isLocked()) localSample = activeSample;
    }

    const double srScale = localSample ? (localSample->sampleRate / sampleRate) : 1.0;
    const int bitSrHold = 1 + (int) (distDrv * distDrv * 24.f);
    const float haasSamples = (float) (haasMs * 0.001 * sampleRate);
    const float monoAlpha = 1.f - std::exp (-2.f * juce::MathConstants<float>::pi * monoHz / (float) sampleRate);
    const float effHpHz = (detMode == 2) ? std::max (detHp, 1400.f)
                        : (detMode == 1) ? std::max (detHp, 180.f)
                        : (detMode == 0) ? detHp : 20.f;
    const float detHpAlpha = std::exp (-2.f * juce::MathConstants<float>::pi * effHpHz / (float) sampleRate);
    const float detSubLpAlpha = 1.f - std::exp (-2.f * juce::MathConstants<float>::pi * 160.f / (float) sampleRate);
    const float brightAlpha = 1.f - std::exp (-2.f * juce::MathConstants<float>::pi * 900.f / (float) sampleRate);
    const float pitchLpAlpha = 1.f - std::exp (-2.f * juce::MathConstants<float>::pi * 550.f / (float) sampleRate);
    const float pitchSlew = 1.f - std::exp (-1.f / (0.0045f * (float) sampleRate));
    const float brightRel = std::exp (-1.f / (0.018f * (float) sampleRate));
    const float bandRel   = std::exp (-1.f / (0.012f * (float) sampleRate));
    const float bandAtk   = std::exp (-1.f / (0.0003f * (float) sampleRate));

    const float panAngle = (pan + 1.f) * 0.25f * juce::MathConstants<float>::pi;
    const float panL = std::cos (panAngle) * 1.41421356f;
    const float panR = std::sin (panAngle) * 1.41421356f;

    float lastModCut = cut;
    float lastLfoVal = 0.f;
    float blockInPeak = 0.f, blockNzPeak = 0.f;
    const float midiDeltaSt = ((float) (lastMidiNote - 60)) + midiBendSt;

    for (int i = 0; i < n; ++i)
    {
        // Advance LFO
        lfoPhaseAcc += lfoInc;
        if (lfoPhaseAcc >= 1.0)
        {
            lfoPhaseAcc -= 1.0;
            lfoShHeld = rng.nextFloat() * 2.f - 1.f;
        }
        const float lfoP = (float) lfoPhaseAcc + lfoPhaseOff;
        const float lfoVal = evalLfoShape (lfoShape, lfoP, lfoShHeld); // -1..+1
        const float lfoUni = 0.5f * (lfoVal + 1.f);                    // 0..1
        lastLfoVal = lfoVal;

        // Mono detector sample
        float rawMono = 0.f;
        const int scCh = sc.getNumChannels();
        for (int c = 0; c < scCh; ++c) rawMono += sc.getSample (c, i);
        if (scCh > 1) rawMono *= 0.5f;
        blockInPeak = std::max (blockInPeak, std::abs (rawMono));

        // Audio Pitch Detector
        pitchLpState += pitchLpAlpha * (rawMono - pitchLpState);
        pitchRing[(size_t) pitchWriteIdx] = pitchLpState;
        pitchWriteIdx = (pitchWriteIdx + 1) % pitchBufSize;
        if (++pitchHopCount >= 256)
        {
            pitchHopCount = 0;
            runPitchDetector();
        }
        smoothedAudioSemitones += pitchSlew * (targetAudioSemitones - smoothedAudioSemitones);

        // Detector Band Filter (Full / Mid+Hi / Highs / Sub)
        float detSig = rawMono;
        if (detMode == 3) // Sub only (< 160 Hz)
        {
            detLpState += detSubLpAlpha * (rawMono - detLpState);
            detSig = detLpState;
            detHpPrev = rawMono;
            detHpState = rawMono;
        }
        else if (effHpHz > 21.f)
        {
            detHpState = detHpAlpha * (detHpState + rawMono - detHpPrev);
            detHpPrev = rawMono;
            detSig = detHpState;
        }
        else
        {
            detHpPrev = rawMono;
            detHpState = rawMono;
        }

        // Brightness tracker
        brightLpState += brightAlpha * (rawMono - brightLpState);
        const float hiBand = std::abs (rawMono - brightLpState) * sens * 2.3f;
        brightEnv = (hiBand > brightEnv ? 0.25f : brightRel) * (brightEnv - hiBand) + hiBand;
        const float bNorm = juce::jlimit (0.f, 1.2f, brightEnv);

        // 8-Band Spectral Detector (always feeds visual spectrum bars; drives spectral noise lock when specAmt > 0)
        for (int b = 0; b < numSpecBands; ++b)
        {
            const float bs = std::abs (detBandFilter[(size_t) b].processSample (0, detSig)) * sens * 2.8f;
            auto& be = bandEnv[(size_t) b];
            be = (bs > be ? bandAtk : bandRel) * (be - bs) + bs;
        }

        // Ultra-tight Envelope Follower with fast Gate Snap
        float inMag = std::abs (detSig) * sens;
        const bool gatedOut = (inMag < gate);
        if (gatedOut) inMag = 0.f;
        const float useRel = gatedOut ? std::min (rel, gateSnapRel) : rel;
        env = (inMag > env ? atk : useRel) * (env - inMag) + inMag;
        const float e = juce::jlimit (0.f, 1.5f, env);

        // Audio-rate glue + Brightness + LFO amp modulation
        const float instWave = gatedOut ? 0.f : juce::jlimit (0.f, 2.f, std::abs (detSig * sens));
        const float tightEnv = juce::jlimit (0.f, 1.8f, e * (1.f - glue) + (0.72f * instWave + 0.28f * e) * glue);
        const float brightBoost = 1.f + bright * 0.7f * (bNorm - 0.35f);
        const float lfoAmpGain = (1.f - lfoAmp) + lfoAmp * lfoUni;
        const float amp = ((1.f - foll) + foll * tightEnv) * juce::jlimit (0.2f, 2.2f, brightBoost) * lfoAmpGain;

        // Active Pitch (-24 .. +48 st + Audio/MIDI Pitch Track + LFO Pitch)
        const float activePitchDelta = useAudPitch ? smoothedAudioSemitones : midiDeltaSt;
        const float totalPitchSt = juce::jlimit (-36.f, 60.f, pitchSt + activePitchDelta * pitchTrk + lfoVal * lfoPitch);
        const double pitchRatioL = std::pow (2.0, (double) totalPitchSt / 12.0);
        const double pitchRatioR = pitchRatioL * (1.0 + (double) spread * 0.045);

        // Adaptive Filter Cutoff (Envelope + Brightness + Pitch + LFO)
        if ((i & 7) == 0)
        {
            const float pitchFltMult = std::pow (2.f, (activePitchDelta * pitchTrk * 0.55f) / 12.f);
            const float envOct = trk * 5.0f * (e - 0.35f) + bright * 3.8f * (bNorm - 0.25f) + lfoFlt * 3.5f * lfoVal;
            lastModCut = juce::jlimit (30.f, 20000.f, cut * pitchFltMult * std::pow (2.f, envOct));
            mainFilter.setCutoffFrequency (lastModCut);
        }

        // Pitchable Noise / Sample Generator (allows up to +48 st / 16x speed!)
        float nzL = 0.f, nzR = 0.f;
        if (type == 6 && localSample != nullptr && localSample->buffer.getNumSamples() > 1)
        {
            nzL = sampleCustom (*localSample, 0, samplePlayPosL);
            nzR = sampleCustom (*localSample, 1, samplePlayPosR);
            const double len = (double) localSample->buffer.getNumSamples();
            samplePlayPosL += srScale * pitchRatioL;
            samplePlayPosR += srScale * pitchRatioR;
            if (samplePlayPosL >= len) samplePlayPosL = std::fmod (samplePlayPosL, len);
            if (samplePlayPosR >= len) samplePlayPosR = std::fmod (samplePlayPosR, len);
        }
        else
        {
            const int fallbackType = (type == 6) ? 0 : type;
            const double rateL = juce::jlimit (0.06, 16.0, pitchRatioL);
            const double rateR = juce::jlimit (0.06, 16.0, pitchRatioR);

            auto stepCh = [&] (int ch, double rate) -> float
            {
                auto& ph = noisePhase[(size_t) ch];
                ph += rate;
                while (ph >= 1.0)
                {
                    ph -= 1.0;
                    prevNoise[(size_t) ch] = currNoise[(size_t) ch];
                    currNoise[(size_t) ch] = nextBuiltInNoise (fallbackType, ch, toneNorm);
                }
                return prevNoise[(size_t) ch] + (float) ph * (currNoise[(size_t) ch] - prevNoise[(size_t) ch]);
            };

            float rawL = stepCh (0, rateL);
            float rawR = stepCh (1, rateR);

            // High-pitch crystalline air shift above +12 st so +24/+36/+48 st sounds noticeably higher & icier
            if (totalPitchSt > 12.f)
            {
                const float hiAmt = juce::jlimit (0.f, 1.f, (totalPitchSt - 12.f) / 36.f);
                const float hpA = juce::jmap (hiAmt, 0.f, 1.f, 0.25f, 0.65f);
                airHpState[0] += hpA * (rawL - airHpState[0]);
                airHpState[1] += hpA * (rawR - airHpState[1]);
                rawL = juce::jmap (hiAmt, 0.f, 1.f, rawL, (rawL - airHpState[0]) * 1.9f);
                rawR = juce::jmap (hiAmt, 0.f, 1.f, rawR, (rawR - airHpState[1]) * 1.9f);
            }

            nzL = rawL;
            nzR = juce::jmap (spread, 0.f, 1.f, rawL, rawR);
        }

        // 8-Band Spectral Noise Vocoder Lock (rides exact bass formants!)
        if (specAmt > 0.01f)
        {
            float vocL = 0.f, vocR = 0.f;
            for (int b = 0; b < numSpecBands; ++b)
            {
                const float gBand = juce::jlimit (0.f, 2.5f, bandEnv[(size_t) b]);
                vocL += nzBandFilter[(size_t) b].processSample (0, nzL) * gBand;
                vocR += nzBandFilter[(size_t) b].processSample (1, nzR) * gBand;
            }
            nzL = nzL * (1.f - specAmt) + vocL * 1.35f * specAmt;
            nzR = nzR * (1.f - specAmt) + vocR * 1.35f * specAmt;
        }

        // Audio-rate ring-mod fusion when Glue is pushed
        if (glue > 0.12f)
        {
            const float rmMix = (glue - 0.12f) * 0.55f;
            const float carrier = juce::jlimit (-1.6f, 1.6f, detSig * sens * 1.5f);
            nzL = nzL * (1.f - rmMix) + (nzL * carrier) * rmMix;
            nzR = nzR * (1.f - rmMix) + (nzR * carrier) * rmMix;
        }

        // Filter + Distortion + 4-Band Parametric EQ
        float procCh[2] = { nzL, nzR };
        for (int c = 0; c < 2; ++c)
        {
            float s = mainFilter.processSample (c, procCh[c]);

            if (distDrv > 0.005f && distMix > 0.005f)
            {
                float d = s;
                if (distMode == 3)
                {
                    if (++crushCounter[(size_t) c] >= bitSrHold)
                    {
                        crushCounter[(size_t) c] = 0;
                        crushHeld[(size_t) c] = shapeDistortion (d, 3, distDrv);
                    }
                    d = crushHeld[(size_t) c];
                }
                else
                {
                    d = shapeDistortion (d, distMode, distDrv);
                }
                d = distToneFilter.processSample (c, d);
                s = s * (1.f - distMix) + d * distMix;
            }

            s = eqHp[(size_t) c].processSample (s);
            s = eqLow[(size_t) c].processSample (s);
            s = eqMid[(size_t) c].processSample (s);
            s = eqHigh[(size_t) c].processSample (s);
            procCh[c] = s;
        }

        // Stereo Width Engine
        float stL = procCh[0];
        float stR = procCh[1];

        haasDelay.pushSample (0, stR);
        stR = (haasMs > 0.05f) ? haasDelay.popSample (0, haasSamples) : haasDelay.popSample (0, 0.f);

        const float mid  = 0.5f * (stL + stR);
        const float side = 0.5f * (stL - stR) * width;
        stL = mid + side;
        stR = mid - side;

        if (monoHz > 21.f)
        {
            monoLpState[0] += monoAlpha * (stL - monoLpState[0]);
            monoLpState[1] += monoAlpha * (stR - monoLpState[1]);
            const float lowMono = 0.5f * (monoLpState[0] + monoLpState[1]);
            stL = lowMono + (stL - monoLpState[0]);
            stR = lowMono + (stR - monoLpState[1]);
        }

        stL *= panL * amp * nGain;
        stR *= panR * amp * nGain;

        const float noiseMag = std::max (std::abs (stL), std::abs (stR));
        blockNzPeak = std::max (blockNzPeak, noiseMag);

        if (nch >= 2)
        {
            out.setSample (0, i, main.getSample (0, i) * dGain + stL);
            out.setSample (1, i, main.getSample (juce::jmin (1, main.getNumChannels() - 1), i) * dGain + stR);
        }
        else if (nch == 1)
        {
            out.setSample (0, i, main.getSample (0, i) * dGain + 0.5f * (stL + stR));
        }

        // Telemetry
        scopeEnvAcc = std::max (scopeEnvAcc, e);
        scopeNoiseAcc = std::max (scopeNoiseAcc, noiseMag);
        if (std::abs (rawMono) > std::abs (scopeInAcc)) scopeInAcc = rawMono;

        corrNum  = 0.999f * corrNum  + 0.001f * (stL * stR);
        corrDenL = 0.999f * corrDenL + 0.001f * (stL * stL);
        corrDenR = 0.999f * corrDenR + 0.001f * (stR * stR);

        if (++gonioDecim >= 32)
        {
            const int gw = gonioWrite.load();
            gonioL[(size_t) gw] = juce::jlimit (-1.f, 1.f, stL * 2.5f);
            gonioR[(size_t) gw] = juce::jlimit (-1.f, 1.f, stR * 2.5f);
            gonioWrite = (gw + 1) % gonioSize;
            gonioDecim = 0;
        }

        if (++scopeDecim >= 256)
        {
            const int w = scopeWrite.load();
            envScope[(size_t) w] = scopeEnvAcc;
            noiseScope[(size_t) w] = scopeNoiseAcc;
            inScope[(size_t) w] = juce::jlimit (-1.f, 1.f, scopeInAcc);
            scopeWrite = (w + 1) % scopeSize;
            scopeDecim = 0;
            scopeEnvAcc = 0.f;
            scopeNoiseAcc = 0.f;
            scopeInAcc = 0.f;
        }
    }

    for (int b = 0; b < numSpecBands; ++b)
        specBands[(size_t) b] = juce::jlimit (0.f, 1.f, bandEnv[(size_t) b]);

    meterInSmooth = blockInPeak > meterInSmooth ? blockInPeak : meterInSmooth * 0.85f;
    meterNzSmooth = blockNzPeak > meterNzSmooth ? blockNzPeak : meterNzSmooth * 0.85f;
    inMeterLevel    = juce::jlimit (0.f, 1.f, meterInSmooth);
    noiseMeterLevel = juce::jlimit (0.f, 1.f, meterNzSmooth * 1.8f);

    currentEnv = env;
    currentBright = juce::jlimit (0.f, 1.f, brightEnv);
    currentCutoff = lastModCut;
    currentLfoPhase = (float) lfoPhaseAcc;
    currentLfoVal = lastLfoVal;
    const float denom = std::sqrt (corrDenL * corrDenR);
    stereoCorrelation = denom > 1e-7f ? juce::jlimit (-1.f, 1.f, corrNum / denom) : 1.f;
}

void NoiseFollowProcessor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto x = apvts.copyState().createXml())
        copyXmlToBinary (*x, d);
}

void NoiseFollowProcessor::setStateInformation (const void* d, int s)
{
    if (auto x = getXmlFromBinary (d, s))
    {
        auto vt = juce::ValueTree::fromXml (*x);
        apvts.replaceState (vt);
        auto savedPath = vt.getProperty ("samplePath").toString();
        if (savedPath.isNotEmpty())
        {
            juce::File f (savedPath);
            if (f.existsAsFile())
                loadSampleFromFile (f);
        }
    }
}

juce::AudioProcessorEditor* NoiseFollowProcessor::createEditor() { return new NoiseFollowEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NoiseFollowProcessor(); }
