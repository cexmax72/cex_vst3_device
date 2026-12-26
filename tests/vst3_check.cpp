// Carica un .vst3 con l'host di JUCE e fa le stesse prove di clap_check. Uso: vst3_check file.vst3
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
#include <windows.h>
// Fotografa la finestra del plug-in in un PNG
static bool shoot(juce::Component& w, const juce::File& f)
{
    auto h = (HWND) w.getWindowHandle(); RECT r; GetClientRect(h, &r); const int W = r.right, H = r.bottom;
    HDC s = GetDC(nullptr), d = CreateCompatibleDC(s); HBITMAP b = CreateCompatibleBitmap(s, W, H); auto old = SelectObject(d, b);
    PrintWindow(h, d, 3); SelectObject(d, old);
    BITMAPINFO bi {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB }; std::vector<juce::uint32> px((size_t) (W * H)); GetDIBits(d, b, 0, (UINT) H, px.data(), &bi, DIB_RGB_COLORS);
    DeleteObject(b); DeleteDC(d); ReleaseDC(nullptr, s);
    juce::Image im(juce::Image::RGB, W, H, true, juce::SoftwareImageType()); for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) im.setPixelAt(x, y, juce::Colour(px[(size_t) (y * W + x)] | 0xff000000u));
    f.deleteFile(); juce::FileOutputStream o(f); return o.openedOk() && juce::PNGImageFormat().writeImageToStream(im, o);
}
struct Head : juce::AudioPlayHead {
    double ppq = 0; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(120.0); i.setPpqPosition(ppq); i.setIsPlaying(true); i.setTimeInSamples((juce::int64) (ppq * 24000)); return i; }
};
int main(int c, char** a)
{
    if (c < 2) return 2;
    juce::ScopedJuceInitialiser_GUI gui; juce::VST3PluginFormat fmt; juce::OwnedArray<juce::PluginDescription> t;
    fmt.findAllTypesForFile(t, juce::File(juce::String(a[1])).getFullPathName()); if (t.isEmpty()) { puts("FAIL scan"); return 1; }
    juce::String err; auto p = fmt.createInstanceFromDescription(*t[0], 48000.0, 512, err); if (! p) { printf("FAIL %s\n", err.toRawUTF8()); return 1; }
    printf("%s  category %s  instrument %d\naudio in %d out %d buses  midi in %d out %d  params %d  editor %d\n", t[0]->name.toRawUTF8(), t[0]->category.toRawUTF8(), t[0]->isInstrument,
        p->getBusCount(true), p->getBusCount(false), p->acceptsMidi(), p->producesMidi(), p->getParameters().size(), p->hasEditor());
    p->enableAllBuses(); Head h; p->setPlayHead(&h); p->setRateAndBufferSizeDetails(48000, 512); p->prepareToPlay(48000, 512);
    juce::AudioBuffer<float> b(juce::jmax(p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 512); int on = 0, off = 0; float peak = 0;
    for (int i = 0; i < 187; ++i) { h.ppq = i * 512 / 24000.0; for (int q = 0; q < b.getNumChannels(); ++q) juce::FloatVectorOperations::fill(b.getWritePointer(q), 0.8f, 512);
        juce::MidiBuffer m; if (t[0]->isInstrument && (i == 2 || i == 100)) m.addEvent(i == 2 ? juce::MidiMessage::noteOn(1, 60, 1.0f) : juce::MidiMessage::noteOff(1, 60), 10); p->processBlock(b, m); for (const auto e : m) { if (e.getMessage().isNoteOn()) ++on; if (e.getMessage().isNoteOff()) ++off; } peak = juce::jmax(peak, b.getMagnitude(0, 0, 512)); }
    printf("notes out: %d on, %d off  peak %.3f\n", on, off, peak); if (t[0]->isInstrument && peak < .001f && on == 0) { puts("FAIL lo strumento non suona"); return 1; }
    // sidechain: con Source = Side l'uscita deve dipendere solo dal secondo ingresso
    juce::AudioProcessorParameter* sp = nullptr; for (auto* q : p->getParameters()) { if (q->getName(32) == "Source") sp = q; if (q->getName(32) == "Algo") q->setValue(.375f); }   // CrossMod: Ring, che tace senza portante
    if (sp != nullptr && p->getTotalNumInputChannels() == 4) {
        float r[2]; for (int k = 0; k < 2; ++k) { sp->setValue(sp->getValueForText("Side")); float g = 0; for (int i = 0; i < 300; ++i) { for (int q = 0; q < 4; ++q) juce::FloatVectorOperations::fill(b.getWritePointer(q), q < 2 ? 0.8f : k ? 0.8f : 0.0f, 512); juce::MidiBuffer m; p->processBlock(b, m); if (i > 200 || k) g = juce::jmax(g, b.getMagnitude(0, 0, 512)); } r[k] = g; }
        printf("sidechain silent %.3f, playing %.3f\n", r[0], r[1]); if (r[0] > 0.01f || r[1] < 0.1f) { puts("FAIL sidechain"); return 1; }
    }
    juce::MemoryBlock s1, s2; p->getStateInformation(s1); p->setStateInformation(s1.getData(), (int) s1.getSize()); p->getStateInformation(s2);
    if (s1 != s2) { puts("FAIL state"); return 1; } printf("state ok, %d bytes\n", (int) s1.getSize());
    if (c > 2) {
        std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditorIfNeeded()); if (! e) { puts("FAIL editor"); return 1; }
        juce::DocumentWindow w("check", juce::Colours::black, 0); w.setUsingNativeTitleBar(true); w.setContentNonOwned(e.get(), true); w.setTopLeftPosition(40, 40); w.setVisible(true);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(1200);
        printf("editor %d x %d, screenshot %d\n", e->getWidth(), e->getHeight(), shoot(w, juce::File(juce::String(a[2]))));
        w.clearContentComponent(); e.reset(); juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
    }
    p->releaseResources(); p.reset(); puts("PASS"); return 0;
}
