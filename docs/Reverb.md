# Cex Reverb

Riverbero stereo con due modelli, Classic e Space, Freeze e Duck. VST3 e CLAP, interfaccia **Tail Analyzer**. Versione 1.0.0, 23/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Classic](img/Reverb_classic.png)

## Pannello

- **Tail Spectrum:** lo spettro della coda negli ultimi 6 secondi, prima del Dry/Wet. Più è chiaro, più è forte.
- **Time to fall 60 dB:** quanto dura la coda a ogni frequenza, calcolato dalla struttura del riverbero. È una stima (vedi le prove). Si trascina il punto a 1 kHz per cambiare Time; sotto la manopola c'è lo stesso valore in secondi.
- **Linee Damping e Low Cut:** la frequenza a cui ogni filtro toglie 3 dB. Si trascinano. Doppio clic per il valore di partenza.
- **Classic:** Low Cut agisce sull'uscita e non accorcia la coda. Size, Pitch, Tone e Mod Amt non agiscono.
- **Space:** stanza di grandezza variabile, con modulazione casuale e Pitch dentro l'anello. Low Cut accorcia i gravi a ogni giro.
- **Diffusion:** alta allunga la coda, perché i diffusori risuonano da soli. In Classic, da 90% in su, molto.
- **Pre-Delay:** da 0 a 500 ms; con Sync diventa un valore di nota.
- **Freeze:** trattiene la coda e non fa entrare suono nuovo. Latch: un clic accende, un altro spegne. Moment.: congela finché il tasto resta premuto. Tail Mix è il volume della coda congelata.
- **Duck:** abbassa la coda mentre arriva suono.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Freeze non ne fa parte.
- I comandi che in quel momento non agiscono sono sbiaditi.

![Space con Pitch](img/Reverb_space.png)
![Freeze](img/Reverb_freeze.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_Reverb`.

- I due modelli sono gli stessi.
- **Classic:** Time, Damping e Low Cut cambiano in 10 ms, e Mod Rate non fa più ripartire la modulazione. Sopra i 70 kHz i ritardi si allungano, così la stanza resta la stessa.
- **Cambio di modello:** tornando a Classic la vecchia coda non riparte.
- **Freeze Mode:** vale anche per il tasto sullo schermo.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono più o meno nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/reverb/Plate.h` | modello Classic, memoria a 16 bit come l'originale (MIT, vedi [crediti](CREDITI.md)) |
| `dsp/reverb/space.genexpr`, `predelay.genexpr` | modello Space e pre-delay del device M4L |
| `dsp/reverb/SpaceEngine.h`, `PreDelayEngine.h` | generati da `tools/genexpr2cpp.js`: non modificarli a mano |
| `dsp/reverb/ReverbEngine.h` | catena completa, durata della coda, frequenze dei filtri |
| `plugins/reverb/Processor.*`, `Editor.*` | parametri, stato e pannello |

## Prove (23/12/2026)

- **Motori contro Max**, a 44,1 kHz: Classic in tre casi da 3 secondi, -152 dB rispetto a `vb.mi.verb~` (`tools/max_plate.js`); pre-delay identico in tre casi; Space sotto -175 dB in cinque casi da 5 secondi, Freeze compreso (`tools/max_compare.js`). In un sesto caso, stanza piccolissima e modulazione al massimo, i due coincidono per un secondo e poi si separano: il finto rumore usato per la prova ingrandiva gli arrotondamenti (anche due copie del motore C++, spostate di 1e-15, si separano allo stesso modo). Ora il file di confronto ne usa un altro, non ancora registrato in Max.
- **Plug-in contro motori:** quattro casi con blocchi da 64 e 777 campioni, -152 dB.
- **Durata disegnata contro coda misurata:** otto casi, scarto sotto il 18% a 1 kHz e sotto il 30% a 250 Hz e 4 kHz. In Classic la durata vera dipende un po' dal volume: la coda dei suoni piano è più corta.
- **`reverb_test`:** Freeze per 8 secondi (Space non cambia, Classic perde 2,4 dB, per la memoria a 16 bit), Pre-Delay libero e a tempo, Duck, Width, cambi senza scatti, ingresso mono, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati sui comandi.
- **Carico a 48 kHz:** meno di 1% di un core con Classic, circa 2% con Space.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
