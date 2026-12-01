#include "PluginProcessor.h"
#include "PluginEditor.h"

using P = juce::AudioParameterFloat;
using R = juce::NormalisableRange<float>;

juce::AudioProcessorValueTreeState::ParameterLayout NoiseFollowProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"type",1}, "Noise Type",
        juce::StringArray { "White", "Pink", "Brown", "Crackle", "Digital", "Vinyl" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID{"source",1}, "Follow Source",
        juce::StringArray { "Main Input", "Sidechain" }, 0));
    p.push_back (std::make_unique<P> (juce::ParameterID{"attack",1},  "Attack",  R (0.1f, 200.f, 0.f, 0.4f), 3.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"release",1}, "Release", R (5.f, 1000.f, 0.f, 0.4f), 80.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"sens",1},    "Sensitivity", R (-24.f, 24.f), 6.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"gate",1},    "Gate",    R (-80.f, -10.f), -60.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"depth",1},   "Follow Depth", R (0.f, 1.f), 1.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"cutoff",1},  "Cutoff",  R (40.f, 20000.f, 0.f, 0.25f), 6000.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"track",1},   "Filter Follow", R (0.f, 1.f), 0.5f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"reso",1},    "Resonance", R (0.5f, 8.f, 0.f, 0.5f), 0.9f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"hp",1},      "Low Cut", R (20.f, 2000.f, 0.f, 0.3f), 150.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"width",1},   "Width",   R (0.f, 1.f), 0.7f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"noise",1},   "Noise Level", R (-60.f, 6.f), -12.f));
    p.push_back (std::make_unique<P> (juce::ParameterID{"dry",1},     "Dry Level", R (-60.f, 6.f), 0.f));
    return { p.begin(), p.end() };
}

NoiseFollowProcessor::NoiseFollowProcessor()
  : AudioProcessor (BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
        .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
    apvts (*this, nullptr, "PARAMS", createLayout())
{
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
    filter.prepare (spec); filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    hpf.prepare (spec);    hpf.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    env = 0.f;
}

float NoiseFollowProcessor::nextNoise (int type, int ch)
{
    float w = rng.nextFloat() * 2.f - 1.f;
    switch (type)
    {
        case 1: { // Paul Kellet pink
            auto& b = pink[(size_t) ch];
            b[0] = 0.99886f*b[0] + w*0.0555179f; b[1] = 0.99332f*b[1] + w*0.0750759f;
            b[2] = 0.96900f*b[2] + w*0.1538520f; b[3] = 0.86650f*b[3] + w*0.3104856f;
            b[4] = 0.55000f*b[4] + w*0.5329522f; b[5] = -0.7616f*b[5] - w*0.0168980f;
            float o = b[0]+b[1]+b[2]+b[3]+b[4]+b[5]+b[6] + w*0.5362f; b[6] = w*0.115926f;
            return o * 0.2f; }
        case 2: { auto& b = brown[(size_t) ch]; b = (b + 0.02f * w) / 1.02f; return b * 3.5f; }
        case 3: return rng.nextFloat() < 0.0015f ? w * 3.f : w * 0.03f;                // crackle
        case 4: { // digital / sample-rate reduced
            if (--holdCount[(size_t) ch] <= 0) { held[(size_t) ch] = std::round (w * 4.f) / 4.f; holdCount[(size_t) ch] = 6 + rng.nextInt (18); }
            return held[(size_t) ch]; }
        case 5: { auto& b = pink[(size_t) ch]; b[0] = 0.97f * b[0] + 0.03f * w;          // vinyl hiss + pops
                  return b[0] * 2.f + (rng.nextFloat() < 0.0004f ? w * 2.f : 0.f); }
        default: return w * 0.5f;
    }
}

void NoiseFollowProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    auto main = getBusBuffer (buffer, true, 0);
    auto out  = getBusBuffer (buffer, false, 0);
    const int n = buffer.getNumSamples(), nch = out.getNumChannels();

    const bool useSC = apvts.getRawParameterValue ("source")->load() > 0.5f && getBusCount (true) > 1
                       && getBus (true, 1)->isEnabled() && getBusBuffer (buffer, true, 1).getNumChannels() > 0;
    auto sc = useSC ? getBusBuffer (buffer, true, 1) : main;

    const int type   = (int) apvts.getRawParameterValue ("type")->load();
    const float atk  = std::exp (-1.f / (0.001f * apvts.getRawParameterValue ("attack")->load()  * (float) sampleRate));
    const float rel  = std::exp (-1.f / (0.001f * apvts.getRawParameterValue ("release")->load() * (float) sampleRate));
    const float sens = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("sens")->load());
    const float gate = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gate")->load());
    const float depth= apvts.getRawParameterValue ("depth")->load();
    const float cut  = apvts.getRawParameterValue ("cutoff")->load();
    const float trk  = apvts.getRawParameterValue ("track")->load();
    const float width= apvts.getRawParameterValue ("width")->load();
    const float nGain= juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("noise")->load(), -59.9f);
    const float dGain= juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("dry")->load(), -59.9f);
    filter.setResonance (apvts.getRawParameterValue ("reso")->load());
    hpf.setCutoffFrequency (apvts.getRawParameterValue ("hp")->load());

    for (int i = 0; i < n; ++i)
    {
        float in = 0.f;
        for (int c = 0; c < sc.getNumChannels(); ++c) in = std::max (in, std::abs (sc.getSample (c, i)));
        in *= sens;
        if (in < gate) in = 0.f;
        env = (in > env ? atk : rel) * (env - in) + in;
        const float e = juce::jlimit (0.f, 1.5f, env);
        const float amp = (1.f - depth) + depth * e;

        if ((i & 15) == 0) // control-rate filter modulation
            filter.setCutoffFrequency (juce::jlimit (30.f, 20000.f, cut * std::pow (2.f, trk * 6.f * (e - 0.5f))));

        const float mono = nextNoise (type, 0);
        float lastN = 0.f;
        for (int c = 0; c < nch; ++c)
        {
            float nz = c == 0 ? mono : (1.f - width) * mono + width * nextNoise (type, 1);
            nz = hpf.processSample (c, filter.processSample (c, nz)) * amp * nGain;
            out.setSample (c, i, main.getSample (juce::jmin (c, main.getNumChannels() - 1), i) * dGain + nz);
            lastN = nz;
        }
        scopeEnvAcc = std::max (scopeEnvAcc, e); scopeNoiseAcc = std::max (scopeNoiseAcc, std::abs (lastN));
        if (++scopeDecim >= 256)
        {
            int w = scopeWrite.load();
            envScope[(size_t) w] = scopeEnvAcc; noiseScope[(size_t) w] = scopeNoiseAcc;
            scopeWrite = (w + 1) % scopeSize; scopeDecim = 0; scopeEnvAcc = scopeNoiseAcc = 0.f;
        }
    }
    currentEnv = env;
}

void NoiseFollowProcessor::getStateInformation (juce::MemoryBlock& d)
{ if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d); }
void NoiseFollowProcessor::setStateInformation (const void* d, int s)
{ if (auto x = getXmlFromBinary (d, s)) apvts.replaceState (juce::ValueTree::fromXml (*x)); }

juce::AudioProcessorEditor* NoiseFollowProcessor::createEditor() { return new NoiseFollowEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NoiseFollowProcessor(); }
