#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// DirichletSpiral
//==============================================================================

void DirichletSpiral::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    float cx = bounds.getWidth()  * 0.5f;
    float cy = bounds.getHeight() * 0.5f;
    float radius = std::min(cx, cy) * 0.85f;

    // Background
    g.setColour(juce::Colour(5, 7, 15));
    g.fillRect(bounds);

    // Draw a faint critical-line indicator circle (sigma=0.5 reference ring)
    g.setColour(juce::Colour(60, 80, 120).withAlpha(0.25f));
    g.drawEllipse(cx - radius * 0.5f, cy - radius * 0.5f,
                  radius, radius, 1.0f);

    double t      = processor.getSimTime();
    float  speed  = processor.getSpeed();
    float  sigma  = processor.getSigma();
    int    note   = processor.getCurrentNote();

    // Fundamental from current MIDI note
    float fund = 440.0f * std::pow(2.0f, (note - 69) / 12.0f);

    float x = cx;
    float y = cy;

    // Scale arms so the total length fits inside the circle
    float totalAmp = 0.0f;
    for (int i = 0; i < processor.getPrimeCount(); ++i)
        totalAmp += std::pow(processor.getPrime(i), -sigma);

    float scale = radius / totalAmp;

    // Draw each prime arm
    for (int i = 0; i < processor.getPrimeCount(); ++i)
    {
        float p   = processor.getPrime(i);
        float amp = std::pow(p, -sigma) * scale;

        // Phase = time * angular_frequency_of_this_partial
        // angular_freq = 2*pi * (fund * p/2) — but we just want a visible rotation rate
        float phase = (float)t * speed * std::log(p)
                    + (float)t * (fund * p / 2.0f) * 0.0001f; // slow visual rotation

        float dx = amp * std::cos(phase);
        float dy = amp * std::sin(phase);

        // Colour: hue shifts from warm (low primes) to cool (high primes)
        float hue = 0.05f + 0.75f * ((float)i / (float)(processor.getPrimeCount() - 1));
        float sat = 0.7f + 0.3f * (1.0f - (float)i / processor.getPrimeCount());
        g.setColour(juce::Colour::fromHSV(hue, sat, 0.95f, 1.0f));

        // Draw arm
        g.drawLine(x, y, x + dx, y + dy, 1.5f);

        // Draw joint dot
        float r = std::max(2.0f, amp * 0.12f);
        g.fillEllipse(x + dx - r, y + dy - r, r * 2.0f, r * 2.0f);

        x += dx;
        y += dy;
    }

    // Draw the tip — a bright dot at the end of all arms
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.fillEllipse(x - 3.5f, y - 3.5f, 7.0f, 7.0f);

    // Trace the last N tip positions as a fading trail (simple: just annotate tip)
    g.setColour(juce::Colours::cyan.withAlpha(0.5f));
    g.drawEllipse(x - 6.0f, y - 6.0f, 12.0f, 12.0f, 1.0f);
}

//==============================================================================
// PrimeToneEditor
//==============================================================================

namespace
{
    const juce::Colour BG      { 8,  10, 20  };
    const juce::Colour PANEL   { 18, 20, 38  };
    const juce::Colour ACCENT  { 80, 180, 220 };
    const juce::Colour TEXT    { 200, 220, 255 };
}

void PrimeToneEditor::setupKnob(juce::Slider& s, juce::Label& l, const juce::String& name)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 16);
    s.setColour(juce::Slider::rotarySliderFillColourId, ACCENT);
    s.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    s.setColour(juce::Slider::textBoxTextColourId, TEXT);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(s);

    l.setText(name, juce::dontSendNotification);
    l.setFont(juce::Font(10.5f));
    l.setColour(juce::Label::textColourId, TEXT);
    l.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(l);
}

PrimeToneEditor::PrimeToneEditor(PrimeToneProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), visualizer(p)
{
    setupKnob(sigmaSlider,   sigmaLabel,   "Sigma");
    setupKnob(crystalSlider, crystalLabel, "Crystal");
    setupKnob(driveSlider,   driveLabel,   "Drive");
    setupKnob(attackSlider,  attackLabel,  "Attack");
    setupKnob(decaySlider,   decayLabel,   "Decay");
    setupKnob(sustainSlider, sustainLabel, "Sustain");
    setupKnob(releaseSlider, releaseLabel, "Release");
    setupKnob(volumeSlider,  volumeLabel,  "Volume");

    sigmaAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "SIGMA",        sigmaSlider);
    crystalAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "CRYSTAL_SPEED",crystalSlider);
    driveAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DRIVE",        driveSlider);
    attackAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "ATTACK",       attackSlider);
    decayAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DECAY",        decaySlider);
    sustainAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "SUSTAIN",      sustainSlider);
    releaseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "RELEASE",      releaseSlider);
    volumeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "VOLUME",       volumeSlider);

    addAndMakeVisible(visualizer);

    setSize(700, 420);
    setResizable(true, true);
    setResizeLimits(500, 300, 1200, 800);
}

void PrimeToneEditor::paint(juce::Graphics& g)
{
    g.fillAll(BG);

    // Title bar
    auto titleArea = getLocalBounds().removeFromTop(36).toFloat();
    g.setColour(PANEL);
    g.fillRect(titleArea);
    g.setColour(ACCENT);
    g.setFont(juce::Font(16.0f, juce::Font::bold));
    g.drawText("Prime Tone  —  Prime-Partial Synthesizer", titleArea, juce::Justification::centred);

    // Sigma info text
    float sigma = audioProcessor.getSigma();
    juce::String sigmaInfo;
    if (sigma < 0.3f)       sigmaInfo = "Sigma: all partials equal weight (buzzy)";
    else if (sigma < 0.7f)  sigmaInfo = "Sigma: critical line zone (inharmonic shimmer)";
    else if (sigma < 1.2f)  sigmaInfo = "Sigma: upper partials fading (warming)";
    else                    sigmaInfo = "Sigma: only fundamental audible (pure)";

    g.setColour(TEXT.withAlpha(0.55f));
    g.setFont(juce::Font(9.5f));
    g.drawText(sigmaInfo, getLocalBounds().removeFromBottom(20).toFloat(),
               juce::Justification::centred);
}

void PrimeToneEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(36);   // title
    area.removeFromBottom(20); // sigma info text

    // Visualizer on the right
    visualizer.setBounds(area.removeFromRight(area.getWidth() / 2));

    // Knobs on the left in a 2×4 grid
    const int cols  = 2;
    const int rows  = 4;
    int kw = area.getWidth()  / cols;
    int kh = area.getHeight() / rows;

    std::pair<juce::Slider*, juce::Label*> knobs[] = {
        {&sigmaSlider,   &sigmaLabel},
        {&crystalSlider, &crystalLabel},
        {&driveSlider,   &driveLabel},
        {&volumeSlider,  &volumeLabel},
        {&attackSlider,  &attackLabel},
        {&decaySlider,   &decayLabel},
        {&sustainSlider, &sustainLabel},
        {&releaseSlider, &releaseLabel},
    };

    for (int i = 0; i < 8; ++i)
    {
        int col = i % cols;
        int row = i / cols;
        auto cell = juce::Rectangle<int>(
            area.getX() + col * kw,
            area.getY() + row * kh,
            kw, kh);

        int margin  = 6;
        auto inner  = cell.reduced(margin);
        int  lh     = 14;
        auto lRect  = inner.removeFromBottom(lh);

        knobs[i].first ->setBounds(inner.reduced(4));
        knobs[i].second->setBounds(lRect);
    }
}
