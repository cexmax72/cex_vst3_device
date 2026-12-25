# Cex HarmOsc

Synth additivo: sedici armoniche, e due dossi che decidono quali si sentono. Un secondo suono, *Perm*, usa gli stessi livelli in ordine rimescolato. Ha le modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Spectrum Bench**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Lo spettro con i due dossi, i fili di Shuffle, le quattro uscite](img/HarmOsc_bench.png)

## Schermo

- **Main:** una barra per armonica, con il suo numero, e i due dossi tratteggiati sopra. Si vede la nota che suona adesso, con le modulazioni; i cerchi 1 e 2 sono le manopole. Si trascinano di lato, il primo nella fascia in alto e il secondo in quella sotto. Più in basso, trascinando in verticale, si cambia Shape.
- **I fili:** ogni armonica di Perm prende il livello di un'altra. Un clic rimescola.
- **Perm:** le stesse barre al nuovo posto.
- **A destra:** le quattro uscite, ognuna con la sua onda e il suo livello da trascinare, e sotto la somma.
- Doppio clic: valori di partenza.

## Suono

- **Odd, All, Oct:** armoniche dispari, tutte, oppure solo le ottave (12).
- **Bump 1 e Bump 2:** il centro dei dossi, dalla fondamentale all'armonica più alta. Il primo è stretto, il secondo è largo il doppio e alto la metà.
- **Shape:** a sinistra due dossi, più larghi verso il centro; a destra due buche, cioè suona tutto il resto.
- **Quality:** Hi, Mid e Lo. La sinusoide di partenza ha 1024, 64 o 16 punti: meno punti, più armoniche aggiunte.
- **Main, Perm, 1-bit, Sub:** il suono, quello rimescolato, il solo segno di Main, e una quadra un'ottava sotto.
- **Shuffle:** rimescola a mano. Con *auto* lo fa a ogni nota oppure a tempo, da 1/1 a 1/16. Il passaggio dura pochi millisecondi e non fa clic. Il rimescolamento scelto si salva con il progetto e con gli snapshot, e si può automatizzare.
- **Orbit e Walk:** muovono i due dossi. Orbit li fa girare; Walk sceglie una meta a caso a ogni giro, diversa per ogni voce. *Speed* sono i giri al secondo; con *Sync* diventa *Lap*, la durata del giro in divisioni di tempo.
- **Width:** porta Main a sinistra e Perm a destra. 1-bit e Sub restano al centro.
- **Copie:** una o due. *Detune* le scorda; la seconda ha i lati scambiati.
- **Octave:** ottave un po' più larghe o più strette, partendo da C3.
- **Voci:** 1, 2, 4 o 8. Con 1 è mono, con legato e glide.
- **Scatter:** sceglie a caso dossi, Shape, armoniche e rimescolamento.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Shape a destra: due buche](img/HarmOsc_holes.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Bump 1, Bump 2, Shape, Main, Perm, 1-bit, Sub, Width, Pitch e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. All'inizio ci sono tre collegamenti: Env > Bump 2 +25%, A 1 > Bump 1 +15% e A 3 > Shape +10%, con A su Drunk.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_HarmOsc`.

- **Shuffle:** con auto su Off o a tempo tutte le voci hanno lo stesso rimescolamento; con Note ogni nota ha il suo. A tempo dipende solo dalla posizione nel brano, quindi si ripete uguale. Nel device ogni voce tira a sorte per conto suo, e il risultato non si salva.
- **Passaggio di Shuffle:** i livelli scorrono al posto nuovo. Nel device Perm si abbassa per qualche millisecondo.
- **Modo Octaves:** nell'originale una tredicesima armonica, che non si sente, conta nel volume, e Perm può prendere livelli di armoniche che non esistono. Qui le armoniche sono dodici in tutti e due i conti.
- **Modulazioni:** Env>B1 ed Env>B2 sono caselle della griglia. Orbit e Walk restano comandi a sé, e il giro è lo stesso per tutte le voci.
- **Valori di partenza:** Main al 40%, Width al 60%, Orbit al 20% e Shuffle a ogni nota, per sentire subito i due suoni.
- **1-bit e Sub:** gli scatti sono addolciti, quindi sporcano meno le note acute.
- **Frequenza:** il motore lavora sempre a 48 kHz e poi passa a quella della DAW. L'altezza non è più arrotondata.
- **Voci:** fino a 8 note, anche con due copie.
- **Inviluppi:** riscritti, le curve possono essere un po' diverse.
- **Volume:** tante voci forti insieme trovano un tetto morbido invece di superare 0 dB.
- **In più:** Scatter e Bend regolabile. **Snapshot:** solo 8.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/harmosc/Model.h` | un oscillatore a 48 kHz: algoritmo di `tides/generator.cc` nella versione di Matthias Puech (MIT), riscritto in virgola mobile |
| `dsp/harmosc/Synth.h` | voci, Orbit, Walk, Shuffle, copie, stereo |
| `dsp/common/Rate.h` | passaggio da 48 kHz alla frequenza della DAW |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/harmosc/Processor.*`, `Editor.*` | parametri e schermo |

Questo non è un prodotto Mutable Instruments.

## Prove (25/12/2026)

- **Motore contro Max** (22 casi a 44,1 kHz con `vb.mi.twobumps~`: i tre modi, le tre qualità, note da 55 a 1760 Hz, dossi e Shape fermi e in movimento). L'onda di Main coincide in tutti, con uno scarto fra -32 e -60 dB: l'originale lavora con numeri interi e arrotonda. Sub è uguale, 1-bit è diverso al massimo nell'1,4% dei campioni. In Perm l'ordine è casuale: nei modi Odd e All i livelli delle armoniche sono gli stessi, tranne vicino al limite della frequenza di campionamento, dove dipendono dall'ordine. In Octaves sono diversi apposta.
- **`harmosc_test`:** 27 posizioni dei dossi con lo stesso volume a 44,1, 48, 96 e 192 kHz; altezza a sei frequenze, i tre modi, le buche, Quality, i livelli di Perm uno per uno, Shuffle senza clic e a tempo, Orbit, Walk, Sync, Detune, Width, Octave, Sub, 1-bit, cambi mentre suona, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** circa 3% di un core con 4 note, 5% con 8 note e due modulatori, 7-9% con 8 note e due copie. A 192 kHz: circa 5%, 9% e 10-12%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
