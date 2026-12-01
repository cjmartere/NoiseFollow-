#include "PluginEditor.h"

namespace mono {
    const juce::Colour bg     { 0xff0b0b0d };
    const juce::Colour panel  { 0xff121216 };
    const juce::Colour well   { 0xff070709 };
    const juce::Colour dial   { 0xff1a1a20 };
    const juce::Colour border { 0xff272730 };
    const juce::Colour white  { 0xfff5f5f7 };
    const juce::Colour silver { 0xffb8b8c2 };
    const juce::Colour muted  { 0xff70707c };
    const juce::Colour track  { 0xff26262f };
}

MonoStudioLook::MonoStudioLook()
{
    setColour (juce::Label::textColourId, mono::muted);
    setColour (juce::Slider::textBoxTextColourId, mono::silver);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, mono::silver);
    setColour (juce::TextButton::textColourOnId, mono::bg);
}

juce::Font MonoStudioLook::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (10.5f, juce::Font::bold));
}

void MonoStudioLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);

    juce::Path trk;
    trk.addCentredArc (c.x, c.y, r * 0.90f, r * 0.90f, 0.f, a0, a1, true);
    g.setColour (mono::track);
    g.strokePath (trk, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r * 0.90f, r * 0.90f, 0.f, a0, ang, true);
    g.setColour (mono::white);
    g.strokePath (val, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float capR = r * 0.69f;
    g.setColour (mono::dial);
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.f, capR * 2.f);
    g.setColour (mono::border.brighter (0.18f));
    g.drawEllipse (c.x - capR, c.y - capR, capR * 2.f, capR * 2.f, 1.f);

    auto p0 = c.getPointOnCircumference (capR * 0.28f, ang);
    auto p1 = c.getPointOnCircumference (capR * 0.86f, ang);
    g.setColour (mono::white);
    g.drawLine ({ p0, p1 }, 1.9f);
}

void MonoStudioLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    if (b.getToggleState())
    {
        g.setColour (mono::white);
        g.fillRoundedRectangle (r, 4.f);
    }
    else
    {
        g.setColour (down ? mono::border : (over ? mono::dial.brighter (0.12f) : mono::panel));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (over ? mono::silver.withAlpha (0.55f) : mono::border);
        g.drawRoundedRectangle (r, 4.f, 1.f);
    }
}

struct KnobSpec { const char* id; const char* name; int tab; };

static const KnobSpec kSpecs[30] = {
    // Tab 0: MAIN (0..11)
    { "pitch",      "PITCH",      0 },
    { "keytrack",   "KEY TRACK",  0 },
    { "color",      "TONE",       0 },
    { "attack",     "ATTACK",     0 },
    { "release",    "RELEASE",    0 },
    { "sens",       "SENS",       0 },
    { "gate",       "GATE",       0 },
    { "depth",      "FOLLOW",     0 },
    { "cutoff",     "CUTOFF",     0 },
    { "track",      "FLT FOLLOW", 0 },
    { "reso",       "RESO",       0 },
    { "keyflt",     "KEY -> FLT", 0 },

    // Tab 1: DISTORTION (12..14)
    { "distDrive",  "DRIVE",      1 },
    { "distTone",   "TONE",       1 },
    { "distMix",    "MIX",        1 },

    // Tab 2: EQ (15..22)
    { "hp",         "HP FREQ",    2 },
    { "eqLowFreq",  "LOW FREQ",   2 },
    { "eqLowGain",  "LOW GAIN",   2 },
    { "eqMidFreq",  "MID FREQ",   2 },
    { "eqMidGain",  "MID GAIN",   2 },
    { "eqMidQ",     "MID Q",      2 },
    { "eqHighFreq", "HI FREQ",    2 },
    { "eqHighGain", "HI GAIN",    2 },

    // Tab 3: STEREO (23..27)
    { "width",      "WIDTH",      3 },
    { "haas",       "HAAS",       3 },
    { "monoBass",   "MONO <",     3 },
    { "spread",     "SPREAD",     3 },
    { "pan",        "PAN",        3 },

    // Always visible: OUTPUT (28..29)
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
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 15);
        k.l.setText (kSpecs[i].name, juce::dontSendNotification);
        k.l.setJustificationType (juce::Justification::centred);
        k.l.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        k.l.setColour (juce::Label::textColourId, mono::muted);
        addAndMakeVisible (k.s);
        addAndMakeVisible (k.l);
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, kSpecs[i].id, k.s);

        k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxTextColourId, mono::silver);
    }

    knobs[0].s.textFromValueFunction  = stFmt;
    knobs[1].s.textFromValueFunction  = pctFmt;
    knobs[2].s.textFromValueFunction  = signedPctFmt;
    knobs[3].s.textFromValueFunction  = msFmt;
    knobs[4].s.textFromValueFunction  = msFmt;
    knobs[5].s.textFromValueFunction  = dbFmt;
    knobs[6].s.textFromValueFunction  = dbFmt;
    knobs[7].s.textFromValueFunction  = pctFmt;
    knobs[8].s.textFromValueFunction  = hzFmt;
    knobs[9].s.textFromValueFunction  = signedPctFmt;
    knobs[10].s.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    knobs[11].s.textFromValueFunction = pctFmt;

    knobs[12].s.textFromValueFunction = pctFmt;
    knobs[13].s.textFromValueFunction = hzFmt;
    knobs[14].s.textFromValueFunction = pctFmt;

    knobs[15].s.textFromValueFunction = hzFmt;
    knobs[16].s.textFromValueFunction = hzFmt;
    knobs[17].s.textFromValueFunction = signedDbFmt;
    knobs[18].s.textFromValueFunction = hzFmt;
    knobs[19].s.textFromValueFunction = signedDbFmt;
    knobs[20].s.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    knobs[21].s.textFromValueFunction = hzFmt;
    knobs[22].s.textFromValueFunction = signedDbFmt;

    knobs[23].s.textFromValueFunction = pctFmt;
    knobs[24].s.textFromValueFunction = msFmt;
    knobs[25].s.textFromValueFunction = hzFmt;
    knobs[26].s.textFromValueFunction = pctFmt;
    knobs[27].s.textFromValueFunction = panFmt;

    knobs[28].s.textFromValueFunction = dbFmt;
    knobs[29].s.textFromValueFunction = dbFmt;

    for (auto& k : knobs) k.s.updateText();

    // Noise type buttons
    auto* typeParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("type"));
    for (int i = 0; i < typeParam->choices.size(); ++i)
    {
        auto* b = typeButtons.add (new juce::TextButton (typeParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, typeParam] {
            typeParam->beginChangeGesture();
            *typeParam = i;
            typeParam->endChangeGesture();
            updateTypeUI();
            if (i == 6 && ! proc.hasLoadedSample())
                openSampleChooser();
        };
        addAndMakeVisible (b);
    }

    // Studio rack tabs
    const char* tabNames[4] = { "MAIN", "DISTORTION", "EQ", "STEREO" };
    for (int i = 0; i < 4; ++i)
    {
        auto* b = tabButtons.add (new juce::TextButton (tabNames[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { setActiveTab (i); };
        addAndMakeVisible (b);
    }

    // Distortion mode buttons
    auto* distParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("distMode"));
    for (int i = 0; i < distParam->choices.size(); ++i)
    {
        auto* b = distButtons.add (new juce::TextButton (distParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, distParam] {
            distParam->beginChangeGesture();
            *distParam = i;
            distParam->endChangeGesture();
            updateDistModeUI();
            repaint (rackArea);
        };
        addAndMakeVisible (b);
    }

    importButton.onClick = [this] { openSampleChooser(); };
    addAndMakeVisible (importButton);

    scButton.setClickingTogglesState (true);
    addAndMakeVisible (scButton);
    scAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "source", scButton);

    soloButton.setClickingTogglesState (true);
    addAndMakeVisible (soloButton);
    soloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "solo", soloButton);

    for (int i = 0; i < 95; ++i)
        particles.push_back ({ rnd.nextFloat(), rnd.nextFloat() });

    setSize (860, 590);
    setActiveTab (0);
    updateTypeUI();
    updateDistModeUI();
    startTimerHz (60);
}

NoiseFollowEditor::~NoiseFollowEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void NoiseFollowEditor::setActiveTab (int tab)
{
    activeTab = juce::jlimit (0, 3, tab);
    for (int i = 0; i < tabButtons.size(); ++i)
        tabButtons[i]->setToggleState (i == activeTab, juce::dontSendNotification);

    for (auto& k : knobs)
    {
        const bool vis = (k.tab == -1 || k.tab == activeTab);
        k.s.setVisible (vis);
        k.l.setVisible (vis);
    }
    for (auto* b : distButtons)
        b->setVisible (activeTab == 1);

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
        if (f.existsAsFile())
        {
            proc.loadSampleFromFile (f);
            updateTypeUI();
            repaint();
        }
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
    updateTypeUI();
    repaint();
}

void NoiseFollowEditor::updateTypeUI()
{
    const int t = (int) proc.apvts.getRawParameterValue ("type")->load();
    for (int i = 0; i < typeButtons.size(); ++i)
        typeButtons[i]->setToggleState (i == t, juce::dontSendNotification);
}

void NoiseFollowEditor::updateDistModeUI()
{
    const int m = (int) proc.apvts.getRawParameterValue ("distMode")->load();
    for (int i = 0; i < distButtons.size(); ++i)
        distButtons[i]->setToggleState (i == m, juce::dontSendNotification);
}

void NoiseFollowEditor::timerCallback()
{
    updateTypeUI();
    updateDistModeUI();
    repaint (scopeArea.expanded (2));
    if (activeTab == 1) repaint (distVisArea.expanded (2));
    else if (activeTab == 2) repaint (eqVisArea.expanded (2));
    else if (activeTab == 3) repaint (stereoVisArea.expanded (2));
}

void NoiseFollowEditor::drawScope (juce::Graphics& g)
{
    auto s = scopeArea.toFloat();
    g.setColour (mono::well);
    g.fillRoundedRectangle (s, 8.f);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (scopeArea.reduced (1));

    // Precision grid
    g.setColour (mono::white.withAlpha (0.035f));
    for (int gx = scopeArea.getX() + 32; gx < scopeArea.getRight(); gx += 32)
        g.drawVerticalLine (gx, s.getY(), s.getBottom());
    for (int gy = scopeArea.getY() + 32; gy < scopeArea.getBottom(); gy += 32)
        g.drawHorizontalLine (gy, s.getX(), s.getRight());
    g.setColour (mono::white.withAlpha (0.06f));
    g.drawHorizontalLine ((int) s.getCentreY(), s.getX(), s.getRight());

    const float envNow = juce::jlimit (0.f, 1.f, proc.currentEnv.load());
    for (auto& pt : particles)
    {
        pt.x += 0.0014f + envNow * 0.016f * (0.4f + 0.6f * rnd.nextFloat());
        if (pt.x > 1.f) { pt.x = 0.f; pt.y = rnd.nextFloat(); }
        const float px = s.getX() + pt.x * s.getWidth();
        const float py = s.getY() + 26.f + pt.y * (s.getHeight() - 36.f) + (rnd.nextFloat() - 0.5f) * envNow * 14.f;
        const float sz = 1.2f + envNow * 1.8f;
        g.setColour (mono::white.withAlpha (0.08f + 0.48f * envNow));
        g.fillEllipse (px, py, sz, sz);
    }

    const int N = NoiseFollowProcessor::scopeSize;
    const int w0 = proc.scopeWrite.load();
    const float topPad = 28.f, botPad = 10.f;
    const float usableH = s.getHeight() - topPad - botPad;
    const float cy = s.getY() + topPad + usableH * 0.5f;

    juce::Path envLine, envFill;
    for (int i = 0; i < N; ++i)
    {
        const auto idx = (size_t) ((w0 + i) % N);
        const float x = s.getX() + s.getWidth() * (float) i / (float) (N - 1);
        const float e = juce::jlimit (0.f, 1.f, proc.envScope[idx].load());
        const float nz = juce::jlimit (0.f, 1.f, proc.noiseScope[idx].load() * 2.2f);

        const float barH = nz * usableH * 0.46f * (0.65f + 0.35f * rnd.nextFloat());
        if (barH > 0.5f)
        {
            g.setColour (mono::white.withAlpha (0.24f));
            g.drawVerticalLine ((int) x, cy - barH, cy + barH);
        }

        const float ey = s.getBottom() - botPad - e * usableH;
        if (i == 0)
        {
            envLine.startNewSubPath (x, ey);
            envFill.startNewSubPath (x, s.getBottom() - botPad);
            envFill.lineTo (x, ey);
        }
        else
        {
            envLine.lineTo (x, ey);
            envFill.lineTo (x, ey);
        }
    }
    envFill.lineTo (s.getRight(), s.getBottom() - botPad);
    envFill.closeSubPath();

    juce::ColourGradient fillGrad (mono::white.withAlpha (0.14f), 0.f, s.getY() + topPad,
                                   mono::white.withAlpha (0.0f), 0.f, s.getBottom(), false);
    g.setGradientFill (fillGrad);
    g.fillPath (envFill);

    g.setColour (mono::white);
    g.strokePath (envLine, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Top HUD strip
    g.setColour (mono::bg.withAlpha (0.76f));
    g.fillRect (s.getX(), s.getY(), s.getWidth(), 24.f);
    g.setColour (mono::border.withAlpha (0.7f));
    g.drawHorizontalLine ((int) s.getY() + 24, s.getX(), s.getRight());

    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (mono::muted);
    g.drawText ("ENV", (int) s.getX() + 10, (int) s.getY() + 6, 26, 12, juce::Justification::left);

    juce::Rectangle<float> meterBg (s.getX() + 38.f, s.getY() + 9.f, 70.f, 6.f);
    g.setColour (mono::track);
    g.fillRoundedRectangle (meterBg, 2.f);
    g.setColour (mono::white);
    g.fillRoundedRectangle (meterBg.withWidth (meterBg.getWidth() * envNow), 2.f);

    g.setColour (mono::silver);
    g.drawText (juce::String (juce::roundToInt (envNow * 100.f)) + "%",
                (int) meterBg.getRight() + 6, (int) s.getY() + 6, 34, 12, juce::Justification::left);

    // Live filter cutoff
    const float modCut = proc.currentCutoff.load();
    const juce::String cutText = modCut >= 1000.f
        ? (juce::String (modCut / 1000.f, 1) + " kHz")
        : (juce::String (juce::roundToInt (modCut)) + " Hz");
    g.setColour (mono::muted);
    g.drawText ("FILTER", (int) s.getX() + 166, (int) s.getY() + 6, 42, 12, juce::Justification::left);
    g.setColour (mono::white);
    g.drawText (cutText, (int) s.getX() + 210, (int) s.getY() + 6, 58, 12, juce::Justification::left);

    // Live MIDI Key Track note
    const int note = proc.activeMidiNote.load();
    const juce::String noteStr = (note >= 0) ? juce::MidiMessage::getMidiNoteName (note, true, true, 3) : "---";
    g.setColour (mono::muted);
    g.drawText ("MIDI", (int) s.getX() + 286, (int) s.getY() + 6, 30, 12, juce::Justification::left);
    g.setColour (note >= 0 ? mono::white : mono::silver);
    g.drawText (noteStr, (int) s.getX() + 318, (int) s.getY() + 6, 36, 12, juce::Justification::left);

    // Right sample status
    const bool sampleMode = ((int) proc.apvts.getRawParameterValue ("type")->load() == 6);
    const auto sName = proc.getLoadedSampleName();
    juce::String rightHud;
    if (sName.isNotEmpty())
        rightHud = (sampleMode ? "SAMPLE: " : "LOADED: ") + sName.toUpperCase();
    else if (sampleMode)
        rightHud = "NO SAMPLE LOADED - DROP AUDIO OR CLICK IMPORT";
    else
        rightHud = "DROP AUDIO FILE ANYWHERE TO IMPORT";

    g.setColour (sampleMode && sName.isNotEmpty() ? mono::white : mono::muted);
    g.drawText (rightHud, (int) s.getX() + 370, (int) s.getY() + 6, (int) s.getWidth() - 382, 12, juce::Justification::right);
}

void NoiseFollowEditor::drawDistortionCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (mono::well);
    g.fillRoundedRectangle (r, 6.f);

    // Crosshair & linear reference
    g.setColour (mono::white.withAlpha (0.06f));
    g.drawVerticalLine ((int) r.getCentreX(), r.getY() + 6, r.getBottom() - 6);
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX() + 6, r.getRight() - 6);
    g.setColour (mono::white.withAlpha (0.12f));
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
        if (i == 0) curve.startNewSubPath (px, py);
        else curve.lineTo (px, py);
    }

    g.setColour (mono::white);
    g.strokePath (curve, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (mono::muted);
    g.setFont (juce::FontOptions (9.f, juce::Font::bold));
    g.drawText ("TRANSFER CURVE", (int) r.getX() + 10, (int) r.getY() + 7, 140, 12, juce::Justification::left);

    g.setColour (mono::border);
    g.drawRoundedRectangle (r, 6.f, 1.f);
}

void NoiseFollowEditor::drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (mono::well);
    g.fillRoundedRectangle (r, 6.f);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r.toNearestInt().reduced (1));

    const double minF = 20.0, maxF = 20000.0;
    auto freqToX = [&] (double f) {
        const double norm = std::log (juce::jlimit (minF, maxF, f) / minF) / std::log (maxF / minF);
        return r.getX() + (float) norm * r.getWidth();
    };
    auto dbToY = [&] (float db) {
        return juce::jmap (juce::jlimit (-18.f, 18.f, db), 18.f, -18.f, r.getY() + 10.f, r.getBottom() - 10.f);
    };

    // Logarithmic frequency gridlines
    const double gridFreqs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    g.setColour (mono::white.withAlpha (0.045f));
    for (double gf : gridFreqs)
        g.drawVerticalLine ((int) freqToX (gf), r.getY(), r.getBottom());

    g.setColour (mono::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) dbToY (0.f), r.getX(), r.getRight());
    g.setColour (mono::white.withAlpha (0.035f));
    g.drawHorizontalLine ((int) dbToY (12.f), r.getX(), r.getRight());
    g.drawHorizontalLine ((int) dbToY (-12.f), r.getX(), r.getRight());

    // EQ Frequency Response Curve
    juce::Path eqLine, eqFill;
    const int pts = 180;
    const float yZero = dbToY (0.f);
    for (int i = 0; i <= pts; ++i)
    {
        const double t = (double) i / (double) pts;
        const double f = minF * std::pow (maxF / minF, t);
        const float x = r.getX() + (float) t * r.getWidth();
        const float y = dbToY (proc.getEqMagnitudeDb (f));
        if (i == 0)
        {
            eqLine.startNewSubPath (x, y);
            eqFill.startNewSubPath (x, yZero);
            eqFill.lineTo (x, y);
        }
        else
        {
            eqLine.lineTo (x, y);
            eqFill.lineTo (x, y);
        }
    }
    eqFill.lineTo (r.getRight(), yZero);
    eqFill.closeSubPath();

    g.setColour (mono::white.withAlpha (0.10f));
    g.fillPath (eqFill);
    g.setColour (mono::white);
    g.strokePath (eqLine, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Band node dots
    auto drawNode = [&] (double f, float db) {
        const float nx = freqToX (f);
        const float ny = dbToY (db);
        g.setColour (mono::bg);
        g.fillEllipse (nx - 4.5f, ny - 4.5f, 9.f, 9.f);
        g.setColour (mono::white);
        g.drawEllipse (nx - 4.5f, ny - 4.5f, 9.f, 9.f, 1.6f);
    };
    drawNode (proc.apvts.getRawParameterValue ("hp")->load(), 0.f);
    drawNode (proc.apvts.getRawParameterValue ("eqLowFreq")->load(), proc.apvts.getRawParameterValue ("eqLowGain")->load());
    drawNode (proc.apvts.getRawParameterValue ("eqMidFreq")->load(), proc.apvts.getRawParameterValue ("eqMidGain")->load());
    drawNode (proc.apvts.getRawParameterValue ("eqHighFreq")->load(), proc.apvts.getRawParameterValue ("eqHighGain")->load());

    // Subtle frequency axis labels
    g.setColour (mono::muted);
    g.setFont (juce::FontOptions (8.5f));
    g.drawText ("100", (int) freqToX (100) - 12, (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);
    g.drawText ("1k",  (int) freqToX (1000) - 12, (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);
    g.drawText ("10k", (int) freqToX (10000) - 12, (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);

    g.setColour (mono::border);
    g.drawRoundedRectangle (r, 6.f, 1.f);
}

void NoiseFollowEditor::drawStereoScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (mono::well);
    g.fillRoundedRectangle (r, 6.f);

    auto scopeBox = r.withTrimmedBottom (28.f).reduced (8.f);
    const auto c = scopeBox.getCentre();
    const float rad = juce::jmin (scopeBox.getWidth(), scopeBox.getHeight()) * 0.46f;

    // Circular radar & L/R diagonals
    g.setColour (mono::white.withAlpha (0.06f));
    g.drawEllipse (c.x - rad, c.y - rad, rad * 2.f, rad * 2.f, 1.f);
    g.drawEllipse (c.x - rad * 0.5f, c.y - rad * 0.5f, rad, rad, 1.f);
    g.drawLine (c.x - rad * 0.707f, c.y - rad * 0.707f, c.x + rad * 0.707f, c.y + rad * 0.707f, 1.f);
    g.drawLine (c.x - rad * 0.707f, c.y + rad * 0.707f, c.x + rad * 0.707f, c.y - rad * 0.707f, 1.f);

    g.setColour (mono::muted);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText ("L", (int) (c.x - rad - 4), (int) (c.y - rad), 12, 12, juce::Justification::centred);
    g.drawText ("R", (int) (c.x + rad - 8), (int) (c.y - rad), 12, 12, juce::Justification::centred);
    g.drawText ("M", (int) (c.x - 6),       (int) (c.y - rad - 10), 12, 12, juce::Justification::centred);

    // Live vectorscope cloud
    const int N = NoiseFollowProcessor::gonioSize;
    for (int i = 0; i < N; ++i)
    {
        const float l = proc.gonioL[(size_t) i].load();
        const float rv = proc.gonioR[(size_t) i].load();
        const float x = (rv - l) * 0.7071f;
        const float y = (rv + l) * 0.7071f;
        const float px = c.x + juce::jlimit (-1.f, 1.f, x) * rad;
        const float py = c.y - juce::jlimit (-1.f, 1.f, y) * rad;
        g.setColour (mono::white.withAlpha (0.45f));
        g.fillEllipse (px - 1.2f, py - 1.2f, 2.4f, 2.4f);
    }

    // Correlation meter (-1 to +1)
    const float corr = juce::jlimit (-1.f, 1.f, proc.stereoCorrelation.load());
    auto bar = juce::Rectangle<float> (r.getX() + 26.f, r.getBottom() - 18.f, r.getWidth() - 52.f, 6.f);
    g.setColour (mono::track);
    g.fillRoundedRectangle (bar, 2.f);
    const float midX = bar.getCentreX();
    const float valX = midX + corr * (bar.getWidth() * 0.5f);
    g.setColour (mono::white);
    g.fillRoundedRectangle (juce::Rectangle<float> (std::min (midX, valX), bar.getY(), std::abs (valX - midX), bar.getHeight()), 2.f);

    g.setColour (mono::muted);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText ("-1", (int) r.getX() + 6,       (int) bar.getY() - 3, 18, 12, juce::Justification::left);
    g.drawText ("+1", (int) r.getRight() - 24,  (int) bar.getY() - 3, 18, 12, juce::Justification::right);

    g.setColour (mono::border);
    g.drawRoundedRectangle (r, 6.f, 1.f);
}

void NoiseFollowEditor::paint (juce::Graphics& g)
{
    g.fillAll (mono::bg);

    // Header
    g.setColour (mono::white);
    g.setFont (juce::FontOptions (21.f, juce::Font::bold));
    g.drawText ("NOISEFOLLOW", 18, 12, 180, 24, juce::Justification::left);

    juce::Rectangle<float> badge (176.f, 16.f, 26.f, 16.f);
    g.setColour (mono::panel);
    g.fillRoundedRectangle (badge, 3.f);
    g.setColour (mono::border);
    g.drawRoundedRectangle (badge, 3.f, 1.f);
    g.setColour (mono::silver);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("V3", badge.toNearestInt(), juce::Justification::centred);

    g.setColour (mono::muted);
    g.setFont (juce::FontOptions (10.f));
    g.drawText ("ENVELOPE-LOCKED NOISE & TEXTURE ENGINE", 18, 36, 320, 14, juce::Justification::left);

    // Main live scope
    drawScope (g);
    g.setColour (mono::border);
    g.drawRoundedRectangle (scopeArea.toFloat(), 8.f, 1.f);

    auto drawCard = [&] (juce::Rectangle<int> r, const char* title)
    {
        g.setColour (mono::panel);
        g.fillRoundedRectangle (r.toFloat(), 8.f);
        g.setColour (mono::border);
        g.drawRoundedRectangle (r.toFloat(), 8.f, 1.f);
        g.setColour (mono::white);
        g.setFont (juce::FontOptions (10.f, juce::Font::bold));
        g.drawText (title, r.getX() + 12, r.getY() + 9, 200, 12, juce::Justification::left);
        g.setColour (mono::border.withAlpha (0.7f));
        g.drawHorizontalLine (r.getY() + 26, (float) r.getX() + 12.f, (float) r.getRight() - 12.f);
    };

    // Always-visible OUTPUT card on right
    drawCard ({ 702, 274, 140, 298 }, "OUTPUT");

    // Active tab content
    if (activeTab == 0)
    {
        drawCard ({ 18,  312, 176, 260 }, "NOISE");
        drawCard ({ 204, 312, 264, 260 }, "FOLLOWER");
        drawCard ({ 478, 312, 214, 260 }, "FILTER");
    }
    else if (activeTab == 1)
    {
        drawCard (rackArea, "DISTORTION ENGINE");
        drawDistortionCurve (g, distVisArea.toFloat());
    }
    else if (activeTab == 2)
    {
        drawCard (rackArea, "PARAMETRIC EQ");
        drawEqCurve (g, eqVisArea.toFloat());
    }
    else if (activeTab == 3)
    {
        drawCard (rackArea, "STEREO WIDTH ENGINE");
        drawStereoScope (g, stereoVisArea.toFloat());
    }
}

void NoiseFollowEditor::paintOverChildren (juce::Graphics& g)
{
    if (! isDraggingFile) return;

    g.setColour (mono::bg.withAlpha (0.88f));
    g.fillAll();

    auto r = getLocalBounds().toFloat().reduced (28.f);
    g.setColour (mono::white);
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
    // Header buttons
    scButton.setBounds (842 - 96, 16, 96, 28);
    importButton.setBounds (842 - 96 - 8 - 114, 16, 114, 28);

    // Top scope
    scopeArea = { 18, 58, 824, 166 };

    // 7 Noise type buttons
    const int nTypes = typeButtons.size();
    const int gap = 6;
    const int bw = (824 - gap * (nTypes - 1)) / nTypes;
    for (int i = 0; i < nTypes; ++i)
    {
        const int x = 18 + i * (bw + gap);
        const int w = (i == nTypes - 1) ? (18 + 824 - x) : bw;
        typeButtons[i]->setBounds (x, 234, w, 28);
    }

    // 4 Rack tabs (across x=18..692, width 674)
    const int tw = (674 - 3 * 6) / 4;
    for (int i = 0; i < 4; ++i)
    {
        const int x = 18 + i * (tw + 6);
        const int w = (i == 3) ? (692 - x) : tw;
        tabButtons[i]->setBounds (x, 274, w, 30);
    }

    rackArea = { 18, 312, 674, 260 };

    auto place = [&] (int idx, int x, int y, int w = 78, int h = 84)
    {
        knobs[(size_t) idx].l.setBounds (x, y, w, 13);
        knobs[(size_t) idx].s.setBounds (x, y + 13, w, h);
    };

    // Tab 0: MAIN
    place (0, 26,  346); place (1, 108, 346);
    place (2, 67,  456);

    place (3, 212, 346); place (4, 297, 346); place (5, 382, 346);
    place (6, 254, 456); place (7, 340, 456);

    place (8, 496, 346); place (9, 596, 346);
    place (10, 496, 456); place (11, 596, 456);

    // Tab 1: DISTORTION
    distVisArea = { 32, 350, 240, 206 };
    const int nDist = distButtons.size();
    const int dw = (386 - (nDist - 1) * 6) / nDist;
    for (int i = 0; i < nDist; ++i)
        distButtons[i]->setBounds (290 + i * (dw + 6), 354, dw, 28);
    place (12, 316, 412, 96, 96);
    place (13, 434, 412, 96, 96);
    place (14, 552, 412, 96, 96);

    // Tab 2: EQ
    eqVisArea = { 30, 346, 650, 110 };
    for (int i = 0; i < 8; ++i)
        place (15 + i, 32 + i * 81, 466, 78, 82);

    // Tab 3: STEREO
    stereoVisArea = { 32, 350, 210, 208 };
    place (23, 276, 350, 96, 86);
    place (24, 412, 350, 96, 86);
    place (25, 548, 350, 96, 86);
    place (26, 344, 460, 96, 86);
    place (27, 480, 460, 96, 86);

    // Pinned OUTPUT card (x=702..842)
    place (28, 724, 314, 96, 88);
    place (29, 724, 422, 96, 88);
    soloButton.setBounds (716, 532, 112, 26);
}
