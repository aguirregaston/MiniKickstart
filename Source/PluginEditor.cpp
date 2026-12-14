#include "PluginEditor.h"

#include <cmath>

//==============================================================================
namespace
{
    const juce::Colour kBackground    { 0xff18181b };
    const juce::Colour kPanel         { 0xff27272a };
    const juce::Colour kPanelDeep     { 0xff202024 };
    const juce::Colour kOutline       { 0xff3f3f46 };
    const juce::Colour kAccent        { 0xff06b6d4 };
    const juce::Colour kTextPrimary   { 0xffe4e4e7 };
    const juce::Colour kTextSecondary { 0xffa1a1aa };
    const juce::Colour kTextMuted     { 0xff71717a };

    juce::Font boldFont (float height)
    {
        return juce::Font (juce::FontOptions (height).withStyle ("Bold"));
    }
}

//==============================================================================
MiniKickstartLookAndFeel::MiniKickstartLookAndFeel()
{
    setColourScheme ({ kBackground,   // windowBackground
                       kPanel,        // widgetBackground
                       kPanelDeep,    // menuBackground
                       kOutline,      // outline
                       kTextPrimary,  // defaultText
                       kAccent,       // defaultFill
                       kBackground,   // highlightedText
                       kAccent,       // highlightedFill
                       kTextPrimary }); // menuText
}

void MiniKickstartLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y,
                                                 int width, int height,
                                                 float sliderPosProportional,
                                                 float rotaryStartAngle,
                                                 float rotaryEndAngle,
                                                 juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto centre = bounds.getCentre();
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 2.0f;
    const auto ringRadius = radius - 2.0f;
    const auto angle = rotaryStartAngle
                     + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const auto isActive = slider.isMouseOverOrDragging();

    // Unfilled track.
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);

    g.setColour (kOutline.withAlpha (0.55f));
    g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Filled portion of the track, with a soft glow.
    if (sliderPosProportional > 0.001f)
    {
        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, ringRadius, ringRadius, 0.0f,
                                rotaryStartAngle, angle, true);

        const auto arcColour = isActive ? kAccent.brighter (0.12f) : kAccent;

        g.setColour (arcColour.withAlpha (0.16f));
        g.strokePath (valueArc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

        g.setColour (arcColour);
        g.strokePath (valueArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
    }

    // Knob body.
    const auto bodyRadius = ringRadius - 9.0f;
    const auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f)
                          .withCentre (centre);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff33333a), centre.x, body.getY(),
                                             juce::Colour (0xff1c1c20), centre.x, body.getBottom(),
                                             false));
    g.fillEllipse (body);

    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (body.reduced (0.5f), 1.0f);

    // Pointer.
    const juce::Point<float> direction { std::sin (angle), -std::cos (angle) };
    const auto inner = centre + direction * (bodyRadius * 0.30f);
    const auto outer = centre + direction * (bodyRadius - 3.0f);

    g.setColour (kAccent.withAlpha (0.20f));
    g.drawLine ({ inner, outer }, 6.0f);

    g.setColour (kAccent);
    g.drawLine ({ inner, outer }, 2.4f);

    g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (outer));
}

void MiniKickstartLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height,
                                             bool, int, int, int, int,
                                             juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f,
                                                static_cast<float> (width),
                                                static_cast<float> (height)).reduced (0.5f);

    g.setColour (kPanelDeep);
    g.fillRoundedRectangle (bounds, 7.0f);

    const auto focused = box.hasKeyboardFocus (false);
    g.setColour (focused ? kAccent.withAlpha (0.70f) : kOutline.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds, 7.0f, 1.0f);

    const juce::Point<float> arrowCentre { static_cast<float> (width) - 16.0f,
                                           static_cast<float> (height) * 0.5f };

    juce::Path arrow;
    arrow.startNewSubPath (arrowCentre.x - 4.0f, arrowCentre.y - 2.0f);
    arrow.lineTo (arrowCentre.x, arrowCentre.y + 2.5f);
    arrow.lineTo (arrowCentre.x + 4.0f, arrowCentre.y - 2.0f);

    g.setColour (kAccent);
    g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

juce::Label* MiniKickstartLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox (slider);

    label->setFont (boldFont (11.5f));
    label->setColour (juce::Label::textColourId, kTextPrimary);
    label->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    label->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    label->setColour (juce::Label::textWhenEditingColourId, kTextPrimary);
    label->setColour (juce::Label::backgroundWhenEditingColourId, kPanel);
    label->setColour (juce::Label::outlineWhenEditingColourId, kAccent.withAlpha (0.65f));

    return label;
}

juce::Font MiniKickstartLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return boldFont (12.0f);
}

juce::Font MiniKickstartLookAndFeel::getPopupMenuFont()
{
    return boldFont (12.0f);
}

//==============================================================================
MiniKickstartEnvelopeDisplay::MiniKickstartEnvelopeDisplay (MiniKickstartAudioProcessor& p)
    : processor (p)
{
    mixParameter   = p.apvts.getRawParameterValue ("mix");
    curveParameter = p.apvts.getRawParameterValue ("curve");

    setInterceptsMouseClicks (false, false);
    startTimerHz (60);
}

float MiniKickstartEnvelopeDisplay::loadValue (const std::atomic<float>* parameter,
                                               float fallback) noexcept
{
    return parameter != nullptr ? parameter->load (std::memory_order_relaxed) : fallback;
}

void MiniKickstartEnvelopeDisplay::timerCallback()
{
    repaint();
}

void MiniKickstartEnvelopeDisplay::paint (juce::Graphics& g)
{
    const auto panel = getLocalBounds().toFloat();

    g.setColour (kPanel);
    g.fillRoundedRectangle (panel, 10.0f);

    g.setColour (kOutline.withAlpha (0.35f));
    g.drawRoundedRectangle (panel.reduced (0.5f), 10.0f, 1.0f);

    //==========================================================================
    const auto isPlaying = processor.isTransportPlaying();

    auto caption = getLocalBounds().reduced (12, 0);
    caption.setY (9);
    caption.setHeight (14);

    g.setFont (boldFont (8.5f));
    g.setColour (kTextMuted.withAlpha (0.9f));
    g.drawText ("SIDECHAIN ENVELOPE", caption, juce::Justification::centredLeft, false);

    auto status = caption.removeFromRight (56);
    g.setColour (isPlaying ? kAccent : kTextMuted.withAlpha (0.7f));
    g.fillEllipse (static_cast<float> (status.getX()),
                   static_cast<float> (status.getCentreY()) - 2.5f, 5.0f, 5.0f);

    g.setFont (boldFont (8.5f));
    g.setColour (isPlaying ? kAccent : kTextMuted.withAlpha (0.7f));
    g.drawText (isPlaying ? "LIVE" : "IDLE", status.withTrimmedLeft (10),
                juce::Justification::centredRight, false);

    //==========================================================================
    const auto plot = panel.reduced (14.0f, 0.0f)
                           .withTrimmedTop (28.0f)
                           .withTrimmedBottom (12.0f);

    g.setColour (juce::Colours::white.withAlpha (0.045f));

    for (int i = 1; i < 4; ++i)
    {
        const auto x = plot.getX() + plot.getWidth() * static_cast<float> (i) / 4.0f;
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 1.0f);
    }

    for (int i = 1; i < 3; ++i)
    {
        const auto y = plot.getY() + plot.getHeight() * static_cast<float> (i) / 3.0f;
        g.drawLine (plot.getX(), y, plot.getRight(), y, 1.0f);
    }

    //==========================================================================
    const auto mix   = juce::jlimit (0.0f, 1.0f, loadValue (mixParameter, 1.0f));
    const auto curve = juce::jlimit (0.1f, 4.0f, loadValue (curveParameter, 1.5f));

    auto gainAtPhase = [mix, curve] (float phase)
    {
        const auto envelope = MiniKickstartAudioProcessor::computeDisplayEnvelope (phase, curve);
        return (1.0f - mix) + mix * envelope;
    };

    auto yForGain = [&plot] (float gain)
    {
        return plot.getBottom() - juce::jlimit (0.0f, 1.0f, gain) * plot.getHeight();
    };

    const auto steps = juce::jmax (2, juce::roundToInt (plot.getWidth() * 0.5f));

    juce::Path curveLine;
    juce::Path curveArea;
    curveArea.startNewSubPath (plot.getX(), plot.getBottom());

    for (int i = 0; i <= steps; ++i)
    {
        const auto phase = static_cast<float> (i) / static_cast<float> (steps);
        const juce::Point<float> point { plot.getX() + phase * plot.getWidth(),
                                         yForGain (gainAtPhase (phase)) };

        if (i == 0)
            curveLine.startNewSubPath (point);
        else
            curveLine.lineTo (point);

        curveArea.lineTo (point);
    }

    curveArea.lineTo (plot.getRight(), plot.getBottom());
    curveArea.closeSubPath();

    // Soft fill below the curve.
    g.setGradientFill (juce::ColourGradient (kAccent.withAlpha (0.20f),
                                             plot.getX(), plot.getY(),
                                             kAccent.withAlpha (0.015f),
                                             plot.getX(), plot.getBottom(),
                                             false));
    g.fillPath (curveArea);

    // Glow + stroke.
    g.setColour (kAccent.withAlpha (0.14f));
    g.strokePath (curveLine, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

    g.setColour (kAccent);
    g.strokePath (curveLine, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

    //==========================================================================
    const auto phase = juce::jlimit (0.0f, 0.9999f, processor.getDisplayPhase());
    const auto playX = plot.getX() + phase * plot.getWidth();

    g.setColour (kAccent.withAlpha (isPlaying ? 0.07f : 0.025f));
    g.fillRect (playX - 8.0f, plot.getY(), 16.0f, plot.getHeight());

    g.setColour (juce::Colours::white.withAlpha (isPlaying ? 0.42f : 0.12f));
    g.drawLine (playX, plot.getY(), playX, plot.getBottom(), 1.0f);

    const juce::Point<float> dot { playX, yForGain (gainAtPhase (phase)) };

    if (isPlaying)
    {
        g.setColour (kAccent.withAlpha (0.16f));
        g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (dot));

        g.setColour (kAccent.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (dot));
    }

    g.setColour (isPlaying ? juce::Colours::white : kTextMuted);
    g.fillEllipse (juce::Rectangle<float> (3.5f, 3.5f).withCentre (dot));
}

//==============================================================================
MiniKickstartAudioProcessorEditor::MiniKickstartAudioProcessorEditor (MiniKickstartAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      envelopeDisplay (p)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);

    //==========================================================================
    auto configureKnob = [this] (juce::Slider& slider, double minimum, double maximum,
                                 double interval, double doubleClickValue)
    {
        // Parent the slider first so its text box is created with our look and feel.
        addAndMakeVisible (slider);

        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                    juce::MathConstants<float>::pi * 2.75f,
                                    true);
        slider.setRange (minimum, maximum, interval);
        slider.setDoubleClickReturnValue (true, doubleClickValue);
        slider.setVelocityBasedMode (false);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
    };

    configureKnob (mixSlider, 0.0, 1.0, 0.001, 1.0);
    configureKnob (curveSlider, 0.1, 4.0, 0.01, 1.5);

    //==========================================================================
    rateBox.addItemList (juce::StringArray { "1/1", "1/2", "1/4", "1/8" }, 1);
    rateBox.setJustificationType (juce::Justification::centredLeft);
    rateBox.setColour (juce::ComboBox::textColourId, kTextPrimary);
    rateBox.setColour (juce::ComboBox::backgroundColourId, kPanelDeep);
    rateBox.setColour (juce::ComboBox::outlineColourId, kOutline.withAlpha (0.55f));
    rateBox.setColour (juce::ComboBox::arrowColourId, kAccent);
    rateBox.setColour (juce::ComboBox::focusedOutlineColourId, kAccent.withAlpha (0.7f));
    addAndMakeVisible (rateBox);

    addAndMakeVisible (envelopeDisplay);

    //==========================================================================
    mixAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "mix", mixSlider);
    curveAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "curve", curveSlider);
    rateAttachment  = std::make_unique<ComboAttachment>  (audioProcessor.apvts, "rate", rateBox);

    // The attachments install the parameters' own text formatters, so override
    // them here and refresh the text boxes.
    mixSlider.textFromValueFunction = [] (double value)
    {
        return juce::String (juce::roundToInt (value * 100.0)) + "%";
    };
    mixSlider.valueFromTextFunction = [] (const juce::String& text)
    {
        return juce::jlimit (0.0, 100.0, text.getDoubleValue()) * 0.01;
    };

    curveSlider.textFromValueFunction = [] (double value)
    {
        return juce::String (value, 2);
    };
    curveSlider.valueFromTextFunction = [] (const juce::String& text)
    {
        return text.getDoubleValue();
    };

    mixSlider.updateText();
    curveSlider.updateText();

    setSize (420, 280);
    setResizable (false, false);
}

MiniKickstartAudioProcessorEditor::~MiniKickstartAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

//==============================================================================
void MiniKickstartAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBackground);

    //==========================================================================
    auto header = juce::Rectangle<int> (16, 10, getWidth() - 32, 28);

    g.setColour (kTextPrimary);
    g.setFont (boldFont (16.0f));
    g.drawText ("MiniKickstart", header, juce::Justification::centredLeft, false);

    auto tag = header.removeFromRight (96);
    g.setColour (kAccent);
    g.fillEllipse (static_cast<float> (tag.getX()),
                   static_cast<float> (tag.getCentreY()) - 3.0f, 6.0f, 6.0f);

    g.setColour (kTextMuted);
    g.setFont (boldFont (9.5f));
    g.drawText ("SIDECHAIN", tag.withTrimmedLeft (14),
                juce::Justification::centredLeft, false);

    //==========================================================================
    g.setFont (boldFont (9.5f));
    g.setColour (kTextSecondary);

    auto mixLabel = juce::Rectangle<int> (mixSlider.getX(), 160, mixSlider.getWidth(), 14);
    g.drawText ("MIX", mixLabel, juce::Justification::centred, false);

    auto curveLabel = juce::Rectangle<int> (curveSlider.getX(), 160, curveSlider.getWidth(), 14);
    g.drawText ("CURVE", curveLabel, juce::Justification::centred, false);

    auto rateLabel = juce::Rectangle<int> (rateBox.getX(), 160, rateBox.getWidth(), 14);
    g.drawText ("RATE", rateLabel, juce::Justification::centredLeft, false);

    // Divider between knobs and rate selector.
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (juce::Rectangle<float> (215.0f, 164.0f, 1.0f, 88.0f));

    //==========================================================================
    g.setFont (boldFont (8.5f));
    g.setColour (kTextMuted.withAlpha (0.75f));
    g.drawText ("SYNC TO HOST TEMPO",
                juce::Rectangle<int> (rateBox.getX(), 222, rateBox.getWidth(), 14),
                juce::Justification::centredLeft, false);
}

void MiniKickstartAudioProcessorEditor::resized()
{
    envelopeDisplay.setBounds (14, 44, getWidth() - 28, 112);

    mixSlider.setBounds (18, 174, 88, 88);
    curveSlider.setBounds (114, 174, 88, 88);

    rateBox.setBounds (236, 182, getWidth() - 236 - 16, 32);
}
