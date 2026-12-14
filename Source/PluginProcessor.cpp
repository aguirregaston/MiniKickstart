#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

//==============================================================================
namespace
{
    constexpr double attackTimeSeconds = 0.003; // 3 ms micro-fade
    constexpr double maxAttackPhase    = 0.02;  // never occupy more than 2% of a cycle
    constexpr double gainSmoothingSeconds = 0.002;
    constexpr double mixSmoothingSeconds  = 0.020;
}

//==============================================================================
MiniKickstartAudioProcessor::MiniKickstartAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    mixParameter   = apvts.getRawParameterValue ("mix");
    curveParameter = apvts.getRawParameterValue ("curve");
    rateParameter  = apvts.getRawParameterValue ("rate");
}

juce::AudioProcessorValueTreeState::ParameterLayout
MiniKickstartAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 },
        "Mix",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f },
        1.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "curve", 1 },
        "Curve",
        juce::NormalisableRange<float> { 0.1f, 4.0f, 0.01f },
        1.5f));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rate", 1 },
        "Rate",
        juce::StringArray { "1/1", "1/2", "1/4", "1/8" },
        2)); // "1/4"

    return layout;
}

//==============================================================================
void MiniKickstartAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);

    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    gainSmoother.reset (currentSampleRate, gainSmoothingSeconds);
    mixSmoother.reset  (currentSampleRate, mixSmoothingSeconds);

    gainSmoother.setCurrentAndTargetValue (1.0f);

    const auto initialMix = mixParameter != nullptr ? mixParameter->load() : 1.0f;
    mixSmoother.setCurrentAndTargetValue (initialMix);
}

void MiniKickstartAudioProcessor::releaseResources()
{
}

bool MiniKickstartAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainInput  = layouts.getMainInputChannelSet();
    const auto& mainOutput = layouts.getMainOutputChannelSet();

    if (mainInput != mainOutput)
        return false;

    return mainInput == juce::AudioChannelSet::mono()
        || mainInput == juce::AudioChannelSet::stereo();
}

//==============================================================================
double MiniKickstartAudioProcessor::getBeatsPerCycle (int rateIndex) noexcept
{
    switch (rateIndex)
    {
        case 0:  return 4.0; // 1/1  (whole note)
        case 1:  return 2.0; // 1/2  (half note)
        case 2:  return 1.0; // 1/4  (quarter note / one beat)
        case 3:  return 0.5; // 1/8  (eighth note)
        default: return 1.0;
    }
}

float MiniKickstartAudioProcessor::computeEnvelope (double phase, double attackPhase, float curve) noexcept
{
    // The attack fades the gain from unity down to the bottom of the curve,
    // then the rest of the cycle recovers towards unity exponentially.
    if (attackPhase > 0.0 && phase < attackPhase)
    {
        const auto t = static_cast<float> (phase / attackPhase);
        const auto fade = 0.5f * (1.0f + std::cos (juce::MathConstants<float>::pi * t));

        return juce::jlimit (0.0f, 1.0f, fade);
    }

    const auto releasePhase = juce::jlimit (0.0f, 1.0f,
                                            static_cast<float> ((phase - attackPhase)
                                                                / (1.0 - attackPhase)));

    return std::pow (releasePhase, curve);
}

float MiniKickstartAudioProcessor::computeDisplayEnvelope (float phaseInCycle, float curve) noexcept
{
    // A slightly longer attack than the audio path keeps the dip visible in the UI.
    constexpr double displayAttackPhase = 0.02;

    return computeEnvelope (static_cast<double> (juce::jlimit (0.0f, 1.0f, phaseInCycle)),
                            displayAttackPhase,
                            juce::jlimit (0.1f, 4.0f, curve));
}

//==============================================================================
void MiniKickstartAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples  = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    // If the host gives us more output channels than inputs, keep them silent.
    for (int channel = getTotalNumInputChannels(); channel < numChannels; ++channel)
        buffer.clear (channel, 0, numSamples);

    const auto mix      = mixParameter   != nullptr ? mixParameter->load()   : 1.0f;
    const auto curve    = curveParameter != nullptr ? curveParameter->load() : 1.5f;
    const auto rateIndex = rateParameter != nullptr
                             ? juce::roundToInt (rateParameter->load())
                             : 2;

    mixSmoother.setTargetValue (mix);

    //==========================================================================
    bool   isPlaying  = false;
    bool   hasPpq     = false;
    double ppqPosition = 0.0;
    double bpm         = 0.0;

    if (auto* hostPlayHead = getPlayHead())
    {
        if (const auto position = hostPlayHead->getPosition())
        {
            isPlaying = position->getIsPlaying();

            if (const auto ppq = position->getPpqPosition())
            {
                ppqPosition = *ppq;
                hasPpq = true;
            }

            if (const auto tempo = position->getBpm())
                bpm = *tempo;
        }
    }

    const auto transportSynced = isPlaying
                              && hasPpq
                              && bpm > 0.0
                              && currentSampleRate > 0.0;

    //==========================================================================
    // Stopped / no transport information: pass the signal through untouched.
    if (! transportSynced)
    {
        transportPlaying.store (false, std::memory_order_relaxed);
        gainSmoother.setTargetValue (1.0f);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const auto gain     = gainSmoother.getNextValue();
            const auto wetMix   = mixSmoother.getNextValue();
            const auto outGain  = (1.0f - wetMix) + wetMix * gain;

            for (int channel = 0; channel < numChannels; ++channel)
                buffer.setSample (channel, sample, buffer.getSample (channel, sample) * outGain);
        }

        return;
    }

    //==========================================================================
    const auto beatsPerCycle = getBeatsPerCycle (rateIndex);
    const auto tempoSafe     = juce::jmax (bpm, 1.0);
    const auto cycleSeconds  = (60.0 / tempoSafe) * beatsPerCycle;

    const auto attackPhase = juce::jlimit (0.0,
                                           maxAttackPhase,
                                           attackTimeSeconds / cycleSeconds);

    // Cyclic phase in [0, 1) at the start of this block.
    auto phase = std::fmod (ppqPosition / beatsPerCycle, 1.0);
    if (phase < 0.0)
        phase += 1.0;

    const auto ppqPerSample   = tempoSafe / (60.0 * currentSampleRate);
    const auto phaseIncrement = ppqPerSample / beatsPerCycle;

    transportPlaying.store (true, std::memory_order_relaxed);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto envelope = computeEnvelope (phase, attackPhase, curve);
        gainSmoother.setTargetValue (envelope);

        const auto gain    = gainSmoother.getNextValue();
        const auto wetMix  = mixSmoother.getNextValue();
        const auto outGain = (1.0f - wetMix) + wetMix * gain;

        for (int channel = 0; channel < numChannels; ++channel)
            buffer.setSample (channel, sample, buffer.getSample (channel, sample) * outGain);

        phase += phaseIncrement;
        if (phase >= 1.0)
            phase -= std::floor (phase);
    }

    // Publish the phase for the editor's timer-driven playhead.
    displayPhase.store (static_cast<float> (phase), std::memory_order_relaxed);
}

//==============================================================================
juce::AudioProcessorEditor* MiniKickstartAudioProcessor::createEditor()
{
    return new MiniKickstartAudioProcessorEditor (*this);
}

bool MiniKickstartAudioProcessor::hasEditor() const
{
    return true;
}

//==============================================================================
const juce::String MiniKickstartAudioProcessor::getName() const
{
    return "MiniKickstart";
}

bool MiniKickstartAudioProcessor::acceptsMidi() const   { return false; }
bool MiniKickstartAudioProcessor::producesMidi() const  { return false; }
bool MiniKickstartAudioProcessor::isMidiEffect() const  { return false; }
double MiniKickstartAudioProcessor::getTailLengthSeconds() const { return 0.0; }

//==============================================================================
int MiniKickstartAudioProcessor::getNumPrograms()               { return 1; }
int MiniKickstartAudioProcessor::getCurrentProgram()            { return 0; }
void MiniKickstartAudioProcessor::setCurrentProgram (int)       {}
const juce::String MiniKickstartAudioProcessor::getProgramName (int) { return {}; }
void MiniKickstartAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void MiniKickstartAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MiniKickstartAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MiniKickstartAudioProcessor();
}
