// Optical Bench: il pannello di Cex Dynamics
#pragma once
#include "Processor.h"
#include "../common/Controls.h"

struct Notes;
class DynamicsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit DynamicsEditor(DynamicsProcessor&);
	~DynamicsEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff0e0d0c)); }
	void resized() override;
private:
	struct Info; struct Plate; struct Bench; struct Knob; struct Key; struct TrigButton; struct Lamps;
	void timerCallback() override;
	void refresh();                                        // posto delle manopole e comandi sbiaditi

	DynamicsProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Notes> notes; std::unique_ptr<Bench> bench; std::unique_ptr<TrigButton> trig; std::unique_ptr<Lamps> lamps;
	juce::OwnedArray<Knob> knobs; juce::OwnedArray<Key> keys;
	juce::TooltipWindow tips { this, 700 };
	int lastSig = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DynamicsEditor)
};
