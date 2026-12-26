// Cex RandomSeq - ritmi e note a caso con una memoria che li fa tornare. Manda note MIDI (motore: dsp/randomseq)
#pragma once
#include "../../dsp/randomseq/Player.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class RandomSeqProcessor : public juce::AudioProcessor
{
public:
	RandomSeqProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return true; }
	double getTailLengthSeconds() const override { return 0; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	// quello che la finestra mostra
	struct Shown { std::atomic<bool> run { false }, waits { false }; std::atomic<double> along { 0 }, beats { 0 }, phase { 0 }, bar { 4 }; } shown;      // along: quanto del passo e' gia' passato
	int value(const juce::String& id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexrq::Settings settings() const;

	// solo thread dei messaggi
	cexrq::Brain brain() const { const juce::SpinLock::ScopedLockType l(lock); return shared; }
	std::vector<cexrq::Step> recent(int n) const;                     // gli ultimi passi suonati, dal piu' vecchio
	std::vector<cexrq::Step> coming(int n);                           // i prossimi, con i comandi come sono adesso
	const cexrq::Pattern& pattern() { return ahead.get(settings().recipe, brain().cycle); }
	void newPattern();                                                // un altro Seed, che cambi davvero il ritmo
	void otherNotes() { reroll = true; }                              // riempie la memoria con numeri nuovi
	juce::MidiMessageSequence lastBars(int bars, double& beats) const; // quello che si e' appena sentito, a 960 ppq
	juce::MidiMessageSequence lastSteps(int steps, double& beats) const;

	juce::AudioProcessorValueTreeState apvts; cex::SnapshotBank<16> snapshots;
	int editorWidth = 1200, picked = 8;                               // picked: passi scelti per la clip
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	struct Sounding { int pitch = 0, channel = 1; double end = 0; int start = 0; };
	struct Played { double beat = 0, length = 0; int pitch = 0, vel = 0; };
	void offs(juce::MidiBuffer&, double until);
	void halt(juce::MidiBuffer&, int at);
	juce::MidiMessageSequence cut(double from, double beats) const;
	cexrq::Player player; cexrq::Tone tone; std::array<Sounding, 128> on; int sounding = 0; std::atomic<double> sr { 48000 }; juce::MidiBuffer out;
	mutable juce::SpinLock lock; cexrq::Brain shared; bool load = false; std::atomic<bool> reroll { false }; cexrq::Builder ahead;
	std::vector<cexrq::Step> log; std::vector<Played> notes; std::atomic<juce::int64> logged { 0 }, played { 0 };
	std::array<std::atomic<float>*, 48> gp {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RandomSeqProcessor)
};
