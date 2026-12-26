// Carica un .clap come una DAW: crea il plug-in, suona 2 s a 120 BPM, conta le note in uscita,
// salva e ricarica lo stato. Uso: clap_check file.clap
#include <clap/clap.h>
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
static const void* hostExt(const clap_host_t*, const char*) { return nullptr; }
static void nop(const clap_host_t*) {}
struct Ev { std::vector<std::vector<char>> v; };
static uint32_t evSize(const clap_input_events_t* l) { return (uint32_t) ((Ev*) l->ctx)->v.size(); }
static const clap_event_header_t* evGet(const clap_input_events_t* l, uint32_t i) { return (const clap_event_header_t*) ((Ev*) l->ctx)->v[i].data(); }
struct Out { int on = 0, off = 0, midi = 0; };
static bool push(const clap_output_events_t* l, const clap_event_header_t* e)
{
    auto* o = (Out*) l->ctx;
    if (e->type == CLAP_EVENT_NOTE_ON) ++o->on; else if (e->type == CLAP_EVENT_NOTE_OFF) ++o->off;
    else if (e->type == CLAP_EVENT_MIDI) { auto s = ((const clap_event_midi_t*) e)->data[0] & 0xF0; if (s == 0x90) ++o->on; else if (s == 0x80) ++o->off; ++o->midi; }
    return true;
}
static int64_t wr(const clap_ostream_t* s, const void* d, uint64_t n) { ((std::string*) s->ctx)->append((const char*) d, (size_t) n); return (int64_t) n; }
struct Rd { std::string* s; size_t p; };
static int64_t rd(const clap_istream_t* s, void* d, uint64_t n) { auto* r = (Rd*) s->ctx; n = std::min<uint64_t>(n, r->s->size() - r->p); memcpy(d, r->s->data() + r->p, (size_t) n); r->p += (size_t) n; return (int64_t) n; }
#define OK(c, m) do { if (!(c)) { printf("FAIL %s\n", m); return 1; } } while (0)
int main(int, char** a)
{
    HMODULE h = LoadLibraryA(a[1]); OK(h, "load");
    auto* e = (const clap_plugin_entry_t*) GetProcAddress(h, "clap_entry"); OK(e && e->init(a[1]), "entry");
    auto* f = (const clap_plugin_factory_t*) e->get_factory(CLAP_PLUGIN_FACTORY_ID); OK(f && f->get_plugin_count(f) == 1, "factory");
    auto* d = f->get_plugin_descriptor(f, 0);
    clap_host_t host { CLAP_VERSION, nullptr, "check", "cex", "", "1", hostExt, nop, nop, nop };
    auto* p = f->create_plugin(f, &host, d->id); OK(p && p->init(p), "init");
    printf("%s  id %s  features", d->name, d->id); for (auto* q = d->features; *q; ++q) printf(" %s", *q); printf("\n");
    auto* ap = (const clap_plugin_audio_ports_t*) p->get_extension(p, CLAP_EXT_AUDIO_PORTS);
    auto* np = (const clap_plugin_note_ports_t*) p->get_extension(p, CLAP_EXT_NOTE_PORTS);
    auto* pa = (const clap_plugin_params_t*) p->get_extension(p, CLAP_EXT_PARAMS);
    auto* st = (const clap_plugin_state_t*) p->get_extension(p, CLAP_EXT_STATE);
    const uint32_t ni = ap->count(p, true), no = ap->count(p, false);
    printf("audio in %u out %u  note in %u out %u  params %u  gui %d\n", ni, no, np ? np->count(p, true) : 0, np ? np->count(p, false) : 0, pa->count(p), p->get_extension(p, CLAP_EXT_GUI) != nullptr);
    const uint32_t N = 512; const double sr = 48000; OK(p->activate(p, sr, 32, N), "activate"); OK(p->start_processing(p), "start");
    std::vector<std::vector<float>> mem; std::vector<std::vector<float*>> ptr; std::vector<clap_audio_buffer_t> in, out;
    mem.reserve(64); ptr.reserve(16);
    auto mk = [&](bool isIn, uint32_t n, std::vector<clap_audio_buffer_t>& v) { for (uint32_t i = 0; i < n; ++i) { clap_audio_port_info_t inf {}; ap->get(p, i, isIn, &inf); ptr.emplace_back(); for (uint32_t c = 0; c < inf.channel_count; ++c) { mem.emplace_back(N, isIn ? 0.8f : 0.0f); ptr.back().push_back(mem.back().data()); } v.push_back({ ptr.back().data(), nullptr, inf.channel_count, 0, 0 }); } };
    mk(true, ni, in); mk(false, no, out);
    bool inst = false; for (auto* q = d->features; *q; ++q) inst = inst || std::string(*q) == "instrument"; Out o; Ev ev; float peak = 0; const int blocks = (int) (2 * sr / N);
    for (int b = 0; b < blocks; ++b) {
        clap_event_transport_t t {}; t.header = { sizeof(t), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_TRANSPORT, 0 };
        t.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | CLAP_TRANSPORT_HAS_TIME_SIGNATURE | CLAP_TRANSPORT_IS_PLAYING;
        t.tempo = 120; t.song_pos_beats = (clap_beattime) std::llround(b * (double) N / sr * 2.0 * CLAP_BEATTIME_FACTOR); t.tsig_num = t.tsig_denom = 4;
        ev.v.clear(); if (inst && (b == 2 || b == 100)) { clap_event_note_t n {}; n.header = { sizeof(n), 10, CLAP_CORE_EVENT_SPACE_ID, (uint16_t) (b == 2 ? CLAP_EVENT_NOTE_ON : CLAP_EVENT_NOTE_OFF), 0 }; n.note_id = 1; n.key = 60; n.velocity = 1; ev.v.emplace_back((const char*) &n, (const char*) &n + sizeof(n)); }
        clap_input_events_t ie { &ev, evSize, evGet }; clap_output_events_t oe { &o, push };
        clap_process_t pr { b * (int64_t) N, N, &t, in.data(), out.data(), ni, no, &ie, &oe };
        OK(p->process(p, &pr) != CLAP_PROCESS_ERROR, "process");
        if (no) for (uint32_t i = 0; i < N; ++i) peak = std::max(peak, std::fabs(out[0].data32[0][i]));
    }
    printf("notes out: %d on, %d off (as MIDI %d)  peak %.3f\n", o.on, o.off, o.midi, peak);
    OK(! inst || peak > .001f || o.on + o.midi > 0, "lo strumento non suona"); std::string s1, s2; clap_ostream_t os { &s1, wr }; OK(st && st->save(p, &os), "save"); Rd r { &s1, 0 }; clap_istream_t is { &r, rd }; OK(st->load(p, &is), "load state");
    clap_ostream_t o2 { &s2, wr }; st->save(p, &o2); OK(s1 == s2, "state differs"); printf("state ok, %zu bytes\n", s1.size());
    p->stop_processing(p); p->deactivate(p); p->destroy(p); e->deinit(); puts("PASS"); return 0;
}
