# Cex Conductor

Compone da solo musica lenta a cinque parti: melodia, basso, accordi, note leggere (Ghost) e percussioni, su accordi che cambiano. Manda note e controller MIDI agli strumenti. Riunisce i device Conductor e Part: una copia dirige, altre copie possono seguirla. VST3 e CLAP, interfaccia **Full Score**. Versione 1.0.0, 26/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![La partitura: due battute passate e dieci che verranno](img/Conductor.png)

## Come si collega

- **Una copia sola:** manda tutte le parti, ognuna sul suo canale (1 Melody, 2 Bass, 3 Chords, 4 Ghost, 10 Perc). È la via comoda in Bitwig, dove ogni traccia può ascoltare un canale.
- **Più copie:** una resta su *conducts link 1*; le altre, su altre tracce, si mettono su *follows link 1* e scelgono una parte in *sends …*. Ci sono quattro link, quindi fino a quattro direttori.
- **Live** non accetta VST3 come effetti MIDI: ogni copia va su una sua traccia MIDI; sulla traccia dello strumento si sceglie in *MIDI From* la traccia della copia e, sotto, il plug-in; *Monitor* su *In*.
- **Il link funziona solo se la DAW tiene le copie nello stesso processo.** In Bitwig dipende dall'impostazione per l'isolamento dei plug-in. Se chi segue scrive "no copy conducts link 1", le copie non si vedono: si usa allora una copia sola.
- **Con Sync spento** le copie collegate vanno a tempo con l'orologio del computer: meno precise che con la DAW.
- **Listen** fa sentire suoni semplici, senza collegare niente.

## Schermo

- **La linea bianca** è adesso. A destra ci sono le battute che verranno, già composte: girando una manopola cambia solo quella parte.
- **In alto gli accordi.** Clic su un accordo che viene: parte subito. Una linea arancione segna un cambio di tonalità.
- **Cinque corsie**, una per parte; le percussioni hanno quattro righe (cassa, rullante, charleston chiuso e aperto).
- **Tratteggio arancione:** un silenzio.
- **Barre a destra:** la densità di ogni parte, da trascinare. Il segno bianco è il valore dove l'ha portata Evolve.
- **Chi segue** mostra solo quello che riceve: il futuro lo conosce chi dirige.

## Comandi, pagina Compose

- **Harmony.** Tonica e scala di partenza (15 scale), progressione (*Classic, Pedal, Falling, Rising, Wander*), tipo di accordo (*Color, Triad, Seventh, Sus, Quartal, Open 5ths, Cluster, Drone*), **Color** (note aggiunte), durata dell'accordo da mezza battuta a 16. **Auto Key** cambia tonica ogni 20-40 secondi e scala ogni 80-120; sotto c'è scritto quale verrà e fra quanto. **Next chord**, **New key** e i quattro accordi agiscono subito.
- **Parts.** Per ogni parte: acceso, densità, velocity, ottava, canale.
- **Flow.** **Density** di tutto; **Evolve**, quanto densità, colore e durate cambiano da soli; **Breath**, quanto spesso tutto tace per qualche secondo; **Drift**, irregolarità delle percussioni; **Length**; **Human**, piccoli ritardi. **Melody** ha dodici modi. **Breathe** fa un silenzio adesso, o lo interrompe.
- **Clock e uscita.** Sync, passo (1/4, 1/8, 1/16), Tempo quando Sync è spento, Listen, Play, ruolo e parti mandate.
- **Snapshot:** 16. Clic: richiama, o salva in uno vuoto. Maiusc+clic: salva. Alt+clic: svuota. Non toccano orologio, ruolo e canali.
- **Clip MIDI:** da 4 a 128 battute, a partire dalla prossima. *All* trascina un file per parte, gli altri riquadri una parte sola. **New take**: stessi comandi, altra musica.

## Comandi, pagina Controllers

![LFO, Random, inviluppo e gli otto controller](img/Conductor_controllers.png)

Otto movimenti mandati come controller MIDI (CC), ognuno con numero, canale e profondità; sotto zero va al contrario. Le sorgenti: **LFO**, **Random** (*Walk, Steps, Lorenz*), **Envelope** (parte sulle note di quel canale o a ogni accordo), velocity e altezza dell'ultima nota, **Evolve**, **Breath**, numero dell'accordo. All'inizio sono tutte spente.

## Differenze dai device Max for Live

I device corrispondenti sono `cex_midi_Conductor` e `cex_midi_Part`.

- **Si vede la musica prima di sentirla.**
- **Stessa posizione, stessa musica:** con gli stessi comandi e lo stesso Take, partendo dallo stesso punto si ritrova la stessa esecuzione. Nel device cambia sempre.
- **Mapping:** un plug-in non può muovere i parametri di altri device. Gli otto mapping di Part sono controller MIDI.
- **Scale:** manca *Live*, perché un plug-in non legge la scala del set.
- **Clip:** contengono le battute che stai per sentire, non una versione a parte.
- **In più:** Listen e il canale di ogni parte.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/conductor/Composer.h` | le regole: accordi, cinque parti, silenzi, cambi di tonalità. Copiandolo si compone in anticipo |
| `dsp/conductor/Names.h` | nomi di note, scale e accordi |
| `dsp/conductor/Player.h` | orologio, loop, note precise al campione e suoni di Listen |
| `dsp/conductor/Movers.h` | LFO, Random, inviluppo e controller |
| `plugins/conductor/Processor.*`, `Editor.*` | parametri, collegamento fra copie, clip MIDI e schermo |

## Prove (26/12/2026)

- **Contro lo script del device:** 600 musiche su 600 uguali nota per nota (308.960 eventi, con 612 tasti premuti), in tutte le scale, progressioni, tipi di accordo e modi della melodia. Uguali anche 8521 nomi di accordi su 8521.
- **`conductor_test`:** le note previste sullo schermo sono quelle che suonano, anche in un loop; le clip di 16 battute sono uguali a quello che poi si sente; silenzi, accordi, loop, salti, tre copie collegate, controller, snapshot, stato, valori a caso senza note appese a 44,1, 48, 96 e 192 kHz, clic e trascinamenti simulati.
- **Carico a 48 kHz:** 0,03% di un core, anche con tutto pieno a 240 BPM; 1,9% con Listen.
- **`vst3_check` e `clap_check`:** si caricano, mandano note e conservano lo stato.
- **Da provare a mano:** il link fra copie in Live e in Bitwig, i controller sugli strumenti, le clip trascinate (in Live, più file insieme), Roto-Control, la finestra del CLAP.
