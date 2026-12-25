// Cex Additive - 32 armoniche da disegnare, con le modulazioni interne (motore: dsp/additive, dsp/mod)
#pragma once
#include "../../dsp/additive/Synth.h"
#include "../common/Instrument.h"

class AdditiveProcessor : public cex::inst::Instrument<cexadd::Synth>
{
public:
	AdditiveProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexadd::Settings settings() const override;
	// gli spettri: slot 0 A, 1 B; harmonic da 0. Dal thread dell'editor; il motore li legge a ogni blocco
	float level(int slot, int harmonic) const { return drawn[(size_t) (slot * cexadd::N + harmonic)].load(std::memory_order_relaxed); }
	void setLevel(int slot, int harmonic, float v) { drawn[(size_t) (slot * cexadd::N + harmonic)].store(juce::jlimit(0.0f, 1.0f, v), std::memory_order_relaxed); }
	cexadd::Spectra spectra() const { cexadd::Spectra s; for (size_t i = 0; i < s.size(); ++i) s[i] = drawn[i].load(std::memory_order_relaxed); return s; }
	void shape(int slot, int which);                                      // Saw Sqr Tri Organ Bell Rand Clear
	void copy(int from);
	juce::String load(const juce::File&, int slot);                       // vuoto se e' andata bene, altrimenti il motivo
	juce::String root(int slot) const { const juce::ScopedLock l(rootLock); return roots[(size_t) slot]; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void take() override { synth->spectra = spectra(); }
	void saveMore(juce::ValueTree&) override; void loadMore(const juce::ValueTree&) override; void write(juce::ValueTree&) const; void read(const juce::ValueTree&);
	void setRoot(int slot, const juce::String& s) { const juce::ScopedLock l(rootLock); roots[(size_t) slot] = s; }
	std::array<std::atomic<float>, 2 * cexadd::N> drawn {}; std::array<std::atomic<float>*, 19> src {}; juce::CriticalSection rootLock; std::array<juce::String, 2> roots;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AdditiveProcessor)
};
