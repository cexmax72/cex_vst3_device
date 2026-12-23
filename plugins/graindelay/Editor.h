// Test Instrument: il pannello di Cex GrainDelay
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class GrainDelayEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit GrainDelayEditor(GrainDelayProcessor&);
	~GrainDelayEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
private:
	struct Plate; struct Screen; struct Spread; struct Meters; struct Dial; struct Key; struct SeedKey;
	void timerCallback() override;

	GrainDelayProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Meters> meters; std::unique_ptr<SeedKey> seed; std::unique_ptr<cex::panel::Snaps> snaps;
	juce::OwnedArray<Spread> spreads; juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys;
	juce::TooltipWindow tips { this, 700 };
	int lastSig = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrainDelayEditor)
};
