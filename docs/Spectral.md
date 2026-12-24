# Cex Spectral

Il suono viene smontato in uno spettro, cambiato e ricostruito. In più, gli ultimi quattro secondi si possono rileggere a qualunque velocità. VST3 e CLAP, interfaccia **Sonogram**. Versione 1.0.0, 24/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Scrub sulla registrazione](img/Spectral_scrub.png)

## Pannello

- **Schermo:** a sinistra gli ultimi quattro secondi, con le frequenze in verticale e il suono di adesso a destra. Accanto, i due spettri in memoria (A e B) e quello ricostruito, da 0 a -72 dB.
- **Da trascinare:** la registrazione (accende Scrub e sposta Scan), il punto fra A e B (Position), il punto "1 kHz" (Pitch, a semitoni interi; con Maiusc anche i valori intermedi).
- **Position:** il suono si deposita in A, in B o in tutti e due. Con Freeze, passa da uno all'altro.
- **Warp:** piega lo spettro. **Pitch:** lo sposta tutto.
- **Refresh:** al centro lo spettro si rinnova a ogni fotogramma. In giù cambia solo una parte delle righe, in su il nuovo sfuma nel vecchio e le fasi si mescolano.
- **Quant:** in giù i livelli vanno a gradini e quello che sta sotto il primo gradino tace; in su i picchi si ripiegano.
- **Freeze** tiene i due spettri. **Glitch** ne rompe la forma in uno di quattro modi presi a caso, diversi a sinistra e a destra; il pannello dice quali.
- **Scrub:** ferma la registrazione e la legge a Speed, da -2 a +2 volte, partendo da Scan. A Speed zero il suono resta fermo in un punto. Alla fine del nastro si riparte da capo.
- **Latch / Mom.:** con Mom. il tasto vale finché si tiene premuto. Vale anche per il trascinamento sulla registrazione.
- **In** regola solo il suono che entra nel vocoder, non quello diretto.
- **Il suono fermo si salva nel progetto:** gli spettri con Freeze, la registrazione con Scrub. Con Scrub acceso lo stato può superare il megabyte.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Freeze, Glitch e Scrub non ne fanno parte.
- I comandi che in quel momento non agiscono sono sbiaditi.

![Freeze](img/Spectral_freeze.png)
![Glitch](img/Spectral_glitch.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_Spectral`.

- Il motore è lo stesso.
- **Livello:** a comandi fermi il suono esce al suo livello; nel device usciva 3 dB più forte.
- **Dry/Wet:** il segnale diretto aspetta quello elaborato, quindi a metà corsa i due sono allineati. Nel device il suono elaborato arrivava in ritardo.
- **Ritardo:** il motore ha bisogno di 5120 campioni. Il plug-in dichiara circa 107 ms (116 a 44,1 kHz) e la DAW li compensa; suonando dal vivo attraverso il plug-in si sentono.
- **Freeze o Scrub già accesi all'apertura:** se non c'è niente di salvato, prima registra e poi ferma.
- **Sopra i 70 kHz** il motore gira a 44,1-48 kHz.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono nell'ordine delle pagine del device M4L.

Come nel device, **Pitch è approssimato**: le note possono scostarsi fino a circa 47 Hz, e si sente soprattutto nei bassi. Fa parte del carattere di questo vocoder.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/granular/Grains.h` | il vocoder di fase, in comune con Cex Granular (MIT, vedi [crediti](CREDITI.md)) |
| `dsp/spectral/Reel.h` | Scrub: registrazione e lettura dello spettro |
| `dsp/spectral/SpectralEngine.h` | catena completa: Scrub, vocoder, Freeze, misure per lo schermo, uscita |
| `plugins/spectral/Processor.*`, `Editor.*` | parametri, stato e pannello |

## Prove (24/12/2026)

- **Motore contro Max**, a 44,1 kHz (`tools/max_spectral.js`): quattro casi del vocoder da 8 secondi, a comandi fermi, a -151 dB; Scrub con partenze, salti, velocità negative e giri del nastro, sotto -110 dB. Freeze e il cambio di tipo di Glitch non sono stati registrati in Max.
- **Plug-in contro motore:** cinque casi con blocchi da 64 e 777 campioni, con Scrub e Freeze, sotto -80 dB.
- **`spectral_test`:** livello e allineamento a 44,1, 48, 96 e 192 kHz, Pitch, Quant, Freeze, i due spettri, Scrub, suono nel progetto anche a un'altra frequenza, snapshot, valori scritti a mano; valori a caso a quattro frequenze; clic e trascinamenti simulati sui comandi.
- **Carico:** circa 3% di un core a 48 kHz, 5% a 192 kHz.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
