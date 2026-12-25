// Cex ModalVoice - un corpo suonato con l'arco, col soffio o con un colpo, con le modulazioni interne (motore: dsp/modalvoice, dsp/mod)
#pragma once
#include "../../dsp/modalvoice/Partials.h"
#include "../../dsp/modalvoice/Synth.h"
#include "../common/Instrument.h"

class ModalVoiceProcessor : public cex::inst::Instrument<cexmo::Synth>
{
public:
	static constexpr int kLongest = 4 * (int) cexmo::kRate;
	ModalVoiceProcessor();
	void prepareToPlay(double, int) override;
	double getTailLengthSeconds() const override { return 20; }
	juce::AudioProcessorEditor* createEditor() override;
	cexmo::Settings settings() const override;
	const cexmo::Synth::Trace& trace() const { return synth->trace; }
	bool load(const juce::File&);                                         // il suono colpisce il corpo a ogni nota
	void clear() { use({}, {}); changed(); }
	juce::String wavName() const { const juce::ScopedLock l(userLock); return name; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void take() override { if (const int p = pending.exchange(-1, std::memory_order_acquire); p >= 0) synth->setWav(p == 2 ? cexmo::Wav() : cexmo::Wav { sets[(size_t) p].data(), sizes[(size_t) p] }); }
	void saveMore(juce::ValueTree&) override; void loadMore(const juce::ValueTree&) override; void use(const std::vector<juce::int16>&, const juce::String&);
	std::array<std::vector<float>, 2> sets; std::array<int, 2> sizes {}; std::atomic<int> pending { -1 }; int latest = 1; juce::CriticalSection buildLock, userLock;      // due suoni: si scrive in quello che il motore non legge
	std::vector<juce::int16> sound; juce::String name; std::array<std::atomic<float>*, 27> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModalVoiceProcessor)
};
