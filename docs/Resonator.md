# Cex Resonator

La traccia fa suonare corde, piastre, campane, una voce FM o un synth ad accordi. Si accorda con una manopola o con le note MIDI, fino a quattro alla volta. VST3 e CLAP, interfaccia **Structure Map**. Versione 1.0.0, 24/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Corde per simpatia](img/Resonator_sympa.png)

## Pannello

- **Mappa, a sinistra:** le frequenze dei parziali per ogni valore di Structure. La linea bianca è il valore di adesso; i punti si ingrandiscono quando il parziale suona. Con le corde ogni colore è una corda.
- **Punto da trascinare:** di lato Structure, in alto Freq. Con un materiale muove Inharm al posto di Structure; con una nota MIDI non muove Freq. Doppio clic per i valori di partenza.
- **Corde o parziali, a destra:** nota o numero, frequenza, quanto vibra adesso e in quanto tempo scende di 60 dB. Con più voci ogni colore è una voce. In basso si trascina Position.
- **Model:** *Modal* (barre, piastre, campane), *Sympa* (corde per simpatia), *Inharm* (una corda rigida), *FM*, *Chords* (corde accordate), *Verb* (corda con riverbero), *Comb* (quattro corde su due lati). Sotto ogni manopola c'è scritto cosa fa in quel modello.
- **Synth:** un synth ad accordi. Il suono in ingresso passa insieme, ogni colpo fa partire l'accordo, e il modello sceglie l'effetto: Formant, Chorus, Reverb, Formant 2, Ensemble, Reverb 2.
- **Voices:** 1, 2 o 4. A ogni colpo passa alla voce seguente, così le altre finiscono di suonare.
- **Strum:** quando arriva il colpo. *Auto* sugli attacchi dell'ingresso; 1/4, 1/8 e 1/16 a tempo, solo con la DAW in moto; *Off* mai. Con MIDI anche le note danno il colpo.
- **MIDI e Gate:** le note accordano il risonatore, una voce per nota. Con Gate l'ingresso passa solo mentre la nota è tenuta. Senza Gate le ultime note restano. Serve una traccia che mandi note al plug-in.
- **Material**, solo in Modal: otto materiali con rapporti fissi. Inharm avvicina o allontana i parziali; Buzz è il ronzio di Trumpet marine.
- **Comb:** Scatter sparge le corde nel tempo, Harm porta un terzo dell'eco su un'altra altezza, Drive fa tremare a caso l'intonazione delle corde, Stereo separa i lati, Freeze tiene il suono.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Freeze non ne fa parte.
- I comandi che in quel momento non agiscono sono sbiaditi.

![Modal](img/Resonator_modal.png)
![Singing bowl](img/Resonator_bowl.png)
![Comb](img/Resonator_comb.png)
![Chords con quattro note MIDI](img/Resonator_midi.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_Resonator`.

- I risonatori e Comb sono gli stessi.
- **FM con ingressi molto forti:** nel motore del device il calcolo può rompersi e il suono sparisce. Qui è limitato.
- **Cambi** di modello, voci, Synth, materiale e MIDI: una breve dissolvenza, e la vecchia coda non ritorna.
- **Strum a tempo** segue la griglia del brano e si ferma con la DAW.
- **Ritardo:** il risonatore lavora a blocchi, quindi il plug-in dichiara 31 campioni (158 a 96 kHz, 316 a 192 kHz) e la DAW li compensa.
- **Sopra i 70 kHz** i risonatori girano a 44,1-48 kHz, così anche le note gravi restano intonate. Comb gira alla frequenza della DAW.
- **Level** va da -24 a +6 dB.
- **MIDI:** arriva dall'ingresso del plug-in, non da un menu di traccia.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono più o meno nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/resonator/Voices.h` | risonatori, corde, voce FM, synth, riverbero (MIT, vedi [crediti](CREDITI.md)) |
| `dsp/resonator/Unit.h` | una voce completa, a blocchi di 32 campioni |
| `dsp/resonator/comb.genexpr`, `CombEngine.h` | modello Comb e la sua traduzione |
| `dsp/resonator/Materials.h` | gli otto materiali |
| `dsp/resonator/ResonatorEngine.h` | catena completa: note, colpi, dissolvenze, uscita |
| `dsp/resonator/Map.h` | frequenza, livello e durata dei parziali, per il pannello |
| `plugins/resonator/Processor.*`, `Editor.*` | parametri, stato e pannello |

## Prove (24/12/2026)

- **Risonatori contro Max**, a 44,1 kHz: quindici casi da 3 secondi, tutti i modelli, cinque effetti del Synth su sei, due materiali: fra -86 e -149 dB rispetto a `cex.rngs~` (`tools/max_rngs.js`).
- **Comb contro Max:** cinque casi da 4 secondi, sotto -185 dB (`dsp/resonator/confronto_comb.json`; al posto del rumore c'è una sinusoide uguale nei due).
- **Plug-in contro nuclei:** dieci casi con blocchi da 64 e 777 campioni, sotto -140 dB.
- **Disegno contro misura:** nove suoni a 44,1, 96 e 192 kHz, per Modal, materiali, Inharm, Chords e Comb. Frequenze entro l'1,6%, durate entro l'8%. FM, Sympa, Verb e Synth usano le formule del motore, ma non li ho misurati.
- **`resonator_test`:** note, Gate, quattro voci, colpi a tempo, Synth, Freeze, cambi senza scatti, ritardo dichiarato, ingresso mono, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati sui comandi.
- **Carico a 48 kHz:** dall'1 al 5% di un core. A 192 kHz Comb arriva a circa 15%.
- **`vst3_check` e `clap_check`:** si caricano, suonano, dichiarano l'ingresso MIDI e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; le note MIDI da una traccia vera; la finestra del CLAP.
