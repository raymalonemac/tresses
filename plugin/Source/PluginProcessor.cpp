#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>

namespace
{
enum P { pFreq, pHarm, pTimbre, pMorph, pFmAmt, pTimbreAmt, pMorphAmt, pEngine, pDecay, pColour, pLpg, pVol, pOut, pAux, pCount };
const char* const kIds[pCount] = { "frequency", "harmonics", "timbre", "morph", "fmAmount", "timbreAmount", "morphAmount",
    "engine", "decay", "lpgColour", "lpg", "volume", "out", "aux" };
}

const juce::StringArray& TressesProcessor::engineNames()
{
    static const juce::StringArray names {
        "VA + filter", "Phase distortion", "6-op FM I", "6-op FM II", "6-op FM III", "Wave terrain", "String machine", "Chiptune",
        "Virtual analog", "Waveshaper", "2-op FM", "Formant", "Harmonic", "Wavetable", "Chords", "Speech",
        "Swarm", "Filtered noise", "Particles", "Inharmonic string", "Modal resonator", "Kick", "Snare", "Hi-hat" };
    return names;
}

TressesProcessor::TressesProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TRESSES", createLayout())
{
    for (int i = 0; i < pCount; ++i) p[i] = apvts.getRawParameterValue (kIds[i]);
    engine = tresses::Create();
    tresses::Init (engine, 48000.0);
    held.reserve (128);
}

TressesProcessor::~TressesProcessor() { tresses::Destroy (engine); }

juce::AudioProcessorValueTreeState::ParameterLayout TressesProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto fl = [&] (const char* id, const char* name, float lo, float def)
    { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, 1.0f), def)); };
    fl ("frequency", "Frequency", -1.0f, 0.0f);
    fl ("harmonics", "Harmonics", 0.0f, 0.5f);
    fl ("timbre", "Timbre", 0.0f, 0.5f);
    fl ("morph", "Morph", 0.0f, 0.5f);
    fl ("fmAmount", "FM < envelope", -1.0f, 0.0f);
    fl ("timbreAmount", "Timbre < envelope", -1.0f, 0.0f);
    fl ("morphAmount", "Morph < envelope", -1.0f, 0.0f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "engine", 1 }, "Engine", engineNames(), 8));
    fl ("decay", "Decay", 0.0f, 0.5f);
    fl ("lpgColour", "LPG colour", 0.0f, 0.5f);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "lpg", 1 }, "Low-pass gate", true));
    fl ("volume", "Volume", 0.0f, 0.8f);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "out", 1 }, "Out", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "aux", 1 }, "Aux", true));
    return l;
}

bool TressesProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void TressesProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    tresses::Init (engine, sampleRate);
    held.clear(); gate = false;
    outBuf.setSize (2, juce::jmax (1, samplesPerBlock));
}

void TressesProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numOut = getTotalNumOutputChannels();

    const int params[10] = { tresses::kFrequency, tresses::kHarmonics, tresses::kTimbre, tresses::kMorph, tresses::kFmAmount,
                             tresses::kTimbreAmount, tresses::kMorphAmount, tresses::kEngine, tresses::kDecay, tresses::kLpgColour };
    for (int i = 0; i < 10; ++i) tresses::Set (engine, params[i], p[i]->load());
    tresses::Set (engine, tresses::kGateMode, p[pLpg]->load());

    if (triggerButton.exchange (false) && held.empty())
    {
        tresses::NoteOn (engine, lastNote, 1.0f);
        gate = true;
    }

    outBuf.setSize (2, numSamples, false, false, true);
    int pos = 0;
    auto renderTo = [&] (int end)
    {
        while (pos < end)
        {
            const int len = juce::jmin (64, end - pos);
            tresses::Set (engine, tresses::kBend, bend);
            tresses::Process (engine, outBuf.getWritePointer (0) + pos, outBuf.getWritePointer (1) + pos, (size_t) len);
            pos += len;
        }
    };
    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (0, numSamples, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            const int n = m.getNoteNumber();
            held.erase (std::remove (held.begin(), held.end(), n), held.end());
            if (held.size() < 128) held.push_back (n);
            lastNote = (float) n;
            tresses::NoteOn (engine, lastNote, m.getFloatVelocity());
            gate = true;
        }
        else if (m.isNoteOff())
        {
            held.erase (std::remove (held.begin(), held.end(), m.getNoteNumber()), held.end());
            if (! held.empty()) { lastNote = (float) held.back(); tresses::NoteOn (engine, lastNote, 1.0f); }
            else { tresses::NoteOff (engine); gate = false; }
        }
        else if (m.isPitchWheel())
            bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            held.clear(); tresses::NoteOff (engine); gate = false;
        }
    }
    renderTo (numSamples);
    midi.clear();
    if (gate && held.empty()) { tresses::NoteOff (engine); gate = false; }   // trigger button: short pulse
    gateLit.store (gate || ! held.empty());

    const bool a = p[pOut]->load() > 0.5f, b = p[pAux]->load() > 0.5f;
    const float vol = p[pVol]->load();
    auto* l = outBuf.getWritePointer (0);
    auto* r = outBuf.getWritePointer (1);
    for (int i = 0; i < numSamples; ++i)
    {
        float x = l[i], y = r[i];
        if (a && b)   { x *= vol; y *= vol; }
        else if (a)   { y = x = x * vol; }
        else if (b)   { x = y = y * vol; }
        else          { x = y = 0.0f; }
        l[i] = x; r[i] = y;
    }
    buffer.clear();
    if (numOut >= 2) { buffer.copyFrom (0, 0, outBuf, 0, 0, numSamples); buffer.copyFrom (1, 0, outBuf, 1, 0, numSamples); }
    else if (numOut == 1)
    {
        buffer.copyFrom (0, 0, outBuf, 0, 0, numSamples);
        buffer.addFrom (0, 0, outBuf, 1, 0, numSamples);
        buffer.applyGain (0, 0, numSamples, 0.5f);
    }
}

void TressesProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void TressesProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* TressesProcessor::createEditor() { return new TressesEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TressesProcessor(); }
