// Braid Chart: il pannello di Cex Permute
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class PermuteEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit PermuteEditor(PermuteProcessor&);
	~PermuteEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
	static bool writeClip(const PermuteProcessor&, int cycles, const juce::File&);
private:
	struct Plate; struct Screen; struct Button; struct NoteKey; struct Keyboard; struct Steps; struct ClipBox; struct Window; struct Slots;
	void timerCallback() override;
	void say(const juce::String&);

	PermuteProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Keyboard> keyboard; std::unique_ptr<Steps> steps; std::unique_ptr<Slots> slots;
	juce::OwnedArray<cex::panel::Dial> dials; juce::OwnedArray<cex::panel::Key> keys; juce::OwnedArray<Button> buttons; juce::OwnedArray<Window> windows; juce::OwnedArray<ClipBox> clips;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PermuteEditor)
};
