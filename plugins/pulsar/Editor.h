// Train Scope: il pannello di Cex Pulsar
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class PulsarEditor : public cex::inst::Panel, public juce::FileDragAndDropTarget
{
public:
	explicit PulsarEditor(PulsarProcessor&);
	~PulsarEditor() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
	void fileDragEnter(const juce::StringArray&, int, int) override;
	void fileDragExit(const juce::StringArray&) override;
	void filesDropped(const juce::StringArray&, int, int) override;
private:
	struct Plate; struct Scope; struct Note;
	void advance(bool) override; bool acts(const juce::String&) const override; bool onPage(const juce::String&) const override; juce::String label(const juce::String&) const override;
	void choose(); void open(const juce::File&); void scatter();
	PulsarProcessor& pulsar; std::unique_ptr<Plate> face; std::unique_ptr<Scope> scope; std::unique_ptr<Note> note; std::unique_ptr<juce::FileChooser> chooser;
	int page = 0, sel = 0; std::vector<juce::Component*> trainKeys, maskKeys;      // Pulsaret, Train, Mask; la formante scelta
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulsarEditor)
};
