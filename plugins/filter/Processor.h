// Cex Filter - filtro stereo BP2, LP2, LP4 e Moog con LFO e inviluppo (motore: dsp/filter)
#pragma once
#include "../../dsp/filter/FilterEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class FilterProcessor : public juce::AudioProcessor
{
public:
	static constexpr int numBins = 400, tapSize = 16384;   // quattro secondi di tracciati; campioni recenti per lo spettro
	struct Bin { float env = 0, lfo[2] {}; };

	FilterProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout&) const override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return false; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return 1.0; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	float cutoffNow(int c) const { return nowCut[(size_t) c].load(std::memory_order_relaxed); }     // 0 = 20 Hz, 1 = 20 kHz
	float resNow() const { return nowRes.load(std::memory_order_relaxed); }
	float peakIn() const { return meter[0].load(std::memory_order_relaxed); }
	float peakOut() const { return meter[1].load(std::memory_order_relaxed); }
	Bin history(int ago) const;                            // ago = 0 adesso, un punto ogni 10 ms
	void copyTap(int which, float* dest, int n) const;     // 0 ingresso, 1 uscita: gli ultimi n campioni in mono
	double rate() const { return sr.load(std::memory_order_relaxed); }
	int value(const char* id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexfilter::Settings settings() const;

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	cexfilter::Engine engine;
	std::array<std::atomic<float>*, 17> src {};
	std::atomic<double> sr { 48000.0 }; double beat = 0.0;
	std::array<std::atomic<float>, 2> nowCut {}, meter {}; std::atomic<float> nowRes { 0 };
	std::array<std::array<std::atomic<float>, 3>, numBins> hist {}; std::atomic<int> histPos { 0 }; int binLen = 480, binCount = 0;
	std::array<std::vector<std::atomic<float>>, 2> tap { std::vector<std::atomic<float>>(tapSize), std::vector<std::atomic<float>>(tapSize) }; std::atomic<int> tapPos { 0 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterProcessor)
};
