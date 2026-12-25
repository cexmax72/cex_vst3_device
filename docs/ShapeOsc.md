# Cex ShapeOsc

Synth con 48 oscillatori diversi, tutti con gli stessi due comandi: *Timbre* e *Color*. Ci sono scale, accordi e le modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Shape Atlas**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![La mappa dei 48 modelli, l'onda e lo spettro](img/ShapeOsc_atlas.png)

## Schermo

- **La mappa:** i 48 modelli con la loro onda, presa a metà corsa dei due comandi. Il colore del nome è la famiglia: analog, triple, digital, formant, fm, physical, drum, wave, noise. Un clic sceglie. Il bordo bianco indica i modelli che stanno suonando, anche quelli scelti da una modulazione.
- **L'onda:** quella dell'ultima nota, dopo Rate e Bits. Il punto si trascina: di lato Timbre, in alto Color. Il puntino rosa è il valore con le modulazioni. Quando nessuno suona si vede un C3 di prova, calcolato con i comandi di adesso.
- **Lo spettro** della stessa onda, da 40 Hz a 16 kHz.
- Doppio clic sull'onda: valori di partenza.

## Suono

- **Modelli:** sotto Timbre e Color è scritto che cosa fanno nel modello scelto. Le frecce passano al modello vicino, *Scatter* sceglie a caso modello, Timbre e Color.
- **Drift:** ogni oscillatore va lentamente fuori intonazione per conto suo, fino a quasi 2 semitoni a 15.
- **Scale e Root:** ogni altezza va sul grado più vicino della scala, anche con glide, bend e modulazioni. Le scale sono 48.
- **Octave:** ottave un po' più larghe o più strette, partendo da C3. Senza scala.
- **Chord:** ogni nota diventa un accordo di 2, 3 o 4 oscillatori, fra 14 tipi. Con una scala l'accordo ne segue i gradi. *Detune* scorda gli oscillatori, *Width* li allarga in stereo; con una scala Detune quasi non si sente, perché le altezze tornano sui gradi.
- **ADSR, Strike, Drone:** con ADSR contano tasto e inviluppo. Con Strike il volume si apre subito e il modello si spegne da solo: è adatto a corde, campane e percussioni. Con Drone le note restano anche senza tasto, dalla prima in poi; si fermano cambiando modo o con All Notes Off.
- **Rate e Bits:** meno campioni al secondo e meno bit, voce per voce. In cima alla corsa non fanno niente.
- **Voci:** 1, 2, 4 o 8, ognuna con il suo accordo. Con 1 è mono, con legato e glide.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Una campana in modo Strike](img/ShapeOsc_bell.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Model, Timbre, Color, Pitch, Decay, Rate, Bits, Detune, Width e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. Model cambia anche a nota tenuta. All'inizio ci sono tre collegamenti: Env > Timbre +20%, A 1 > Timbre +15% e A 3 > Color +15%, con A su Drunk.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_ShapeOsc`.

- **Modulazioni:** LFO, Pitch Env, Env›T ed Env›C sono caselle della griglia.
- **Accordi:** fino a 8 note da 4 oscillatori. Nel device accordi e note si dividono 8 voci.
- **Rate e Bits** lavorano su ogni voce, non sulla somma. Bits arrotonda al valore più vicino invece che sempre in giù, così il silenzio resta silenzio.
- **Drift** si sente da subito: nel device parte da zero e ci mette circa un minuto a muoversi.
- **Drone** parte dalla prima nota; nel device suonano subito tutte le voci.
- **Inviluppi:** riscritti, le curve possono essere un po' diverse.
- **Volume:** tante voci forti insieme trovano un tetto morbido invece di superare 0 dB.
- **In più:** Scatter e Bend regolabile.
- **Snapshot:** solo 8.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `libs/braids` | i 48 modelli, codice MIT di Emilie Gillet nella versione a 64 bit di Volker Böhm |
| `dsp/shapeosc/Model.*` | un oscillatore a 96 kHz, separato dal resto del progetto |
| `dsp/shapeosc/Synth.h` | voci, accordi, scale, Drift, Rate e Bits |
| `dsp/common/Rate.h` | passaggio da 96 kHz alla frequenza della DAW |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/shapeosc/Processor.*`, `Editor.*` | parametri e schermo |

Questo non è un prodotto Mutable Instruments.

## Prove (25/12/2026)

- **Motore contro Max** (98 casi a 44,1 kHz: i 48 modelli con due note e due posizioni dei comandi, più due con una scala): 65 casi coincidono, con uno scarto da -27 dB in giù; quello che resta viene in gran parte dal filtro di ricampionamento, diverso dal nostro. Gli altri 33 usano numeri casuali, diversi a ogni avvio, o un colpo che cade a cavallo di un blocco: lì ho confrontato lo spettro con dieci avvii del nostro motore. Quasi sempre Max sta dentro la loro variabilità; negli altri casi la distanza è comunque sotto 1 dB.
- **`shapeosc_test`:** i 48 modelli suonano, si spengono e hanno lo stesso volume a 44,1, 48, 96 e 192 kHz; altezza a sei frequenze, pulizia del ricampionamento, i tre modi, scale e accordi, Octave, Detune, Drift, Rate e Bits, due copie insieme, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** circa 2% di un core con 4 note, 4% con 8 note e due modulatori, 8% con 8 accordi da 4 oscillatori. A 192 kHz: circa 4%, 9% e 11%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
