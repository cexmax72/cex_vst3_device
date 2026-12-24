// Cex TableOsc - oscillatore a tabelle con le modulazioni interne (motore: dsp/tableosc, dsp/mod)
#pragma once
#include "../../dsp/tableosc/Synth.h"
#include "../common/ModParams.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class TableOscProcessor : public juce::AudioProcessor, private juce::Thread
{
public:
	using Synth = cextab::Synth; using View = Synth::View; using KeySet = std::array<cexmod::Keys, cexmod::kMods>;
	TableOscProcessor();
	~TableOscProcessor() override;
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return apvts.getRawParameterValue("release")->load() * .001 + .05; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	View getView() const { const juce::SpinLock::ScopedLockType l(viewLock); return shared; }
	float peak(int c) const { return meter[(size_t) c].load(std::memory_order_relaxed); }
	// dal thread dell'editor
	bool load(const juce::File&);
	juce::String wavName() const { const juce::ScopedLock l(userLock); return userName; }
	KeySet keyframes() const { const juce::SpinLock::ScopedLockType l(keyLock); return keys; }
	void setKeyframes(const KeySet& k) { { const juce::SpinLock::ScopedLockType l(keyLock); keys = k; } keysNew.store(true, std::memory_order_release); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
	std::shared_ptr<const cextab::View> table() const { const juce::ScopedLock l(userLock); return shown; }
	const Synth& engine() const { return *synth; }
	cextab::Settings settings() const;

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void run() override;
	cextab::Recipe wanted() const; bool stale() const; void build(int set);      // build solo con buildLock
	std::unique_ptr<Synth> synth = std::make_unique<Synth>(); std::vector<float> tables; std::array<std::atomic<float>*, 25> src {}; cex::modp::Reader mods; cextab::Settings now;
	juce::CriticalSection buildLock; cextab::Recipe made { -1 }; int madeUser = -1, latest = 1; std::atomic<int> pending { -1 }, pendingFrames { 64 }; std::atomic<bool> spare { true }; std::atomic<juce::uint32> lastBlock { 0 };
	juce::CriticalSection userLock; std::vector<float> user; juce::String userName; std::atomic<int> userTurn { 0 }; std::shared_ptr<const cextab::View> shown;
	mutable juce::SpinLock keyLock; KeySet keys; std::atomic<bool> keysNew { true };
	double beat = 0; mutable juce::SpinLock viewLock; View shared; std::array<std::atomic<float>, 2> meter {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TableOscProcessor)
};
