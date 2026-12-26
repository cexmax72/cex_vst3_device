// Orbit Map: il pannello di Cex OrbitDrum
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class OrbitDrumEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit OrbitDrumEditor(OrbitDrumProcessor&);
	~OrbitDrumEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void paintOverChildren(juce::Graphics&) override;
	void resized() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override;
	void fileDragEnter(const juce::StringArray&, int x, int y) override { dropTrack = trackAt(x, y); repaint(); }
	void fileDragMove(const juce::StringArray&, int x, int y) override { if (const int t = trackAt(x, y); t != dropTrack) { dropTrack = t; repaint(); } }
	void fileDragExit(const juce::StringArray&) override { dropTrack = -1; repaint(); }
	void filesDropped(const juce::StringArray&, int, int) override;
	void showPage(int p);
	static bool writeClip(const OrbitDrumProcessor&, const juce::File&);
private:
	struct Plate; struct Screen; struct SoundDial; struct RingDial; struct Button; struct PatternKey; struct ClipBox; struct Meter; struct Name;
	void timerCallback() override;
	void select(int t);
	void say(const juce::String&);
	int trackAt(int x, int y) const;

	OrbitDrumProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Meter> meter; std::unique_ptr<Name> name; std::unique_ptr<ClipBox> clipBox;
	juce::OwnedArray<cex::panel::Dial> dials; juce::OwnedArray<SoundDial> sounds; juce::OwnedArray<RingDial> rings; juce::OwnedArray<cex::panel::Key> keys, mutes; juce::OwnedArray<Button> buttons;
	std::unique_ptr<juce::FileChooser> chooser; int dropTrack = -1;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrbitDrumEditor)
};
