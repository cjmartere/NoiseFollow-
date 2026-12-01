#pragma once
#include "PluginProcessor.h"

class MonoProLook : public juce::LookAndFeel_V4
{
public:
    MonoProLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
};

class NoiseFollowEditor : public juce::AudioProcessorEditor,
                          public juce::FileDragAndDropTarget,
                          private juce::Timer
{
public:
    explicit NoiseFollowEditor (NoiseFollowProcessor&);
    ~NoiseFollowEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    // Interactive Pro-Q style EQ node dragging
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
    void updateChoiceButtons();
    void openSampleChooser();

    void drawScope (juce::Graphics& g);
    void drawLfoVis (juce::Graphics& g, juce::Rectangle<float> r);
    void drawDistortionCurve (juce::Graphics& g, juce::Rectangle<float> r);
    void drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r);
    void drawStereoScope (juce::Graphics& g, juce::Rectangle<float> r);
    void drawVerticalMeter (juce::Graphics& g, juce::Rectangle<float> r, float level, const char* label);

    juce::Point<float> eqNodePos (int bandIdx, juce::Rectangle<float> r) const;
    int hitTestEqNode (juce::Point<float> pos) const;

    NoiseFollowProcessor& proc;
    MonoProLook look;

    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
        int tab = -1;
    };

    std::array<Knob, 38> knobs;
    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::OwnedArray<juce::TextButton> tabButtons;
    juce::OwnedArray<juce::TextButton> detButtons;
    juce::OwnedArray<juce::TextButton> lfoShapeButtons;
    juce::OwnedArray<juce::TextButton> distButtons;

    juce::TextButton audioPitchButton { "AUDIO PITCH" };
    juce::TextButton importButton     { "IMPORT AUDIO" };
    juce::TextButton scButton         { "SIDECHAIN" };
    juce::TextButton lfoSyncButton    { "SYNC" };
    juce::TextButton soloButton       { "SOLO NOISE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> audioPitchAtt, scAtt, lfoSyncAtt, soloAtt;
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Rectangle<int> scopeArea;
    juce::Rectangle<int> rackArea;
    juce::Rectangle<int> lfoVisArea, distVisArea, eqVisArea, stereoVisArea;
    juce::Rectangle<int> meterInArea, meterNzArea;

    std::vector<juce::Point<float>> particles;
    juce::Random rnd;
    int activeTab = 0;
    int hoveredEqNode = -1;
    int draggedEqNode = -1;
    bool isDraggingFile = false;
};
