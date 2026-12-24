// Cex Spectral - il suono smontato in uno spettro e ricostruito (motore: dsp/spectral)
#pragma once
#include "../../dsp/spectral/SpectralEngine.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

class SpectralProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
	using Engine = cexspec::Engine; using View = Engine::View; using Tape = cexspec::Tape;
	SpectralProcessor();
	~SpectralProcessor() override { stopTimer(); }
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout&) const override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return false; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { const auto s = settings(); return s.freeze || s.scrub ? 60.0 : 3.0; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	View getView() const { const juce::SpinLock::ScopedLockType l(viewLock); return shared; }
	float peak(int which) const { return meter[(size_t) which].load(std::memory_order_relaxed); }      // 0 ingresso, 1 e 2 uscita
	float band(int which, int i) const { return engine.bands[(size_t) (which * Engine::kBands + i)].load(std::memory_order_relaxed); }      // which: 0 A, 1 B, 2 uscita
	juce::uint8 heat(int frame, int i) const { return engine.heat[(size_t) (frame * Tape::kBands + i)].load(std::memory_order_relaxed); }
	unsigned heatTurn() const { return engine.heatTurn.load(std::memory_order_relaxed); }
	double baseRate() const { return base.load(std::memory_order_relaxed); }
	double seconds() const { return Tape::kFrames * Tape::kHop / baseRate(); }
	bool momentary(const char* mode) const { return apvts.getRawParameterValue(mode)->load(std::memory_order_relaxed) > .5f; }
	cexspec::Settings settings() const;

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;

private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void timerCallback() override;
	struct Sound { std::vector<float> l, r; double rate = 0; };
	bool heldNow(cexspec::Spectra&) const; bool heldNow(Sound&) const;       // copie di quello che e' fermo, se c'e'
	void hand();                                                              // le copie passano al motore, nella sua misura
	Engine engine; std::array<std::atomic<float>*, 13> src {};
	juce::CriticalSection keep; cexspec::Spectra spectra; Sound sound;        // dal progetto, finche' Freeze e Scrub restano accesi
	juce::SpinLock handLock; cexspec::Spectra handed; std::unique_ptr<cexspec::Reel> handedReel; std::atomic<bool> fresh { false };
	mutable juce::SpinLock viewLock; View shared; std::atomic<double> base { 48000 }; bool ready = false; std::array<std::atomic<float>, 3> meter {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpectralProcessor)
};
