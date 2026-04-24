#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <cmath>

//==============================================================================
// Prime Tone — Polyphonic synthesizer using prime-indexed partials
//
// Each voice sums sinusoidal partials at frequencies:
//   partial_k = fundamental * primes[k] / 2.0
//
// Amplitude of partial_k = primes[k]^(-sigma)
// At sigma=0.5 (Riemann critical line): richest inharmonic texture
// At sigma->1:  upper partials fade, tone becomes purer
// At sigma->0:  all partials equal weight, harsh and buzzy
//
// Optionally: partials phase-modulate each other at log(p) rates (Crystal mode)
//==============================================================================

static constexpr int NUM_PRIMES = 8;
static constexpr int MAX_VOICES = 8;

static constexpr float PRIMES[NUM_PRIMES] = {
    2.0f, 3.0f, 5.0f, 7.0f, 11.0f, 13.0f, 17.0f, 19.0f
};

//==============================================================================
struct PrimeVoice
{
    bool  active      = false;
    int   midiNote    = 60;
    float fundamental = 440.0f;

    // Per-partial state
    float phase   [NUM_PRIMES] = {};
    float phaseInc[NUM_PRIMES] = {};   // set when note-on

    // ADSR
    enum class State { Idle, Attack, Decay, Sustain, Release } envState = State::Idle;
    float envLevel   = 0.0f;
    float noteOnVel  = 1.0f;

    void noteOn  (int note, float velocity, double sampleRate,
                  float sigma, float crystalSpeed);
    void noteOff ();
    float process(double sampleRate,
                  float sigma, float drive, float crystalSpeed,
                  float attack, float decay, float sustain, float release,
                  double& t_sim);
};

//==============================================================================
class PrimeToneProcessor : public juce::AudioProcessor
{
public:
    PrimeToneProcessor();
    ~PrimeToneProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void stopAllVoices();
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Prime Tone"; }
    bool   acceptsMidi()   const override { return true; }
    bool   producesMidi()  const override { return false; }
    bool   isMidiEffect()  const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int  getNumPrograms()  override { return 1; }
    int  getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& d) override
        { if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, d); }
    void setStateInformation (const void* d, int s) override
        { if (auto xml = getXmlFromBinary(d, s)) apvts.replaceState(juce::ValueTree::fromXml(*xml)); }

    //==========================================================================
    // For visualizer
    double getSimTime()    const { return t_sim.load(); }
    float  getSpeed()      const { return crystalSpeedParam ? crystalSpeedParam->load() : 0.3f; }
    float  getSigma()      const { return sigmaParam        ? sigmaParam->load()        : 0.5f; }
    int    getPrimeCount() const { return NUM_PRIMES; }
    float  getPrime(int i) const { return PRIMES[i]; }
    int    getCurrentNote()const { return currentNoteForViz.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::array<PrimeVoice, MAX_VOICES> voices;

    std::atomic<float>* sigmaParam        = nullptr;
    std::atomic<float>* crystalSpeedParam = nullptr;
    std::atomic<float>* driveParam        = nullptr;
    std::atomic<float>* attackParam       = nullptr;
    std::atomic<float>* decayParam        = nullptr;
    std::atomic<float>* sustainParam      = nullptr;
    std::atomic<float>* releaseParam      = nullptr;
    std::atomic<float>* volumeParam       = nullptr;

    std::atomic<double> t_sim            { 0.0 };
    std::atomic<int>    currentNoteForViz{ 60  };

    double currentSampleRate = 44100.0;

    int findFreeVoice() const;
    int findVoiceForNote(int note) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PrimeToneProcessor)
};
