// Cex ModalFx - risonatore modale eccitato da qualunque suono, accordato con la manopola o con le note MIDI (motore: dsp/modalfx)
#pragma once
#include "../../dsp/modalfx/ModalEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class ModalFxProcessor : public juce::AudioProcessor
{
public:
	static constexpr int tapSize = 1 << 14;                // coda e ingresso per lo spettro, a 44-50 kHz
	enum Live { pitch, position, damping, inputLevel, lives };

	ModalFxProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout&) const override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override;
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	float peak(int which) const { return meter[(size_t) which].load(std::memory_order_relaxed); }   // 0 ingresso, 1 risonatore, 2 uscita
	float live(Live l) const { return now[(size_t) l].load(std::memory_order_relaxed); }
	int playedNote() const { return noteNow.load(std::memory_order_relaxed); }                       // -1 = nessuna
	double rate() const { return sr.load(std::memory_order_relaxed); }
	double tapRate() const { return rate() / tapStep.load(std::memory_order_relaxed); }
	void copyTap(int which, float* dest, int n) const;                                              // 0 coda, 1 ingresso: gli ultimi n campioni
	int value(const char* id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexmodal::Settings settings() const;

	// materiale Custom: solo thread dei messaggi. loadSound torna un messaggio d'errore, o niente se va bene
	juce::String loadSound(const juce::File&);
	const modal::Table& customModes() const { return modes; }
	const juce::String& customName() const { return modesName; }

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void useCustom(const juce::String&, const modal::Table&);
	cexmodal::Engine engine;
	std::array<std::atomic<float>*, 22> src {};
	std::atomic<double> sr { 48000.0 };
	std::array<std::atomic<float>, 3> meter {}; std::array<std::atomic<float>, lives> now {}; std::atomic<int> noteNow { -1 };
	std::array<std::vector<std::atomic<float>>, 2> tap { std::vector<std::atomic<float>>(tapSize), std::vector<std::atomic<float>>(tapSize) }; std::atomic<juce::int64> tapPos { 0 }; std::atomic<int> tapStep { 1 }; int tapCount = 0; double tapSum[2] {};
	modal::Table modes, handed; juce::String modesName; juce::SpinLock handLock; std::atomic<bool> fresh { false };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModalFxProcessor)
};
