// Cex Resonator - la traccia fa suonare corde, piastre, campane, una voce FM o un synth ad accordi (motore: dsp/resonator)
#pragma once
#include "../../dsp/resonator/Map.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class ResonatorProcessor : public juce::AudioProcessor
{
public:
	static constexpr int voices = cexres::Engine::kUnits, levels = cexres::Engine::kLevels;

	ResonatorProcessor();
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

	float peak(int which) const { return meter[(size_t) which].load(std::memory_order_relaxed); }   // 0 ingresso, 1 e 2 uscita
	float level(int voice, int i) const { return ring[(size_t) (voice * levels + i)].load(std::memory_order_relaxed); }
	int note(int voice) const { return notes[(size_t) voice].load(std::memory_order_relaxed); }      // -1 = nessuna
	bool isOn(int voice) const { return open[(size_t) voice].load(std::memory_order_relaxed); }
	int newest() const { return last.load(std::memory_order_relaxed); }                              // la voce suonata per ultima
	unsigned strums() const { return hits.load(std::memory_order_relaxed); }
	double rate() const { return sr.load(std::memory_order_relaxed); }
	double baseRate() const { return rate() / cexdsp::factorFor(rate()); }
	int value(const char* id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexres::Settings settings() const;

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	cexres::Engine engine;
	std::array<std::atomic<float>*, 25> src {};
	std::atomic<double> sr { 48000.0 };
	std::array<std::atomic<float>, 3> meter {}; std::array<std::atomic<float>, voices * levels> ring {}; std::array<std::atomic<int>, voices> notes {}; std::array<std::atomic<bool>, voices> open {}; std::atomic<int> last { 0 }; std::atomic<unsigned> hits { 0 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonatorProcessor)
};
