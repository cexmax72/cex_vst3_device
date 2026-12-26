# Cex Permute

Suona fino a otto note scelte, una volta ciascuna, in un ordine che ha un numero. Con 8 note gli ordini sono 40 320, e lo stesso numero ridà sempre la stessa melodia. Manda note MIDI a un altro strumento. VST3 e CLAP, interfaccia **Braid Chart**. Versione 1.0.0, 26/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Una riga per ciclo e un filo per nota](img/Permute.png)

## Come si collega

- **Bitwig:** nella catena, prima dello strumento.
- **Live:** non accetta VST3 come effetti MIDI. Il plug-in va su una sua traccia MIDI; su un'altra traccia, con lo strumento, si sceglie in *MIDI From* la traccia di Cex Permute e, sotto, il plug-in; *Monitor* su *In*. In Live resta più comodo il device Max for Live.
- **Listen** fa sentire un suono semplice, senza collegare niente.

## Schermo

- **Righe:** una per ciclo. *now* è quello che suona, sotto ci sono i prossimi nove, sopra quello appena passato. Dove i fili si incrociano, le note cambiano posto; a destra c'è scritto quante.
- **Trascinando una nota** della riga *now* su un altro passo, le due note si scambiano.
- **Clic su una riga** sotto: quell'ordine suona adesso.
- **Fondo azzurro:** i passi che Walk può cambiare.

## Comandi

- **Scale:** fino a otto gradi della scala scelta, con Root e Octave. Le note in arrivo passano allo strumento.
- **Keys:** le note tenute, fino a otto (le più basse). Il primo tasto fa partire il ciclo; le note in arrivo non passano. **Latch** le tiene quando si lasciano i tasti e le salva nel progetto. Con Keys si può cliccare anche la tastiera del pannello.
- **Index:** da quale ordine parte il percorso. **−**, **+** e **New:** l'ordine prima, quello dopo, uno qualsiasi.
- **Change:** quante note alla fine possono cambiare.
- **Walk:** *Hold* sempre lo stesso ordine, *Next* il numero dopo, *Swap* due note vicine si scambiano (come le campane inglesi), *Rnd* un ordine qualsiasi, mai lo stesso due volte di fila. **Every:** ogni quanti cicli.
- **Ritmo:** Rate, Gate, Rests (passi vuoti alla fine del ciclo), Velocity, Accent (sulla prima nota). **Sync** segue la DAW: lo stesso punto del brano ha sempre la stessa melodia. Spento, va da solo allo stesso tempo.
- **Snapshot:** 16. Clic: richiama, o salva in uno vuoto. Maiusc+clic: salva. Alt+clic: svuota. Non toccano Play, Sync, Latch, Channel e Listen.
- **Clip MIDI:** la melodia di adesso, o questa e le sette dopo, da trascinare in una traccia.

![Con Keys: cinque note tenute, Swap ogni due cicli](img/Permute_keys.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_midi_Permute`.

- **Scala:** Root e Scale si scelgono nel plug-in, che non legge quelle di Live.
- **Partenza a metà di un passo:** il plug-in aspetta il passo dopo; il device suona subito la nota se è in ritardo di meno di 80 ms.
- **Snapshot:** 16 invece di 32.
- **In più:** Play, Channel, Listen, la tastiera, i prossimi cicli sullo schermo e il clic per saltarci.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/permute/Orders.h` | ordini, numeri e Walk |
| `dsp/permute/Player.h` | orologio, note tenute, suono di Listen |
| `plugins/permute/Processor.*`, `Editor.*` | parametri, note in uscita, clip MIDI e schermo |

## Prove (26/12/2026)

- **Contro lo script del device:** 900 numeri su 900 uguali; in sette situazioni (partenza, Swap con pause, terzine, da metà brano, senza Sync, Keys, Latch) stesse note, stessa velocity, al massimo 0,02 ms di distanza. Il device manda note MIDI, quindi non c'è un suono da confrontare con Max.
- **`permute_test`:** tutti gli ordini da 1 a 8 note andata e ritorno, loop, salti, note tenute, canale, snapshot, stato, clip MIDI uguali a quello che si sente, valori a caso senza note appese a 44,1, 48, 96 e 192 kHz, clic e trascinamenti simulati.
- **Carico a 48 kHz:** 0,02% di un core; 0,5% con Listen a 1/32 e 240 BPM.
- **`vst3_check` e `clap_check`:** si caricano, mandano note e conservano lo stato.
- **Da provare a mano:** il collegamento a uno strumento in Live e Bitwig, le clip trascinate, Roto-Control, la finestra del CLAP.
