// Comandi collegati ai parametri: gesti, rotella, doppio clic, menu della DAW. L'aspetto lo decide ogni plug-in.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Draw.h"

namespace cex {
class ParamControl : public juce::Component, public juce::SettableTooltipClient
{
public:
	ParamControl(juce::RangedAudioParameter& p) : param(p), attach(p, [this](float) { repaint(); }) {}
	float norm() const { return param.getValue(); }
	float value() const { return param.convertFrom0to1(param.getValue()); }
	juce::RangedAudioParameter& param;
protected:
	// il menu del parametro (automazione, MIDI) lo offre la DAW
	bool hostMenu(const juce::MouseEvent& e)
	{
		if (! e.mods.isPopupMenu()) return false;
		if (auto* ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
			if (auto* hc = ed->getHostContext())
				if (const auto m = hc->getContextMenuForParameter(&param)) { const auto p = ed->getLocalPoint(this, e.getPosition()); m->showNativeMenu(p); }
		return true;
	}
	void setNorm(float v) { attach.setValueAsPartOfGesture(param.convertFrom0to1(juce::jlimit(0.0f, 1.0f, v))); }
	juce::ParameterAttachment attach;
};

class KnobBase : public ParamControl
{
public:
	using ParamControl::ParamControl;
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (hostMenu(e)) return;
		dragging = true; lastY = e.position.y; pos = norm(); attach.beginGesture();
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (! dragging) return;
		pos = juce::jlimit(0.0f, 1.0f, pos + (lastY - e.position.y) / (e.mods.isShiftDown() ? 1400.0f : 180.0f)); lastY = e.position.y; setNorm(pos);
	}
	void mouseUp(const juce::MouseEvent&) override { if (dragging) { dragging = false; attach.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent&) override { attach.setValueAsCompleteGesture(param.convertFrom0to1(param.getDefaultValue())); }
	void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
	{
		if (dragging) return;
		const float d = (w.isReversed ? -w.deltaY : w.deltaY); if (d == 0.0f) return;
		const int n = param.getNumSteps(); const bool stepped = n > 1 && n < 100;
		const float v = norm() + (stepped ? (d > 0 ? 1.0f : -1.0f) / (float) (n - 1) : d * (e.mods.isShiftDown() ? 0.01f : 0.08f));
		attach.setValueAsCompleteGesture(param.convertFrom0to1(juce::jlimit(0.0f, 1.0f, v)));
	}
private:
	bool dragging = false; float lastY = 0, pos = 0;
};

// Tasto: acceso quando il parametro vale `on`. toggle = si spegne ripremendolo; altrimenti e' una scelta o un impulso
class KeyBase : public ParamControl
{
public:
	KeyBase(juce::RangedAudioParameter& p, float onValue, bool toggles) : ParamControl(p), on(onValue), toggle(toggles) {}
	bool lit() const { return std::abs(value() - on) < 0.5f; }
	void mouseDown(const juce::MouseEvent& e) override { if (! hostMenu(e)) attach.setValueAsCompleteGesture(toggle && lit() ? 0.0f : on); }
private:
	float on; bool toggle;
};
}
