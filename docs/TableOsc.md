# Cex TableOsc

Oscillatore a tabelle: 64 forme d'onda in fila, da attraversare con Position. È il primo strumento della serie, e porta le modulazioni interne che avranno anche gli altri. VST3 e CLAP, interfaccia **Table Map**. Versione 1.0.0, 24/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![La tabella e la griglia delle modulazioni](img/TableOsc_table.png)

## Suono

- **Schermo a sinistra:** le 64 forme in prospettiva. Ogni nota ha la sua linea colorata, con il nome; il cerchio è Position e si trascina. In alto, la forma dopo il Warp.
- **Table:** quattro banchi pronti (Basic, Harm, Form, PWM) e User, per un WAV caricato o trascinato sulla finestra. Vale un ciclo solo di qualunque lunghezza, oppure fotogrammi da 2048 campioni: se sono più di 64 ne prende 64 distribuiti. Il file si salva nel progetto.
- **Stretch** allontana le armoniche, **Smear** le sparge; Reset rimette a zero tutti e due. **Fade** è la dissolvenza quando cambia il banco.
- **Warp:** FM, PW, Sync o Fold, con Amount. Ratio vale per FM.
- **Unison:** 1, 2 o 4 copie, con Detune, Width e Offset di posizione.
- **Voices:** 1, 2, 4 o 8. Con 1 è monofonico legato: lasciando l'ultima nota torna quella ancora tenuta.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono anche i collegamenti e i modulatori, ma non i punti di Keyframe né il WAV.

## Modulazioni

Dodici sorgenti in riga, nove comandi in colonna, al massimo **otto collegamenti**.

- **Collegare:** si trascina un'uscita (A 1, LFO, Vel…) su una manopola o su una colonna della griglia, oppure si clicca una casella vuota. Si parte da +30%.
- **Quantità:** si trascina la casella, da -100% a +100%. Doppio clic per togliere. Su Pitch il 100% vale 24 semitoni, su Level 54 dB.
- **Anelli** attorno alle manopole: fin dove può arrivare ogni collegamento. Il punto bianco è il valore di adesso.
- **Sorgenti:** Env e LFO, Mod A e Mod B con quattro uscite ciascuno, velocity e rotella.
- **Free / Note:** con Free il modulatore è uno per tutte le note; con Note ogni voce ha il suo, che riparte con la nota.
- **Sync** segue il tempo della DAW, anche da ferma. Euclid è sempre a tempo.

Mod A e Mod B usano uno di cinque motori. **Edit** apre l'editor al posto della tabella.

| Motore | Cosa fa | Nell'editor |
|---|---|---|
| **Tide** | onde e inviluppi di forma variabile | ciclo AD, Loop o AR; uscite Gates, Ampl, Phase, Freq |
| **Drunk** | casuale che cammina | Freeze, Width, Breath |
| **Segment** | fino a 6 segmenti | tipo, Loop, tempo o livello, curva |
| **Keyframe** | dissolvenze fra punti salvati, o quattro onde (Poly LFO) | punti da trascinare; curva e Response per ogni uscita; Manual, Loop, Step |
| **Euclid** | quattro ritmi | Rate, Steps, Fill, Rotate, Shape, Chance, Length, Attack |

![Segment](img/TableOsc_segment.png)
![Keyframe](img/TableOsc_keyframe.png)
![Euclid](img/TableOsc_euclid.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_TableOsc`; i modulatori vengono dai device `cex_mod_*`.

- Oscillatore e tabelle sono gli stessi.
- **Collegamenti:** Env>Pos, LFO>Pos e quelli del Warp sono diventati caselle della griglia.
- **Voci:** fino a 8.
- **Inviluppi:** scritti di nuovo, con attacco lineare e discesa esponenziale. Le curve possono essere un po' diverse da quelle del device.
- **Modulatori:** si aggiornano ogni 16 campioni (3000 volte al secondo a 48 kHz), con i passaggi smussati.
- **Lasciati fuori**, per non affollare il pannello: le funzioni a segmento singolo di Segments, Trigger di Keyframer, Link, Swing e Smooth di Euclid, le regolazioni fini di Evolve e Breath.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri del suono sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/tableosc/tableosc.genexpr`, `TableOscEngine.h` | il motore del device, tradotto con `tools/genexpr2cpp.js` |
| `dsp/tableosc/Tables.h` | i banchi, il WAV, Stretch e Smear |
| `dsp/tableosc/Synth.h` | i comandi e i collegamenti di questo strumento |
| `dsp/mod/Voices.h` | voci, inviluppo, mono legato: comune a tutti gli instrument |
| `dsp/mod/Modulators.h` | le modulazioni interne, comuni a tutti gli instrument |
| `dsp/mod/Tide.h`, `Drunk.h` | i due motori riscritti in C++ |
| `dsp/mod/*Engine.h` | Segments, Keyframer ed Euclid, tradotti con `tools/mod_engines.js` |
| `plugins/common/ModParams.h` | i parametri delle modulazioni, comuni a tutti gli instrument |
| `plugins/common/Instrument.h`, `ModPanel.*` | MIDI, tempo, stato, griglia ed editor: comuni a tutti gli instrument |
| `plugins/tableosc/Processor.*`, `Editor.*` | parametri, stato e pannello |

La tabella nuova si calcola fuori dal thread audio, nel banco che non sta suonando.

## Prove (24/12/2026)

- **Motore contro Max**, a 44,1 kHz (`tools/max_compare.js`): quattro casi con FM, PW, Sync e Fold, sotto -160 dB. Le tabelle sono identiche a quelle dello script del device.
- **Modulatori contro Max:** Euclid e Poly LFO identici. Segment e Keyframe a tempo coincidono, salvo un campione di anticipo o ritardo in qualche ripartenza. Il confronto è sui motori originali, non sulla versione a passi di 16 campioni. Tide e Drunk non sono stati confrontati con i device.
- **`tableosc_test`:** altezza a tre frequenze, aliasing sotto -120 dB, stesso suono con blocchi da 1 a 1000 campioni, voci, legato, pedale, bend, collegamenti, tempo, cambi di banco mentre suona, WAV, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati sui comandi e sugli editor.
- **Carico a 48 kHz:** 2% di un core con 4 note; 18% con 8 note, 4 copie, Sync e due modulatori. A 192 kHz: 14% e 66%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; le finestre per scegliere il file; la finestra del CLAP.
