# Cex: guida ai plug-in

29 plug-in per Windows: effetti, strumenti, drum machine e generatori di note MIDI. Funzionano in Ableton Live, Bitwig Studio e nelle altre DAW che leggono i **VST3**. Nascono dai device Max for Live di [cex_m4l_device](https://github.com/cexmax72/cex_m4l_device), ma non serve Max.

Questa pagina spiega come installarli, i comandi comuni a tutti e come iniziare con ognuno. Il nome di ogni plug-in porta alla sua scheda, con tutti i comandi.

## Indice

- [Scaricare e installare](#scaricare-e-installare)
- [Primi cinque minuti](#primi-cinque-minuti)
- [Comandi comuni](#comandi-comuni)
- [Effetti](#effetti)
- [Strumenti](#strumenti)
- [Modulazioni degli strumenti](#modulazioni-degli-strumenti)
- [Drum machine](#drum-machine)
- [Plug-in MIDI](#plug-in-midi)
- [Se qualcosa non va](#se-qualcosa-non-va)
- [Per chi sviluppa](#per-chi-sviluppa)
- [Licenza](#licenza)

## Scaricare e installare

I pacchetti sono nell'[ultima release](https://github.com/cexmax72/cex_vst3_device/releases/latest). Si può prendere solo quello che serve: un clic sul nome lo scarica.

| Pacchetto | Contiene |
|---|---|
| [Cex-VST3-Effetti.zip](https://github.com/cexmax72/cex_vst3_device/releases/latest/download/Cex-VST3-Effetti.zip) | CrossMod, Dynamics, Filter, GrainDelay, Granular, ModalFx, Resonator, Reverb, Shatter, Spectral |
| [Cex-VST3-Strumenti.zip](https://github.com/cexmax72/cex_vst3_device/releases/latest/download/Cex-VST3-Strumenti.zip) | Additive, Ambient, Gendy, HarmOsc, MacroVoice, ModalVoice, Pulsar, ShapeOsc, Strings, TableOsc, Terrain, TideOsc, Wavetable |
| [Cex-VST3-DrumMachine.zip](https://github.com/cexmax72/cex_vst3_device/releases/latest/download/Cex-VST3-DrumMachine.zip) | AmenBreak, OrbitDrum |
| [Cex-VST3-MIDI.zip](https://github.com/cexmax72/cex_vst3_device/releases/latest/download/Cex-VST3-MIDI.zip) | Conductor, DrumMap, Permute, RandomSeq |

**Serve** Windows a 64 bit con [Microsoft Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe). Quasi sempre c'è già, perché lo installano molti programmi.

1. Chiudi la DAW.
2. Estrai lo zip.
3. Copia le cartelle `Cex ….vst3` intere in `C:\Program Files\Common Files\VST3`. Windows chiede il permesso di amministratore.
4. Riapri la DAW. Se i plug-in non compaiono, fai ripartire la scansione:
   - **Live:** *Settings > Plug-Ins*, controlla che le cartelle VST3 siano attive e premi *Rescan*.
   - **Bitwig:** *Settings > Locations*, controlla la cartella dei plug-in.

I plug-in si trovano sotto il produttore **Cex**. Per aggiornare, sostituisci le cartelle vecchie con le nuove, a DAW chiusa. Per togliere un plug-in, cancella la sua cartella.

I file non hanno una firma digitale, quindi Windows può mostrare un avviso.

> **A che punto sono:** nove effetti sono stati provati a mano. Cex Shatter, gli strumenti, le drum machine e i plug-in MIDI hanno superato i controlli automatici, ma non ancora la prova a mano nelle DAW.

## Primi cinque minuti

- **Un effetto:** metti Cex Filter su una traccia con un suono ricco e trascina il punto sullo schermo: di lato il taglio, in alto la risonanza.
- **Uno strumento:** metti Cex MacroVoice su una traccia MIDI, clicca un modello e suona. Poi gira Harmonics, Timbre e Morph.
- **Una drum machine:** metti Cex OrbitDrum su una traccia MIDI, accendi qualche punto sugli anelli e premi Play nella DAW.
- **Un generatore di note:** metti Cex Permute su una traccia MIDI, accendi **Listen** e premi Play. Si sente subito, senza collegare niente. Per mandare le note a uno strumento vedi [come collegarli](#come-si-collegano).

## Comandi comuni

| Gesto | Cosa fa |
|---|---|
| Trascinare una manopola in verticale | cambia il valore |
| Maiusc e trascinare | movimento fine |
| Rotella | cambia il valore |
| Doppio clic | torna al valore di partenza |
| Tasto destro | menu della DAW per il parametro (automazione e controller), se la DAW lo offre |
| Trascinare sullo schermo | muove i comandi disegnati lì |
| Angolo della finestra | la ridimensiona |

**Snapshot.** I tasti numerati tengono 8 versioni dei comandi (16 nei plug-in MIDI). Shatter ha al loro posto 16 scene, OrbitDrum e AmenBreak i pattern.

- **Clic:** richiama. Se il tasto è vuoto, memorizza.
- **Maiusc+clic:** sovrascrive.
- **Alt+clic:** svuota.

**Altre cose utili**

- I comandi sbiaditi in quel momento non agiscono.
- **Sync** aggancia i tempi alla DAW. Al posto della velocità in Hz si sceglie un valore di nota.
- **Load** apre un WAV, AIFF o FLAC. Di solito si può anche trascinare il file sulla finestra.
- Comandi, snapshot e suoni caricati si salvano con il progetto della DAW.
- **Scatter**, dove c'è, propone un suono a caso.

## Effetti

### [Cex GrainDelay](docs/GrainDelay.md)

Delay fatto di piccoli grani, su quattro secondi di suono.

![Cex GrainDelay](docs/img/GrainDelay_grain.png)

**Per iniziare:** trascina il segno sullo schermo, di lato Time e in alto Pitch. Le quattro manopole *Random* spargono i grani. **Freeze** ferma il suono registrato, il modo **Delay** lo trasforma in un'eco a più ripetizioni.

### [Cex Dynamics](docs/Dynamics.md)

Inviluppo, vactrol, follower, compressore, filtro e Lorenz, su due canali.

![Cex Dynamics](docs/img/Dynamics_env.png)

**Per iniziare:** scegli **Comp** e trascina la soglia tratteggiata finché GR si muove. Le altre funzioni cambiano il senso di Shape e Mod: è scritto sotto le manopole. **Side** in *Excite* ascolta la sidechain.

### [Cex Filter](docs/Filter.md)

Filtro stereo con quattro modi, LFO e inviluppo.

![Cex Filter](docs/img/Filter_lp4.png)

**Per iniziare:** trascina il punto per Cutoff e Res. **Spread** allontana i due canali, **Env > Cut** fa seguire al filtro il volume. Con Res molto alta il filtro suona da solo: attenzione al volume.

### [Cex Reverb](docs/Reverb.md)

Riverbero con due modelli, Classic e Space.

![Cex Reverb](docs/img/Reverb_classic.png)

**Per iniziare:** trascina il punto a 1 kHz per la durata e la linea *Damping* per scurire. **Duck** abbassa la coda mentre arriva suono, **Freeze** la trattiene. In *Space* si aggiungono grandezza e Pitch.

### [Cex ModalFx](docs/ModalFx.md)

Trasforma qualunque suono in una corda, una barra o una campana.

![Cex ModalFx](docs/img/ModalFx_morph.png)

**Per iniziare:** mandagli una batteria, scegli **Bell** e trascina il punto: di lato l'intonazione, in alto lo smorzamento. **MIDI Notes** lo accorda con le note di un'altra traccia, **Cust.** prende i modi da un tuo file.

### [Cex CrossMod](docs/CrossMod.md)

Incrocia la traccia con un oscillatore o con la sidechain: modulazione ad anello, vocoder, Shift, Doppler e altro.

![Cex CrossMod](docs/img/CrossMod_diode.png)

**Per iniziare:** in *X-Mod* gira **Algo** da un capo all'altro. Verso il massimo c'è il vocoder: metti una voce sulla traccia. Per usare un altro suono come portante scegli **Side** e collega la sidechain nella DAW.

### [Cex Resonator](docs/Resonator.md)

La traccia fa suonare corde, piastre, campane o un synth ad accordi.

![Cex Resonator](docs/img/Resonator_sympa.png)

**Per iniziare:** mandagli una percussione e prova i modelli. Il punto muove Structure e Freq. Con **MIDI** le note lo accordano, fino a quattro alla volta.

### [Cex Granular](docs/Granular.md)

Quattro secondi in memoria, riletti a grani, allungati, in ripetizione o come spettri.

![Cex Granular](docs/img/Granular_dense.png)

**Per iniziare:** alza **Density** sopra la metà per una nuvola, poi accendi **Freeze** e sposta **Position**. Con **Load** la memoria si riempie con un tuo file.

### [Cex Spectral](docs/Spectral.md)

Smonta il suono in uno spettro e lo ricostruisce.

![Cex Spectral](docs/img/Spectral_scrub.png)

**Per iniziare:** trascina sulla registrazione: si accende **Scrub** e il suono si legge alla velocità di *Speed*, anche fermo. **Freeze** tiene lo spettro, **Quant** e **Glitch** lo rovinano.

### [Cex Shatter](docs/Shatter.md)

Dieci effetti glitch su una griglia di 16 passi, con 16 scene.

![Cex Shatter](docs/img/Shatter.png)

**Per iniziare:** disegna qualche blocco e premi Play nella DAW. I tasti **Punch** fanno suonare un effetto finché li tieni premuti. Le note da C1 a D#2 scelgono la scena.

## Strumenti

Tutti e tredici hanno la stessa [griglia di modulazioni](#modulazioni-degli-strumenti) e la scelta delle voci, fino a 8. Con una voce sono monofonici (Ambient ne ha almeno 2). **Strings parte con una voce e ModalVoice con due:** per gli accordi alzale.

### [Cex TableOsc](docs/TableOsc.md)

Oscillatore a tabelle: 64 forme d'onda in fila.

![Cex TableOsc](docs/img/TableOsc_table.png)

**Per iniziare:** scegli un banco e trascina il cerchio per **Position**. Aggiungi un **Warp** e **Unison**. Si può caricare un proprio WAV.

### [Cex Additive](docs/Additive.md)

Due spettri di 32 armoniche da disegnare, e Morph per passare dall'uno all'altro.

![Cex Additive](docs/img/Additive_spectrum.png)

**Per iniziare:** disegna le barre di A, passa a B e scegli una forma pronta, poi muovi **Morph**. **Stretch** porta verso la campana.

### [Cex Gendy](docs/Gendy.md)

Synth stocastico dal GENDYN di Xenakis: l'onda è un poligono che cambia a ogni ciclo.

![Cex Gendy](docs/img/Gendy_polygon.png)

**Per iniziare:** tieni una nota e alza **Amp Step** e **Dur Step**. **Spread** decide quanto può stonare: a zero è intonato.

### [Cex Pulsar](docs/Pulsar.md)

Treni di impulsi: la velocità è la nota, il contenuto degli impulsi è il timbro.

![Cex Pulsar](docs/img/Pulsar_train.png)

**Per iniziare:** muovi **Vowel** per le vocali e **Cycles** per la durata degli impulsi. In **Rhythm** il treno diventa un ritmo.

### [Cex Terrain](docs/Terrain.md)

Un punto gira su una superficie e l'altezza che incontra è il suono.

![Cex Terrain](docs/img/Terrain_relief.png)

**Per iniziare:** tieni una nota, trascina il cerchio per spostare l'orbita e la **R** per allargarla. Cambia le due superfici e muovi **Morph**. **Eco** usa meno CPU.

### [Cex Ambient](docs/Ambient.md)

Tessiture lente: nuvola di grani, corde, ritmi e delay.

![Cex Ambient](docs/img/Ambient_gauges.png)

**Per iniziare:** tieni un accordo e premi Play nella DAW: partono anche i ritmi. Con il mixer scegli quanto si sente ogni parte.

### [Cex MacroVoice](docs/MacroVoice.md)

24 modelli di sintesi, tutti con gli stessi tre comandi.

![Cex MacroVoice](docs/img/MacroVoice_strike.png)

**Per iniziare:** clicca un modello e gira **Harmonics**, **Timbre** e **Morph**: sotto c'è scritto cosa fanno. **Ping** suona da solo, **Hold** dura quanto il tasto.

### [Cex Strings](docs/Strings.md)

Corde pizzicate, percosse, sfregate o soffiate, con una cassa.

![Cex Strings](docs/img/Strings_bench.png)

**Per iniziare:** scegli l'eccitatore (*Pluck, Mallet, Bow, Blow*) e il modello, poi una cassa in **Body**. Alza **Voices** per gli accordi e **Strum** per sgranarli.

### [Cex ShapeOsc](docs/ShapeOsc.md)

48 oscillatori diversi, tutti con *Timbre* e *Color*.

![Cex ShapeOsc](docs/img/ShapeOsc_atlas.png)

**Per iniziare:** clicca un modello sulla mappa e trascina il punto sull'onda. **Chord** trasforma ogni nota in un accordo, **Strike** è adatto a campane e percussioni.

### [Cex ModalVoice](docs/ModalVoice.md)

Un corpo suonato con l'arco, col soffio o con un colpo.

![Cex ModalVoice](docs/img/ModalVoice_chart.png)

**Per iniziare:** dosa **Bow**, **Blow** e **Strike**, poi trascina in verticale sul grafico per cambiare il corpo. Prova gli otto materiali.

### [Cex TideOsc](docs/TideOsc.md)

Una sola onda con due pendenze, da piegare e filtrare.

![Cex TideOsc](docs/img/TideOsc_scope.png)

**Per iniziare:** trascina il punto sull'onda e poi **Smooth**: sotto la metà filtra, sopra ripiega. **Chord** e **Phase** la moltiplicano per quattro.

### [Cex Wavetable](docs/Wavetable.md)

64 onde su una mappa e un percorso che ci cammina sopra.

![Cex Wavetable](docs/img/Wavetable_path.png)

**Per iniziare:** scegli un punto sulla mappa e alza **Orbit**: il suono comincia a girare. **Speed** e **Path** cambiano il giro.

### [Cex HarmOsc](docs/HarmOsc.md)

Sedici armoniche e due dossi che decidono quali si sentono.

![Cex HarmOsc](docs/img/HarmOsc_bench.png)

**Per iniziare:** trascina i cerchi 1 e 2. **Main** e **Perm** sono due versioni dello stesso suono: alzale tutte e due e apri **Width**.

## Modulazioni degli strumenti

La griglia collega dodici sorgenti ai comandi del suono, con al massimo **otto collegamenti**.

- **Collegare:** trascina una sorgente su una manopola, oppure clicca una casella vuota della griglia.
- **Quantità:** trascina la casella, da -100% a +100%.
- **Togliere:** doppio clic sulla casella.
- **Anelli attorno alle manopole:** fin dove arriva la modulazione. Il punto bianco è il valore di adesso.

**Le sorgenti** sono inviluppo (*Env*), *LFO*, velocity, rotella e due modulatori, **Mod A** e **Mod B**, con quattro uscite ciascuno. Per ogni modulatore si sceglie un motore, e **Edit** ne apre l'editor:

| Motore | Cosa fa |
|---|---|
| Tide | onde e inviluppi di forma variabile |
| Drunk | valori casuali che camminano |
| Segment | fino a sei segmenti: inviluppi e piccole sequenze |
| Keyframe | dissolvenze fra punti salvati |
| Euclid | quattro ritmi a tempo |

Con **Free** il modulatore è uno per tutte le note, con **Note** ogni nota ha il suo. I dettagli sono nella [scheda di TableOsc](docs/TableOsc.md#modulazioni).

## Drum machine

### [Cex OrbitDrum](docs/OrbitDrum.md)

Otto anelli di lunghezza diversa che girano insieme.

![Cex OrbitDrum](docs/img/OrbitDrum_map.png)

**Per iniziare:** accendi i punti sugli anelli, poi cambia **Steps** a uno di loro: si sfasa dagli altri. In **Steps** disegni velocity, probabilità e ripetizioni. Carica i tuoi suoni con **Load**. Le note da C1 a G1 suonano gli otto anelli. Ha quattro uscite stereo, da attivare nella DAW.

### [Cex AmenBreak](docs/AmenBreak.md)

L'Amen break scritto passo per passo, tagliato e rimontato.

![Cex AmenBreak](docs/img/AmenBreak_cut.png)

**Per iniziare:** premi Play nella DAW e alza **Chop**. **Ghost**, **Roll** e **Drop** cambiano i colpi, **New** crea altre variazioni, **Fill** e **Stutter** si suonano dal vivo.

**I suoni:** il plug-in ne ha cinque interni, calcolati. I kit *Funk '69*, *Jungle '94* e *Modern DnB* usano campioni con licenza personale che **non sono inclusi**: se mancano, suonano quelli interni. Con **Load** puoi usare i tuoi.

## Plug-in MIDI

Non producono un suono proprio, a parte **Listen**: mandano note a un altro strumento.

### Come si collegano

**In Bitwig:** mettili nella catena, prima dello strumento.

**In Live:** Live non accetta i VST3 come effetti MIDI, quindi servono due tracce.

1. Metti il plug-in su una traccia MIDI.
2. Su un'altra traccia MIDI metti lo strumento.
3. In *MIDI From* della seconda traccia scegli la prima e, nel menu sotto, il plug-in.
4. Metti *Monitor* su *In* e premi Play.

**Come clip:** il riquadro *Clip MIDI* si trascina in una traccia e lascia le note scritte.

### [Cex Permute](docs/Permute.md)

Suona fino a otto note in un ordine che ha un numero: lo stesso numero ridà la stessa melodia.

![Cex Permute](docs/img/Permute.png)

**Per iniziare:** scegli scala e tonica, poi alza **Change** per far cambiare più note. **Keys** usa le note che tieni premute.

### [Cex RandomSeq](docs/RandomSeq.md)

Ritmi e note a caso per tre voci, con una memoria che li fa tornare.

![Cex RandomSeq](docs/img/RandomSeq.png)

**Per iniziare:** accendi *Rhythm* e *Notes* in *Déjà vu* e porta **Amount** verso il centro: le note si fissano in un loop. **Lock** lo ferma.

### [Cex DrumMap](docs/DrumMap.md)

Cassa, rullante e charleston da una mappa di ritmi.

![Cex DrumMap](docs/img/DrumMap.png)

**Per iniziare:** collegalo a un Drum Rack e trascina il punto sulla mappa. Le tre **Density** aggiungono o tolgono colpi, **Drift** rende il ritmo irregolare.

### [Cex Conductor](docs/Conductor.md)

Compone musica lenta a cinque parti su accordi che cambiano.

![Cex Conductor](docs/img/Conductor.png)

**Per iniziare:** accendi **Listen** e premi Play. Poi manda ogni parte a uno strumento diverso con il suo canale: 1 melodia, 2 basso, 3 accordi, 4 Ghost, 10 percussioni. **New take** scrive altra musica con gli stessi comandi.

## Se qualcosa non va

| Problema | Cosa controllare |
|---|---|
| Il plug-in non compare | la cartella `.vst3` va copiata intera; rifai la scansione; installa [Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe) |
| Windows non lascia sostituire un file | la DAW lo sta usando: chiudila |
| Una drum machine o un plug-in MIDI tace | premi Play nella DAW, controlla *Play* nel plug-in e, se serve, spegni *Sync* |
| In Live il plug-in MIDI non arriva allo strumento | *MIDI From* sulla traccia giusta, il plug-in nel menu sotto, *Monitor* su *In* |
| Si sente una nota sola | alza **Voices** |
| Side non fa niente | collega la sidechain nella DAW |
| Le copie di Conductor non si vedono | la DAW le tiene in processi separati: usa una copia sola |
| Troppa CPU | meno voci; in Terrain accendi **Eco** |

## Per chi sviluppa

- [Compilare](docs/COMPILARE.md), anche per ottenere la versione **CLAP**
- [Roadmap](docs/ROADMAP.md) e [mockup](docs/mockup/)
- [Crediti e licenze](docs/CREDITI.md)
- In fondo a ogni scheda ci sono le differenze dal device Max for Live, i file e le prove.

## Licenza

[GNU AGPLv3](LICENSE), Copyright 2026 cexmax72. Il codice sorgente dei pacchetti è quello di questo repository. Le parti di altri autori tengono la loro licenza: vedi [crediti](docs/CREDITI.md).

"VST" è un marchio di Steinberg Media Technologies GmbH. Questo non è un prodotto Mutable Instruments: i plug-in hanno nomi propri, "Cex" più il nome.
