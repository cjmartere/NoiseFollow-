#include "PluginEditor.h"

namespace ui {
    const juce::Colour bgTop  { 0xff121216 };
    const juce::Colour bgBot  { 0xff070709 };
    const juce::Colour panel  { 0xff131318 };
    const juce::Colour well   { 0xff050507 };
    const juce::Colour dialHi { 0xff25252e };
    const juce::Colour dialLo { 0xff131318 };
    const juce::Colour border { 0xff2a2a35 };
    const juce::Colour white  { 0xfffafafc };
    const juce::Colour silver { 0xffc6c6d0 };
    const juce::Colour muted  { 0xff757584 };
    const juce::Colour track  { 0xff262630 };
    // Restraint micro-accent: surgical signal LED only
    const juce::Colour signal { 0xffff4a2a };
}

MonoProLook::MonoProLook()
{
    setColour (juce::Label::textColourId, ui::muted);
    setColour (juce::Slider::textBoxTextColourId, ui::silver);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, ui::silver);
    setColour (juce::TextButton::textColourOnId, ui::bgBot);
}

juce::Font MonoProLook::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (10.f, juce::Font::bold));
}

void MonoProLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.5f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool hot = s.isMouseOverOrDragging();

    // Precision 17-tick hardware scale
    const int numTicks = 17;
    for (int t = 0; t < numTicks; ++t)
    {
        const float frac = (float) t / (float) (numTicks - 1);
        const float ta = a0 + frac * (a1 - a0);
        const bool lit = frac <= pos + 0.004f;
        const bool major = (t == 0 || t == 8 || t == 16);
        auto pOut = c.getPointOnCircumference (r * 1.00f, ta);
        auto pIn  = c.getPointOnCircumference (r * (major ? 0.87f : 0.92f), ta);
        g.setColour (lit ? ui::white.withAlpha (hot ? 0.95f : 0.72f) : ui::white.withAlpha (0.11f));
        g.drawLine ({ pIn, pOut }, major ? 1.4f : 0.95f);
    }

    // Track arc
    juce::Path trk;
    trk.addCentredArc (c.x, c.y, r * 0.78f, r * 0.78f, 0.f, a0, a1, true);
    g.setColour (ui::track);
    g.strokePath (trk, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active crisp white arc
    juce::Path val;
    val.addCentredArc (c.x, c.y, r * 0.78f, r * 0.78f, 0.f, a0, ang, true);
    if (hot)
    {
        g.setColour (ui::white.withAlpha (0.20f));
        g.strokePath (val, juce::PathStrokeType (5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (ui::white);
    g.strokePath (val, juce::PathStrokeType (2.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Sculpted metallic dial cap
    const float capR = r * 0.60f;
    juce::ColourGradient capGrad (ui::dialHi, c.x, c.y - capR, ui::dialLo, c.x, c.y + capR, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.f, capR * 2.f);

    g.setColour (hot ? ui::white.withAlpha (0.65f) : ui::white.withAlpha (0.15f));
    g.drawEllipse (c.x - capR, c.y - capR, capR * 2.f, capR * 2.f, 1.f);

    // Precision pointer notch
    auto p0 = c.getPointOnCircumference (capR * 0.22f, ang);
    auto p1 = c.getPointOnCircumference (capR * 0.88f, ang);
    g.setColour (hot ? ui::signal : ui::white);
    g.drawLine ({ p0, p1 }, 2.1f);
}

void MonoProLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    if (b.getToggleState())
    {
        g.setColour (ui::white);
        g.fillRoundedRectangle (r, 3.5f);
    }
    else
    {
        juce::ColourGradient grad (over ? ui::dialHi : ui::panel.brighter (0.05f), r.getX(), r.getY(),
                                   down ? ui::border : ui::panel.darker (0.14f), r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 3.5f);
        g.setColour (over ? ui::silver.withAlpha (0.6f) : ui::border);
        g.drawRoundedRectangle (r, 3.5f, 1.f);
    }
}

struct KnobSpec { const char* id; const char* name; int tab; };

static const KnobSpec kSpecs[38] = {
    // Tab 0: MAIN (0..13)
    { "pitch",      "PITCH",      0 },
    { "keytrack",   "PITCH TRK",  0 },
    { "color",      "TONE",       0 },

    { "attack",     "ATTACK",     0 },
    { "release",    "RELEASE",    0 },
    { "sens",       "SENS",       0 },
    { "gate",       "GATE",       0 },
    { "glue",       "GLUE",       0 },
    { "spectral",   "SPECTRAL",   0 },
    { "depth",      "FOLLOW",     0 },

    { "cutoff",     "CUTOFF",     0 },
    { "track",      "FLT FOLLOW", 0 },
    { "bright",     "BRIGHTNESS", 0 },
    { "reso",       "RESO",       0 },

    // Tab 1: LFO (14..19)
    { "lfoDiv",     "SYNC RATE",  1 },
    { "lfoHz",      "RATE HZ",    1 },
    { "lfoPhase",   "PHASE",      1 },
    { "lfoAmp",     "-> AMP",     1 },
    { "lfoFlt",     "-> FILTER",  1 },
    { "lfoPitch",   "-> PITCH",   1 },

    // Tab 2: DISTORTION (20..22)
    { "distDrive",  "DRIVE",      2 },
    { "distTone",   "TONE",       2 },
    { "distMix",    "MIX",        2 },

    // Tab 3: EQ (23..30)
    { "hp",         "HP FREQ",    3 },
    { "eqLowFreq",  "LOW FREQ",   3 },
    { "eqLowGain",  "LOW GAIN",   3 },
    { "eqMidFreq",  "MID FREQ",   3 },
    { "eqMidGain",  "MID GAIN",   3 },
    { "eqMidQ",     "MID Q",      3 },
    { "eqHighFreq", "HI FREQ",    3 },
    { "eqHighGain", "HI GAIN",    3 },

    // Tab 4: STEREO (31..35)
    { "width",      "WIDTH",      4 },
    { "haas",       "HAAS",       4 },
    { "monoBass",   "MONO <",     4 },
    { "spread",     "SPREAD",     4 },
    { "pan",        "PAN",        4 },

    // Always visible: OUTPUT (36..37)
    { "noise",      "NOISE",     -1 },
    { "dry",        "DRY",       -1 }
};

NoiseFollowEditor::NoiseFollowEditor (NoiseFollowProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);

    auto pctFmt = [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; };
    auto signedPctFmt = [] (double v) {
        const int iv = juce::roundToInt (v);
        return (iv > 0 ? "+" : "") + juce::String (iv) + "%";
    };
    auto stFmt = [] (double v) {
        return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " st";
    };
    auto msFmt = [] (double v) { return juce::String (v, v >= 100.0 ? 0 : 1) + " ms"; };
    auto dbFmt = [] (double v) { return juce::String (v, 1) + " dB"; };
    auto signedDbFmt = [] (double v) {
        return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB";
    };
    auto hzFmt = [] (double v) {
        return v >= 1000.0 ? (juce::String (v / 1000.0, 1) + " kHz")
                           : (juce::String (juce::roundToInt (v)) + " Hz");
    };
    auto panFmt = [] (double v) {
        const int iv = juce::roundToInt (v);
        if (iv == 0) return juce::String ("C");
        return iv < 0 ? (juce::String (-iv) + "% L") : (juce::String (iv) + "% R");
    };

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.tab = kSpecs[i].tab;
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 15);
        k.l.setText (kSpecs[i].name, juce::dontSendNotification);
        k.l.setJustificationType (juce::Justification::centred);
        k.l.setFont (juce::FontOptions (9.f, juce::Font::bold));
        k.l.setColour (juce::Label::textColourId, ui::muted);
        addAndMakeVisible (k.s);
        addAndMakeVisible (k.l);
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, kSpecs[i].id, k.s);

        k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxTextColourId, ui::silver);
    }

    knobs[0].s.textFromValueFunction  = stFmt;
    knobs[1].s.textFromValueFunction  = pctFmt;
    knobs[2].s.textFromValueFunction  = signedPctFmt;

    knobs[3].s.textFromValueFunction  = msFmt;
    knobs[4].s.textFromValueFunction  = msFmt;
    knobs[5].s.textFromValueFunction  = dbFmt;
    knobs[6].s.textFromValueFunction  = dbFmt;
    knobs[7].s.textFromValueFunction  = pctFmt;
    knobs[8].s.textFromValueFunction  = pctFmt;
    knobs[9].s.textFromValueFunction  = pctFmt;

    knobs[10].s.textFromValueFunction = hzFmt;
    knobs[11].s.textFromValueFunction = signedPctFmt;
    knobs[12].s.textFromValueFunction = pctFmt;
    knobs[13].s.textFromValueFunction = [] (double v) { return juce::String (v, 1); };

    // LFO
    static const char* divNames[9] = { "1/32", "1/16", "1/16T", "1/8", "1/8T", "1/4", "1/2", "1 BAR", "2 BAR" };
    knobs[14].s.textFromValueFunction = [] (double v) { return juce::String (divNames[juce::jlimit (0, 8, juce::roundToInt (v))]); };
    knobs[15].s.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " Hz"; };
    knobs[16].s.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " deg"; };
    knobs[17].s.textFromValueFunction = pctFmt;
    knobs[18].s.textFromValueFunction = signedPctFmt;
    knobs[19].s.textFromValueFunction = stFmt;

    // Distortion
    knobs[20].s.textFromValueFunction = pctFmt;
    knobs[21].s.textFromValueFunction = hzFmt;
    knobs[22].s.textFromValueFunction = pctFmt;

    // EQ
    knobs[23].s.textFromValueFunction = hzFmt;
    knobs[24].s.textFromValueFunction = hzFmt;
    knobs[25].s.textFromValueFunction = signedDbFmt;
    knobs[26].s.textFromValueFunction = hzFmt;
    knobs[27].s.textFromValueFunction = signedDbFmt;
    knobs[28].s.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    knobs[29].s.textFromValueFunction = hzFmt;
    knobs[30].s.textFromValueFunction = signedDbFmt;

    // Stereo
    knobs[31].s.textFromValueFunction = pctFmt;
    knobs[32].s.textFromValueFunction = msFmt;
    knobs[33].s.textFromValueFunction = hzFmt;
    knobs[34].s.textFromValueFunction = pctFmt;
    knobs[35].s.textFromValueFunction = panFmt;

    // Output
    knobs[36].s.textFromValueFunction = dbFmt;
    knobs[37].s.textFromValueFunction = dbFmt;

    for (auto& k : knobs) k.s.updateText();

    // Noise type buttons
    auto* typeParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("type"));
    for (int i = 0; i < typeParam->choices.size(); ++i)
    {
        auto* b = typeButtons.add (new juce::TextButton (typeParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, typeParam] {
            typeParam->beginChangeGesture(); *typeParam = i; typeParam->endChangeGesture();
            updateChoiceButtons();
            if (i == 6 && ! proc.hasLoadedSample()) openSampleChooser();
        };
        addAndMakeVisible (b);
    }

    // Detector Band buttons (Full / Mid+Hi / Highs / Sub)
    auto* detParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("detMode"));
    for (int i = 0; i < detParam->choices.size(); ++i)
    {
        auto* b = detButtons.add (new juce::TextButton (detParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, detParam] {
            detParam->beginChangeGesture(); *detParam = i; detParam->endChangeGesture();
            updateChoiceButtons();
        };
        addAndMakeVisible (b);
    }

    // 5 Studio Rack tabs
    const char* tabNames[5] = { "MAIN", "LFO", "DISTORTION", "EQ", "STEREO" };
    for (int i = 0; i < 5; ++i)
    {
        auto* b = tabButtons.add (new juce::TextButton (tabNames[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { setActiveTab (i); };
        addAndMakeVisible (b);
    }

    // LFO shape buttons
    auto* lfoShParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("lfoShape"));
    for (int i = 0; i < lfoShParam->choices.size(); ++i)
    {
        auto* b = lfoShapeButtons.add (new juce::TextButton (lfoShParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, lfoShParam] {
            lfoShParam->beginChangeGesture(); *lfoShParam = i; lfoShParam->endChangeGesture();
            updateChoiceButtons();
            repaint (rackArea);
        };
        addAndMakeVisible (b);
    }

    // Distortion mode buttons
    auto* distParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("distMode"));
    for (int i = 0; i < distParam->choices.size(); ++i)
    {
        auto* b = distButtons.add (new juce::TextButton (distParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, distParam] {
            distParam->beginChangeGesture(); *distParam = i; distParam->endChangeGesture();
            updateChoiceButtons();
            repaint (rackArea);
        };
        addAndMakeVisible (b);
    }

    audioPitchButton.setClickingTogglesState (true);
    addAndMakeVisible (audioPitchButton);
    audioPitchAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "audioPitch", audioPitchButton);

    importButton.onClick = [this] { openSampleChooser(); };
    addAndMakeVisible (importButton);

    scButton.setClickingTogglesState (true);
    addAndMakeVisible (scButton);
    scAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "source", scButton);

    lfoSyncButton.setClickingTogglesState (true);
    lfoSyncButton.onClick = [this] { setActiveTab (activeTab); };
    addAndMakeVisible (lfoSyncButton);
    lfoSyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "lfoSync", lfoSyncButton);

    soloButton.setClickingTogglesState (true);
    addAndMakeVisible (soloButton);
    soloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "solo", soloButton);

    for (int i = 0; i < 120; ++i)
        particles.push_back ({ rnd.nextFloat(), rnd.nextFloat() });

    setSize (920, 620);
    setActiveTab (0);
    updateChoiceButtons();
    startTimerHz (60);
}

NoiseFollowEditor::~NoiseFollowEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void NoiseFollowEditor::setActiveTab (int tab)
{
    activeTab = juce::jlimit (0, 4, tab);
    for (int i = 0; i < tabButtons.size(); ++i)
        tabButtons[i]->setToggleState (i == activeTab, juce::dontSendNotification);

    const bool syncOn = proc.apvts.getRawParameterValue ("lfoSync")->load() > 0.5f;

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        bool vis = (knobs[i].tab == -1 || knobs[i].tab == activeTab);
        if (activeTab == 1 && i == 14) vis = syncOn;
        if (activeTab == 1 && i == 15) vis = ! syncOn;
        knobs[i].s.setVisible (vis);
        knobs[i].l.setVisible (vis);
    }

    for (auto* b : detButtons)      b->setVisible (activeTab == 0);
    for (auto* b : lfoShapeButtons) b->setVisible (activeTab == 1);
    lfoSyncButton.setVisible (activeTab == 1);
    for (auto* b : distButtons)     b->setVisible (activeTab == 2);

    repaint();
}

void NoiseFollowEditor::openSampleChooser()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Import Noise / Texture Audio",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");

    const auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc) {
        auto f = fc.getResult();
        if (f.existsAsFile()) { proc.loadSampleFromFile (f); updateChoiceButtons(); repaint(); }
    });
}

bool NoiseFollowEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        auto ext = juce::File (f).getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".flac" || ext == ".mp3" || ext == ".ogg")
            return true;
    }
    return false;
}

void NoiseFollowEditor::fileDragEnter (const juce::StringArray&, int, int) { isDraggingFile = true; repaint(); }
void NoiseFollowEditor::fileDragExit (const juce::StringArray&)            { isDraggingFile = false; repaint(); }

void NoiseFollowEditor::filesDropped (const juce::StringArray& files, int, int)
{
    isDraggingFile = false;
    for (const auto& f : files)
        if (proc.loadSampleFromFile (juce::File (f))) break;
    updateChoiceButtons();
    repaint();
}

void NoiseFollowEditor::updateChoiceButtons()
{
    const int t = (int) proc.apvts.getRawParameterValue ("type")->load();
    for (int i = 0; i < typeButtons.size(); ++i) typeButtons[i]->setToggleState (i == t, juce::dontSendNotification);

    const int dm = (int) proc.apvts.getRawParameterValue ("detMode")->load();
    for (int i = 0; i < detButtons.size(); ++i) detButtons[i]->setToggleState (i == dm, juce::dontSendNotification);

    const int ls = (int) proc.apvts.getRawParameterValue ("lfoShape")->load();
    for (int i = 0; i < lfoShapeButtons.size(); ++i) lfoShapeButtons[i]->setToggleState (i == ls, juce::dontSendNotification);

    const int m = (int) proc.apvts.getRawParameterValue ("distMode")->load();
    for (int i = 0; i < distButtons.size(); ++i) distButtons[i]->setToggleState (i == m, juce::dontSendNotification);
}

// --- Interactive Pro-Q style EQ Node Helpers ---
juce::Point<float> NoiseFollowEditor::eqNodePos (int bandIdx, juce::Rectangle<float> r) const
{
    const double minF = 20.0, maxF = 20000.0;
    auto freqToX = [&] (double f) {
        const double norm = std::log (juce::jlimit (minF, maxF, f) / minF) / std::log (maxF / minF);
        return r.getX() + (float) norm * r.getWidth();
    };
    auto dbToY = [&] (float db) {
        return juce::jmap (juce::jlimit (-18.f, 18.f, db), 18.f, -18.f, r.getY() + 12.f, r.getBottom() - 14.f);
    };

    switch (bandIdx)
    {
        case 0: return { freqToX (proc.apvts.getRawParameterValue ("hp")->load()), dbToY (0.f) };
        case 1: return { freqToX (proc.apvts.getRawParameterValue ("eqLowFreq")->load()),
                         dbToY (proc.apvts.getRawParameterValue ("eqLowGain")->load()) };
        case 2: return { freqToX (proc.apvts.getRawParameterValue ("eqMidFreq")->load()),
                         dbToY (proc.apvts.getRawParameterValue ("eqMidGain")->load()) };
        default:return { freqToX (proc.apvts.getRawParameterValue ("eqHighFreq")->load()),
                         dbToY (proc.apvts.getRawParameterValue ("eqHighGain")->load()) };
    }
}

int NoiseFollowEditor::hitTestEqNode (juce::Point<float> pos) const
{
    if (activeTab != 3) return -1;
    auto r = eqVisArea.toFloat();
    if (! r.expanded (10.f).contains (pos)) return -1;

    int best = -1;
    float bestDist = 16.f;
    for (int i = 0; i < 4; ++i)
    {
        const float d = pos.getDistanceFrom (eqNodePos (i, r));
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

void NoiseFollowEditor::mouseMove (const juce::MouseEvent& e)
{
    const int hit = hitTestEqNode (e.position);
    if (hit != hoveredEqNode)
    {
        hoveredEqNode = hit;
        setMouseCursor (hit >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
        repaint (eqVisArea.expanded (4));
    }
}

void NoiseFollowEditor::mouseDown (const juce::MouseEvent& e)
{
    draggedEqNode = hitTestEqNode (e.position);
    if (draggedEqNode >= 0) repaint (eqVisArea.expanded (4));
}

void NoiseFollowEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (draggedEqNode < 0 || activeTab != 3) return;
    auto r = eqVisArea.toFloat();
    const double minF = 20.0, maxF = 20000.0;
    const double normX = juce::jlimit (0.0, 1.0, (double) (e.position.x - r.getX()) / (double) r.getWidth());
    const float freq = (float) (minF * std::pow (maxF / minF, normX));
    const float gain = juce::jlimit (-15.f, 15.f, juce::jmap (e.position.y, r.getY() + 12.f, r.getBottom() - 14.f, 18.f, -18.f));

    auto setParam = [&] (const char* id, float val) {
        if (auto* p = proc.apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (val));
    };

    if (draggedEqNode == 0)
        setParam ("hp", juce::jlimit (20.f, 2000.f, freq));
    else if (draggedEqNode == 1)
    {
        setParam ("eqLowFreq", juce::jlimit (40.f, 800.f, freq));
        setParam ("eqLowGain", gain);
    }
    else if (draggedEqNode == 2)
    {
        setParam ("eqMidFreq", juce::jlimit (150.f, 8000.f, freq));
        setParam ("eqMidGain", gain);
    }
    else if (draggedEqNode == 3)
    {
        setParam ("eqHighFreq", juce::jlimit (1500.f, 18000.f, freq));
        setParam ("eqHighGain", gain);
    }

    repaint (eqVisArea.expanded (4));
}

void NoiseFollowEditor::mouseUp (const juce::MouseEvent&)
{
    if (draggedEqNode >= 0) { draggedEqNode = -1; repaint (eqVisArea.expanded (4)); }
}

void NoiseFollowEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int hit = hitTestEqNode (e.position);
    if (hit <= 0) return;
    const char* gainId = (hit == 1) ? "eqLowGain" : (hit == 2) ? "eqMidGain" : "eqHighGain";
    if (auto* p = proc.apvts.getParameter (gainId))
        p->setValueNotifyingHost (p->convertTo0to1 (0.f));
    repaint (eqVisArea.expanded (4));
}

void NoiseFollowEditor::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (activeTab == 3 && (hoveredEqNode == 2 || draggedEqNode == 2))
    {
        if (auto* p = proc.apvts.getParameter ("eqMidQ"))
        {
            const float cur = proc.apvts.getRawParameterValue ("eqMidQ")->load();
            const float next = juce::jlimit (0.4f, 8.f, cur + w.deltaY * 1.5f);
            p->setValueNotifyingHost (p->convertTo0to1 (next));
            repaint (eqVisArea.expanded (4));
        }
    }
}

void NoiseFollowEditor::timerCallback()
{
    updateChoiceButtons();
    repaint (scopeArea.expanded (2));
    repaint (meterInArea.expanded (2));
    repaint (meterNzArea.expanded (2));
    if (activeTab == 1) repaint (lfoVisArea.expanded (2));
    else if (activeTab == 2) repaint (distVisArea.expanded (2));
    else if (activeTab == 3) repaint (eqVisArea.expanded (2));
    else if (activeTab == 4) repaint (stereoVisArea.expanded (2));
}

void NoiseFollowEditor::drawScope (juce::Graphics& g)
{
    auto s = scopeArea.toFloat();
    g.setColour (ui::well);
    g.fillRoundedRectangle (s, 8.f);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (scopeArea.reduced (1));

    // Precision architectural grid
    g.setColour (ui::white.withAlpha (0.032f));
    for (int gx = scopeArea.getX() + 36; gx < scopeArea.getRight(); gx += 36)
        g.drawVerticalLine (gx, s.getY(), s.getBottom());
    for (int gy = scopeArea.getY() + 28; gy < scopeArea.getBottom(); gy += 28)
        g.drawHorizontalLine (gy, s.getX(), s.getRight());
    g.setColour (ui::white.withAlpha (0.06f));
    g.drawHorizontalLine ((int) s.getCentreY(), s.getX(), s.getRight());

    // Live 8-band monochrome spectrum bars pulsing in background
    const float specBarW = s.getWidth() / (float) NoiseFollowProcessor::numSpecBands;
    for (int b = 0; b < NoiseFollowProcessor::numSpecBands; ++b)
    {
        const float lv = juce::jlimit (0.f, 1.f, proc.specBands[(size_t) b].load());
        const float bh = lv * (s.getHeight() - 34.f) * 0.85f;
        if (bh > 1.f)
        {
            juce::Rectangle<float> br (s.getX() + (float) b * specBarW + 4.f, s.getBottom() - bh, specBarW - 8.f, bh);
            g.setColour (ui::white.withAlpha (0.045f + 0.055f * lv));
            g.fillRect (br);
            g.setColour (ui::white.withAlpha (0.22f));
            g.fillRect (br.withHeight (1.5f));
        }
    }

    const float envNow    = juce::jlimit (0.f, 1.f, proc.currentEnv.load());
    const float brightNow = juce::jlimit (0.f, 1.f, proc.currentBright.load());

    // Reactive white grain particles
    for (auto& pt : particles)
    {
        pt.x += 0.0014f + (envNow * 0.016f + brightNow * 0.013f) * (0.35f + 0.65f * rnd.nextFloat());
        if (pt.x > 1.f) { pt.x = 0.f; pt.y = rnd.nextFloat(); }
        const float px = s.getX() + pt.x * s.getWidth();
        const float py = s.getY() + 28.f + pt.y * (s.getHeight() - 38.f) + (rnd.nextFloat() - 0.5f) * (envNow + brightNow) * 14.f;
        const float sz = 1.1f + (envNow + brightNow * 0.5f) * 1.9f;
        g.setColour (ui::white.withAlpha (0.07f + 0.55f * std::max (envNow, brightNow)));
        g.fillEllipse (px, py, sz, sz);
    }

    const int N = NoiseFollowProcessor::scopeSize;
    const int w0 = proc.scopeWrite.load();
    const float topPad = 28.f, botPad = 10.f;
    const float usableH = s.getHeight() - topPad - botPad;
    const float cy = s.getY() + topPad + usableH * 0.5f;

    juce::Path inLine, envLine, envFill;
    for (int i = 0; i < N; ++i)
    {
        const auto idx = (size_t) ((w0 + i) % N);
        const float x = s.getX() + s.getWidth() * (float) i / (float) (N - 1);
        const float e = juce::jlimit (0.f, 1.f, proc.envScope[idx].load());
        const float nz = juce::jlimit (0.f, 1.f, proc.noiseScope[idx].load() * 2.2f);
        const float inW = juce::jlimit (-1.f, 1.f, proc.inScope[idx].load());

        const float iy = cy - inW * usableH * 0.42f;
        if (i == 0) inLine.startNewSubPath (x, iy); else inLine.lineTo (x, iy);

        const float barH = nz * usableH * 0.46f * (0.65f + 0.35f * rnd.nextFloat());
        if (barH > 0.5f)
        {
            g.setColour (ui::white.withAlpha (0.30f));
            g.drawVerticalLine ((int) x, cy - barH, cy + barH);
        }

        const float ey = s.getBottom() - botPad - e * usableH;
        if (i == 0)
        {
            envLine.startNewSubPath (x, ey);
            envFill.startNewSubPath (x, s.getBottom() - botPad);
            envFill.lineTo (x, ey);
        }
        else { envLine.lineTo (x, ey); envFill.lineTo (x, ey); }
    }
    envFill.lineTo (s.getRight(), s.getBottom() - botPad);
    envFill.closeSubPath();

    g.setColour (ui::white.withAlpha (0.14f));
    g.strokePath (inLine, juce::PathStrokeType (1.2f));

    juce::ColourGradient fillGrad (ui::white.withAlpha (0.16f), 0.f, s.getY() + topPad,
                                   ui::white.withAlpha (0.0f), 0.f, s.getBottom(), false);
    g.setGradientFill (fillGrad);
    g.fillPath (envFill);

    g.setColour (ui::white);
    g.strokePath (envLine, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Top HUD telemetry bar
    g.setColour (ui::bgBot.withAlpha (0.86f));
    g.fillRect (s.getX(), s.getY(), s.getWidth(), 24.f);
    g.setColour (ui::border.withAlpha (0.8f));
    g.drawHorizontalLine ((int) s.getY() + 24, s.getX(), s.getRight());

    g.setFont (juce::FontOptions (9.2f, juce::Font::bold));

    g.setColour (ui::muted);
    g.drawText ("ENV", (int) s.getX() + 10, (int) s.getY() + 6, 26, 12, juce::Justification::left);
    juce::Rectangle<float> envBar (s.getX() + 36.f, s.getY() + 9.f, 54.f, 6.f);
    g.setColour (ui::track); g.fillRoundedRectangle (envBar, 2.f);
    g.setColour (ui::white); g.fillRoundedRectangle (envBar.withWidth (envBar.getWidth() * envNow), 2.f);

    g.setColour (ui::muted);
    g.drawText ("BRIGHT", (int) s.getX() + 104, (int) s.getY() + 6, 44, 12, juce::Justification::left);
    juce::Rectangle<float> brBar (s.getX() + 148.f, s.getY() + 9.f, 54.f, 6.f);
    g.setColour (ui::track);  g.fillRoundedRectangle (brBar, 2.f);
    g.setColour (ui::silver); g.fillRoundedRectangle (brBar.withWidth (brBar.getWidth() * brightNow), 2.f);

    const float modCut = proc.currentCutoff.load();
    const juce::String cutText = modCut >= 1000.f ? (juce::String (modCut / 1000.f, 1) + " kHz")
                                                  : (juce::String (juce::roundToInt (modCut)) + " Hz");
    g.setColour (ui::muted); g.drawText ("FILTER", (int) s.getX() + 216, (int) s.getY() + 6, 42, 12, juce::Justification::left);
    g.setColour (ui::white); g.drawText (cutText,  (int) s.getX() + 258, (int) s.getY() + 6, 56, 12, juce::Justification::left);

    const bool useAud = proc.apvts.getRawParameterValue ("audioPitch")->load() > 0.5f;
    juce::String pitchVal = "---";
    if (useAud)
    {
        const float hz = proc.detectedPitchHz.load();
        if (hz > 25.f)
        {
            const int mn = juce::roundToInt (69.0 + 12.0 * std::log2 ((double) hz / 440.0));
            pitchVal = juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, mn), true, true, 3)
                       + " " + juce::String (juce::roundToInt (hz)) + "Hz";
        }
    }
    else
    {
        const int note = proc.activeMidiNote.load();
        if (note >= 0) pitchVal = juce::MidiMessage::getMidiNoteName (note, true, true, 3);
    }

    g.setColour (ui::muted); g.drawText (useAud ? "PITCH" : "MIDI", (int) s.getX() + 330, (int) s.getY() + 6, 38, 12, juce::Justification::left);
    g.setColour (pitchVal != "---" ? ui::white : ui::silver);
    g.drawText (pitchVal, (int) s.getX() + 370, (int) s.getY() + 6, 84, 12, juce::Justification::left);

    // Active detector band badge
    static const char* detLabels[4] = { "FULL", "MID+HI", "HIGHS", "SUB" };
    const int dm = juce::jlimit (0, 3, (int) proc.apvts.getRawParameterValue ("detMode")->load());
    g.setColour (ui::muted); g.drawText ("BAND", (int) s.getX() + 462, (int) s.getY() + 6, 34, 12, juce::Justification::left);
    g.setColour (ui::white); g.drawText (detLabels[dm], (int) s.getX() + 498, (int) s.getY() + 6, 48, 12, juce::Justification::left);

    const bool sampleMode = ((int) proc.apvts.getRawParameterValue ("type")->load() == 6);
    const auto sName = proc.getLoadedSampleName();
    juce::String rightHud = sName.isNotEmpty() ? ((sampleMode ? "SAMPLE: " : "LOADED: ") + sName.toUpperCase())
                                               : "DROP AUDIO FILE ANYWHERE TO IMPORT";
    g.setColour (sampleMode && sName.isNotEmpty() ? ui::white : ui::muted);
    g.drawText (rightHud, (int) s.getX() + 556, (int) s.getY() + 6, (int) s.getWidth() - 568, 12, juce::Justification::right);
}

void NoiseFollowEditor::drawLfoVis (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (ui::well);
    g.fillRoundedRectangle (r, 6.f);

    g.setColour (ui::white.withAlpha (0.05f));
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX() + 6, r.getRight() - 6);
    g.drawVerticalLine ((int) r.getCentreX(), r.getY() + 6, r.getBottom() - 6);

    const int shape = (int) proc.apvts.getRawParameterValue ("lfoShape")->load();
    const float phOff = proc.apvts.getRawParameterValue ("lfoPhase")->load() / 360.f;
    const auto inner = r.reduced (12.f, 22.f);

    juce::Path wave;
    const int steps = 120;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        const float shMock = std::sin (std::floor ((t + phOff) * 8.f) * 3.7f);
        const float v = NoiseFollowProcessor::evalLfoShape (shape, t + phOff, shMock);
        const float px = inner.getX() + t * inner.getWidth();
        const float py = inner.getCentreY() - v * (inner.getHeight() * 0.45f);
        if (i == 0) wave.startNewSubPath (px, py); else wave.lineTo (px, py);
    }

    g.setColour (ui::white);
    g.strokePath (wave, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Live playhead dot in surgical signal orange
    const float curP = proc.currentLfoPhase.load();
    const float curV = proc.currentLfoVal.load();
    const float dotX = inner.getX() + curP * inner.getWidth();
    const float dotY = inner.getCentreY() - curV * (inner.getHeight() * 0.45f);
    g.setColour (ui::signal.withAlpha (0.35f));
    g.fillEllipse (dotX - 7.f, dotY - 7.f, 14.f, 14.f);
    g.setColour (ui::signal);
    g.fillEllipse (dotX - 3.5f, dotY - 3.5f, 7.f, 7.f);

    g.setColour (ui::muted);
    g.setFont (juce::FontOptions (9.f, juce::Font::bold));
    g.drawText ("LFO WAVEFORM", (int) r.getX() + 10, (int) r.getY() + 7, 140, 12, juce::Justification::left);

    g.setColour (ui::border);
    g.drawRoundedRectangle (r, 6.f, 1.f);
}

void NoiseFollowEditor::drawDistortionCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (ui::well);
    g.fillRoundedRectangle (r, 6.f);

    g.setColour (ui::white.withAlpha (0.06f));
    g.drawVerticalLine ((int) r.getCentreX(), r.getY() + 6, r.getBottom() - 6);
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX() + 6, r.getRight() - 6);
    g.setColour (ui::white.withAlpha (0.12f));
    g.drawLine (r.getX() + 10, r.getBottom() - 10, r.getRight() - 10, r.getY() + 10, 1.f);

    const int mode = (int) proc.apvts.getRawParameterValue ("distMode")->load();
    const float drv = proc.apvts.getRawParameterValue ("distDrive")->load() * 0.01f;
    const float mix = proc.apvts.getRawParameterValue ("distMix")->load() * 0.01f;

    juce::Path curve;
    const int steps = 120;
    const auto inner = r.reduced (10.f);
    for (int i = 0; i <= steps; ++i)
    {
        const float xn = -1.f + 2.f * (float) i / (float) steps;
        const float wet = NoiseFollowProcessor::shapeDistortion (xn, mode, drv);
        const float yn = juce::jlimit (-1.f, 1.f, xn * (1.f - mix) + wet * mix);
        const float px = inner.getX() + ((xn + 1.f) * 0.5f) * inner.getWidth();
        const float py = inner.getBottom() - ((yn + 1.f) * 0.5f) * inner.getHeight();
        if (i == 0) curve.startNewSubPath (px, py); else curve.lineTo (px, py);
    }

    g.setColour (ui::white);
    g.strokePath (curve, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (ui::muted);
    g.setFont (juce::FontOptions (9.f, juce::Font::bold));
    g.drawText ("TRANSFER CURVE", (int) r.getX() + 10, (int) r.getY() + 7, 140, 12, juce::Justification::left);

    g.setColour (ui::border);
    g.drawRoundedRectangle (r, 6.f, 1.f);
}

void NoiseFollowEditor::drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (ui::well);
    g.fillRoundedRectangle (r, 6.f);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r.toNearestInt().reduced (1));

    const double minF = 20.0, maxF = 20000.0;
    auto freqToX = [&] (double f) {
        const double norm = std::log (juce::jlimit (minF, maxF, f) / minF) / std::log (maxF / minF);
        return r.getX() + (float) norm * r.getWidth();
    };
    auto dbToY = [&] (float db) {
        return juce::jmap (juce::jlimit (-18.f, 18.f, db), 18.f, -18.f, r.getY() + 12.f, r.getBottom() - 14.f);
    };

    const double gridFreqs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    g.setColour (ui::white.withAlpha (0.045f));
    for (double gf : gridFreqs) g.drawVerticalLine ((int) freqToX (gf), r.getY(), r.getBottom());
    g.setColour (ui::white.withAlpha (0.09f));
    g.drawHorizontalLine ((int) dbToY (0.f), r.getX(), r.getRight());
    g.setColour (ui::white.withAlpha (0.035f));
    g.drawHorizontalLine ((int) dbToY (12.f), r.getX(), r.getRight());
    g.drawHorizontalLine ((int) dbToY (-12.f), r.getX(), r.getRight());

    juce::Path eqLine, eqFill;
    const int pts = 180;
    const float yZero = dbToY (0.f);
    for (int i = 0; i <= pts; ++i)
    {
        const double t = (double) i / (double) pts;
        const double f = minF * std::pow (maxF / minF, t);
        const float x = r.getX() + (float) t * r.getWidth();
        const float y = dbToY (proc.getEqMagnitudeDb (f));
        if (i == 0) { eqLine.startNewSubPath (x, y); eqFill.startNewSubPath (x, yZero); eqFill.lineTo (x, y); }
        else { eqLine.lineTo (x, y); eqFill.lineTo (x, y); }
    }
    eqFill.lineTo (r.getRight(), yZero);
    eqFill.closeSubPath();

    g.setColour (ui::white.withAlpha (0.11f));
    g.fillPath (eqFill);
    g.setColour (ui::white);
    g.strokePath (eqLine, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Interactive Pro-Q style draggable band nodes
    static const char* nodeTags[4] = { "HP", "L", "M", "H" };
    for (int b = 0; b < 4; ++b)
    {
        const auto pt = eqNodePos (b, r);
        const bool active = (b == draggedEqNode || b == hoveredEqNode);
        const float rad = active ? 8.f : 6.f;
        if (active)
        {
            g.setColour (ui::signal.withAlpha (0.30f));
            g.fillEllipse (pt.x - 13.f, pt.y - 13.f, 26.f, 26.f);
        }
        g.setColour (active ? ui::signal : ui::bgBot);
        g.fillEllipse (pt.x - rad, pt.y - rad, rad * 2.f, rad * 2.f);
        g.setColour (ui::white);
        g.drawEllipse (pt.x - rad, pt.y - rad, rad * 2.f, rad * 2.f, 1.6f);

        g.setColour (active ? ui::bgBot : ui::white);
        g.setFont (juce::FontOptions (7.5f, juce::Font::bold));
        g.drawText (nodeTags[b], (int) (pt.x - rad), (int) (pt.y - rad), (int) (rad * 2.f), (int) (rad * 2.f), juce::Justification::centred);
    }

    // Floating readout when dragging/hovering an EQ node
    const int showIdx = draggedEqNode >= 0 ? draggedEqNode : hoveredEqNode;
    if (showIdx >= 0)
    {
        float f = 0.f, gn = 0.f;
        if (showIdx == 0) { f = proc.apvts.getRawParameterValue ("hp")->load(); }
        else if (showIdx == 1) { f = proc.apvts.getRawParameterValue ("eqLowFreq")->load(); gn = proc.apvts.getRawParameterValue ("eqLowGain")->load(); }
        else if (showIdx == 2) { f = proc.apvts.getRawParameterValue ("eqMidFreq")->load(); gn = proc.apvts.getRawParameterValue ("eqMidGain")->load(); }
        else { f = proc.apvts.getRawParameterValue ("eqHighFreq")->load(); gn = proc.apvts.getRawParameterValue ("eqHighGain")->load(); }

        const juce::String fStr = f >= 1000.f ? (juce::String (f / 1000.f, 2) + " kHz") : (juce::String (juce::roundToInt (f)) + " Hz");
        juce::String tip = juce::String (nodeTags[showIdx]) + "  " + fStr;
        if (showIdx > 0) tip += "  " + juce::String (gn > 0.05f ? "+" : "") + juce::String (gn, 1) + " dB";
        if (showIdx == 2) tip += "  Q " + juce::String (proc.apvts.getRawParameterValue ("eqMidQ")->load(), 1);

        g.setColour (ui::panel.withAlpha (0.94f));
        g.fillRoundedRectangle (r.getRight() - 186.f, r.getY() + 6.f, 178.f, 18.f, 3.f);
        g.setColour (ui::white);
        g.setFont (juce::FontOptions (9.f, juce::Font::bold));
        g.drawText (tip, (int) r.getRight() - 182, (int) r.getY() + 6, 170, 18, juce::Justification::centred);
    }
    else
    {
        g.setColour (ui::muted);
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.drawText ("DRAG NODES TO SHAPE  /  SCROLL MID FOR Q  /  DOUBLE-CLICK RESET",
                    (int) r.getX() + 10, (int) r.getY() + 5, 420, 12, juce::Justification::left);
    }

    g.setColour (ui::muted);
    g.setFont (juce::FontOptions (8.5f));
    g.drawText ("100", (int) freqToX (100) - 12,   (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);
    g.drawText ("1k",  (int) freqToX (1000) - 12,  (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);
    g.drawText ("10k", (int) freqToX (10000) - 12, (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);

    g.setColour (ui::border);
    g.drawRoundedRectangle (r, 6.f, 1.f);
}

void NoiseFollowEditor::drawStereoScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (ui::well);
    g.fillRoundedRectangle (r, 6.f);

    auto scopeBox = r.withTrimmedBottom (28.f).reduced (8.f);
    const auto c = scopeBox.getCentre();
    const float rad = juce::jmin (scopeBox.getWidth(), scopeBox.getHeight()) * 0.46f;

    g.setColour (ui::white.withAlpha (0.06f));
    g.drawEllipse (c.x - rad, c.y - rad, rad * 2.f, rad * 2.f, 1.f);
    g.drawEllipse (c.x - rad * 0.5f, c.y - rad * 0.5f, rad, rad, 1.f);
    g.drawLine (c.x - rad * 0.707f, c.y - rad * 0.707f, c.x + rad * 0.707f, c.y + rad * 0.707f, 1.f);
    g.drawLine (c.x - rad * 0.707f, c.y + rad * 0.707f, c.x + rad * 0.707f, c.y - rad * 0.707f, 1.f);

    g.setColour (ui::muted);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText ("L", (int) (c.x - rad - 4), (int) (c.y - rad), 12, 12, juce::Justification::centred);
    g.drawText ("R", (int) (c.x + rad - 8), (int) (c.y - rad), 12, 12, juce::Justification::centred);
    g.drawText ("M", (int) (c.x - 6),       (int) (c.y - rad - 10), 12, 12, juce::Justification::centred);

    const int N = NoiseFollowProcessor::gonioSize;
    for (int i = 0; i < N; ++i)
    {
        const float l = proc.gonioL[(size_t) i].load();
        const float rv = proc.gonioR[(size_t) i].load();
        const float px = c.x + juce::jlimit (-1.f, 1.f, (rv - l) * 0.7071f) * rad;
        const float py = c.y - juce::jlimit (-1.f, 1.f, (rv + l) * 0.7071f) * rad;
        g.setColour (ui::white.withAlpha (0.50f));
        g.fillEllipse (px - 1.2f, py - 1.2f, 2.4f, 2.4f);
    }

    const float corr = juce::jlimit (-1.f, 1.f, proc.stereoCorrelation.load());
    auto bar = juce::Rectangle<float> (r.getX() + 26.f, r.getBottom() - 18.f, r.getWidth() - 52.f, 6.f);
    g.setColour (ui::track); g.fillRoundedRectangle (bar, 2.f);
    const float midX = bar.getCentreX();
    const float valX = midX + corr * (bar.getWidth() * 0.5f);
    g.setColour (corr < 0.f ? ui::signal : ui::white);
    g.fillRoundedRectangle (juce::Rectangle<float> (std::min (midX, valX), bar.getY(), std::abs (valX - midX), bar.getHeight()), 2.f);

    g.setColour (ui::muted);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText ("-1", (int) r.getX() + 6,      (int) bar.getY() - 3, 18, 12, juce::Justification::left);
    g.drawText ("+1", (int) r.getRight() - 24, (int) bar.getY() - 3, 18, 12, juce::Justification::right);

    g.setColour (ui::border);
    g.drawRoundedRectangle (r, 6.f, 1.f);
}

void NoiseFollowEditor::drawVerticalMeter (juce::Graphics& g, juce::Rectangle<float> r, float level, const char* label)
{
    auto bar = r.withTrimmedBottom (14.f);
    g.setColour (ui::well);
    g.fillRoundedRectangle (bar, 3.f);

    const int segs = 16;
    const float segGap = 2.f;
    const float segH = (bar.getHeight() - 6.f - segGap * (segs - 1)) / (float) segs;
    const int litSegs = juce::roundToInt (juce::jlimit (0.f, 1.f, level) * (float) segs);

    for (int s = 0; s < segs; ++s)
    {
        const float y = bar.getBottom() - 3.f - (float) (s + 1) * segH - (float) s * segGap;
        const bool lit = s < litSegs;
        if (lit) g.setColour (s >= segs - 2 ? ui::signal : ui::white);
        else     g.setColour (ui::white.withAlpha (0.07f));
        g.fillRect (bar.getX() + 3.f, y, bar.getWidth() - 6.f, segH);
    }

    g.setColour (ui::muted);
    g.setFont (juce::FontOptions (8.f, juce::Font::bold));
    g.drawText (label, (int) r.getX() - 4, (int) bar.getBottom() + 2, (int) r.getWidth() + 8, 12, juce::Justification::centred);
}

void NoiseFollowEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient bgGrad (ui::bgTop, 0.f, 0.f, ui::bgBot, 0.f, (float) getHeight(), false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    // Header
    g.setColour (ui::white);
    g.setFont (juce::FontOptions (22.f, juce::Font::bold));
    g.drawText ("NOISEFOLLOW", 18, 12, 185, 24, juce::Justification::left);

    // Inverted stark white V5 pill + surgical signal dot
    juce::Rectangle<float> badge (182.f, 16.f, 34.f, 16.f);
    g.setColour (ui::white);
    g.fillRoundedRectangle (badge, 3.f);
    g.setColour (ui::bgBot);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("V5", badge.toNearestInt().translated (3, 0), juce::Justification::centred);
    g.setColour (ui::signal);
    g.fillEllipse (badge.getX() + 5.f, badge.getCentreY() - 2.5f, 5.f, 5.f);

    g.setColour (ui::muted);
    g.setFont (juce::FontOptions (9.8f));
    g.drawText ("ADAPTIVE SPECTRAL NOISE & TEXTURE ENGINE", 18, 37, 340, 14, juce::Justification::left);

    drawScope (g);
    g.setColour (ui::border);
    g.drawRoundedRectangle (scopeArea.toFloat(), 8.f, 1.f);

    // Bold monochrome card with stark white header pill
    auto drawCard = [&] (juce::Rectangle<int> r, const char* title)
    {
        auto rf = r.toFloat();
        juce::ColourGradient cg (ui::panel.brighter (0.04f), rf.getX(), rf.getY(),
                                 ui::panel.darker (0.16f), rf.getX(), rf.getBottom(), false);
        g.setGradientFill (cg);
        g.fillRoundedRectangle (rf, 8.f);
        g.setColour (ui::border);
        g.drawRoundedRectangle (rf, 8.f, 1.f);
        g.setColour (ui::white.withAlpha (0.07f));
        g.drawHorizontalLine (r.getY() + 1, rf.getX() + 10.f, rf.getRight() - 10.f);

        // High-contrast inverted white section tag
        const int tagW = std::min (r.getWidth() - 24, (int) (std::strlen (title) * 7 + 16));
        juce::Rectangle<float> tag (rf.getX() + 10.f, rf.getY() + 8.f, (float) tagW, 15.f);
        g.setColour (ui::white);
        g.fillRoundedRectangle (tag, 3.f);
        g.setColour (ui::bgBot);
        g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
        g.drawText (title, tag.toNearestInt(), juce::Justification::centred);
    };

    drawCard ({ 752, 286, 150, 316 }, "OUTPUT");
    drawVerticalMeter (g, meterInArea.toFloat(), proc.inMeterLevel.load(),    "IN");
    drawVerticalMeter (g, meterNzArea.toFloat(), proc.noiseMeterLevel.load(), "NZ");

    if (activeTab == 0)
    {
        drawCard ({ 18,  324, 170, 278 }, "NOISE");
        drawCard ({ 198, 324, 326, 278 }, "FOLLOWER");
        drawCard ({ 534, 324, 208, 278 }, "FILTER");
    }
    else if (activeTab == 1)
    {
        drawCard (rackArea, "LFO MODULATOR");
        drawLfoVis (g, lfoVisArea.toFloat());
    }
    else if (activeTab == 2)
    {
        drawCard (rackArea, "DISTORTION");
        drawDistortionCurve (g, distVisArea.toFloat());
    }
    else if (activeTab == 3)
    {
        drawCard (rackArea, "PARAMETRIC EQ");
        drawEqCurve (g, eqVisArea.toFloat());
    }
    else if (activeTab == 4)
    {
        drawCard (rackArea, "STEREO WIDTH");
        drawStereoScope (g, stereoVisArea.toFloat());
    }
}

void NoiseFollowEditor::paintOverChildren (juce::Graphics& g)
{
    auto drawTabLed = [&] (int tabIdx, bool isActive)
    {
        if (! isActive || tabIdx >= tabButtons.size()) return;
        auto b = tabButtons[tabIdx]->getBounds();
        g.setColour (ui::signal);
        g.fillEllipse ((float) b.getRight() - 12.f, (float) b.getCentreY() - 2.5f, 5.f, 5.f);
    };

    const bool lfoOn  = proc.apvts.getRawParameterValue ("lfoAmp")->load() > 0.5f
                        || std::abs (proc.apvts.getRawParameterValue ("lfoFlt")->load()) > 0.5f
                        || std::abs (proc.apvts.getRawParameterValue ("lfoPitch")->load()) > 0.1f;
    const bool distOn = proc.apvts.getRawParameterValue ("distDrive")->load() > 0.5f;
    const bool eqOn   = std::abs (proc.apvts.getRawParameterValue ("eqLowGain")->load()) > 0.1f
                        || std::abs (proc.apvts.getRawParameterValue ("eqMidGain")->load()) > 0.1f
                        || std::abs (proc.apvts.getRawParameterValue ("eqHighGain")->load()) > 0.1f
                        || proc.apvts.getRawParameterValue ("hp")->load() > 25.f;
    const bool stOn   = std::abs (proc.apvts.getRawParameterValue ("width")->load() - 100.f) > 1.f
                        || proc.apvts.getRawParameterValue ("haas")->load() > 0.1f;

    drawTabLed (1, lfoOn);
    drawTabLed (2, distOn);
    drawTabLed (3, eqOn);
    drawTabLed (4, stOn);

    if (! isDraggingFile) return;

    g.setColour (ui::bgBot.withAlpha (0.88f));
    g.fillAll();

    auto r = getLocalBounds().toFloat().reduced (28.f);
    g.setColour (ui::white);
    float dashes[] = { 8.f, 6.f };
    juce::Path p;
    p.addRoundedRectangle (r, 10.f);
    juce::PathStrokeType (2.f).createDashedStroke (p, p, dashes, 2);
    g.strokePath (p, juce::PathStrokeType (2.f));

    g.setFont (juce::FontOptions (20.f, juce::Font::bold));
    g.drawText ("DROP AUDIO FILE TO IMPORT", getLocalBounds(), juce::Justification::centred);
}

void NoiseFollowEditor::resized()
{
    // Header controls
    scButton.setBounds         (902 - 92, 16, 92, 28);
    importButton.setBounds     (902 - 92 - 8 - 108, 16, 108, 28);
    audioPitchButton.setBounds (902 - 92 - 8 - 108 - 8 - 104, 16, 104, 28);

    // Top scope
    scopeArea = { 18, 58, 884, 178 };

    // 7 Noise type buttons
    const int nTypes = typeButtons.size();
    const int gap = 6;
    const int bw = (884 - gap * (nTypes - 1)) / nTypes;
    for (int i = 0; i < nTypes; ++i)
    {
        const int x = 18 + i * (bw + gap);
        const int w = (i == nTypes - 1) ? (18 + 884 - x) : bw;
        typeButtons[i]->setBounds (x, 246, w, 28);
    }

    // 5 Rack tabs (x=18..742, width 724)
    const int tw = (724 - 4 * 6) / 5;
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * (tw + 6);
        const int w = (i == 4) ? (742 - x) : tw;
        tabButtons[i]->setBounds (x, 286, w, 30);
    }

    rackArea = { 18, 324, 724, 278 };

    auto place = [&] (int idx, int x, int y, int w = 76, int h = 84)
    {
        knobs[(size_t) idx].l.setBounds (x, y, w, 13);
        knobs[(size_t) idx].s.setBounds (x, y + 13, w, h);
    };

    // Tab 0: MAIN
    // NOISE (18..188)
    place (0, 26,  364); place (1, 106, 364);
    place (2, 66,  478);

    // FOLLOWER (198..524): 4-way Band Mode selector at top + 4 top / 3 bottom knobs
    const int detW = (212 - 3 * 4) / 4;
    for (int i = 0; i < detButtons.size(); ++i)
        detButtons[i]->setBounds (302 + i * (detW + 4), 332, detW, 20);

    place (3, 206, 364); place (4, 284, 364); place (5, 362, 364); place (6, 440, 364);
    place (7, 242, 478); place (8, 324, 478); place (9, 406, 478);

    // FILTER (534..742)
    place (10, 548, 364, 84, 84); place (11, 642, 364, 84, 84);
    place (12, 548, 478, 84, 84); place (13, 642, 478, 84, 84);

    // Tab 1: LFO
    lfoVisArea = { 32, 360, 258, 224 };
    const int nSh = lfoShapeButtons.size();
    const int sw = (348 - (nSh - 1) * 5) / nSh;
    for (int i = 0; i < nSh; ++i)
        lfoShapeButtons[i]->setBounds (308 + i * (sw + 5), 362, sw, 26);
    lfoSyncButton.setBounds (664, 362, 64, 26);

    // Both Sync Rate (14) and Free Hz (15) share slot 1 (visibility toggled by SYNC)
    place (14, 316, 412, 92, 86);
    place (15, 316, 412, 92, 86);
    place (16, 442, 412, 92, 86);
    place (17, 568, 412, 92, 86);
    place (18, 380, 502, 92, 86);
    place (19, 506, 502, 92, 86);

    // Tab 2: DISTORTION
    distVisArea = { 32, 360, 258, 224 };
    const int nDist = distButtons.size();
    const int dw = (416 - (nDist - 1) * 6) / nDist;
    for (int i = 0; i < nDist; ++i)
        distButtons[i]->setBounds (308 + i * (dw + 6), 364, dw, 28);
    place (20, 336, 426, 98, 98);
    place (21, 464, 426, 98, 98);
    place (22, 592, 426, 98, 98);

    // Tab 3: EQ (Interactive Pro-Q style!)
    eqVisArea = { 30, 356, 700, 134 };
    for (int i = 0; i < 8; ++i)
        place (23 + i, 33 + i * 87, 498, 82, 80);

    // Tab 4: STEREO
    stereoVisArea = { 32, 360, 224, 224 };
    place (31, 294, 366, 98, 88);
    place (32, 440, 366, 98, 88);
    place (33, 586, 366, 98, 88);
    place (34, 366, 480, 98, 88);
    place (35, 512, 480, 98, 88);

    // Pinned OUTPUT card (x=752..902) + Dual Vertical Segmented LED Meters
    place (36, 760, 326, 86, 92);
    place (37, 760, 440, 86, 92);
    meterInArea = { 854, 328, 16, 210 };
    meterNzArea = { 876, 328, 16, 210 };
    soloButton.setBounds (764, 560, 126, 28);
}
