// Cex ShapeOsc - 48 modelli di oscillatore con gli stessi due comandi, scale e accordi, con le modulazioni interne (motore: dsp/shapeosc, dsp/mod)
#pragma once
#include "../../dsp/shapeosc/Synth.h"
#include "../common/Instrument.h"

namespace cexso {
struct Info { const char *name, *cell, *timbre, *color; };      // nome, nome breve per la mappa, che cosa fanno i due comandi
extern const Info kInfo[kModels];
extern const char* const kScaleName[kScales];
}
class ShapeOscProcessor : public cex::inst::Instrument<cexso::Synth>
{
public:
	ShapeOscProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexso::Settings settings() const override;
	const cexso::Synth::Trace& trace() const { return synth->trace; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	std::array<std::atomic<float>*, 26> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShapeOscProcessor)
};
