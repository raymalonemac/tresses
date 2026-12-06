#pragma once

#include "PanelEditor.h"
#include "PluginProcessor.h"

class TressesEditor : public PanelEditor
{
public:
    explicit TressesEditor (TressesProcessor&);

private:
    void paintGlows (juce::Graphics&) override;
    void setEngine (int e);
    void bankStep (int bank);
    TressesProcessor& proc;
};
