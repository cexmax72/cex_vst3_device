// Il processore degli instrument: note, tempo della DAW, collegamenti, punti di Keyframe, snapshot e stato.
// Host e' la parte che serve al pannello; Instrument la lega al motore di uno strumento.
#pragma once
#include "../../dsp/mod/Voices.h"
#include "ModParams.h"
#include "Snapshots.h"
#include <juce_audio_utils/juce_audio_utils.h>

namespace cex::inst {
using KeySet = std::array<cexmod::Keys, cexmod::kMods>;
class Host : public juce::AudioProcessor
{
public:
	Host(const char* tag, juce::AudioProcessorValueTreeState::ParameterLayout l, juce::StringArray skip = {})
		: AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, tag, std::move(l)), snapshots(apvts, std::move(skip)), mods(apvts) { for (int m = 0; m < cexmod::kMods; ++m) keys[(size_t) m] = modp::firstKeys(m); }
	bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
	void releaseResources() override {}
	bool hasEditor() const override { return true; }
	const juce::String getName() const override { return JucePlugin_Name; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return apvts.getRawParameterValue("release")->load() * .001 + .05; }
	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}

	void getStateInformation(juce::MemoryBlock& d) override
	{
		juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr); t.appendChild(modp::toTree(keyframes()), nullptr); saveMore(t); if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
	}
	void setStateInformation(const void* data, int bytes) override
	{
		const auto x = getXmlFromBinary(data, bytes); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
		if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy()); loadMore(t);
		auto k = keyframes(); modp::fromTree(t.getChildWithName("KEYFRAMES"), k); { const juce::SpinLock::ScopedLockType l(keyLock); keys = k; } keysNew = true; snapshots.fromTree(t.getChildWithName("SNAPSHOTS")); editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
	}

	// per il pannello
	virtual cexmod::Watch watch() const = 0;
	virtual const cexmod::Scope& scope() const = 0;
	cexmod::Settings modSettings() const { cexmod::Settings s; mods.read(s); return s; }
	float peak(int c) const { return meter[(size_t) c].load(std::memory_order_relaxed); }
	KeySet keyframes() const { const juce::SpinLock::ScopedLockType l(keyLock); return keys; }
	void setKeyframes(const KeySet& k) { { const juce::SpinLock::ScopedLockType l(keyLock); keys = k; } keysNew.store(true, std::memory_order_release); changed(); }
	void changed() { updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }      // qualcosa da salvare che non e' un parametro

	juce::AudioProcessorValueTreeState apvts;
	cex::Snapshots snapshots;
	int editorWidth = 1200;
protected:
	virtual void saveMore(juce::ValueTree&) {}
	virtual void loadMore(const juce::ValueTree&) {}
	modp::Reader mods; mutable juce::SpinLock keyLock, viewLock; KeySet keys; std::atomic<bool> keysNew { true }; std::array<std::atomic<float>, 2> meter {};
};

template <class Synth>
class Instrument : public Host
{
public:
	using View = typename Synth::View; using Settings = typename Synth::Settings; using Host::Host;
	View getView() const { const juce::SpinLock::ScopedLockType l(viewLock); return shared; }
	cexmod::Watch watch() const override { const juce::SpinLock::ScopedLockType l(viewLock); return shared; }
	const cexmod::Scope& scope() const override { return synth->scope; }
	virtual Settings settings() const = 0;
	void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override
	{
		juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); before(); if (n == 0 || buf.getNumChannels() < 2) { midi.clear(); return; } take();
		if (keysNew.load(std::memory_order_acquire)) if (const juce::SpinLock::ScopedTryLockType l(keyLock); l.isLocked()) { synth->keys() = keys; keysNew = false; }
		now = settings(); cexmod::Clock c; const double sr = getSampleRate(); c.beat = beat;
		if (auto* h = getPlayHead()) if (const auto i = h->getPosition()) {
			c.bps = juce::jlimit(5.0, 999.0, i->getBpm().orFallback(120.0)) / 60; if (const auto t = i->getTimeSignature()) c.perBar = juce::jmax(.25, 4.0 * t->numerator / juce::jmax(1, t->denominator));
			c.playing = i->getIsPlaying(); if (c.playing) if (const auto q = i->getPpqPosition()) { c.beat = *q; if (const auto b = i->getPpqPositionOfLastBarStart()) { c.bar = *b; barred = true; } }
		}
		if (! barred) c.bar = std::floor(c.beat / c.perBar) * c.perBar; barred = false;
		auto* l = buf.getWritePointer(0); auto* r = buf.getWritePointer(1); int at = 0; const auto until = [&](int to) { if (to <= at) return; synth->process(l + at, r + at, to - at, now, c); c.beat += c.bps / sr * (to - at); if (c.beat >= c.bar + c.perBar) c.bar += c.perBar; at = to; };
		for (const auto m : midi) {
			until(juce::jlimit(0, n, m.samplePosition)); const auto e = m.getMessage(); synth->setChannel(e.getChannel());
			if (e.isNoteOn()) synth->note(e.getNoteNumber(), e.getFloatVelocity(), now, c); else if (e.isNoteOff()) synth->note(e.getNoteNumber(), 0, now, c); else if (e.isPitchWheel()) synth->setBend(juce::jlimit(-1.0, 1.0, (e.getPitchWheelValue() - 8192) / 8191.0)); else if (e.isControllerOfType(1)) synth->setWheel(e.getControllerValue() / 127.0); else if (e.isSustainPedalOn()) synth->pedal(true); else if (e.isSustainPedalOff()) synth->pedal(false); else if (e.isAllNotesOff()) synth->allOff(false); else if (e.isAllSoundOff()) synth->allOff(true);
		}
		until(n); midi.clear(); beat = c.beat; for (int ch = 2; ch < buf.getNumChannels(); ++ch) buf.clear(ch, 0, n); after();
		const float pk[] { (float) synth->peakL, (float) synth->peakR }; synth->peakL = synth->peakR = 0; const float fall = std::exp(-(float) n / (float) (.3 * sr)); for (size_t i = 0; i < 2; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall));
		if (const juce::SpinLock::ScopedTryLockType v(viewLock); v.isLocked()) shared = synth->view;
	}
protected:
	virtual void before() {}      // a ogni blocco, anche vuoto
	virtual void take() {}        // il motore prende le novita' preparate altrove
	virtual void after() {}
	void restart() { keysNew = true; beat = 0; for (auto& m : meter) m = 0.0f; }      // da prepareToPlay
	std::unique_ptr<Synth> synth = std::make_unique<Synth>(); Settings now;
private:
	double beat = 0; bool barred = false; View shared;
};
}
