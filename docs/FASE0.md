# Fase 0 — prove dei formati

Due plug-in minimi, in `prove/`, compilati in VST3 e CLAP dallo stesso codice:

- **cex_ProbeFx** (effetto): 8 manopole, sidechain, seconda uscita, WAV trascinato dentro, posizione e tempo della DAW.
- **cex_ProbeMidi** (strumento e note effect): un arpeggio in sedicesimi mentre la DAW suona, clip MIDI da trascinare fuori, tasto Launchpad.

## Controlli automatici

`tests/clap_check` e `tests/vst3_check` caricano il plug-in, lo fanno suonare 2 secondi a 120 BPM, contano le note in uscita e salvano e ricaricano lo stato.

| Plug-in | VST3 | CLAP |
|---|---|---|
| cex_ProbeFx | ok, 9 parametri, finestra ok | ok, 8 parametri |
| cex_ProbeMidi | ok, 16 note su 16, finestra ok | ok, 16 note su 16 |

## Prove a mano

Fase chiusa il 30/12/2026: le prove sono state fatte sui 29 plug-in veri, tutte ok. Resta aperta la prova 8 (Launchpad), che nei plug-in non c'è ancora. La tabella dei due plug-in minimi non è stata compilata.

| # | Prova | Live, VST3 | Bitwig, VST3 | Bitwig, CLAP |
|---|---|---|---|---|
| 1 | Si carica e la finestra si apre | | | |
| 2 | Tempo e posizione seguono la DAW | | | |
| 3 | Sidechain (ProbeFx) | | | |
| 4 | Seconda uscita (ProbeFx) | | | |
| 5 | WAV trascinato sulla finestra (ProbeFx) | | | |
| 6 | Note di ProbeMidi verso un altro strumento | | | |
| 7 | Clip MIDI trascinata su una traccia (ProbeMidi) | | | |
| 8 | Launchpad (ProbeMidi) | | | |
| 9 | Roto-Control sulle 8 manopole | | | |
| 10 | Valori conservati dopo aver salvato e riaperto il progetto | | | |

## Cosa sappiamo già (23/12/2026)

- `clap-juce-extensions` (commit 86d8ada) compila e funziona con JUCE 9.0.6, anche se il suo README cita solo JUCE 6, 7 e 8.
- JUCE aggiunge al VST3 circa 2.000 parametri nascosti per i controlli MIDI. Negli effetti si tolgono con `JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0`; negli instrument servono per pitch bend e modulazione.
- Per compilare conviene un percorso breve e senza spazi: JUCE e la cartella di build stanno meglio su C: (`-DCEX_JUCE_DIR=`).
