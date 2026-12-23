# Roadmap VST3 e CLAP

Aggiornata il 23/12/2026. I device Max for Live restano come sono: i plug-in si affiancano.

## Decisioni

- **I modulatori non diventano plug-in.** I cinque motori (TideMod, RandomMod, Segments, Keyframer, Euclid) diventano modulazioni interne degli instrument.
- **Interfacce nuove:** per ogni plug-in almeno tre ipotesi, una da approvare prima di costruire. Testi in inglese.
- **Un solo codice** per VST3 e CLAP: JUCE e CMake, motore audio in C++ senza JUCE.

## Modulazioni interne

Una parte comune a tutti gli instrument, da progettare con il primo della fase 3:

| Motore | Viene da | Cosa fa |
|---|---|---|
| Tide | TideMod | LFO e inviluppi di forma variabile, quattro uscite sfasate |
| Drunk | RandomMod | casuale che cammina, con Evolve e Breath |
| Segments | Segments | inviluppi e sequenze a segmenti |
| Keyframes | Keyframer | dissolvenze fra fotogrammi salvati |
| Euclid | Euclid | quattro ritmi euclidei |

Da decidere nel mockup: quanti motori insieme, come si collega un'uscita a un parametro, quali motori ripartono a ogni nota.

## Fasi

| Fase | Cosa | Finita quando |
|---|---|---|
| 0. Prove | Plug-in minimi: CLAP con JUCE 9, uscita MIDI, clip trascinata, Launchpad, Roto-Control | Sappiamo cosa funziona in Live e in Bitwig |
| 1. Pilota | `cex_audio_GrainDelay` e la libreria comune: pannello, snapshot, sync, prove automatiche | Suona come il device M4L nei due formati |
| 2. Effetti | Dynamics, Filter, Reverb, ModalFx, CrossMod, Resonator, Granular, Spectral | 9 effetti |
| 3. Instrument con motore nostro | Modulazioni interne, poi TableOsc, Additive, Gendy, Pulsar, Terrain, Ambient | 6 instrument |
| 4. Instrument da codice MIT | MacroVoice, Strings, ShapeOsc, ModalVoice, TideOsc, Wavetable, HarmOsc | 13 instrument |
| 5. Batterie | OrbitDrum, amenbreak | 15 instrument |
| 6. MIDI | Permute, RandomSeq, DrumMap, Conductor e Part uniti | 4 plug-in, soprattutto per Bitwig |
| 7. Distribuzione | Installer, licenze, manuale | Se si decide di pubblicarli |

In totale 28 plug-in. Per ognuno: tre ipotesi di interfaccia, costruzione, confronto del suono con il device M4L, controllo con pluginval e clap-validator, prova in Live e Bitwig.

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

- **JUCE:** AGPLv3 oppure licenza commerciale JUCE. Da scegliere prima di pubblicare codice o plug-in.
- **CLAP** e **clap-juce-extensions:** MIT. Il README delle estensioni parla di JUCE 6, 7 e 8: con JUCE 9 è da provare.
- **VST3 SDK:** MIT dalla versione 3.8.
- **Codice Mutable Instruments** per STM32: MIT, con la nota di copyright. **Grids** (DrumMap) è GPL 3.
- **Codice esportato da gen~:** licenza Cycling '74 oppure GPL 3. Il codice scritto da noi in C++ non ne dipende.
- **Campioni Splice** di amenbreak: mai in questo repository, che è pubblico.
