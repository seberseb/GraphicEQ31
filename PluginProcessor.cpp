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
    inParam     = apvts.getRawParameterValue ("in");
    outParam    = apvts.getRawParameterValue ("out");
    bypassParam = apvts.getRawParameterValue ("bypass");
    satParam    = apvts.getRawParameterValue ("sat");
    mixParam    = apvts.getRawParameterValue ("mix");
    xfmrParam   = apvts.getRawParameterValue ("xfmr");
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
        juce::ParameterID { "in", 1 }, "Input",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "out", 1 }, "Output",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "decay", 1 }, "Analyzer Decay",
        juce::NormalisableRange<float> (5.0f, 80.0f, 1.0f), 25.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sat", 1 }, "Saturation Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "Saturation Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "xfmr", 1 }, "Transformer",
        juce::StringArray { "Nickel", "Iron", "Steel" }, 0));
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
    for (size_t ch = 0; ch < 2; ++ch)
    {
        preShelf[ch].coefficients  = new Coeffs (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        postShelf[ch].coefficients = new Coeffs (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        colour[ch].coefficients = new Coeffs (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        preShelf[ch].reset();
        postShelf[ch].reset();
        colour[ch].reset();
    }
    dcX.fill (0.0f);
    dcY.fill (0.0f);
    lastXfmr = -1;
    lastK = juce::Decibels::decibelsToGain (satParam->load() / 100.0f * 24.0f);
    lastMix = mixParam->load() / 100.0f;
    lastGains.fill (999.0f);
    lastInGain  = juce::Decibels::decibelsToGain (inParam->load());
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

void GraphicEQ31Processor::pushToFifo (const juce::AudioBuffer<float>& buffer)
{
    const int n = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (n <= 0 || numCh <= 0) return;

    int s1, z1, s2, z2;
    fifo.prepareToWrite (n, s1, z1, s2, z2);

    auto mono = [&] (int idx)
    {
        float v = buffer.getReadPointer (0)[idx];
        if (numCh > 1) v = 0.5f * (v + buffer.getReadPointer (1)[idx]);
        return v;
    };
    for (int i = 0; i < z1; ++i) fifoBuffer[(size_t) (s1 + i)] = mono (i);
    for (int i = 0; i < z2; ++i) fifoBuffer[(size_t) (s2 + i)] = mono (z1 + i);
    fifo.finishedWrite (z1 + z2);
}

int GraphicEQ31Processor::popSamples (float* dest, int maxNum)
{
    int s1, z1, s2, z2;
    fifo.prepareToRead (maxNum, s1, z1, s2, z2);
    for (int i = 0; i < z1; ++i) dest[i] = fifoBuffer[(size_t) (s1 + i)];
    for (int i = 0; i < z2; ++i) dest[z1 + i] = fifoBuffer[(size_t) (s2 + i)];
    fifo.finishedRead (z1 + z2);
    return z1 + z2;
}

// Saturacion estilo transformador de salida del Shadow Hills Mastering Compressor.
// Se basa en las caracteristicas documentadas del original (es una aproximacion,
// no un modelo de circuito):
//  Nickel: la menor distorsion, graves naturales y leve realce de agudos extremos
//  Iron:   etapa Class-A con distorsion de orden par y leve realce cerca de 110 Hz
//  Steel:  la mayor distorsion (aun suave) y leve realce cerca de 40 Hz
void GraphicEQ31Processor::applySaturation (juce::AudioBuffer<float>& buffer)
{
    const int n = buffer.getNumSamples();
    const int type = juce::jlimit (0, 2, (int) std::lround (xfmrParam->load()));
    const float kScale = type == 0 ? 0.55f : (type == 2 ? 1.3f : 1.0f);
    const float kFull = juce::Decibels::decibelsToGain (satParam->load() / 100.0f * 24.0f);
    const float kTarget = 1.0f + (kFull - 1.0f) * kScale;
    const float mixTarget = mixParam->load() / 100.0f;

    if (kTarget <= 1.0001f && lastK <= 1.0001f)
    {
        lastK = 1.0f;
        lastMix = mixTarget;
        return;
    }

    if (type != lastXfmr)
    {
        lastXfmr = type;
        const float sr = (float) currentSampleRate;
        const float emph = type == 0 ? 1.5f : 3.0f; // los transformadores saturan primero en graves
        Coeffs::Ptr pre  = Coeffs::makeLowShelf (currentSampleRate, 100.0f, 0.707f, juce::Decibels::decibelsToGain (emph));
        Coeffs::Ptr post = Coeffs::makeLowShelf (currentSampleRate, 100.0f, 0.707f, juce::Decibels::decibelsToGain (-emph));
        Coeffs::Ptr col;
        if (type == 0)
            col = Coeffs::makeHighShelf (currentSampleRate, juce::jmin (10000.0f, 0.4f * sr), 0.707f, juce::Decibels::decibelsToGain (1.5f));
        else if (type == 1)
            col = Coeffs::makePeakFilter (currentSampleRate, 110.0f, 0.8f, juce::Decibels::decibelsToGain (1.5f));
        else
            col = Coeffs::makePeakFilter (currentSampleRate, 40.0f, 0.8f, juce::Decibels::decibelsToGain (1.5f));

        for (size_t ch = 0; ch < 2; ++ch)
        {
            preShelf[ch].coefficients = pre;
            postShelf[ch].coefficients = post;
            colour[ch].coefficients = col;
        }
    }

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        const size_t c = (size_t) ch;
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i / (float) n;
            const float k = lastK + (kTarget - lastK) * t;
            const float mix = lastMix + (mixTarget - lastMix) * t;
            const float dry = d[i];
            const float u = preShelf[c].processSample (dry) * k;

            float s;
            if (type == 0)
                s = std::tanh (u);
            else if (type == 1)
            {
                const float th = std::tanh (u);
                s = th + 0.25f * th * th; // termino par: 2da armonica (Class-A)
            }
            else
                s = std::tanh (u + 0.1f) - 0.099668f;

            s = postShelf[c].processSample (s / k);
            s = colour[c].processSample (s);
            const float y = s - dcX[c] + 0.995f * dcY[c];
            dcX[c] = s;
            dcY[c] = y;
            d[i] = dry + (y - dry) * mix;
        }
    }
    lastK = kTarget;
    lastMix = mixTarget;
}

void GraphicEQ31Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    if (bypassParam->load() > 0.5f)
    {
        pushToFifo (buffer);
        return;
    }

    const float ig = juce::Decibels::decibelsToGain (inParam->load());
    buffer.applyGainRamp (0, n, lastInGain, ig);
    lastInGain = ig;

    updateFilters();

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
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

    applySaturation (buffer);

    const float og = juce::Decibels::decibelsToGain (outParam->load());
    buffer.applyGainRamp (0, n, lastOutGain, og);
    lastOutGain = og;

    pushToFifo (buffer);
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
