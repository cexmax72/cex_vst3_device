# Cex Granular

Quattro secondi di suono restano in memoria e si rileggono a pezzi: a grani, allungati, in ripetizione o come spettri. VST3 e CLAP, interfaccia **Buffer Scope**. Versione 1.0.0, 24/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Granular](img/Granular_dense.png)

## Pannello

- **Schermo:** in basso la memoria, con il suono di adesso a sinistra e quello di quattro secondi fa a destra. Sopra, in *Granular*, ogni forma è un grano vero: dove legge, quanto dura, con quale finestra. Arancione è a sinistra, azzurro a destra, bianco al centro; la riga è il punto letto in quel momento.
- **Da trascinare:** il punto è Position, la fine della staffa è Size. Doppio clic per i valori di partenza.
- **Modi:**
  - *Granular*: nuvole di grani. Density sotto metà li fa regolari, sopra metà a caso; a metà non ce ne sono.
  - *Stretch*: due finestre che si sovrappongono, per cambiare altezza e tempo separatamente.
  - *Looping*: un ritardo; con Freeze, il pezzo tra punto e staffa si ripete. Un pezzo nuovo parte alla fine del giro in corso.
  - *Spectral*: il suono si deposita in alcuni spettri (sei a 48 kHz), nel punto indicato da Position. Con Freeze, Position passa dall'uno all'altro.
- Sotto ogni manopola di *Read* c'è scritto cosa fa in quel modo.
- **Trig e tempo:** Trig suona un grano; in Looping due pressioni danno il tempo. 1/4, 1/8, 1/16 e 1/32 lo fanno a tempo, solo con la DAW in moto.
- **Rnd Pos, Rnd Pitch, Scale:** posto e altezza a caso per i grani a tempo e per Trig. Scale tiene le altezze in una scala: Major, Minor, Penta, Fifths, Octave.
- **Window:** *Round* (da squadrata a morbida) o *Ramps* (squadrata, rampa in su, in giù, triangolo), secondo Texture. Reverse è la probabilità che un grano suoni al contrario.
- **Freeze:** ferma la memoria. Con *Peak* aspetta il prossimo colpo, al massimo un secondo.
- **Lo-fi:** memoria a 8 bit e metà frequenza, lunga circa 16 secondi.
- **Load e Save:** Load riempie la memoria con un file (WAV, AIFF, FLAC; i primi quattro secondi, ripetuti se è più corto) e accende Freeze; si può anche lasciare il file sulla finestra. Save scrive la memoria ferma in un WAV. Non valgono in Spectral e in Lo-fi.
- **Il suono fermo si salva nel progetto**, anche se non viene da un file. Lo stato può arrivare a circa un megabyte.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Freeze non ne fa parte.
- I comandi che in quel momento non agiscono sono sbiaditi.

![Grani a tempo in scala pentatonica](img/Granular_tempo.png)
![Looping con Freeze](img/Granular_loop.png)
![Spectral](img/Granular_spectral.png)
![Un file in memoria](img/Granular_file.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_Granular`.

- Il motore è lo stesso.
- **Livello:** 9 dB più forte. Con Dry/Wet a zero il segnale esce al suo livello; nel device usciva più piano.
- **Grani a caso senza tempo:** Rnd Pos e Rnd Pitch valgono anche per il tasto Trig, e agiscono subito sul grano.
- **Freeze già acceso all'apertura**, o dopo un passaggio da Spectral o Lo-fi: se non c'è un suono salvato, prima registra e poi ferma.
- **Suono fermo:** torna anche dopo essere passati da Spectral o Lo-fi.
- **Correzione:** nel motore del device due calcoli a 32 bit possono traboccare con la memoria di quattro secondi: grani lunghi oltre circa +12 semitoni, e Looping fermo in Lo-fi. Qui sono a 64 bit.
- **Ritardo:** il motore lavora a blocchi, quindi il plug-in dichiara 31 campioni (158 a 96 kHz, 316 a 192 kHz) e la DAW li compensa.
- **Sopra i 70 kHz** il motore gira a 44,1-48 kHz.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/granular/Grains.h` | i quattro modi, la memoria, diffusione e riverbero (MIT, vedi [crediti](CREDITI.md)) |
| `dsp/granular/GranularEngine.h` | catena completa: Freeze, Peak, grani a tempo, scale, file, uscita |
| `plugins/granular/Processor.*`, `Editor.*` | parametri, file, stato e pannello |

## Prove (24/12/2026)

- **Motore contro Max**, a 44,1 kHz: sette casi da 8 secondi con comandi in movimento, Freeze e Trig, identici a `cex.clds~` (`tools/max_clds.js`). Coprono i quattro modi, e i primi tre in Lo-fi; Spectral in Lo-fi non è stato confrontato.
- **Plug-in contro motore:** sette casi con blocchi da 64 e 777 campioni, sotto -125 dB.
- **`granular_test`:** Freeze in ogni modo, Peak, grani a tempo, scale, Reverse, file caricati e salvati, suono nel progetto anche a un'altra frequenza, cambi senza scatti, ritardo dichiarato, ingresso mono, snapshot; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati sui comandi.
- **Ritardo di Looping:** disegnato e misurato coincidono entro 2 ms con Size a zero. Size più alto aggiunge qualche millisecondo, per la finestra che cambia l'altezza.
- **Carico:** dall'1 al 2% di un core a 48 kHz, fino al 5% a 192 kHz.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; Load e Save con le finestre di Windows; la finestra del CLAP.
