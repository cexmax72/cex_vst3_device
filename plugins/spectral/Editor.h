// Sonogram: il pannello di Cex Spectral
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class SpectralEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit SpectralEditor(SpectralProcessor&);
	~SpectralEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
private:
	struct Plate; struct Sonogram; struct Scanner; struct Screen; struct Strip; struct Traces; struct Dial; struct Key;
	void timerCallback() override;

	SpectralProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Sonogram> sono; std::unique_ptr<Screen> screen; std::unique_ptr<Strip> strip; std::unique_ptr<Traces> traces; std::unique_ptr<cex::panel::Snaps> snaps;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpectralEditor)
};
