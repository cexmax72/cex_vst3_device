// Full Score: il pannello di Cex Conductor
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class ConductorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit ConductorEditor(ConductorProcessor&);
	~ConductorEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
	void turnTo(int page);      // 0 Compose, 1 Controllers
	static juce::StringArray writeClips(const ConductorProcessor&, int part);      // 0 = tutte le parti, un file per parte
private:
	struct Plate; struct Screen; struct Button; struct LiveKey; struct LiveDial; struct Num; struct ClipBox; struct Window; struct Label; struct Slots; struct Scope; struct Bar;
	void timerCallback() override;
	void say(const juce::String&);

	ConductorProcessor& proc; int page = 0;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Slots> slots;
	juce::OwnedArray<LiveDial> dials; juce::OwnedArray<LiveKey> keys; juce::OwnedArray<Num> nums; juce::OwnedArray<Button> buttons; juce::OwnedArray<Window> windows; juce::OwnedArray<Label> labels; juce::OwnedArray<ClipBox> clips; juce::OwnedArray<Scope> scopes; juce::OwnedArray<Bar> bars;
	std::array<std::vector<juce::Component*>, 2> pages;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConductorEditor)
};
