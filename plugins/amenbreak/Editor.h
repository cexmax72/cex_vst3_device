// Cut Map: il pannello di Cex AmenBreak
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class AmenBreakEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit AmenBreakEditor(AmenBreakProcessor&);
	~AmenBreakEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void paintOverChildren(juce::Graphics&) override;
	void resized() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override;
	void fileDragEnter(const juce::StringArray&, int x, int y) override { dropAt = soundAt(x, y); repaint(); }
	void fileDragMove(const juce::StringArray&, int x, int y) override { if (const int t = soundAt(x, y); t != dropAt) { dropAt = t; repaint(); } }
	void fileDragExit(const juce::StringArray&) override { dropAt = -1; repaint(); }
	void filesDropped(const juce::StringArray&, int, int) override;
	void showPage(int p);
	static bool writeClip(const AmenBreakProcessor&, const juce::File&);
private:
	struct Plate; struct Screen; struct Button; struct PatternKey; struct ClipBox; struct Meter; struct Window;
	void timerCallback() override;
	void select(int t);
	void say(const juce::String&);
	int soundAt(int x, int y) const;

	AmenBreakProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Meter> meter; std::unique_ptr<ClipBox> clipBox;
	juce::OwnedArray<cex::panel::Dial> dials, sounds; juce::OwnedArray<cex::panel::Key> keys, mutes; juce::OwnedArray<Button> buttons; juce::OwnedArray<Window> windows;
	std::unique_ptr<juce::FileChooser> chooser; int dropAt = -1;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AmenBreakEditor)
};
