# Cex Ambient

Synth per tessiture lente: una nuvola di grani, otto corde o barre, quattro ritmi e un delay che si incrocia fra sinistra e destra. Una nota fa partire nuvola e corde insieme. Ha le stesse modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Four Gauges**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![I quattro strumenti di misura](img/Ambient_gauges.png)

## Schermo

- **Grains:** ogni cerchio è un grano che suona. In orizzontale c'è la posizione nell'onda, in verticale la durata; la grandezza è il volume, il colore il lato (arancione sinistra, azzurro destra). Il rettangolo tratteggiato mostra quanto Spray può spostarli. Trascinando si scelgono Wave e Size.
- **Strings** (o *bars* in Modal): le otto voci, con la nota. Trascinando si sceglie il punto in cui vengono percosse, Position.
- **Rhythm:** un anello per suono, da fuori a dentro Low, Mid, Tick e Air. I punti grandi sono i colpi, quello bianco è il passo che suona. Sotto, i numeri si trascinano in su e in giù: prima i colpi, poi i passi. **New** scrive un ritmo nuovo.
- **Delay:** le ripetizioni di un suono per otto battiti, sinistra sopra e destra sotto. Le maniglie **L** e **R** scelgono i due tempi.
- **Doppio clic** su un comando: valore di partenza.

## Suono

- **Grains:** cinque banchi di onde (Glass, Choir, Organ, Soft, Air). *Density* sono i grani al secondo, *Spray* li sparge, *Detune* li scorda, *Tone* li scurisce. *Freeze* tiene la nuvola com'è, *Scatter* ne prova una a caso.
- **Strings:** *Pluck* sono corde, *Modal* barre. *Decay*, *Bright*, *Soft* (la mazza), *Body* e *B Size* (la cassa), *Spread* (quanto si allargano).
- **Rhythm:** *Euclid* suona da solo quando la DAW è in moto, con *Step* e *Drift*; *Drift* fa scivolare i quattro ritmi uno contro l'altro. *Notes* suona con le note: 36, 38, 42 e 46, le altre a giro.
- **Delay:** *Left*, *Right*, *Feedb*, *Cross* (quanto le ripetizioni passano dall'altro lato), *Damp* e *Mix*. Senza *Sync* i tempi valgono come a 120 BPM.
- **Mixer:** il volume di ogni parte, *Width* e *Level*.
- **Play:** intonazione, 2, 4, 6 o 8 voci per parte, e il **canale MIDI** di ogni parte: *all* ascolta tutto. Clic per il prossimo, oppure trascinare; doppio clic per *all*.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i ritmi, i collegamenti e i modulatori, ma non Level, i canali MIDI né i punti di Keyframe.

![Barre al posto delle corde, pagina Play](img/Ambient_modal.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Wave, Size, Density, Tone, Pitch, Bright, Position, Soft, Drums e Delay. Il 100% vale tutta la corsa della manopola; su Pitch e Drums 24 semitoni.

- **Nota per nota:** Wave, Size, Pitch, Bright, Position e Soft. Soft agisce quando la corda viene percossa, Size quando nasce un grano.
- **Per tutto il suono:** Density, Tone, Drums e Delay seguono l'ultima nota arrivata a Grains o Strings.
- **All'inizio** ci sono già cinque collegamenti: A 1 > Wave +9%, A 2 > Tone +4%, A 3 > Bright +8%, A 4 > Soft -6% e A 1 > Drums +2%, con A su Drunk a 0,08 Hz.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_Ambient`.

- **Evolve** è diventato i cinque collegamenti di partenza. Il movimento è quello di Drunk: simile, non uguale.
- **Conductor:** il collegamento diretto non c'è. Al suo posto ogni parte ha il suo canale MIDI.
- **In più:** la corsa del pitch bend, il pedale, la posizione modulabile nota per nota.
- **Snapshot:** 8 invece di 40.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri del suono sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/ambient/Tables.h` | i cinque banchi di onde |
| `dsp/ambient/*.genexpr` | i quattro motori del device, con in più le modulazioni di ogni voce |
| `dsp/ambient/*Engine.h` | la loro traduzione in C++, fatta da `tools/genexpr2cpp.js` |
| `dsp/ambient/Synth.h` | note, canali, modulazioni e riposo delle parti ferme |
| `tests/AmbientRef.h` | la traduzione dei motori originali: serve solo per il confronto |
| `dsp/mod`, `plugins/common` | modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/ambient/Processor.*`, `Editor.*` | parametri e schermo |

## Prove (25/12/2026)

- **Motori contro Max**, in due passi. La traduzione dei quattro motori del device coincide con Max in otto casi a 44,1 kHz (sotto -145 dB, `tools/max_compare.js`). Il plug-in intero, con i modulatori scollegati, coincide con quella traduzione in quattro casi a 44,1 e 96 kHz (-152 dB). Le onde sono gli stessi numeri del device.
- **`ambient_test`:** altezza, cambio di banco e di parti senza scatti, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, canali MIDI, ritmi, collegamenti uguali alla manopola spostata, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** 5% di un core con 4 note; 11% con 8 note e tutto al massimo. A 192 kHz: 21% e 43%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
