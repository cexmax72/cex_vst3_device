// Cex AmenBreak - l'Amen break, tagliato e rimontato: otto pattern, sedici variazioni, cinque suoni (motore: dsp/amenbreak)
#pragma once
#include "../../dsp/amenbreak/Engine.h"
#include <juce_audio_utils/juce_audio_utils.h>

class AmenBreakProcessor : public juce::AudioProcessor
{
public:
	enum SoundParam { Tune, Decay, Level, Mute, kSoundParams };
	static constexpr const char* kSoundIds[kSoundParams] { "tune", "decay", "level", "mute" };
	static juce::String soundId(int t, int p) { return "s" + juce::String(t + 1) + kSoundIds[p]; }
	static constexpr int kNote = 36, kKits = 5, kUser = 4;     // Kick = 36 (C1), oppure 36-51 = i sedici quarti del break
	static constexpr const char* kKitNames[kKits] { "Internal", "Funk '69", "Jungle '94", "Modern DnB", "User" };

	AmenBreakProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return 4; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	// dati che la finestra scrive e il suono legge
	cexam::Bank bank; std::atomic<int> seed { 1 };
	// quello che la finestra mostra
	struct Shown { std::atomic<bool> on { false }; std::atomic<double> pos { 0 }, bpm { 120 }; std::atomic<int> bar { 0 }, variation { 0 }, pattern { 0 }; std::atomic<float> peak { 0 }; std::array<std::atomic<int>, cexam::kSounds> count {}; std::array<std::atomic<float>, cexam::kSounds> heard {}; } shown;
	int value(const juce::String& id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	int pattern() const { return value("pattern"); }
	cexam::Settings settings() const;
	std::array<cexam::Cooked, cexam::kSteps> heard() const;          // le quattro battute che si sentono adesso
	void hear(int t) { heardKeys.fetch_or(1u << t); }

	// solo thread dei messaggi
	bool setKit(int);                                                 // false = campioni non trovati, suoni interni al loro posto
	int kit() const { return kitNow; }
	juce::String loadSound(int t, const juce::File&);
	void dropSound(int t);                                            // toglie il WAV caricato
	const cexam::Sound& sound(int t) const { return *sounds[(size_t) t]; }
	const juce::String& soundName(int t) const { return names[(size_t) t]; }
	int soundVersion() const { return version; }
	int save();                                                       // quello che si sente nel primo pattern vuoto; -1 = nessuno
	juce::MidiMessageSequence clip(double& beats) const;              // le quattro battute che si sentono, a 960 ppq

	juce::AudioProcessorValueTreeState apvts;
	int editorWidth = 1200, selected = 1;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void use(int t, std::unique_ptr<cexam::Sound>, const juce::String& name);
	cexam::Engine engine; std::atomic<double> sr { 48000 };
	std::array<std::array<std::atomic<float>*, kSoundParams>, cexam::kSounds> sp {}; std::array<std::atomic<float>*, 24> gp {};
	// i suoni: la finestra pubblica un puntatore, il suono lo prende a inizio blocco; il vecchio si butta solo quando non serve piu'
	std::array<std::unique_ptr<cexam::Sound>, cexam::kSounds> sounds; std::array<juce::String, cexam::kSounds> names; std::array<std::atomic<const cexam::Sound*>, cexam::kSounds> live {};
	struct Own { std::unique_ptr<cexam::Sound> sound; juce::String name; }; std::array<Own, cexam::kSounds> own; int kitNow = 0, base = 0;       // own = i WAV caricati; base = il kit che sta sotto a User
	std::vector<std::pair<int, std::unique_ptr<cexam::Sound>>> old; std::atomic<int> published { 0 }, taken { 0 }; int version = 0; juce::CriticalSection soundLock;
	std::atomic<unsigned> heardKeys { 0 }; double lastBeat = 0;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AmenBreakProcessor)
};
