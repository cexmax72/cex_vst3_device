# Roadmap VST3 e CLAP

Aggiornata il 27/12/2026. I device Max for Live restano come sono: i plug-in si affiancano.

## Decisioni

- **I modulatori non diventano plug-in.** I cinque motori (TideMod, RandomMod, Segments, Keyframer, Euclid) diventano modulazioni interne degli instrument.
- **Nomi:** "Cex" più il nome del device, senza `audio`, `instr` e `midi` (Cex GrainDelay, Cex Dynamics, Cex AmenBreak). Conductor e Part diventano Cex Conductor. I device Max for Live tengono i loro nomi.
- **Interfacce nuove:** per ogni plug-in almeno tre ipotesi, una da approvare prima di costruire. Testi in inglese.
- **Prove a mano alla fine:** l'utente prova tutti i plug-in in Live e Bitwig quando sono costruiti tutti (deciso il 23/12/2026). Fino ad allora valgono i controlli automatici e il confronto del suono con i device M4L, e la fase 0 resta aperta.
- **Un solo codice** per VST3 e CLAP: JUCE e CMake, motore audio in C++ senza JUCE.

## Modulazioni interne

Una parte comune a tutti gli instrument, costruita con Cex TableOsc il 24/12/2026 (`dsp/mod`, `plugins/common/ModParams.h`; dal 25/12/2026 anche voci, processore e pannello: `dsp/mod/Voices.h`, `plugins/common/Instrument.h`, `ModPanel.*`):

| Motore | Viene da | Cosa fa |
|---|---|---|
| Tide | TideMod | LFO e inviluppi di forma variabile, quattro uscite sfasate |
| Drunk | RandomMod | casuale che cammina, con Evolve e Breath |
| Segments | Segments | inviluppi e sequenze a segmenti |
| Keyframes | Keyframer | dissolvenze fra fotogrammi salvati |
| Euclid | Euclid | quattro ritmi euclidei |

Due modulatori insieme (Mod A e Mod B), ognuno con uno dei cinque motori e quattro uscite, più inviluppo, LFO, velocity e rotella. Si collegano in una griglia, al massimo otto alla volta. Per ognuno si sceglie Free (uno per tutte le note) o Note (uno per voce, riparte con la nota). Descrizione nella [scheda di TableOsc](TableOsc.md).

## Fasi

| Fase | Cosa | Finita quando |
|---|---|---|
| 0. Prove | Plug-in minimi: CLAP con JUCE 9, uscita MIDI, clip trascinata, Launchpad, Roto-Control | Preparata; si chiude dopo le prove a mano su tutti i plug-in |
| 1. Pilota | `Cex GrainDelay` e la libreria comune: pannello, snapshot, sync, prove automatiche | Costruito il 23/12/2026, suona come il device M4L; provato a mano il 27/12/2026, ok |
| 2. Effetti | Dynamics, Filter, Reverb, ModalFx, CrossMod, Resonator, Granular, Spectral, Shatter | Fase finita, provati a mano il 27/12/2026, ok; resta da provare Cex Shatter, costruito il 27/12/2026. Costruiti: Cex Dynamics, Cex Filter e Cex Reverb il 23/12/2026, Cex ModalFx, Cex CrossMod, Cex Resonator, Cex Granular e Cex Spectral il 24/12/2026 |
| 3. Instrument con motore nostro | Modulazioni interne, poi TableOsc, Additive, Gendy, Pulsar, Terrain, Ambient | 6 instrument. Costruiti: modulazioni interne e Cex TableOsc (24/12/2026), Cex Additive, Cex Gendy, Cex Pulsar, Cex Terrain e Cex Ambient (25/12/2026) |
| 4. Instrument da codice MIT | MacroVoice, Strings, ShapeOsc, ModalVoice, TideOsc, Wavetable, HarmOsc | 13 instrument. Costruiti: Cex MacroVoice, Cex Strings, Cex ShapeOsc, Cex ModalVoice, Cex TideOsc, Cex Wavetable e Cex HarmOsc (25/12/2026): fase finita |
| 5. Batterie | OrbitDrum, amenbreak | 15 instrument. Costruiti: Cex OrbitDrum e Cex AmenBreak (26/12/2026) |
| 6. MIDI | Permute, RandomSeq, DrumMap, Conductor e Part uniti | 4 plug-in, soprattutto per Bitwig. Costruiti: Cex Permute, Cex RandomSeq, Cex DrumMap, Cex Conductor (26/12/2026). Fase finita |
| 7. Distribuzione | Pacchetti, licenze, manuale | Dal 27/12/2026: guida utente nel [README](../README.md) e quattro pacchetti VST3 in `dist`. Manca un installer, se servirà |

In totale 29 plug-in: Cex Shatter si è aggiunto il 27/12/2026. Per ognuno: tre ipotesi di interfaccia, costruzione, confronto del suono con il device M4L, controlli automatici sui due formati. Le prove in Live e Bitwig si fanno insieme, alla fine.

## Cosa cambia rispetto a Max for Live

| Funzione | VST3 e CLAP |
|---|---|
| Suono, parametri, automazione, sync, sidechain, uscite separate | Come adesso |
| Snapshot, pattern, campioni | Nello stato del plug-in |
| WAV trascinati dentro, clip MIDI trascinate fuori | Previsti, da provare (fase 0) |
| Roto-Control | Con i parametri del plug-in, da provare (fase 0) |
| Scala di Live | Menu Root e Scale nel plug-in |
| To Clip di OrbitDrum | Si trascina la clip |
| Launchpad | Da provare (fase 0): il plug-in dovrebbe aprire la porta MIDI |
| Map dei modulatori verso altri device | Non possibile: modulazioni interne |

## Licenze da tenere presenti

- **JUCE:** usato con AGPLv3, scelta il 23/12/2026: tutto il repository è AGPLv3. Per plug-in a codice chiuso servirebbe la licenza JUCE.
- **CLAP** e **clap-juce-extensions:** MIT. Con JUCE 9.0.6 funzionano (vedi [fase 0](FASE0.md)).
- **VST3 SDK:** MIT dalla versione 3.8.
- **Codice Mutable Instruments** per STM32: MIT, con la nota di copyright. **Grids** (DrumMap) è GPL 3.
- **Codice esportato da gen~:** licenza Cycling '74 oppure GPL 3. Il codice scritto da noi in C++ non ne dipende.
- **Campioni Splice** di amenbreak: mai in questo repository, che è pubblico.
