// Cex Strings - corde pizzicate, percosse, sfregate e soffiate, con le modulazioni interne (motore: dsp/strings, dsp/resonator, dsp/mod)
#pragma once
#include "../../dsp/strings/Synth.h"
#include "../common/Instrument.h"

namespace cexstr {
struct Info { const char *name, *cell, *structure, *brightness, *position; };      // nome, nome sul tasto, che cosa fanno tre manopole
extern const Info kInfo[kModels]; extern const char* const kSynths[kModels];
juce::String timeText(double t, int exciter, bool synth);                          // quanto vale Time con questo eccitatore
}
class StringsProcessor : public cex::inst::Instrument<cexstr::Synth>
{
public:
	StringsProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexstr::Settings settings() const override;
	double getTailLengthSeconds() const override { return 20; }
	const cexstr::Synth::Trace& trace() const { return synth->trace; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	std::array<std::atomic<float>*, 21> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StringsProcessor)
};
