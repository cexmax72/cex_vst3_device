// Mode Analyzer: il pannello di Cex ModalFx
#pragma once
#include "Processor.h"
#include "../common/Panel.h"
#include <juce_dsp/juce_dsp.h>

class ModalFxEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit ModalFxEditor(ModalFxProcessor&);
	~ModalFxEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void paintOverChildren(juce::Graphics&) override;
	void resized() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override;
	void fileDragEnter(const juce::StringArray&, int, int) override { dropping = true; repaint(); }
	void fileDragExit(const juce::StringArray&) override { dropping = false; repaint(); }
	void filesDropped(const juce::StringArray&, int, int) override;
private:
	struct Plate; struct Screen; struct Traces; struct Notes; struct Dial; struct Key; struct Load;
	void timerCallback() override;
	void load(const juce::File&);

	ModalFxProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Traces> traces; std::unique_ptr<Notes> notes; std::unique_ptr<Load> loadKey; std::unique_ptr<cex::panel::Snaps> snaps;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys; std::unique_ptr<juce::FileChooser> chooser;
	juce::String message; juce::uint32 messageUntil = 0; bool dropping = false;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModalFxEditor)
};
