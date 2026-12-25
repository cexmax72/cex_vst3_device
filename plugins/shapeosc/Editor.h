// Shape Atlas: il pannello di Cex ShapeOsc
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class ShapeOscEditor : public cex::inst::Panel
{
public:
	explicit ShapeOscEditor(ShapeOscProcessor&);
	~ShapeOscEditor() override;
private:
	struct Plate; struct Atlas; struct Note; struct Preview;
	void advance(bool) override; bool acts(const juce::String&) const override; juce::String label(const juce::String&) const override; juce::String shown(const juce::String&) const override; void scatter(); void step(int);
	ShapeOscProcessor& shape; std::unique_ptr<Plate> face; std::unique_ptr<Preview> preview; std::unique_ptr<Atlas> atlas; juce::OwnedArray<Note> notes;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShapeOscEditor)
};
