#include "PluginEditor.h"

namespace col {
    const juce::Colour bg   { 0xff0a0812 }, panel { 0xff141022 };
    const juce::Colour cyan { 0xff00f0ff }, pink  { 0xffff2bd6 }, lime { 0xffb6ff3b }, dim { 0xff6b6390 };
}

NeonLook::NeonLook()
{
    setColour (juce::Label::textColourId, col::dim);
    setColour (juce::Slider::textBoxTextColourId, col::cyan);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, col::dim);
    setColour (juce::TextButton::textColourOnId, col::bg);
}

void NeonLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    auto r = juce::jmin (b.getWidth(), b.getHeight()) / 2.f; auto c = b.getCentre();
    auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    auto ang = a0 + pos * (a1 - a0);

    g.setColour (col::panel.brighter (0.15f)); g.fillEllipse (c.x - r*0.72f, c.y - r*0.72f, r*1.44f, r*1.44f);
    juce::Path track; track.addCentredArc (c.x, c.y, r*0.88f, r*0.88f, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (track, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path val; val.addCentredArc (c.x, c.y, r*0.88f, r*0.88f, 0, a0, ang, true);
    for (int i = 3; i > 0; --i) { g.setColour (accent.withAlpha (0.12f)); g.strokePath (val, juce::PathStrokeType (4.f + i * 4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.setColour (accent); g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Point<float> tip (c.x + r*0.55f * std::sin (ang), c.y - r*0.55f * std::cos (ang));
    g.drawLine ({ c.getPointOnCircumference (r*0.2f, ang), tip }, 2.5f);
    g.fillEllipse (tip.x - 3, tip.y - 3, 6, 6);
}

void NeonLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.f);
    auto accent = b.findColour (juce::TextButton::buttonOnColourId);
    if (b.getToggleState()) { g.setColour (accent.withAlpha (0.25f)); g.fillRoundedRectangle (r.expanded (2), 6); g.setColour (accent); g.fillRoundedRectangle (r, 5); }
    else { g.setColour (col::panel.brighter (over ? 0.3f : 0.1f)); g.fillRoundedRectangle (r, 5); g.setColour (accent.withAlpha (0.4f)); g.drawRoundedRectangle (r, 5, 1.f); }
}

static const char* ids[]   = { "attack","release","sens","gate","depth","cutoff","track","reso","hp","width","noise","dry" };
static const char* names[] = { "ATTACK","RELEASE","SENS","GATE","DEPTH","CUTOFF","FLT FOLLOW","RESO","LOW CUT","WIDTH","NOISE","DRY" };

NoiseFollowEditor::NoiseFollowEditor (NoiseFollowProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 16);
        k.s.setNumDecimalPlacesToDisplay (1);
        k.s.setColour (juce::Slider::rotarySliderFillColourId, i < 5 ? col::pink : i < 9 ? col::cyan : col::lime);
        k.l.setText (names[i], juce::dontSendNotification); k.l.setJustificationType (juce::Justification::centred);
        k.l.setFont (juce::FontOptions (11.f, juce::Font::bold));
        addAndMakeVisible (k.s); addAndMakeVisible (k.l);
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.s);
        k.s.textFromValueFunction = [] (double v) { return juce::String (v, std::abs (v) >= 100.0 ? 0 : 1); };
        k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8e4ff));
    }
    knobs[2].s.setTextValueSuffix (" dB"); knobs[3].s.setTextValueSuffix (" dB"); knobs[10].s.setTextValueSuffix (" dB"); knobs[11].s.setTextValueSuffix (" dB");
    knobs[0].s.setTextValueSuffix (" ms"); knobs[1].s.setTextValueSuffix (" ms");
    knobs[5].s.setTextValueSuffix (" Hz"); knobs[8].s.setTextValueSuffix (" Hz");
    for (auto& k : knobs) { k.s.lookAndFeelChanged(); k.s.updateText(); }

    auto* typeParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("type"));
    for (int i = 0; i < typeParam->choices.size(); ++i)
    {
        auto* b = typeButtons.add (new juce::TextButton (typeParam->choices[i].toUpperCase()));
        b->setColour (juce::TextButton::buttonOnColourId, col::pink);
        b->setClickingTogglesState (false);
        b->onClick = [this, i, typeParam] { typeParam->beginChangeGesture(); *typeParam = i; typeParam->endChangeGesture(); updateTypeButtons(); };
        addAndMakeVisible (b);
    }
    scButton.setClickingTogglesState (true);
    scButton.setColour (juce::TextButton::buttonOnColourId, col::lime);
    addAndMakeVisible (scButton);
    scAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "source", scButton);

    for (int i = 0; i < 120; ++i) particles.push_back ({ rnd.nextFloat(), rnd.nextFloat() });
    setSize (760, 540);
    updateTypeButtons();
    startTimerHz (60);
}

NoiseFollowEditor::~NoiseFollowEditor() { setLookAndFeel (nullptr); }

void NoiseFollowEditor::updateTypeButtons()
{
    int t = (int) proc.apvts.getRawParameterValue ("type")->load();
    for (int i = 0; i < typeButtons.size(); ++i) typeButtons[i]->setToggleState (i == t, juce::dontSendNotification);
}

void NoiseFollowEditor::timerCallback() { phase += 0.02f; updateTypeButtons(); repaint (scopeArea.expanded (10)); }

void NoiseFollowEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    // grid backdrop
    g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (int x = 0; x < getWidth(); x += 20) g.drawVerticalLine (x, 0, (float) getHeight());
    for (int y = 0; y < getHeight(); y += 20) g.drawHorizontalLine (y, 0, (float) getWidth());

    // title
    g.setFont (juce::FontOptions (30.f, juce::Font::bold));
    juce::ColourGradient tg (col::pink, 24, 0, col::cyan, 300, 0, false);
    g.setGradientFill (tg); g.drawText ("NOISEFOLLOW", 24, 14, 400, 36, juce::Justification::left);
    g.setColour (col::dim); g.setFont (juce::FontOptions (11.f));
    g.drawText ("ENVELOPE-LOCKED NOISE ENGINE", 26, 46, 400, 14, juce::Justification::left);

    // section panels
    auto panelAt = [&] (juce::Rectangle<int> r, juce::Colour c, const char* t)
    {
        g.setColour (col::panel); g.fillRoundedRectangle (r.toFloat(), 10);
        g.setColour (c.withAlpha (0.35f)); g.drawRoundedRectangle (r.toFloat(), 10, 1.f);
        g.setColour (c); g.setFont (juce::FontOptions (10.f, juce::Font::bold));
        g.drawText (t, r.getX() + 12, r.getY() + 6, 200, 12, juce::Justification::left);
    };
    panelAt ({ 16, 300, 352, 226 }, col::pink, "FOLLOWER");
    panelAt ({ 376, 300, 220, 226 }, col::cyan, "FILTER");
    panelAt ({ 604, 300, 140, 226 }, col::lime, "OUTPUT");

    // scope
    auto s = scopeArea.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (s, 10);
    g.reduceClipRegion (scopeArea);
    const int N = NoiseFollowProcessor::scopeSize, w0 = proc.scopeWrite.load();
    juce::Path envP, noiseP;
    for (int i = 0; i < N; ++i)
    {
        auto idx = (size_t) ((w0 + i) % N);
        float x = s.getX() + s.getWidth() * (float) i / (N - 1);
        float e = juce::jlimit (0.f, 1.f, proc.envScope[idx].load());
        float nz = juce::jlimit (0.f, 1.f, proc.noiseScope[idx].load() * 2.f);
        float cy = s.getCentreY();
        // noise as mirrored jittery bars
        float j = nz * s.getHeight() * 0.45f * (0.6f + 0.4f * rnd.nextFloat());
        g.setColour (col::cyan.withAlpha (0.35f)); g.drawVerticalLine ((int) x, cy - j, cy + j);
        float ey = s.getBottom() - 8 - e * (s.getHeight() - 16);
        if (i == 0) envP.startNewSubPath (x, ey); else envP.lineTo (x, ey);
    }
    for (int k = 4; k > 0; --k) { g.setColour (col::pink.withAlpha (0.1f)); g.strokePath (envP, juce::PathStrokeType ((float) k * 3.f)); }
    g.setColour (col::pink); g.strokePath (envP, juce::PathStrokeType (2.f));

    // particles reacting to envelope
    float e = juce::jlimit (0.f, 1.f, proc.currentEnv.load());
    for (auto& p : particles)
    {
        p.x += 0.002f + e * 0.02f * rnd.nextFloat(); if (p.x > 1) { p.x = 0; p.y = rnd.nextFloat(); }
        float px = s.getX() + p.x * s.getWidth(), py = s.getY() + p.y * s.getHeight() + (rnd.nextFloat() - 0.5f) * e * 20.f;
        g.setColour ((p.y > 0.5f ? col::cyan : col::lime).withAlpha (0.2f + 0.7f * e));
        g.fillEllipse (px, py, 1.5f + e * 2.5f, 1.5f + e * 2.5f);
    }
    g.setColour (col::pink.withAlpha (0.4f)); g.drawRoundedRectangle (s.reduced (0.5f), 10, 1.f);
    g.setColour (col::dim); g.setFont (juce::FontOptions (10.f));
    g.drawText ("ENV", (int) s.getX() + 10, (int) s.getY() + 8, 40, 12, juce::Justification::left);
}

void NoiseFollowEditor::resized()
{
    scopeArea = { 16, 70, 728, 180 };
    int bw = 80;
    for (int i = 0; i < typeButtons.size(); ++i) typeButtons[i]->setBounds (16 + i * (bw + 4), 258, bw, 30);
    scButton.setBounds (744 - 110, 258, 110, 30);
    auto place = [&] (int k, int x, int y) { knobs[(size_t) k].l.setBounds (x - 4, y, 74, 14); knobs[(size_t) k].s.setBounds (x, y + 14, 66, 82); };
    int x = 26;
    place (0, x, 320); place (1, x + 82, 320); place (2, x + 164, 320); place (3, x + 246, 320); place (4, x + 123, 422);
    place (5, 386, 320); place (6, 456, 320); place (7, 526, 320); place (8, 456, 422);
    place (10, 606, 320); place (11, 672, 320); place (9, 639, 422);
}
