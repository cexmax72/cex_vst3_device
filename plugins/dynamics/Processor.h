// Cex Dynamics - inviluppo, vactrol, follower, compressore, filtro e Lorenz su due canali (motore: dsp/dynamics)
#pragma once
#include "../../dsp/dynamics/DynamicsEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class DynamicsProcessor : public juce::AudioProcessor
{
public:
	static constexpr int numBins = 240;                    // storia disegnata sulla lastra
	static constexpr double historySeconds = 4.0;
	struct Channel { float gain = 0, freq = 1, reduction = 0, x = 0, z = 0; };
	struct Bin { float freq = 0, level = 0, gain = 0, input = 0; };   // filtro 0..1, picco in uscita, guadagno, picco in ingresso

	DynamicsProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout&) const override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return false; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return 0.0; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	Channel channel(int c) const { const auto& q = now[(size_t) c]; return { q[0].load(std::memory_order_relaxed), q[1].load(std::memory_order_relaxed), q[2].load(std::memory_order_relaxed), q[3].load(std::memory_order_relaxed), q[4].load(std::memory_order_relaxed) }; }
	Bin history(int c, int ago) const;                     // ago = 0 adesso, numBins - 1 quattro secondi fa
	float outputLevel() const { return meterOut.load(std::memory_order_relaxed); }
	float inputLevel() const { return meterIn.load(std::memory_order_relaxed); }
	bool sidechainOn() const { return scOn.load(std::memory_order_relaxed); }
	void trigOnce() { trigClicks.fetch_add(1); }           // un tocco dura almeno 30 ms, anche con blocchi lunghi
	int value(const char* id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static BusesProperties buses();
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();

	std::array<DynamicsEngine, 2> engine;                  // canale 1, canale 2 con il percorso finale
	std::array<std::atomic<float>*, 18> src {};
	double rate = 48000.0, beat = 0.0, lastFrac = 0.0;
	std::atomic<int> trigClicks { 0 }; int trigSeen = 0, trigHold = 0;
	std::array<std::array<std::atomic<float>, 5>, 2> now {};
	std::array<std::array<std::array<std::atomic<float>, 4>, numBins>, 2> hist {};
	std::atomic<int> histPos { 0 }; int binLen = 800, binCount = 0; std::array<float, 2> binPeak {}; float binIn = 0;
	std::atomic<float> meterIn { 0 }, meterOut { 0 }; std::atomic<bool> scOn { false };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DynamicsProcessor)
};
