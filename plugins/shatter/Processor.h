// Cex Shatter: dieci effetti che spezzano il suono a tempo
#pragma once
#include "../../dsp/shatter/Scenes.h"
#include "../../dsp/shatter/ShatterEngine.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <optional>

class ShatterProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener, private juce::Timer
{
public:
	static constexpr int kNote = 36, kBins = 1024, kRows = 12;                     // nota della scena 1; colonne e righe dello schermo
	ShatterProcessor();
	~ShatterProcessor() override;
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (l.getMainInputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainInputChannelSet() == juce::AudioChannelSet::mono()); }
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return "Cex Shatter"; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	bool isMidiEffect() const override { return false; }
	double getTailLengthSeconds() const override { return 12; }                    // la coda piu' lunga di Delay
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	float value(const char* id) const { return apvts.getRawParameterValue(id)->load(std::memory_order_relaxed); }
	int whole(const char* id) const { return juce::roundToInt(value(id)); }
	int scene() const { return sceneNow.load(std::memory_order_relaxed); }           // quella scelta, che si vede e si modifica
	int effect() const { return juce::jlimit(0, cexsh::kLanes - 1, whole("effect")); }
	juce::String text(int lane, int i, float v) const;                                // il valore i di una corsia, come si legge
	static juce::String filterText(float v);

	// solo thread dei messaggi
	void keep();                                                                      // prima di una modifica, per Undo
	bool undo();
	void sync();                                                                      // porta nei parametri i valori dell'effetto scelto
	void reset() { resets.fetch_add(1); }

	cexsh::Bank bank; juce::AudioProcessorValueTreeState apvts;
	std::atomic<int> solo { -1 }; int editorWidth = 1200;
	struct Shown {
		std::atomic<bool> running { false }, on { false }; std::atomic<int> scene { 0 }; std::atomic<double> pos { 0 }, cycle { 0 }; std::atomic<float> in { 0 }, out { 0 };
		std::array<std::array<std::atomic<float>, kBins>, kRows> wave {}; std::array<std::atomic<uint16_t>, kBins> active {}; std::array<std::atomic<float>, cexsh::kEffects> level {};
	} shown;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout(ShatterProcessor*);
	void parameterChanged(const juce::String&, float) override;
	void timerCallback() override { sync(); }
	void draw(const double* out, float in);
	ShatterEngine engine; std::vector<float> cells, values, st; uint32_t seenCells = 0, seenValues = 0; int rev = 0, trigger = 0; std::array<bool, 16> down {};
	std::array<std::atomic<float>*, 32> gp {}; std::atomic<int> sceneNow { 0 }, noted { 0 }, resets { 0 }; int seenResets = 0; double offset = 0, lastBeat = 0; bool wasPlaying = false;
	int bin = -1, tick = 0; std::array<float, kRows> top {}; uint16_t mask = 0;
	bool pushing = false; int seenNoted = 0; std::optional<std::pair<int, cexsh::Scene>> before;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShatterProcessor)
};
