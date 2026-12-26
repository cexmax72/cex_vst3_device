// Cex Permute - fino a otto note, una volta ciascuna, in un ordine che ha un numero. Manda note MIDI (motore: dsp/permute)
#pragma once
#include "../../dsp/permute/Player.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class PermuteProcessor : public juce::AudioProcessor
{
public:
	PermuteProcessor();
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
	struct Shown { std::atomic<bool> run { false }, waits { false }; std::atomic<juce::int64> step { 0 }; std::atomic<juce::uint64> keys { 0 }; std::atomic<int> pitch { -1 }, vel { 0 }, count { 0 }; } shown;
	int value(const juce::String& id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexpm::Settings settings() const;
	cexpm::Notes notes() const;                                       // le note da mettere in ordine, dalla bassa all'alta
	juce::int64 cycle() const;                                        // quello che suona adesso
	juce::int64 change() const { return cexpm::changeOf(settings().melody, cycle()); }
	int number() const { return cexpm::numberAt(settings().melody, notes().n, change()); }
	void click(int pitch) { clicks[(size_t) (pitch >> 6 & 1)].fetch_xor(juce::uint64 (1) << (pitch & 63)); }        // un tasto della finestra

	// solo thread dei messaggi
	void setNumber(int);                                              // sposta Index in modo che il ciclo in corso suoni quest'ordine
	void put(int note, int step);                                     // scambia di posto due note
	juce::MidiMessageSequence clip(int cycles, double& beats) const;  // la melodia di adesso e quelle dopo, a 960 ppq

	juce::AudioProcessorValueTreeState apvts; cex::SnapshotBank<16> snapshots;
	int editorWidth = 1200;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	struct Sounding { int pitch = 0, channel = 1; double end = 0; };
	void offs(juce::MidiBuffer&, double until);
	void halt(juce::MidiBuffer&, int at);
	cexpm::Player player; cexpm::Tone tone; std::array<Sounding, 128> on; int sounding = 0; std::atomic<double> sr { 48000 }; juce::MidiBuffer out; bool wasKeys = false, wasLatch = false;
	std::array<std::atomic<juce::uint64>, 2> clicks {}; std::atomic<bool> forget { false };
	std::array<std::atomic<float>*, 27> gp {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PermuteProcessor)
};
