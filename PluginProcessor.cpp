#include "PluginProcessor.h"
#include "PluginEditor.h"

// Frecuencias centrales ISO de 1/3 de octava (20 Hz - 20 kHz)
const std::array<float, GraphicEQ31Processor::numBands> GraphicEQ31Processor::centreFreqs = {
    20.f, 25.f, 31.5f, 40.f, 50.f, 63.f, 80.f, 100.f, 125.f, 160.f,
    200.f, 250.f, 315.f, 400.f, 500.f, 630.f, 800.f, 1000.f, 1250.f, 1600.f,
    2000.f, 2500.f, 3150.f, 4000.f, 5000.f, 6300.f, 8000.f, 10000.f, 12500.f, 16000.f, 20000.f };

GraphicEQ31Processor::GraphicEQ31Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < numBands; ++i)
        bandParams[(size_t) i] = apvts.getRawParameterValue ("b" + juce::String (i));
    outParam    = apvts.getRawParameterValue ("out");
    bypassParam = apvts.getRawParameterValue ("bypass");
    lastGains.fill (999.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout GraphicEQ31Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < numBands; ++i)
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "b" + juce::String (i), 1 },
            juce::String (centreFreqs[(size_t) i]) + " Hz",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "out", 1 }, "Output",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));
    return layout;
}

bool GraphicEQ31Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
           && out == l.getMainInputChannelSet();
}

void GraphicEQ31Processor::prepareToPlay (double sr, int)
{
    currentSampleRate = sr;
    for (auto& ch : filters)
        for (auto& f : ch)
        {
            f.coefficients = new Coeffs (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
            f.reset();
        }
    lastGains.fill (999.0f);
    lastOutGain = juce::Decibels::decibelsToGain (outParam->load());
    updateFilters();
}

void GraphicEQ31Processor::updateFilters()
{
    constexpr float Q = 4.318f; // ~1/3 de octava
    for (int b = 0; b < numBands; ++b)
    {
        const float g = bandParams[(size_t) b]->load();
        if (std::abs (g - lastGains[(size_t) b]) < 1.0e-4f) continue;
        lastGains[(size_t) b] = g;

        const float f = centreFreqs[(size_t) b];
        Coeffs::Ptr c;
        if (std::abs (g) < 0.01f || f >= 0.45f * (float) currentSampleRate)
            c = new Coeffs (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        else
            c = Coeffs::makePeakFilter (currentSampleRate, f, Q, juce::Decibels::decibelsToGain (g));

        for (auto& ch : filters)
            ch[(size_t) b].coefficients = c;
    }
}

void GraphicEQ31Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (bypassParam->load() > 0.5f) return;

    updateFilters();

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();
    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
        {
            float x = d[i];
            for (auto& f : filters[(size_t) ch])
                x = f.processSample (x);
            d[i] = x;
        }
    }

    const float og = juce::Decibels::decibelsToGain (outParam->load());
    buffer.applyGainRamp (0, n, lastOutGain, og);
    lastOutGain = og;
}

void GraphicEQ31Processor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void GraphicEQ31Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* GraphicEQ31Processor::createEditor()
{
    return new GraphicEQ31Editor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GraphicEQ31Processor();
}
