# Cex CrossMod

Mette insieme due suoni, la traccia e una portante: sei algoritmi di modulazione incrociata, vocoder, spostatore di frequenza, Doppler, Chebyshev e operazioni sui bit. La portante è un oscillatore interno o la sidechain. VST3 e CLAP, interfaccia **Transfer Map**. Versione 1.0.0, 24/12/2026: costruito e controllato in automatico, da provare in Live e Bitwig.

![Diode](img/CrossMod_diode.png)

## Pannello

Lo schermo ha tre parti: a sinistra cosa fa l'algoritmo, al centro le onde di modulatore, portante e uscita, a destra i tre spettri. La parte sinistra cambia con il modo.

| Modo | Schermo | Punto da trascinare |
|---|---|---|
| **X-Mod** | La mappa dell'algoritmo: il colore è l'uscita per ogni coppia di valori, portante in orizzontale e modulatore in verticale. I puntini sono il suono del momento | Livelli di portante e modulatore |
| **X-Mod, vocoder** | Venti bande del modulatore, venti dell'uscita, e linee che dicono quale apre quale | – |
| **Shift** | Frequenza in ingresso e in uscita, per le due bande laterali. Con Side, la fase della portante | Spostamento in Hz, o fase |
| **Doppler** | La testa vista dall'alto e il suono che le gira intorno | Centro del giro |
| **Cheby, Bits** | La mappa, come in X-Mod | Livelli |

Doppio clic sul punto: valori di partenza.

- **Algo e Timbre** cambiano nome e valore con il modo. In X-Mod Algo passa da Xfade a Fold, Diode, Ring, XOR, Comp e Vocoder; verso il massimo il vocoder congela le bande. In Cheby è l'ordine da 1 a 16, in Bits i bit da 16 a 1.
- **Carrier:** Side usa la sidechain, Sine, Tri e Saw l'oscillatore con Freq e Fine. Nel vocoder le tre forme diventano Saw, Pulse e Noise, e i tasti lo dicono.
- **Swap:** scambia traccia e sidechain, quando la portante è Side.
- **Levels:** guadagno di portante e modulatore. In Shift diventano Feedback e Shift mix.
- **Noise:** aggiunge rumore al vocoder sulle consonanti.
- **Doppler:** Small, Mid e Large sono la grandezza dello spazio; Rate e Radius il giro.
- **Snapshot:** un clic richiama, o memorizza se è vuoto. Maiusc+clic sovrascrive, Alt+clic svuota.
- I comandi che in quel momento non agiscono sono sbiaditi.

**Se la sidechain è collegata mentre suona l'oscillatore interno:** in X-Mod ne piega l'altezza, in Shift si somma alla traccia. Lo fa anche il device M4L; qui lo schermo lo scrive.

![Vocoder](img/CrossMod_vocoder.png)
![Shift](img/CrossMod_shift.png)
![Doppler](img/CrossMod_doppler.png)
![Cheby](img/CrossMod_cheby.png)

## Differenze dal device Max for Live

Il device corrispondente è `cex_audio_CrossMod`.

- I motori sono gli stessi.
- **Ritardo:** il plug-in lo dichiara alla DAW, 66 campioni a 44,1 e 48 kHz (1,5 ms), 228 a 96 e 456 a 192. Il suono diretto aspetta quello elaborato, quindi Dry/Wet non colora il suono in Xfade, Cheby e Bits.
- **Cambi di Mode, Source e Space:** passano da un breve silenzio, circa 15 ms, invece di fare un clic.
- **Sopra i 70 kHz** il nucleo lavora comunque fra 44,1 e 50 kHz, così le bande del vocoder restano dove sono.
- **Cheby** toglie la componente continua: la mappa mostra il segnale prima di quel filtro.
- **Launchpad:** non c'è ancora. Dipende dalla prova 8 della [fase 0](FASE0.md).
- **Roto-Control:** i parametri sono nell'ordine delle pagine del device M4L.

## Com'è fatto

| File | Cosa |
|---|---|
| `dsp/crossmod/Xmod.h`, `Tables.h` | algoritmi, vocoder, oscillatori, spostatore (MIT, vedi [crediti](CREDITI.md)); le tabelle si rifanno con `tools/crossmod_tables.js` |
| `dsp/crossmod/modes.genexpr`, `ModesEngine.h` | Doppler, Cheby e Bits, tradotti da gen~ |
| `dsp/crossmod/sibil.genexpr`, `SibilEngine.h` | Noise, tradotto da gen~ |
| `dsp/crossmod/CrossModEngine.h` | catena completa: ingressi, livelli, cambi, ritardo, uscita |
| `plugins/crossmod/Processor.*`, `Editor.*` | parametri, sidechain, stato e pannello |

## Prove (24/12/2026)

- **Motori contro Max**, a 44,1 kHz. X-Mod, vocoder e Shift: sedici casi da 2 secondi, fra -70 e -111 dB rispetto a `vb.mi.wrps~` (`tools/max_wrps.js`). Doppler, Cheby e Bits: sei casi, -152 dB rispetto al codice del device (`tools/max_modes.js`). Noise: due casi, identici, con il rumore sostituito da un valore fisso.
- **Plug-in contro motori:** dieci casi con blocchi da 64 e 777 campioni, sotto -140 dB. In Fold con la sidechain che piega l'oscillatore, -85 dB: gli arrotondamenti si sommano nella fase.
- **`crossmod_test`:** ritardo vero e dichiarato a quattro frequenze, spostamento in Hz, vocoder, Noise, sidechain assente, mono e stereo, Swap, Doppler, cambi senza scatti, mappa di Cheby e Bits contro il motore, ingresso mono, snapshot, stato; valori a caso a 44,1, 48, 96 e 192 kHz; clic e trascinamenti simulati sui comandi.
- **Carico:** a 48 kHz meno dell'1% di un core, circa 2% nel vocoder; a 192 kHz circa 5%.
- **`vst3_check` e `clap_check`:** si caricano, suonano e conservano lo stato.
- **Da provare a mano:** Live, Bitwig e Roto-Control; la sidechain da una traccia vera; la finestra del CLAP.
