// Cex GrainDelay - delay granulare e multitap (motore: dsp/graindelay)
#pragma once
#include "../../dsp/graindelay/GrainDelayEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class GrainDelayProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
	static constexpr int numBins = 960;                    // forma d'onda disegnata sul nastro
	static constexpr double tapeSeconds = 4.0;
	enum class Op { none, reverse, normalize, fade, shuffle, undo };
	struct View {                                          // fotografia per il pannello
		struct Grain { float age = 0, level = 0, length = 0, speed = 1, pan = 0, phase = 0; };
		std::array<Grain, 40> grain; int num = 0;
		float feedback = 0, output = 0, input = 0, base = 0; bool delayMode = false;
	};

	GrainDelayProcessor();
	~GrainDelayProcessor() override { stopTimer(); }

	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout&) const override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return false; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return 20.0; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	View getView() const;
	float tapePeak(float u) const;                         // u = 0 adesso, 1 = quattro secondi fa
	void seedOnce() { seedClicks.fetch_add(1); }
	bool canUndo() const { return undoReady.load(); }

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void timerCallback() override;
	void runOp(Op);
	void rebuildPeaks(const std::vector<float>&, int write);
	float raw(const char* id) const { return apvts.getRawParameterValue(id)->load(); }

	GrainDelayEngine engine;
	std::array<std::vector<float>, 2> tape;                // uno suona, l'altro serve a Undo
	std::atomic<int> active { 0 }, wanted { 0 };
	int tapeLen = 0, usable = 0;
	std::atomic<int> writePos { 0 }, seedClicks { 0 };
	std::atomic<bool> frozenNow { false }, undoReady { false };
	int undoWrite = -1, seedSeen = 0, seedHold = 0;
	double rate = 48000.0, beat = 0.0;
	std::array<std::atomic<float>, 2 * numBins + 200> peaks {};
	int binSize = 200, lastBin = -1;
	float meterFb = 0, meterOut = 0, meterIn = 0;

	Op pending = Op::none; int pendingTicks = 0;
	struct Slot { std::array<std::atomic<float>, 40 * 6 + 6> f {}; std::atomic<uint32_t> seq { 0 }; } view;
	struct Pulse { const char* id; Op op; std::atomic<float>* v; bool was; };
	std::array<Pulse, 5> pulses;
	std::array<std::atomic<float>*, 21> src {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrainDelayProcessor)
};
