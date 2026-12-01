#pragma once
#include "PluginProcessor.h"

class NeonLook : public juce::LookAndFeel_V4
{
public:
    NeonLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

class NoiseFollowEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NoiseFollowEditor (NoiseFollowProcessor&);
    ~NoiseFollowEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void updateTypeButtons();
    NoiseFollowProcessor& proc;
    NeonLook look;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    std::array<Knob, 12> knobs;
    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::TextButton scButton { "SIDECHAIN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> scAtt;
    juce::Rectangle<int> scopeArea;
    std::vector<juce::Point<float>> particles;
    juce::Random rnd; float phase = 0.f;
};
