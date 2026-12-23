// Test Instrument: il pannello di Cex Filter
#pragma once
#include "Processor.h"
#include "../common/Controls.h"
#include <juce_dsp/juce_dsp.h>

class FilterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit FilterEditor(FilterProcessor&);
	~FilterEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
private:
	struct Plate; struct Screen; struct Trace; struct Meters; struct Dial; struct Key; struct Snaps;
	void timerCallback() override;

	FilterProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Trace> lfoTrace, envTrace; std::unique_ptr<Meters> cutBars, levelBars; std::unique_ptr<Snaps> snaps;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterEditor)
};
