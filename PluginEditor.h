#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
// Dirichlet Spiral: shows the prime arm at the current note's fundamental
//==============================================================================
class DirichletSpiral : public juce::Component, public juce::Timer
{
public:
    explicit DirichletSpiral(PrimeToneProcessor& p) : processor(p)
    {
        startTimerHz(30);
    }

    void paint(juce::Graphics& g) override;
    void timerCallback() override { repaint(); }

private:
    PrimeToneProcessor& processor;
};

//==============================================================================
// Main editor
//==============================================================================
class PrimeToneEditor : public juce::AudioProcessorEditor
{
public:
    explicit PrimeToneEditor(PrimeToneProcessor&);
    ~PrimeToneEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PrimeToneProcessor& audioProcessor;

    DirichletSpiral visualizer;

    // Knobs
    juce::Slider sigmaSlider;
    juce::Slider crystalSlider;
    juce::Slider driveSlider;
    juce::Slider attackSlider;
    juce::Slider decaySlider;
    juce::Slider sustainSlider;
    juce::Slider releaseSlider;
    juce::Slider volumeSlider;

    // Labels
    juce::Label sigmaLabel;
    juce::Label crystalLabel;
    juce::Label driveLabel;
    juce::Label attackLabel;
    juce::Label decayLabel;
    juce::Label sustainLabel;
    juce::Label releaseLabel;
    juce::Label volumeLabel;

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sigmaAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> crystalAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sustainAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeAtt;

    void setupKnob(juce::Slider& s, juce::Label& l, const juce::String& name);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PrimeToneEditor)
};
