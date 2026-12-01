#include "PluginEditor.h"

static juce::String freqLabel (float f)
{
    if (f >= 1000.0f)
        return juce::String (f / 1000.0f, f == std::floor (f / 1000.0f) * 1000.0f ? 0 : 2)
                   .trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + "k";
    return juce::String (f, f == std::floor (f) ? 0 : 1);
}

GraphicEQ31Editor::GraphicEQ31Editor (GraphicEQ31Processor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    for (int i = 0; i < GraphicEQ31Processor::numBands; ++i)
    {
        auto& s = sliders[(size_t) i];
        s.setSliderStyle (juce::Slider::LinearVertical);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setDoubleClickReturnValue (true, 0.0);
        s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        s.setColour (juce::Slider::trackColourId, juce::Colour (0xff2fb8ff));
        s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff1c1f24));
        addAndMakeVisible (s);
        atts[(size_t) i] = std::make_unique<SliderAtt> (proc.apvts, "b" + juce::String (i), s);
    }

    outSlider.setSliderStyle (juce::Slider::LinearVertical);
    outSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 18);
    outSlider.setTextValueSuffix (" dB");
    outSlider.setDoubleClickReturnValue (true, 0.0);
    outSlider.setColour (juce::Slider::trackColourId, juce::Colour (0xffffa31a));
    addAndMakeVisible (outSlider);
    outAtt = std::make_unique<SliderAtt> (proc.apvts, "out", outSlider);

    flatButton.onClick = [this]
    {
        for (int i = 0; i < GraphicEQ31Processor::numBands; ++i)
            if (auto* prm = proc.apvts.getParameter ("b" + juce::String (i)))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 (0.0f));
                prm->endChangeGesture();
            }
    };
    addAndMakeVisible (flatButton);

    addAndMakeVisible (bypassButton);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", bypassButton);

    setResizable (true, true);
    setResizeLimits (900, 300, 1900, 700);
    setSize (1200, 420);
}

void GraphicEQ31Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff111316));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("GRAPHIC EQ 31", 16, 8, 250, 28, juce::Justification::centredLeft);

    // Líneas de dB (+12, +6, 0, -6, -12)
    g.setFont (11.0f);
    for (int db : { 12, 6, 0, -6, -12 })
    {
        const float y = (float) sliderArea.getY() + 8.0f
                        + (float) (sliderArea.getHeight() - 16) * (12.0f - (float) db) / 24.0f;
        g.setColour (db == 0 ? juce::Colours::white.withAlpha (0.45f) : juce::Colours::white.withAlpha (0.12f));
        g.drawHorizontalLine ((int) y, (float) sliderArea.getX(), (float) sliderArea.getRight());
        g.setColour (juce::Colours::grey);
        g.drawText ((db > 0 ? "+" : "") + juce::String (db), 2, (int) y - 7, 30, 14, juce::Justification::centredRight);
    }

    // Etiquetas de frecuencia
    const int n = GraphicEQ31Processor::numBands;
    const float w = (float) sliderArea.getWidth() / (float) n;
    g.setColour (juce::Colours::lightgrey);
    g.setFont (juce::FontOptions (juce::jlimit (8.0f, 11.0f, w * 0.42f)));
    for (int i = 0; i < n; ++i)
        g.drawText (freqLabel (GraphicEQ31Processor::centreFreqs[(size_t) i]),
                    (int) ((float) sliderArea.getX() + w * (float) i), sliderArea.getBottom() + 2,
                    (int) w, 16, juce::Justification::centred);
}

void GraphicEQ31Editor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (40);
    bypassButton.setBounds (header.removeFromRight (100).reduced (6));
    flatButton.setBounds (header.removeFromRight (80).reduced (6));

    auto outArea = r.removeFromRight (80).reduced (6);
    outSlider.setBounds (outArea.withTrimmedBottom (20));

    r.removeFromBottom (22);
    r.removeFromLeft (34);
    sliderArea = r.reduced (4, 0);

    const int n = GraphicEQ31Processor::numBands;
    const float w = (float) sliderArea.getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
        sliders[(size_t) i].setBounds ((int) ((float) sliderArea.getX() + w * (float) i), sliderArea.getY(),
                                       (int) w, sliderArea.getHeight());
}
