// Cex Terrain - sintesi wave terrain, con le modulazioni interne (motore: dsp/terrain, dsp/mod)
#pragma once
#include "../../dsp/terrain/Synth.h"
#include "../common/Instrument.h"

class TerrainProcessor : public cex::inst::Instrument<cexter::Synth>
{
public:
	TerrainProcessor();
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cexter::Settings settings() const override;
	bool load(const juce::File&);                                         // questo suono diventa la superficie User
	juce::String wavName() const { const juce::ScopedLock l(userLock); return userName; }
	std::shared_ptr<const std::vector<float>> userMap() const { const juce::ScopedLock l(userLock); return map; }      // i 6 livelli, per lo schermo
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void take() override { if (const int p = pending.exchange(-1, std::memory_order_acquire); p >= 0) synth->setUser(p == 2 ? nullptr : sets[(size_t) p].data()); }
	void saveMore(juce::ValueTree&) override; void loadMore(const juce::ValueTree&) override; void use(const std::vector<float>& rows, const juce::String& name);
	std::array<std::vector<float>, 2> sets; std::atomic<int> pending { -1 }; int latest = 1; juce::CriticalSection buildLock, userLock;      // due tabelle: si scrive in quella che il motore non legge
	std::vector<float> user; juce::String userName; std::shared_ptr<const std::vector<float>> map; std::array<std::atomic<float>*, 34> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TerrainProcessor)
};
