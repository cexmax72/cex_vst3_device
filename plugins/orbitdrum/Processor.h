// Cex OrbitDrum - drum machine a otto anelli, ognuno con la sua lunghezza e la sua velocita' (motore: dsp/orbitdrum)
#pragma once
#include "../../dsp/orbitdrum/Engine.h"
#include <juce_audio_utils/juce_audio_utils.h>

class OrbitDrumProcessor : public juce::AudioProcessor
{
public:
	enum TrackParam { Tune, Start, Decay, Cutoff, Reso, Drive, Pan, Level, Send, Mute, kTrackParams };
	static constexpr const char* kTrackIds[kTrackParams] { "tune", "start", "decay", "cutoff", "reso", "drive", "pan", "level", "send", "mute" };
	static juce::String trackId(int t, int p) { return "t" + juce::String(t + 1) + kTrackIds[p]; }
	static constexpr int kNote = 36;                         // Kick = 36, poi una nota per traccia
	static constexpr const char* kFxTimes[10] { "1/32", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2" };

	OrbitDrumProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout&) const override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return 12; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	// dati che la finestra scrive e il suono legge
	cexod::Bank bank;
	struct Mods                                              // sorgenti e uscita di una traccia
	{
		std::array<std::atomic<int>, 2> rate { 5, 7 }, shape { 0, 0 }; std::atomic<int> pair { 0 };
		std::array<std::array<std::atomic<float>, cexod::kTargets>, cexod::kSources> amount {};
	};
	std::array<Mods, cexod::kTracks> mods;

	// quello che la finestra mostra
	struct Shown { std::atomic<int> step { -1 }, offset { 0 }, count { 0 }; std::atomic<float> frac { 0 }, level { 0 }, heard { -1 }; std::array<std::atomic<float>, cexod::kSources> source {}; };
	std::array<Shown, cexod::kTracks> shown;
	std::atomic<double> beatNow { 0 }, barLen { 4 }; std::atomic<bool> running { false }; std::atomic<int> patternNow { 0 }; std::atomic<float> fxPeak { 0 };
	int value(const char* id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	int pattern() const { return value("pattern") - 1; }
	bool fill() const { return value("fill") > 0; }
	cexod::Settings settings() const;
	void hear(int t) { heardKeys.fetch_or(1u << t); }

	// solo thread dei messaggi
	juce::String loadSound(int t, const juce::File&);
	void resetSound(int t);
	const cexod::Sound& sound(int t) const { return *sounds[(size_t) t]; }
	const juce::String& soundName(int t) const { return names[(size_t) t]; }
	int soundVersion() const { return version; }
	void demo();
	double meet(int p, bool fill, int maxBars, bool conditions) const;          // battute dopo cui tutti gli anelli ripartono insieme; -1 = piu' di maxBars
	juce::MidiMessageSequence clip(double& beats) const;                          // il pattern scelto come clip MIDI, a 960 ppq

	juce::AudioProcessorValueTreeState apvts;
	int editorWidth = 1200, track = 0;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void use(int t, std::unique_ptr<cexod::Sound>, const juce::String& name);
	void record(int t, float vel, double beat, const cexod::Settings&);
	void writePending(const cexod::Settings&, bool all);
	cexod::Engine engine; std::atomic<double> sr { 48000 };
	std::array<std::array<std::atomic<float>*, kTrackParams>, cexod::kTracks> tp {}; std::array<std::atomic<float>*, 17> gp {};
	// i suoni: la finestra pubblica un puntatore, il suono lo prende a inizio blocco; il vecchio si butta solo quando non serve piu'
	std::array<std::unique_ptr<cexod::Sound>, cexod::kTracks> sounds; std::array<juce::String, cexod::kTracks> names; std::array<std::atomic<const cexod::Sound*>, cexod::kTracks> live {};
	std::vector<std::pair<int, std::unique_ptr<cexod::Sound>>> old; std::atomic<int> published { 0 }, taken { 0 }; int version = 0; juce::CriticalSection soundLock;
	std::atomic<unsigned> heardKeys { 0 };
	struct Pending { int track = -1, step = 0; double beat = 0; float vel = 0; }; std::array<Pending, 32> pending; double lastBeat = 0;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrbitDrumProcessor)
};
