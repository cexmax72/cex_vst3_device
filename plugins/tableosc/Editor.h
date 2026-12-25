// Table Map: il pannello di Cex TableOsc
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class TableOscEditor : public cex::inst::Panel, public juce::FileDragAndDropTarget
{
public:
	explicit TableOscEditor(TableOscProcessor&);
	~TableOscEditor() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
	void fileDragEnter(const juce::StringArray&, int, int) override;
	void fileDragExit(const juce::StringArray&) override;
	void filesDropped(const juce::StringArray&, int, int) override;
private:
	struct Plate; struct Rows; struct TableView;
	void advance(bool) override; bool acts(const juce::String&) const override; void choose(); void open(const juce::File&);
	TableOscProcessor& osc; std::unique_ptr<Plate> face; std::unique_ptr<TableView> table; std::unique_ptr<juce::FileChooser> chooser;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TableOscEditor)
};
