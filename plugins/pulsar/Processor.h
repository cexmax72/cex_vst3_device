// Cex Pulsar - la sintesi pulsar di Curtis Roads, con le modulazioni interne (motore: dsp/pulsar, dsp/mod)
#pragma once
#include "../../dsp/pulsar/Synth.h"
#include "../common/Instrument.h"

class PulsarProcessor : public cex::inst::Instrument<cexpls::Synth>
{
public:
	using Drawn = std::array<float, cexpls::M>;
	PulsarProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexpls::Settings settings() const override;
	bool load(const juce::File&);                                         // un ciclo di questo suono diventa l'onda User
	juce::String wavName() const { const juce::ScopedLock l(userLock); return userName; }
	std::shared_ptr<const Drawn> userWave() const { const juce::ScopedLock l(userLock); return drawn; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void take() override { if (const int p = pending.exchange(-1, std::memory_order_acquire); p >= 0) synth->setUser(p == 2 ? nullptr : sets[(size_t) p].data()); }
	void saveMore(juce::ValueTree&) override; void loadMore(const juce::ValueTree&) override; void use(const std::vector<float>& cycle, const juce::String& name);
	std::array<std::vector<float>, 2> sets; std::atomic<int> pending { -1 }; int latest = 1; juce::CriticalSection buildLock, userLock;      // due tabelle: si scrive in quella che il motore non legge
	std::vector<float> user; juce::String userName; std::shared_ptr<const Drawn> drawn; std::array<std::atomic<float>*, 45> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulsarProcessor)
};
