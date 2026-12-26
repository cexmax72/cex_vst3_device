// Rhythm Map: il pannello di Cex DrumMap
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class DrumMapEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit DrumMapEditor(DrumMapProcessor&);
	~DrumMapEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
	static bool writeClip(const DrumMapProcessor&, int bars, const juce::File&);
private:
	struct Plate; struct Screen; struct Button; struct LiveKey; struct LiveDial; struct Num; struct ClipBox; struct Window; struct Label; struct Slots;
	void timerCallback() override;
	void say(const juce::String&);

	DrumMapProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Slots> slots;
	juce::OwnedArray<LiveDial> dials; juce::OwnedArray<LiveKey> keys; juce::OwnedArray<Num> nums; juce::OwnedArray<Button> buttons; juce::OwnedArray<Window> windows; juce::OwnedArray<Label> labels; juce::OwnedArray<ClipBox> clips;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumMapEditor)
};
