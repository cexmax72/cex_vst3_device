// Cex Granular - quattro secondi di suono letti a grani (motore: dsp/granular)
#pragma once
#include "../../dsp/granular/GranularEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class GranularProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener, private juce::Timer
{
public:
	using View = cexgran::Engine::View;
	GranularProcessor();
	~GranularProcessor() override;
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

	// un file audio diventa la memoria, e Freeze si accende; la memoria ferma si salva in un WAV. Restituiscono l'errore, o niente
	juce::String loadSound(const juce::File&);
	juce::String saveSound(const juce::File&);
	juce::String soundName() const { const juce::ScopedLock l(keep); return name; }

	View getView() const { const juce::SpinLock::ScopedLockType l(viewLock); return shared; }
	float peak(int which) const { return meter[(size_t) which].load(std::memory_order_relaxed); }      // 0 ingresso, 1 e 2 uscita
	float bin(int i) const { return engine.bins[(size_t) i].load(std::memory_order_relaxed); }
	float band(int frame, int i) const { return engine.bands[(size_t) (frame * cexgran::Engine::kBands + i)].load(std::memory_order_relaxed); }
	unsigned triggers() const { return hits.load(std::memory_order_relaxed); }
	double baseRate() const { return base.load(std::memory_order_relaxed); }
	cexgran::Settings settings() const;

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void parameterChanged(const juce::String&, float v) override { if (v > .5f) clicks.fetch_add(1); }
	void timerCallback() override;
	struct Sound { std::vector<float> l, r; double rate = 0; };
	bool frozenNow(Sound&) const;                      // copia del suono fermo, se c'e'
	void hand();                                       // `sound` passa al motore, nella sua misura
	cexgran::Engine engine;
	std::array<std::atomic<float>*, 20> src {};
	juce::CriticalSection keep; Sound sound; juce::String name;                                      // il suono caricato, finche' Freeze resta acceso
	juce::SpinLock handLock; cexgran::Clip handed; std::atomic<bool> fresh { false };
	mutable juce::SpinLock viewLock; View shared;
	std::atomic<double> base { 48000 }; std::atomic<int> size { 0 }; std::atomic<unsigned> clicks { 0 }, hits { 0 }; unsigned seen = 0; std::array<std::atomic<float>, 3> meter {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GranularProcessor)
};
