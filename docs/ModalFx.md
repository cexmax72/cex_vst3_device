# Cex ModalFx

Risonatore modale: trasforma qualunque suono in una corda, una barra, una campana. Si accorda con una manopola o con le note MIDI. VST3 e CLAP, interfaccia **Mode Analyzer**. Versione 1.0.0, 24/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Morph](img/ModalFx_morph.png)

## Pannello

- **Schermo:** una linea per ogni modo, alla sua frequenza. L'altezza è il suo livello con la Position del momento, rispetto al modo più forte. Il colore dice quanto risuona: azzurro poco, arancione a lungo. Dietro c'è lo spettro: più chiaro quello del risonatore, più tenue quello dell'ingresso.
- **Punto da trascinare:** di lato Freq, in alto Damping. Doppio clic per i valori di partenza. In Bowed muove solo Freq; con le note MIDI accese solo Damping.
- **Letture:** nota, frequenza e durata del modo fondamentale (quanto impiega a scendere di 60 dB).
- **Morph:** il modello di partenza; Geometry passa da una struttura all'altra. **Bar, Plate, Membrane, Bell, Tube:** materiali con rapporti fissi; Inharm avvicina o allontana i modi.
- **Cust.:** i modi ricavati da un suono. Si carica con Load WAV o trascinando un file sulla finestra (WAV, AIFF, FLAC, primi 20 secondi). I modi trovati restano salvati nel progetto; il file non serve più. Senza un suono caricato usa 16 armoniche.
- **Both, Modal, Bowed:** Modal usa fino a 64 modi, Bowed 8 guide che risuonano a lungo, Both li mescola con Blend.
- **Motion:** un LFO sposta Position, libero o a tempo. Con Sync segue il brano e sta fermo se la DAW è ferma.
- **Env > Damp:** il volume dell'ingresso alza o abbassa Damping.
- **MIDI Notes:** l'altezza segue l'ultima nota tenuta, con Transp e Glide. Serve una traccia che mandi note al plug-in.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. I modi di Custom non ne fanno parte.
- I comandi che in quel momento non agiscono sono sbiaditi.

![Bell con note MIDI](img/ModalFx_bell.png)
![Custom da un suono](img/ModalFx_custom.png)
![Bowed](img/ModalFx_bowed.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_ModalFx`.

- Il risonatore è lo stesso.
- **Morph** è il nuovo nome del materiale Elements.
- **Blend** agisce solo in Both. Nel device M4L cambia il volume anche in Modal e Bowed; qui vale come al 50%.
- **Volume dei materiali:** si calcola dalla manopola Damping, quindi Env > Damp non lo sposta.
- **Guide con Morph:** il volume è sempre lo stesso. Nel device M4L resta doppio dopo essere passati da un materiale.
- **Cambi:** manopole in 10-15 ms, materiali con una breve dissolvenza.
- **Sopra i 70 kHz** le durate restano le stesse.
- **MIDI:** arriva dall'ingresso del plug-in, non da un menu di traccia.
- **Load WAV** accende subito Custom.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono più o meno nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/modalfx/Resonator.h` | modi, guide, materiali, durate (MIT, vedi [crediti](CREDITI.md)) |
| `dsp/modalfx/Peaks.h` | ricerca dei modi in un suono |
| `dsp/modalfx/ModalEngine.h` | catena completa: note, LFO, inviluppo, uscita |
| `plugins/modalfx/Processor.*`, `Editor.*` | parametri, stato e pannello |

## Prove (24/12/2026)

- **Risonatore contro Max**, a 44,1 kHz: cinque casi da 3 secondi, fra Morph, Bar e Bell nei tre modi, sotto -150 dB rispetto a `vb.mi.reson~` (`tools/max_reson.js`).
- **Plug-in contro risonatore:** quattro casi con blocchi da 64 e 777 campioni, -152 dB.
- **Durata disegnata contro misurata:** dieci casi da 44,1 a 192 kHz, modi e guide: coincidono entro l'1% circa.
- **`modalfx_test`:** note, Glide, LFO libero e a tempo, Env > Damp, volume dei materiali, cambi senza scatti, modi ricavati da un WAV, ingresso mono, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati sui comandi.
- **Carico a 48 kHz:** circa 2% di un core.
- **`vst3_check` e `clap_check`:** si caricano, suonano, dichiarano l'ingresso MIDI e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; le note MIDI da una traccia vera; la finestra del CLAP.
