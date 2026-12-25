// Cex TideOsc - un'onda fra due pendenze, sola, in accordo o in quattro copie sfasate, con le modulazioni interne (motore: dsp/tideosc, dsp/mod)
#pragma once
#include "../../dsp/tideosc/Synth.h"
#include "../common/Instrument.h"

class TideOscProcessor : public cex::inst::Instrument<cexto::Synth>
{
public:
	TideOscProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexto::Settings settings() const override;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	std::array<std::atomic<float>*, 19> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TideOscProcessor)
};
