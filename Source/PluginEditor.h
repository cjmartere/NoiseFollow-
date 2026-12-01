#pragma once
#include "PluginProcessor.h"

class MonoStudioLook : public juce::LookAndFeel_V4
{
public:
    MonoStudioLook();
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
    void updateTypeUI();
    void openSampleChooser();

    NoiseFollowProcessor& proc;
    MonoStudioLook look;

    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
    };

    std::array<Knob, 15> knobs;
    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::TextButton importButton { "IMPORT AUDIO" };
    juce::TextButton scButton { "SIDECHAIN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> scAtt;
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Rectangle<int> scopeArea;
    std::vector<juce::Point<float>> particles;
    juce::Random rnd;
    int lastType = -1;
    bool isDraggingFile = false;
};
