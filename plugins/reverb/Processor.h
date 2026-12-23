// Cex Reverb - riverbero con due modelli, Classic e Space, Freeze e Duck (motore: dsp/reverb)
#pragma once
#include "../../dsp/reverb/ReverbEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class ReverbProcessor : public juce::AudioProcessor
{
public:
	static constexpr int tapSize = 1 << 19;                // oltre sei secondi di coda per lo spettro, a 44-50 kHz

	ReverbProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout&) const override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return false; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override;
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	float peak(int which) const { return meter[(size_t) which].load(std::memory_order_relaxed); }   // 0 ingresso, 1 coda, 2 uscita
	juce::int64 tapEnd() const { return tapPos.load(std::memory_order_acquire); }                   // campioni di coda scritti finora
	double tapRate() const { return sr.load(std::memory_order_relaxed) / tapStep.load(std::memory_order_relaxed); }
	void copyTap(juce::int64 end, float* dest, int n) const;                                        // gli n campioni prima di end
	double rate() const { return sr.load(std::memory_order_relaxed); }
	int value(const char* id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexreverb::Settings settings() const;

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	cexreverb::Engine engine;
	std::array<std::atomic<float>*, 20> src {};
	std::atomic<double> sr { 48000.0 }, bpm { 120.0 };
	std::array<std::atomic<float>, 3> meter {};
	std::vector<std::atomic<float>> tap = std::vector<std::atomic<float>>(tapSize); std::atomic<juce::int64> tapPos { 0 }; std::atomic<int> tapStep { 1 }; int tapCount = 0; double tapSum = 0;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReverbProcessor)
};
