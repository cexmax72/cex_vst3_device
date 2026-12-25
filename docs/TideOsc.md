# Cex TideOsc

Synth con una sola onda, che sale e scende con due pendenze. *Slope*, *Shape* e *Smooth* la portano dal dente di sega al triangolo, al suono filtrato o ripiegato. Può suonare da sola, in accordo o in quattro copie sfasate. Ha le modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Slope Scope**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Un ciclo, le armoniche e le quattro copie](img/TideOsc_scope.png)

## Schermo

- **L'onda:** un ciclo dell'ultima nota nei suoi tre passaggi: il triangolo fatto da Slope, la curva data da Shape (arancione) e il suono dopo Smooth (bianco). Il punto si trascina: di lato Slope, in alto Shape. Il puntino rosa è il valore con le modulazioni.
- **Smooth:** a lato, sette onde dal filtro (in basso) alle pieghe (in alto). Il cursore si trascina.
- **40 armoniche** dell'onda bianca.
- **Le copie:** quello che l'uscita fa dell'onda, con i rapporti dell'accordo o i gradi di sfasamento. Trascinando di lato si cambia Shift.
- Quando nessuno suona si vede un'onda di prova con i comandi di adesso. Doppio clic: valori di partenza.

## Suono

- **Slope:** quanta parte del ciclo sale. A 0% e 100% è un dente di sega, a 50% un triangolo.
- **Shape:** la curva delle due pendenze: piatta al centro, dritta a metà corsa, poi tonda e infine doppia.
- **Smooth:** a metà non fa niente; sotto è un passa-basso che segue la nota, sopra ripiega l'onda e aggiunge armoniche. Le pieghe e le curve si addolciscono da sole sulle note acute, per non sporcare il suono: è così anche nel device.
- **Saw, Tri, Pulse, Fold:** quattro forme pronte. *Scatter* sceglie a caso Shape, Slope, Smooth e Shift.
- **Off:** un'onda sola.
- **Chord:** quattro oscillatori in rapporti giusti. *Shift* sceglie fra 21 accordi, *Detune* li scorda, *Width* li allarga.
- **Phase:** quattro copie della stessa onda, sfasate di 6 gradi per ogni passo di Shift, fino a 60. Alcune armoniche si rinforzano e altre spariscono; Width porta le copie ai lati.
- **Octave:** ottave un po' più larghe o più strette, partendo da C3.
- **Voci:** 1, 2, 4 o 8, ognuna con il suo accordo. Con 1 è mono, con legato e glide.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Un accordo in rapporti giusti](img/TideOsc_chord.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Shape, Slope, Smooth, Shift, Detune, Width, Attack, Decay, Pitch e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. In Chord, Shift passa da un accordo all'altro; in Phase scorre continuo. All'inizio ci sono tre collegamenti: Env > Smooth +20%, A 1 > Slope +15% e A 3 > Shape +10%, con A su Drunk.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_TideOsc`.

- **Modulazioni:** Mod env e LFO sono caselle della griglia.
- **Accordi:** fino a 8 note da 4 oscillatori, invece di 4 note.
- **Frequenza:** il motore lavora sempre a 48 kHz e poi passa a quella della DAW. Nel device segue Live, e il filtro di Smooth cambia un po' con lei.
- **Cambio di uscita:** passando fra Off, Chord e Phase le note tenute si abbassano per qualche millisecondo e continuano. Nel device accendere o spegnere Chord le ferma.
- **Inviluppi:** riscritti, le curve possono essere un po' diverse.
- **Volume:** tante voci forti insieme trovano un tetto morbido invece di superare 0 dB.
- **In più:** Scatter e Bend regolabile. All'inizio l'uscita è Phase, invece di Off.
- **Snapshot:** solo 8.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `libs/tides2` | la rampa, codice MIT di Emilie Gillet nella versione a 64 bit di Volker Böhm, con le quattro copie sfasate di `cex.tide4~` |
| `dsp/tideosc/Model.*` | un oscillatore a 48 kHz, separato dal resto del progetto |
| `dsp/tideosc/Synth.h` | voci, accordi, fasi, stereo |
| `dsp/common/Rate.h` | passaggio da 48 kHz alla frequenza della DAW |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/tideosc/Processor.*`, `Editor.*` | parametri e schermo |

Questo non è un prodotto Mutable Instruments.

## Prove (25/12/2026)

- **Motore contro Max** (22 casi a 44,1 kHz con `cex.tide4~`: note da 55 a 7000 Hz, tutti e tre i comandi, quattro copie sfasate, comandi in movimento): 21 casi coincidono, con uno scarto sotto -100 dB. A 7000 Hz lo scarto è -49 dB.
- **`tideosc_test`:** 27 posizioni dei tre comandi con lo stesso volume a 44,1, 48, 96 e 192 kHz; altezza a sei frequenze, i rapporti di dieci accordi, Octave, Detune e Width, le armoniche della somma in Phase, cambi di uscita e di Shift mentre suona, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** circa 2% di un core con 4 note, 6% con 8 note e due modulatori, 7% con 8 accordi. A 192 kHz: circa 5%, 14% e 15%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
