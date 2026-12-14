#pragma once

#include <atomic>

#include <juce_audio_processors/juce_audio_processors.h>

//==============================================================================
/**
    Tempo-synced volume shaper (Kickstart style).

    The processor reads the host transport position and applies a short
    ducking attack followed by an exponential recovery on every rate cycle.
*/
class MiniKickstartAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    MiniKickstartAudioProcessor();
    ~MiniKickstartAudioProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;

    //==============================================================================
    /** Current cycle phase in [0, 1), read by the editor's playhead. */
    float getDisplayPhase() const noexcept  { return displayPhase.load (std::memory_order_relaxed); }

    /** True while the host transport is running and the shaper is tempo-synced. */
    bool isTransportPlaying() const noexcept { return transportPlaying.load (std::memory_order_relaxed); }

    /** Same envelope maths as the audio path, with an exaggerated attack so the
        shape is readable in the editor display. Phase must be in [0, 1].
    */
    static float computeDisplayEnvelope (float phaseInCycle, float curve) noexcept;

private:
    //==============================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    static double getBeatsPerCycle (int rateIndex) noexcept;
    static float computeEnvelope (double phase, double attackPhase, float curve) noexcept;

    //==============================================================================
    std::atomic<float>* mixParameter   = nullptr;
    std::atomic<float>* curveParameter = nullptr;
    std::atomic<float>* rateParameter  = nullptr;

    std::atomic<float> displayPhase     { 0.0f };
    std::atomic<bool>  transportPlaying { false };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSmoother;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiniKickstartAudioProcessor)
};
