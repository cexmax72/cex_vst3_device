// Event Roll: il pannello di Cex RandomSeq
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class RandomSeqEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit RandomSeqEditor(RandomSeqProcessor&);
	~RandomSeqEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
	static bool writeClip(const RandomSeqProcessor&, juce::MidiMessageSequence, double beats, const juce::File&);
private:
	struct Plate; struct Screen; struct Button; struct LiveKey; struct LiveDial; struct Curve; struct Keyboard; struct ClipBox; struct Window; struct Label; struct Slots;
	void timerCallback() override;
	void say(const juce::String&);
	bool dragOut(juce::Component&, juce::MidiMessageSequence, double beats, const juce::String& name, std::function<void()> done);

	RandomSeqProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Curve> curve; std::unique_ptr<Keyboard> keyboard; std::unique_ptr<Slots> slots;
	juce::OwnedArray<LiveDial> dials; juce::OwnedArray<LiveKey> keys; juce::OwnedArray<Button> buttons; juce::OwnedArray<Window> windows; juce::OwnedArray<Label> labels; juce::OwnedArray<ClipBox> clips;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RandomSeqEditor)
};
