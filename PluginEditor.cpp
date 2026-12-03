#include "PluginEditor.h"
#include <cmath>

using namespace juce;

static String freqLabel (float f)
{
    if (f < 1000.0f)
        return String (f, f == std::floor (f) ? 0 : 1);
    const float k = f / 1000.0f;
    String s (k, k == std::floor (k) ? 0 : 2);
    if (s.contains ("."))
        s = s.trimCharactersAtEnd ("0");
    return s + "k";
}

//==============================================================================
void glass::drawPanel (Graphics& g, Rectangle<float> r, float corner)
{
    Path p;
    p.addRoundedRectangle (r, corner);

    // sombras en capas: difusa (altura) + de contacto
    DropShadow (Colours::black.withAlpha (0.55f), 30, { 0, 14 }).drawForPath (g, p);
    DropShadow (Colours::black.withAlpha (0.40f), 6, { 0, 2 }).drawForPath (g, p);

    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.17f), r.getX(), r.getY(),
                                       Colours::white.withAlpha (0.04f), r.getX(), r.getBottom(), false));
    g.fillPath (p);

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p);

        // reflejo diagonal
        Path sheen;
        sheen.startNewSubPath (r.getX(), r.getY());
        sheen.lineTo (r.getX() + r.getWidth() * 0.55f, r.getY());
        sheen.lineTo (r.getX() + r.getWidth() * 0.25f, r.getBottom());
        sheen.lineTo (r.getX(), r.getBottom());
        sheen.closeSubPath();
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.12f), r.getX(), r.getY(),
                                           Colours::white.withAlpha (0.0f), r.getX() + r.getWidth() * 0.4f, r.getBottom(), false));
        g.fillPath (sheen);

        // brillo del borde superior
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.22f), 0.0f, r.getY(),
                                           Colours::transparentWhite, 0.0f, r.getY() + jmin (40.0f, r.getHeight() * 0.3f), false));
        g.fillRect (r);

        // sombra interna inferior
        g.setGradientFill (ColourGradient (Colours::transparentBlack, 0.0f, r.getBottom() - 26.0f,
                                           Colours::black.withAlpha (0.28f), 0.0f, r.getBottom(), false));
        g.fillRect (r);
    }

    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.70f), r.getX(), r.getY(),
                                       Colours::white.withAlpha (0.08f), r.getRight(), r.getBottom(), false));
    g.strokePath (p, PathStrokeType (1.2f));

    Path inner;
    inner.addRoundedRectangle (r.reduced (1.6f), jmax (1.0f, corner - 1.6f));
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.20f), r.getX(), r.getY(),
                                       Colours::transparentWhite, r.getX(), r.getBottom(), false));
    g.strokePath (inner, PathStrokeType (1.0f));
}

//==============================================================================
GlassLookAndFeel::GlassLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, Colours::white.withAlpha (0.85f));
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, glass::cViolet().withAlpha (0.5f));
    setColour (TextButton::textColourOffId, Colours::white.withAlpha (0.92f));
    setColour (TextButton::textColourOnId, Colours::white);
    setColour (BubbleComponent::backgroundColourId, Colour (0xee14162b));
    setColour (BubbleComponent::outlineColourId, Colours::white.withAlpha (0.25f));
}

void GlassLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    if (s.getName() == "xfmr")
    {
        const auto cb = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
        const float rr0 = jmin ((float) w, (float) h) * 0.5f - 8.0f;
        const float ang = startAngle + pos * (endAngle - startAngle);
        const int sel = (int) std::round (pos * 2.0f);
        for (int i = 0; i < 3; ++i)
        {
            const float a = startAngle + 0.5f * (float) i * (endAngle - startAngle);
            const Point<float> p (cb.x + std::sin (a) * (rr0 + 7.0f), cb.y - std::cos (a) * (rr0 + 7.0f));
            if (i == sel)
            {
                g.setColour (glass::cCyan().withAlpha (0.35f));
                g.fillEllipse (p.x - 6.0f, p.y - 6.0f, 12.0f, 12.0f);
            }
            g.setColour (i == sel ? glass::cCyan() : Colours::white.withAlpha (0.35f));
            g.fillEllipse (p.x - 2.5f, p.y - 2.5f, 5.0f, 5.0f);
        }
        Path bp;
        bp.addEllipse (cb.x - rr0, cb.y - rr0, 2.0f * rr0, 2.0f * rr0);
        DropShadow (Colours::black.withAlpha (0.55f), 12, { 0, 4 }).drawForPath (g, bp);
        g.setColour (Colour (0xff10122a).withAlpha (0.6f));
        g.fillPath (bp);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.32f), cb.x - rr0 * 0.6f, cb.y - rr0 * 0.8f,
                                           Colours::white.withAlpha (0.05f), cb.x + rr0 * 0.6f, cb.y + rr0 * 0.9f, false));
        g.fillPath (bp);
        g.setColour (Colours::white.withAlpha (0.12f));
        for (int i = 0; i < 36; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / 36.0f;
            g.drawLine (cb.x + std::sin (a) * (rr0 - 5.0f), cb.y - std::cos (a) * (rr0 - 5.0f),
                        cb.x + std::sin (a) * (rr0 - 1.5f), cb.y - std::cos (a) * (rr0 - 1.5f), 1.0f);
        }
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.65f), cb.x - rr0, cb.y - rr0,
                                           Colours::white.withAlpha (0.08f), cb.x + rr0, cb.y + rr0, false));
        g.drawEllipse (cb.x - rr0, cb.y - rr0, 2.0f * rr0, 2.0f * rr0, 1.4f);
        const float ir = rr0 * 0.55f;
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.25f), cb.x, cb.y - ir, Colours::white.withAlpha (0.05f), cb.x, cb.y + ir, false));
        g.fillEllipse (cb.x - ir, cb.y - ir, 2.0f * ir, 2.0f * ir);
        Path ptr0;
        ptr0.addRoundedRectangle (-1.8f, -rr0 + 3.0f, 3.6f, rr0 * 0.6f, 1.8f);
        g.setColour (glass::cCyan().withAlpha (0.35f));
        g.fillPath (ptr0, AffineTransform::scale (2.2f, 1.0f).rotated (ang).translated (cb.x, cb.y));
        g.setColour (glass::cCyan());
        g.fillPath (ptr0, AffineTransform::rotation (ang).translated (cb.x, cb.y));
        return;
    }

    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    if (r < 10.0f) return;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float trackR = r - 3.0f;

    Path track;
    track.addCentredArc (c.x, c.y, trackR, trackR, 0.0f, startAngle, endAngle, true);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.strokePath (track, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float a0 = bipolar ? startAngle + (float) s.valueToProportionOfLength (0.0) * (endAngle - startAngle)
                             : startAngle;
    Path val;
    val.addCentredArc (c.x, c.y, trackR, trackR, 0.0f, jmin (a0, angle), jmax (a0, angle), true);
    g.setColour (glass::cCyan().withAlpha (0.25f));
    g.strokePath (val, PathStrokeType (9.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setGradientFill (ColourGradient (glass::cCyan(), c.x - r, c.y, glass::cPink(), c.x + r, c.y, false));
    g.strokePath (val, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float br = jmax (r * 0.62f, r - 11.0f);
    Path bp;
    bp.addEllipse (c.x - br, c.y - br, 2.0f * br, 2.0f * br);

    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.55f), c.x, c.y - br - 3.0f,
                                       Colours::white.withAlpha (0.14f), c.x, c.y + br + 3.0f, false));
    g.fillEllipse (c.x - br - 3.0f, c.y - br - 3.0f, 2.0f * br + 6.0f, 2.0f * br + 6.0f);

    DropShadow (Colours::black.withAlpha (0.65f), 12, { 0, 5 }).drawForPath (g, bp);
    g.setColour (Colour (0xff10122a).withAlpha (0.7f));
    g.fillPath (bp);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.42f), c.x - br * 0.5f, c.y - br * 0.9f,
                                       Colours::white.withAlpha (0.03f), c.x + br * 0.4f, c.y + br, false));
    g.fillPath (bp);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (bp);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.45f), c.x - br * 0.35f, c.y - br * 0.55f,
                                           Colours::transparentWhite, c.x - br * 0.35f + br * 0.9f, c.y - br * 0.55f, true));
        g.fillRect (c.x - br, c.y - br, 2.0f * br, 2.0f * br);
    }
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.70f), c.x - br, c.y - br,
                                       Colours::white.withAlpha (0.08f), c.x + br, c.y + br, false));
    g.drawEllipse (c.x - br, c.y - br, 2.0f * br, 2.0f * br, 1.3f);

    Path hl;
    hl.addCentredArc (c.x, c.y, br - 3.0f, br - 3.0f, 0.0f, -2.4f, -0.7f, true);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.strokePath (hl, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));

    Path ptr;
    ptr.addRoundedRectangle (-1.6f, -br + 4.0f, 3.2f, br * 0.42f, 1.6f);
    g.setColour (Colours::white);
    g.fillPath (ptr, AffineTransform::rotation (angle).translated (c.x, c.y));
}

void GlassLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float sliderPos,
                                         float minPos, float maxPos,
                                         Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, s);
        return;
    }

    const float cx = (float) x + (float) w * 0.5f;
    const float top = maxPos, bottom = minPos;
    const float gw = 5.0f;

    Rectangle<float> groove (cx - gw * 0.5f, top, gw, bottom - top);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (groove, 2.5f);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (groove, 2.5f, 1.0f);

    const float zeroY = jmap ((float) s.valueToProportionOfLength (0.0), bottom, top);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.drawLine (cx - 8.0f, zeroY, cx + 8.0f, zeroY, 1.0f);

    const bool boost = sliderPos < zeroY;
    const Colour col = boost ? glass::cCyan() : glass::cPink();
    Rectangle<float> fill (cx - gw * 0.5f, jmin (sliderPos, zeroY), gw, std::abs (zeroY - sliderPos));
    g.setColour (col.withAlpha (0.30f));
    g.fillRoundedRectangle (fill.expanded (3.0f, 0.0f), 4.0f);
    g.setColour (col);
    g.fillRoundedRectangle (fill, 2.5f);

    const float tw = jmin (20.0f, (float) w - 2.0f), th = 12.0f;
    Rectangle<float> thumb (cx - tw * 0.5f, sliderPos - th * 0.5f, tw, th);
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (thumb.translated (0.0f, 3.0f).expanded (1.5f), 6.0f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.60f), 0.0f, thumb.getY(),
                                       Colours::white.withAlpha (0.20f), 0.0f, thumb.getBottom(), false));
    g.fillRoundedRectangle (thumb, 4.0f);
    g.setColour (Colours::white.withAlpha (0.75f));
    g.drawRoundedRectangle (thumb, 4.0f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.85f));
    g.drawHorizontalLine ((int) (thumb.getY() + 1.5f), thumb.getX() + 3.0f, thumb.getRight() - 3.0f);
    g.setColour (col);
    g.fillRoundedRectangle (thumb.getCentreX() - 4.0f, thumb.getCentreY() - 0.75f, 8.0f, 1.5f, 0.75f);
}

void GlassLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const float a = 0.10f + (highlighted ? 0.08f : 0.0f) + (down ? 0.06f : 0.0f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (a + 0.08f), 0.0f, r.getY(),
                                       Colours::white.withAlpha (a * 0.5f), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.28f), 0.0f, r.getY(),
                                       Colours::transparentWhite, 0.0f, r.getCentreY(), false));
    g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f), r.getHeight() * 0.5f);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
}

void GlassLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const float a = 0.10f + (highlighted ? 0.08f : 0.0f) + (down ? 0.06f : 0.0f);

    if (on)
    {
        g.setColour (glass::cPink().withAlpha (0.30f));
        g.fillRoundedRectangle (r.expanded (3.0f), r.getHeight() * 0.5f + 3.0f);
        g.setGradientFill (ColourGradient (glass::cPink().withAlpha (0.85f), 0.0f, r.getY(),
                                           glass::cViolet().withAlpha (0.75f), 0.0f, r.getBottom(), false));
    }
    else
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (a + 0.08f), 0.0f, r.getY(),
                                           Colours::white.withAlpha (a * 0.5f), 0.0f, r.getBottom(), false));

    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.28f), 0.0f, r.getY(),
                                       Colours::transparentWhite, 0.0f, r.getCentreY(), false));
    g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f), r.getHeight() * 0.5f);
    g.setColour (Colours::white.withAlpha (on ? 0.7f : 0.35f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);

    g.setColour (Colours::white.withAlpha (0.95f));
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

Font GlassLookAndFeel::getTextButtonFont (TextButton&, int)
{
    return Font (FontOptions (13.0f, Font::bold));
}

Font GlassLookAndFeel::getLabelFont (Label& l)
{
    if (auto* s = dynamic_cast<Slider*> (l.getParentComponent()))
        return Font (FontOptions (s->isRotary() ? 11.0f : 10.5f, Font::bold));
    return LookAndFeel_V4::getLabelFont (l);
}

void GlassLookAndFeel::drawLabel (Graphics& g, Label& l)
{
    auto* s = dynamic_cast<Slider*> (l.getParentComponent());
    if (s != nullptr && s->getSliderStyle() == Slider::LinearVertical)
    {
        const double v = s->getValue();
        g.setColour (std::abs (v) < 0.05 ? Colours::white.withAlpha (0.5f)
                                         : (v > 0.0 ? glass::cCyan() : glass::cPink()).brighter (0.25f));
        g.setFont (getLabelFont (l));
        g.drawText (l.getText(), l.getLocalBounds(), Justification::centred);
        return;
    }
    LookAndFeel_V4::drawLabel (g, l);
}

//==============================================================================
SpectrumGraph::SpectrumGraph (GraphicEQ31Processor& p) : proc (p)
{
    for (int i = 0; i < numBands; ++i)
    {
        const auto id = "b" + String (i);
        raw[(size_t) i] = proc.apvts.getRawParameterValue (id);
        params[(size_t) i] = proc.apvts.getParameter (id);
    }
    decayParam = proc.apvts.getRawParameterValue ("decay");

    history.fill (0.0f);
    binDb.fill (-120.0f);
    lastGains.fill (999.0f);
    gestureOpen.fill (false);

    while (proc.popSamples (tmp.data(), (int) tmp.size()) > 0) {}

    setOpaque (false);
    startTimerHz (60);
}

float SpectrumGraph::freqToX (float f) const
{
    return plot.getX() + plot.getWidth() * std::log10 (jmax (f, 1.0f) / 20.0f) / 3.0f;
}

float SpectrumGraph::xToFreq (float x) const
{
    return 20.0f * std::pow (10.0f, 3.0f * (x - plot.getX()) / plot.getWidth());
}

float SpectrumGraph::dbToY (float db) const
{
    return plot.getCentreY() - (db / 12.0f) * plot.getHeight() * 0.40f;
}

float SpectrumGraph::yToDb (float y) const
{
    return jlimit (-12.0f, 12.0f, (plot.getCentreY() - y) / (plot.getHeight() * 0.40f) * 12.0f);
}

int SpectrumGraph::nearestBand (float x) const
{
    const float f = xToFreq (x);
    int best = 0;
    float bestD = 1.0e9f;
    for (int b = 0; b < numBands; ++b)
    {
        const float d = std::abs (std::log (f / GraphicEQ31Processor::centreFreqs[(size_t) b]));
        if (d < bestD) { bestD = d; best = b; }
    }
    return best;
}

void SpectrumGraph::resized()
{
    plot = Rectangle<float> ((float) leftMargin, 10.0f, (float) (getWidth() - leftMargin - rightMargin), (float) getHeight() - 36.0f);
    numPts = jmax (2, (int) (plot.getWidth() / 2.0f) + 1);
    specDb.assign ((size_t) numPts, -120.0f);
    curveDb.assign ((size_t) numPts, 0.0f);
    lastGains.fill (999.0f);
}

void SpectrumGraph::updateCurve (double sr)
{
    constexpr float Q = 4.318f;
    const float step = plot.getWidth() / (float) (numPts - 1);
    std::fill (curveDb.begin(), curveDb.end(), 0.0f);

    for (int b = 0; b < numBands; ++b)
    {
        const float g = lastGains[(size_t) b];
        const float fc = GraphicEQ31Processor::centreFreqs[(size_t) b];
        if (std::abs (g) < 0.01f || fc >= 0.45f * (float) sr) continue;

        auto c = dsp::IIR::Coefficients<float>::makePeakFilter (sr, fc, Q, Decibels::decibelsToGain (g));
        for (int k = 0; k < numPts; ++k)
        {
            const float f = xToFreq (plot.getX() + (float) k * step);
            curveDb[(size_t) k] += 20.0f * std::log10 ((float) c->getMagnitudeForFrequency (f, sr) + 1.0e-9f);
        }
    }
}

void SpectrumGraph::timerCallback()
{
    if (plot.isEmpty()) return;
    const double sr = proc.getSampleRate() > 0.0 ? proc.getSampleRate() : 44100.0;

    // ---- muestras nuevas -> FFT
    const int n = proc.popSamples (tmp.data(), (int) tmp.size());
    if (n > 0)
    {
        silentFrames = 0;
        if (n >= fftSize)
            std::copy (tmp.begin() + (n - fftSize), tmp.begin() + n, history.begin());
        else
        {
            std::memmove (history.data(), history.data() + n, (size_t) (fftSize - n) * sizeof (float));
            std::copy (tmp.begin(), tmp.begin() + n, history.begin() + (fftSize - n));
        }

        std::fill (fftData.begin(), fftData.end(), 0.0f);
        std::copy (history.begin(), history.end(), fftData.begin());
        window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        for (int i = 0; i < fftSize / 2; ++i)
            binDb[(size_t) i] = Decibels::gainToDecibels (fftData[(size_t) i] * 4.0f / (float) fftSize, -120.0f);
    }
    else if (++silentFrames > 12)
        binDb.fill (-120.0f);

    // ---- bins -> puntos en escala logaritmica, con caida suave
    const float decayPerFrame = decayParam->load() / 60.0f;
    const float step = plot.getWidth() / (float) (numPts - 1);
    constexpr int maxBin = fftSize / 2;

    for (int k = 0; k < numPts; ++k)
    {
        const float x = plot.getX() + (float) k * step;
        const float fc = xToFreq (x);
        const float binLo = jmax (0.0f, xToFreq (x - 0.5f * step) * (float) fftSize / (float) sr);
        const float binHi = xToFreq (x + 0.5f * step) * (float) fftSize / (float) sr;

        float db;
        if (binHi - binLo < 1.0f)
        {
            const float pos = 0.5f * (binLo + binHi);
            const int i0 = jlimit (0, maxBin - 2, (int) std::floor (pos));
            const float fr = pos - (float) i0;
            db = binDb[(size_t) i0] * (1.0f - fr) + binDb[(size_t) (i0 + 1)] * fr;
        }
        else
        {
            const int i0 = jlimit (0, maxBin - 1, (int) std::ceil (binLo));
            const int i1 = jlimit (0, maxBin - 1, (int) std::floor (binHi));
            db = -120.0f;
            for (int i = i0; i <= i1; ++i)
                db = jmax (db, binDb[(size_t) i]);
        }
        db += 3.0f * std::log2 (fc / 1000.0f); // inclinacion de 3 dB/oct

        float& cur = specDb[(size_t) k];
        if (db > cur) cur += (db - cur) * 0.5f;
        else          cur = jmax (db, cur - decayPerFrame);
    }

    // ---- curva del EQ (solo si cambio algun parametro)
    bool changed = (sr != lastSr);
    lastSr = sr;
    for (int b = 0; b < numBands; ++b)
    {
        const float g = raw[(size_t) b]->load();
        if (std::abs (g - lastGains[(size_t) b]) > 1.0e-4f)
        {
            lastGains[(size_t) b] = g;
            changed = true;
        }
    }
    if (changed) updateCurve (sr);

    repaint();
}

void SpectrumGraph::paint (Graphics& g)
{
    if (plot.isEmpty()) return;

    g.setColour (Colours::black.withAlpha (0.30f));
    g.fillRoundedRectangle (plot, 10.0f);
    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (plot, 10.0f, 1.0f);

    {
        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addRoundedRectangle (plot, 10.0f);
        g.reduceClipRegion (clip);

        // pantalla hundida: sombra interna arriba y a los costados
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.50f), 0.0f, plot.getY(),
                                           Colours::transparentBlack, 0.0f, plot.getY() + 30.0f, false));
        g.fillRect (plot);
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.35f), plot.getX(), 0.0f,
                                           Colours::transparentBlack, plot.getX() + 24.0f, 0.0f, false));
        g.fillRect (plot);
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.35f), plot.getRight(), 0.0f,
                                           Colours::transparentBlack, plot.getRight() - 24.0f, 0.0f, false));
        g.fillRect (plot);

        // ---- grilla
        for (float decade : { 10.0f, 100.0f, 1000.0f, 10000.0f })
            for (int m = 1; m <= 9; ++m)
            {
                const float f = decade * (float) m;
                if (f < 20.0f || f > 20000.0f) continue;
                g.setColour (Colours::white.withAlpha (m == 1 ? 0.16f : 0.05f));
                const float x = freqToX (f);
                g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
            }
        for (int db : { -12, -6, 0, 6, 12 })
        {
            g.setColour (Colours::white.withAlpha (db == 0 ? 0.20f : 0.06f));
            g.drawHorizontalLine ((int) dbToY ((float) db), plot.getX(), plot.getRight());
        }

        // ---- espectro
        const float step = plot.getWidth() / (float) (numPts - 1);
        auto specY = [&] (float db)
        {
            return jmap (jlimit (-96.0f, -6.0f, db), -96.0f, -6.0f, plot.getBottom(), plot.getY() + 6.0f);
        };

        Path line;
        for (int k = 0; k < numPts; ++k)
        {
            const float x = plot.getX() + (float) k * step;
            const float y = specY (specDb[(size_t) k]);
            if (k == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
        }
        Path area (line);
        area.lineTo (plot.getRight(), plot.getBottom());
        area.lineTo (plot.getX(), plot.getBottom());
        area.closeSubPath();

        g.setGradientFill (ColourGradient (glass::cViolet().withAlpha (0.55f), 0.0f, plot.getY(),
                                           glass::cViolet().withAlpha (0.0f), 0.0f, plot.getBottom(), false));
        g.fillPath (area);

        ColourGradient lg (glass::cCyan(), plot.getX(), 0.0f, glass::cPink(), plot.getRight(), 0.0f, false);
        lg.addColour (0.5, glass::cViolet());
        g.setGradientFill (lg);
        g.strokePath (line, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));

        // ---- curva del EQ
        Path curve;
        for (int k = 0; k < numPts; ++k)
        {
            const float x = plot.getX() + (float) k * step;
            const float y = dbToY (curveDb[(size_t) k]);
            if (k == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
        }
        Path eqArea (curve);
        eqArea.lineTo (plot.getRight(), dbToY (0.0f));
        eqArea.lineTo (plot.getX(), dbToY (0.0f));
        eqArea.closeSubPath();
        g.setColour (Colours::white.withAlpha (0.07f));
        g.fillPath (eqArea);

        g.setColour (Colours::white.withAlpha (0.12f));
        g.strokePath (curve, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colours::white.withAlpha (0.25f));
        g.strokePath (curve, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colours::white.withAlpha (0.95f));
        g.strokePath (curve, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));

        // ---- puntos de banda
        for (int b = 0; b < numBands; ++b)
        {
            const float gain = lastGains[(size_t) b] > 900.0f ? 0.0f : lastGains[(size_t) b];
            const float x = freqToX (GraphicEQ31Processor::centreFreqs[(size_t) b]);
            const float y = dbToY (gain);
            const bool hot = (b == hoverBand);
            const Colour col = gain >= 0.0f ? glass::cCyan() : glass::cPink();

            if (hot)
            {
                g.setColour (col.withAlpha (0.30f));
                g.fillEllipse (x - 9.0f, y - 9.0f, 18.0f, 18.0f);
            }
            const float rad = hot ? 4.5f : (std::abs (gain) > 0.05f ? 3.5f : 2.0f);
            g.setColour (std::abs (gain) > 0.05f || hot ? col : Colours::white.withAlpha (0.3f));
            g.fillEllipse (x - rad, y - rad, rad * 2.0f, rad * 2.0f);
            if (hot || std::abs (gain) > 0.05f)
            {
                g.setColour (Colours::white.withAlpha (0.9f));
                g.drawEllipse (x - rad, y - rad, rad * 2.0f, rad * 2.0f, 1.0f);
            }
        }

        // reflejo de vidrio sobre la pantalla
        Path glassSheen;
        glassSheen.startNewSubPath (plot.getX(), plot.getY());
        glassSheen.lineTo (plot.getX() + plot.getWidth() * 0.62f, plot.getY());
        glassSheen.lineTo (plot.getX() + plot.getWidth() * 0.30f, plot.getBottom());
        glassSheen.lineTo (plot.getX(), plot.getBottom());
        glassSheen.closeSubPath();
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.07f), plot.getX(), plot.getY(),
                                           Colours::white.withAlpha (0.0f), plot.getX() + plot.getWidth() * 0.45f, plot.getBottom(), false));
        g.fillPath (glassSheen);
    }

    // ---- etiqueta de la banda bajo el mouse
    if (hoverBand >= 0)
    {
        const float gain = lastGains[(size_t) hoverBand] > 900.0f ? 0.0f : lastGains[(size_t) hoverBand];
        const String txt = freqLabel (GraphicEQ31Processor::centreFreqs[(size_t) hoverBand]) + " Hz   "
                           + (gain > 0.0f ? "+" : "") + String (gain, 1) + " dB";
        Rectangle<float> pill (plot.getX() + 10.0f, plot.getY() + 8.0f, 150.0f, 22.0f);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (pill, 11.0f);
        g.setColour (Colours::white.withAlpha (0.3f));
        g.drawRoundedRectangle (pill, 11.0f, 1.0f);
        g.setColour (Colours::white);
        g.setFont (FontOptions (12.0f, Font::bold));
        g.drawText (txt, pill, Justification::centred);
    }

    // ---- escalas
    g.setFont (FontOptions (10.0f));
    g.setColour (Colours::white.withAlpha (0.55f));
    for (float f : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
    {
        const float x = jlimit (plot.getX() + 14.0f, plot.getRight() - 14.0f, freqToX (f));
        g.drawText (freqLabel (f), Rectangle<float> (x - 20.0f, plot.getBottom() + 5.0f, 40.0f, 14.0f),
                    Justification::centred);
    }
    for (int db : { 12, 6, 0, -6, -12 })
        g.drawText ((db > 0 ? "+" : "") + String (db),
                    Rectangle<float> (plot.getRight() + 4.0f, dbToY ((float) db) - 7.0f, 34.0f, 14.0f),
                    Justification::centredLeft);
}

//==============================================================================
void SpectrumGraph::setBand (int band, float db)
{
    auto* p = params[(size_t) band];
    if (p == nullptr) return;
    db = std::round (db * 10.0f) / 10.0f;
    if (std::abs (db) < 0.3f) db = 0.0f;

    if (! gestureOpen[(size_t) band])
    {
        p->beginChangeGesture();
        gestureOpen[(size_t) band] = true;
    }
    p->setValueNotifyingHost (p->convertTo0to1 (db));
}

void SpectrumGraph::endGestures()
{
    for (int b = 0; b < numBands; ++b)
        if (gestureOpen[(size_t) b])
        {
            params[(size_t) b]->endChangeGesture();
            gestureOpen[(size_t) b] = false;
        }
    lastBand = -1;
}

void SpectrumGraph::paintFromMouse (const MouseEvent& e)
{
    const int b = nearestBand (e.position.x);
    const float db = yToDb (e.position.y);

    if (lastBand >= 0 && std::abs (b - lastBand) > 1)
    {
        const int dir = b > lastBand ? 1 : -1;
        for (int i = lastBand + dir; i != b; i += dir)
        {
            const float t = (float) (i - lastBand) / (float) (b - lastBand);
            setBand (i, lastDb + (db - lastDb) * t);
        }
    }
    setBand (b, db);
    lastBand = b;
    lastDb = db;
    hoverBand = b;
}

void SpectrumGraph::mouseDown (const MouseEvent& e)
{
    if (! plot.expanded (10.0f).contains (e.position)) return;
    lastBand = -1;
    paintFromMouse (e);
}

void SpectrumGraph::mouseDrag (const MouseEvent& e) { paintFromMouse (e); }
void SpectrumGraph::mouseUp (const MouseEvent&)     { endGestures(); }

void SpectrumGraph::mouseMove (const MouseEvent& e)
{
    hoverBand = plot.contains (e.position) ? nearestBand (e.position.x) : -1;
}

void SpectrumGraph::mouseExit (const MouseEvent&) { hoverBand = -1; }

void SpectrumGraph::mouseDoubleClick (const MouseEvent& e)
{
    if (! plot.contains (e.position)) return;
    const int b = nearestBand (e.position.x);
    setBand (b, 0.0f);
    endGestures();
}

//==============================================================================
GraphicEQ31Editor::GraphicEQ31Editor (GraphicEQ31Processor& p)
    : AudioProcessorEditor (&p), proc (p), graph (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (graph);

    for (int i = 0; i < numBands; ++i)
    {
        auto& s = sliders[(size_t) i];
        s.setSliderStyle (Slider::LinearVertical);
        s.setTextBoxStyle (Slider::TextBoxAbove, false, 36, 14);
        s.setTextBoxIsEditable (false);
        addAndMakeVisible (s);
        atts[(size_t) i] = std::make_unique<SliderAtt> (proc.apvts, "b" + String (i), s);
        s.textFromValueFunction = [] (double v) { return String (v > 0.04 ? "+" : "") + String (v, 1); };
        s.updateText();
    }

    for (auto* k : { &inKnob, &outKnob, &decayKnob, &driveKnob, &mixKnob })
        setupKnob (*k);

    xfmrKnob.setName ("xfmr");
    xfmrKnob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    xfmrKnob.setRotaryParameters (MathConstants<float>::twoPi - 0.9f, MathConstants<float>::twoPi + 0.9f, true);
    xfmrKnob.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    xfmrKnob.setMouseDragSensitivity (60);
    xfmrKnob.onValueChange = [this] { repaint (xfmrKnob.getBounds().expanded (90, 50)); };
    addAndMakeVisible (xfmrKnob);

    inAtt    = std::make_unique<SliderAtt> (proc.apvts, "in", inKnob);
    outAtt   = std::make_unique<SliderAtt> (proc.apvts, "out", outKnob);
    decayAtt = std::make_unique<SliderAtt> (proc.apvts, "decay", decayKnob);
    driveAtt = std::make_unique<SliderAtt> (proc.apvts, "sat", driveKnob);
    mixAtt   = std::make_unique<SliderAtt> (proc.apvts, "mix", mixKnob);
    xfmrAtt  = std::make_unique<SliderAtt> (proc.apvts, "xfmr", xfmrKnob);

    setKnobText (inKnob, " dB", 1, true);
    setKnobText (outKnob, " dB", 1, true);
    setKnobText (decayKnob, " dB/s", 0, false);
    setKnobText (driveKnob, " %", 0, false);
    setKnobText (mixKnob, " %", 0, false);

    flatButton.onClick = [this]
    {
        for (int i = 0; i < numBands; ++i)
            if (auto* prm = proc.apvts.getParameter ("b" + String (i)))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 (0.0f));
                prm->endChangeGesture();
            }
    };
    addAndMakeVisible (flatButton);

    addAndMakeVisible (bypassButton);
    bypassAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", bypassButton);

    setResizable (true, true);
    setResizeLimits (980, 640, 1900, 1000);
    setSize (1200, 760);
}

GraphicEQ31Editor::~GraphicEQ31Editor()
{
    setLookAndFeel (nullptr);
}

void GraphicEQ31Editor::setupKnob (Slider& s)
{
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    s.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 14);
    addAndMakeVisible (s);
}

void GraphicEQ31Editor::setKnobText (Slider& s, const String& suffix, int decimals, bool showSign)
{
    s.textFromValueFunction = [suffix, decimals, showSign] (double v)
    {
        return String (showSign && v > 0.04 ? "+" : "") + String (v, decimals) + suffix;
    };
    s.updateText();
}

void GraphicEQ31Editor::renderBackground()
{
    const float scale = 2.0f;
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;

    background = Image (Image::ARGB, (int) (w * scale), (int) (h * scale), true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (scale));

    g.setGradientFill (ColourGradient (Colour (0xff090b1e), 0.0f, 0.0f, Colour (0xff1a0b30), 0.0f, (float) h, false));
    g.fillAll();

    auto orb = [&] (float cx, float cy, float r, Colour c)
    {
        g.setGradientFill (ColourGradient (c, cx, cy, c.withAlpha (0.0f), cx + r, cy, true));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    };
    orb ((float) w * 0.10f, (float) h * 0.22f, (float) h * 0.55f, glass::cCyan().withAlpha (0.38f));
    orb ((float) w * 0.92f, (float) h * 0.30f, (float) h * 0.65f, glass::cViolet().withAlpha (0.45f));
    orb ((float) w * 0.55f, (float) h * 1.00f, (float) h * 0.55f, glass::cPink().withAlpha (0.40f));
    orb ((float) w * 0.40f, 0.0f, (float) h * 0.40f, glass::cViolet().withAlpha (0.25f));

    glass::drawPanel (g, graphPanel.toFloat(), 18.0f);
    glass::drawPanel (g, stripPanel.toFloat(), 18.0f);
    glass::drawPanel (g, faderPanel.toFloat(), 18.0f);

    auto in = satInset.toFloat();
    g.setColour (Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (in, 14.0f);
    g.setColour (Colours::white.withAlpha (0.16f));
    g.drawRoundedRectangle (in.reduced (0.5f), 14.0f, 1.0f);
    Rectangle<float> tab (in.getCentreX() - 52.0f, in.getY() - 9.0f, 104.0f, 18.0f);
    g.setColour (Colour (0xff12132b).withAlpha (0.88f));
    g.fillRoundedRectangle (tab, 9.0f);
    g.setColour (Colours::white.withAlpha (0.25f));
    g.drawRoundedRectangle (tab, 9.0f, 1.0f);
}

void GraphicEQ31Editor::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat());

    g.setColour (Colours::white);
    g.setFont (FontOptions (22.0f, Font::bold));
    g.drawText ("GRAPHIC EQ 31", header.getX() + 8, header.getY(), 260, 28, Justification::centredLeft);
    g.setColour (Colours::white.withAlpha (0.5f));
    g.setFont (FontOptions (11.0f));
    g.drawText ("31 BANDS  -  1/3 OCTAVE  -  REAL-TIME ANALYZER", header.getX() + 9, header.getY() + 26, 360, 14,
                Justification::centredLeft);

    g.setColour (Colours::white.withAlpha (0.75f));
    g.setFont (FontOptions (10.5f, Font::bold));
    const char* titles[6] = { "INPUT", "DECAY", "", "DRIVE", "MIX", "OUTPUT" };
    for (size_t i = 0; i < 6; ++i)
        if (i != 2)
            g.drawText (titles[i], knobCells[i].getX(), knobCells[i].getY() + 12, knobCells[i].getWidth(), 12,
                        Justification::centred);

    g.setColour (Colours::white);
    g.drawText ("SATURATION", Rectangle<int> ((int) satInset.getCentreX() - 52, satInset.getY() - 9, 104, 18),
                Justification::centred);

    // nombres del transformador alrededor del selector
    {
        const char* names[3] = { "NICKEL", "IRON", "STEEL" };
        const float angs[3] = { -0.9f, 0.0f, 0.9f };
        const int sel = (int) std::round (xfmrKnob.getValue());
        const auto c = xfmrKnob.getBounds().getCentre().toFloat();
        const float R = 42.0f;
        g.setFont (FontOptions (11.0f, Font::bold));
        for (int i = 0; i < 3; ++i)
        {
            const float px = c.x + std::sin (angs[i]) * R * (i == 1 ? 1.0f : 1.25f);
            const float py = c.y - std::cos (angs[i]) * R;
            g.setColour (i == sel ? glass::cCyan() : Colours::white.withAlpha (0.45f));
            g.drawText (names[i], Rectangle<float> (px - 32.0f, py - 8.0f, 64.0f, 16.0f), Justification::centred);
        }
    }

    g.setColour (Colours::white.withAlpha (0.65f));
    g.setFont (FontOptions (jlimit (8.0f, 11.0f, (float) sliders[0].getWidth() * 0.33f)));
    for (int i = 0; i < numBands; ++i)
    {
        auto sb = sliders[(size_t) i].getBounds();
        g.drawText (freqLabel (GraphicEQ31Processor::centreFreqs[(size_t) i]),
                    sb.getX() - 3, faderLabelArea.getY(), sb.getWidth() + 6, faderLabelArea.getHeight(),
                    Justification::centred);
    }
}

void GraphicEQ31Editor::resized()
{
    const int m = 14, gap = 12;
    auto r = getLocalBounds().reduced (m);

    header = r.removeFromTop (46);
    r.removeFromTop (8);

    const int faderH = jlimit (180, 240, (int) ((float) r.getHeight() * 0.32f));
    faderPanel = r.removeFromBottom (faderH);
    r.removeFromBottom (gap);
    stripPanel = r.removeFromBottom (112);
    r.removeFromBottom (gap);
    graphPanel = r;

    graph.setBounds (graphPanel.reduced (6));

    auto h = header;
    bypassButton.setBounds (h.removeFromRight (100).withSizeKeepingCentre (100, 30));
    h.removeFromRight (8);
    flatButton.setBounds (h.removeFromRight (80).withSizeKeepingCentre (80, 30));

    // ---- franja de perillas: INPUT | DECAY | [ TRANSFORMER | DRIVE | MIX ] | OUTPUT
    auto s = stripPanel.reduced (14, 8);
    const int smallW = jlimit (100, 160, (int) ((float) s.getWidth() * 0.13f));
    auto left = s.removeFromLeft (smallW * 2);
    auto right = s.removeFromRight (smallW * 2);
    knobCells[0] = left.removeFromLeft (smallW);
    knobCells[1] = left;
    knobCells[5] = right;
    satInset = s.withTrimmedTop (2).reduced (6, 0);
    const int cw = s.getWidth() / 3;
    knobCells[2] = s.removeFromLeft (cw);
    knobCells[3] = s.removeFromLeft (cw);
    knobCells[4] = s;

    auto knobBounds = [] (Rectangle<int> c) { return c.withTrimmedTop (26).withSizeKeepingCentre (jmin (c.getWidth(), 110), c.getHeight() - 26); };
    inKnob.setBounds (knobBounds (knobCells[0]));
    decayKnob.setBounds (knobBounds (knobCells[1]));
    driveKnob.setBounds (knobBounds (knobCells[3]));
    mixKnob.setBounds (knobBounds (knobCells[4]));
    outKnob.setBounds (knobBounds (knobCells[5]));
    xfmrKnob.setBounds (knobCells[2].withSizeKeepingCentre (70, 70).translated (0, 5));

    // ---- faders con numero de dB arriba
    auto f = faderPanel.reduced (12, 10);
    faderLabelArea = f.removeFromBottom (16);
    // los faders quedan exactamente debajo de la frecuencia que muestra el grafico
    const float plotX = (float) graph.getX() + (float) SpectrumGraph::leftMargin;
    const float plotW = (float) graph.getWidth() - (float) (SpectrumGraph::leftMargin + SpectrumGraph::rightMargin);
    const int sw = ((int) (plotW / 30.0f * 0.95f) / 2) * 2;
    for (int i = 0; i < numBands; ++i)
    {
        const float cx = plotX + plotW * std::log10 (GraphicEQ31Processor::centreFreqs[(size_t) i] / 20.0f) / 3.0f;
        auto& sl = sliders[(size_t) i];
        sl.setBounds ((int) std::round (cx) - sw / 2, f.getY(), sw, f.getHeight());
        sl.setTextBoxStyle (Slider::TextBoxAbove, false, sw, 14);
    }

    renderBackground();
}
