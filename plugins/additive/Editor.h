// Spectrum Editor: il pannello di Cex Additive
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class AdditiveEditor : public cex::inst::Panel, public juce::FileDragAndDropTarget
{
public:
	explicit AdditiveEditor(AdditiveProcessor&);
	~AdditiveEditor() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
	void fileDragEnter(const juce::StringArray&, int, int) override;
	void fileDragExit(const juce::StringArray&) override;
	void filesDropped(const juce::StringArray&, int, int) override;
private:
	struct Plate; struct Spectrum; struct Root;
	void advance(bool) override; void choose(); void open(const juce::File&);
	AdditiveProcessor& add; std::unique_ptr<Plate> face; std::unique_ptr<Spectrum> spectrum; std::unique_ptr<Root> root; juce::Component* copyKey[2] {}; std::unique_ptr<juce::FileChooser> chooser;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AdditiveEditor)
};
