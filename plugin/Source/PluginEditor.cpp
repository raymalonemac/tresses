#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
// Panel coordinates (800 x 1697), fitted to the drill layer of the panel file.
const float JX[5] = { 97.6f, 248.7f, 399.8f, 550.8f, 701.9f };
const float LEDY[8] = { 326.1f, 397.4f, 468.7f, 540.0f, 611.3f, 682.6f, 753.9f, 825.1f };
const juce::Colour BANK[3] = { juce::Colour (0xfff0993c), juce::Colour (0xff2fb8c4), juce::Colour (0xffdc3b63) };
}

TressesEditor::TressesEditor (TressesProcessor& p)
    : PanelEditor (p, p.apvts, BinaryData::panel_jpg, BinaryData::panel_jpgSize, 800.0f, 1697.0f, 340), proc (p)
{
    for (float x : JX) { jacks.push_back ({ x, 1273.4f }); jacks.push_back ({ x, 1466.1f }); }
    jackRadius = 52.0f;
    blackButtons.emplace_back (341.0f, 225.1f, 31.0f);
    blackButtons.emplace_back (458.5f, 225.1f, 31.0f);
    for (float y : LEDY) ledDomes.emplace_back (399.8f, y, 14.0f);
    screws = { { 99.0f, 39.0f, 28.0f, 13.0f }, { 702.1f, 39.0f, 28.0f, -21.0f }, { 99.0f, 1656.1f, 28.0f, 37.0f }, { 702.1f, 1656.2f, 28.0f, -4.0f } };
    title = "Tresses"; titleArea = { 140, 10, 520, 100 }; titleSize = 70.0f;
    credit = juce::CharPointer_UTF8 ("Panel design & DSP: Plaits by \xc3\x89milie Gillet\nart CC BY-SA 3.0 \xc2\xb7 code MIT");
    creditArea = { 150, 1596, 500, 48 }; creditSize = 14.0f;

    addKnob ("frequency", 161.0f, 384.8f, 118.0f, false, 0.0);
    addKnob ("harmonics", 638.6f, 384.8f, 118.0f, false, 0.5);
    addKnob ("timbre", 144.5f, 745.3f, 90.0f, false, 0.5);
    addKnob ("morph", 655.0f, 745.3f, 90.0f, false, 0.5);
    addKnob ("timbreAmount", 144.4f, 1063.5f, 54.0f, true, 0.0);
    addKnob ("fmAmount", 399.7f, 1063.5f, 54.0f, true, 0.0);
    addKnob ("morphAmount", 655.0f, 1063.5f, 54.0f, true, 0.0);

    // Engine buttons: left = classic bank, right = noise & percussion; long press = newer bank.
    auto* left = addHot (341.0f, 225.1f, 34.0f, [this] { bankStep (1); }, "Engine (classic). Long press: newer engines");
    left->onLongPress = [this] { bankStep (0); };
    auto* right = addHot (458.5f, 225.1f, 34.0f, [this] { bankStep (2); }, "Engine (noise & drums). Long press: newer engines");
    right->onLongPress = [this] { bankStep (0); };
    for (int i = 0; i < 8; ++i)
    {
        addHot (344.0f, LEDY[i], 24.0f, [this, i] { setEngine (8 + i); }, TressesProcessor::engineNames()[8 + i]);
        addHot (456.0f, LEDY[i], 24.0f, [this, i] { setEngine (16 + i); }, TressesProcessor::engineNames()[16 + i]);
        addHot (399.8f, LEDY[i], 20.0f, [this, i] { setEngine (((int) getParam ("engine") / 8) * 8 + i); }, "Engine");
    }
    addHot (JX[0], 1466.1f, 48.0f, [this] { proc.triggerButton.store (true); }, "Trigger");
    addHot (JX[1], 1466.1f, 48.0f, [this] { setParam ("lpg", getParam ("lpg") > 0.5f ? 0.0f : 1.0f); }, "Low-pass gate on / off (drone)");
    addHot (JX[3], 1466.1f, 48.0f, [this] { setParam ("out", getParam ("out") > 0.5f ? 0.0f : 1.0f); }, "OUT");
    addHot (JX[4], 1466.1f, 48.0f, [this] { setParam ("aux", getParam ("aux") > 0.5f ? 0.0f : 1.0f); }, "AUX");
}

void TressesEditor::setEngine (int e) { setParam ("engine", (float) juce::jlimit (0, 23, e)); }

void TressesEditor::bankStep (int bank)
{
    const int e = (int) getParam ("engine");
    setEngine (e / 8 == bank ? bank * 8 + ((e % 8) + 1) % 8 : bank * 8);
}

void TressesEditor::paintGlows (juce::Graphics& g)
{
    const float s = (float) getWidth() / PW;
    const int e = (int) getParam ("engine"), bank = e / 8, row = e % 8;
    drawLed (g, panelCircle (399.8f, LEDY[row], 16.0f), BANK[bank], 1.0f);
    if (bank == 1) drawGlow (g, panelCircle (344.0f, LEDY[row], 24.0f), BANK[1], 0.9f, 3.0f * s);
    if (bank == 2) drawGlow (g, panelCircle (456.0f, LEDY[row], 24.0f), BANK[2], 0.9f, 3.0f * s);
    if (proc.gateLit.load()) drawGlow (g, panelCircle (JX[0], 1466.1f, 46.0f), juce::Colour (0xff7ee0a8), 0.9f, 4.0f * s);
    if (getParam ("lpg") > 0.5f) drawGlow (g, panelCircle (JX[1], 1466.1f, 46.0f), BANK[0], 0.9f, 4.0f * s);
    if (getParam ("out") > 0.5f) drawGlow (g, panelCircle (JX[3], 1466.1f, 46.0f), juce::Colour (0xff16968c), 0.9f, 4.0f * s);
    if (getParam ("aux") > 0.5f) drawGlow (g, panelCircle (JX[4], 1466.1f, 46.0f), juce::Colour (0xff6a4fd6), 0.9f, 4.0f * s);
}
