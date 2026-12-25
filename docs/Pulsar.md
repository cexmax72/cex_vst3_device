# Cex Pulsar

Synth a treni di impulsi, dalla sintesi pulsar di Curtis Roads: la velocità del treno è la nota, la frequenza dentro gli impulsi è il timbro. Ogni nota ha tre treni, uno per formante. Ha le stesse modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Train Scope**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Otto impulsi dei tre treni](img/Pulsar_train.png)

## Schermo

- **I tre treni:** otto impulsi della nota più nuova, uno per riga di formante, con la forma vera e il loro inviluppo. In Tone l'immagine si aggiorna quattro volte al secondo; in Rhythm gli impulsi compaiono quando partono, e sono disegnati fino a 8 volte più lunghi per poterli vedere. Senza note si vede un'anteprima su C3.
- **In alto a destra:** il periodo del treno, la durata dell'impulso della formante scelta e quanta parte del periodo occupa.
- **Il cerchio** è la fine dell'impulso della formante scelta: trascinandolo si cambia Cycles. Un clic sulla frequenza a destra sceglie la formante.
- **Mask:** le caselle accese sono gli impulsi che suonano. Si trascinano i bordi per Burst e Rest; un clic su una casella spenta mette le pause fino a lì, un doppio clic sul bordo torna al valore di partenza.
- **Wave** ed **envelope:** l'onda dentro l'impulso e la sua forma. **Load or drop WAV** prende un ciclo dal punto più forte di un file e lo usa come onda *User*; resta salvata nel progetto.

## Suono

- **Pulsaret:** *Cycles* è il numero di periodi in un impulso, *Overlap* quanto un impulso può coprire i successivi, *Skew* sposta il picco dell'inviluppo, *Bend* piega l'intonazione dentro l'impulso, *Track* quanto le formanti seguono la nota, *Tone* scurisce o schiarisce.
- **Train:** in *Tone* il treno è la nota; in *Rhythm* è un ritmo, da 0,1 a 60 Hz o a valori di nota con *Sync*, e la tastiera sposta le formanti. *Sweep* e *Time* fanno partire il treno più veloce o più lento, *Jitter* rende irregolari gli impulsi, *Detune* scorda un po' i tre treni.
- **Mask:** *Burst* impulsi suonano e *Rest* tacciono, *Random* ne toglie a caso, *Channel* li alterna fra sinistra e destra. *Freeze* ripete gli ultimi 16 valori a caso.
- **Formants:** i tasti 1, 2 e 3 scelgono la formante di *Freq*, *Level* e *Pan*. *Shift* le sposta insieme, *Spread* le allontana o le avvicina, *Vowel* le porta verso A, E, I, O, U. **Scatter** disegna un timbro a caso.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe né il file dell'onda User.

![Rhythm, con maschera e Channel](img/Pulsar_rhythm.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Shift, Spread, Vowel, Cycles, Overlap, Bend, Rate, Random, Pitch e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. Rate agisce solo in Rhythm senza Sync. All'inizio c'è già Env > Shift a +11%, quasi un'ottava.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_Pulsar`.

- **Collegamenti:** LFO ed Env delle formanti sono diventati caselle della griglia. L'LFO all'inizio non è collegato.
- **Freeze** ferma i valori a caso ma non l'LFO, che ora è un modulatore.
- **Voci:** all'avvio 4 invece di 8; si arriva comunque a 8. Ogni voce ha i suoi valori a caso.
- **In più:** Velo e la corsa del pitch bend.
- **Inviluppi:** scritti di nuovo; le curve possono essere un po' diverse.
- **Snapshot:** 8 invece di 32.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri del suono sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/pulsar/Synth.h` | il motore, riscritto voce per voce, i comandi, i collegamenti e i dati per lo schermo |
| `dsp/pulsar/Tables.h` | onde, inviluppi, vocali e il ciclo preso da un WAV |
| `dsp/pulsar/pulsar.genexpr`, `tests/PulsarRef.h` | il motore del device e la sua traduzione: servono solo per il confronto |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/pulsar/Processor.*`, `Editor.*` | parametri, file e schermo |

## Prove (25/12/2026)

- **Motore contro Max**, in due passi. La traduzione del motore del device coincide con Max in cinque casi a 44,1 kHz (sotto -177 dB, `tools/max_compare.js`). Il motore del plug-in coincide con quella traduzione in cinque casi a 44,1 e 96 kHz (sotto -100 dB). Onde e inviluppi sono gli stessi numeri del device. Glide, Sweep e Sync sono scritti in modo un po' diverso e controllati a parte.
- **`pulsar_test`:** altezza, aliasing, posizione delle formanti, maschera, Random, Channel, Freeze, Sync sulla griglia, Sweep, Jitter, onda User, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** 1% di un core con 4 note; 4% con 8 note, impulsi lunghi e due modulatori. A 192 kHz: 3% e 15%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
