#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>

#include "tresses_api.h"

class TressesProcessor : public juce::AudioProcessor
{
public:
    TressesProcessor();
    ~TressesProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tresses"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& engineNames();

    std::atomic<bool> triggerButton { false };
    std::atomic<bool> gateLit { false };

private:
    tresses::Handle* engine = nullptr;
    std::vector<int> held;
    bool gate = false;
    float bend = 0.0f, lastNote = 60.0f;
    juce::AudioBuffer<float> outBuf;
    std::atomic<float>* p[16] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TressesProcessor)
};
