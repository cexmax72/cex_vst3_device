# Cex Additive

Synth additivo: due spettri di 32 armoniche da disegnare, e Morph per passare dall'uno all'altro. Ha le stesse modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Spectrum Editor**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Lo spettro e la griglia delle modulazioni](img/Additive_spectrum.png)

## Suono

- **Barre:** si disegna trascinando, da 0 a -48 dB; in fondo l'armonica è spenta. I tasti A e B scelgono lo spettro. I trattini colorati sono l'altro spettro, le linee bianche le armoniche che suonano adesso.
- **Forme pronte:** Saw, Sqr, Tri, Organ, Bell, Rand e Clear, sullo spettro scelto. **A>B** (o B>A) lo copia nell'altro.
- **Load**, o un file trascinato sulla finestra, ricava le 32 armoniche da un suono: serve una nota sola e chiara. *root* è la nota trovata; con ~ davanti è incerta. Si salvano i livelli, non il file.
- **Morph** va da A a B: manopola, o cerchio sotto le barre. La fascia rosa è fin dove arrivano i collegamenti, le linee verticali sono le note.
- **Partials** è il numero di armoniche. **Tilt** scurisce o schiarisce, **Odd/Even** toglie le pari o le dispari, **Stretch** allontana le armoniche come in una campana.
- **Damp** spegne prima le armoniche alte, come una corda. **Width** manda le dispari a sinistra e le pari a destra. **Drift** muove ogni armonica per conto suo, fino a 20 centesimi.
- **Set the six to zero** azzera insieme Tilt, Odd/Even, Stretch, Damp, Width e Drift.
- **Octave** allarga o stringe l'ottava, fino a 20 centesimi, con centro in C3.
- **In basso nello schermo:** l'onda e le frequenze vere, arancio a sinistra e azzurro a destra.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono anche i due spettri, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Spettro B con Stretch e Width](img/Additive_stretch.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Morph, Tilt, Odd/Even, Stretch, Partials, Damp, Width, Drift, Pitch e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. All'inizio non c'è nessun collegamento, come nel device.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_Additive`.

- Il motore e l'analisi dei WAV sono gli stessi.
- **Collegamenti:** Env>Mor, Env>Tilt e LFO>Mor sono diventati caselle della griglia.
- **Voci:** fino a 8 invece di 4.
- **Inviluppi:** scritti di nuovo; le curve possono essere un po' diverse.
- **Damp:** la nota comincia sempre piena. Nel device, in Max, il punto del motore che doveva farlo non agisce.
- **Snapshot:** 8 invece di 32.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri del suono sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/additive/additive.genexpr`, `AdditiveEngine.h` | il motore del device, tradotto con `tools/genexpr2cpp.js` |
| `dsp/additive/Synth.h` | i comandi e i collegamenti di questo strumento |
| `dsp/additive/Analysis.h` | dal suono alle 32 armoniche |
| `dsp/mod/Voices.h` | voci, inviluppo, mono legato: comune a tutti gli instrument |
| `plugins/common/Instrument.h` | MIDI, tempo, stato: comune a tutti gli instrument |
| `plugins/common/ModPanel.*` | griglia, modulatori, editor: comune a tutti gli instrument |
| `plugins/additive/Processor.*`, `Editor.*` | parametri, spettri e schermo |

## Prove (25/12/2026)

- **Motore contro Max**, a 44,1 kHz (`tools/max_compare.js`): quattro casi con Morph, Tilt, Stretch, Partials, Drift e Damp, sotto -170 dB. L'attacco con Damp è diverso di proposito, come detto sopra.
- **Analisi dei WAV:** 24 suoni di prova, stessi risultati dello script del device (`tools/additive_analysis.js`, `additive_test ref`).
- **`additive_test`:** altezza a tre frequenze, aliasing sotto -120 dB, armoniche, Damp, Width, Drift, Stretch, Octave, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, file, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** 5% di un core con 4 note; 13% con 8 note, Damp, Drift e due modulatori. A 192 kHz: 22% e 49%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Cex TableOsc**, passato alle parti comuni, ha ripetuto tutte le sue prove; il suono è identico a prima.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra per scegliere il file; la finestra del CLAP.
