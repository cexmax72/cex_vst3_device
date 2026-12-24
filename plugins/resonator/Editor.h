// Structure Map: il pannello di Cex Resonator
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class ResonatorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit ResonatorEditor(ResonatorProcessor&);
	~ResonatorEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
private:
	struct Plate; struct Map; struct Board; struct Lower; struct Dial; struct Key; struct Step;
	void timerCallback() override;

	ResonatorProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Map> map; std::unique_ptr<Board> board; std::unique_ptr<Lower> lower; std::unique_ptr<cex::panel::Snaps> snaps;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys; juce::OwnedArray<Step> steps;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonatorEditor)
};
