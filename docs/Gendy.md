# Cex Gendy

Synth stocastico, dal GENDYN di Iannis Xenakis: l'onda è un poligono, e a ogni ciclo i suoi punti si spostano a caso, in altezza e in durata. Ha le stesse modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **Polygon Scope**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Un ciclo dell'onda, l'intonazione e le leggi](img/Gendy_polygon.png)

## Schermo

- **Il ciclo:** l'onda della nota più nuova, con i suoi punti e, in trasparenza, i cicli appena passati. Le righe bianche sono gli specchi che trattengono i punti. La linea tratteggiata è dove il ciclo finirebbe se fosse intonato.
- **In alto a destra:** il numero di punti e di quanto la nota è lontana dalla sua altezza, in semitoni.
- **Pitch:** una tacca per ogni nota. La fascia verde è fin dove può arrivare; trascinando uno dei due cerchi si cambia Spread.
- **Height law e time law:** la legge del caso per le altezze e per le durate. Il grafico mostra quali passi sono più probabili: *Uni* tutti uguali, *Cau* piccoli con qualche salto, *Log*, *Hyp* ed *Exp* raccolti intorno allo zero, *Asn* quasi sempre grandi, *Poi* a gradini. *same* usa per le durate la legge delle altezze.

## Suono

- **Amp Step** e **Dur Step:** quanto si spostano i punti a ogni ciclo. A zero l'onda sta ferma.
- **1st / 2nd:** il passo sposta il punto, oppure ne cambia la velocità, con un movimento più continuo.
- **Spread:** quanto si allungano o si accorciano i lati, quindi quanto la nota può stonare. A zero è intonata.
- **Mirror** avvicina gli specchi delle durate: la nota resta più vicina alla sua altezza, e i passi contano di più.
- **Low 3 Hz:** i lati possono allungarsi fino a 3 Hz, per suoni gravi e rotti.
- **Points:** da 2 a 32. Sulle note acute ogni punto dura almeno un campione: con molti punti la nota scende.
- **New** disegna un poligono nuovo per tutte le note. Ogni nota ne ha comunque uno suo; il legato lo mantiene.
- **Mix:** *Line* unisce i punti con linee, *Curve* con curve, *Step* con gradini. *Sub* è un'onda quadra un'ottava sotto. *Saw* è un dente di sega: con **Restart Saw every cycle** riparte a ogni ciclo del poligono, come un sync, altrimenti resta alla nota.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe né il disegno del poligono.

![Sette punti con Line, Curve e Step](img/Gendy_step.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Amp Step, Dur Step, Spread, Mirror, Line, Curve, Step, Saw, Pitch e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. All'inizio non c'è nessun collegamento, come nel device.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_Gendy`.

- **Collegamenti:** Env>Amp, Env>Dur e Orbit sono diventati caselle della griglia.
- **Voci:** fino a 8 invece di 4.
- **Inviluppi:** scritti di nuovo; le curve possono essere un po' diverse.
- **Attacco:** le altezze del poligono nuovo stanno subito fra i due specchi. Nel device alcune partono fuori, più forti, e rientrano al primo passo.
- **Snapshot:** 8 invece di 32.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri del suono sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/gendy/gendy.genexpr`, `GendyEngine.h` | il motore del device, tradotto con `tools/genexpr2cpp.js`; una riga corretta (l'attacco, vedi sopra) |
| `dsp/gendy/Synth.h` | i comandi, i collegamenti e i dati per lo schermo |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/gendy/Processor.*`, `Editor.*` | parametri e schermo |

## Prove (25/12/2026)

- **Motore contro Max**, a 44,1 kHz (`tools/max_compare.js`), con la stessa sequenza casuale: cinque casi con le sette leggi, 1st e 2nd, Mirror, Low e la Saw libera e con ripartenza. Le cinque uscite coincidono, sotto -178 dB.
- **`gendy_test`:** altezza a tre frequenze, sette leggi, specchi, Low, intonazione mostrata e suonata, New e legato, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** 1% di un core con 4 note; 4% con 8 note, tutto acceso e due modulatori. A 192 kHz: 4% e 8%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
