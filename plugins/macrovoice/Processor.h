// Cex MacroVoice - 24 modelli di sintesi con gli stessi tre comandi, con le modulazioni interne (motore: dsp/macrovoice, dsp/mod)
#pragma once
#include "../../dsp/macrovoice/Synth.h"
#include "../common/Instrument.h"

namespace cexmv {
struct Info { const char *name, *cell, *harmonics, *timbre, *morph; };      // nome, nome breve per la mappa, che cosa fanno i tre comandi
extern const Info kInfo[kModels];
}
class MacroVoiceProcessor : public cex::inst::Instrument<cexmv::Synth>
{
public:
	MacroVoiceProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexmv::Settings settings() const override;
	double getTailLengthSeconds() const override { return 12; }
	const cexmv::Synth::Trace& trace() const { return synth->trace; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	std::array<std::atomic<float>*, 18> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MacroVoiceProcessor)
};
