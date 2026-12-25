// Slope Scope: il pannello di Cex TideOsc
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class TideOscEditor : public cex::inst::Panel
{
public:
	explicit TideOscEditor(TideOscProcessor&);
	~TideOscEditor() override;
private:
	struct Plate; struct Slopes; struct Note;
	void advance(bool) override; bool acts(const juce::String&) const override; juce::String shown(const juce::String&) const override; void scatter(); bool isPreset(int) const; void preset(int); float raw(const char* id) const { return proc.apvts.getRawParameterValue(id)->load(); }
	TideOscProcessor& tide; std::unique_ptr<Plate> face; std::unique_ptr<Slopes> slopes; juce::OwnedArray<Note> notes;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TideOscEditor)
};
