// Transfer Map: il pannello di Cex CrossMod
#pragma once
#include "Processor.h"
#include "../common/Panel.h"
#include <juce_dsp/juce_dsp.h>

class CrossModEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit CrossModEditor(CrossModProcessor&);
	~CrossModEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
private:
	struct Plate; struct Screen; struct Bars; struct Dial; struct Key;
	void timerCallback() override;

	CrossModProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Bars> bars; std::unique_ptr<cex::panel::Snaps> snaps;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrossModEditor)
};
