#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"

//==============================================================================
/** Dark, minimal look shared by the editor's knobs and combo box. */
class MiniKickstartLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    MiniKickstartLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiniKickstartLookAndFeel)
};

//==============================================================================
/** Draws the resulting gain curve plus a playhead that follows the host cycle. */
class MiniKickstartEnvelopeDisplay final : public juce::Component,
                                           private juce::Timer
{
public:
    explicit MiniKickstartEnvelopeDisplay (MiniKickstartAudioProcessor&);

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    static float loadValue (const std::atomic<float>* parameter, float fallback) noexcept;

    MiniKickstartAudioProcessor& processor;
    std::atomic<float>* mixParameter   = nullptr;
    std::atomic<float>* curveParameter = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiniKickstartEnvelopeDisplay)
};

//==============================================================================
class MiniKickstartAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit MiniKickstartAudioProcessorEditor (MiniKickstartAudioProcessor&);
    ~MiniKickstartAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    MiniKickstartAudioProcessor& audioProcessor;

    MiniKickstartLookAndFeel lookAndFeel;
    MiniKickstartEnvelopeDisplay envelopeDisplay;

    juce::Slider mixSlider;
    juce::Slider curveSlider;
    juce::ComboBox rateBox;

    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<SliderAttachment> curveAttachment;
    std::unique_ptr<ComboAttachment>  rateAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MiniKickstartAudioProcessorEditor)
};
