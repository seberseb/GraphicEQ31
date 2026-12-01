#pragma once
#include "PluginProcessor.h"

class GraphicEQ31Editor : public juce::AudioProcessorEditor
{
public:
    explicit GraphicEQ31Editor (GraphicEQ31Processor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;

    GraphicEQ31Processor& proc;
    std::array<juce::Slider, GraphicEQ31Processor::numBands> sliders;
    std::array<std::unique_ptr<SliderAtt>, GraphicEQ31Processor::numBands> atts;
    juce::Slider outSlider;
    std::unique_ptr<SliderAtt> outAtt;
    juce::TextButton flatButton { "FLAT" };
    juce::ToggleButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;
    juce::Rectangle<int> sliderArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GraphicEQ31Editor)
};
