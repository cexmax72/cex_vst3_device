// Stage Scope: il pannello di Cex Shatter
#pragma once
#include "Processor.h"
#include "../common/Panel.h"

class ShatterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
	static constexpr int W = 1200, H = 720;
	explicit ShatterEditor(ShatterProcessor&);
	~ShatterEditor() override;
	void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff303337)); }
	void resized() override;
private:
	struct Plate; struct Screen; struct FxDial; struct Weight; struct Button; struct EffectKey; struct Punch; struct SceneKey; struct Selector; struct Number; struct Levels;
	void timerCallback() override;
	void say(const juce::String&);
	void select(int lane);
	void arrange();

	ShatterProcessor& proc;
	juce::Component content;
	std::unique_ptr<Plate> plate; std::unique_ptr<Screen> screen; std::unique_ptr<Levels> levels; std::unique_ptr<Number> steps;
	juce::OwnedArray<FxDial> values; juce::OwnedArray<Weight> weights; juce::OwnedArray<cex::panel::Dial> dials; juce::OwnedArray<cex::panel::Key> keys; juce::OwnedArray<EffectKey> effects; juce::OwnedArray<Punch> punches; juce::OwnedArray<SceneKey> scenes; juce::OwnedArray<Button> buttons; juce::OwnedArray<Selector> selectors;
	int laidOut = -1;
	juce::TooltipWindow tips { this, 700 };
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShatterEditor)
};
