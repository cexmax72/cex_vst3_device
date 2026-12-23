# Cex GrainDelay

Delay granulare e multitap su un nastro di quattro secondi. VST3 e CLAP, interfaccia **Tape Machine**. Versione 1.0.0, 23/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Modo Grain](img/GrainDelay_grain.png)

## Pannello

- **Nastro:** il suono appena registrato entra da REC e scorre fino a OLD, quattro secondi dopo. I grani, o i tap nel modo Delay, si accendono nel punto che stanno leggendo.
- **Testina verde:** è Time. Si trascina lungo il nastro.
- **RND:** le manopole piccole danno a ogni grano un valore a caso di Time, Size, Shape e Pitch.
- **Seed:** suona un grano solo. Con Latch spento e Density al centro si suona a mano.
- **Brake:** è Freeze. Ferma la registrazione e tiene gli ultimi quattro secondi.
- **Splicing:** Reverse, Normalize, Fade e Shuffle modificano il nastro e tirano il freno da soli. Undo annulla l'ultima modifica, finché il freno è tirato.
- **Snapshot:** un clic richiama, o memorizza se la lampada è vuota. Maiusc+clic sovrascrive, Alt+clic svuota. Freeze e i tasti a impulso non ne fanno parte.
- **Manopole:** trascinare, rotella, Maiusc per i movimenti fini, doppio clic per il valore di partenza, tasto destro per il menu della DAW.
- La finestra si ridimensiona dall'angolo, da 720 a 2400 pixel.

Nel modo **Delay** Time, Size, Shape e Density diventano Taps, Tone, Env e Time. Gliss e i RND di Size e Pitch non agiscono e sono sbiaditi.

![Modo Delay](img/GrainDelay_delay.png)
![Freno tirato](img/GrainDelay_freeze.png)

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
| `plugins/graindelay/Processor.*` | parametri, tempo della DAW, operazioni sul nastro, stato |
| `plugins/graindelay/Editor.*` | pannello |
| `plugins/common` | snapshot, comandi e disegno, da riusare negli altri plug-in |

Le operazioni sul nastro lavorano su una seconda copia, a nastro fermo, e poi le due copie si scambiano: il thread audio non aspetta mai.

## Prove (23/12/2026)

- **Motore contro Max** (`tools/max_compare.js`, casi in `dsp/graindelay/confronto.json`): dieci casi di 7 secondi a 44,1 kHz, differenza sotto -150 dB, cioè solo arrotondamento. Il caso Dirty tape è confrontato solo fino a 1,95 s, prima che agisca il rumore casuale.
- **Plug-in contro motore:** blocchi da 64 e 777 campioni, sotto -148 dB.
- **`graindelay_test`:** nastro, Undo, Seed, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati su tutti i comandi.
- **Carico a 48 kHz:** 1,5% di un core con i valori di partenza, circa 10% con 32 grani insieme.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control.
