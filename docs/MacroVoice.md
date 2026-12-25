# Cex MacroVoice

Synth con 24 modelli di sintesi, dal virtual analog alle percussioni, tutti con gli stessi tre comandi: Harmonics, Timbre e Morph. Ha le stesse modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Strike Scope**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![I modelli, le due uscite e il colpo](img/MacroVoice_strike.png)

## Schermo

- **I 24 modelli:** un clic sceglie. Il segno verde è per quelli intonati, arancione per rumori e percussioni, azzurro per il secondo banco. Il bordo bianco indica un modello che sta suonando, scelto da una modulazione.
- **Out** e **aux:** le due uscite del modello, con onda e spettro (da 40 Hz a 16 kHz). Il cursore sotto passa dall'una all'altra; il punto rosa è il valore modulato.
- **Il colpo:** i primi due secondi di una nota. In verde il volume, in viola, arancione e azzurro quanto l'inviluppo interno muove altezza (*FM*), Timbre (*T*) e Morph (*M*): i tre punti si trascinano in su e in giù. *Decay* si trascina di lato. La riga rosa è il tempo della nota che suona.
- Quando nessuno suona si vede una nota di prova, un C2, calcolata con i comandi di adesso.
- Doppio clic su un comando: valore di partenza.

## Suono

- **Harmonics, Timbre, Morph:** sotto ogni manopola è scritto che cosa fa nel modello scelto.
- **Envelope amounts:** quanto l'inviluppo interno muove altezza, Timbre e Morph. Con *Chiptune*, Timbre regola invece il suo inviluppo di volume.
- **Ping:** la nota suona da sola e si spegne secondo *Decay*. **Hold:** dura quanto il tasto, poi scende secondo *Decay*. I tre banchi 6-op seguono sempre i propri inviluppi e *Chiptune* il suo.
- **Colour:** come si spegne il suono: a 0% perde volume e brillantezza insieme, a 100% quasi solo volume.
- **Velo** agisce sul volume. In Hold passa da un compressore, quindi si sente meno.
- **Scatter:** Harmonics, Timbre e Morph a caso.
- **Voci:** 1, 2, 4 o 8. Con 1 è mono, e ogni nota fa ripartire il colpo.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Grancassa in Ping](img/MacroVoice_ping.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Model, Harmonics, Timbre, Morph, Pitch, FM env, Decay, Colour, Out/Aux e Level. Il 100% vale tutta la corsa della manopola (per FM env metà); su Pitch 24 semitoni, su Level 54 dB. **Model** si aggiorna solo a ogni nota nuova. All'inizio ci sono tre collegamenti: A 1 > Harmonics +15%, LFO > Timbre +10% e A 3 > Morph +20%, con A su Drunk.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_MacroVoice`.

- **Modulazioni:** griglia e modulatori interni; il device non li ha tutti.
- **Chiptune** senza inviluppo suonava senza fine: ora, lasciato il tasto, scende secondo Decay.
- **Wavetable:** corretto un errore del codice originale con i comandi al 100%.
- **Frequenze alte:** a 88,2 kHz e oltre i modelli girano a 44,1 o 48 kHz e poi vengono ricampionati, quindi suonano uguali.
- **Volume:** otto voci forti insieme trovano un tetto morbido invece di superare 0 dB.
- **In più:** Fine, Scatter e la corsa del pitch bend.
- **Snapshot:** solo 8.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri del suono sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `libs/plaits` | i 24 modelli, codice MIT di Emilie Gillet nella versione a 64 bit di Volker Böhm; le nostre modifiche sono elencate nel [suo README](../libs/plaits/README.md) |
| `dsp/macrovoice/Model.*` | una voce dei modelli, isolata dal resto: più copie a frequenze diverse non si disturbano |
| `dsp/macrovoice/Synth.h` | voci, Ping e Hold, modulazioni, ricampionamento |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/macrovoice/Processor.*`, `Editor.*` | parametri e schermo |

Questo non è un prodotto Mutable Instruments.

## Prove (25/12/2026)

- **Modelli contro Max** (`vb.mi.plts~`, 24 modelli in due casi a 44,1 kHz, Ping e Hold): i 18 modelli senza numeri casuali in uscita principale coincidono sotto -150 dB. Swarm, Filtered noise, Particle, Inharmonic string, Snare drum e Hi-hat usano numeri casuali, diversi a ogni avvio: lì spettro e volume di Max restano dentro la variabilità dei nostri avvii (12 per caso, 150 per i due casi più al limite).
- **Oltre un milione di blocchi con valori a caso** sul solo motore: nessun arresto dopo la correzione di Wavetable.
- **`macrovoice_test`:** i 24 modelli suonano e si spengono, stesso volume a 48, 96 e 192 kHz, altezza a cinque frequenze, Ping, Hold, note ripetute, due copie insieme, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** circa 1% di un core con 4 note, fino al 2,5% con 8. A 192 kHz: 3-4% e 7%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
