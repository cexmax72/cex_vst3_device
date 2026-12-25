// Relief: il pannello di Cex Terrain
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class TerrainEditor : public cex::inst::Panel, public juce::FileDragAndDropTarget
{
public:
	explicit TerrainEditor(TerrainProcessor&);
	~TerrainEditor() override;
	bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
	void fileDragEnter(const juce::StringArray&, int, int) override;
	void fileDragExit(const juce::StringArray&) override;
	void filesDropped(const juce::StringArray&, int, int) override;
private:
	struct Plate; struct Relief; struct Note;
	void advance(bool) override; bool onPage(const juce::String&) const override; juce::String label(const juce::String&) const override;
	void choose(int slot); void open(const juce::File&, int slot); void scatter();      // slot: quale delle due superfici diventa User
	TerrainProcessor& terrain; std::unique_ptr<Plate> face; std::unique_ptr<Relief> relief; std::unique_ptr<juce::FileChooser> chooser; juce::OwnedArray<Note> notes;
	int orbitPage = 0, soundPage = 0; std::vector<juce::Component*> placeKeys, terrainKeys, filterKeys;      // Shape o Place; Terrain o Filter
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TerrainEditor)
};
