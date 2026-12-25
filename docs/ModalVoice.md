# Cex ModalVoice

Synth a modelli fisici: un corpo suonato con l'arco, col soffio o con un colpo. Il corpo può essere una barra che diventa campana, una corda, un accordo di corde, uno degli otto materiali, oppure Ominous, che è sintesi FM. Ci sono le modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Partial Chart**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![I parziali della campana da chiesa e lo spettro della nota](img/ModalVoice_chart.png)

## Schermo

- **Il grafico:** ogni linea è un parziale, più luminosa se è più forte. Da sinistra a destra ci sono le frequenze, da 60 Hz a 12 kHz; in alto e in basso i valori di Geometry. Si vede prima dove porta il comando.
- **La riga bianca** è il valore di adesso, con le modulazioni. I punti rosa sono i parziali dell'ultima nota, grandi quanto si sentono davvero.
- **Trascinando in verticale** si muove Geometry, oppure Inharm quando c'è un materiale. Con Strings le righe sono gli 11 accordi. Ominous non ha linee: il grafico fa suonare il motore di nascosto per 31 valori di Geometry, e si riempie in circa un secondo.
- **I materiali**, con il tempo che impiegano a spegnersi. Un clic sceglie, *Geometry* torna al corpo normale.
- **Damping, bright e position** si trascinano anche qui.
- **now:** lo spettro dell'ultima nota.
- Per String e Strings livelli e durate del grafico sono indicativi.

## Suono

- **Bow, Blow, Strike:** quanto arco, quanto soffio e quanto colpo. *Contour* è la loro durata: corto, poi scende e resta, infine tiene. Sotto è scritto in che zona sei.
- **Bow T, Blow T, Strike T:** il timbro dei tre. *Flow* è il tipo di soffio, *Mallet* il tipo di colpo: campioni, mazzuolo, plettro, particelle.
- **WAV:** un file audio che colpisce il corpo a ogni nota, insieme a Strike. Si carica col tasto o lasciandolo sul pannello. Conta il primo pezzo che suona, fino a 4 secondi, in mono. Resta nel progetto, ma non negli snapshot.
- **Bright, Damping, Position:** quanti acuti, quanto a lungo suona, dove si colpisce.
- **Materiali:** valgono con Modal. *Inharm* avvicina o allontana i parziali; *Buzz* è il ronzio della tromba marina.
- **Space:** larghezza e riverbero, uno per ogni voce. *Freeze* lo blocca: la nota resta anche senza tasto.
- **Scatter:** sceglie a caso colpo, corpo e materiale.
- **Un altro corpo** arriva con la prossima nota.
- **Voci:** 1, 2, 4 o 8. Con 1 è mono e ogni nota colpisce di nuovo; con Glide l'altezza scivola.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Strings: gli undici accordi](img/ModalVoice_strings.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Bow, Blow, Strike, Strike T, Geometry, Bright, Damping, Position, Pitch e Level. Con un materiale la colonna Geometry muove Inharm. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. All'inizio ci sono tre collegamenti: A 1 > Geometry +8%, A 3 > Position +15% e Vel > Bright +15%, con A su Drunk.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_ModalVoice`.

- **Modulazioni:** i tre LFO su Geometry, Position e Bright sono caselle della griglia.
- **Frequenza:** il motore lavora sempre a 48 kHz, quindi una nota dura uguale a ogni frequenza della DAW. Nel device segue quella di Live.
- **Voci:** fino a 8 invece di 4.
- **Volume:** tante voci forti insieme trovano un tetto morbido invece di superare 0 dB.
- **Note lunghe:** un minuto dopo il tasto si spengono comunque, tranne con Freeze.
- **In più:** Scatter e Bend regolabile. **In meno:** il comando unico Timbre.
- **Snapshot:** 8 invece di 32.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `libs/elements` | eccitatori, corpi e riverbero, codice MIT di Emilie Gillet nella versione a 64 bit di Volker Böhm, con i materiali aggiunti da noi |
| `dsp/modalvoice/Model.*` | una voce a 48 kHz, separata dal resto del progetto |
| `dsp/modalvoice/Synth.h` | voci, colpi ripetuti, WAV, Freeze |
| `dsp/modalvoice/Partials.h` | i parziali del grafico, dalle formule del motore |
| `dsp/common/Rate.h` | passaggio da 48 kHz alla frequenza della DAW |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/modalvoice/Processor.*`, `Editor.*` | parametri e schermo |

Questo non è un prodotto Mutable Instruments.

## Prove (25/12/2026)

- **Motore contro Max** (29 casi a 44,1 kHz contro l'external del device). Quindici coincidono, con uno scarto da -38 dB in giù e in gran parte sotto -100 dB. Sei hanno livello e spettro uguali entro 0,2 dB, ma l'onda si scosta di più (da -11 a -34 dB). Due hanno il riverbero alto, che parte da valori a caso: il livello è uguale, lo spettro dista circa 1,5 dB. Gli altri sei usano rumore: ripetuti cinque volte in Max e ventiquattro da noi, lo spettro medio dista meno di 1 dB in cinque casi e 1,7 dB in uno.
- **`modalvoice_test`:** corpi, materiali ed eccitatori con lo stesso volume a 44,1, 48, 96 e 192 kHz; altezza a sei frequenze; i primi parziali sono dove li mette il grafico; Damping, Contour, Freeze, colpi ripetuti, WAV, cambio di corpo, due copie insieme, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** circa 4-6% di un core con 4 note, 10-12% con 8 note, 22% con 8 note di Ominous. A 192 kHz: circa 7-9%, 15-19% e 27%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
