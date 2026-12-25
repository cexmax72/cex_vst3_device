// Polygon Scope: il pannello di Cex Gendy
#pragma once
#include "Processor.h"
#include "../common/ModPanel.h"

class GendyEditor : public cex::inst::Panel
{
public:
	explicit GendyEditor(GendyProcessor&);
	~GendyEditor() override;
private:
	struct Plate; struct Scope;
	void advance(bool) override;
	GendyProcessor& gendy; std::unique_ptr<Plate> face; std::unique_ptr<Scope> scope;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GendyEditor)
};
