# Cex Filter

Filtro stereo con quattro modi, LFO e inviluppo. VST3 e CLAP, interfaccia **Test Instrument**. Versione 1.0.0, 23/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![LP4](img/Filter_lp4.png)

## Pannello

- **Schermo:** la curva arancione è il canale sinistro, quella azzurra il destro, con LFO e inviluppo già sommati. Si trascina il punto: di lato Cutoff, in alto Res. Doppio clic per i valori di partenza.
- **Spettro:** la linea sottile è il suono in ingresso, l'area piena quello in uscita. Serve per il confronto: è alzato di 18 dB e inclinato di 3 dB per ottava, quindi la scala in dB vale solo per le curve.
- **SELF-OSCILLATION:** compare quando il filtro suona da solo, da Res 78% nei modi BP2, LP2 e LP4, da Res 95% nel Moog.
- **Modi:** BP2, LP2 e LP4 sono le tre uscite dello stesso circuito a quattro celle; Moog è un passa-basso a 4 poli con saturazione.
- **Cutoff:** scala incisa in Hz. I due punti colorati sul bordo mostrano dove sono L e R in quel momento.
- **Drive:** spinge l'ingresso. L'uscita scende della metà dei dB.
- **Spread:** allontana i cutoff dei due canali, metà per parte.
- **LFO:** Sine, Tri o S&H. Phase sposta il canale destro. Con Sync il posto di Rate lo prende Div, agganciato alla posizione nel brano.
- **Envelope:** segue il volume dell'ingresso e muove Cutoff (Env > Cut) e Res (Env > Res).
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota.
- I comandi che in quel momento non agiscono sono sbiaditi.

![Moog con Sync e Spread](img/Filter_moog.png)
![BP2 con Spread](img/Filter_bp2.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_Filter`.

- I due motori sono gli stessi.
- **Curva:** è calcolata dal circuito, non approssimata, e segue le modulazioni.
- **Cambi di modo e manopole:** sono smussati (10 e 20 ms), senza scatti.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono nell'ordine delle pagine del device M4L; Sync è in fondo.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/filter/Ripples.h` | modello analogico di BP2, LP2 e LP4 (GPL 3, vedi [crediti](CREDITI.md)) |
| `dsp/filter/moog.genexpr` | filtro Moog originale del device M4L |
| `dsp/filter/MoogEngine.h` | generato da `tools/genexpr2cpp.js`: non modificarlo a mano |
| `dsp/filter/FilterEngine.h` | due canali, LFO, inviluppo, Drive, formule della curva |
| `plugins/filter/Processor.*`, `Editor.*` | parametri, stato e pannello |

## Prove (23/12/2026)

- **Motori contro Max**, quattro casi di 4 secondi ciascuno a 44,1 kHz: BP2, LP2 e LP4 sono identici a `vb.mi.rppls~` (`tools/max_ripples.js`); Moog sotto -180 dB (`tools/max_compare.js`).
- **Plug-in contro motori:** quattro casi con blocchi da 64 e 777 campioni, differenza sotto -80 dB. È il rumore bassissimo che fa partire l'oscillazione, diverso ogni volta.
- **Curva disegnata contro risposta misurata:** scarto sotto 0,6 dB in dodici casi, fino a Res 70%.
- **`filter_test`:** oscillazione, Sync dopo un salto, S&H, Spread, cambi senza scatti, ingresso mono, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati su tutti i comandi.
- **Carico a 48 kHz:** circa 4% di un core nei modi BP2, LP2 e LP4, 2% nel Moog.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
