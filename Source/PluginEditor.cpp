#include "PluginEditor.h"

namespace ui {
    // Tone Projects x Ethereal Glacier Palette
    // Cool brushed pearl-alabaster faceplate + deep midnight-slate hardware accents + ice-cyan & champagne-gold LEDs
    const juce::Colour faceTop     { 0xffeef3f9 };
    const juce::Colour faceMid     { 0xffe2ebf5 };
    const juce::Colour faceBot     { 0xffd4e1ef };

    const juce::Colour headerTop   { 0xff0d1828 };
    const juce::Colour headerBot   { 0xff16263d };

    const juce::Colour cardTop     { 0xf6f9fcff };
    const juce::Colour cardBot     { 0xeae5eef8 };
    const juce::Colour border      { 0xffb7cade };
    const juce::Colour borderDark  { 0xff8ea8c4 };

    const juce::Colour ink         { 0xff112238 };
    const juce::Colour muted       { 0xff526b88 };
    const juce::Colour track       { 0xffc6d7e9 };

    // Luminous Glacial Cyan & Cerulean
    const juce::Colour azure       { 0xff167be5 };
    const juce::Colour glacier     { 0xff3cb5ff };
    const juce::Colour iceGlow     { 0xff9be2ff };
    const juce::Colour frost       { 0xffffffff };

    // Boutique Warm Champagne-Gold accent (Tone Projects signature contrast)
    const juce::Colour gold        { 0xffd6953a };
    const juce::Colour goldBright  { 0xfff5cb7a };

    // Deep anodized slate for active hardware switches & recessed glass wells
    const juce::Colour slateTop    { 0xff182d49 };
    const juce::Colour slateBot    { 0xff0f1e33 };

    const juce::Colour wellTop     { 0xff091424 };
    const juce::Colour wellMid     { 0xff112642 };
    const juce::Colour wellBot     { 0xff193961 };

    // Boutique Typography Helpers (clean cross-platform macOS + Linux)
    inline juce::Font serifFont (float sz, bool bold = false)
    {
        static const juce::String fam = [] {
            const auto names = juce::Font::findAllTypefaceNames();
            for (const char* f : { "Didot", "Optima", "Georgia", "Linux Libertine O", "Gentium Book Basic", "Liberation Serif", "DejaVu Serif" })
                if (names.contains (f)) return juce::String (f);
            return juce::Font::getDefaultSerifFontName();
        }();
        auto opt = juce::FontOptions (fam, sz, bold ? juce::Font::bold : juce::Font::plain);
        return juce::Font (opt);
    }

    inline juce::Font sansFont (float sz, bool bold = false)
    {
        static const juce::String fam = [] {
            const auto names = juce::Font::findAllTypefaceNames();
            for (const char* f : { "Avenir Next", "Montserrat", "Lato", "Helvetica Neue", "Liberation Sans", "DejaVu Sans" })
                if (names.contains (f)) return juce::String (f);
            return juce::Font::getDefaultSansSerifFontName();
        }();
        auto opt = juce::FontOptions (fam, sz, bold ? juce::Font::bold : juce::Font::plain);
        return juce::Font (opt);
    }

    inline juce::Font monoFont (float sz, bool bold = false)
    {
        static const juce::String fam = [] {
            const auto names = juce::Font::findAllTypefaceNames();
            for (const char* f : { "Menlo", "SF Mono", "DejaVu Sans Mono", "Liberation Mono", "Courier New" })
                if (names.contains (f)) return juce::String (f);
            return juce::Font::getDefaultMonospacedFontName();
        }();
        auto opt = juce::FontOptions (fam, sz, bold ? juce::Font::bold : juce::Font::plain);
        return juce::Font (opt);
    }
}

EtherealLook::EtherealLook()
{
    setColour (juce::Label::textColourId, ui::muted);
    setColour (juce::Slider::textBoxTextColourId, ui::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, ui::ink);
    setColour (juce::TextButton::textColourOnId, ui::frost);
}

juce::Font EtherealLook::getTextButtonFont (juce::TextButton&, int)
{
    return ui::sansFont (9.2f, true);
}

juce::Label* EtherealLook::createSliderTextBox (juce::Slider& s)
{
    auto* l = juce::LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (ui::monoFont (9.4f, true));
    l->setJustificationType (juce::Justification::centred);
    return l;
}

void EtherealLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool hot = s.isMouseOverOrDragging();
    const bool isGold = (s.getProperties()["accent"].toString() == "gold");
    const bool isHero = (bool) s.getProperties()["hero"];

    const juce::Colour accentA = isGold ? ui::gold : ui::azure;
    const juce::Colour accentB = isGold ? ui::goldBright : ui::glacier;
    const juce::Colour accentHi = isGold ? ui::goldBright : ui::iceGlow;

    // 1. Tone Projects-style calibrated radial dial tick marks
    const int numTicks = isHero ? 21 : 15;
    const float tickOuter = r * 0.98f;
    const float tickInner = r * 0.88f;
    for (int i = 0; i < numTicks; ++i)
    {
        const float tf = (float) i / (float) (numTicks - 1);
        const float ta = a0 + tf * (a1 - a0);
        const bool major = (i == 0 || i == numTicks - 1 || i == numTicks / 2);
        const bool lit = (tf <= pos + 0.01f);
        auto p0 = c.getPointOnCircumference (major ? tickInner - 1.5f : tickInner, ta);
        auto p1 = c.getPointOnCircumference (tickOuter, ta);
        g.setColour (lit ? accentA.withAlpha (major ? 0.90f : 0.60f)
                         : ui::muted.withAlpha (major ? 0.55f : 0.28f));
        g.drawLine ({ p0, p1 }, major ? 1.35f : 0.9f);
    }

    // 2. Recessed outer halo track + luminous active arc
    const float arcR = r * 0.80f;
    juce::Path trk;
    trk.addCentredArc (c.x, c.y, arcR, arcR, 0.f, a0, a1, true);
    g.setColour (ui::track.withAlpha (0.9f));
    g.strokePath (trk, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.002f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.f, a0, ang, true);
        if (hot)
        {
            g.setColour (accentHi.withAlpha (0.35f));
            g.strokePath (val, juce::PathStrokeType (5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setGradientFill (juce::ColourGradient (accentA, c.x - r, c.y + r, accentB, c.x + r, c.y - r, false));
        g.strokePath (val, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Boutique 3D Machined Knob Body (soft cast shadow + anodized chamfer ring + brushed pearl/slate dome)
    const float capR = r * (isHero ? 0.66f : 0.63f);

    // Offset drop shadow
    g.setColour (ui::ink.withAlpha (0.20f));
    g.fillEllipse (c.x - capR, c.y - capR + 2.6f, capR * 2.f, capR * 2.f);

    // Outer machined anodized bezel ring
    g.setGradientFill (juce::ColourGradient (isHero ? juce::Colour (0xff273d59) : juce::Colour (0xff9cb4cc), c.x, c.y - capR,
                                             isHero ? juce::Colour (0xff0c1726) : juce::Colour (0xff56708e), c.x, c.y + capR, false));
    g.fillEllipse (c.x - capR, c.y - capR, capR * 2.f, capR * 2.f);

    // Inner satin machined top face
    const float innerR = capR * 0.86f;
    if (isHero)
    {
        // Hero knob: Deep anodized twilight sapphire machined aluminum cap
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a4364), c.x - innerR * 0.4f, c.y - innerR,
                                                 juce::Colour (0xff101f35), c.x + innerR * 0.4f, c.y + innerR, false));
        g.fillEllipse (c.x - innerR, c.y - innerR, innerR * 2.f, innerR * 2.f);
        g.setColour (ui::iceGlow.withAlpha (hot ? 0.55f : 0.28f));
        g.drawEllipse (c.x - innerR, c.y - innerR, innerR * 2.f, innerR * 2.f, 0.9f);
    }
    else
    {
        // Standard knobs: Satin brushed porcelain-silver machined cap
        g.setGradientFill (juce::ColourGradient (ui::frost, c.x - innerR * 0.35f, c.y - innerR,
                                                 juce::Colour (0xffd2e0ee), c.x + innerR * 0.35f, c.y + innerR, false));
        g.fillEllipse (c.x - innerR, c.y - innerR, innerR * 2.f, innerR * 2.f);
        g.setColour (ui::frost.withAlpha (0.85f));
        g.drawEllipse (c.x - innerR + 0.6f, c.y - innerR + 0.6f, (innerR - 0.6f) * 2.f, (innerR - 0.6f) * 2.f, 0.8f);
    }

    // Subtle concentric lathe-turned inner dish
    const float dishR = innerR * 0.62f;
    g.setColour ((isHero ? ui::frost : ui::ink).withAlpha (0.06f));
    g.drawEllipse (c.x - dishR, c.y - dishR, dishR * 2.f, dishR * 2.f, 0.8f);

    // Precision engraved pointer notch + glowing tip
    auto p0 = c.getPointOnCircumference (innerR * 0.22f, ang);
    auto p1 = c.getPointOnCircumference (innerR * 0.88f, ang);
    g.setColour (isHero ? accentHi : accentA);
    g.drawLine ({ p0, p1 }, isHero ? 2.4f : 2.0f);

    auto pTip = c.getPointOnCircumference (innerR * 0.84f, ang);
    g.setColour (isHero ? ui::frost : accentB);
    g.fillEllipse (pTip.x - 1.6f, pTip.y - 1.6f, 3.2f, 3.2f);
}

void EtherealLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.8f);
    const auto style = b.getProperties()["style"].toString();
    const bool on = b.getToggleState();

    if (style == "lcd")
    {
        // Tone Projects recessed dark-glass preset display
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff07101d), r.getX(), r.getY(),
                                                 juce::Colour (0xff0e1d33), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (over ? ui::glacier.withAlpha (0.65f) : juce::Colour (0xff2b4566));
        g.drawRoundedRectangle (r, 4.f, 1.f);
        return;
    }

    if (style == "header" || style == "headerLed")
    {
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d3a5e), r.getX(), r.getY(),
                                                     juce::Colour (0xff122742), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 4.f);
            g.setColour (ui::glacier.withAlpha (0.75f));
            g.drawRoundedRectangle (r, 4.f, 1.f);
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (over ? juce::Colour (0xff223752) : juce::Colour (0xff18283e), r.getX(), r.getY(),
                                                     down ? juce::Colour (0xff0c1726) : juce::Colour (0xff111e31), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 4.f);
            g.setColour (over ? ui::iceGlow.withAlpha (0.45f) : juce::Colour (0xff2b405c));
            g.drawRoundedRectangle (r, 4.f, 1.f);
        }

        if (style == "headerLed")
        {
            const float lx = r.getX() + 9.f;
            const float ly = r.getCentreY();
            if (on)
            {
                g.setColour (ui::iceGlow.withAlpha (0.40f));
                g.fillEllipse (lx - 5.5f, ly - 5.5f, 11.f, 11.f);
                g.setColour (ui::iceGlow);
                g.fillEllipse (lx - 2.6f, ly - 2.6f, 5.2f, 5.2f);
            }
            else
            {
                g.setColour (juce::Colour (0xff365070));
                g.fillEllipse (lx - 2.4f, ly - 2.4f, 4.8f, 4.8f);
            }
        }
        return;
    }

    if (style == "texture")
    {
        // Hero Texture Selector Tiles: Active = deep anodized sapphire with glowing cyan top LED bar!
        if (on)
        {
            g.setColour (ui::ink.withAlpha (0.18f));
            g.fillRoundedRectangle (r.translated (0.f, 1.5f), 6.f);

            g.setGradientFill (juce::ColourGradient (ui::slateTop, r.getX(), r.getY(), ui::slateBot, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 6.f);

            // Luminous top LED bar
            g.setGradientFill (juce::ColourGradient (ui::glacier, r.getX() + 12.f, r.getY(), ui::iceGlow, r.getRight() - 12.f, r.getY(), false));
            g.fillRoundedRectangle (r.getX() + 14.f, r.getY() + 2.5f, r.getWidth() - 28.f, 2.6f, 1.3f);

            g.setColour (ui::glacier.withAlpha (0.65f));
            g.drawRoundedRectangle (r, 6.f, 1.f);
        }
        else
        {
            g.setColour (ui::ink.withAlpha (0.05f));
            g.fillRoundedRectangle (r.translated (0.f, 1.f), 6.f);

            g.setGradientFill (juce::ColourGradient (over ? ui::frost : juce::Colour (0xfff6faff), r.getX(), r.getY(),
                                                     down ? ui::faceBot : juce::Colour (0xffe3edf7), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 6.f);

            g.setColour (ui::frost.withAlpha (0.85f));
            g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 6.f, r.getRight() - 6.f);

            g.setColour (over ? ui::glacier : ui::border);
            g.drawRoundedRectangle (r, 6.f, 1.f);
        }
        return;
    }

    if (style == "tab")
    {
        // Sleek architectural studio console tabs
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (ui::frost, r.getX(), r.getY(), juce::Colour (0xffebf3fb), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 4.f);
            g.setColour (ui::border);
            g.drawRoundedRectangle (r, 4.f, 0.9f);
            // Luminous bottom indicator bar
            g.setGradientFill (juce::ColourGradient (ui::azure, r.getX() + 10.f, r.getBottom(), ui::glacier, r.getRight() - 10.f, r.getBottom(), false));
            g.fillRoundedRectangle (r.getX() + 10.f, r.getBottom() - 2.8f, r.getWidth() - 20.f, 2.4f, 1.2f);
        }
        else
        {
            g.setColour (over ? ui::frost.withAlpha (0.55f) : ui::ink.withAlpha (0.04f));
            g.fillRoundedRectangle (r, 4.f);
            g.setColour (over ? ui::border : ui::border.withAlpha (0.5f));
            g.drawRoundedRectangle (r, 4.f, 0.8f);
        }
        return;
    }

    if (style == "gold")
    {
        // Tone Projects warm champagne-gold hardware switch (for Clipper & Solo)
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (ui::slateTop, r.getX(), r.getY(), ui::slateBot, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 4.f);
            g.setColour (ui::goldBright.withAlpha (0.85f));
            g.fillRoundedRectangle (r.getX() + 8.f, r.getY() + 1.8f, r.getWidth() - 16.f, 2.f, 1.f);
            g.setColour (ui::gold);
            g.drawRoundedRectangle (r, 4.f, 1.f);
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (over ? ui::frost : juce::Colour (0xfff6faff), r.getX(), r.getY(),
                                                     down ? ui::faceBot : juce::Colour (0xffe2ecf6), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 4.f);
            g.setColour (over ? ui::gold : ui::border);
            g.drawRoundedRectangle (r, 4.f, 1.f);
        }
        return;
    }

    // Standard sculpted hardware push-button (Band / Filter / LFO / Bypass)
    if (on)
    {
        g.setGradientFill (juce::ColourGradient (ui::slateTop, r.getX(), r.getY(), ui::slateBot, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (ui::glacier.withAlpha (0.75f));
        g.drawRoundedRectangle (r, 4.f, 1.f);
        if (style == "led")
        {
            g.setColour (ui::iceGlow);
            g.fillEllipse (r.getX() + 5.f, r.getCentreY() - 2.2f, 4.4f, 4.4f);
        }
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (over ? ui::frost : juce::Colour (0xfff6faff), r.getX(), r.getY(),
                                                 down ? ui::faceBot : juce::Colour (0xffe2ecf6), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (over ? ui::glacier : ui::border);
        g.drawRoundedRectangle (r, 4.f, 1.f);
        if (style == "led")
        {
            g.setColour (ui::muted.withAlpha (0.4f));
            g.fillEllipse (r.getX() + 5.f, r.getCentreY() - 2.2f, 4.4f, 4.4f);
        }
    }
}

void EtherealLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    auto r = b.getLocalBounds();
    const auto style = b.getProperties()["style"].toString();
    const bool on = b.getToggleState();

    if (style == "texture")
    {
        const auto sub = b.getProperties()["sub"].toString();
        g.setFont (ui::sansFont (10.2f, true));
        g.setColour (on ? ui::frost : ui::ink);
        g.drawText (b.getButtonText(), r.getX(), r.getY() + 7, r.getWidth(), 14, juce::Justification::centred);

        g.setFont (ui::sansFont (7.4f, true));
        g.setColour (on ? ui::iceGlow : ui::muted.withAlpha (over ? 0.95f : 0.72f));
        g.drawText (sub, r.getX(), r.getY() + 22, r.getWidth(), 11, juce::Justification::centred);
        return;
    }

    if (style == "lcd")
    {
        g.setFont (ui::sansFont (9.8f, true));
        g.setColour (ui::frost.withAlpha (0.95f));
        g.drawText (b.getButtonText(), r.reduced (8, 0), juce::Justification::centred);
        return;
    }

    if (style == "header")
    {
        g.setFont (ui::sansFont (8.6f, true));
        g.setColour (on ? ui::iceGlow : (over ? ui::frost : juce::Colour (0xffb7cce3)));
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
        return;
    }

    if (style == "headerLed")
    {
        g.setFont (ui::sansFont (8.6f, true));
        g.setColour (on ? ui::frost : (over ? ui::frost : juce::Colour (0xffb7cce3)));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (12), juce::Justification::centred);
        return;
    }

    if (style == "tab")
    {
        g.setFont (ui::sansFont (9.0f, true));
        g.setColour (on ? ui::ink : (over ? ui::ink : ui::muted));
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
        return;
    }

    if (style == "gold")
    {
        g.setFont (ui::sansFont (8.8f, true));
        g.setColour (on ? ui::goldBright : ui::ink);
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
        return;
    }

    if (style == "led")
    {
        g.setFont (ui::sansFont (8.2f, true));
        g.setColour (on ? ui::frost : ui::muted);
        g.drawText (b.getButtonText(), r.withTrimmedLeft (8), juce::Justification::centred);
        return;
    }

    g.setFont (ui::sansFont (8.8f, true));
    g.setColour (on ? ui::iceGlow : ui::ink);
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

struct KnobSpec { const char* id; const char* name; int tab; };

static const KnobSpec kSpecs[32] = {
    // Tab 0: MAIN (0..12)
    { "pitch",      "PITCH",      0 },
    { "keytrack",   "PITCH TRK",  0 },
    { "color",      "AIR / TONE", 0 },

    { "tightness",  "TIGHTNESS",  0 },
    { "leveler",    "SMOOTH",     0 },
    { "sens",       "SENS",       0 },
    { "gate",       "GATE",       0 },
    { "transSplit", "SHAPE",      0 },
    { "depth",      "FOLLOW",     0 },

    { "cutoff",     "CUTOFF",     0 },
    { "track",      "FLT FOLLOW", 0 },
    { "bright",     "BRIGHTNESS", 0 },
    { "reso",       "RESO",       0 },

    // Tab 1: SAMPLE (13..14)
    { "smpStart",   "LOOP IN",    1 },
    { "smpEnd",     "LOOP OUT",   1 },

    // Tab 2: LFO (15..20)
    { "lfoDiv",     "SYNC RATE",  2 },
    { "lfoHz",      "RATE HZ",    2 },
    { "lfoPhase",   "PHASE",      2 },
    { "lfoAmp",     "-> AMP",     2 },
    { "lfoFlt",     "-> FILTER",  2 },
    { "lfoPitch",   "-> PITCH",   2 },

    // Tab 3: DISTORTION (21..23)
    { "distDrive",  "DRIVE",      3 },
    { "distTone",   "TONE",       3 },
    { "distMix",    "MIX",        3 },

    // Tab 5: STEREO (24..28)
    { "width",      "WIDTH",      5 },
    { "haas",       "HAAS",       5 },
    { "monoBass",   "MONO <",     5 },
    { "spread",     "SPREAD",     5 },
    { "pan",        "PAN",        5 },

    // Pinned OUTPUT & GAIN STAGING (29..31)
    { "clipCeil",   "CLIP CEIL", -1 },
    { "noise",      "NOISE",     -1 },
    { "dry",        "DRY",       -1 }
};

NoiseFollowCanvas::NoiseFollowCanvas (NoiseFollowProcessor& p) : proc (p)
{
    setLookAndFeel (&look);

    auto pctFmt = [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; };
    auto signedPctFmt = [] (double v) {
        const int iv = juce::roundToInt (v);
        return (iv > 0 ? "+" : "") + juce::String (iv) + "%";
    };
    auto stFmt = [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " st"; };
    auto msFmt = [] (double v) { return juce::String (v, v >= 100.0 ? 0 : 1) + " ms"; };
    auto dbFmt = [] (double v) { return juce::String (v, 1) + " dB"; };
    auto signedDbFmt = [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; };
    auto hzFmt = [] (double v) {
        return v >= 1000.0 ? (juce::String (v / 1000.0, 1) + " kHz")
                           : (juce::String (juce::roundToInt (v)) + " Hz");
    };
    auto panFmt = [] (double v) {
        const int iv = juce::roundToInt (v);
        if (iv == 0) return juce::String ("C");
        return iv < 0 ? (juce::String (-iv) + "% L") : (juce::String (iv) + "% R");
    };
    auto transFmt = [] (double v) {
        const int iv = juce::roundToInt (v);
        if (std::abs (iv) < 3) return juce::String ("EVEN");
        return iv < 0 ? ("PUNCH " + juce::String (-iv) + "%") : ("BODY " + juce::String (iv) + "%");
    };

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.tab = kSpecs[i].tab;
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 14);
        k.l.setText (kSpecs[i].name, juce::dontSendNotification);
        k.l.setJustificationType (juce::Justification::centred);
        k.l.setFont (ui::sansFont (8.3f, true));
        k.l.setColour (juce::Label::textColourId, ui::muted);
        addAndMakeVisible (k.s);
        addAndMakeVisible (k.l);
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, kSpecs[i].id, k.s);
        k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxBackgroundColourId, ui::faceBot.withAlpha (0.55f));
        k.s.setColour (juce::Slider::textBoxTextColourId, ui::ink);
    }

    // Tone Projects visual hierarchy: Hero Tightness knob & Gold Clipper Ceiling knob
    knobs[3].s.getProperties().set ("hero", true);
    knobs[3].l.setColour (juce::Label::textColourId, ui::ink);
    knobs[29].s.getProperties().set ("accent", "gold");

    knobs[0].s.textFromValueFunction  = stFmt;
    knobs[1].s.textFromValueFunction  = pctFmt;
    knobs[2].s.textFromValueFunction  = signedPctFmt;

    knobs[3].s.textFromValueFunction  = pctFmt;
    knobs[4].s.textFromValueFunction  = pctFmt;
    knobs[5].s.textFromValueFunction  = dbFmt;
    knobs[6].s.textFromValueFunction  = dbFmt;
    knobs[7].s.textFromValueFunction  = transFmt;
    knobs[8].s.textFromValueFunction  = pctFmt;

    knobs[9].s.textFromValueFunction  = hzFmt;
    knobs[10].s.textFromValueFunction = signedPctFmt;
    knobs[11].s.textFromValueFunction = pctFmt;
    knobs[12].s.textFromValueFunction = [] (double v) { return juce::String (v, 1); };

    knobs[13].s.textFromValueFunction = pctFmt;
    knobs[14].s.textFromValueFunction = pctFmt;

    static const char* divNames[9] = { "1/32", "1/16", "1/16T", "1/8", "1/8T", "1/4", "1/2", "1 BAR", "2 BAR" };
    knobs[15].s.textFromValueFunction = [] (double v) { return juce::String (divNames[juce::jlimit (0, 8, juce::roundToInt (v))]); };
    knobs[16].s.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " Hz"; };
    knobs[17].s.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " deg"; };
    knobs[18].s.textFromValueFunction = pctFmt;
    knobs[19].s.textFromValueFunction = signedPctFmt;
    knobs[20].s.textFromValueFunction = stFmt;

    knobs[21].s.textFromValueFunction = pctFmt;
    knobs[22].s.textFromValueFunction = hzFmt;
    knobs[23].s.textFromValueFunction = pctFmt;

    knobs[24].s.textFromValueFunction = pctFmt;
    knobs[25].s.textFromValueFunction = msFmt;
    knobs[26].s.textFromValueFunction = hzFmt;
    knobs[27].s.textFromValueFunction = pctFmt;
    knobs[28].s.textFromValueFunction = panFmt;

    knobs[29].s.textFromValueFunction = dbFmt;
    knobs[30].s.textFromValueFunction = dbFmt;
    knobs[31].s.textFromValueFunction = dbFmt;

    for (auto& k : knobs) k.s.updateText();

    // Dynamic Selected-Band EQ knobs (FREQ, GAIN, Q)
    const char* eqKNames[3] = { "BAND FREQ", "BAND GAIN", "BAND Q" };
    for (int i = 0; i < 3; ++i)
    {
        auto& k = eqSelectedKnobs[(size_t) i];
        k.tab = 4;
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 14);
        k.l.setText (eqKNames[i], juce::dontSendNotification);
        k.l.setJustificationType (juce::Justification::centred);
        k.l.setFont (juce::FontOptions (8.8f, juce::Font::bold));
        k.l.setColour (juce::Label::textColourId, ui::muted);
        k.s.setColour (juce::Slider::textBoxTextColourId, ui::ink);
        addAndMakeVisible (k.s);
        addAndMakeVisible (k.l);
    }
    eqSelectedKnobs[0].s.textFromValueFunction = hzFmt;
    eqSelectedKnobs[1].s.textFromValueFunction = signedDbFmt;
    eqSelectedKnobs[2].s.textFromValueFunction = [] (double v) { return juce::String (v, 2); };

    // Band selector pills for EQ 8 tab
    const char* bandLabels[6] = { "1 HP", "2", "3", "4", "5", "6 HS" };
    for (int b = 0; b < 6; ++b)
    {
        auto* btn = eqBandButtons.add (new juce::TextButton (bandLabels[b]));
        btn->setClickingTogglesState (false);
        btn->onClick = [this, b] { selectEqBand (b); };
        addAndMakeVisible (btn);
    }

    // Header preset & workflow
    prevPresetBtn.onClick = [this] {
        const int n = NoiseFollowProcessor::getNumFactoryPresets();
        proc.loadFactoryPreset ((proc.getCurrentPresetIndex() - 1 + n) % n);
        updateChoiceButtons();
    };
    nextPresetBtn.onClick = [this] {
        const int n = NoiseFollowProcessor::getNumFactoryPresets();
        proc.loadFactoryPreset ((proc.getCurrentPresetIndex() + 1) % n);
        updateChoiceButtons();
    };
    presetMenuBtn.onClick = [this] { showPresetMenu(); };
    savePresetBtn.onClick = [this] { savePresetChooser(); };
    mutateBtn.onClick     = [this] { proc.mutateParameters(); updateChoiceButtons(); };
    abBtn.onClick         = [this] { proc.switchAB(); updateChoiceButtons(); };
    copyAbBtn.onClick     = [this] { proc.copyAB(); };
    for (auto* b : { &prevPresetBtn, &nextPresetBtn, &savePresetBtn, &mutateBtn, &abBtn, &copyAbBtn })
    {
        b->getProperties().set ("style", "header");
        addAndMakeVisible (b);
    }
    presetMenuBtn.getProperties().set ("style", "lcd");
    addAndMakeVisible (presetMenuBtn);

    // Hero Texture Selector buttons (7 curated textures with boutique micro-descriptors)
    static const char* textureSubs[7] = { "AIR", "ICE", "SPARK", "DAMP", "GRIT", "GLASS", "USER" };
    auto* typeParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("type"));
    for (int i = 0; i < typeParam->choices.size(); ++i)
    {
        auto* b = typeButtons.add (new juce::TextButton (typeParam->choices[i].toUpperCase()));
        b->getProperties().set ("style", "texture");
        b->getProperties().set ("sub", textureSubs[juce::jlimit (0, 6, i)]);
        b->setClickingTogglesState (false);
        b->onClick = [this, i, typeParam] {
            typeParam->beginChangeGesture(); *typeParam = i; typeParam->endChangeGesture();
            updateChoiceButtons();
            if (i == 6 && ! proc.hasLoadedSample()) openSampleChooser();
        };
        addAndMakeVisible (b);
    }

    // Detector Band buttons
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

    // Filter Mode buttons
    auto* fltModeParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("fltMode"));
    const char* fltShort[4] = { "LP", "BP", "COMB", "FORM" };
    for (int i = 0; i < 4; ++i)
    {
        auto* b = fltModeButtons.add (new juce::TextButton (fltShort[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, fltModeParam] {
            fltModeParam->beginChangeGesture(); *fltModeParam = i; fltModeParam->endChangeGesture();
            updateChoiceButtons();
        };
        addAndMakeVisible (b);
    }

    // Clipper Mode buttons (OFF / SOFT / HARD) — champagne-gold hardware accent
    auto* clipParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("clipMode"));
    for (int i = 0; i < clipParam->choices.size(); ++i)
    {
        auto* b = clipButtons.add (new juce::TextButton (clipParam->choices[i].toUpperCase()));
        b->getProperties().set ("style", "gold");
        b->setClickingTogglesState (false);
        b->onClick = [this, i, clipParam] {
            clipParam->beginChangeGesture(); *clipParam = i; clipParam->endChangeGesture();
            updateChoiceButtons();
        };
        addAndMakeVisible (b);
    }

    // 6 Compact Studio Console FX Tabs
    const char* tabNames[6] = { "MAIN", "SAMPLE", "LFO", "DISTORTION", "EQ 8", "STEREO" };
    for (int i = 0; i < 6; ++i)
    {
        auto* b = tabButtons.add (new juce::TextButton (tabNames[i]));
        b->getProperties().set ("style", "tab");
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { setActiveTab (i); };
        addAndMakeVisible (b);
    }

    auto* lfoShParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("lfoShape"));
    for (int i = 0; i < lfoShParam->choices.size(); ++i)
    {
        auto* b = lfoShapeButtons.add (new juce::TextButton (lfoShParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, lfoShParam] {
            lfoShParam->beginChangeGesture(); *lfoShParam = i; lfoShParam->endChangeGesture();
            updateChoiceButtons(); repaint (rackArea);
        };
        addAndMakeVisible (b);
    }

    auto* distParam = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("distMode"));
    for (int i = 0; i < distParam->choices.size(); ++i)
    {
        auto* b = distButtons.add (new juce::TextButton (distParam->choices[i].toUpperCase()));
        b->setClickingTogglesState (false);
        b->onClick = [this, i, distParam] {
            distParam->beginChangeGesture(); *distParam = i; distParam->endChangeGesture();
            updateChoiceButtons(); repaint (rackArea);
        };
        addAndMakeVisible (b);
    }

    auto setupToggle = [&] (juce::TextButton& btn, const char* id, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att) {
        btn.setClickingTogglesState (true);
        addAndMakeVisible (btn);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, btn);
    };

    setupToggle (audioPitchButton, "audioPitch",  audioPitchAtt);
    setupToggle (scButton,         "source",      scAtt);
    setupToggle (fltOnBtn,         "fltOn",       fltOnAtt);
    setupToggle (lfoOnBtn,         "lfoOn",       lfoOnAtt);
    setupToggle (distOnBtn,        "distOn",      distOnAtt);
    setupToggle (eqOnBtn,          "eqOn",        eqOnAtt);
    setupToggle (stereoOnBtn,      "stereoOn",    stereoOnAtt);
    setupToggle (smpRevBtn,        "smpReverse",  smpRevAtt);
    setupToggle (smpPingPongBtn,   "smpPingPong", smpPingPongAtt);
    setupToggle (smpRndStartBtn,   "smpRndStart", smpRndStartAtt);
    setupToggle (lfoSyncButton,    "lfoSync",     lfoSyncAtt);
    setupToggle (soloButton,       "solo",        soloAtt);

    audioPitchButton.getProperties().set ("style", "headerLed");
    scButton.getProperties().set         ("style", "headerLed");
    importButton.getProperties().set     ("style", "header");
    for (auto* b : { &fltOnBtn, &lfoOnBtn, &distOnBtn, &eqOnBtn, &stereoOnBtn })
        b->getProperties().set ("style", "led");
    soloButton.getProperties().set ("style", "gold");

    lfoSyncButton.onClick = [this] { setActiveTab (activeTab); };
    importButton.onClick  = [this] { openSampleChooser(); };
    smpLoadBtn.onClick    = [this] { openSampleChooser(); };
    addAndMakeVisible (importButton);
    addAndMakeVisible (smpLoadBtn);

    // Initialize airy wind motes
    for (int i = 0; i < 64; ++i)
        motes.push_back ({ rnd.nextFloat(), rnd.nextFloat(), 0.002f + rnd.nextFloat() * 0.005f, 1.2f + rnd.nextFloat() * 2.2f, rnd.nextFloat() * 6.28f });

    setSize (baseW, baseH);
    selectEqBand (2);
    setActiveTab (0);
    updateChoiceButtons();
    startTimerHz (60);
}

NoiseFollowCanvas::~NoiseFollowCanvas()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void NoiseFollowCanvas::selectEqBand (int bandIdx)
{
    selectedEqBand = juce::jlimit (0, 5, bandIdx);
    const auto bs = juce::String (selectedEqBand + 1);

    for (auto& k : eqSelectedKnobs) k.a.reset();
    eqSelectedKnobs[0].a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "eqF" + bs, eqSelectedKnobs[0].s);
    eqSelectedKnobs[1].a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "eqG" + bs, eqSelectedKnobs[1].s);
    eqSelectedKnobs[2].a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "eqQ" + bs, eqSelectedKnobs[2].s);
    eqSelectedKnobs[1].s.setEnabled (selectedEqBand != 0); // Band 1 is HP
    for (auto& k : eqSelectedKnobs) k.s.updateText();

    for (int i = 0; i < eqBandButtons.size(); ++i)
        eqBandButtons[i]->setToggleState (i == selectedEqBand, juce::dontSendNotification);
    repaint (rackArea);
}

void NoiseFollowCanvas::showPresetMenu()
{
    juce::PopupMenu m;
    for (int i = 0; i < NoiseFollowProcessor::getNumFactoryPresets(); ++i)
        m.addItem (i + 1, NoiseFollowProcessor::getFactoryPresetName (i), true, i == proc.getCurrentPresetIndex());
    m.addSeparator();
    m.addItem (1000, "Load Preset File (.nfpreset)...");

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetMenuBtn), [this] (int r) {
        if (r >= 1 && r <= NoiseFollowProcessor::getNumFactoryPresets())
        {
            proc.loadFactoryPreset (r - 1);
            updateChoiceButtons();
        }
        else if (r == 1000)
        {
            fileChooser = std::make_unique<juce::FileChooser> ("Load NoiseFollow Preset",
                juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.nfpreset");
            const auto fcFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
            fileChooser->launchAsync (fcFlags, [this] (const juce::FileChooser& fc) {
                auto f = fc.getResult();
                if (f.existsAsFile()) { proc.loadPresetFromFile (f); updateChoiceButtons(); }
            });
        }
    });
}

void NoiseFollowCanvas::savePresetChooser()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Save NoiseFollow Preset",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("MyBassNoise.nfpreset"), "*.nfpreset");
    const auto fcFlags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync (fcFlags, [this] (const juce::FileChooser& fc) {
        auto f = fc.getResult();
        if (f != juce::File{}) proc.savePresetToFile (f.withFileExtension (".nfpreset"));
    });
}

void NoiseFollowCanvas::setActiveTab (int tab)
{
    activeTab = juce::jlimit (0, 5, tab);
    for (int i = 0; i < tabButtons.size(); ++i)
        tabButtons[i]->setToggleState (i == activeTab, juce::dontSendNotification);

    const bool syncOn = proc.apvts.getRawParameterValue ("lfoSync")->load() > 0.5f;

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        bool vis = (knobs[i].tab == -1 || knobs[i].tab == activeTab);
        if (activeTab == 2 && i == 15) vis = syncOn;
        if (activeTab == 2 && i == 16) vis = ! syncOn;
        knobs[i].s.setVisible (vis);
        knobs[i].l.setVisible (vis);
    }

    for (auto& k : eqSelectedKnobs) { k.s.setVisible (activeTab == 4); k.l.setVisible (activeTab == 4); }
    for (auto* b : eqBandButtons)   b->setVisible (activeTab == 4);

    for (auto* b : detButtons)      b->setVisible (activeTab == 0);
    for (auto* b : fltModeButtons)  b->setVisible (activeTab == 0);
    fltOnBtn.setVisible (activeTab == 0);

    smpLoadBtn.setVisible     (activeTab == 1);
    smpRevBtn.setVisible      (activeTab == 1);
    smpPingPongBtn.setVisible (activeTab == 1);
    smpRndStartBtn.setVisible (activeTab == 1);

    for (auto* b : lfoShapeButtons) b->setVisible (activeTab == 2);
    lfoSyncButton.setVisible (activeTab == 2);
    lfoOnBtn.setVisible      (activeTab == 2);

    for (auto* b : distButtons) b->setVisible (activeTab == 3);
    distOnBtn.setVisible   (activeTab == 3);
    eqOnBtn.setVisible     (activeTab == 4);
    stereoOnBtn.setVisible (activeTab == 5);

    repaint();
}

void NoiseFollowCanvas::openSampleChooser()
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

bool NoiseFollowCanvas::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        auto ext = juce::File (f).getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".flac" || ext == ".mp3" || ext == ".ogg")
            return true;
    }
    return false;
}

void NoiseFollowCanvas::fileDragEnter (const juce::StringArray&, int, int) { isDraggingFile = true; repaint(); }
void NoiseFollowCanvas::fileDragExit (const juce::StringArray&)            { isDraggingFile = false; repaint(); }

void NoiseFollowCanvas::filesDropped (const juce::StringArray& files, int, int)
{
    isDraggingFile = false;
    for (const auto& f : files) if (proc.loadSampleFromFile (juce::File (f))) break;
    updateChoiceButtons();
    repaint();
}

void NoiseFollowCanvas::updateChoiceButtons()
{
    const int t = (int) proc.apvts.getRawParameterValue ("type")->load();
    for (int i = 0; i < typeButtons.size(); ++i) typeButtons[i]->setToggleState (i == t, juce::dontSendNotification);

    const int dm = (int) proc.apvts.getRawParameterValue ("detMode")->load();
    for (int i = 0; i < detButtons.size(); ++i) detButtons[i]->setToggleState (i == dm, juce::dontSendNotification);

    const int fm = (int) proc.apvts.getRawParameterValue ("fltMode")->load();
    for (int i = 0; i < fltModeButtons.size(); ++i) fltModeButtons[i]->setToggleState (i == fm, juce::dontSendNotification);

    const int cm = (int) proc.apvts.getRawParameterValue ("clipMode")->load();
    for (int i = 0; i < clipButtons.size(); ++i) clipButtons[i]->setToggleState (i == cm, juce::dontSendNotification);

    const int ls = (int) proc.apvts.getRawParameterValue ("lfoShape")->load();
    for (int i = 0; i < lfoShapeButtons.size(); ++i) lfoShapeButtons[i]->setToggleState (i == ls, juce::dontSendNotification);

    const int m = (int) proc.apvts.getRawParameterValue ("distMode")->load();
    for (int i = 0; i < distButtons.size(); ++i) distButtons[i]->setToggleState (i == m, juce::dontSendNotification);

    presetMenuBtn.setButtonText (proc.getCurrentPresetDisplayName().toUpperCase());
    abBtn.setButtonText (proc.isSlotBActive() ? "SLOT B" : "SLOT A");
    abBtn.setToggleState (proc.isSlotBActive(), juce::dontSendNotification);
}

// --- Ableton EQ-8 Style Free-Roaming 6-Band Node Helpers ---
juce::Point<float> NoiseFollowCanvas::eqNodePos (int bandIdx, juce::Rectangle<float> r) const
{
    const double minF = 20.0, maxF = 20000.0;
    const auto bs = juce::String (bandIdx + 1);
    const double f = proc.apvts.getRawParameterValue ("eqF" + bs)->load();
    const float g  = (bandIdx == 0) ? 0.f : proc.apvts.getRawParameterValue ("eqG" + bs)->load();
    const float x = r.getX() + (float) (std::log (juce::jlimit (minF, maxF, f) / minF) / std::log (maxF / minF)) * r.getWidth();
    const float y = juce::jmap (juce::jlimit (-18.f, 18.f, g), 18.f, -18.f, r.getY() + 12.f, r.getBottom() - 16.f);
    return { x, y };
}

int NoiseFollowCanvas::hitTestEqNode (juce::Point<float> pos) const
{
    if (activeTab != 4) return -1;
    auto r = eqVisArea.toFloat();
    if (! r.expanded (10.f).contains (pos)) return -1;

    int best = -1;
    float bestDist = 17.f;
    for (int i = 0; i < 6; ++i)
    {
        const float d = pos.getDistanceFrom (eqNodePos (i, r));
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

void NoiseFollowCanvas::mouseMove (const juce::MouseEvent& e)
{
    if (activeTab == 4)
    {
        const int hit = hitTestEqNode (e.position);
        if (hit != hoveredEqNode)
        {
            hoveredEqNode = hit;
            setMouseCursor (hit >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
            repaint (eqVisArea.expanded (4));
        }
    }
    else if (activeTab == 1 && sampleVisArea.toFloat().contains (e.position))
    {
        auto r = sampleVisArea.toFloat();
        const float sx = r.getX() + (proc.apvts.getRawParameterValue ("smpStart")->load() * 0.01f) * r.getWidth();
        const float ex = r.getX() + (proc.apvts.getRawParameterValue ("smpEnd")->load() * 0.01f) * r.getWidth();
        setMouseCursor ((std::abs (e.position.x - sx) < 10.f || std::abs (e.position.x - ex) < 10.f)
                            ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }
    else
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
    }
}

void NoiseFollowCanvas::mouseDown (const juce::MouseEvent& e)
{
    if (activeTab == 4)
    {
        draggedEqNode = hitTestEqNode (e.position);
        if (draggedEqNode >= 0) { selectEqBand (draggedEqNode); repaint (eqVisArea.expanded (4)); }
    }
    else if (activeTab == 1 && sampleVisArea.toFloat().contains (e.position))
    {
        auto r = sampleVisArea.toFloat();
        const float sx = r.getX() + (proc.apvts.getRawParameterValue ("smpStart")->load() * 0.01f) * r.getWidth();
        const float ex = r.getX() + (proc.apvts.getRawParameterValue ("smpEnd")->load() * 0.01f) * r.getWidth();
        draggedSampleHandle = (std::abs (e.position.x - sx) <= std::abs (e.position.x - ex)) ? 1 : 2;
        mouseDrag (e);
    }
}

void NoiseFollowCanvas::mouseDrag (const juce::MouseEvent& e)
{
    auto setParam = [&] (const juce::String& id, float val) {
        if (auto* p = proc.apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (val));
    };

    if (draggedEqNode >= 0 && activeTab == 4)
    {
        auto r = eqVisArea.toFloat();
        const double minF = 20.0, maxF = 20000.0;
        const double normX = juce::jlimit (0.0, 1.0, (double) (e.position.x - r.getX()) / (double) r.getWidth());
        const float freq = (float) (minF * std::pow (maxF / minF, normX));
        const float gain = juce::jlimit (-15.f, 15.f, juce::jmap (e.position.y, r.getY() + 12.f, r.getBottom() - 16.f, 18.f, -18.f));
        const auto bs = juce::String (draggedEqNode + 1);

        // Free-roaming across the ENTIRE 20 Hz .. 20 kHz range!
        setParam ("eqF" + bs, juce::jlimit (20.f, 20000.f, freq));
        if (draggedEqNode > 0) setParam ("eqG" + bs, gain);
        repaint (eqVisArea.expanded (4));
    }
    else if (draggedSampleHandle > 0 && activeTab == 1)
    {
        auto r = sampleVisArea.toFloat();
        const float pct = juce::jlimit (0.f, 100.f, (e.position.x - r.getX()) / r.getWidth() * 100.f);
        if (draggedSampleHandle == 1)
            setParam ("smpStart", juce::jlimit (0.f, juce::jmax (0.f, proc.apvts.getRawParameterValue ("smpEnd")->load() - 2.f), pct));
        else
            setParam ("smpEnd", juce::jlimit (juce::jmin (100.f, proc.apvts.getRawParameterValue ("smpStart")->load() + 2.f), 100.f, pct));
        repaint (sampleVisArea.expanded (4));
    }
}

void NoiseFollowCanvas::mouseUp (const juce::MouseEvent&)
{
    draggedEqNode = -1;
    draggedSampleHandle = 0;
    repaint (rackArea);
}

void NoiseFollowCanvas::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int hit = hitTestEqNode (e.position);
    if (hit <= 0) return;
    if (auto* p = proc.apvts.getParameter ("eqG" + juce::String (hit + 1)))
        p->setValueNotifyingHost (p->convertTo0to1 (0.f));
    repaint (eqVisArea.expanded (4));
}

void NoiseFollowCanvas::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int idx = (draggedEqNode >= 0) ? draggedEqNode : (hoveredEqNode >= 0 ? hoveredEqNode : selectedEqBand);
    if (activeTab == 4 && idx >= 0)
    {
        const auto id = "eqQ" + juce::String (idx + 1);
        if (auto* p = proc.apvts.getParameter (id))
        {
            const float cur = proc.apvts.getRawParameterValue (id)->load();
            p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (0.35f, 10.f, cur + w.deltaY * 1.4f)));
            repaint (eqVisArea.expanded (4));
        }
    }
}

void NoiseFollowCanvas::timerCallback()
{
    windTime += 0.045f + proc.currentEnv.load() * 0.14f + proc.currentBright.load() * 0.05f;
    updateChoiceButtons();
    repaint (scopeArea.expanded (2));
    repaint (meterInArea.expanded (4));
    repaint (meterNzArea.expanded (4));
    if (activeTab == 1) repaint (sampleVisArea.expanded (2));
    else if (activeTab == 2) repaint (lfoVisArea.expanded (2));
    else if (activeTab == 3) repaint (distVisArea.expanded (2));
    else if (activeTab == 4) repaint (eqVisArea.expanded (2));
    else if (activeTab == 5) repaint (stereoVisArea.expanded (2));
}

// --- Ethereal Flowing Wind Current Visualizer (Zero Blocky Bars!) ---
void NoiseFollowCanvas::drawWindVisualizer (juce::Graphics& g)
{
    auto s = scopeArea.toFloat();
    g.setGradientFill (juce::ColourGradient (ui::wellTop, s.getX(), s.getY(), ui::wellBot, s.getX(), s.getBottom(), false));
    g.fillRoundedRectangle (s, 10.f);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (scopeArea.reduced (1));

    const float envNow    = juce::jlimit (0.f, 1.f, proc.currentEnv.load());
    const float brightNow = juce::jlimit (0.f, 1.f, proc.currentBright.load());
    const float topPad = 26.f, botPad = 8.f;
    const float usableH = s.getHeight() - topPad - botPad;
    const float cy = s.getY() + topPad + usableH * 0.52f;

    // Soft atmospheric horizon glow
    g.setGradientFill (juce::ColourGradient (ui::iceGlow.withAlpha (0.08f + envNow * 0.14f), s.getCentreX(), cy,
                                             ui::wellTop.withAlpha (0.0f), s.getCentreX(), s.getY() + topPad, true));
    g.fillRect (s);

    // 7 layered flowing aerodynamic wind ribbons
    const int numRibbons = 7;
    const int segs = 96;
    for (int r = 0; r < numRibbons; ++r)
    {
        const float rf = (float) r / (float) (numRibbons - 1);
        const float yBase = s.getY() + topPad + 16.f + rf * (usableH - 32.f);
        const float freq1 = 2.6f + rf * 1.8f;
        const float freq2 = 5.1f - rf * 1.4f;
        const float speed = 0.75f + rf * 0.65f;
        const float amp   = (6.f + 18.f * envNow + 10.f * brightNow) * (0.55f + 0.45f * std::sin (rf * 3.14159f));

        juce::Path ribbon;
        for (int i = 0; i <= segs; ++i)
        {
            const float u = (float) i / (float) segs;
            const float x = s.getX() + u * s.getWidth();
            const float taper = std::sin (u * 3.14159f);
            const float wave = std::sin (u * freq1 * 6.28318f - windTime * speed + rf * 2.1f) * 0.65f
                             + std::cos (u * freq2 * 6.28318f - windTime * speed * 1.35f + rf * 4.3f) * 0.35f;
            const float y = yBase + wave * amp * (0.35f + 0.65f * taper);
            if (i == 0) ribbon.startNewSubPath (x, y); else ribbon.lineTo (x, y);
        }

        const float alpha = 0.14f + 0.30f * (1.f - std::abs (rf - 0.5f) * 1.5f) + envNow * 0.32f;
        const juce::Colour col = (r % 2 == 0) ? ui::frost : ui::iceGlow;
        // Soft atmospheric outer bloom
        g.setColour (ui::glacier.withAlpha (juce::jlimit (0.f, 0.35f, alpha * 0.45f)));
        g.strokePath (ribbon, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // Crisp luminous core ribbon
        g.setColour (col.withAlpha (juce::jlimit (0.f, 0.85f, alpha)));
        g.strokePath (ribbon, juce::PathStrokeType (1.2f + (1.f - std::abs (rf - 0.5f)) * 1.1f,
                                                    juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Drifting air motes swept along the wind current
    for (auto& m : motes)
    {
        m.x += m.speed * (0.55f + envNow * 3.8f + brightNow * 1.6f);
        if (m.x > 1.f) { m.x = 0.f; m.y = rnd.nextFloat(); }
        const float px = s.getX() + m.x * s.getWidth();
        const float py = s.getY() + topPad + 10.f + m.y * (usableH - 20.f)
                       + std::sin (m.x * 10.f - windTime + m.phase) * (5.f + envNow * 12.f);
        g.setColour (ui::frost.withAlpha (0.14f + envNow * 0.55f));
        g.fillEllipse (px, py, m.size, m.size);
    }

    // Translucent frost-white envelope contour gliding over the wind
    const int N = NoiseFollowProcessor::scopeSize;
    const int w0 = proc.scopeWrite.load();
    juce::Path envLine, envFill;
    for (int i = 0; i < N; ++i)
    {
        const auto idx = (size_t) ((w0 + i) % N);
        const float x = s.getX() + s.getWidth() * (float) i / (float) (N - 1);
        const float e = juce::jlimit (0.f, 1.f, proc.envScope[idx].load());
        const float ey = s.getBottom() - botPad - e * (usableH * 0.86f);
        if (i == 0) { envLine.startNewSubPath (x, ey); envFill.startNewSubPath (x, s.getBottom()); envFill.lineTo (x, ey); }
        else { envLine.lineTo (x, ey); envFill.lineTo (x, ey); }
    }
    envFill.lineTo (s.getRight(), s.getBottom());
    envFill.closeSubPath();

    g.setGradientFill (juce::ColourGradient (ui::iceGlow.withAlpha (0.20f), 0.f, s.getY() + topPad,
                                             ui::glacier.withAlpha (0.0f), 0.f, s.getBottom(), false));
    g.fillPath (envFill);
    g.setColour (ui::frost.withAlpha (0.90f));
    g.strokePath (envLine, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Ethereal frosted top HUD strip
    g.setColour (ui::wellTop.withAlpha (0.72f));
    g.fillRect (s.getX(), s.getY(), s.getWidth(), 24.f);
    g.setColour (ui::iceGlow.withAlpha (0.18f));
    g.drawHorizontalLine ((int) s.getY() + 24, s.getX(), s.getRight());
    g.setFont (juce::FontOptions (9.2f, juce::Font::bold));

    g.setColour (ui::iceGlow.withAlpha (0.75f)); g.drawText ("AIR", (int) s.getX() + 12, (int) s.getY() + 6, 26, 12, juce::Justification::left);
    juce::Rectangle<float> envBar (s.getX() + 38.f, s.getY() + 9.f, 54.f, 5.f);
    g.setColour (ui::frost.withAlpha (0.14f)); g.fillRoundedRectangle (envBar, 2.5f);
    g.setColour (ui::frost); g.fillRoundedRectangle (envBar.withWidth (envBar.getWidth() * envNow), 2.5f);

    const float modCut = proc.currentCutoff.load();
    const juce::String cutText = modCut >= 1000.f ? (juce::String (modCut / 1000.f, 1) + " kHz")
                                                  : (juce::String (juce::roundToInt (modCut)) + " Hz");
    g.setColour (ui::iceGlow.withAlpha (0.75f)); g.drawText ("FILTER", (int) s.getX() + 110, (int) s.getY() + 6, 42, 12, juce::Justification::left);
    g.setColour (ui::frost); g.drawText (cutText, (int) s.getX() + 152, (int) s.getY() + 6, 56, 12, juce::Justification::left);

    const bool useAud = proc.apvts.getRawParameterValue ("audioPitch")->load() > 0.5f;
    juce::String pitchVal = "---";
    if (useAud)
    {
        const float hz = proc.detectedPitchHz.load();
        if (hz > 25.f)
        {
            const int mn = juce::roundToInt (69.0 + 12.0 * std::log2 ((double) hz / 440.0));
            pitchVal = juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, mn), true, true, 3) + " " + juce::String (juce::roundToInt (hz)) + "Hz";
        }
    }
    else
    {
        const int note = proc.activeMidiNote.load();
        if (note >= 0) pitchVal = juce::MidiMessage::getMidiNoteName (note, true, true, 3);
    }
    g.setColour (ui::iceGlow.withAlpha (0.75f)); g.drawText (useAud ? "PITCH" : "MIDI", (int) s.getX() + 224, (int) s.getY() + 6, 38, 12, juce::Justification::left);
    g.setColour (ui::frost); g.drawText (pitchVal, (int) s.getX() + 264, (int) s.getY() + 6, 86, 12, juce::Justification::left);

    static const char* detLabels[4] = { "FULL", "MID+HI", "HIGHS", "SUB" };
    const int dm = juce::jlimit (0, 3, (int) proc.apvts.getRawParameterValue ("detMode")->load());
    g.setColour (ui::iceGlow.withAlpha (0.75f)); g.drawText ("BAND", (int) s.getX() + 362, (int) s.getY() + 6, 36, 12, juce::Justification::left);
    g.setColour (ui::frost); g.drawText (detLabels[dm], (int) s.getX() + 400, (int) s.getY() + 6, 54, 12, juce::Justification::left);

    const auto sName = proc.getLoadedSampleName();
    juce::String rightHud = sName.isNotEmpty() ? ("SAMPLE: " + sName.toUpperCase()) : "DROP AUDIO ANYWHERE TO IMPORT";
    g.setColour (ui::iceGlow.withAlpha (0.85f));
    g.drawText (rightHud, (int) s.getX() + 470, (int) s.getY() + 6, (int) s.getWidth() - 484, 12, juce::Justification::right);
}

void NoiseFollowCanvas::drawSampleWaveform (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setGradientFill (juce::ColourGradient (ui::wellTop, r.getX(), r.getY(), ui::wellBot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.f);

    const float sx = r.getX() + (proc.apvts.getRawParameterValue ("smpStart")->load() * 0.01f) * r.getWidth();
    const float ex = r.getX() + (proc.apvts.getRawParameterValue ("smpEnd")->load() * 0.01f) * r.getWidth();

    if (! proc.hasLoadedSample())
    {
        g.setColour (ui::iceGlow.withAlpha (0.7f));
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawText ("DROP WAV / AIFF / MP3 / FLAC HERE OR CLICK LOAD AUDIO", r.toNearestInt(), juce::Justification::centred);
        return;
    }

    g.setColour (ui::wellTop.withAlpha (0.55f));
    g.fillRect (r.getX(), r.getY(), sx - r.getX(), r.getHeight());
    g.fillRect (ex, r.getY(), r.getRight() - ex, r.getHeight());

    const int pts = 240;
    const auto peaks = proc.getSampleWaveformPreview (pts);
    const float cy = r.getCentreY(), halfH = r.getHeight() * 0.43f;
    for (int i = 0; i < pts; ++i)
    {
        const float x = r.getX() + ((float) i / (float) (pts - 1)) * r.getWidth();
        const float h = peaks[(size_t) i] * halfH;
        g.setColour ((x >= sx && x <= ex) ? ui::frost.withAlpha (0.88f) : ui::iceGlow.withAlpha (0.20f));
        g.drawVerticalLine ((int) x, cy - h, cy + h);
    }

    g.setColour (ui::iceGlow);
    g.drawVerticalLine ((int) (r.getX() + proc.samplePlayheadNorm.load() * r.getWidth()), r.getY() + 2.f, r.getBottom() - 2.f);

    auto drawHandle = [&] (float x, bool active, const char* tag) {
        g.setColour (active ? ui::glacier : ui::frost);
        g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
        g.fillRoundedRectangle (x - 14.f, r.getY() + 4.f, 28.f, 14.f, 3.f);
        g.setColour (ui::wellTop);
        g.setFont (juce::FontOptions (8.f, juce::Font::bold));
        g.drawText (tag, (int) (x - 14.f), (int) (r.getY() + 4.f), 28, 14, juce::Justification::centred);
    };
    drawHandle (sx, draggedSampleHandle == 1, "IN");
    drawHandle (ex, draggedSampleHandle == 2, "OUT");
}

void NoiseFollowCanvas::drawLfoVis (juce::Graphics& g, juce::Rectangle<float> r)
{
    const bool enabled = proc.apvts.getRawParameterValue ("lfoOn")->load() > 0.5f;
    g.setGradientFill (juce::ColourGradient (ui::wellTop, r.getX(), r.getY(), ui::wellBot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.f);

    g.setColour (ui::frost.withAlpha (0.08f));
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX() + 8, r.getRight() - 8);
    g.drawVerticalLine ((int) r.getCentreX(), r.getY() + 8, r.getBottom() - 8);

    const int shape = (int) proc.apvts.getRawParameterValue ("lfoShape")->load();
    const float phOff = proc.apvts.getRawParameterValue ("lfoPhase")->load() / 360.f;
    const auto inner = r.reduced (12.f, 22.f);

    juce::Path wave;
    for (int i = 0; i <= 120; ++i)
    {
        const float t = (float) i / 120.f;
        const float v = NoiseFollowProcessor::evalLfoShape (shape, t + phOff, std::sin (std::floor ((t + phOff) * 8.f) * 3.7f));
        const float px = inner.getX() + t * inner.getWidth();
        const float py = inner.getCentreY() - v * (inner.getHeight() * 0.45f);
        if (i == 0) wave.startNewSubPath (px, py); else wave.lineTo (px, py);
    }
    g.setColour (enabled ? ui::frost : ui::iceGlow.withAlpha (0.3f));
    g.strokePath (wave, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (enabled)
    {
        const float dotX = inner.getX() + proc.currentLfoPhase.load() * inner.getWidth();
        const float dotY = inner.getCentreY() - proc.currentLfoVal.load() * (inner.getHeight() * 0.45f);
        g.setColour (ui::iceGlow.withAlpha (0.38f)); g.fillEllipse (dotX - 7.f, dotY - 7.f, 14.f, 14.f);
        g.setColour (ui::frost); g.fillEllipse (dotX - 3.5f, dotY - 3.5f, 7.f, 7.f);
    }

    g.setColour (ui::iceGlow.withAlpha (0.8f));
    g.setFont (juce::FontOptions (9.f, juce::Font::bold));
    g.drawText (enabled ? "LFO STREAM" : "LFO BYPASSED", (int) r.getX() + 10, (int) r.getY() + 7, 140, 12, juce::Justification::left);
}

void NoiseFollowCanvas::drawDistortionCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    const bool enabled = proc.apvts.getRawParameterValue ("distOn")->load() > 0.5f;
    g.setGradientFill (juce::ColourGradient (ui::wellTop, r.getX(), r.getY(), ui::wellBot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.f);

    g.setColour (ui::frost.withAlpha (0.08f));
    g.drawVerticalLine ((int) r.getCentreX(), r.getY() + 8, r.getBottom() - 8);
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX() + 8, r.getRight() - 8);

    const int mode = (int) proc.apvts.getRawParameterValue ("distMode")->load();
    const float drv = proc.apvts.getRawParameterValue ("distDrive")->load() * 0.01f;
    const float mix = proc.apvts.getRawParameterValue ("distMix")->load() * 0.01f;

    juce::Path curve;
    const auto inner = r.reduced (12.f);
    for (int i = 0; i <= 120; ++i)
    {
        const float xn = -1.f + 2.f * (float) i / 120.f;
        const float yn = juce::jlimit (-1.f, 1.f, xn * (1.f - mix) + NoiseFollowProcessor::shapeDistortion (xn, mode, drv) * mix);
        const float px = inner.getX() + ((xn + 1.f) * 0.5f) * inner.getWidth();
        const float py = inner.getBottom() - ((yn + 1.f) * 0.5f) * inner.getHeight();
        if (i == 0) curve.startNewSubPath (px, py); else curve.lineTo (px, py);
    }
    g.setColour (enabled ? ui::frost : ui::iceGlow.withAlpha (0.3f));
    g.strokePath (curve, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// --- Ableton EQ-8 Style Free-Roaming 6-Band Graph ---
void NoiseFollowCanvas::drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    const bool enabled = proc.apvts.getRawParameterValue ("eqOn")->load() > 0.5f;
    g.setGradientFill (juce::ColourGradient (ui::wellTop, r.getX(), r.getY(), ui::wellBot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.f);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r.toNearestInt().reduced (1));

    const double minF = 20.0, maxF = 20000.0;
    auto freqToX = [&] (double f) { return r.getX() + (float) (std::log (juce::jlimit (minF, maxF, f) / minF) / std::log (maxF / minF)) * r.getWidth(); };
    auto dbToY = [&] (float db) { return juce::jmap (juce::jlimit (-18.f, 18.f, db), 18.f, -18.f, r.getY() + 12.f, r.getBottom() - 16.f); };

    const double gridFreqs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    g.setColour (ui::frost.withAlpha (0.06f));
    for (double gf : gridFreqs) g.drawVerticalLine ((int) freqToX (gf), r.getY(), r.getBottom());
    g.setColour (ui::frost.withAlpha (0.14f));
    g.drawHorizontalLine ((int) dbToY (0.f), r.getX(), r.getRight());

    const float yZero = dbToY (0.f);

    // Individual bell outline of currently selected band (just like EQ Eight!)
    if (enabled)
    {
        juce::Path selFill;
        for (int i = 0; i <= 160; ++i)
        {
            const double t = (double) i / 160.0;
            const float x = r.getX() + (float) t * r.getWidth();
            const float y = dbToY (proc.getEqBandMagnitudeDb (selectedEqBand, minF * std::pow (maxF / minF, t)));
            if (i == 0) { selFill.startNewSubPath (x, yZero); selFill.lineTo (x, y); }
            else selFill.lineTo (x, y);
        }
        selFill.lineTo (r.getRight(), yZero);
        selFill.closeSubPath();
        g.setColour (ui::glacier.withAlpha (0.24f));
        g.fillPath (selFill);
    }

    // Combined master EQ response curve
    juce::Path eqLine, eqFill;
    for (int i = 0; i <= 180; ++i)
    {
        const double t = (double) i / 180.0;
        const float x = r.getX() + (float) t * r.getWidth();
        const float y = dbToY (proc.getEqMagnitudeDb (minF * std::pow (maxF / minF, t)));
        if (i == 0) { eqLine.startNewSubPath (x, y); eqFill.startNewSubPath (x, yZero); eqFill.lineTo (x, y); }
        else { eqLine.lineTo (x, y); eqFill.lineTo (x, y); }
    }
    eqFill.lineTo (r.getRight(), yZero);
    eqFill.closeSubPath();

    g.setColour (ui::iceGlow.withAlpha (enabled ? 0.14f : 0.05f));
    g.fillPath (eqFill);
    g.setColour (enabled ? ui::frost : ui::iceGlow.withAlpha (0.35f));
    g.strokePath (eqLine, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 6 Draggable numbered EQ-8 nodes
    for (int b = 0; b < 6; ++b)
    {
        const auto pt = eqNodePos (b, r);
        const bool sel = (b == selectedEqBand || b == hoveredEqNode || b == draggedEqNode);
        const float rad = sel ? 8.5f : 6.5f;
        if (sel) { g.setColour (ui::iceGlow.withAlpha (0.30f)); g.fillEllipse (pt.x - 14.f, pt.y - 14.f, 28.f, 28.f); }
        g.setColour (sel ? ui::frost : ui::wellTop);
        g.fillEllipse (pt.x - rad, pt.y - rad, rad * 2.f, rad * 2.f);
        g.setColour (sel ? ui::glacier : ui::iceGlow);
        g.drawEllipse (pt.x - rad, pt.y - rad, rad * 2.f, rad * 2.f, 1.6f);
        g.setColour (sel ? ui::wellTop : ui::frost);
        g.setFont (juce::FontOptions (8.f, juce::Font::bold));
        g.drawText (juce::String (b + 1), (int) (pt.x - rad), (int) (pt.y - rad), (int) (rad * 2.f), (int) (rad * 2.f), juce::Justification::centred);
    }

    // Live floating readout pill
    const int showIdx = (draggedEqNode >= 0) ? draggedEqNode : (hoveredEqNode >= 0 ? hoveredEqNode : selectedEqBand);
    const auto bs = juce::String (showIdx + 1);
    const float f  = proc.apvts.getRawParameterValue ("eqF" + bs)->load();
    const float gn = proc.apvts.getRawParameterValue ("eqG" + bs)->load();
    const float q  = proc.apvts.getRawParameterValue ("eqQ" + bs)->load();
    const juce::String fStr = f >= 1000.f ? (juce::String (f / 1000.f, 2) + " kHz") : (juce::String (juce::roundToInt (f)) + " Hz");
    juce::String tip = "BAND " + bs + "   " + fStr + (showIdx > 0 ? ("   " + juce::String (gn > 0.05f ? "+" : "") + juce::String (gn, 1) + " dB") : "   HP") + "   Q " + juce::String (q, 2);

    g.setColour (ui::wellTop.withAlpha (0.85f));
    g.fillRoundedRectangle (r.getRight() - 216.f, r.getY() + 6.f, 208.f, 18.f, 4.f);
    g.setColour (ui::frost);
    g.setFont (juce::FontOptions (8.8f, juce::Font::bold));
    g.drawText (tip, (int) r.getRight() - 212, (int) r.getY() + 6, 200, 18, juce::Justification::centred);

    g.setColour (ui::iceGlow.withAlpha (0.7f));
    g.setFont (juce::FontOptions (8.2f, juce::Font::bold));
    g.drawText ("PULL ANY BAND ANYWHERE  /  SCROLL FOR Q  /  DOUBLE-CLICK RESET", (int) r.getX() + 10, (int) r.getY() + 7, 380, 12, juce::Justification::left);

    g.setColour (ui::iceGlow.withAlpha (0.55f));
    g.setFont (juce::FontOptions (8.2f));
    g.drawText ("100", (int) freqToX (100) - 12,   (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);
    g.drawText ("1k",  (int) freqToX (1000) - 12,  (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);
    g.drawText ("10k", (int) freqToX (10000) - 12, (int) r.getBottom() - 13, 24, 11, juce::Justification::centred);
}

void NoiseFollowCanvas::drawStereoScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    const bool enabled = proc.apvts.getRawParameterValue ("stereoOn")->load() > 0.5f;
    g.setGradientFill (juce::ColourGradient (ui::wellTop, r.getX(), r.getY(), ui::wellBot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.f);

    auto scopeBox = r.withTrimmedBottom (28.f).reduced (8.f);
    const auto c = scopeBox.getCentre();
    const float rad = juce::jmin (scopeBox.getWidth(), scopeBox.getHeight()) * 0.46f;

    g.setColour (ui::frost.withAlpha (0.09f));
    g.drawEllipse (c.x - rad, c.y - rad, rad * 2.f, rad * 2.f, 1.f);
    g.drawEllipse (c.x - rad * 0.5f, c.y - rad * 0.5f, rad, rad, 1.f);

    for (int i = 0; i < NoiseFollowProcessor::gonioSize; ++i)
    {
        const float l = proc.gonioL[(size_t) i].load(), rv = proc.gonioR[(size_t) i].load();
        const float px = c.x + juce::jlimit (-1.f, 1.f, (rv - l) * 0.7071f) * rad;
        const float py = c.y - juce::jlimit (-1.f, 1.f, (rv + l) * 0.7071f) * rad;
        g.setColour ((enabled ? ui::iceGlow : ui::muted).withAlpha (0.55f));
        g.fillEllipse (px - 1.3f, py - 1.3f, 2.6f, 2.6f);
    }

    const float corr = juce::jlimit (-1.f, 1.f, proc.stereoCorrelation.load());
    auto bar = juce::Rectangle<float> (r.getX() + 26.f, r.getBottom() - 18.f, r.getWidth() - 52.f, 5.f);
    g.setColour (ui::frost.withAlpha (0.14f)); g.fillRoundedRectangle (bar, 2.5f);
    const float midX = bar.getCentreX(), valX = midX + corr * (bar.getWidth() * 0.5f);
    g.setColour (ui::frost);
    g.fillRoundedRectangle (juce::Rectangle<float> (std::min (midX, valX), bar.getY(), std::abs (valX - midX), bar.getHeight()), 2.5f);
}

// --- Boutique Tone Projects-Inspired Recessed Glass Stereo Meters ---
void NoiseFollowCanvas::drawElegantMeter (juce::Graphics& g, juce::Rectangle<float> r, float level, float peak, const char* label)
{
    auto bar = r.withTrimmedBottom (16.f).reduced (1.5f, 0.f);
    // Deep recessed dark-glass channel trough
    g.setColour (ui::wellTop);
    g.fillRoundedRectangle (bar, 2.5f);
    g.setColour (juce::Colour (0xff233a57));
    g.drawRoundedRectangle (bar, 2.5f, 0.8f);

    const float lv = juce::jlimit (0.f, 1.f, level);
    if (lv > 0.005f)
    {
        const float fh = (bar.getHeight() - 2.f) * lv;
        juce::Rectangle<float> fill (bar.getX() + 1.f, bar.getBottom() - 1.f - fh, bar.getWidth() - 2.f, fh);
        juce::ColourGradient mg (ui::goldBright, bar.getX(), bar.getY(), ui::azure, bar.getX(), bar.getBottom(), false);
        mg.addColour (0.22, ui::iceGlow);
        mg.addColour (0.55, ui::glacier);
        g.setGradientFill (mg);
        g.fillRoundedRectangle (fill, 2.f);
    }

    // Crisp luminous peak-hold hairline
    const float pk = juce::jlimit (0.f, 1.f, peak);
    if (pk > 0.02f)
    {
        const float py = bar.getBottom() - 1.f - (bar.getHeight() - 2.f) * pk;
        g.setColour (pk > 0.88f ? ui::goldBright : ui::frost);
        g.fillRect (bar.getX() + 1.f, py, bar.getWidth() - 2.f, 1.8f);
    }

    g.setColour (ui::muted);
    g.setFont (ui::monoFont (7.6f, true));
    g.drawText (label, (int) r.getX() - 4, (int) bar.getBottom() + 3, (int) r.getWidth() + 8, 12, juce::Justification::centred);
}

void NoiseFollowCanvas::paint (juce::Graphics& g)
{
    // 1. Brushed Pearl-Alabaster Boutique Faceplate
    juce::ColourGradient bg (ui::faceTop, 0.f, 48.f, ui::faceBot, 0.f, (float) getHeight(), false);
    bg.addColour (0.45, ui::faceMid);
    g.setGradientFill (bg);
    g.fillAll();

    // Ultra-fine horizontal brushed-aluminum micro-grain (Tone Projects tactile signature)
    g.setColour (ui::frost.withAlpha (0.14f));
    for (int y = 50; y < getHeight(); y += 3)
        g.drawHorizontalLine (y, 0.f, (float) getWidth());

    // 2. Deep Twilight-Slate Anodized Top Studio Header Bar (y=0..48)
    g.setGradientFill (juce::ColourGradient (ui::headerTop, 0.f, 0.f, ui::headerBot, 0.f, 48.f, false));
    g.fillRect (0, 0, getWidth(), 48);
    g.setColour (ui::glacier.withAlpha (0.28f));
    g.drawHorizontalLine (47, 0.f, (float) getWidth());
    g.setColour (ui::frost.withAlpha (0.65f));
    g.drawHorizontalLine (48, 0.f, (float) getWidth());

    // Editorial Serif Brand Wordmark + Champagne-Gold V8 Crest
    g.setColour (ui::frost);
    g.setFont (ui::serifFont (21.5f, true));
    g.drawText ("NOISEFOLLOW", 16, 7, 170, 24, juce::Justification::left);

    juce::Rectangle<float> badge (176.f, 12.f, 28.f, 15.f);
    g.setColour (ui::gold.withAlpha (0.22f));
    g.fillRoundedRectangle (badge, 3.f);
    g.setColour (ui::goldBright.withAlpha (0.85f));
    g.drawRoundedRectangle (badge, 3.f, 0.9f);
    g.setFont (ui::sansFont (8.2f, true));
    g.drawText ("V8", badge.toNearestInt(), juce::Justification::centred);

    g.setColour (ui::iceGlow.withAlpha (0.65f));
    g.setFont (ui::sansFont (7.6f, true));
    g.drawText ("MARTERE AUDIO  |  ETHEREAL ENGINE", 17, 32, 200, 11, juce::Justification::left);

    // 3. Machined Glass-Framed Wind Visualizer
    auto sf = scopeArea.toFloat();
    g.setColour (ui::frost.withAlpha (0.80f));
    g.drawRoundedRectangle (sf.expanded (1.f), 10.f, 1.2f);
    drawWindVisualizer (g);
    g.setColour (ui::borderDark);
    g.drawRoundedRectangle (sf, 10.f, 1.1f);

    // 4. Architectural Section Rule for Hero Texture Engine
    g.setColour (ui::muted);
    g.setFont (ui::sansFont (8.0f, true));
    g.drawText ("TEXTURE ENGINE", 20, 217, 96, 12, juce::Justification::left);
    g.setColour (ui::border);
    g.drawHorizontalLine (223, 118.f, 942.f);

    // 5. Sculpted Studio Module Card Helper (Tone Projects architectural panel + hairline rule)
    auto drawCard = [&] (juce::Rectangle<int> r, const char* title, bool goldHeader = false)
    {
        auto rf = r.toFloat();
        // Soft sculpted drop shadow
        g.setColour (ui::ink.withAlpha (0.06f));
        g.fillRoundedRectangle (rf.translated (0.f, 2.f), 8.f);

        // Satin frosted-pearl surface
        g.setGradientFill (juce::ColourGradient (ui::cardTop, rf.getX(), rf.getY(), ui::cardBot, rf.getX(), rf.getBottom(), false));
        g.fillRoundedRectangle (rf, 8.f);

        // Crisp top specular highlight + machined border
        g.setColour (ui::frost.withAlpha (0.90f));
        g.drawHorizontalLine ((int) rf.getY() + 1, rf.getX() + 8.f, rf.getRight() - 8.f);
        g.setColour (ui::border);
        g.drawRoundedRectangle (rf, 8.f, 1.f);

        // Architectural header with subtle accent pip
        g.setColour (goldHeader ? ui::gold : ui::azure);
        g.fillEllipse (rf.getX() + 11.f, rf.getY() + 13.f, 4.5f, 4.5f);
        g.setColour (ui::ink.withAlpha (0.88f));
        g.setFont (ui::sansFont (8.8f, true));
        g.drawText (title, r.getX() + 20, r.getY() + 9, r.getWidth() - 32, 13, juce::Justification::left);
    };

    // Pinned Right Column: OUTPUT & CLIP (with recessed dark-glass dB-scaled meters)
    drawCard ({ 772, 282, 170, 360 }, "OUTPUT & CLIP", true);

    // Subtle recessed meter housing frame + dB scale ticks
    juce::Rectangle<float> meterWell (886.f, 342.f, 48.f, 250.f);
    g.setColour (ui::ink.withAlpha (0.05f));
    g.fillRoundedRectangle (meterWell, 5.f);
    g.setColour (ui::border.withAlpha (0.7f));
    g.drawRoundedRectangle (meterWell, 5.f, 0.8f);

    drawElegantMeter (g, meterInArea.toFloat(), proc.inMeterLevel.load(),    proc.inPeakHold.load(),    "IN");
    drawElegantMeter (g, meterNzArea.toFloat(), proc.noiseMeterLevel.load(), proc.noisePeakHold.load(), "NZ");

    // Precision dB scale markings between IN and NZ meters
    const char* dbTicks[5] = { "0", "6", "12", "24", "48" };
    const float dbPos[5]   = { 0.03f, 0.24f, 0.45f, 0.68f, 0.90f };
    g.setFont (ui::monoFont (6.4f, true));
    g.setColour (ui::muted.withAlpha (0.75f));
    const float mTop = (float) meterInArea.getY();
    const float mH   = (float) (meterInArea.getHeight() - 16);
    for (int t = 0; t < 5; ++t)
        g.drawText (dbTicks[t], 901, (int) (mTop + mH * dbPos[t]) - 4, 18, 9, juce::Justification::centred);

    // Warm Gold Clipper GR Jewel LED
    const float cgr = proc.clipReduction.load();
    if (cgr > 0.02f)
    {
        g.setColour (ui::goldBright.withAlpha (juce::jlimit (0.25f, 1.f, cgr)));
        g.fillEllipse (924.f, 293.f, 7.f, 7.f);
    }

    if (activeTab == 0)
    {
        drawCard ({ 18,  320, 152, 322 }, "TEXTURE");
        drawCard ({ 178, 320, 366, 322 }, "FOLLOWER");
        drawCard ({ 552, 320, 212, 322 }, "FILTER");
    }
    else if (activeTab == 1)
    {
        drawCard (rackArea, "SAMPLE ENGINE");
        drawSampleWaveform (g, sampleVisArea.toFloat());
    }
    else if (activeTab == 2)
    {
        drawCard (rackArea, "LFO MODULATOR");
        drawLfoVis (g, lfoVisArea.toFloat());
    }
    else if (activeTab == 3)
    {
        drawCard (rackArea, "DISTORTION");
        drawDistortionCurve (g, distVisArea.toFloat());
    }
    else if (activeTab == 4)
    {
        drawCard (rackArea, "PARAMETRIC EQ 8");
        drawEqCurve (g, eqVisArea.toFloat());
    }
    else if (activeTab == 5)
    {
        drawCard (rackArea, "STEREO FIELD");
        drawStereoScope (g, stereoVisArea.toFloat());
    }
}

void NoiseFollowCanvas::paintOverChildren (juce::Graphics& g)
{
    auto drawTabDot = [&] (int tabIdx, bool enabled, bool hasMod)
    {
        if (tabIdx >= tabButtons.size()) return;
        auto b = tabButtons[tabIdx]->getBounds();
        if (! enabled)
        {
            g.setColour (ui::muted.withAlpha (0.5f));
            g.drawEllipse ((float) b.getRight() - 11.f, (float) b.getCentreY() - 2.5f, 5.f, 5.f, 1.f);
        }
        else if (hasMod)
        {
            g.setColour (ui::azure);
            g.fillEllipse ((float) b.getRight() - 11.f, (float) b.getCentreY() - 2.5f, 5.f, 5.f);
        }
    };

    const bool lfoEn  = proc.apvts.getRawParameterValue ("lfoOn")->load() > 0.5f;
    const bool distEn = proc.apvts.getRawParameterValue ("distOn")->load() > 0.5f;
    const bool eqEn   = proc.apvts.getRawParameterValue ("eqOn")->load() > 0.5f;
    const bool stEn   = proc.apvts.getRawParameterValue ("stereoOn")->load() > 0.5f;

    const bool lfoMod  = proc.apvts.getRawParameterValue ("lfoAmp")->load() > 0.5f || std::abs (proc.apvts.getRawParameterValue ("lfoFlt")->load()) > 0.5f;
    const bool distMod = proc.apvts.getRawParameterValue ("distDrive")->load() > 0.5f;
    bool eqMod = false;
    for (int b = 2; b <= 6; ++b)
        if (std::abs (proc.apvts.getRawParameterValue ("eqG" + juce::String (b))->load()) > 0.1f) eqMod = true;
    const bool stMod   = std::abs (proc.apvts.getRawParameterValue ("width")->load() - 100.f) > 1.f || proc.apvts.getRawParameterValue ("haas")->load() > 0.1f;

    drawTabDot (1, true,   proc.hasLoadedSample());
    drawTabDot (2, lfoEn,  lfoMod);
    drawTabDot (3, distEn, distMod);
    drawTabDot (4, eqEn,   eqMod);
    drawTabDot (5, stEn,   stMod);

    if (! isDraggingFile) return;

    g.setColour (ui::wellTop.withAlpha (0.85f));
    g.fillAll();
    auto r = getLocalBounds().toFloat().reduced (28.f);
    g.setColour (ui::frost);
    float dashes[] = { 8.f, 6.f };
    juce::Path p; p.addRoundedRectangle (r, 12.f);
    juce::PathStrokeType (2.f).createDashedStroke (p, p, dashes, 2);
    g.strokePath (p, juce::PathStrokeType (2.f));
    g.setFont (juce::FontOptions (20.f, juce::Font::bold));
    g.drawText ("DROP AUDIO FILE TO IMPORT", getLocalBounds(), juce::Justification::centred);
}

void NoiseFollowCanvas::resized()
{
    // Header Preset & Workflow Bar (centered in 48px dark twilight chassis bar)
    prevPresetBtn.setBounds (218, 11, 24, 26);
    presetMenuBtn.setBounds (245, 11, 162, 26);
    nextPresetBtn.setBounds (410, 11, 24, 26);
    savePresetBtn.setBounds (440, 11, 46, 26);
    mutateBtn.setBounds     (490, 11, 62, 26);
    abBtn.setBounds         (556, 11, 56, 26);
    copyAbBtn.setBounds     (616, 11, 46, 26);

    audioPitchButton.setBounds (676, 11, 90, 26);
    importButton.setBounds     (772, 11, 72, 26);
    scButton.setBounds         (850, 11, 92, 26);

    // Windy Visualizer
    scopeArea = { 18, 56, 924, 154 };

    // Hero Texture Palette (Prominent 40px boutique hardware tiles!)
    const int nTypes = typeButtons.size();
    const int bw = (924 - 8 * (nTypes - 1)) / nTypes;
    for (int i = 0; i < nTypes; ++i)
    {
        const int x = 18 + i * (bw + 8);
        const int w = (i == nTypes - 1) ? (18 + 924 - x) : bw;
        typeButtons[i]->setBounds (x, 232, w, 40);
    }

    // Compact FX Tabs (26px slim pills — visually lighter than the Hero Texture Palette!)
    const int tw = (746 - 5 * 6) / 6;
    for (int i = 0; i < 6; ++i)
    {
        const int x = 18 + i * (tw + 6);
        const int w = (i == 5) ? (764 - x) : tw;
        tabButtons[i]->setBounds (x, 284, w, 26);
    }

    rackArea = { 18, 320, 746, 322 };

    auto place = [&] (int idx, int x, int y, int w = 78, int h = 84)
    {
        knobs[(size_t) idx].l.setBounds (x, y, w, 13);
        knobs[(size_t) idx].s.setBounds (x, y + 13, w, h);
    };

    // Tab 0: MAIN (Clean asymmetric hierarchy!)
    // TEXTURE (x=18..170)
    place (0, 22,  366, 70, 82); place (1, 96, 366, 70, 82);
    place (2, 58,  498, 74, 84);

    // FOLLOWER (x=178..544): 4-way Band Mode + 6 spacious crystal-clear knobs (3x2)
    const int detW = (232 - 3 * 4) / 4;
    for (int i = 0; i < detButtons.size(); ++i)
        detButtons[i]->setBounds (302 + i * (detW + 4), 328, detW, 20);

    place (3, 198, 366, 102, 88); place (4, 310, 366, 102, 88); place (5, 422, 366, 102, 88);
    place (6, 198, 498, 102, 88); place (7, 310, 498, 102, 88); place (8, 422, 498, 102, 88);

    // FILTER (x=552..764)
    fltOnBtn.setBounds (718, 328, 36, 18);
    const int fmw = (192 - 3 * 4) / 4;
    for (int i = 0; i < fltModeButtons.size(); ++i)
        fltModeButtons[i]->setBounds (562 + i * (fmw + 4), 354, fmw, 20);
    place (9,  566, 390, 86, 84); place (10, 664, 390, 86, 84);
    place (11, 566, 508, 86, 84); place (12, 664, 508, 86, 84);

    // Tab 1: SAMPLE
    smpLoadBtn.setBounds     (388, 328, 96, 20);
    smpRevBtn.setBounds      (490, 328, 82, 20);
    smpPingPongBtn.setBounds (578, 328, 84, 20);
    smpRndStartBtn.setBounds (668, 328, 86, 20);
    sampleVisArea = { 30, 358, 722, 152 };
    place (13, 240, 524, 96, 86);
    place (14, 444, 524, 96, 86);

    // Tab 2: LFO
    lfoOnBtn.setBounds (716, 328, 38, 20);
    lfoVisArea = { 32, 360, 262, 260 };
    const int nSh = lfoShapeButtons.size();
    const int sw = (358 - (nSh - 1) * 5) / nSh;
    for (int i = 0; i < nSh; ++i) lfoShapeButtons[i]->setBounds (312 + i * (sw + 5), 364, sw, 26);
    lfoSyncButton.setBounds (678, 364, 72, 26);
    place (15, 326, 414, 92, 88); place (16, 326, 414, 92, 88);
    place (17, 454, 414, 92, 88); place (18, 582, 414, 92, 88);
    place (19, 390, 520, 92, 88); place (20, 520, 520, 92, 88);

    // Tab 3: DISTORTION
    distOnBtn.setBounds (716, 328, 38, 20);
    distVisArea = { 32, 360, 262, 260 };
    const int nDist = distButtons.size();
    const int dw = (436 - (nDist - 1) * 6) / nDist;
    for (int i = 0; i < nDist; ++i) distButtons[i]->setBounds (312 + i * (dw + 6), 364, dw, 28);
    place (21, 340, 440, 102, 102);
    place (22, 476, 440, 102, 102);
    place (23, 612, 440, 102, 102);

    // Tab 4: EQ 8 (Large Interactive Graph + Clean Selected-Band Controls!)
    eqOnBtn.setBounds (716, 328, 38, 20);
    eqVisArea = { 30, 356, 722, 166 };
    for (int b = 0; b < 6; ++b)
        eqBandButtons[b]->setBounds (36 + b * 54, 558, 48, 26);
    for (int i = 0; i < 3; ++i)
    {
        const int x = 398 + i * 114;
        eqSelectedKnobs[(size_t) i].l.setBounds (x, 530, 96, 13);
        eqSelectedKnobs[(size_t) i].s.setBounds (x, 543, 96, 86);
    }

    // Tab 5: STEREO
    stereoOnBtn.setBounds (716, 328, 38, 20);
    stereoVisArea = { 32, 360, 240, 260 };
    place (24, 306, 372, 100, 92); place (25, 450, 372, 100, 92); place (26, 594, 372, 100, 92);
    place (27, 378, 502, 100, 92); place (28, 522, 502, 100, 92);

    // Pinned OUTPUT & CLIPPER Card (x=772..942)
    const int cw = (146 - 8) / 3;
    for (int i = 0; i < clipButtons.size(); ++i)
        clipButtons[i]->setBounds (784 + i * (cw + 4), 314, cw, 20);

    place (29, 786, 342, 92, 68); // CLIP CEIL
    place (30, 786, 430, 92, 68); // NOISE
    place (31, 786, 518, 92, 68); // DRY

    // Recessed dark-glass dB-scaled stereo meters (with center dB scale column)
    meterInArea = { 890, 346, 12, 244 };
    meterNzArea = { 918, 346, 12, 244 };
    soloButton.setBounds (784, 606, 146, 26);
}

NoiseFollowEditor::NoiseFollowEditor (NoiseFollowProcessor& p)
    : AudioProcessorEditor (p), canvas (p)
{
    addAndMakeVisible (canvas);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) NoiseFollowCanvas::baseW / (double) NoiseFollowCanvas::baseH);
    setResizeLimits (720, 495, 1440, 990);
    setSize (NoiseFollowCanvas::baseW, NoiseFollowCanvas::baseH);
}

void NoiseFollowEditor::resized()
{
    const float scale = juce::jmin ((float) getWidth() / (float) NoiseFollowCanvas::baseW,
                                    (float) getHeight() / (float) NoiseFollowCanvas::baseH);
    canvas.setTransform (juce::AffineTransform::scale (scale));
}
