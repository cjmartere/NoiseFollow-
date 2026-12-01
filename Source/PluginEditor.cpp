#include "PluginEditor.h"

namespace mono {
    const juce::Colour bg       { 0xff0b0b0d };
    const juce::Colour panel    { 0xff121216 };
    const juce::Colour well     { 0xff070709 };
    const juce::Colour dial     { 0xff1a1a20 };
    const juce::Colour border   { 0xff272730 };
    const juce::Colour white    { 0xfff5f5f7 };
    const juce::Colour silver   { 0xffb8b8c2 };
    const juce::Colour muted    { 0xff70707c };
    const juce::Colour track    { 0xff26262f };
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
    return juce::Font (juce::FontOptions (11.f, juce::Font::bold));
}

void MonoStudioLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (5.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);

    // Outer track arc
    juce::Path track;
    track.addCentredArc (c.x, c.y, r * 0.90f, r * 0.90f, 0.f, a0, a1, true);
    g.setColour (mono::track);
    g.strokePath (track, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active crisp white arc
    juce::Path val;
    val.addCentredArc (c.x, c.y, r * 0.90f, r * 0.90f, 0.f, a0, ang, true);
    g.setColour (mono::white);
    g.strokePath (val, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Machined matte dial body
    const float capR = r * 0.70f;
    g.setColour (mono::dial);
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.f, capR * 2.f);
    g.setColour (mono::border.brighter (0.18f));
    g.drawEllipse (c.x - capR, c.y - capR, capR * 2.f, capR * 2.f, 1.f);

    // Subtle center dot
    g.setColour (mono::border);
    g.fillEllipse (c.x - 1.5f, c.y - 1.5f, 3.f, 3.f);

    // Precision white indicator line
    auto p0 = c.getPointOnCircumference (capR * 0.30f, ang);
    auto p1 = c.getPointOnCircumference (capR * 0.86f, ang);
    g.setColour (mono::white);
    g.drawLine ({ p0, p1 }, 2.f);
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

static const char* kIds[15] = {
    "color", "grit", "drive",
    "attack", "release", "sens", "gate", "depth",
    "cutoff", "track", "reso", "hp",
    "noise", "dry", "width"
};

static const char* kNames[15] = {
    "TONE", "GRIT", "DRIVE",
    "ATTACK", "RELEASE", "SENS", "GATE", "FOLLOW",
    "CUTOFF", "FLT FOLLOW", "RESO", "LOW CUT",
    "NOISE", "DRY", "WIDTH"
};

NoiseFollowEditor::NoiseFollowEditor (NoiseFollowProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
        k.l.setText (kNames[i], juce::dontSendNotification);
        k.l.setJustificationType (juce::Justification::centred);
        k.l.setFont (juce::FontOptions (10.f, juce::Font::bold));
        k.l.setColour (juce::Label::textColourId, mono::muted);
        addAndMakeVisible (k.s);
        addAndMakeVisible (k.l);
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, kIds[i], k.s);

        k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxTextColourId, mono::silver);
    }

    // Clean, human-readable value formatters
    knobs[0].s.textFromValueFunction = [this] (double v) {
        const bool isSample = ((int) proc.apvts.getRawParameterValue ("type")->load() == 6);
        const juce::String sign = (v > 0.05) ? "+" : "";
        return isSample ? (sign + juce::String (v, 1) + " st")
                        : (sign + juce::String (juce::roundToInt (v / 24.0 * 100.0)) + "%");
    };
    auto pctFmt = [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; };
    auto signedPctFmt = [] (double v) {
        const int iv = juce::roundToInt (v);
        return (iv > 0 ? "+" : "") + juce::String (iv) + "%";
    };
    auto msFmt = [] (double v) { return juce::String (v, v >= 100.0 ? 0 : 1) + " ms"; };
    auto dbFmt = [] (double v) { return juce::String (v, 1) + " dB"; };
    auto hzFmt = [] (double v) {
        return v >= 1000.0 ? (juce::String (v / 1000.0, 1) + " kHz")
                           : (juce::String (juce::roundToInt (v)) + " Hz");
    };

    knobs[1].s.textFromValueFunction  = pctFmt;
    knobs[2].s.textFromValueFunction  = pctFmt;
    knobs[3].s.textFromValueFunction  = msFmt;
    knobs[4].s.textFromValueFunction  = msFmt;
    knobs[5].s.textFromValueFunction  = dbFmt;
    knobs[6].s.textFromValueFunction  = dbFmt;
    knobs[7].s.textFromValueFunction  = pctFmt;
    knobs[8].s.textFromValueFunction  = hzFmt;
    knobs[9].s.textFromValueFunction  = signedPctFmt;
    knobs[10].s.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    knobs[11].s.textFromValueFunction = hzFmt;
    knobs[12].s.textFromValueFunction = dbFmt;
    knobs[13].s.textFromValueFunction = dbFmt;
    knobs[14].s.textFromValueFunction = pctFmt;

    for (auto& k : knobs)
        k.s.updateText();

    // Noise type selector buttons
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

    importButton.onClick = [this] { openSampleChooser(); };
    addAndMakeVisible (importButton);

    scButton.setClickingTogglesState (true);
    addAndMakeVisible (scButton);
    scAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "source", scButton);

    for (int i = 0; i < 95; ++i)
        particles.push_back ({ rnd.nextFloat(), rnd.nextFloat() });

    setSize (820, 560);
    updateTypeUI();
    startTimerHz (60);
}

NoiseFollowEditor::~NoiseFollowEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void NoiseFollowEditor::openSampleChooser()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Import Noise / Texture Audio",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");

    auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync (flags, [this] (const juce::FileChooser& fc) {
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

void NoiseFollowEditor::fileDragEnter (const juce::StringArray&, int, int)
{
    isDraggingFile = true;
    repaint();
}

void NoiseFollowEditor::fileDragExit (const juce::StringArray&)
{
    isDraggingFile = false;
    repaint();
}

void NoiseFollowEditor::filesDropped (const juce::StringArray& files, int, int)
{
    isDraggingFile = false;
    for (const auto& f : files)
    {
        if (proc.loadSampleFromFile (juce::File (f)))
            break;
    }
    updateTypeUI();
    repaint();
}

void NoiseFollowEditor::updateTypeUI()
{
    const int t = (int) proc.apvts.getRawParameterValue ("type")->load();
    for (int i = 0; i < typeButtons.size(); ++i)
        typeButtons[i]->setToggleState (i == t, juce::dontSendNotification);

    if (t != lastType)
    {
        lastType = t;
        knobs[0].l.setText (t == 6 ? "PITCH" : "TONE", juce::dontSendNotification);
        knobs[0].s.updateText();
    }
}

void NoiseFollowEditor::timerCallback()
{
    updateTypeUI();
    repaint (scopeArea.expanded (4));
}

void NoiseFollowEditor::paint (juce::Graphics& g)
{
    g.fillAll (mono::bg);

    // Header
    g.setColour (mono::white);
    g.setFont (juce::FontOptions (21.f, juce::Font::bold));
    g.drawText ("NOISEFOLLOW", 18, 13, 180, 24, juce::Justification::left);

    // Minimal v2 badge
    juce::Rectangle<float> badge (176.f, 17.f, 26.f, 16.f);
    g.setColour (mono::panel);
    g.fillRoundedRectangle (badge, 3.f);
    g.setColour (mono::border);
    g.drawRoundedRectangle (badge, 3.f, 1.f);
    g.setColour (mono::silver);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("V2", badge.toNearestInt(), juce::Justification::centred);

    g.setColour (mono::muted);
    g.setFont (juce::FontOptions (10.f));
    g.drawText ("ENVELOPE-LOCKED NOISE & TEXTURE ENGINE", 18, 37, 320, 14, juce::Justification::left);

    // Modular studio cards
    auto drawCard = [&] (juce::Rectangle<int> r, const char* title)
    {
        g.setColour (mono::panel);
        g.fillRoundedRectangle (r.toFloat(), 8.f);
        g.setColour (mono::border);
        g.drawRoundedRectangle (r.toFloat(), 8.f, 1.f);

        g.setColour (mono::white);
        g.setFont (juce::FontOptions (10.f, juce::Font::bold));
        g.drawText (title, r.getX() + 12, r.getY() + 9, 140, 12, juce::Justification::left);

        g.setColour (mono::border.withAlpha (0.7f));
        g.drawHorizontalLine (r.getY() + 26, (float) r.getX() + 12.f, (float) r.getRight() - 12.f);
    };

    drawCard ({ 18,  282, 166, 260 }, "NOISE");
    drawCard ({ 194, 282, 244, 260 }, "FOLLOWER");
    drawCard ({ 448, 282, 172, 260 }, "FILTER");
    drawCard ({ 630, 282, 172, 260 }, "OUTPUT");

    // Scope well
    auto s = scopeArea.toFloat();
    g.setColour (mono::well);
    g.fillRoundedRectangle (s, 8.f);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (scopeArea.reduced (1));

        // Subtle technical grid
        g.setColour (mono::white.withAlpha (0.035f));
        for (int gx = scopeArea.getX() + 32; gx < scopeArea.getRight(); gx += 32)
            g.drawVerticalLine (gx, s.getY(), s.getBottom());
        for (int gy = scopeArea.getY() + 32; gy < scopeArea.getBottom(); gy += 32)
            g.drawHorizontalLine (gy, s.getX(), s.getRight());
        g.setColour (mono::white.withAlpha (0.06f));
        g.drawHorizontalLine ((int) s.getCentreY(), s.getX(), s.getRight());

        // Live particles reacting to envelope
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

        // Mirrored monochrome noise waveform + crisp white envelope curve
        const int N = NoiseFollowProcessor::scopeSize;
        const int w0 = proc.scopeWrite.load();
        const float topPad = 28.f;
        const float botPad = 10.f;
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

        // Top live HUD inside scope
        g.setColour (mono::bg.withAlpha (0.72f));
        g.fillRect (s.getX(), s.getY(), s.getWidth(), 24.f);
        g.setColour (mono::border.withAlpha (0.7f));
        g.drawHorizontalLine ((int) s.getY() + 24, s.getX(), s.getRight());

        // Live ENV meter
        g.setColour (mono::muted);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText ("ENV", (int) s.getX() + 10, (int) s.getY() + 6, 28, 12, juce::Justification::left);

        juce::Rectangle<float> meterBg (s.getX() + 40.f, s.getY() + 9.f, 76.f, 6.f);
        g.setColour (mono::track);
        g.fillRoundedRectangle (meterBg, 2.f);
        g.setColour (mono::white);
        g.fillRoundedRectangle (meterBg.withWidth (meterBg.getWidth() * envNow), 2.f);

        g.setColour (mono::silver);
        g.drawText (juce::String (juce::roundToInt (envNow * 100.f)) + "%",
                    (int) meterBg.getRight() + 6, (int) s.getY() + 6, 36, 12, juce::Justification::left);

        // Live modulated filter cutoff readout
        const float modCut = proc.currentCutoff.load();
        const juce::String cutText = modCut >= 1000.f
            ? (juce::String (modCut / 1000.f, 1) + " kHz")
            : (juce::String (juce::roundToInt (modCut)) + " Hz");
        g.setColour (mono::muted);
        g.drawText ("FILTER", (int) s.getX() + 178, (int) s.getY() + 6, 44, 12, juce::Justification::left);
        g.setColour (mono::white);
        g.drawText (cutText, (int) s.getX() + 224, (int) s.getY() + 6, 64, 12, juce::Justification::left);

        // Active sample status on right side of HUD
        const bool sampleMode = ((int) proc.apvts.getRawParameterValue ("type")->load() == 6);
        const auto sName = proc.getLoadedSampleName();
        juce::String rightHud;
        if (sName.isNotEmpty())
            rightHud = (sampleMode ? "SAMPLE: " : "LOADED: ") + sName.toUpperCase();
        else if (sampleMode)
            rightHud = "NO SAMPLE LOADED  —  DROP AUDIO OR CLICK IMPORT";
        else
            rightHud = "DROP AUDIO FILE ANYWHERE TO IMPORT";

        g.setColour (sampleMode && sName.isNotEmpty() ? mono::white : mono::muted);
        g.drawText (rightHud, (int) s.getX() + 310, (int) s.getY() + 6, (int) s.getWidth() - 322, 12, juce::Justification::right);
    }

    g.setColour (mono::border);
    g.drawRoundedRectangle (s, 8.f, 1.f);
}

void NoiseFollowEditor::paintOverChildren (juce::Graphics& g)
{
    if (! isDraggingFile)
        return;

    g.setColour (mono::bg.withAlpha (0.86f));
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
    // Header buttons (top right)
    scButton.setBounds (802 - 96, 17, 96, 28);
    importButton.setBounds (802 - 96 - 8 - 114, 17, 114, 28);

    // Scope
    scopeArea = { 18, 60, 784, 172 };

    // 7 Noise type segmented buttons
    const int count = typeButtons.size();
    const int gap = 6;
    const int totalW = 784;
    const int bw = (totalW - gap * (count - 1)) / count;
    for (int i = 0; i < count; ++i)
    {
        const int x = 18 + i * (bw + gap);
        const int w = (i == count - 1) ? (18 + totalW - x) : bw;
        typeButtons[i]->setBounds (x, 242, w, 30);
    }

    auto place = [&] (int idx, int x, int y)
    {
        knobs[(size_t) idx].l.setBounds (x, y, 76, 14);
        knobs[(size_t) idx].s.setBounds (x, y + 14, 76, 88);
    };

    // Card 1: NOISE (18..184) -> Tone/Pitch, Grit, Drive
    place (0, 25,  316);
    place (1, 101, 316);
    place (2, 63,  426);

    // Card 2: FOLLOWER (194..438) -> Attack, Release, Sens / Gate, Follow
    place (3, 200, 316);
    place (4, 278, 316);
    place (5, 356, 316);
    place (6, 238, 426);
    place (7, 318, 426);

    // Card 3: FILTER (448..620) -> Cutoff, Flt Follow / Reso, Low Cut
    place (8,  456, 316);
    place (9,  536, 316);
    place (10, 456, 426);
    place (11, 536, 426);

    // Card 4: OUTPUT (630..802) -> Noise, Dry / Width
    place (12, 638, 316);
    place (13, 718, 316);
    place (14, 678, 426);
}
