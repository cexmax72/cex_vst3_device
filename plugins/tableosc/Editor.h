// Table Map: il pannello di Cex TableOsc
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class TableOscEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit TableOscEditor(TableOscProcessor&);
	~TableOscEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
	void fileDragEnter(const juce::StringArray&, int, int) override;
	void fileDragExit(const juce::StringArray&) override;
	void filesDropped(const juce::StringArray&, int, int) override;
private:
	struct Plate; struct Rows; struct TableView; struct ModEditor; struct Matrix; struct Dial; struct Key; struct Push; struct Chip; struct Strip; struct Ghost;
	void timerCallback() override; void rebuild(); void choose(); void open(const juce::File&); int destAt(juce::Point<float>) const; void link(int src, int dst); juce::String paramOf(int slot) const; void syncValue(); void addFrame(int);
	static bool sequencer(const cexmod::ModSet&); static bool auxIsLevel(const cexmod::ModSet&, int); static juce::String segLabel(const cexmod::ModSet&, int, bool); static juce::String segText(const cexmod::ModSet&, int, bool);
	juce::RangedAudioParameter& param(const juce::String& id) const { return *proc.apvts.getParameter(id); }
	int choice(const juce::String& id) const { return juce::roundToInt(proc.apvts.getRawParameterValue(id)->load()); }
	juce::String modId(const char* s) const { return (tab == 3 ? "b_" : "a_") + juce::String(s); }

	TableOscProcessor& proc; juce::Component content;
	int tab = 2, frame = 0; bool edit = false; double flash = 0; juce::String signature, valueKey;          // tab: Env, LFO, Mod A, Mod B; frame: il fotogramma scelto in Keyframe
	juce::AudioParameterInt segment { "#seg", "Segment", 1, 6, 1 }, channel { "#ch", "Channel", 1, 4, 1 }, rhythm { "#rhy", "Rhythm", 1, 4, 1 }; juce::AudioParameterFloat value { "#val", "Value", 0, 1, .5f };      // scelte del pannello, non della DAW
	std::unique_ptr<Plate> plate; std::unique_ptr<TableView> table; std::unique_ptr<ModEditor> editor; std::unique_ptr<Matrix> matrix; std::unique_ptr<cex::panel::Snaps> snaps; std::unique_ptr<Ghost> ghost; std::unique_ptr<Strip> strip;
	juce::OwnedArray<Dial> dials; juce::OwnedArray<Key> keys; juce::OwnedArray<Push> pushes; juce::OwnedArray<juce::Component> parts, fixed; std::array<std::unique_ptr<Dial>, 5> slots; Push* editKey = nullptr; Key* syncKey = nullptr;
	std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TableOscEditor)
};
