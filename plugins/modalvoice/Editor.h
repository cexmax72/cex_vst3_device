// Partial Chart: il pannello di Cex ModalVoice
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class ModalVoiceEditor : public cex::inst::Panel, public juce::FileDragAndDropTarget
{
public:
	explicit ModalVoiceEditor(ModalVoiceProcessor&);
	~ModalVoiceEditor() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
	void fileDragEnter(const juce::StringArray&, int, int) override;
	void fileDragExit(const juce::StringArray&) override;
	void filesDropped(const juce::StringArray&, int, int) override;
private:
	struct Plate; struct Chart; struct Note; struct Preview;
	void advance(bool) override; bool acts(const juce::String&) const override; bool onPage(const juce::String&) const override; juce::String shown(const juce::String&) const override;
	void choose(); void open(const juce::File&); void scatter(); void material(int); int body() const { return choice("model") == cexmo::modal ? choice("material") : 0; }
	ModalVoiceProcessor& modal; std::unique_ptr<Plate> face; std::unique_ptr<Preview> preview; std::unique_ptr<Chart> chart; juce::OwnedArray<Note> notes; std::unique_ptr<juce::FileChooser> chooser; juce::Component *loadKey = nullptr, *clearKey = nullptr;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModalVoiceEditor)
};
