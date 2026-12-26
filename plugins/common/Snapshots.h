// Snapshot dei parametri (otto, o quanti ne vuole il plug-in), salvati nello stato del plug-in. Solo thread dei messaggi.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <functional>

namespace cex {
template <int N> class SnapshotBank
{
public:
	static constexpr int count = N;
	// skip = parametri che non entrano negli snapshot (tasti a impulso, Freeze)
	SnapshotBank(juce::AudioProcessorValueTreeState& s, juce::StringArray skipIds) : apvts(s), skip(std::move(skipIds)) {}

	// quello che un plug-in aggiunge ai parametri: scrive e rilegge proprieta' sue
	std::function<void(juce::ValueTree&)> also; std::function<void(const juce::ValueTree&)> back;
	bool isFull(int i) const { return slot[(size_t) i].isValid(); }
	int current() const { return cur; }
	void store(int i)
	{
		juce::ValueTree t("SNAP");
		for (auto* p : apvts.processor.getParameters())
			if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p); r != nullptr && ! skip.contains(r->getParameterID()))
				t.setProperty(r->getParameterID(), r->convertFrom0to1(r->getValue()), nullptr);
		if (also) also(t);
		slot[(size_t) i] = t; cur = i;
	}
	void recall(int i)
	{
		const auto t = slot[(size_t) i];
		if (! t.isValid()) return;
		for (int k = 0; k < t.getNumProperties(); ++k) {
			const auto id = t.getPropertyName(k);
			if (auto* r = apvts.getParameter(id.toString())) {
				const float v = r->convertTo0to1((float) t[id]);
				if (std::abs(v - r->getValue()) < 1.0e-6f) continue;
				r->beginChangeGesture(); r->setValueNotifyingHost(v); r->endChangeGesture();
			}
		}
		if (back) back(t);
		cur = i;
	}
	void clear(int i) { slot[(size_t) i] = {}; if (cur == i) cur = -1; }

	juce::ValueTree toTree() const
	{
		juce::ValueTree t("SNAPSHOTS"); t.setProperty("current", cur, nullptr);
		for (int i = 0; i < count; ++i) if (isFull(i)) { auto c = slot[(size_t) i].createCopy(); c.setProperty("slot", i, nullptr); t.appendChild(c, nullptr); }
		return t;
	}
	void fromTree(const juce::ValueTree& t)
	{
		slot = {}; cur = t.getProperty("current", -1);
		for (const auto& c : t) { const int i = c.getProperty("slot", -1); if (i >= 0 && i < count) { auto q = c.createCopy(); q.removeProperty("slot", nullptr); slot[(size_t) i] = q; } }
	}
private:
	juce::AudioProcessorValueTreeState& apvts; juce::StringArray skip;
	std::array<juce::ValueTree, count> slot; int cur = -1;
};
using Snapshots = SnapshotBank<8>;
}
