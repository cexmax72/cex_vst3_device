// Cex TableOsc - oscillatore a tabelle con le modulazioni interne (motore: dsp/tableosc, dsp/mod)
#pragma once
#include "../../dsp/tableosc/Synth.h"
#include "../common/Instrument.h"

class TableOscProcessor : public cex::inst::Instrument<cextab::Synth>, private juce::Thread
{
public:
	TableOscProcessor();
	~TableOscProcessor() override;
	void prepareToPlay(double, int) override;
	juce::AudioProcessorEditor* createEditor() override;
	cextab::Settings settings() const override;
	// dal thread dell'editor
	bool load(const juce::File&);
	juce::String wavName() const { const juce::ScopedLock l(userLock); return userName; }
	std::shared_ptr<const cextab::View> table() const { const juce::ScopedLock l(userLock); return shown; }
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void before() override { lastBlock = juce::Time::getMillisecondCounter(); }
	void take() override { if (pending.load() >= 0) spare = false; if (const int p = pending.exchange(-1, std::memory_order_acquire); p >= 0) synth->choose(p, pendingFrames.load()); }
	void after() override { if (synth->settled()) spare.store(true, std::memory_order_release); }
	void saveMore(juce::ValueTree&) override; void loadMore(const juce::ValueTree&) override;
	void run() override;
	cextab::Recipe wanted() const; bool stale() const; void build(int set);      // build solo con buildLock
	std::vector<float> tables; std::array<std::atomic<float>*, 25> src {};
	juce::CriticalSection buildLock; cextab::Recipe made { -1 }; int madeUser = -1, latest = 1; std::atomic<int> pending { -1 }, pendingFrames { 64 }; std::atomic<bool> spare { true }; std::atomic<juce::uint32> lastBlock { 0 };
	juce::CriticalSection userLock; std::vector<float> user; juce::String userName; std::atomic<int> userTurn { 0 }; std::shared_ptr<const cextab::View> shown;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TableOscProcessor)
};
