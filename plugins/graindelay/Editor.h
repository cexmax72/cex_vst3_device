// Tape Machine: il pannello di Cex GrainDelay
#pragma once
#include "Processor.h"
#include "../common/Controls.h"

class GrainDelayEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit GrainDelayEditor(GrainDelayProcessor&);
	~GrainDelayEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff0c4641)); }
	void resized() override;
private:
	struct Plate; struct Window; struct Vu; struct Knob; struct MiniKnob; struct Key; struct SeedButton; struct Lamps;
	void timerCallback() override;
	juce::RangedAudioParameter& par(const char* id) { return *proc.apvts.getParameter(id); }
	void knob(const char* id, int x, juce::uint32 cap, const char* rnd = nullptr);

	GrainDelayProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Window> window; std::unique_ptr<Vu> vuFb, vuOut; std::unique_ptr<SeedButton> seed; std::unique_ptr<Lamps> lamps;
	juce::OwnedArray<Knob> knobs; juce::OwnedArray<MiniKnob> minis; juce::OwnedArray<Key> keys;
	juce::TooltipWindow tips { this, 700 };
	float lastSig = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrainDelayEditor)
};
