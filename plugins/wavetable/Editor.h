// Path Unrolled: il pannello di Cex Wavetable
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class WavetableEditor : public cex::inst::Panel
{
public:
	explicit WavetableEditor(WavetableProcessor&);
	~WavetableEditor() override;
private:
	struct Plate; struct Lap; struct Icons;
	void advance(bool) override; bool acts(const juce::String&) const override; bool onPage(const juce::String&) const override; juce::String label(const juce::String&) const override; void scatter();
	WavetableProcessor& wt; std::unique_ptr<Plate> face; std::unique_ptr<Lap> screen; std::unique_ptr<Icons> icons;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WavetableEditor)
};
