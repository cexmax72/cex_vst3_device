// String Bench: il pannello di Cex Strings
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class StringsEditor : public cex::inst::Panel
{
public:
	explicit StringsEditor(StringsProcessor&);
	~StringsEditor() override;
private:
	struct Plate; struct Bench; struct Note; struct Preview;
	void advance(bool) override; bool acts(const juce::String&) const override; juce::String label(const juce::String&) const override; juce::String shown(const juce::String&) const override; void scatter();
	StringsProcessor& strings; std::unique_ptr<Plate> face; std::unique_ptr<Preview> preview; std::unique_ptr<Bench> bench; juce::OwnedArray<Note> notes;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StringsEditor)
};
