# Cex RandomSeq

Ritmi e note a caso per tre voci, con una memoria (Déjà vu) che li fa tornare: si passa da note sempre nuove a un loop che si ripete, con tutte le vie di mezzo. Manda note MIDI a un altro strumento. VST3 e CLAP, interfaccia **Event Roll**. Versione 1.0.0, 26/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![A sinistra le note suonate, a destra i prossimi passi](img/RandomSeq.png)

## Come si collega

- **Bitwig:** nella catena, prima dello strumento.
- **Live:** non accetta VST3 come effetti MIDI. Il plug-in va su una sua traccia MIDI; su un'altra traccia, con lo strumento, si sceglie in *MIDI From* la traccia di Cex RandomSeq e, sotto, il plug-in; *Monitor* su *In*. In Live resta più comodo il device Max for Live.
- **Listen** fa sentire un suono semplice, senza collegare niente.

## Schermo

- **A sinistra di *now*:** gli ultimi 24 passi, come sono stati suonati. **A destra:** i prossimi 12, già calcolati. Se si gira una manopola cambiano subito, prima di sentirli.
- **Clic a destra:** altri numeri nella memoria, quindi altre note (e con i primi tre ritmi anche un altro ritmo).
- **Riga sottile sotto le note:** arancione un passo nuovo, verde uno che torna dal loop, azzurro un salto dentro il loop.
- **Graffa verde:** si trascina per scegliere da 1 a 24 passi; la scritta sotto si trascina in una traccia, come clip MIDI.

## Comandi

- **T, ritmo.** La voce 1 suona i colpi, la voce 3 le pause, la voce 2 tutti i passi.
  - *Coin*, *Divide*, *Pattern*: moneta, divisioni e pattern da 8 passi, regolati da **T Bias** e **Jitter**.
  - *Euclid*, *Sieve*, *Necklace*, *De Bruijn*, *Partition*, *Markov*, *Composition*: pattern regolati da **Fill**, **Steps**, **Rotate** e **New pattern**. Seguono la posizione nel brano.
  - Solo per *Composition*: durate permesse nella somma, **Hits** (quanti colpi) e **Walk** (che cosa succede a ogni ciclo).
  - **Sync** segue la DAW con la durata di **Clock**; spento, va da solo a **Rate**. Range divide o moltiplica per 4.
- **Déjà vu.** **Amount:** a sinistra passi nuovi, in mezzo sempre lo stesso loop, a destra salti dentro il loop. **Length:** quanti passi ha. **Lock** lo ferma. **Rhythm** e **Notes** scelgono che cosa usa la memoria.
- **X, note.** **Spread** quanto le note si allontanano da **X Bias**; *Ident*, *Bump* e *Tilt* danno alle tre voci regole uguali, opposte o graduate. **Scale fit:** sotto metà qualsiasi semitono, sopra la scala, più su solo le sue note principali. La tastiera mostra le note permesse.
- **Uscita.** Melodia o batteria (C1, D1, F#1), voci, Octave, **Y to Vel** (un'onda lenta a caso muove la velocity), canale, Listen e Play.
- **Snapshot:** 16. Clic: richiama, o salva in uno vuoto. Maiusc+clic: salva. Alt+clic: svuota. Non toccano Play, Sync, Channel e Listen.
- **Clip MIDI:** le ultime 2 o 8 battute intere che si sono sentite.

La memoria si salva nel progetto: un loop bloccato torna uguale.

![Euclid, 5 colpi su 16, con il loop bloccato](img/RandomSeq_euclid.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_midi_RandomSeq`.

- **Scala:** Root e Scale si scelgono nel plug-in, che non legge quelle di Live: 13 scale comuni più Gamelan, Bhairav e Shree.
- **Scale fit** è *Steps* del device, con un altro nome per non confonderlo con i passi del pattern. Alzandolo restano solo le note principali anche con le scale comuni.
- **Sotto metà di Scale fit** nel modulo la nota scivola verso quella nuova; qui parte subito da quella nuova, perché una nota MIDI non scivola.
- **Coin e Pattern:** nel modulo un colpo suona un passo dopo che è stato deciso; qui suona nel suo passo. Il ritmo è lo stesso.
- **Snapshot:** 16 invece di 40.
- **In più:** Play, Channel, Listen, i prossimi passi sullo schermo e le clip.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/randomseq/Patterns.h` | i sette ritmi a pattern |
| `dsp/randomseq/Chance.h` | caso, memoria, divisioni, note e scala |
| `dsp/randomseq/Tables.h` | distribuzioni |
| `dsp/randomseq/Player.h` | orologio e note precise al campione |
| `plugins/randomseq/Processor.*`, `Editor.*` | parametri, note in uscita, clip MIDI e schermo |

## Prove (26/12/2026)

- **Contro lo script del device:** 1400 pattern su 1400 uguali, con tutti e sette i modelli.
- **Contro il codice originale del modulo**, compilato a parte con lo stesso seme: in otto situazioni (Coin, Divide e Pattern, con salti, loop e Jitter) stesse voci e stesse note, tempi entro 3,3 millesimi di passo. Dove Scale fit è sotto metà si confrontano solo i tempi. I casi di Divide usano un loop fermo, perché lì l'originale estrae i numeri in un altro ordine. La velocity (Y) non è confrontata.
- **`randomseq_test`:** griglia, loop, salti, Jitter, passi previsti uguali a quelli suonati con tutti e dieci i ritmi, canale, snapshot, stato, clip uguali a quello che si è sentito, valori a caso senza note appese a 44,1, 48, 96 e 192 kHz, clic e trascinamenti simulati.
- **Carico a 48 kHz:** 0,02% di un core; 0,9% con Listen e *Divide* molto fitto a 240 BPM.
- **`vst3_check` e `clap_check`:** si caricano, mandano note e conservano lo stato.
- **Da provare a mano:** il collegamento a uno strumento in Live e Bitwig, le clip trascinate, Roto-Control, la finestra del CLAP.
