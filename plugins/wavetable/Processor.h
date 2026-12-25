// Cex Wavetable - 64 onde su una mappa e un percorso che ci cammina sopra, con le modulazioni interne (motore: dsp/wavetable, dsp/mod)
#pragma once
#include "../../dsp/wavetable/Synth.h"
#include "../common/Instrument.h"

class WavetableProcessor : public cex::inst::Instrument<cexwt::Synth>
{
public:
	WavetableProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexwt::Settings settings() const override;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	std::array<std::atomic<float>*, 30> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WavetableProcessor)
};
