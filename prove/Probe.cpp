// Fase 0 - plug-in di prova. ProbeFx: audio, sidechain, uscite in piu', WAV trascinati dentro.
// ProbeMidi: note in uscita a tempo, clip MIDI trascinata fuori, Launchpad.
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>

namespace {
constexpr int kKnobs = 8;
}

class Probe : public juce::AudioProcessor
{
public:
    Probe() : AudioProcessor(buses())
    {
        for (int i = 0; i < kKnobs; ++i) {
            auto n = i == 0 ? juce::String("Level") : i == 1 ? juce::String("Gate") : "Knob " + juce::String(i + 1);
            addParameter(knob[(size_t) i] = new juce::AudioParameterFloat({ "k" + juce::String(i + 1), 1 }, n, 0.0f, 1.0f, 0.5f));
        }
    }
    const juce::String getName() const override { return JucePlugin_Name; }
    void prepareToPlay(double sr, int) override { rate = sr; lastStep = -1; offAt = -1.0; held = -1; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override
    {
        if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
        for (auto& b : l.inputBuses)  if (! b.isDisabled() && b != juce::AudioChannelSet::stereo()) return false;
        for (auto& b : l.outputBuses) if (! b.isDisabled() && b != juce::AudioChannelSet::stereo()) return false;
        return true;
    }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        double ppq = 0, bpm = 120; bool play = false, loop = false;
        if (auto* ph = getPlayHead())
            if (auto p = ph->getPosition()) {
                play = p->getIsPlaying(); loop = p->getIsLooping();
                bpm = p->getBpm().orFallback(120.0); ppq = p->getPpqPosition().orFallback(0.0);
            }
        uPlay = play; uLoop = loop; uBpm = bpm; uPpq = ppq;
        for (const auto m : midi) if (m.getMessage().isNoteOn()) { ++uNotesIn; uLastIn = m.getMessage().getNoteNumber(); }
#if PROBE_MIDI
        buf.clear();
        juce::MidiBuffer out;
        static const int seq[8] { 48, 55, 60, 63, 67, 70, 72, 75 };
        const double per = bpm / 60.0 / rate;                          // quarters per sample
        const double gate = 0.05 + 0.18 * knob[1]->get();
        if (play)
            for (int i = 0; i < n; ++i) {
                const double q = ppq + i * per;
                if (held >= 0 && (q >= offAt || q < offAt - 1.0)) { out.addEvent(juce::MidiMessage::noteOff(1, held), i); held = -1; }
                const auto step = (juce::int64) std::floor(q * 4.0 + 1e-6);
                if (step != lastStep) {
                    lastStep = step;
                    if (held >= 0) out.addEvent(juce::MidiMessage::noteOff(1, held), i);
                    held = seq[(size_t) (((step % 8) + 8) % 8)];
                    out.addEvent(juce::MidiMessage::noteOn(1, held, (juce::uint8) (40 + 87 * knob[0]->get())), i);
                    offAt = q + gate; ++uNotesOut;
                }
            }
        else {
            if (held >= 0) { out.addEvent(juce::MidiMessage::noteOff(1, held), 0); held = -1; }
            lastStep = -1;
        }
        midi.swapWith(out);
#else
        midi.clear();
        auto main = getBusBuffer(buf, false, 0);
        float sc = 0;
        if (auto* b = getBus(true, 1); b != nullptr && b->isEnabled()) { auto s = getBusBuffer(buf, true, 1); sc = s.getMagnitude(0, n); uScOn = true; } else uScOn = false;
        uSc = sc;
        uAuxOn = getBus(false, 1) != nullptr && getBus(false, 1)->isEnabled();
        main.applyGain(knob[0]->get() * 2.0f);
        if (uAuxOn) { auto a = getBusBuffer(buf, false, 1); for (int c = 0; c < a.getNumChannels(); ++c) a.copyFrom(c, 0, main, c, 0, n); }
#endif
    }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return PROBE_MIDI != 0; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override
    {
        juce::MemoryOutputStream o(d, false);
        o.writeInt(1); for (auto* k : knob) o.writeFloat(k->get());
        o.writeString(dropped);
    }
    void setStateInformation(const void* d, int size) override
    {
        juce::MemoryInputStream i(d, (size_t) size, false);
        if (i.readInt() != 1) return;
        for (auto* k : knob) *k = i.readFloat();
        dropped = i.readString();
    }

    std::array<juce::AudioParameterFloat*, kKnobs> knob {};
    juce::String dropped;                                               // message thread only
    std::atomic<bool> uPlay { false }, uLoop { false }, uScOn { false }, uAuxOn { false };
    std::atomic<double> uBpm { 0 }, uPpq { 0 };
    std::atomic<float> uSc { 0 };
    std::atomic<int> uNotesIn { 0 }, uNotesOut { 0 }, uLastIn { -1 };
private:
    static BusesProperties buses()
    {
        auto st = juce::AudioChannelSet::stereo();
#if PROBE_MIDI
        return BusesProperties().withOutput("Output", st, true);
#else
        return BusesProperties().withInput("Input", st, true).withInput("Sidechain", st, false)
            .withOutput("Output", st, true).withOutput("Aux", st, false);
#endif
    }
    double rate = 48000, offAt = -1; juce::int64 lastStep = -1; int held = -1;
};

class ProbeEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget,
                    public juce::DragAndDropContainer, private juce::Timer, private juce::MidiInputCallback
{
public:
    explicit ProbeEditor(Probe& p) : AudioProcessorEditor(p), pr(p)
    {
        for (int i = 0; i < kKnobs; ++i) {
            auto& s = sl[(size_t) i];
            s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16);
            addAndMakeVisible(s);
            at[(size_t) i] = std::make_unique<juce::SliderParameterAttachment>(*pr.knob[(size_t) i], s);
        }
        addAndMakeVisible(lp); lp.setButtonText("Launchpad"); lp.setClickingTogglesState(true);
        lp.onClick = [this] { lp.getToggleState() ? openLaunchpad() : closeLaunchpad(); };
        setSize(560, 400); startTimerHz(15);
    }
    ~ProbeEditor() override { closeLaunchpad(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff14665f));
        g.setColour(juce::Colour(0xfffdf3d8)); g.setFont(juce::FontOptions(20.0f));
        g.drawText(pr.getName() + "  " + (pr.wrapperType == juce::AudioProcessor::wrapperType_VST3 ? "VST3" : "CLAP")
                   + "  in  " + juce::PluginHostType().getHostDescription(), 16, 10, 530, 26, juce::Justification::left);
        g.setFont(juce::FontOptions(14.0f));
        int y = 44; auto line = [&](const juce::String& s) { g.drawText(s, 16, y, 530, 18, juce::Justification::left); y += 20; };
        line("Transport: " + juce::String(pr.uPlay ? "playing" : "stopped") + "   " + juce::String(pr.uBpm.load(), 1) + " BPM   beat "
             + juce::String(pr.uPpq.load(), 2) + (pr.uLoop ? "   loop on" : ""));
#if PROBE_MIDI
        line("Notes in: " + juce::String(pr.uNotesIn.load()) + "   notes sent: " + juce::String(pr.uNotesOut.load()));
        line("Launchpad: " + lpState);
        g.setColour(juce::Colour(0xffe2581a)); g.fillRoundedRectangle(dragBox.toFloat(), 6);
        g.setColour(juce::Colours::white); g.drawText("Drag this MIDI clip to a track", dragBox, juce::Justification::centred);
#else
        line("Notes in: " + juce::String(pr.uNotesIn.load()));
        line("Sidechain: " + juce::String(pr.uScOn ? "on, level " + juce::String(pr.uSc.load(), 3) : "off") + "   Aux output: " + (pr.uAuxOn ? "on" : "off"));
        g.setColour(juce::Colour(over ? 0xffe2581a : 0xff0c4641)); g.fillRoundedRectangle(dragBox.toFloat(), 6);
        g.setColour(juce::Colours::white);
        g.drawText(pr.dropped.isEmpty() ? juce::String("Drop a WAV here") : pr.dropped, dragBox.reduced(8), juce::Justification::centred);
#endif
    }
    void resized() override
    {
        for (int i = 0; i < kKnobs; ++i) sl[(size_t) i].setBounds(12 + i * 67, 190, 64, 84);
        dragBox = { 16, 300, 380, 60 }; lp.setBounds(410, 300, 134, 60); lp.setVisible(PROBE_MIDI != 0);
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
#if PROBE_MIDI
        if (dragging || ! dragBox.contains(e.getMouseDownPosition())) return;
        dragging = true;
        auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("cex_probe_clip.mid");
        juce::MidiMessageSequence s;
        for (int i = 0; i < 16; ++i) { s.addEvent(juce::MidiMessage::noteOn(1, 48 + (i * 7) % 24, (juce::uint8) 100), i * 240.0); s.addEvent(juce::MidiMessage::noteOff(1, 48 + (i * 7) % 24), i * 240.0 + 200.0); }
        juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s);
        f.deleteFile();
        { juce::FileOutputStream o(f); if (o.openedOk()) m.writeTo(o); }
        performExternalDragDropOfFiles({ f.getFullPathName() }, false, this, [this] { dragging = false; });
#else
        juce::ignoreUnused(e);
#endif
    }
    bool isInterestedInFileDrag(const juce::StringArray& f) override { return ! PROBE_MIDI && f.size() == 1 && f[0].endsWithIgnoreCase(".wav"); }
    void fileDragEnter(const juce::StringArray&, int, int) override { over = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { over = false; repaint(); }
    void filesDropped(const juce::StringArray& f, int, int) override
    {
        over = false;
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(juce::File(f[0])));
        pr.dropped = juce::File(f[0]).getFileName() + (r ? "  " + juce::String((double) r->lengthInSamples / r->sampleRate, 2) + " s" : "  (not readable)");
        repaint();
    }
private:
    void timerCallback() override { repaint(); }
    static bool isLp(const juce::String& n) { return n.containsIgnoreCase("LPMiniMK3") && ! n.containsIgnoreCase("DAW"); }
    void openLaunchpad()
    {
        juce::String seen;
        for (auto& d : juce::MidiOutput::getAvailableDevices()) { seen << d.name << "; "; if (! lpOut && isLp(d.name)) lpOut = juce::MidiOutput::openDevice(d.identifier); }
        for (auto& d : juce::MidiInput::getAvailableDevices())  if (! lpIn && isLp(d.name)) lpIn = juce::MidiInput::openDevice(d.identifier, this);
        if (! lpOut || ! lpIn) { lpState = "cannot open the port (" + (seen.isEmpty() ? juce::String("no MIDI devices") : seen) + ")"; lpOut.reset(); lpIn.reset(); lp.setToggleState(false, juce::dontSendNotification); return; }
        lpIn->start(); mode(1);
        for (int r = 1; r <= 8; ++r) for (int c = 1; c <= 8; ++c) lpOut->sendMessageNow(juce::MidiMessage::noteOn(1, r * 10 + c, (juce::uint8) (r == c ? 9 : 29)));
        lpState = "open: press a pad";
    }
    void mode(int on) { const juce::uint8 d[] { 0x00, 0x20, 0x29, 0x02, 0x0D, 0x0E, (juce::uint8) on }; lpOut->sendMessageNow(juce::MidiMessage::createSysExMessage(d, 7)); }
    void closeLaunchpad() { if (lpIn) lpIn->stop(); if (lpOut) mode(0); lpIn.reset(); lpOut.reset(); lpState = "closed"; }
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& m) override
    {
        if (! m.isNoteOn()) return;
        juce::Component::SafePointer<ProbeEditor> me(this); const int n = m.getNoteNumber();
        juce::MessageManager::callAsync([me, n] { if (me != nullptr && me->lpOut) { me->lpState = "pad " + juce::String(n); me->lpOut->sendMessageNow(juce::MidiMessage::noteOn(1, n, (juce::uint8) 5)); } });
    }
    Probe& pr;
    std::array<juce::Slider, kKnobs> sl;
    std::array<std::unique_ptr<juce::SliderParameterAttachment>, kKnobs> at;
    juce::TextButton lp; juce::Rectangle<int> dragBox; bool dragging = false, over = false;
    std::unique_ptr<juce::MidiOutput> lpOut; std::unique_ptr<juce::MidiInput> lpIn; juce::String lpState { "closed" };
};

juce::AudioProcessorEditor* Probe::createEditor() { return new ProbeEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Probe(); }
