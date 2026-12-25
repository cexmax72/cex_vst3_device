// Strike Scope: il pannello di Cex MacroVoice
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class MacroVoiceEditor : public cex::inst::Panel
{
public:
	explicit MacroVoiceEditor(MacroVoiceProcessor&);
	~MacroVoiceEditor() override;
private:
	struct Plate; struct Scope; struct Note; struct Preview;
	void advance(bool) override; juce::String label(const juce::String&) const override; juce::String shown(const juce::String&) const override; void scatter(); void step(int);
	MacroVoiceProcessor& macro; std::unique_ptr<Plate> face; std::unique_ptr<Preview> preview; std::unique_ptr<Scope> scope; juce::OwnedArray<Note> notes;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MacroVoiceEditor)
};
