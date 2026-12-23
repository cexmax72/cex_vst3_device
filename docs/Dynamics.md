# Cex Dynamics

Inviluppo, vactrol, follower, compressore, filtro e Lorenz su due canali. VST3 e CLAP, interfaccia **Test Instrument**. Versione 1.0.0, 23/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Env](img/Dynamics_env.png)

## Pannello

- **Schermo, in alto:** gli ultimi quattro secondi in dB. In verde il livello, prima (linea sottile) e dopo; in arancione il guadagno del canale 1, in azzurro quello del canale 2.
- **Schermo, in basso:** la frequenza del filtro dei due canali, in Hz.
- **Soglia:** in Comp è una linea tratteggiata da trascinare, una per ogni canale che comprime.
- **Manopola grande:** è Shape, e la scala incisa segue la funzione: dB in Comp, Hz in Filter, tempo in Half-life, percentuale nelle altre.
- **Schermi piccoli:** uno per canale, disegnano la funzione scelta: inviluppo con la durata, curva del compressore, curva del filtro o orbita di Lorenz. Il punto bianco segue il suono.
- **GR:** quanto stanno riducendo i compressori, in dB.
- **Function:** Env, Vactrol, Follow, Comp, Filter, Lorenz; Alt dà la seconda versione. Sotto Shape e Mod c'è scritto cosa fanno nella funzione scelta, con il valore vero (soglia in dB, rapporto, frequenza).
- **Half-life:** il secondo carattere di Vactrol. Al posto di Shape compaiono Attack e Half, il tempo in cui il livello si dimezza.
- **Excite:** cosa muove i due canali. Input è il suono stesso, Trig solo il tasto, Sync il tempo della DAW con Ratio, Side l'ingresso sidechain.
- **Trig:** apre finché è premuto, con ogni sorgente. È un parametro, quindi si può automatizzare.
- **Canale 2:** Single usa solo il canale 1. L/R mette un canale per lato, Series il canale 1 dentro il 2. In Linked Shape 2 e Mod 2 completano il canale 1: attacco e decadimento separati, e in Comp attacco, soglia, rilascio e rapporto.
- **Snapshot:** un clic richiama, o memorizza se il tasto è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota.
- I comandi che in quel momento non agiscono sono sbiaditi.

![Comp in serie con Filter](img/Dynamics_series.png)
![Half-life in L/R](img/Dynamics_halflife.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_Dynamics`.

- Il motore è lo stesso, tradotto dal gen~.
- **Side** usa l'ingresso sidechain della DAW, stereo o mono, al posto dei menu di traccia di Live. Se nessuno lo collega, il pannello lo dice.
- **Sync** segue la posizione nel brano anche con Ratio 1/1 e 1/2, dopo un salto o partendo a metà.
- **Snapshot:** comprendono anche i comandi del canale 2.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/dynamics/dynamics.genexpr` | motore originale del device M4L |
| `dsp/dynamics/DynamicsEngine.h` | generato da `tools/genexpr2cpp.js`: non modificarlo a mano |
| `plugins/dynamics/Processor.*` | parametri, due copie del motore, sidechain, tempo della DAW, stato |
| `plugins/dynamics/Editor.*` | pannello, sullo stile comune di `plugins/common/Panel.h` |

## Prove (23/12/2026)

- **Motore contro Max** (`tools/max_compare.js`, casi in `dsp/dynamics/confronto.json`): sedici casi di 5 secondi a 44,1 kHz, differenza sotto -210 dB. Lorenz è caotico, quindi dopo circa 2 secondi anche l'arrotondamento lo fa divergere: è confrontato fino a 1,9 s, sotto -100 dB.
- **Plug-in contro motore:** sei casi con blocchi da 64 e 777 campioni, sidechain mono e stereo comprese, sotto -150 dB.
- **`dynamics_test`:** Trig, Side, Sync dopo un salto, soglia e rapporto di Comp, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati su tutti i comandi e sulle soglie.
- **Carico a 48 kHz:** 2% di un core con i valori di partenza, circa 4% con due Follow in serie.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato; nel VST3 è provata anche la sidechain.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la sidechain del CLAP.
