# Cex AmenBreak

L'Amen break scritto passo per passo, tagliato e rimontato in modo sempre diverso. VST3 e CLAP, interfaccia **Cut Map**. Versione 1.0.0, 26/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Sopra il pattern, sotto quello che si sente, in mezzo da dove viene ogni pezzo](img/AmenBreak_cut.png)

## Schermo

- **Sopra:** il pattern com'è scritto, quattro battute di Crash, Ride, Snare e Kick. Clic: colpo, colpo leggero, niente. Trascinando di lato se ne scrivono più d'uno. I passi che la variazione non usa sono scuri.
- **Fasce:** uniscono ogni pezzo spostato al punto da cui viene, con il colore della battuta d'origine. Si trascinano in verticale per Chop.
- **Sotto:** quello che si sente, con i ritardi, i ghost aggiunti in verde, i colpi tolti come contorno e i roll come colpi stretti.
- **Keep a variation:** le 16 variazioni. Un clic ne tiene una fissa, un altro clic la lascia.
- **Pagina Sound:** i cinque suoni (titolo: si ascolta; onda: Decay; mute; WAV da trascinare), il ritardo di ogni sedicesimo in millisecondi, le curve di Drive, Crush e Tone.

![Sound: i cinque suoni, il groove, Drive, Crush e Tone](img/AmenBreak_sound.png)

## Comandi

- **Pattern:** otto, da A a H; il cambio avviene all'inizio della battuta, anche in un loop di una sola battuta. La finestrella carica un ritmo: Amen, Table, Jungle, Half-time, Drum & Bass, Two-step, Empty. **Copy, Paste, Clear.**
- **Save what you hear:** scrive le quattro battute che si sentono nel primo pattern vuoto e lo sceglie. Se Chop resta acceso, taglia anche quello.
- **Speed:** 1/2x, 1x, 2x. **Notes:** le note 36-40 suonano i cinque suoni, oppure le note 36-51 suonano i sedici quarti del break finché si tengono.
- **Clip MIDI:** le quattro battute che si sentono, da trascinare in una traccia.
- **Chop** sposta i pezzi, **Ghost** aggiunge rullanti leggeri, **Roll** ripete i colpi, **Drop** li toglie. **Slice** è la lunghezza dei pezzi, **Repeat** ogni quante battute cambia la variazione. **New** ne crea altre sedici.
- **Fill:** pezzi corti, quasi tutti spostati. **Stutter:** ripete il pezzo che sta suonando.
- **Feel:** i ritardi del batterista. **Swing** da 50 a 75%. **Sync** segue la DAW; spento, va da solo allo stesso tempo. **Play** spento: suonano solo le note.
- **Out:** Punch, Drive, Crush, Tone, Room e Out.

## Suoni

- **Internal:** cinque suoni calcolati dal plug-in.
- **Funk '69, Jungle '94, Modern DnB:** campioni di Splice con licenza personale. **Non sono nel plug-in, nei progetti salvati né in questo repository:** il plug-in li legge, se li trova, dalla cartella `Documenti\Cex AmenBreak` (sottocartelle `Funk69`, `Jungle94`, `ModernDnB`) o da quella del device Max for Live. Se mancano, suonano quelli interni e lo schermo lo dice.
- **User:** i WAV, AIFF o FLAC caricati con Load o trascinati (più file insieme vanno sui suoni successivi), fino a 30 secondi. Si salvano dentro il progetto. Alt+clic su Load ne toglie uno.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_amenbreak`.

- **All'inizio** c'è il kit Internal, non Funk '69.
- **Keep a variation:** nel device non c'è.
- **Mute:** uno per suono, quindi anche per i soli ghost; nel device uno per riga.
- **WAV caricati:** stanno nel progetto; nel device si ricorda il percorso del file.
- **Suoni alzati di intonazione:** usano copie più scure del campione, contro l'aliasing.
- **Loop di una battuta:** il pattern cambia anche lì.
- **Automazione:** la DAW vede tutte le manopole e i tasti. Passi, kit e le sedici variazioni di New si salvano ma non si automatizzano.
- **Volume:** non c'è un limite in uscita: se supera 0 dB si abbassa Out.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/amenbreak/Break.h` | ritmi, pattern e variazioni |
| `dsp/amenbreak/Player.h` | sequencer a eventi, Stutter, pezzi suonati con le note |
| `dsp/amenbreak/Engine.h` | suoni interni, voci, effetti |
| `plugins/amenbreak/Processor.*`, `Editor.*` | parametri, kit, clip MIDI e schermo |

## Prove (26/12/2026)

- **Contro Max** (a 44,1 kHz, codice del device tradotto in C++): voce entro -166 dB, effetti entro -229 dB, sequencer con gli stessi colpi; uno su 41, nella prova con Fill, è spostato di un campione.
- **Plug-in contro quel codice:** 720 variazioni su 720 uguali a quelle dello script del device; voce entro -151 dB, effetti entro -157 dB (-28 dB con Crush, perché il punto in cui tiene i campioni si sposta di poco); sequencer senza colpi mancanti o in più in loop, Fill, Stutter, pezzi tenuti, cambio di pattern e senza Sync.
- **`amenbreak_test`:** loop, Swing, cambio di pattern, Repeat, note, kit, WAV, stato, clip MIDI, livello entro 0,5 dB a 44,1, 48, 96 e 192 kHz, valori a caso, clic e trascinamenti simulati.
- **Carico a 48 kHz:** 0,4% di un core all'inizio, 0,6% con tutto alto. A 192 kHz: circa 1,7%.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la clip trascinata nella DAW; la finestra del CLAP.
