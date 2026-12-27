# Cex GrainDelay

Delay granulare e multitap su quattro secondi di suono. VST3 e CLAP, interfaccia **Test Instrument**. Versione 1.0.0, 23/12/2026: costruito e controllato in automatico; provato a mano il 27/12/2026, ok.

![Modo Grain](img/GrainDelay_grain.png)

## Pannello

- **Schermo:** sotto c'è il suono degli ultimi quattro secondi, sopra i grani che lo leggono. La posizione di un grano dice da dove legge e a che altezza, la forma è il suo inviluppo, inclinata da Gliss. Arancione è sinistra, azzurro destra.
- **Segno da trascinare:** di lato Time, in alto Pitch, a semitoni interi (Maiusc per i valori fini). Doppio clic per i valori di partenza. Sulla forma d'onda si muove solo Time.
- **Rettangolo tratteggiato:** fin dove possono arrivare i valori casuali di Time e Pitch.
- **Random:** le quattro manopole danno a ogni grano un valore a caso di Time, Size, Shape e Pitch. I piccoli schermi mostrano la gamma possibile e, tranne per Shape, dove sono caduti i grani.
- **Seed:** suona un grano solo. Con Latch spento e Density al centro si suona a mano.
- **Freeze:** ferma la registrazione e tiene gli ultimi quattro secondi. La forma d'onda diventa azzurra.
- **Reverse, Normalize, Fade, Shuffle:** modificano il suono registrato e accendono Freeze da soli. Undo annulla l'ultima modifica, finché Freeze è acceso.
- **Snapshot:** un clic richiama, o memorizza se il tasto è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Freeze e i tasti a impulso non ne fanno parte.
- **Manopole:** trascinare, rotella, Maiusc per i movimenti fini, doppio clic per il valore di partenza, tasto destro per il menu della DAW.
- La finestra si ridimensiona dall'angolo, da 720 a 2400 pixel.

Nel modo **Delay** Time, Size, Shape e Density diventano Taps, Tone, Env e Time. Taps sceglie quale ripetizione si sente, da ×1 a ×16 volte il tempo di Time: sullo schermo il segno sta nel punto letto dal motore. Gliss e i valori casuali di Size e Pitch non agiscono e sono sbiaditi.

![Modo Delay](img/GrainDelay_delay.png)
![Freeze](img/GrainDelay_freeze.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_GrainDelay`.

- Il motore è lo stesso, tradotto dal gen~.
- I valori sono scritti in secondi, millisecondi e grani al secondo.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/graindelay/graindelay.genexpr` | motore originale del device M4L |
| `dsp/graindelay/GrainDelayEngine.h` | generato da `tools/genexpr2cpp.js`: non modificarlo a mano |
| `plugins/graindelay/Processor.*` | parametri, tempo della DAW, modifiche al suono registrato, stato |
| `plugins/graindelay/Editor.*` | pannello |
| `plugins/common` | snapshot, comandi e disegno; `Panel.h` è lo stile Test Instrument, comune ai plug-in |

Le modifiche lavorano su una seconda copia del suono, mentre la registrazione è ferma, e poi le due copie si scambiano: il thread audio non aspetta mai.

## Prove (23/12/2026)

- **Motore contro Max** (`tools/max_compare.js`, casi in `dsp/graindelay/confronto.json`): dieci casi di 7 secondi a 44,1 kHz, differenza sotto -150 dB, cioè solo arrotondamento. Il caso Dirty tape è confrontato solo fino a 1,95 s, prima che agisca il rumore casuale.
- **Plug-in contro motore:** blocchi da 64 e 777 campioni, sotto -148 dB.
- **`graindelay_test`:** modifiche al suono, Undo, Seed, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati su tutti i comandi; in Delay il segno sullo schermo coincide con il punto letto dal motore.
- **Carico a 48 kHz:** 1,5% di un core con i valori di partenza, circa 10% con 32 grani insieme.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Prove a mano:** fatte dall'utente il 27/12/2026, ok.
