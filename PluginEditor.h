#pragma once
#include "PluginProcessor.h"

namespace glass
{
    inline juce::Colour cCyan()   { return juce::Colour (0xff22d3ff); }
    inline juce::Colour cViolet() { return juce::Colour (0xff9b5cff); }
    inline juce::Colour cPink()   { return juce::Colour (0xffff4fb8); }
    void drawPanel (juce::Graphics&, juce::Rectangle<float>, float corner);
}

//==============================================================================
class GlassLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GlassLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
};

//==============================================================================
// Analizador de espectro en tiempo real + curva del EQ (editable con el mouse)
class SpectrumGraph : public juce::Component, private juce::Timer
{
public:
    explicit SpectrumGraph (GraphicEQ31Processor&);
    static constexpr int leftMargin = 34, rightMargin = 46;
    ~SpectrumGraph() override { stopTimer(); }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    static constexpr int fftOrder = 12;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int numBands = GraphicEQ31Processor::numBands;

    void timerCallback() override;
    void updateCurve (double sr);
    float freqToX (float f) const;
    float xToFreq (float x) const;
    float dbToY (float db) const;
    float yToDb (float y) const;
    int nearestBand (float x) const;
    void setBand (int band, float db);
    void endGestures();
    void paintFromMouse (const juce::MouseEvent&);

    GraphicEQ31Processor& proc;
    juce::Rectangle<float> plot;

    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize * 2> fftData {};
    std::array<float, fftSize> history {};
    std::array<float, GraphicEQ31Processor::fifoSize> tmp {};
    std::array<float, fftSize / 2> binDb {};
    std::vector<float> specDb, curveDb;
    int numPts = 2;
    int silentFrames = 0;
    double lastSr = 0.0;

    std::array<float, numBands> lastGains {};
    std::array<std::atomic<float>*, numBands> raw {};
    std::array<juce::RangedAudioParameter*, numBands> params {};
    std::atomic<float>* decayParam = nullptr;
    std::array<bool, numBands> gestureOpen {};
    int hoverBand = -1;
    int lastBand = -1;
    float lastDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumGraph)
};

//==============================================================================
class GraphicEQ31Editor : public juce::AudioProcessorEditor
{
public:
    explicit GraphicEQ31Editor (GraphicEQ31Processor&);
    ~GraphicEQ31Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    static constexpr int numBands = GraphicEQ31Processor::numBands;

    void renderBackground();
    void setupKnob (juce::Slider&);
    static void setKnobText (juce::Slider&, const juce::String& suffix, int decimals, bool showSign);

    GlassLookAndFeel lnf;
    GraphicEQ31Processor& proc;

    SpectrumGraph graph;
    std::array<juce::Slider, numBands> sliders;
    std::array<std::unique_ptr<SliderAtt>, numBands> atts;
    juce::Slider inKnob, outKnob, decayKnob, driveKnob, mixKnob, xfmrKnob;
    std::unique_ptr<SliderAtt> inAtt, outAtt, decayAtt, driveAtt, mixAtt, xfmrAtt;
    juce::TextButton flatButton { "FLAT" };
    juce::ToggleButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;

    juce::Image background;
    juce::Rectangle<int> header, graphPanel, stripPanel, satInset, faderPanel, faderLabelArea;
    std::array<juce::Rectangle<int>, 6> knobCells;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GraphicEQ31Editor)
};
