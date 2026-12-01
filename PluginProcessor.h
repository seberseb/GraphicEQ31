#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>

class GraphicEQ31Processor : public juce::AudioProcessor
{
public:
    static constexpr int numBands = 31;
    static const std::array<float, numBands> centreFreqs;

    GraphicEQ31Processor();
    ~GraphicEQ31Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Graphic EQ 31"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateFilters();

    std::array<std::array<Filter, numBands>, 2> filters;
    std::array<float, numBands> lastGains;
    std::array<std::atomic<float>*, numBands> bandParams {};
    std::atomic<float>* outParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;
    double currentSampleRate = 44100.0;
    float lastOutGain = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GraphicEQ31Processor)
};
