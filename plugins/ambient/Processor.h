// Cex Ambient - nuvola di grani, corde, quattro ritmi e delay incrociato, con le modulazioni interne (motore: dsp/ambient, dsp/mod)
#pragma once
#include "../../dsp/ambient/Synth.h"
#include "../common/Instrument.h"

namespace cexam {
inline const juce::StringArray timeNames { "1/16", "1/8T", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2", "1/2D", "1 bar" }, stepNames { "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16" };
constexpr double timeBeats[] { .25, 1 / 3.0, .5, 2 / 3.0, .75, 1, 1.5, 2, 3, 4 }, stepRates[] { .5, 1, 1.5, 2, 3, 4 };
}
class AmbientProcessor : public cex::inst::Instrument<cexam::Synth>
{
public:
	AmbientProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexam::Settings settings() const override;
	double getTailLengthSeconds() const override { return apvts.getRawParameterValue("release")->load() * .001 + 12; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	std::array<std::atomic<float>*, 54> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AmbientProcessor)
};
