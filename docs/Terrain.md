# Cex Terrain

Synth wave terrain: un punto percorre un'orbita chiusa su una superficie, un giro per ogni ciclo della nota, e l'altezza che incontra è il suono. Ha le stesse modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Relief**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![La superficie e le orbite](img/Terrain_relief.png)

## Schermo

- **Relief:** la superficie in prospettiva, con sopra le orbite di tutte le note. La nota più nuova ha due linee: arancione per il canale sinistro, azzurra per il destro. Le altre sono bianche e sottili. L'orbita si muove con le modulazioni, il cerchio tratteggiato e i due comandi seguono le manopole.
- **Il cerchio al centro** si trascina per X e Y, quello con la **R** per Radius. Doppio clic: valore di partenza.
- **One cycle:** l'onda di un ciclo, prima del filtro. In alto la nota, la frequenza e il raggio.
- **From** e **to:** la superficie da cui parte Morph e quella a cui arriva. Il cursore accanto è Morph; il punto rosa è il valore modulato.
- **Load WAV**, o un file lasciato sul pannello: il suono diventa la superficie *User*, un pezzo per riga, dall'inizio alla fine e ritorno. Resta salvata nel progetto.

## Suono

- **Shape:** *Sides* sono i lati dell'orbita, da 3 al cerchio; *Star* li piega verso il centro; *Petals* aggiunge cinque anelli; *Stretch* la allunga, *Shear* la inclina.
- **Place:** *Radius*, *X* e *Y* dicono dove passa; *Rotate* la fa girare senza cambiare l'altezza della nota; *Width* allontana i punti letti dai due canali. *Freeze* ferma la rotazione e i modulatori A e B.
- **Terrain:** *Detail* ingrandisce o rimpicciolisce la superficie, *Warp* la deforma, *Smooth* la leviga. *Eco* legge metà dei punti: usa meno CPU ed è un po' più scuro.
- **Filter:** passa basso, banda o alto a 12 dB per ottava, con *Env* e *Key*.
- **Scatter** disegna un'orbita a caso.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non Eco, i punti di Keyframe né il file della superficie User.

![Orbita fra Hills e Facets, con altri collegamenti](img/Terrain_morph.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: X, Y, Radius, Morph, Sides, Star, Warp, Cutoff, Pitch e Level. Il 100% vale tutta la corsa della manopola (Radius arriva fino a 160%); su Pitch 24 semitoni, su Level 54 dB. All'inizio ci sono già quattro collegamenti: Env > Radius +35%, A 1 > X +9%, A 2 > Y +9% e A 4 > Morph +10%, con A su Drunk a 0,08 Hz.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_Terrain`.

- **Motion ed Envelope** sono diventati i modulatori e le caselle della griglia. Il movimento a caso di partenza è quello di Drunk: simile a Wander, non uguale.
- **Filtro:** l'inviluppo che muove il filtro ora sente anche la forza della nota, secondo Velo.
- **Voci:** all'avvio 4 invece di 8; si arriva comunque a 8.
- **X** va da -100% a 100% invece che da -200% a 200%.
- **In più:** Velo e la corsa del pitch bend.
- **Inviluppi:** scritti di nuovo; le curve possono essere un po' diverse.
- **Snapshot:** solo 8.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri del suono sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/terrain/Tables.h` | le superfici, in sei livelli di dettaglio, e quella presa da un WAV |
| `dsp/terrain/Synth.h` | il motore, riscritto voce per voce: ogni nota ha la sua orbita |
| `dsp/terrain/terrain.genexpr`, `tests/TerrainRef.h` | il motore del device e la sua traduzione: servono solo per il confronto |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/terrain/Processor.*`, `Editor.*` | parametri, file e schermo |

## Prove (25/12/2026)

- **Motore contro Max**, in due passi. La traduzione del motore del device coincide con Max in cinque casi a 44,1 kHz (sotto -170 dB, `tools/max_compare.js`). Il motore del plug-in, con i modulatori scollegati, coincide con quella traduzione in quattro casi a 44,1 e 96 kHz (sotto -105 dB). Le superfici sono gli stessi numeri del device.
- **`terrain_test`:** altezza, aliasing, Rotate, Freeze, Width, comandi mossi di colpo, cambio di superficie, superficie User, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** 2% di un core con 4 note; 6% con 8 note e due modulatori. A 192 kHz: 9% e 19-23%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
