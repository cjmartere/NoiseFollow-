#include "PluginProcessor.h"
#include "PluginEditor.h"

using P = juce::AudioParameterFloat;
using R = juce::NormalisableRange<float>;

juce::AudioProcessorValueTreeState::ParameterLayout NoiseFollowProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"type", 1}, "Noise Type",
        juce::StringArray { "White", "Pink", "Brown", "Crackle", "Digital", "Vinyl", "Sample" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"source", 1}, "Follow Source",
        juce::StringArray { "Main Input", "Sidechain" }, 0));

    // Noise shaping
    p.push_back (std::make_unique<P> (juce::ParameterID{"color", 1},   "Tone / Pitch", R (-24.f, 24.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"grit", 1},    "Grit",         R (0.f, 100.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"drive", 1},   "Drive",        R (0.f, 100.f, 0.1f), 10.f));

    // Envelope follower
    p.push_back (std::make_unique<P> (juce::ParameterID{"attack", 1},  "Attack",       R (0.1f, 200.f, 0.f, 0.4f), 3.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"release", 1}, "Release",      R (5.f, 1000.f, 0.f, 0.4f), 80.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"sens", 1},    "Sensitivity",  R (-24.f, 24.f, 0.1f), 6.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"gate", 1},    "Gate",         R (-80.f, -10.f, 0.1f), -60.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"depth", 1},   "Follow",       R (0.f, 100.f, 0.1f), 100.f));

    // Filter
    p.push_back (std::make_unique<P> (juce::ParameterID{"cutoff", 1},  "Cutoff",       R (40.f, 20000.f, 0.f, 0.25f), 6000.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"track", 1},   "Filter Follow",R (-100.f, 100.f, 0.1f), 50.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"reso", 1},    "Resonance",    R (0.5f, 8.f, 0.f, 0.5f), 0.9f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"hp", 1},      "Low Cut",      R (20.f, 2000.f, 0.f, 0.3f), 150.f));

    // Output
    p.push_back (std::make_unique<P> (juce::ParameterID{"noise", 1},   "Noise Level",  R (-60.f, 6.f, 0.1f), -12.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"dry", 1},     "Dry Level",    R (-60.f, 6.f, 0.1f), 0.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"width", 1},   "Width",        R (0.f, 100.f, 0.1f), 70.f));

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
    filter.prepare (spec);
    filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    hpf.prepare (spec);
    hpf.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    env = 0.f;
    tiltState = {};
    crushHeld = {};
    crushCounter = {};
}

bool NoiseFollowProcessor::loadSampleFromFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    // Cap at 60 seconds to keep memory usage reasonable for noise loops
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

    // Copy to stereo and normalize peak softly if very quiet
    float peak = 0.f;
    for (int c = 0; c < 2; ++c)
    {
        const int sc = juce::jmin (c, srcCh - 1);
        data->buffer.copyFrom (c, 0, temp, sc, 0, numSamples);
        peak = std::max (peak, data->buffer.getMagnitude (c, 0, numSamples));
    }
    if (peak > 0.0001f)
        data->buffer.applyGain (0.85f / peak);

    // Apply a tiny loop-seam crossfade if long enough so looping never clicks
    const int xfade = std::min (256, numSamples / 8);
    if (xfade > 8)
    {
        for (int c = 0; c < 2; ++c)
        {
            auto* d = data->buffer.getWritePointer (c);
            for (int i = 0; i < xfade; ++i)
            {
                const float t = (float) i / (float) xfade;
                const float endSample = d[numSamples - xfade + i];
                d[i] = d[i] * t + endSample * (1.f - t);
            }
        }
        data->buffer.setSize (2, numSamples - xfade, true, false, true);
    }

    {
        const juce::SpinLock::ScopedLockType lock (sampleLock);
        activeSample = std::move (data);
        samplePlayPos = 0.0;
    }

    // Auto-select Sample mode when user loads a file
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

float NoiseFollowProcessor::nextBuiltInNoise (int type, int ch, float colorNorm)
{
    const float w = rng.nextFloat() * 2.f - 1.f;
    float out = 0.f;

    switch (type)
    {
        case 1: { // Pink
            auto& b = pink[(size_t) ch];
            b[0] = 0.99886f*b[0] + w*0.0555179f; b[1] = 0.99332f*b[1] + w*0.0750759f;
            b[2] = 0.96900f*b[2] + w*0.1538520f; b[3] = 0.86650f*b[3] + w*0.3104856f;
            b[4] = 0.55000f*b[4] + w*0.5329522f; b[5] = -0.7616f*b[5] - w*0.0168980f;
            out = (b[0]+b[1]+b[2]+b[3]+b[4]+b[5]+b[6] + w*0.5362f) * 0.2f;
            b[6] = w*0.115926f;
            break;
        }
        case 2: { // Brown
            auto& b = brown[(size_t) ch];
            const float leak = juce::jmap (colorNorm, -1.f, 1.f, 0.008f, 0.06f);
            b = (b + leak * w) / (1.f + leak);
            out = b * 3.5f;
            break;
        }
        case 3: { // Crackle (color shifts crackle density)
            const float prob = juce::jmap (colorNorm, -1.f, 1.f, 0.0004f, 0.006f);
            out = rng.nextFloat() < prob ? w * 3.2f : w * 0.03f;
            break;
        }
        case 4: { // Digital (color shifts clock rate)
            if (--holdCount[(size_t) ch] <= 0)
            {
                held[(size_t) ch] = std::round (w * 5.f) / 5.f;
                const int minHold = (int) juce::jmap (colorNorm, -1.f, 1.f, 24.f, 2.f);
                holdCount[(size_t) ch] = std::max (1, minHold + rng.nextInt (std::max (2, minHold)));
            }
            out = held[(size_t) ch] * 0.8f;
            break;
        }
        case 5: { // Vinyl hiss + pops
            auto& b = pink[(size_t) ch];
            b[0] = 0.97f * b[0] + 0.03f * w;
            const float popProb = juce::jmap (colorNorm, -1.f, 1.f, 0.00015f, 0.0015f);
            out = b[0] * 2.f + (rng.nextFloat() < popProb ? w * 2.2f : 0.f);
            break;
        }
        default: // White
            out = w * 0.55f;
            break;
    }

    // Spectral tilt (tone shaping for built-in noises)
    if (std::abs (colorNorm) > 0.01f)
    {
        auto& st = tiltState[(size_t) ch];
        st = st + 0.15f * (out - st);
        if (colorNorm < 0.f)
            out = juce::jmap (-colorNorm, 0.f, 1.f, out, st * 1.4f);
        else
            out = juce::jmap (colorNorm, 0.f, 1.f, out, (out - st) * 1.5f);
    }

    return out;
}

void NoiseFollowProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    auto main = getBusBuffer (buffer, true, 0);
    auto out  = getBusBuffer (buffer, false, 0);
    const int n = buffer.getNumSamples();
    const int nch = out.getNumChannels();

    const bool useSC = apvts.getRawParameterValue ("source")->load() > 0.5f
                       && getBusCount (true) > 1
                       && getBus (true, 1)->isEnabled()
                       && getBusBuffer (buffer, true, 1).getNumChannels() > 0;
    auto sc = useSC ? getBusBuffer (buffer, true, 1) : main;

    const int type      = (int) apvts.getRawParameterValue ("type")->load();
    const float colorSt = apvts.getRawParameterValue ("color")->load();
    const float colorN  = colorSt / 24.f;
    const float grit    = apvts.getRawParameterValue ("grit")->load() * 0.01f;
    const float drive   = apvts.getRawParameterValue ("drive")->load() * 0.01f;

    const float atk   = std::exp (-1.f / (0.001f * apvts.getRawParameterValue ("attack")->load()  * (float) sampleRate));
    const float rel   = std::exp (-1.f / (0.001f * apvts.getRawParameterValue ("release")->load() * (float) sampleRate));
    const float sens  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("sens")->load());
    const float gate  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gate")->load());
    const float foll  = apvts.getRawParameterValue ("depth")->load() * 0.01f;

    const float cut   = apvts.getRawParameterValue ("cutoff")->load();
    const float trk   = apvts.getRawParameterValue ("track")->load() * 0.01f;
    const float width = apvts.getRawParameterValue ("width")->load() * 0.01f;
    const float nGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("noise")->load(), -59.9f);
    const float dGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("dry")->load(), -59.9f);

    filter.setResonance (apvts.getRawParameterValue ("reso")->load());
    hpf.setCutoffFrequency (apvts.getRawParameterValue ("hp")->load());

    std::shared_ptr<const SampleData> localSample;
    if (type == 6)
    {
        const juce::SpinLock::ScopedTryLockType tryLock (sampleLock);
        if (tryLock.isLocked())
            localSample = activeSample;
    }

    const double sampleInc = localSample
        ? (localSample->sampleRate / sampleRate) * std::pow (2.0, (double) colorSt / 12.0)
        : 1.0;

    const int srHold = 1 + (int) (grit * grit * 26.f);
    const float bitSteps = std::pow (2.f, juce::jmap (grit, 0.f, 1.f, 16.f, 3.5f));
    const float driveGain = 1.f + drive * 5.5f;
    float lastModCut = cut;

    for (int i = 0; i < n; ++i)
    {
        float in = 0.f;
        for (int c = 0; c < sc.getNumChannels(); ++c)
            in = std::max (in, std::abs (sc.getSample (c, i)));
        in *= sens;
        if (in < gate) in = 0.f;

        env = (in > env ? atk : rel) * (env - in) + in;
        const float e = juce::jlimit (0.f, 1.5f, env);
        const float amp = (1.f - foll) + foll * e;

        if ((i & 15) == 0)
        {
            lastModCut = juce::jlimit (30.f, 20000.f, cut * std::pow (2.f, trk * 5.5f * (e - 0.35f)));
            filter.setCutoffFrequency (lastModCut);
        }

        float srcL = 0.f, srcR = 0.f;
        if (type == 6 && localSample != nullptr && localSample->buffer.getNumSamples() > 1)
        {
            const float l = sampleCustom (*localSample, 0, samplePlayPos);
            const float r = sampleCustom (*localSample, 1, samplePlayPos);
            const float mid = 0.5f * (l + r);
            srcL = mid + width * (l - mid);
            srcR = mid + width * (r - mid);

            samplePlayPos += sampleInc;
            const double len = (double) localSample->buffer.getNumSamples();
            if (samplePlayPos >= len)
                samplePlayPos = std::fmod (samplePlayPos, len);
        }
        else
        {
            const int fallbackType = (type == 6) ? 0 : type;
            const float mono = nextBuiltInNoise (fallbackType, 0, colorN);
            const float side = nextBuiltInNoise (fallbackType, 1, colorN);
            srcL = mono;
            srcR = (1.f - width) * mono + width * side;
        }

        float lastN = 0.f;
        for (int c = 0; c < nch; ++c)
        {
            float nz = (c == 0) ? srcL : srcR;

            // Grit: sample-rate reduction + bit quantization
            if (grit > 0.005f)
            {
                if (++crushCounter[(size_t) c] >= srHold)
                {
                    crushCounter[(size_t) c] = 0;
                    crushHeld[(size_t) c] = std::round (nz * bitSteps) / bitSteps;
                }
                nz = crushHeld[(size_t) c];
            }

            // Filter
            nz = hpf.processSample (c, filter.processSample (c, nz));

            // Drive saturation
            if (drive > 0.005f)
                nz = std::tanh (nz * driveGain) / std::tanh (driveGain);

            nz *= amp * nGain;
            out.setSample (c, i, main.getSample (juce::jmin (c, main.getNumChannels() - 1), i) * dGain + nz);
            lastN = std::max (lastN, std::abs (nz));
        }

        scopeEnvAcc = std::max (scopeEnvAcc, e);
        scopeNoiseAcc = std::max (scopeNoiseAcc, lastN);
        if (++scopeDecim >= 256)
        {
            const int w = scopeWrite.load();
            envScope[(size_t) w] = scopeEnvAcc;
            noiseScope[(size_t) w] = scopeNoiseAcc;
            scopeWrite = (w + 1) % scopeSize;
            scopeDecim = 0;
            scopeEnvAcc = 0.f;
            scopeNoiseAcc = 0.f;
        }
    }

    currentEnv = env;
    currentCutoff = lastModCut;
    currentNoiseOut = scopeNoiseAcc;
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
