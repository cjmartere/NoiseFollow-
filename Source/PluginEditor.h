#pragma once
#include "PluginProcessor.h"

class MonoHardwareLook : public juce::LookAndFeel_V4
{
public:
    MonoHardwareLook();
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

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void timerCallback() override;
    void setActiveTab (int tab);
    void updateTypeUI();
    void updateDistModeUI();
    void openSampleChooser();

    void drawScope (juce::Graphics& g);
    void drawDistortionCurve (juce::Graphics& g, juce::Rectangle<float> r);
    void drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r);
    void drawStereoScope (juce::Graphics& g, juce::Rectangle<float> r);

    NoiseFollowProcessor& proc;
    MonoHardwareLook look;

    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
        int tab = -1;
    };

    std::array<Knob, 32> knobs;
    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::OwnedArray<juce::TextButton> tabButtons;
    juce::OwnedArray<juce::TextButton> distButtons;

    juce::TextButton audioPitchButton { "AUDIO PITCH" };
    juce::TextButton importButton     { "IMPORT AUDIO" };
    juce::TextButton scButton         { "SIDECHAIN" };
    juce::TextButton soloButton       { "SOLO NOISE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> audioPitchAtt, scAtt, soloAtt;
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Rectangle<int> scopeArea;
    juce::Rectangle<int> rackArea;
    juce::Rectangle<int> distVisArea, eqVisArea, stereoVisArea;

    std::vector<juce::Point<float>> particles;
    juce::Random rnd;
    int activeTab = 0;
    bool isDraggingFile = false;
};
