// Cex Conductor - cinque parti composte su accordi che si muovono. Una copia dirige, altre possono seguirla (motore: dsp/conductor)
#pragma once
#include "../../dsp/conductor/Player.h"
#include "../../dsp/conductor/Movers.h"
#include "../../dsp/conductor/Names.h"
#include "../common/Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

// Il collegamento fra le copie del plug-in nello stesso processo: chi dirige scrive, chi segue legge
struct Link
{
	struct Item { cexcd::Event e; bool sync = true; double bps = 2, when = 0; const void* from = nullptr; }; static constexpr int size = 1024;
	juce::SpinLock lock; std::array<Item, size> ring; juce::int64 written = 0; std::atomic<double> alive { -1e9 }; std::atomic<float> evolve { 0 }, chord { 0 }; std::atomic<bool> breath { false }, free { false }; std::atomic<double> bps { 2 };
	void put(const Item& i) { const juce::SpinLock::ScopedLockType l(lock); ring[(size_t) (written++ % size)] = i; }
	static Link& get(int link) { static std::array<Link, 4> b; return b[(size_t) juce::jlimit(0, 3, link)]; }
};

// La musica messa in fila: note, accordi, battute e silenzi, con le stesse regole di chi suona
struct Score
{
	struct Note { double on, off; int pitch, vel; }; struct Chord { double t; cexcd::ChordInfo c; }; struct Bar { double t; int number; }; struct Breath { double on, off; }; static constexpr double open = 1e12;
	std::array<std::vector<Note>, cexcd::kParts> notes; std::vector<Chord> chords; std::vector<Bar> bars; std::vector<Breath> breaths;
	void add(const cexcd::Event&, double bar); void note(int part, double on, double off, int pitch, int vel); void close(int part, double t); void forget(double before); void clear() { *this = {}; }
};

class ConductorProcessor : public juce::AudioProcessor
{
public:
	ConductorProcessor();
	void prepareToPlay(double, int) override;
	void releaseResources() override {}
	bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return true; }
	double getTailLengthSeconds() const override { return 0; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}
	void getStateInformation(juce::MemoryBlock&) override;
	void setStateInformation(const void*, int) override;

	int value(const juce::String& id) const { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); }
	cexcd::Settings settings() const;
	cexcd::MoverSettings moverSettings() const;
	bool follows() const { return value("role") >= 4; }
	bool found() const;      // chi segue: il direttore c'e'?

	// quello che la finestra mostra
	struct Shown { std::atomic<bool> run { false }, waits { false }; std::atomic<double> bpm { 120 }, bar { 4 }, lfo { 0 }, chance { 0 }, lfoPos { 0 }, chancePos { 0 }, envelope { 0 }; std::array<std::atomic<float>, cexcd::kSlots> slot {}; } shown;
	// com'e' adesso: il compositore, pronto a correre avanti con i comandi di ora, e le note gia' scritte
	struct Look { cexcd::Core core; cexcd::Voices voices; double ps = 1; void held(Score&) const; };
	Look now() const;
	template <typename F> void events(F&& f) { const auto r = fifo.read(fifo.getNumReady()); r.forEach([&](int i) { f(log[(size_t) i]); }); }      // quello che ha detto dall'ultima volta: un lettore solo

	// solo thread dei messaggi
	void press(int act);      // Composer::Act
	void newTake();
	struct Clip { std::array<juce::MidiMessageSequence, cexcd::kParts> part; double beats = 0; juce::String key; };
	Clip clip(int bars) const;      // le battute che vengono, dalla prossima, come suoneranno

	juce::AudioProcessorValueTreeState apvts; cex::SnapshotBank<16> snapshots; int editorWidth = 1200;
private:
	static juce::AudioProcessorValueTreeState::ParameterLayout layout();
	void halt(); void conduct(const cexpm::Clock&, int n); void follow(const cexpm::Clock&, int n); void say(const cexcd::Event&, bool tell); void keep(const cexcd::Event&);
	cexcd::Core core; Look shared; mutable juce::SpinLock share; cexcd::Voices voices; cexcd::Band band; cexcd::Movers movers; std::array<std::array<int, 128>, 16> owner {}; std::atomic<double> sr { 48000 }; juce::MidiBuffer out; double own = 0, last = 0, ps = 1, look = .05; bool wasSync = true; int role = -1, send = -1; juce::int64 read = 0; std::array<int, cexcd::kParts> chan {};
	std::array<std::atomic<int>, 16> pressed {}; std::atomic<int> pressIn { 0 }; int pressOut = 0; int chordIn = -1, early = 0;
	juce::AbstractFifo fifo { 1024 }; std::vector<cexcd::Event> log { 1024 }; std::array<std::atomic<float>*, 96> gp {};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConductorProcessor)
};
