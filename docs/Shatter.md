# Cex Shatter

Spezza e trasforma il suono a tempo: dieci effetti disposti su una griglia di 16 passi, 16 scene, tasti Punch da tenere premuti. VST3 e CLAP, interfaccia **Stage Scope**. Versione 1.0.0, 27/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Il suono dopo ogni effetto, con i blocchi della griglia](img/Shatter.png)

## Schermo

- **Una riga per effetto**, nell'ordine in cui il suono li attraversa. Ogni riga mostra il suono dopo quell'effetto: a colori dove l'effetto agisce, verde scuro dove passa e basta. In alto l'ingresso, in basso l'uscita, colorata come l'ultimo effetto attivo.
- **I blocchi** sono sulla stessa riga del loro risultato. Un clic mette o toglie un passo, un trascinamento verso destra fa un blocco più lungo; partendo da un passo pieno si cancella.
- **Clic sul nome** a sinistra: sceglie l'effetto.
- **Random** scrive nel blocco quale effetto ha scelto per questo giro. Con *Chance* sotto il 100% i blocchi che questa volta tacciono sono spenti.
- **In alto a destra** gli effetti attivi adesso, o la scena che sta per partire.

![Random scelto: i dieci pesi](img/Shatter_random.png)

## Effetti

Agiscono sempre in quest'ordine. Ognuno ha anche filtro, Pan, Volume e Mix suoi. I valori sono diversi in ogni scena.

| Effetto | Cosa fa | Manopole |
|---|---|---|
| Retrig | ripete l'inizio del blocco | Division, Decay, Pitch (a ogni ripetizione), Accel |
| Shuffle | rimescola le fette appena passate | Slice, Amount, Range, Reverse |
| Stretch | rallenta fino a fermare il suono | Speed, Grain, Jitter, Pitch |
| Reverse | al contrario | Length, Chance, Fade, Pitch |
| Tape | il nastro si ferma o riparte | Time, Curve, Mode (Stop, Start, Both), Wow |
| Gate | taglia a tempo | Division, Width, Shape, Swing |
| Delay | eco, con una coda dopo il blocco | Time, Feedback, Width, Tail |
| Drive | distorsione | Amount, Type (Soft, Hard, Fold, Rectify), Tone, Bias |
| Crush | meno bit e meno campioni | Rate, Bits, Jitter, Smooth |
| Ring | modulazione ad anello | Freq, Depth, Sweep, Stereo |
| Random | accende uno degli altri, a caso | un peso per ognuno dei dieci |

## Comandi

- **S, R, M:** solo l'effetto scelto; valori a caso; piccoli cambiamenti.
- **Punch:** l'effetto suona finché tieni premuto il tasto, anche a DAW ferma. *Pattern* spento: restano solo i Punch.
- **Scene:** 16, anche con le note MIDI da 36 (C1) a 51. *Scene changes* decide quando parte la nuova: subito, al quarto, alla battuta, ogni 2 o 4 battute. Con **Gate** il pattern suona solo mentre tieni la nota.
- **Rand, Mutate, Clear:** tutta la scena. **Undo** torna a prima dell'ultima modifica; ripremuto, la rimette.
- **Chance:** quanto spesso suonano i blocchi. **Chaos:** valori diversi a ogni blocco. **Seed:** un'altra serie di scelte; lo stesso Seed rifà le stesse.
- **Filter** e **Mix:** dopo tutti gli effetti.
- **Steps, Rate, Loop:** lunghezza del pattern e del passo. Con Loop spento la scena suona una volta. **Reset** riparte dal passo 1, al passo che viene.

## Automazione e Roto-Control

- `Param 1`-`4` e `FX Filter`, `Pan`, `Volume`, `Mix` valgono per l'effetto scelto nella scena scelta, come nel device. L'effetto si sceglie anche con il parametro `Effect`.
- Per **Random** questi otto parametri sono i pesi dei primi otto effetti; quelli di Crush e Ring si regolano solo nella finestra.
- I dieci Punch, la scena e le altre manopole sono parametri normali.

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_Shatter`.

- **Il motore è lo stesso.** Cambia l'interfaccia: si vede il suono a ogni stadio.
- **Note:** arrivano dritte al plug-in, senza scegliere la traccia in *MIDI From*. In Live la traccia MIDI si manda al plug-in con *MIDI To*.
- **In più:** Undo, Reset con Loop acceso, parametro `Effect`, l'effetto scelto da Random scritto sullo schermo.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Memoria:** come nel device, ogni effetto ricorda 262.144 campioni: 5,5 secondi a 48 kHz, 1,4 a 192 kHz.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/shatter/shatter.genexpr` | il motore del device, con le uscite per lo schermo. Lo scrive `tools/make_shatter.js` |
| `dsp/shatter/ShatterEngine.h` | lo stesso motore tradotto in C++ da `tools/genexpr2cpp.js` |
| `dsp/shatter/Scenes.h` | scene, blocchi, valori, caso |
| `plugins/shatter/Processor.*`, `Editor.*` | parametri, orologio, note, stato e pannello |

## Prove (27/12/2026)

- **Contro il motore del device:** sei casi da 10 secondi (scene piene e a caso, Chance, Chaos, Punch, Solo, passi e tempi diversi), con blocchi da 77 e 480 campioni: sotto -150 dB. Il riferimento è il gen~ del device tradotto in C++.
- **Contro Max:** una scena piena, registrata con il gen~ del device: errore di -106 dB rispetto alla traduzione in C++. Per il confronto i numeri a caso di gen~ sono stati sostituiti con una serie fissa, uguale nei due.
- **`shatter_test`:** griglia vuota e DAW ferma = suono identico; blocchi al loro posto, loop della DAW, Quantize anche in 3/4, note, Gate, Punch, Undo, stato; previsioni dello schermo giuste 40 volte su 40; valori a caso a 44,1, 48, 96 e 192 kHz, poi il suono torna intatto; clic e trascinamenti simulati su tutti i comandi.
- **Carico a 48 kHz:** meno dell'1% di un core con il pattern iniziale, circa 2-3% con i dieci effetti insieme.
- **`vst3_check` e `clap_check`:** si caricano, suonano, dichiarano l'ingresso MIDI e conservano lo stato.
- **Da provare a mano:** suono e ritmo in Live e Bitwig, note per le scene, automazione di Punch e Param, Roto-Control, la finestra del CLAP.
