// Test Instrument: il pannello di Cex Dynamics
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class DynamicsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit DynamicsEditor(DynamicsProcessor&);
	~DynamicsEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
private:
	struct Info; struct Plate; struct Screen; struct Response; struct Meters; struct Notes; struct Dial; struct Key; struct TrigKey;
	void timerCallback() override;
	void refresh();                                        // scale, scritte e comandi sbiaditi

	DynamicsProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::array<std::unique_ptr<Response>, 2> response; std::unique_ptr<Meters> meters; std::unique_ptr<Notes> notes; std::unique_ptr<TrigKey> trig; std::unique_ptr<cex::panel::Snaps> snaps;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys;
	juce::TooltipWindow tips { this, 700 };
	int lastSig = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DynamicsEditor)
};
