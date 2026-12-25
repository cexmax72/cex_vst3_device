# Cex Strings

Synth di corde: ogni nota pizzica, percuote, sfrega o soffia dentro una corda, che risuona in una piccola cassa. Ha le stesse modulazioni interne di Cex TableOsc. VST3 e CLAP, interfaccia **String Bench**. Versione 1.0.0, 25/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![La corda, la forza, il suono e la cassa](img/Strings_bench.png)

## Schermo

- **La corda,** fra capotasto (*nut*) e ponte (*bridge*). Il punto arancione è dove viene toccata, modulazioni comprese. Il cursore *position* si trascina di lato. È uno schema: mostra quali parziali si muovono, non la forma vera. Le corde sono di più con i modelli Sympathetic e Chords e con Synth.
- **Force on the string:** la forza dell'eccitatore nel tempo. Trascinando di lato si cambia *Time*, in su e in giù *Tone*.
- **Sound:** l'onda dell'ultima nota. Quando nessuno suona è un C2 di prova, calcolato con i comandi di adesso.
- **Body:** quanto la cassa alza o abbassa ogni frequenza, da 60 Hz a 12 kHz.
- Doppio clic su un comando: valore di partenza.

## Suono

- **Sei modelli:** Modal resonator, Sympathetic strings, Inharmonic string, FM voice, Chords, String + reverb. Sotto Structure, Brightness, Damping e Position è scritto che cosa fanno nel modello scelto.
- **Synth:** al posto della corda, un accordo tenuto da oscillatori con un effetto: Formant, Chorus, Reverb, Formant 2, Ensemble, Reverb 2. Qui l'eccitatore non si usa.
- **Eccitatori:** *Pluck* e *Mallet* suonano da soli; *Bow* e *Blow* durano quanto il tasto. *Time* è la durata del contatto (Mallet), l'attacco (Bow e Blow) o la durata del soffio di rumore (Pluck).
- **Noise:** un soffio di rumore aggiunto al colpo.
- **Body:** Guitar, Violin o Box, tre risonanze che non seguono la nota.
- **Strum:** distanza fra le note di un accordo, fino a 120 ms. Con il + si parte dal grave, con il - dall'acuto. Quando è acceso, ogni nota aspetta 8 ms per raccogliere l'accordo.
- **Velo:** con Pluck e Synth regola il volume, con gli altri la forza sulla corda.
- **Width:** a 0% mono, a 100% le due uscite del modello una per lato.
- **Scatter:** Structure, Brightness, Damping, Position ed eccitatore a caso.
- **Voci:** 1, 2, 4 o 8. Con 1 è mono, e ogni nota fa ripartire il colpo.
- Modello, Synth ed eccitatore cambiano con la nota nuova: quello che sta suonando finisce da solo.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota. Contengono i comandi, i collegamenti e i modulatori, ma non i punti di Keyframe.

![Archetto su una corda con la cassa Violin](img/Strings_bow.png)

## Modulazioni

Griglia, modulatori ed editor sono quelli descritti nella [scheda di TableOsc](TableOsc.md#modulazioni). Qui le colonne sono dieci: Structure, Brightness, Damping, Position, Tone, Time, Noise, Body, Pitch e Level. Il 100% vale tutta la corsa della manopola; su Pitch 24 semitoni, su Level 54 dB. All'inizio ci sono tre collegamenti: A 1 > Brightness +12%, A 3 > Position +15% e Vel > Brightness +20%, con A su Drunk.

## Differenze dal device Max for Live

Il device corrispondente è `cex_instr_Strings`.

- **Voci:** ognuna ha una corda completa, quindi un accordo è più ricco: nel device le voci si dividono le risonanze di un solo motore. Si arriva a 8 invece di 4.
- **Velo** agisce su volume o forza. Nel device apre Brightness: qui lo fa il collegamento Vel > Brightness.
- **Modulazioni:** griglia e modulatori interni.
- **Synth con Damping al massimo** non si spegneva mai: ora sfuma in un secondo dopo il tasto.
- **Frequenze alte:** a 88,2 kHz e oltre il motore gira a 44,1 o 48 kHz e poi viene ricampionato, quindi suona uguale.
- **Volume:** otto voci forti insieme trovano un tetto morbido invece di superare 0 dB.
- **In più:** Glide, Scatter, Fine fino a ±100 centesimi e Bend fino a 24 semitoni.
- **Snapshot:** solo 8.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/resonator/Voices.h` | i sei modelli e i sei synth, codice MIT di Emilie Gillet nella versione a 64 bit di Volker Böhm, in comune con Cex Resonator |
| `dsp/strings/Core.h` | eccitatori, cassa e una corda |
| `dsp/strings/Synth.h` | voci, Strum, modulazioni, ricampionamento |
| `dsp/mod`, `plugins/common` | voci, modulazioni, griglia ed editor: comuni a tutti gli instrument |
| `plugins/strings/Processor.*`, `Editor.*` | parametri e schermo |

Questo non è un prodotto Mutable Instruments.

## Prove (25/12/2026)

- **Motore contro Max** (36 casi a 44,1 kHz): i 16 casi senza numeri casuali (Modal e FM pizzicati, i sei synth, Mallet sui sei modelli con le tre casse) coincidono, con uno scarto fra -77 e -153 dB. Le corde pizzicate, Bow e Blow usano numeri casuali, diversi a ogni avvio: lì ho confrontato volume e spettro. Quasi sempre stanno dentro la variabilità dei nostri avvii; negli altri casi ne escono di poco.
- **`strings_test`:** modelli ed eccitatori suonano e si spengono, stesso volume a 48, 96 e 192 kHz, altezza a cinque frequenze, note ripetute, Strum nei due versi, cassa, Width, due copie insieme, stesso suono con blocchi da 1 a 1000 campioni, voci, pedale, collegamenti, tempo, stato, snapshot, valori scritti a mano; note e valori a caso a quattro frequenze; clic e trascinamenti simulati.
- **Carico a 48 kHz:** circa 4-5% di un core con 4 note, fino all'11% con 8. A 192 kHz: circa 10% e 22%.
- **`vst3_check` e `clap_check`:** si caricano, suonano una nota e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la finestra del CLAP.
