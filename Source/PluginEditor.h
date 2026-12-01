#pragma once
#include "PluginProcessor.h"

class EtherealLook : public juce::LookAndFeel_V4
{
public:
    EtherealLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

class NoiseFollowCanvas : public juce::Component,
                          public juce::FileDragAndDropTarget,
                          private juce::Timer
{
public:
    explicit NoiseFollowCanvas (NoiseFollowProcessor&);
    ~NoiseFollowCanvas() override;

    static constexpr int baseW = 960;
    static constexpr int baseH = 660;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void timerCallback() override;
    void setActiveTab (int tab);
    void selectEqBand (int bandIdx);
    void updateChoiceButtons();
    void openSampleChooser();
    void showPresetMenu();
    void savePresetChooser();

    void drawWindVisualizer (juce::Graphics& g);
    void drawSampleWaveform (juce::Graphics& g, juce::Rectangle<float> r);
    void drawLfoVis (juce::Graphics& g, juce::Rectangle<float> r);
    void drawDistortionCurve (juce::Graphics& g, juce::Rectangle<float> r);
    void drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r);
    void drawStereoScope (juce::Graphics& g, juce::Rectangle<float> r);
    void drawElegantMeter (juce::Graphics& g, juce::Rectangle<float> r, float level, float peak, const char* label);

    juce::Point<float> eqNodePos (int bandIdx, juce::Rectangle<float> r) const;
    int hitTestEqNode (juce::Point<float> pos) const;

    NoiseFollowProcessor& proc;
    EtherealLook look;

    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
        int tab = -1;
    };

    // 32 standard knobs + 3 dynamic Selected-EQ-Band knobs
    std::array<Knob, 32> knobs;
    std::array<Knob, 3>  eqSelectedKnobs;

    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::OwnedArray<juce::TextButton> tabButtons;
    juce::OwnedArray<juce::TextButton> detButtons;
    juce::OwnedArray<juce::TextButton> fltModeButtons;
    juce::OwnedArray<juce::TextButton> lfoShapeButtons;
    juce::OwnedArray<juce::TextButton> distButtons;
    juce::OwnedArray<juce::TextButton> clipButtons;
    juce::OwnedArray<juce::TextButton> eqBandButtons;

    // Header preset & workflow
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton presetMenuBtn { "AIRY TIGHT TOP" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "SAVE" };
    juce::TextButton mutateBtn     { "MUTATE" };
    juce::TextButton abBtn         { "SLOT A" };
    juce::TextButton copyAbBtn     { "COPY" };

    juce::TextButton audioPitchButton { "PITCH TRK" };
    juce::TextButton importButton     { "IMPORT" };
    juce::TextButton scButton         { "SC" };

    // Bypass toggles
    juce::TextButton fltOnBtn    { "ON" };
    juce::TextButton lfoOnBtn    { "ON" };
    juce::TextButton distOnBtn   { "ON" };
    juce::TextButton eqOnBtn     { "ON" };
    juce::TextButton stereoOnBtn { "ON" };

    // Sample controls
    juce::TextButton smpLoadBtn     { "LOAD AUDIO" };
    juce::TextButton smpRevBtn      { "REVERSE" };
    juce::TextButton smpPingPongBtn { "PING-PONG" };
    juce::TextButton smpRndStartBtn { "RND START" };

    juce::TextButton lfoSyncButton { "SYNC" };
    juce::TextButton soloButton    { "SOLO NOISE" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> audioPitchAtt, scAtt, lfoSyncAtt, soloAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fltOnAtt, lfoOnAtt, distOnAtt, eqOnAtt, stereoOnAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> smpRevAtt, smpPingPongAtt, smpRndStartAtt;
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Rectangle<int> scopeArea, rackArea;
    juce::Rectangle<int> sampleVisArea, lfoVisArea, distVisArea, eqVisArea, stereoVisArea;
    juce::Rectangle<int> meterInArea, meterNzArea;

    struct WindMote { float x, y, speed, size, phase; };
    std::vector<WindMote> motes;
    float windTime = 0.f;
    juce::Random rnd;

    int activeTab = 0;
    int selectedEqBand = 2;
    int hoveredEqNode = -1, draggedEqNode = -1;
    int draggedSampleHandle = 0;
    bool isDraggingFile = false;
};

class NoiseFollowEditor : public juce::AudioProcessorEditor
{
public:
    explicit NoiseFollowEditor (NoiseFollowProcessor&);
    ~NoiseFollowEditor() override = default;
    void resized() override;

private:
    NoiseFollowCanvas canvas;
};
