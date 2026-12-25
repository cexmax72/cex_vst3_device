// Il pannello comune agli instrument: griglia delle modulazioni, editor dei modulatori, inviluppo, voci, snapshot.
// Ogni strumento aggiunge la sua targa, lo schermo di sinistra e i suoi comandi, poi chiama assemble().
#pragma once
#include "Instrument.h"
#include "Panel.h"

namespace cex::inst {
// una colonna della griglia: scritta, manopola che si muove, quanta parte della corsa vale il 100%, e l'altra manopola che a volte prende il suo posto
struct Dest { const char* label; const char* param; double scale = 1; bool semitones = false; const char* also = ""; };
juce::Colour tint(int source); juce::Colour voiceTint(int voice); juce::String noteName(int note);
void setTo(juce::RangedAudioParameter&, float);
juce::Range<double> reach(const cexmod::Link&, const cexmod::Settings&);      // di quanto un collegamento puo' spostare il comando, in giu' e in su

class Panel : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	~Panel() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
protected:
	Panel(Host&, std::vector<Dest>, const char* back);                       // back: la scritta per uscire dall'editor
	static void plate(juce::Graphics&, const juce::String& name, const juce::String& sub, bool common = true);      // fondo, cornice dello schermo, MODULATION e, se common, le altre due sezioni comuni
	void assemble(juce::Component& plate, juce::Component& screen, bool common = true, juce::Point<float> snaps = { 920, 20 }, float pitch = 30.5f, float width = 28);           // per primo: i pezzi comuni
	void finish();                                                            // per ultimo: finestra e orologio
	void put(juce::Component&, float x, float y, float w, float h);
	void dial(const char* id, float x, int y, float radius = 17, float window = 58); void row(const char* id, std::initializer_list<const char*> names, float x, float y, float step, float w, float h, float px);
	juce::Component& push(const juce::String& label, float x, float y, float w, float h, std::function<void()>, std::function<bool()> lit = nullptr, float px = 12.5f);
	virtual void advance(bool visible) = 0;                                   // 40 volte al secondo
	virtual bool acts(const juce::String& /*id*/) const { return true; }      // le manopole che adesso non agiscono sono sbiadite
	virtual bool onPage(const juce::String& /*id*/) const { return true; }    // le manopole di una pagina non scelta sono nascoste
	virtual juce::String shown(const juce::String&) const { return {}; }      // un valore scritto in un altro modo
	virtual juce::String label(const juce::String& /*id*/) const { return {}; }      // vuota: il nome del parametro
	juce::RangedAudioParameter& param(const juce::String& id) const { return *proc.apvts.getParameter(id); }
	int choice(const juce::String& id) const { return juce::roundToInt(proc.apvts.getRawParameterValue(id)->load()); }
	Host& proc; juce::Component content;
private:
	struct ModEditor; struct Matrix; struct Dial; struct Key; struct Push; struct Chip; struct Strip; struct Ghost;
	void timerCallback() override; void rebuild(); int destAt(juce::Point<float>) const; void link(int src, int dst); juce::String paramOf(int slot) const; void syncValue(); void addFrame(int);
	static bool sequencer(const cexmod::ModSet&); static bool auxIsLevel(const cexmod::ModSet&, int); static juce::String segLabel(const cexmod::ModSet&, int, bool); static juce::String segText(const cexmod::ModSet&, int, bool);
	juce::String modId(const char* s) const { return (tab == 3 ? "b_" : "a_") + juce::String(s); }
	const std::vector<Dest> dests; const juce::String back; juce::Component* screen = nullptr;
	int tab = 2, frame = 0; bool edit = false; double flash = 0; juce::String signature, valueKey;          // tab: Env, LFO, Mod A, Mod B; frame: il fotogramma scelto in Keyframe
	juce::AudioParameterInt segment { "#seg", "Segment", 1, 6, 1 }, channel { "#ch", "Channel", 1, 4, 1 }, rhythm { "#rhy", "Rhythm", 1, 4, 1 }; juce::AudioParameterFloat value { "#val", "Value", 0, 1, .5f };      // scelte del pannello, non della DAW
	std::unique_ptr<ModEditor> editor; std::unique_ptr<Matrix> matrix; std::unique_ptr<cex::panel::Snaps> snaps; std::unique_ptr<Ghost> ghost; std::unique_ptr<Strip> strip;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys; juce::OwnedArray<Push> pushes; juce::OwnedArray<juce::Component> parts, fixed; std::array<std::unique_ptr<Dial>, 5> slots; Push* editKey = nullptr; Key* syncKey = nullptr;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Panel)
};
}
