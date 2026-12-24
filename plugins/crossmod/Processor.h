// Cex CrossMod - modulazione incrociata, vocoder, spostatore di frequenza, Doppler, Chebyshev e bit (motore: dsp/crossmod)
#pragma once
#include "../../dsp/crossmod/CrossModEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class CrossModProcessor : public juce::AudioProcessor
{
public:
	static constexpr int tapSize = 1 << 14;                // modulatore, portante e uscita per lo schermo, a 44-50 kHz
	enum Band { modBand, gainBand, outBand };

	CrossModProcessor();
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

	float peak(int which) const { return meter[(size_t) which].load(std::memory_order_relaxed); }     // 0 modulatore, 1 portante, 2 e 3 uscita
	float position(int axis) const { return place[(size_t) axis].load(std::memory_order_relaxed); }   // Doppler: X e Y, da -1 a 1
	float band(Band b, int i) const { return bands[(size_t) b][(size_t) i].load(std::memory_order_relaxed); }
	bool sidechainOn() const { return scOn.load(std::memory_order_relaxed); }
	double rate() const { return sr.load(std::memory_order_relaxed); }
	double tapRate() const { return rate() / tapStep.load(std::memory_order_relaxed); }
	juce::int64 tapEnd() const { return tapPos.load(std::memory_order_acquire); }
	void copyTap(int which, float* dest, int n, juce::int64 end) const;                                // 0 modulatore, 1 portante, 2 uscita
	cexcross::Settings settings() const;

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	cexcross::Engine engine;
	std::array<std::atomic<float>*, 15> src {};
	std::atomic<double> sr { 48000.0 }; std::atomic<bool> scOn { false };
	std::array<std::atomic<float>, 4> meter {}; std::array<std::atomic<float>, 2> place {}; std::array<std::array<std::atomic<float>, xmod::kBands>, 3> bands {};
	std::array<std::vector<std::atomic<float>>, 3> tap { std::vector<std::atomic<float>>(tapSize), std::vector<std::atomic<float>>(tapSize), std::vector<std::atomic<float>>(tapSize) }; std::atomic<juce::int64> tapPos { 0 }; std::atomic<int> tapStep { 1 }; int tapCount = 0; double tapSum[3] {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrossModProcessor)
};
