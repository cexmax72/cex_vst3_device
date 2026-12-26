# Cex DrumMap

Cassa, rullante e charleston da una mappa di ritmi: ci si muove su un piano e il ritmo cambia poco alla volta. In alternativa le tre parti seguono ritmi euclidei o un crivello (Sieve). Drift li rende irregolari. Manda note MIDI a un Drum Rack o a un altro strumento. VST3 e CLAP, interfaccia **Rhythm Map**. Versione 1.0.0, 26/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![La mappa, la battuta che suona e la prossima](img/DrumMap.png)

## Come si collega

- **Bitwig:** nella catena, prima dello strumento.
- **Live:** non accetta VST3 come effetti MIDI. Il plug-in va su una sua traccia MIDI; su un'altra traccia, con il Drum Rack, si sceglie in *MIDI From* la traccia di Cex DrumMap e, sotto, il plug-in; *Monitor* su *In*. In Live resta più comodo il device Max for Live.
- **Listen** fa sentire tre suoni semplici, senza collegare niente.

## Schermo

- **La mappa:** una linea è il punto in cui un colpo compare o sparisce; fra le linee il ritmo resta uguale. Azzurro la cassa, giallo il rullante, arancione il charleston. Si trascina il punto. Le linee cambiano con le densità.
- **In Euclid e Sieve** al posto della mappa ci sono tre anelli, uno per parte: si trascinano per Rotate.
- **A destra:** la battuta che suona e la prossima, già calcolata. Se si gira una manopola cambiano subito. L'altezza è la velocity; un contorno vuoto è un colpo tolto, una barra pallida un colpo leggero aggiunto, una linea bianca sotto un ritardo, le strisce un rullo.

## Comandi

- **Pattern.** *Map*: **X** e **Y** scelgono il punto, **Chaos** alza i livelli a caso, una volta per battuta. *Euclid*: colpi il più distanti possibile. *Sieve*: per ogni parte due griglie "ogni n passi, dal passo s", unite (∪) o solo dove coincidono (∩).
- **Parts.** Per ogni parte: acceso, **Density** (Fill in Euclid), **Length** e **Rotate** in sedicesimi (Euclid e Sieve), **Note**.
- **Drift.** Quanto il ritmo è irregolare; **Drop** toglie colpi, **Ghost** ne aggiunge di leggeri, **Late** ne ritarda, **Roll** ne fa rulli di 2-4 note. *Parts* sceglie su quali parti agisce. **Repeat** fa tornare uguali le irregolarità, e anche Chaos, ogni 1, 2 o 4 battute; **New** ne sceglie altre.
- **Clock e uscita.** **Sync** segue la DAW, con passi da 1/32, 1/16 o 1/8; spento, va da solo a **Rate**. **Reset** riparte dal passo 1. **Swing**, **Velocity**, **Accent**, canale, Listen e Play.
- **Snapshot:** 16. Clic: richiama, o salva in uno vuoto. Maiusc+clic: salva. Alt+clic: svuota. Non toccano Play, Sync, Division, Channel e Listen.
- **Clip MIDI:** questa battuta, o questa e le tre che seguono, si trascinano in una traccia, con Drift e swing compresi.

![Euclid: un anello per ogni parte](img/DrumMap_euclid.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_midi_DrumMap`.

- **Prossima battuta:** si vede prima di sentirla.
- **Chaos** segue Repeat e torna uguale con lui; nel device cambia sempre.
- **Posizione:** il ritmo segue la posizione nel brano; Reset sposta il passo 1.
- **Snapshot:** 16 invece di 40.
- **In più:** Play, Channel, Listen e le clip.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/drummap/Map.h` | i 25 ritmi della mappa e l'interpolazione |
| `dsp/drummap/Pattern.h` | Euclid, Sieve e Drift, calcolati dalla sola posizione |
| `dsp/drummap/Player.h` | orologio, swing, note precise al campione e suoni di Listen |
| `plugins/drummap/Processor.*`, `Editor.*` | parametri, note in uscita, clip MIDI e schermo |

## Prove (26/12/2026)

- **Contro il codice originale della mappa**, compilato a parte: 1800 battute su 1800 uguali, colpi e accenti, in 600 punti e densità a caso; 600 sono con Chaos, usando gli stessi numeri a caso.
- **Contro lo script del device:** 240 situazioni su 240 uguali fra Map, Euclid e Sieve, tre su quattro con Drift: stesse note, velocity, ritardi e rulli.
- **`drummap_test`:** le note che suonano sono quelle previste sullo schermo (532 su 532), swing uguale al device, loop, salti, Reset, Repeat, canale, snapshot, stato, clip di quattro battute uguale a quello che poi si sente, valori a caso senza note appese a 44,1, 48, 96 e 192 kHz, clic e trascinamenti simulati.
- **Carico a 48 kHz:** 0,02% di un core; 0,2% con tutto pieno a 240 BPM, Drift e Listen.
- **`vst3_check` e `clap_check`:** si caricano, mandano note e conservano lo stato.
- **Da provare a mano:** il collegamento a un Drum Rack in Live e a uno strumento in Bitwig, le clip trascinate, Roto-Control, la finestra del CLAP.
