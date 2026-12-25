# Cex Wavetable

Synth con 64 onde disposte su una mappa di 8 per 8. Ogni nota suona un punto fra le quattro onde più vicine, e un percorso fa camminare il punto sulla mappa. Ha le modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Path Unrolled**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Un giro del percorso, le armoniche, la mappa](img/Wavetable_path.png)

## Schermo

- **Il giro srotolato:** 30 onde in fila, dall'inizio (davanti) alla fine del giro. Quella bianca è l'onda che suona adesso, con le modulazioni. Trascinando di lato si cambia Speed, in alto Orbit.
- **24 armoniche lungo il giro:** si vede dove il suono si apre e dove si chiude.
- **La mappa:** le 64 onde del banco, il percorso in viola e le due copie. Il punto si trascina: di lato X, in alto Y.
- **X e Y lungo il giro.** Un clic accende o spegne Snap.
- Quando nessuno suona si vede il giro con i comandi di adesso. Doppio clic: valori di partenza.

## Suono

- **Harm, PWM, Map:** tre banchi da 64 onde.
- **X e Y:** il punto sulla mappa. **Smooth:** a metà non fa niente; sotto è un passa-basso che segue la nota, sopra ripiega l'onda.
- **Wave, Square, 1-bit:** l'onda, una quadra un'ottava sotto, e il solo segno dell'onda, duro e ronzante.
- **Percorso:** cerchio, linea, quadrato, otto, oppure *Walk*, che sceglie una meta nuova a ogni giro. *Orbit* è la grandezza, *Speed* i giri al secondo. *Sync* passa alle divisioni di tempo, *Snap* si ferma solo sulle onde della mappa.
- **Copie:** una o due. *Detune* le scorda, *Width* le allarga, *Offset* le mette in due punti diversi lungo X.
- **Octave:** ottave un po' più larghe o più strette, partendo da C3.
- **Voci:** 1, 2, 4 o 8. Con 1 è mono, con legato e glide.
- **Scatter:** sceglie a caso X, Y, Smooth, Orbit e percorso.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Snap: il percorso si ferma sulle onde](img/Wavetable_snap.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: X, Y, Smooth, Orbit, Speed, Offset, Square, 1-bit, Pitch e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. Con Speed modulato una voce va avanti o resta indietro rispetto alle altre, anche con Sync. All'inizio ci sono tre collegamenti: Env > Y +20%, A 1 > X +15% e A 3 > Smooth +10%, con A su Drunk.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_Wavetable`.

- **Banco Map:** nella tabella originale mancano le ultime sei onde, in alto a destra. Lì il motore originale legge memoria che non è sua, e il suono è imprevedibile. Qui si ripete l'ultima onda valida.
- **Bordi della mappa:** X e Y si fermano ai bordi. Nel motore originale chi esce da un lato rientra da quello opposto.
- **Modulazioni:** Env X ed Env Y sono caselle della griglia. Il percorso resta un comando a sé.
- **Percorso:** il giro è lo stesso per tutte le voci. Solo le mete di Walk sono diverse da voce a voce.
- **Quadra e 1-bit:** gli scatti sono addolciti, quindi sporcano meno le note acute.
- **Frequenza:** il motore lavora sempre a 48 kHz e poi passa a quella della DAW. L'altezza non è più arrotondata.
- **Voci:** fino a 8 note, anche con due copie.
- **Inviluppi:** riscritti, le curve possono essere un po' diverse.
- **Volume:** tante voci forti insieme trovano un tetto morbido invece di superare 0 dB.
- **In più:** Scatter e Bend regolabile. **Snapshot:** solo 8.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/wavetable/Waves.cpp` | le onde e la curva delle pieghe, da `tides/resources.cc` di Emilie Gillet (MIT) |
| `dsp/wavetable/Model.h` | un oscillatore a 48 kHz: algoritmo di `tides/generator.cc` (MIT), riscritto in virgola mobile |
| `dsp/wavetable/Synth.h` | voci, percorso, copie, stereo |
| `dsp/common/Rate.h` | passaggio da 48 kHz alla frequenza della DAW |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/wavetable/Processor.*`, `Editor.*` | parametri e schermo |

Questo non è un prodotto Mutable Instruments.

## Prove (25/12/2026)

- **Motore contro Max** (21 casi a 44,1 kHz con `vb.mi.sheep~`: i tre banchi, note da 110 a 2093 Hz, X, Y e Smooth fermi e in movimento). In 20 casi l'onda coincide, con uno scarto fra -40 e -76 dB: l'originale lavora con numeri interi e arrotonda. Per il confronto si usa la stessa altezza arrotondata del motore originale. Il ventunesimo caso è nell'angolo con le onde mancanti, e lì il suono è diverso apposta.
- **`wavetable_test`:** 27 punti delle tre mappe con lo stesso volume a 44,1, 48, 96 e 192 kHz; altezza a sei frequenze, i cinque percorsi, Snap, Offset, Sync, Detune, Width, Octave, Square, 1-bit, cambi di banco, percorso e copie mentre suona, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** circa 4% di un core con 4 note, 6% con 8 note e due modulatori, 7-10% con 8 note e le pieghe. A 192 kHz: circa 6%, 14% e 15%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
