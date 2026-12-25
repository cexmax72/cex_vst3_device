// Spectrum Bench: il pannello di Cex HarmOsc
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class HarmOscEditor : public cex::inst::Panel
{
public:
	explicit HarmOscEditor(HarmOscProcessor&);
	~HarmOscEditor() override;
private:
	struct Plate; struct Bench; struct Note;
	void advance(bool) override; bool acts(const juce::String&) const override; bool onPage(const juce::String&) const override; juce::String label(const juce::String&) const override; void scatter(); void shuffle();
	HarmOscProcessor& ho; std::unique_ptr<Plate> face; std::unique_ptr<Bench> screen; std::unique_ptr<Note> readout;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmOscEditor)
};
