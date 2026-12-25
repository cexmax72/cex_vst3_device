// Cex Gendy - la sintesi stocastica di Xenakis, con le modulazioni interne (motore: dsp/gendy, dsp/mod)
#pragma once
#include "../../dsp/gendy/Synth.h"
#include "../common/Instrument.h"

class GendyProcessor : public cex::inst::Instrument<cexgendy::Synth>
{
public:
	GendyProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexgendy::Settings settings() const override;
	void renew() { ++asked; }                                             // un poligono nuovo per tutte le voci
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void take() override;
	std::array<std::atomic<float>*, 30> src {}; std::atomic<int> asked { 0 }; bool wasUp = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GendyProcessor)
};
