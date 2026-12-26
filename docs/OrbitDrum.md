# Cex OrbitDrum

Drum machine circolare: otto anelli, ognuno con la sua lunghezza, che girano insieme e si spostano uno rispetto all'altro. VST3 e CLAP, interfaccia **Orbit Map**. Versione 1.0.0, 26/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Gli otto anelli, l'elenco con le posizioni, i valori dei passi](img/OrbitDrum_map.png)

## Schermo

- **Mappa:** gli otto anelli, Kick fuori e Perc dentro. Il passo 1 è in alto. Un clic su un punto accende o spegne il passo. La scia mostra dove si trova ogni anello.
- **Elenco:** passi e velocità di ogni anello, la sua posizione e quanti gradi è lontano da Kick. Un clic sceglie l'anello, un clic sul cerchio colorato lo mette in Mute. In alto c'è ogni quante battute tutti gli anelli ripartono insieme.
- **Steps:** gli otto valori di ogni passo, da disegnare: Velocity, Probability, Time (anticipo o ritardo), Ratchet, Pitch, Cutoff, Pan e Condition.
- **Mod:** le quattro sorgenti dell'anello e la griglia delle destinazioni. Doppio clic: zero.
- **Outs:** su quale coppia di uscite va ogni anello, con il livello.
- **Campione e filtro:** si trascinano Start e Decay sull'onda, Cutoff e Reso sulla curva.

## Ritmo

- **Steps** da 1 a 64, **Rate** da 1/4x a 4x, **Rotate**, **Auto rot** (di quanto ruota a ogni giro) e **Swing**, per ogni anello.
- **Meter:** i passi sono sedicesimi, quindi gli anelli di lunghezza diversa si sfasano. **Divide:** ogni anello divide la battuta in parti uguali.
- **Pattern:** 16, ognuno con un Fill. Il cambio avviene all'inizio della battuta, anche in un loop di una sola battuta. Il Fill nasce come copia del pattern.
- **Condition:** prima volta, non la prima, se il passo condizionato prima ha suonato o no, 1 volta su 2, 3, 4 o 8.
- **Rec:** scrive le note suonate sul passo più vicino.
- **Random** e **Even:** passi a caso, oppure gli stessi colpi a distanza uguale. **Copy, Paste, Clear.**
- **Note MIDI da 36 a 43:** suonano gli otto anelli, anche a DAW ferma.
- **Clip MIDI:** si trascina fuori dal riquadro tratteggiato, fino a 16 battute.

## Suono

- **Load** o trascinare un file WAV, AIFF o FLAC sull'anello. Più file insieme vanno sugli anelli successivi. I suoni si salvano dentro il progetto. Alt+clic su Load: torna il suono interno.
- **Per ogni anello:** Tune, Start, Decay, Cutoff, Reso, Drive, Pan, Level e Send.
- **Perform:** Swing, Chance, Rotate, Cutoff e Decay di tutti gli anelli insieme, e Out.
- **Effetti:** delay a tempo e riverbero. *Duck* li abbassa mentre suonano gli anelli sull'uscita 1/2.

![Mod: quattro sorgenti per anello](img/OrbitDrum_mod.png)

## Uscite

Quattro coppie stereo. La DAW all'inizio accende solo la 1/2; le altre si attivano dal suo pannello. Se una coppia non è attiva, gli anelli assegnati lì suonano su 1/2. Gli effetti escono sempre su 1/2.

![Outs: le quattro uscite](img/OrbitDrum_outs.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_OrbitDrum`.

- **Modulazioni:** ogni sorgente (LFO 1, LFO 2, Random, Velocity) può muovere più destinazioni; nel device una sola.
- **To Clip:** diventa una clip MIDI da trascinare. Contiene note, velocity, tempi e ripetizioni, non Pitch, Cutoff e Pan dei passi. La probabilità si tira a sorte una volta sola, quando nasce la clip.
- **Colpi:** precisi al campione; nel device possono arrivare fino a 8 campioni dopo.
- **Loop di una battuta:** il pattern cambia anche lì.
- **Uscite:** quattro coppie del plug-in.
- **In più:** Even e suoni salvati nel progetto.
- **Snapshot:** non ci sono, il loro posto è dei pattern.
- **Automazione:** la DAW vede le manopole di Sound, Perform ed Effects, il pattern, Fill, Rec, Divide e i Mute. Passi, lunghezze, Rate, Rotate, Swing dell'anello e griglia Mod si salvano ma non si automatizzano.
- **Volume:** non c'è un limite in uscita. Con tanti anelli forti si può superare 0 dB: si abbassa Out.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/orbitdrum/Pattern.h`, `Sequencer.h` | passi, anelli, condizioni; sequencer a eventi |
| `dsp/orbitdrum/Sound.h`, `Voice.h` | campioni con le copie più scure contro l'aliasing, kit interno, voce |
| `dsp/orbitdrum/Space.h`, `Engine.h` | delay e riverbero; somma sulle quattro uscite |
| `plugins/orbitdrum/Processor.*`, `Editor.*` | parametri, suoni, clip MIDI e schermo |

## Prove (26/12/2026)

- **Contro Max** (a 44,1 kHz, codice del device tradotto in C++): effetti uguali entro -184 dB, voce entro -148 dB; sequencer con gli stessi colpi e le stesse velocity, qualcuno spostato di 8 campioni.
- **Plug-in contro quel codice:** voce entro -139 dB (-79 dB con filtro e Pan mossi dagli LFO), effetti entro -151 dB; oltre 900 colpi in 20 secondi, nessuno mancante o in più, al massimo 8 campioni di distanza, anche in loop.
- **`orbitdrum_test`:** lunghezze, Divide, loop, anticipo su Play, probabilità, cambio di pattern, Fill, note, Rec, Mute, uscite, delay, suoni caricati e cambiati mentre suona, stato, clip MIDI, stessa energia a 44,1, 48, 96 e 192 kHz, valori a caso, clic e trascinamenti simulati.
- **Carico a 48 kHz:** 0,4% di un core con il pattern iniziale, 2,3% con otto anelli pieni, modulazioni ed effetti. A 192 kHz: circa 8%.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; le quattro uscite e la clip trascinata nella DAW; la finestra del CLAP.
