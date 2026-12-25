// Four Gauges: il pannello di Cex Ambient
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class AmbientEditor : public cex::inst::Panel
{
public:
	explicit AmbientEditor(AmbientProcessor&);
	~AmbientEditor() override;
private:
	struct Plate; struct Gauges; struct Note; struct Channel;
	void advance(bool) override; bool onPage(const juce::String&) const override; bool acts(const juce::String&) const override; juce::String label(const juce::String&) const override;
	void scatter(); void newRhythm();      // le regole a caso del device
	AmbientProcessor& ambient; std::unique_ptr<Plate> face; std::unique_ptr<Gauges> gauges; juce::OwnedArray<Note> notes; juce::OwnedArray<Channel> channels; std::vector<juce::Component*> delayParts, playParts; int page = 0;      // Delay, Mixer o Play
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AmbientEditor)
};
