#include "PluginProcessor.h"
#include "PluginEditor.h"

static constexpr float kPi = 3.14159265358979323846f;

NoiseFollowProcessor::NoiseFollowProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    formatManager.registerBasicFormats();
    lastEqF.fill (-1.f);
    lastEqG.fill (-999.f);
    lastEqQ.fill (-1.f);
    slotA = apvts.copyState();
    slotB = apvts.copyState();
}

juce::AudioProcessorValueTreeState::ParameterLayout NoiseFollowProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // 7 Unique Curated Textures
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("type", "Texture",
        juce::StringArray { "Crispy", "Frost", "Crackle", "Soggy", "Static", "Shard", "Sample" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("source", "Detector",
        juce::StringArray { "Input", "Sidechain" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("audioPitch", "Audio Pitch Track", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("solo", "Solo Noise", false));

    // Per-module bypass toggles
    p.push_back (std::make_unique<juce::AudioParameterBool> ("fltOn",    "Filter On",     true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("lfoOn",    "LFO On",        true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("distOn",   "Distortion On", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("eqOn",     "EQ On",         true));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("stereoOn", "Stereo On",     true));

    // Detector Band Mode
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("detMode", "Detector Band",
        juce::StringArray { "Full", "Mid+Hi", "Highs", "Sub" }, 1));

    // Texture Pitch, Key/Pitch Track, Tone
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("pitch",    "Pitch",     juce::NormalisableRange<float> (-24.f, 48.f, 0.1f), 4.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("keytrack", "Pitch Trk", juce::NormalisableRange<float> (0.f, 100.f, 1.f), 45.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("color",    "Air / Tone",juce::NormalisableRange<float> (-100.f, 100.f, 1.f), 15.f));

    // Sample Loop Controls
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("smpStart",    "Sample Start", juce::NormalisableRange<float> (0.f, 95.f, 0.5f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("smpEnd",      "Sample End",   juce::NormalisableRange<float> (5.f, 100.f, 0.5f), 100.f));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("smpReverse",  "Reverse",      false));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("smpPingPong", "Ping-Pong",    false));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("smpRndStart", "Random Start", false));

    // Streamlined Intuitive Follower (6 clean controls!)
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tightness",  "Tightness",  juce::NormalisableRange<float> (0.f, 100.f, 1.f), 78.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("leveler",    "Smooth",     juce::NormalisableRange<float> (0.f, 100.f, 1.f), 15.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("sens",       "Sens",       juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 4.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("gate",       "Gate",       juce::NormalisableRange<float> (-80.f, 0.f, 0.5f), -56.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("transSplit", "Shape",      juce::NormalisableRange<float> (-100.f, 100.f, 1.f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("depth",      "Follow",     juce::NormalisableRange<float> (0.f, 100.f, 1.f), 100.f));

    // Filter + Comb / Formant Modes
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("fltMode", "Filter Mode",
        juce::StringArray { "LP", "BP", "COMB", "FORMANT" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("cutoff", "Cutoff",     juce::NormalisableRange<float> (40.f, 20000.f, 1.f, 0.28f), 10500.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("track",  "Flt Follow", juce::NormalisableRange<float> (-100.f, 100.f, 1.f), 45.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("bright", "Brightness", juce::NormalisableRange<float> (0.f, 100.f, 1.f), 50.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("reso",   "Reso",       juce::NormalisableRange<float> (0.5f, 8.f, 0.05f, 0.6f), 0.85f));

    // LFO Modulator
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("lfoShape", "LFO Shape",
        juce::StringArray { "Sine", "Tri", "Saw", "Square", "S&H" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("lfoSync", "LFO Sync", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("lfoDiv", "LFO Sync Rate",
        juce::StringArray { "1/32", "1/16", "1/16T", "1/8", "1/8T", "1/4", "1/2", "1 Bar", "2 Bar" }, 3));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lfoHz",    "LFO Rate",  juce::NormalisableRange<float> (0.1f, 30.f, 0.05f, 0.4f), 2.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lfoPhase", "LFO Phase", juce::NormalisableRange<float> (0.f, 360.f, 1.f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lfoAmp",   "LFO Amp",   juce::NormalisableRange<float> (0.f, 100.f, 1.f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lfoFlt",   "LFO Flt",   juce::NormalisableRange<float> (-100.f, 100.f, 1.f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("lfoPitch", "LFO Pitch", juce::NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f));

    // Distortion
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("distMode", "Dist Mode",
        juce::StringArray { "Soft", "Hard", "Fold", "Bit", "Rect" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("distDrive", "Drive", juce::NormalisableRange<float> (0.f, 100.f, 1.f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("distTone",  "Tone",  juce::NormalisableRange<float> (200.f, 18000.f, 1.f, 0.3f), 14000.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("distMix",   "Mix",   juce::NormalisableRange<float> (0.f, 100.f, 1.f), 100.f));

    // 6-Band Ableton EQ-8 Style Free-Roaming Parametric EQ (EVERY band 20 Hz .. 20 kHz!)
    static constexpr float defEqFreqs[6] = { 120.f, 320.f, 950.f, 2600.f, 6500.f, 12500.f };
    for (int b = 0; b < 6; ++b)
    {
        const auto bs = juce::String (b + 1);
        p.push_back (std::make_unique<juce::AudioParameterFloat> ("eqF" + bs, "EQ Freq " + bs,
            juce::NormalisableRange<float> (20.f, 20000.f, 1.f, 0.25f), defEqFreqs[b]));
        p.push_back (std::make_unique<juce::AudioParameterFloat> ("eqG" + bs, "EQ Gain " + bs,
            juce::NormalisableRange<float> (-15.f, 15.f, 0.1f), 0.f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> ("eqQ" + bs, "EQ Q " + bs,
            juce::NormalisableRange<float> (0.35f, 10.f, 0.05f, 0.45f), (b == 0 || b == 5) ? 0.71f : 1.2f));
    }

    // Stereo Width
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("width",    "Width",    juce::NormalisableRange<float> (0.f, 200.f, 1.f), 115.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("haas",     "Haas",     juce::NormalisableRange<float> (0.f, 25.f, 0.1f, 0.6f), 0.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("monoBass", "Mono <",   juce::NormalisableRange<float> (20.f, 600.f, 1.f, 0.45f), 140.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("spread",   "Spread",   juce::NormalisableRange<float> (0.f, 100.f, 1.f), 15.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("pan",      "Pan",      juce::NormalisableRange<float> (-100.f, 100.f, 1.f), 0.f));

    // Output Gain Staging + Built-In Clipper (Safe musical default: -17 dB!)
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("clipMode", "Clipper Mode",
        juce::StringArray { "Off", "Soft", "Hard" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("clipCeil", "Clip Ceil",
        juce::NormalisableRange<float> (-18.f, 0.f, 0.1f), -1.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("noise", "Noise", juce::NormalisableRange<float> (-60.f, 6.f, 0.1f), -17.f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("dry",   "Dry",   juce::NormalisableRange<float> (-60.f, 6.f, 0.1f), 0.f));

    return { p.begin(), p.end() };
}

bool NoiseFollowProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainInputChannelSet() != mainOut)
        return false;
    auto sc = layouts.getChannelSet (true, 1);
    return sc.isDisabled() || sc == juce::AudioChannelSet::mono() || sc == juce::AudioChannelSet::stereo();
}

void NoiseFollowProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    juce::dsp::ProcessSpec spec { currentSampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 1 };

    for (int ch = 0; ch < 2; ++ch)
    {
        svf[ch].prepare (spec);
        svf[ch].setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        svf[ch].reset();

        formant1[ch].prepare (spec);
        formant1[ch].setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        formant1[ch].setResonance (4.5f);
        formant1[ch].reset();

        formant2[ch].prepare (spec);
        formant2[ch].setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        formant2[ch].setResonance (5.0f);
        formant2[ch].reset();

        combBuf[ch].fill (0.f);

        distToneFilter[ch].prepare (spec);
        distToneFilter[ch].setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        distToneFilter[ch].reset();

        for (int b = 0; b < numEqBands; ++b)
        {
            eqFilters[ch][b].prepare (spec);
            eqFilters[ch][b].reset();
        }

        for (int b = 0; b < numSpecBands; ++b)
        {
            noiseBank[ch][b].prepare (spec);
            noiseBank[ch][b].setType (juce::dsp::StateVariableTPTFilterType::bandpass);
            noiseBank[ch][b].setCutoffFrequency (specFreqs[b]);
            noiseBank[ch][b].setResonance (1.35f);
            noiseBank[ch][b].reset();
        }
    }

    for (int b = 0; b < numSpecBands; ++b)
    {
        detBank[b].prepare (spec);
        detBank[b].setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        detBank[b].setCutoffFrequency (specFreqs[b]);
        detBank[b].setResonance (1.35f);
        detBank[b].reset();
        bandEnv[b] = 0.f;
    }

    sideHp.prepare (spec);
    sideHp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    sideHp.reset();

    haasBuf.fill (0.f);
    pitchRing.fill (0.f);
    haasWrite = combWriteIdx = pitchRingWrite = pitchHopCounter = 0;
    pitchLp1 = pitchLp2 = detBandHp1 = detBandHpPrev = detSubLp1 = detSubLp2 = highSplitPrev = highSplitState = 0.f;
    env = fastEnv = slowEnv = rmsEnv = gateGain = highEnv = fullEnv = smoothBright = 0.f;
    audioPitchSemitones = smoothPitchSt = 0.f;
    lfoPhase = 0.0; lfoShVal = 0.f;
    for (int ch = 0; ch < 2; ++ch)
    {
        frostHp[ch] = frostPrev[ch] = frostLp[ch] = 0.f;
        soggyBp[ch] = soggyLp[ch] = soggyPhase[ch] = 0.f;
        staticHold[ch] = 0.f; staticCount[ch] = 0;
        shardPhase[ch] = 0.f; tiltLp[ch] = 0.f;
        airHpState[ch] = airHpPrev[ch] = 0.f;
        samplePos[ch] = 0.0; sampleDir[ch] = 1;
        synthPhase[ch] = 0.0; synthPrev[ch] = synthCur[ch] = 0.f;
        spreadApState[ch] = 0.f;
    }
    wasGated = true;
    lastEqF.fill (-1.f);
    updateEqCoefficients (currentSampleRate);
}

bool NoiseFollowProcessor::loadSampleFromFile (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (! reader || reader->lengthInSamples <= 0) return false;

    const int maxSamples = (int) std::min<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 30.0));
    auto data = std::make_shared<SampleData>();
    data->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    data->name = file.getFileNameWithoutExtension();
    data->filePath = file.getFullPathName();
    data->buffer.setSize (2, maxSamples);

    juce::AudioBuffer<float> tmp ((int) juce::jmin<unsigned int> (2u, reader->numChannels), maxSamples);
    reader->read (&tmp, 0, maxSamples, 0, true, true);

    data->buffer.copyFrom (0, 0, tmp, 0, 0, maxSamples);
    data->buffer.copyFrom (1, 0, tmp, tmp.getNumChannels() > 1 ? 1 : 0, 0, maxSamples);

    const float peak = data->buffer.getMagnitude (0, maxSamples);
    if (peak > 1.0e-5f) data->buffer.applyGain (0.85f / peak);

    const int xfade = juce::jmin (256, maxSamples / 8);
    if (xfade > 8)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* s = data->buffer.getWritePointer (ch);
            for (int i = 0; i < xfade; ++i)
            {
                const float t = (float) i / (float) xfade;
                s[maxSamples - xfade + i] = s[maxSamples - xfade + i] * (1.f - t) + s[i] * t;
            }
        }
    }

    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        loadedSample = std::move (data);
        samplePos[0] = samplePos[1] = 0.0;
        sampleDir[0] = sampleDir[1] = 1;
    }

    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("type")))
    {
        p->beginChangeGesture(); *p = 6; p->endChangeGesture();
    }
    return true;
}

juce::String NoiseFollowProcessor::getLoadedSampleName() const
{
    const juce::SpinLock::ScopedLockType sl (sampleLock);
    return loadedSample ? loadedSample->name : juce::String {};
}

bool NoiseFollowProcessor::hasLoadedSample() const
{
    const juce::SpinLock::ScopedLockType sl (sampleLock);
    return loadedSample != nullptr && loadedSample->buffer.getNumSamples() > 0;
}

std::vector<float> NoiseFollowProcessor::getSampleWaveformPreview (int numPoints) const
{
    std::vector<float> out ((size_t) juce::jmax (1, numPoints), 0.f);
    std::shared_ptr<const SampleData> s;
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        s = loadedSample;
    }
    if (! s || s->buffer.getNumSamples() <= 0) return out;

    const int n = s->buffer.getNumSamples();
    const float* d = s->buffer.getReadPointer (0);
    for (int i = 0; i < numPoints; ++i)
    {
        const int idx0 = (int) ((double) i * n / numPoints);
        const int idx1 = juce::jlimit (idx0 + 1, n, (int) ((double) (i + 1) * n / numPoints));
        float pk = 0.f;
        const int step = juce::jmax (1, (idx1 - idx0) / 32);
        for (int k = idx0; k < idx1; k += step) pk = juce::jmax (pk, std::abs (d[k]));
        out[(size_t) i] = pk;
    }
    return out;
}

// --- 12 Balanced, Tight & High-Focused Factory Presets (Never loud or harsh!) ---
struct FactoryPresetDef
{
    const char* name;
    std::initializer_list<std::pair<const char*, float>> vals;
};

static const FactoryPresetDef kFactoryPresets[] = {
    { "Airy Tight Top",     { {"type",0},{"detMode",1},{"tightness",78.f},{"leveler",15.f},{"sens",4.f},{"gate",-56.f},{"transSplit",0.f},{"pitch",4.f},{"color",15.f},{"fltMode",0},{"cutoff",10500.f},{"track",45.f},{"bright",50.f},{"reso",0.85f},{"width",115.f},{"clipMode",1},{"clipCeil",-1.f},{"noise",-17.f} } },
    { "Glacier Silk Highs", { {"type",1},{"detMode",2},{"tightness",86.f},{"leveler",35.f},{"sens",6.f},{"gate",-54.f},{"transSplit",0.f},{"pitch",12.f},{"color",30.f},{"fltMode",0},{"cutoff",13500.f},{"track",35.f},{"bright",60.f},{"reso",0.75f},{"width",145.f},{"spread",35.f},{"clipMode",1},{"noise",-17.5f} } },
    { "Razor Neuro Fizz",   { {"type",0},{"detMode",2},{"tightness",95.f},{"leveler",10.f},{"sens",7.f},{"gate",-52.f},{"transSplit",-25.f},{"pitch",16.f},{"color",40.f},{"fltMode",0},{"cutoff",12800.f},{"track",55.f},{"bright",65.f},{"reso",1.1f},{"distMode",1},{"distDrive",22.f},{"width",125.f},{"clipMode",2},{"clipCeil",-2.f},{"noise",-19.f} } },
    { "Static Micro-Snap",  { {"type",4},{"detMode",2},{"tightness",92.f},{"leveler",0.f},{"sens",6.f},{"gate",-54.f},{"transSplit",-65.f},{"pitch",22.f},{"color",25.f},{"fltMode",0},{"cutoff",11500.f},{"track",40.f},{"bright",55.f},{"reso",0.9f},{"width",130.f},{"clipMode",1},{"noise",-19.f} } },
    { "Crackle Spark Top",  { {"type",2},{"detMode",1},{"tightness",88.f},{"leveler",10.f},{"sens",6.f},{"gate",-54.f},{"transSplit",-35.f},{"pitch",10.f},{"color",20.f},{"fltMode",0},{"cutoff",12000.f},{"track",50.f},{"bright",55.f},{"reso",0.9f},{"width",140.f},{"spread",25.f},{"clipMode",1},{"noise",-18.f} } },
    { "Soggy Liquid Highs", { {"type",3},{"detMode",1},{"tightness",82.f},{"leveler",25.f},{"sens",6.f},{"gate",-55.f},{"transSplit",0.f},{"pitch",8.f},{"color",10.f},{"fltMode",1},{"cutoff",4200.f},{"track",65.f},{"bright",45.f},{"reso",1.8f},{"width",135.f},{"clipMode",1},{"noise",-18.f} } },
    { "Shard Glass Air",    { {"type",5},{"detMode",2},{"tightness",90.f},{"leveler",15.f},{"sens",6.f},{"gate",-54.f},{"transSplit",0.f},{"pitch",18.f},{"keytrack",75.f},{"color",20.f},{"fltMode",0},{"cutoff",11000.f},{"track",45.f},{"bright",60.f},{"reso",1.2f},{"width",135.f},{"clipMode",1},{"noise",-20.f} } },
    { "Smooth Cloud Bed",   { {"type",1},{"detMode",1},{"tightness",55.f},{"leveler",88.f},{"sens",8.f},{"gate",-50.f},{"transSplit",35.f},{"pitch",6.f},{"color",20.f},{"fltMode",0},{"cutoff",12500.f},{"track",25.f},{"bright",40.f},{"reso",0.7f},{"width",150.f},{"spread",40.f},{"clipMode",1},{"noise",-18.5f} } },
    { "Comb Crystal Bite",  { {"type",0},{"detMode",1},{"tightness",88.f},{"leveler",20.f},{"sens",6.f},{"gate",-54.f},{"pitch",0.f},{"keytrack",100.f},{"fltMode",2},{"cutoff",680.f},{"track",40.f},{"bright",40.f},{"reso",4.6f},{"distMode",0},{"distDrive",20.f},{"width",125.f},{"clipMode",1},{"noise",-20.f} } },
    { "Formant Air Vowel",  { {"type",1},{"detMode",1},{"tightness",80.f},{"leveler",30.f},{"sens",6.f},{"gate",-54.f},{"fltMode",3},{"cutoff",1800.f},{"track",75.f},{"bright",55.f},{"reso",3.0f},{"width",140.f},{"clipMode",1},{"noise",-18.5f} } },
    { "Tempo Shimmer 1/8",  { {"type",0},{"detMode",2},{"tightness",85.f},{"leveler",50.f},{"sens",6.f},{"gate",-54.f},{"pitch",14.f},{"fltMode",0},{"cutoff",11000.f},{"lfoOn",1.f},{"lfoShape",0},{"lfoSync",1.f},{"lfoDiv",3},{"lfoAmp",65.f},{"lfoFlt",45.f},{"width",145.f},{"clipMode",1},{"noise",-18.5f} } },
    { "Sub Pressure Mist",  { {"type",1},{"detMode",3},{"tightness",72.f},{"leveler",60.f},{"sens",8.f},{"gate",-52.f},{"pitch",8.f},{"color",25.f},{"fltMode",0},{"cutoff",9500.f},{"track",45.f},{"bright",30.f},{"reso",0.8f},{"width",130.f},{"clipMode",1},{"noise",-18.f} } }
};

int NoiseFollowProcessor::getNumFactoryPresets() { return (int) (sizeof (kFactoryPresets) / sizeof (kFactoryPresets[0])); }

juce::String NoiseFollowProcessor::getFactoryPresetName (int index)
{
    return kFactoryPresets[juce::jlimit (0, getNumFactoryPresets() - 1, index)].name;
}

void NoiseFollowProcessor::loadFactoryPreset (int index)
{
    const int i = juce::jlimit (0, getNumFactoryPresets() - 1, index);
    currentPresetIndex = i;
    currentPresetName = kFactoryPresets[i].name;

    auto setVal = [&] (const char* id, float v) {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (v));
    };

    setVal ("fltOn", 1.f); setVal ("lfoOn", 1.f); setVal ("distOn", 1.f); setVal ("eqOn", 1.f); setVal ("stereoOn", 1.f);
    setVal ("pitch", 4.f); setVal ("keytrack", 45.f); setVal ("color", 15.f);
    setVal ("tightness", 78.f); setVal ("leveler", 15.f); setVal ("transSplit", 0.f); setVal ("depth", 100.f);
    setVal ("lfoAmp", 0.f); setVal ("lfoFlt", 0.f); setVal ("lfoPitch", 0.f);
    setVal ("distDrive", 0.f); setVal ("distMix", 100.f); setVal ("distTone", 14000.f);
    for (int b = 1; b <= 6; ++b) setVal (("eqG" + juce::String (b)).toRawUTF8(), 0.f);
    setVal ("eqF1", 120.f);
    setVal ("width", 115.f); setVal ("haas", 0.f); setVal ("spread", 15.f); setVal ("pan", 0.f);
    setVal ("clipMode", 1.f); setVal ("clipCeil", -1.f); setVal ("noise", -17.5f);

    for (const auto& kv : kFactoryPresets[i].vals)
        setVal (kv.first, kv.second);
}

bool NoiseFollowProcessor::savePresetToFile (const juce::File& file)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    return xml && xml->writeTo (file);
}

bool NoiseFollowProcessor::loadPresetFromFile (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
    if (! xml || ! xml->hasTagName (apvts.state.getType())) return false;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    currentPresetName = file.getFileNameWithoutExtension();
    return true;
}

void NoiseFollowProcessor::mutateParameters()
{
    auto setVal = [&] (const char* id, float v) {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (v));
    };

    setVal ("type",       (float) rng.nextInt (hasLoadedSample() ? 7 : 6));
    setVal ("pitch",      juce::jmap (rng.nextFloat(), 0.f, 32.f));
    setVal ("color",      juce::jmap (rng.nextFloat(), -20.f, 65.f));
    setVal ("tightness",  juce::jmap (rng.nextFloat(), 60.f, 96.f));
    setVal ("leveler",    rng.nextFloat() < 0.45f ? juce::jmap (rng.nextFloat(), 20.f, 80.f) : 10.f);
    setVal ("fltMode",    (float) rng.nextInt (4));
    setVal ("cutoff",     juce::jmap (rng.nextFloat(), 1200.f, 15500.f));
    setVal ("track",      juce::jmap (rng.nextFloat(), 20.f, 75.f));
    setVal ("bright",     juce::jmap (rng.nextFloat(), 25.f, 80.f));
    setVal ("reso",       juce::jmap (rng.nextFloat(), 0.7f, 3.2f));
    setVal ("distMode",   (float) rng.nextInt (5));
    setVal ("distDrive",  rng.nextFloat() < 0.45f ? juce::jmap (rng.nextFloat(), 10.f, 45.f) : 0.f);
    setVal ("width",      juce::jmap (rng.nextFloat(), 95.f, 165.f));
    setVal ("spread",     juce::jmap (rng.nextFloat(), 0.f, 50.f));
    setVal ("noise",      -18.f); // Safe level!
    currentPresetName = "Mutated";
}

void NoiseFollowProcessor::switchAB()
{
    if (slotBActive)
    {
        slotB = apvts.copyState();
        if (slotA.isValid()) apvts.replaceState (slotA.createCopy());
        slotBActive = false;
    }
    else
    {
        slotA = apvts.copyState();
        if (slotB.isValid()) apvts.replaceState (slotB.createCopy());
        slotBActive = true;
    }
}

void NoiseFollowProcessor::copyAB()
{
    if (slotBActive) slotA = apvts.copyState();
    else             slotB = apvts.copyState();
}

float NoiseFollowProcessor::evalLfoShape (int shape, float phase01, float shVal) noexcept
{
    const float p = phase01 - std::floor (phase01);
    switch (shape)
    {
        case 0: return std::sin (p * 2.f * kPi);
        case 1: return 1.f - 4.f * std::abs (p - 0.5f);
        case 2: return 2.f * p - 1.f;
        case 3: return p < 0.5f ? 1.f : -1.f;
        case 4: return shVal;
        default: return 0.f;
    }
}

float NoiseFollowProcessor::shapeDistortion (float x, int mode, float drive01) noexcept
{
    if (drive01 <= 0.001f) return x;
    const float gain = 1.f + drive01 * 18.f;
    const float d = x * gain;
    switch (mode)
    {
        case 0: return std::tanh (d) / std::tanh (gain * 0.45f + 1.f);
        case 1: return juce::jlimit (-1.f, 1.f, d * 0.85f);
        case 2: return std::sin (d * 1.4f);
        case 3:
        {
            const float levels = juce::jmax (2.f, 32.f - drive01 * 29.f);
            return std::round (juce::jlimit (-1.f, 1.f, x * (1.f + drive01 * 2.f)) * levels) / levels;
        }
        case 4: return std::tanh (std::abs (d) * 1.15f) * 2.f - 1.f;
        default: return x;
    }
}

void NoiseFollowProcessor::updateEqCoefficients (double sr)
{
    const float maxF = (float) (sr * 0.45);
    for (int b = 0; b < numEqBands; ++b)
    {
        const auto bs = juce::String (b + 1);
        const float f = juce::jlimit (20.f, maxF, apvts.getRawParameterValue ("eqF" + bs)->load());
        const float g = apvts.getRawParameterValue ("eqG" + bs)->load();
        const float q = juce::jlimit (0.35f, 10.f, apvts.getRawParameterValue ("eqQ" + bs)->load());

        if (std::abs (f - lastEqF[(size_t) b]) < 0.4f && std::abs (g - lastEqG[(size_t) b]) < 0.04f && std::abs (q - lastEqQ[(size_t) b]) < 0.02f)
            continue;

        lastEqF[(size_t) b] = f; lastEqG[(size_t) b] = g; lastEqQ[(size_t) b] = q;

        juce::dsp::IIR::Coefficients<float>::Ptr c;
        if (b == 0)      c = juce::dsp::IIR::Coefficients<float>::makeHighPass  (sr, f, q);
        else if (b == 5) c = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, f, q, juce::Decibels::decibelsToGain (g));
        else             c = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, f, q, juce::Decibels::decibelsToGain (g));

        eqFilters[0][b].coefficients = c;
        eqFilters[1][b].coefficients = c;

        const juce::SpinLock::ScopedLockType sl (coeffLock);
        eqCoeffs[b] = c;
    }
}

float NoiseFollowProcessor::getEqMagnitudeDb (double freqHz) const
{
    const juce::SpinLock::ScopedLockType sl (coeffLock);
    const double sr = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;
    double m = 1.0;
    for (int b = 0; b < numEqBands; ++b)
        if (eqCoeffs[b]) m *= eqCoeffs[b]->getMagnitudeForFrequency (freqHz, sr);
    return (float) juce::Decibels::gainToDecibels (juce::jmax (1.0e-5, m));
}

float NoiseFollowProcessor::getEqBandMagnitudeDb (int bandIndex, double freqHz) const
{
    if (bandIndex < 0 || bandIndex >= numEqBands) return 0.f;
    const juce::SpinLock::ScopedLockType sl (coeffLock);
    if (! eqCoeffs[bandIndex]) return 0.f;
    const double sr = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;
    return (float) juce::Decibels::gainToDecibels (juce::jmax (1.0e-5, eqCoeffs[bandIndex]->getMagnitudeForFrequency (freqHz, sr)));
}

void NoiseFollowProcessor::runPitchDetector()
{
    const double sr = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;
    const int minTau = juce::jmax (16, (int) (sr / 650.0));
    const int maxTau = juce::jmin (pitchBufSize / 2 - 2, (int) (sr / 32.0));
    if (maxTau <= minTau + 4) return;

    const int W = pitchBufSize / 2;
    const int base = (pitchRingWrite - pitchBufSize + pitchBufSize) & (pitchBufSize - 1);

    float energy = 0.f;
    for (int i = 0; i < W; ++i)
    {
        const float s = pitchRing[(size_t) ((base + i) & (pitchBufSize - 1))];
        energy += s * s;
    }
    if (energy / (float) W < 1.0e-5f) { detectedPitchHz.store (0.f); return; }

    float runningSum = 0.f;
    yinDiff[0] = 1.f;
    int bestTau = -1;
    float bestVal = 1.f;

    for (int tau = 1; tau <= maxTau; ++tau)
    {
        float d = 0.f;
        for (int i = 0; i < W; i += 2)
        {
            const float a = pitchRing[(size_t) ((base + i) & (pitchBufSize - 1))];
            const float b = pitchRing[(size_t) ((base + i + tau) & (pitchBufSize - 1))];
            const float diff = a - b;
            d += diff * diff;
        }
        runningSum += d;
        const float cmndf = (runningSum > 1.0e-9f) ? (d * (float) tau / runningSum) : 1.f;
        yinDiff[(size_t) tau] = cmndf;

        if (tau >= minTau && cmndf < 0.22f && bestTau < 0)
        {
            bestTau = tau;
            bestVal = cmndf;
            break;
        }
        if (tau >= minTau && cmndf < bestVal) { bestVal = cmndf; bestTau = tau; }
    }

    if (bestTau > minTau && bestTau < maxTau && bestVal < 0.30f)
    {
        const float hz = (float) (sr / (double) bestTau);
        if (hz >= 30.f && hz <= 680.f)
        {
            detectedPitchHz.store (hz);
            audioPitchSemitones = (float) (12.0 * std::log2 ((double) hz / 110.0));
        }
    }
}

float NoiseFollowProcessor::nextTextureSample (int ch, int type, float color, float pitchRatio,
                                               const std::shared_ptr<const SampleData>& sample,
                                               float smpStart, float smpEnd, bool smpRev, bool smpPingPong)
{
    float out = 0.f;

    if (type == 6 && sample && sample->buffer.getNumSamples() > 1)
    {
        const int n = sample->buffer.getNumSamples();
        const double startIdx = juce::jlimit (0.0, (double) (n - 2), (double) (smpStart * 0.01f) * (double) n);
        const double endIdx   = juce::jlimit (startIdx + 2.0, (double) n, (double) (smpEnd * 0.01f) * (double) n);
        const double span     = juce::jmax (2.0, endIdx - startIdx);

        double& pos = samplePos[ch];
        int& dir = sampleDir[ch];
        if (pos < startIdx || pos >= endIdx) pos = smpRev ? (endIdx - 1.0) : startIdx;

        const int i0 = juce::jlimit (0, n - 1, (int) pos);
        const int i1 = juce::jlimit (0, n - 1, i0 + 1);
        const float frac = (float) (pos - std::floor (pos));
        const float* d = sample->buffer.getReadPointer (ch);
        out = d[i0] + (d[i1] - d[i0]) * frac;

        const double step = (sample->sampleRate / currentSampleRate) * (double) juce::jlimit (0.125f, 16.f, pitchRatio);
        if (smpPingPong)
        {
            pos += (double) dir * step;
            if (pos >= endIdx - 1.0) { pos = endIdx - 1.0; dir = -1; }
            else if (pos <= startIdx) { pos = startIdx; dir = 1; }
        }
        else if (smpRev) { pos -= step; while (pos < startIdx) pos += span; }
        else             { pos += step; while (pos >= endIdx) pos -= span; }

        if (ch == 0) samplePlayheadNorm.store ((float) (pos / (double) n));
    }
    else
    {
        const double step = (double) juce::jlimit (0.125f, 16.f, pitchRatio);
        auto genRaw = [&] () -> float {
            const float w = rng.nextFloat() * 2.f - 1.f;
            switch (type)
            {
                case 0: // CRISPY: ultra-clean crystalline high-air white
                {
                    const float hp = 0.78f * (frostHp[ch] + w - frostPrev[ch]);
                    frostPrev[ch] = w; frostHp[ch] = hp;
                    return (w * 0.42f + hp * 0.58f) * 0.72f;
                }
                case 1: // FROST: silky airy glacier mist
                {
                    const float hp = 0.88f * (frostHp[ch] + w - frostPrev[ch]);
                    frostPrev[ch] = w; frostHp[ch] = hp;
                    frostLp[ch] += 0.42f * (hp - frostLp[ch]);
                    return frostLp[ch] * 0.92f;
                }
                case 2: // CRACKLE: snappy electrostatic micro-sparks
                {
                    const float p = rng.nextFloat();
                    float spike = 0.f;
                    if (p > 0.9935f)      spike = (rng.nextFloat() * 2.f - 1.f) * 1.25f;
                    else if (p > 0.976f)  spike = (rng.nextFloat() * 2.f - 1.f) * 0.42f;
                    return spike + w * 0.08f;
                }
                case 3: // SOGGY: squelchy wet resonant liquid droplets
                {
                    soggyPhase[ch] += 0.00045f + (ch * 0.00011f);
                    if (soggyPhase[ch] > 1.f) soggyPhase[ch] -= 1.f;
                    const float f = 0.06f + 0.24f * (0.5f + 0.5f * std::sin (soggyPhase[ch] * 2.f * kPi));
                    const float burst = (rng.nextFloat() > 0.96f) ? w * 1.7f : w * 0.45f;
                    soggyLp[ch] += f * soggyBp[ch];
                    const float hp = burst - soggyLp[ch] - 0.28f * soggyBp[ch];
                    soggyBp[ch] = juce::jlimit (-1.5f, 1.5f, soggyBp[ch] + f * hp);
                    return soggyBp[ch] * 0.65f;
                }
                case 4: // STATIC: razor-sharp metallic telemetry fizz
                {
                    if (--staticCount[ch] <= 0)
                    {
                        staticHold[ch] = std::round (w * 2.5f) / 2.5f;
                        staticCount[ch] = 2 + rng.nextInt (4);
                    }
                    return (staticHold[ch] * 0.65f + (w - staticHold[ch]) * 0.35f) * 0.72f;
                }
                case 5: // SHARD: crystalline ring-modulated glass shards
                {
                    shardPhase[ch] += (0.135f + ch * 0.019f);
                    if (shardPhase[ch] > 1.f) shardPhase[ch] -= 1.f;
                    const float carrier = std::sin (shardPhase[ch] * 2.f * kPi) * std::sin (shardPhase[ch] * 5.23f * kPi);
                    const float hp = 0.82f * (frostHp[ch] + w - frostPrev[ch]);
                    frostPrev[ch] = w; frostHp[ch] = hp;
                    return (hp * carrier * 1.35f + hp * 0.28f) * 0.75f;
                }
                default: return w * 0.7f;
            }
        };

        if (step >= 0.999)
        {
            out = genRaw();
            if (step > 1.02)
            {
                const float airBoost = juce::jlimit (0.f, 1.f, (float) (std::log2 (step) / 4.0));
                const float hp = 0.92f * (airHpState[ch] + out - airHpPrev[ch]);
                airHpPrev[ch] = out; airHpState[ch] = hp;
                out = out * (1.f - 0.52f * airBoost) + hp * (1.05f * airBoost);
            }
        }
        else
        {
            synthPhase[ch] += step;
            while (synthPhase[ch] >= 1.0)
            {
                synthPhase[ch] -= 1.0;
                synthPrev[ch] = synthCur[ch];
                synthCur[ch] = genRaw();
            }
            out = synthPrev[ch] + (synthCur[ch] - synthPrev[ch]) * (float) synthPhase[ch];
        }
    }

    const float tilt = color * 0.01f;
    tiltLp[ch] += 0.11f * (out - tiltLp[ch]);
    const float lp = tiltLp[ch];
    const float hp = out - lp;
    if (tilt < 0.f)      out = out * (1.f + tilt) + lp * (-tilt * 1.35f);
    else if (tilt > 0.f) out = out * (1.f - tilt * 0.60f) + hp * (tilt * 1.20f);
    return out;
}

void NoiseFollowProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn()) { currentMidiNote = msg.getNoteNumber(); activeMidiNote.store (currentMidiNote); }
        else if (msg.isPitchWheel()) midiPitchBendSt = ((float) msg.getPitchWheelValue() - 8192.f) / 8192.f * 12.f;
    }

    auto mainBus = getBusBuffer (buffer, true, 0);
    auto outBus  = getBusBuffer (buffer, false, 0);
    const int numCh = juce::jmin (2, outBus.getNumChannels());
    const int numSamples = buffer.getNumSamples();
    if (numCh == 0 || numSamples == 0) return;

    const bool useSc = apvts.getRawParameterValue ("source")->load() > 0.5f;
    auto scBus = getBusBuffer (buffer, true, 1);
    const bool scActive = useSc && scBus.getNumChannels() > 0;
    const auto& detBus = scActive ? scBus : mainBus;
    const int detCh = detBus.getNumChannels();

    const bool fltOn    = apvts.getRawParameterValue ("fltOn")->load() > 0.5f;
    const bool lfoOn    = apvts.getRawParameterValue ("lfoOn")->load() > 0.5f;
    const bool distOn   = apvts.getRawParameterValue ("distOn")->load() > 0.5f;
    const bool eqOn     = apvts.getRawParameterValue ("eqOn")->load() > 0.5f;
    const bool stereoOn = apvts.getRawParameterValue ("stereoOn")->load() > 0.5f;

    const int   noiseType   = (int) apvts.getRawParameterValue ("type")->load();
    const bool  useAudPitch = apvts.getRawParameterValue ("audioPitch")->load() > 0.5f;
    const bool  soloNoise   = apvts.getRawParameterValue ("solo")->load() > 0.5f;
    const int   detMode     = (int) apvts.getRawParameterValue ("detMode")->load();

    const float pitchSt     = apvts.getRawParameterValue ("pitch")->load();
    const float keyTrack    = apvts.getRawParameterValue ("keytrack")->load() * 0.01f;
    const float color       = apvts.getRawParameterValue ("color")->load();

    const float smpStart    = apvts.getRawParameterValue ("smpStart")->load();
    const float smpEnd      = apvts.getRawParameterValue ("smpEnd")->load();
    const bool  smpRev      = apvts.getRawParameterValue ("smpReverse")->load() > 0.5f;
    const bool  smpPingPong = apvts.getRawParameterValue ("smpPingPong")->load() > 0.5f;
    const bool  smpRndStart = apvts.getRawParameterValue ("smpRndStart")->load() > 0.5f;

    // Streamlined Follower Macro: TIGHTNESS derives ultra-responsive attack, release, audio-rate glue, & spectral lock!
    const float tight01     = apvts.getRawParameterValue ("tightness")->load() * 0.01f;
    const float attackMs    = (1.f - tight01) * (1.f - tight01) * 18.f;                 // 18ms -> 0.0ms
    const float releaseMs   = 4.f + std::pow (1.f - tight01, 2.2f) * 260.f;             // 264ms -> 4.0ms
    const float glue        = tight01 * 0.62f;
    const float spectralAmt = tight01 * 0.58f;

    const float levelerAmt  = apvts.getRawParameterValue ("leveler")->load() * 0.01f;
    const float sensGain    = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("sens")->load());
    const float gateLin     = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gate")->load());
    const float transSplit  = apvts.getRawParameterValue ("transSplit")->load() * 0.01f;
    const float depth       = apvts.getRawParameterValue ("depth")->load() * 0.01f;

    const int   fltMode     = (int) apvts.getRawParameterValue ("fltMode")->load();
    const float baseCut     = apvts.getRawParameterValue ("cutoff")->load();
    const float fltTrack    = apvts.getRawParameterValue ("track")->load() * 0.01f;
    const float brightTrack = apvts.getRawParameterValue ("bright")->load() * 0.01f;
    const float reso        = apvts.getRawParameterValue ("reso")->load();

    const int   lfoShape    = (int) apvts.getRawParameterValue ("lfoShape")->load();
    const bool  lfoSync     = apvts.getRawParameterValue ("lfoSync")->load() > 0.5f;
    const int   lfoDivIdx   = (int) apvts.getRawParameterValue ("lfoDiv")->load();
    const float lfoHzFree   = apvts.getRawParameterValue ("lfoHz")->load();
    const float lfoPhaseOff = apvts.getRawParameterValue ("lfoPhase")->load() / 360.f;
    const float lfoAmpAmt   = lfoOn ? (apvts.getRawParameterValue ("lfoAmp")->load() * 0.01f) : 0.f;
    const float lfoFltAmt   = lfoOn ? (apvts.getRawParameterValue ("lfoFlt")->load() * 0.01f) : 0.f;
    const float lfoPitchAmt = lfoOn ? apvts.getRawParameterValue ("lfoPitch")->load() : 0.f;

    double hostBpm = 128.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 300.0) hostBpm = *bpm;

    static constexpr double kDivBeats[9] = { 0.125, 0.25, 0.1666667, 0.5, 0.3333333, 1.0, 2.0, 4.0, 8.0 };
    const double lfoHz = lfoSync ? (hostBpm / (60.0 * kDivBeats[juce::jlimit (0, 8, lfoDivIdx)])) : (double) lfoHzFree;
    const double lfoInc = lfoHz / currentSampleRate;

    const int   distMode   = (int) apvts.getRawParameterValue ("distMode")->load();
    const float distDrive  = apvts.getRawParameterValue ("distDrive")->load() * 0.01f;
    const float distTone   = apvts.getRawParameterValue ("distTone")->load();
    const float distMix    = apvts.getRawParameterValue ("distMix")->load() * 0.01f;

    const float width      = apvts.getRawParameterValue ("width")->load() * 0.01f;
    const float haasMs     = apvts.getRawParameterValue ("haas")->load();
    const float monoBassHz = apvts.getRawParameterValue ("monoBass")->load();
    const float spread     = apvts.getRawParameterValue ("spread")->load() * 0.01f;
    const float pan        = apvts.getRawParameterValue ("pan")->load() * 0.01f;

    const int   clipMode   = (int) apvts.getRawParameterValue ("clipMode")->load();
    const float clipCeil   = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("clipCeil")->load());
    const float noiseGain  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("noise")->load());
    const float dryGain    = soloNoise ? 0.f : juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("dry")->load());

    updateEqCoefficients (currentSampleRate);
    sideHp.setCutoffFrequency (juce::jlimit (20.f, 800.f, monoBassHz));
    for (int ch = 0; ch < numCh; ++ch)
    {
        distToneFilter[ch].setCutoffFrequency (juce::jlimit (200.f, 19000.f, distTone));
        svf[ch].setType (fltMode == 1 ? juce::dsp::StateVariableTPTFilterType::bandpass
                                      : juce::dsp::StateVariableTPTFilterType::lowpass);
        svf[ch].setResonance (juce::jlimit (0.5f, 8.f, reso));
    }

    const float sr = (float) currentSampleRate;
    const float attC    = attackMs <= 0.05f ? 0.f : std::exp (-1.f / (sr * (attackMs * 0.001f)));
    const float relC    = std::exp (-1.f / juce::jmax (1.f, sr * (releaseMs * 0.001f)));
    const float fastC   = std::exp (-1.f / (sr * 0.003f));
    const float slowC   = std::exp (-1.f / (sr * 0.055f));
    const float rmsC    = std::exp (-1.f / (sr * 0.035f));
    const float gOpenC  = std::exp (-1.f / (sr * 0.0005f));
    const float gCloseC = std::exp (-1.f / (sr * 0.0045f));
    const float bandAtt = std::exp (-1.f / (sr * 0.0015f));
    const float bandRel = std::exp (-1.f / (sr * 0.018f));
    const float hiCoeff = std::exp (-2.f * kPi * 1600.f / sr);
    const float pitchLpA = 1.f - std::exp (-2.f * kPi * 480.f / sr);
    const float midHiHpR = std::exp (-2.f * kPi * 220.f / sr);
    const float highsHpR = std::exp (-2.f * kPi * 1600.f / sr);
    const float subLpA   = 1.f - std::exp (-2.f * kPi * 150.f / sr);
    const float haasDelaySamps = juce::jlimit (0.f, (float) (haasMaxSamples - 4), haasMs * 0.001f * sr);
    const float panAngle = (pan + 1.f) * 0.25f * kPi;
    const float panL = std::cos (panAngle) * 1.41421356f;
    const float panR = std::sin (panAngle) * 1.41421356f;

    std::shared_ptr<const SampleData> activeSample;
    if (noiseType == 6)
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        activeSample = loadedSample;
    }

    const int hopSamples = juce::jmax (128, (int) (sr * 0.012f));
    float lastCut = baseCut, lastLfoVal = 0.f;

    for (int i = 0; i < numSamples; ++i)
    {
        lfoPhase += lfoInc;
        if (lfoPhase >= 1.0) { lfoPhase -= std::floor (lfoPhase); lfoShVal = rng.nextFloat() * 2.f - 1.f; }
        const float lfoVal = lfoOn ? evalLfoShape (lfoShape, (float) lfoPhase + lfoPhaseOff, lfoShVal) : 0.f;
        lastLfoVal = lfoVal;

        float detRaw = detCh > 0 ? detBus.getSample (0, i) : 0.f;
        if (detCh > 1) detRaw = 0.5f * (detRaw + detBus.getSample (1, i));
        meterIn = std::max (std::abs (detRaw), meterIn * 0.9993f);
        peakIn  = std::max (meterIn, peakIn * 0.99992f);

        pitchLp1 += pitchLpA * (detRaw - pitchLp1);
        pitchLp2 += pitchLpA * (pitchLp1 - pitchLp2);
        pitchRing[(size_t) pitchRingWrite] = pitchLp2;
        pitchRingWrite = (pitchRingWrite + 1) & (pitchBufSize - 1);
        if (useAudPitch && ++pitchHopCounter >= hopSamples) { pitchHopCounter = 0; runPitchDetector(); }

        const float targetPitchSt = useAudPitch ? audioPitchSemitones : ((float) (currentMidiNote - 60) + midiPitchBendSt);
        smoothPitchSt += 0.004f * (targetPitchSt - smoothPitchSt);
        const float totalSt = pitchSt + smoothPitchSt * keyTrack + lfoVal * lfoPitchAmt;
        const float pitchRatio = std::pow (2.f, juce::jlimit (-36.f, 54.f, totalSt) / 12.f);

        float detSignal = detRaw;
        if (detMode == 1)      { detBandHp1 = midHiHpR * (detBandHp1 + detRaw - detBandHpPrev); detBandHpPrev = detRaw; detSignal = detBandHp1; }
        else if (detMode == 2) { detBandHp1 = highsHpR * (detBandHp1 + detRaw - detBandHpPrev); detBandHpPrev = detRaw; detSignal = detBandHp1; }
        else if (detMode == 3) { detSubLp1 += subLpA * (detRaw - detSubLp1); detSubLp2 += subLpA * (detSubLp1 - detSubLp2); detSignal = detSubLp2; }

        const float absDet = std::abs (detSignal);
        const float c = absDet > env ? attC : relC;
        env = c * env + (1.f - c) * absDet;
        fastEnv = fastC * fastEnv + (1.f - fastC) * absDet;
        slowEnv = slowC * slowEnv + (1.f - slowC) * absDet;
        rmsEnv  = std::sqrt (rmsC * (rmsEnv * rmsEnv) + (1.f - rmsC) * (absDet * absDet));

        const bool gateOpen = (env >= gateLin);
        if (gateOpen && wasGated && smpRndStart && activeSample && activeSample->buffer.getNumSamples() > 2)
        {
            const int n = activeSample->buffer.getNumSamples();
            const double s0 = (double) (smpStart * 0.01f) * (double) n;
            const double s1 = juce::jmax (s0 + 2.0, (double) (smpEnd * 0.01f) * (double) n);
            samplePos[0] = samplePos[1] = s0 + (double) rng.nextFloat() * (s1 - s0);
        }
        wasGated = ! gateOpen;

        const float gTarget = gateOpen ? 1.f : 0.f;
        const float gc = gTarget > gateGain ? gOpenC : gCloseC;
        gateGain = gc * gateGain + (1.f - gc) * gTarget;

        float shapedEnv = env;
        if (transSplit < -0.01f)      shapedEnv = env * (1.f + transSplit) + juce::jmax (0.f, fastEnv - slowEnv * 0.85f) * 2.4f * (-transSplit);
        else if (transSplit > 0.01f)  shapedEnv = env * (1.f - transSplit) + slowEnv * transSplit;

        const float rawLevel = juce::jlimit (0.f, 1.f, shapedEnv * sensGain);
        const float rmsLevel = juce::jlimit (0.f, 1.f, rmsEnv * sensGain * 1.45f);
        const float compLevel = (rmsLevel > 1.0e-4f) ? std::tanh (std::pow (rmsLevel, 0.28f) * 1.25f) : 0.f;
        const float envNorm = (rawLevel * (1.f - levelerAmt) + compLevel * levelerAmt) * gateGain;

        highSplitState = hiCoeff * (highSplitState + detRaw - highSplitPrev);
        highSplitPrev = detRaw;
        highEnv = 0.993f * highEnv + 0.007f * std::abs (highSplitState);
        fullEnv = 0.993f * fullEnv + 0.007f * std::abs (detRaw);
        smoothBright += 0.006f * (juce::jlimit (0.f, 1.f, (highEnv / (fullEnv + 0.004f)) * 1.6f) - smoothBright);

        for (int b = 0; b < numSpecBands; ++b)
        {
            const float bv = std::abs (detBank[b].processSample (0, detSignal));
            const float bc = bv > bandEnv[b] ? bandAtt : bandRel;
            bandEnv[b] = bc * bandEnv[b] + (1.f - bc) * bv;
        }

        const float glueFactor = (1.f - glue) + glue * juce::jlimit (0.f, 2.0f, absDet * sensGain * 2.2f);
        const float lfoAmpMul = 1.f - lfoAmpAmt * (0.5f - 0.5f * lfoVal);
        const float envMod = ((1.f - depth) + depth * envNorm * glueFactor) * lfoAmpMul;

        const float cutMod = juce::jlimit (35.f, 20000.f,
            baseCut * std::pow (2.f, fltTrack * 4.2f * envNorm + brightTrack * 2.8f * smoothBright + lfoFltAmt * 3.0f * lfoVal));
        lastCut = cutMod;

        const float vowelPos = juce::jlimit (0.f, 1.f, (std::log2 (cutMod / 40.f) / 9.0f));
        const float f1Hz = juce::jlimit (220.f, 1100.f, 750.f - 420.f * std::sin (vowelPos * kPi) + 180.f * vowelPos);
        const float f2Hz = juce::jlimit (650.f, 3200.f, 1100.f + 1500.f * vowelPos);
        const float combFreq = juce::jlimit (40.f, 2500.f, cutMod * 0.25f * std::pow (2.f, (smoothPitchSt * keyTrack) / 12.f));
        const float combDelay = juce::jlimit (4.f, (float) (combMaxDelay - 4), sr / combFreq);
        const float combFb = juce::jlimit (0.15f, 0.90f, 0.25f + (reso - 0.5f) * 0.085f);

        float nz[2] = { 0.f, 0.f };
        for (int ch = 0; ch < numCh; ++ch)
        {
            float n = nextTextureSample (ch, noiseType, color, pitchRatio, activeSample, smpStart, smpEnd, smpRev, smpPingPong);

            if (spectralAmt > 0.005f)
            {
                float specSum = 0.f;
                for (int b = 0; b < numSpecBands; ++b)
                    specSum += noiseBank[ch][b].processSample (0, n) * juce::jlimit (0.f, 2.8f, bandEnv[b] * sensGain * 4.5f);
                n = n * (1.f - spectralAmt) + (specSum * 0.60f) * spectralAmt;
            }

            if (fltOn)
            {
                if (fltMode == 0 || fltMode == 1) { svf[ch].setCutoffFrequency (cutMod); n = svf[ch].processSample (0, n); }
                else if (fltMode == 2)
                {
                    float rPos = (float) combWriteIdx - combDelay;
                    if (rPos < 0.f) rPos += (float) combMaxDelay;
                    const int i0 = (int) rPos % combMaxDelay, i1 = (i0 + 1) % combMaxDelay;
                    const float fr = rPos - std::floor (rPos);
                    const float delayed = combBuf[ch][(size_t) i0] + (combBuf[ch][(size_t) i1] - combBuf[ch][(size_t) i0]) * fr;
                    const float combOut = std::tanh (n + delayed * combFb);
                    combBuf[ch][(size_t) combWriteIdx] = combOut;
                    n = combOut * 0.68f;
                }
                else
                {
                    formant1[ch].setCutoffFrequency (f1Hz); formant2[ch].setCutoffFrequency (f2Hz);
                    n = (formant1[ch].processSample (0, n) + formant2[ch].processSample (0, n) * 0.85f) * 1.35f;
                }
            }

            n *= envMod;

            if (distOn && distDrive > 0.001f && distMix > 0.001f)
            {
                const float wet = distToneFilter[ch].processSample (0, shapeDistortion (n, distMode, distDrive));
                n = n * (1.f - distMix) + wet * distMix;
            }

            if (eqOn)
                for (int b = 0; b < numEqBands; ++b) n = eqFilters[ch][b].processSample (n);

            nz[ch] = n;
        }
        combWriteIdx = (combWriteIdx + 1) % combMaxDelay;

        if (stereoOn && numCh == 2)
        {
            haasBuf[(size_t) haasWrite] = nz[1];
            if (haasDelaySamps > 0.5f)
            {
                float rPos = (float) haasWrite - haasDelaySamps;
                if (rPos < 0.f) rPos += (float) haasMaxSamples;
                const int i0 = (int) rPos % haasMaxSamples, i1 = (i0 + 1) % haasMaxSamples;
                const float frac = rPos - std::floor (rPos);
                nz[1] = haasBuf[(size_t) i0] + (haasBuf[(size_t) i1] - haasBuf[(size_t) i0]) * frac;
            }
            haasWrite = (haasWrite + 1) % haasMaxSamples;

            if (spread > 0.005f)
            {
                const float a0 = 0.62f, a1 = -0.58f;
                const float apL = a0 * nz[0] + spreadApState[0]; spreadApState[0] = nz[0] - a0 * apL;
                const float apR = a1 * nz[1] + spreadApState[1]; spreadApState[1] = nz[1] - a1 * apR;
                nz[0] = nz[0] * (1.f - spread) + apL * spread;
                nz[1] = nz[1] * (1.f - spread) + apR * spread;
            }

            const float mid  = 0.5f * (nz[0] + nz[1]);
            const float side = sideHp.processSample (0, 0.5f * (nz[0] - nz[1])) * width;
            nz[0] = (mid + side) * panL;
            nz[1] = (mid - side) * panR;
        }

        // Gain Staging + Output Clipper (Soft or Hard clip at Ceiling!)
        float outN[2] = { nz[0] * noiseGain, (numCh > 1 ? nz[1] : nz[0]) * noiseGain };
        float grSample = 0.f;

        for (int ch = 0; ch < numCh; ++ch)
        {
            const float dry = mainBus.getSample (ch, i) * dryGain;
            float sum = dry + outN[ch];
            const float preAbs = std::abs (sum);

            if (clipMode == 1 && clipCeil > 1.0e-4f) // Soft Clipper
                sum = clipCeil * std::tanh (sum / clipCeil);
            else if (clipMode == 2 && clipCeil > 1.0e-4f) // Hard Clipper
                sum = juce::jlimit (-clipCeil, clipCeil, sum);

            if (preAbs > std::abs (sum) + 1.0e-5f)
                grSample = std::max (grSample, (preAbs - std::abs (sum)) / (preAbs + 1.0e-5f));

            outBus.setSample (ch, i, sum);
        }

        clipGr  = std::max (grSample, clipGr * 0.9985f);
        meterNz = std::max (std::max (std::abs (outN[0]), std::abs (outN[1])), meterNz * 0.9993f);
        peakNz  = std::max (meterNz, peakNz * 0.99992f);

        corrLL = 0.998f * corrLL + 0.002f * (outN[0] * outN[0]);
        corrRR = 0.998f * corrRR + 0.002f * (outN[1] * outN[1]);
        corrLR = 0.998f * corrLR + 0.002f * (outN[0] * outN[1]);

        if (++gonioDecim >= 16)
        {
            gonioDecim = 0;
            const int gw = gonioWrite.load();
            gonioL[(size_t) gw].store (juce::jlimit (-1.f, 1.f, outN[0] * 2.2f));
            gonioR[(size_t) gw].store (juce::jlimit (-1.f, 1.f, outN[1] * 2.2f));
            gonioWrite.store ((gw + 1) % gonioSize);
        }

        scopePeakEnv   = std::max (scopePeakEnv, envNorm);
        scopePeakNoise = std::max (scopePeakNoise, 0.5f * (std::abs (outN[0]) + std::abs (outN[1])));
        if (std::abs (detRaw) > std::abs (scopePeakIn)) scopePeakIn = detRaw;

        if (++scopeDecim >= 128)
        {
            const int w = scopeWrite.load();
            envScope[(size_t) w].store (scopePeakEnv);
            noiseScope[(size_t) w].store (scopePeakNoise);
            inScope[(size_t) w].store (juce::jlimit (-1.f, 1.f, scopePeakIn * 1.35f));
            scopeWrite.store ((w + 1) % scopeSize);
            scopePeakEnv = scopePeakNoise = scopePeakIn = 0.f;
            scopeDecim = 0;
        }
    }

    currentEnv.store (juce::jlimit (0.f, 1.f, env * sensGain * gateGain));
    currentBright.store (smoothBright);
    currentCutoff.store (lastCut);
    inMeterLevel.store (juce::jlimit (0.f, 1.f, std::pow (meterIn, 0.55f)));
    noiseMeterLevel.store (juce::jlimit (0.f, 1.f, std::pow (meterNz, 0.55f)));
    inPeakHold.store (juce::jlimit (0.f, 1.f, std::pow (peakIn, 0.55f)));
    noisePeakHold.store (juce::jlimit (0.f, 1.f, std::pow (peakNz, 0.55f)));
    clipReduction.store (juce::jlimit (0.f, 1.f, clipGr * 2.2f));
    currentLfoVal.store (lastLfoVal);
    currentLfoPhase.store ((float) lfoPhase);
    stereoCorrelation.store (juce::jlimit (-1.f, 1.f, corrLR / (std::sqrt (corrLL * corrRR) + 1.0e-6f)));
}

void NoiseFollowProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        if (loadedSample) state.setProperty ("samplePath", loadedSample->filePath, nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void NoiseFollowProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        const auto path = tree.getProperty ("samplePath").toString();
        apvts.replaceState (tree);
        if (path.isNotEmpty())
        {
            juce::File f (path);
            if (f.existsAsFile()) loadSampleFromFile (f);
        }
    }
}

juce::AudioProcessorEditor* NoiseFollowProcessor::createEditor() { return new NoiseFollowEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NoiseFollowProcessor(); }
