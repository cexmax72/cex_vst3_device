// Cex HarmOsc - sedici armoniche sotto due dossi, e le stesse rimescolate, con le modulazioni interne (motore: dsp/harmosc, dsp/mod)
#pragma once
#include "../../dsp/harmosc/Synth.h"
#include "../common/Instrument.h"

class HarmOscProcessor : public cex::inst::Instrument<cexho::Synth>
{
public:
	HarmOscProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexho::Settings settings() const override;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	std::array<std::atomic<float>*, 32> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmOscProcessor)
};
