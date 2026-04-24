#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// PrimeVoice implementation
//==============================================================================

void PrimeVoice::noteOn(int note, float velocity, double sampleRate,
                        float sigma, float crystalSpeed)
{
    midiNote    = note;
    fundamental = 440.0f * std::pow(2.0f, (note - 69) / 12.0f);
    noteOnVel   = velocity;
    active      = true;
    envState    = State::Attack;
    envLevel    = 0.0f;

    // Set phase increments for each prime partial
    // Partial k lives at frequency: fundamental * primes[k] / 2.0
    // (divide by 2 so the first prime maps to the fundamental)
    for (int k = 0; k < NUM_PRIMES; ++k)
    {
        float freq   = fundamental * PRIMES[k] / 2.0f;
        phaseInc[k]  = juce::MathConstants<float>::twoPi * freq / (float)sampleRate;
        phase[k]     = 0.0f;
    }
}

void PrimeVoice::noteOff()
{
    if (envState != State::Idle)
        envState = State::Release;
}

float PrimeVoice::process(double sampleRate,
                          float sigma, float drive, float crystalSpeed,
                          float attack, float decay, float sustain, float release,
                          double& t_sim)
{
    if (!active) return 0.0f;

    //--- ADSR envelope ---
    const float attackInc   = (attack  > 0.0001f) ? (1.0f / (attack  * (float)sampleRate)) : 1.0f;
    const float decayInc    = (decay   > 0.0001f) ? (1.0f / (decay   * (float)sampleRate)) : 1.0f;
    const float releaseInc  = (release > 0.0001f) ? (1.0f / (release * (float)sampleRate)) : 1.0f;

    switch (envState)
    {
        case State::Attack:
            envLevel += attackInc;
            if (envLevel >= 1.0f) { envLevel = 1.0f; envState = State::Decay; }
            break;
        case State::Decay:
            envLevel -= decayInc * (1.0f - sustain);
            if (envLevel <= sustain) { envLevel = sustain; envState = State::Sustain; }
            break;
        case State::Sustain:
            envLevel = sustain;
            break;
        case State::Release:
            envLevel -= releaseInc;
            if (envLevel <= 0.0f) { envLevel = 0.0f; active = false; envState = State::Idle; }
            break;
        case State::Idle:
        default:
            return 0.0f;
    }

    //--- Sum prime partials ---
    // Amplitude of partial k = primes[k]^(-sigma)
    // This is the Dirichlet series weighting on the critical line when sigma=0.5
    float out = 0.0f;
    float totalAmp = 0.0f;

    for (int k = 0; k < NUM_PRIMES; ++k)
    {
        float amp = std::pow(PRIMES[k], -sigma);
        totalAmp += amp;

        // Optional: Crystal-mode phase modulation
        // Each partial gets a small PM from the prime LFO (like the VST effect)
        // This creates the never-repeating shimmer
        float crystalMod = crystalSpeed * std::sin(
            (float)t_sim * crystalSpeed * std::log(PRIMES[k])
        );

        out += amp * std::sin(phase[k] + crystalMod);

        // Advance phase
        phase[k] += phaseInc[k];
        if (phase[k] > juce::MathConstants<float>::twoPi)
            phase[k] -= juce::MathConstants<float>::twoPi;
    }

    // Normalise so total amplitude is consistent regardless of sigma
    if (totalAmp > 0.0f) out /= totalAmp;

    //--- Mexican Hat waveshaper (from Prime Crystal) ---
    // V(x) = 1.5x - 0.5x^3  (soft-clip with harmonic richness)
    if (drive > 1.0f)
    {
        float x = out * drive;
        out = 1.5f * x - 0.5f * x * x * x;
        out = juce::jlimit(-1.0f, 1.0f, out);
    }

    return out * envLevel * noteOnVel;
}

//==============================================================================
// PrimeToneProcessor
//==============================================================================

PrimeToneProcessor::PrimeToneProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, juce::Identifier("PrimeTone"), createParameterLayout())
{
    sigmaParam        = apvts.getRawParameterValue("SIGMA");
    crystalSpeedParam = apvts.getRawParameterValue("CRYSTAL_SPEED");
    driveParam        = apvts.getRawParameterValue("DRIVE");
    attackParam       = apvts.getRawParameterValue("ATTACK");
    decayParam        = apvts.getRawParameterValue("DECAY");
    sustainParam      = apvts.getRawParameterValue("SUSTAIN");
    releaseParam      = apvts.getRawParameterValue("RELEASE");
    volumeParam       = apvts.getRawParameterValue("VOLUME");
}

juce::AudioProcessorValueTreeState::ParameterLayout PrimeToneProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Sigma: the critical line knob.  0.5 = richest inharmonic, 1.0 = pure, 0.1 = buzz
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "SIGMA", "Sigma", juce::NormalisableRange<float>(0.05f, 2.0f, 0.01f, 0.5f), 0.5f));

    // Crystal Speed: how fast the prime LFOs modulate partial phases
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "CRYSTAL_SPEED", "Crystal Speed",
        juce::NormalisableRange<float>(0.0f, 3.0f, 0.01f), 0.0f));

    // Mexican Hat drive on output waveshaper
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRIVE", "Drive",
        juce::NormalisableRange<float>(1.0f, 4.0f, 0.01f), 1.0f));

    // ADSR
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "ATTACK",  "Attack",  juce::NormalisableRange<float>(0.001f, 4.0f, 0.001f, 0.3f), 0.01f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DECAY",   "Decay",   juce::NormalisableRange<float>(0.001f, 4.0f, 0.001f, 0.3f), 0.3f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "SUSTAIN", "Sustain", juce::NormalisableRange<float>(0.0f,   1.0f, 0.01f),        0.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "RELEASE", "Release", juce::NormalisableRange<float>(0.001f, 6.0f, 0.001f, 0.3f), 0.8f));

    // Master volume
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "VOLUME", "Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.7f));

    return { params.begin(), params.end() };
}

void PrimeToneProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;
    for (auto& v : voices)
    {
        v.active   = false;
        v.envState = PrimeVoice::State::Idle;
        v.envLevel = 0.0f;
    }
    t_sim.store(0.0);
}

void PrimeToneProcessor::releaseResources()
{
    stopAllVoices();
}

void PrimeToneProcessor::stopAllVoices()
{
    for (auto& v : voices)
    {
        v.active   = false;
        v.envState = PrimeVoice::State::Idle;
        v.envLevel = 0.0f;
    }
}

int PrimeToneProcessor::findFreeVoice() const
{
    // 1. Prefer a truly idle voice
    for (int i = 0; i < MAX_VOICES; ++i)
        if (!voices[i].active) return i;

    // 2. Steal the quietest releasing voice
    float minLevel = 1.0f;
    int   best     = 0;
    for (int i = 0; i < MAX_VOICES; ++i)
    {
        if (voices[i].envState == PrimeVoice::State::Release && voices[i].envLevel < minLevel)
        {
            minLevel = voices[i].envLevel;
            best     = i;
        }
    }
    return best;
}

int PrimeToneProcessor::findVoiceForNote(int note) const
{
    for (int i = 0; i < MAX_VOICES; ++i)
        if (voices[i].active && voices[i].midiNote == note) return i;
    return -1;
}

void PrimeToneProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Grab parameters once per block
    const float sigma       = sigmaParam        ? sigmaParam->load()        : 0.5f;
    const float crystalSpd  = crystalSpeedParam ? crystalSpeedParam->load() : 0.0f;
    const float drive       = driveParam        ? driveParam->load()        : 1.0f;
    const float attack      = attackParam       ? attackParam->load()       : 0.01f;
    const float decay       = decayParam        ? decayParam->load()        : 0.3f;
    const float sustain     = sustainParam      ? sustainParam->load()      : 0.6f;
    const float release     = releaseParam      ? releaseParam->load()      : 0.8f;
    const float volume      = volumeParam       ? volumeParam->load()       : 0.7f;

    auto* outL = buffer.getWritePointer(0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    double local_t = t_sim.load();
    int currentSample = 0;

    // Process MIDI events inline with audio
    for (const auto meta : midiMessages)
    {
        int eventSample = meta.samplePosition;

        // Render up to the event position
        for (; currentSample < eventSample; ++currentSample)
        {
            float sample = 0.0f;
            for (auto& v : voices)
                sample += v.process(currentSampleRate, sigma, drive, crystalSpd,
                                    attack, decay, sustain, release, local_t);

            sample *= volume / (float)MAX_VOICES;
            outL[currentSample]  = sample;
            if (outR) outR[currentSample] = sample;

            local_t += 1.0 / currentSampleRate;
        }

        // Handle the MIDI message
        auto msg = meta.getMessage();
        if (msg.isNoteOn() && msg.getVelocity() > 0)
        {
            int note = msg.getNoteNumber();
            currentNoteForViz.store(note);

            // If this note is already sounding, retrigger it
            int existing = findVoiceForNote(note);
            int vi = (existing >= 0) ? existing : findFreeVoice();
            voices[vi].noteOn(note, msg.getFloatVelocity(),
                              currentSampleRate, sigma, crystalSpd);
        }
        else if (msg.isNoteOff() || (msg.isNoteOn() && msg.getVelocity() == 0))
        {
            int vi = findVoiceForNote(msg.getNoteNumber());
            if (vi >= 0) voices[vi].noteOff();
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            for (auto& v : voices) v.noteOff();
        }
        else if (msg.isController())
        {
            // CC 120 = all sound off (hard stop), CC 123 = all notes off (soft)
            if (msg.getControllerNumber() == 120)
                stopAllVoices();
            else if (msg.getControllerNumber() == 123)
                for (auto& v : voices) v.noteOff();
        }
    }

    // Render remaining samples after last event
    for (int s = currentSample; s < buffer.getNumSamples(); ++s)
    {
        float sample = 0.0f;
        for (auto& v : voices)
            sample += v.process(currentSampleRate, sigma, drive, crystalSpd,
                                attack, decay, sustain, release, local_t);

        sample *= volume / (float)MAX_VOICES;
        outL[s]  = sample;
        if (outR) outR[s] = sample;

        local_t += 1.0 / currentSampleRate;
    }

    t_sim.store(local_t);
}

juce::AudioProcessorEditor* PrimeToneProcessor::createEditor()
{
    return new PrimeToneEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PrimeToneProcessor();
}
