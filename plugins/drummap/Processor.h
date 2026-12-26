// Cex DrumMap - cassa, rullante e charleston da una mappa di ritmi, da Euclid o da un crivello. Manda note MIDI (motore: dsp/drummap)
#pragma once
#include "../../dsp/drummap/Player.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class DrumMapProcessor : public juce::AudioProcessor
{
public:
	DrumMapProcessor();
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
	struct Shown { std::atomic<bool> run { false }, waits { false }; std::atomic<double> pos { 0 }, bpm { 120 }; std::atomic<juce::int64> origin { 0 }, shift { 0 }; } shown;
	int value(const juce::String& id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexdm::Settings settings() const;
	double here() const { return shown.pos.load() - (double) shown.origin.load(); }      // passi dal passo 1
	juce::int64 bar() const { return cexdm::floorDiv((juce::int64) std::floor(here() + 1e-6), cexdm::kBar) * cexdm::kBar; }      // primo passo della battuta che suona

	// solo thread dei messaggi
	void restart() { again = true; }
	void newTake();
	juce::MidiMessageSequence clip(int bars, double& beats) const;       // questa battuta e le prossime, come suoneranno, a 960 ppq

	juce::AudioProcessorValueTreeState apvts; cex::SnapshotBank<16> snapshots; int editorWidth = 1200;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	struct Sounding { int pitch = 0, channel = 1; double end = 0; int start = 0; };
	void offs(juce::MidiBuffer&, double until);
	void halt(juce::MidiBuffer&, int at);
	cexdm::Player player; cexdm::Kit kit; std::array<Sounding, 128> on; int sounding = 0; std::atomic<double> sr { 48000 }; juce::MidiBuffer out; std::atomic<bool> again { false };
	std::array<std::atomic<float>*, 72> gp {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumMapProcessor)
};
