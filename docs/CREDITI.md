# Crediti e licenze

Il progetto è sotto [GNU AGPLv3](../LICENSE). Usa anche:

| Dove | Fonte | Licenza |
|---|---|---|
| `dsp/graindelay` | algoritmi di `beads/dsp`, [pichenettes/eurorack](https://github.com/pichenettes/eurorack), Copyright 2017 Emilie Gillet | MIT, testo sotto |
| `dsp/dynamics` | algoritmi di `streams`, stesso repository, Copyright 2014 Emilie Gillet | MIT, testo sotto |
| `dsp/filter/Ripples.h` | emulazione per VCV Rack di Tyler Coy (Alright Devices), Copyright 2020; scala dei livelli dal port per Max di [Volker Böhm](https://vboehm.net), Copyright 2020 | GNU GPL v3 o successiva; versione modificata nel 2026 |
| `dsp/reverb/Plate.h` | `clouds/dsp/fx/reverb.h`, stesso repository, Copyright 2014 Emilie Gillet; versione per Max di [Volker Böhm](https://vboehm.net), Copyright 2019 | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/reverb/space.genexpr` | struttura del riverbero Oliverb di Matthias Puech (Parasites), da `clouds`, Copyright 2014 Emilie Gillet | MIT, testo sotto |
| `dsp/modalfx/Resonator.h` | risonatore di `elements/dsp`, stesso repository, Copyright 2014 Emilie Gillet; versione per Max di [Volker Böhm](https://vboehm.net), Copyright 2019 | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/crossmod/Xmod.h`, `Tables.h` | algoritmi e tabelle di `warps/dsp` e `stmlib`, stesso repository, Copyright 2014 Emilie Gillet; versione per Max di [Volker Böhm](https://vboehm.net), Copyright 2019 | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/resonator/Voices.h`, `Unit.h` | `rings/dsp` e `stmlib`, stesso repository, Copyright 2015 Emilie Gillet; versione per Max di [Volker Böhm](https://vboehm.net), Copyright 2019-2020; accordi della variante `BRYAN_CHORDS` della stessa versione | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/granular/Grains.h` | `clouds/dsp` e `stmlib`, stesso repository, Copyright 2014 Emilie Gillet; versione per Max di [Volker Böhm](https://vboehm.net), Copyright 2019; finestre a rampa e grani al contrario da Parasites di Matthias Puech | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/spectral/SpectralEngine.h` | usa il vocoder di fase di `dsp/granular/Grains.h`; lo schema è quello di `vb.mi.pvoc~` di Volker Böhm, Copyright 2019 | MIT, testo sotto |
| `dsp/spectral/Reel.h` | codice nostro (`scrub.genexpr` di `cex_audio_Spectral`); l'idea è lo `scrubber~` di Eric Lyon, *Designing Audio Objects for Max/MSP and Pd*, cap. 8 | AGPLv3, come il progetto |
| `dsp/tableosc` | codice nostro (`cex_instr_TableOsc`); idee da Wakefield e Taylor, *Generating Sound & Organizing Time*, cap. 9, e da Eric Lyon, *Designing Audio Objects for Max/MSP and Pd*, cap. 5 | AGPLv3, come il progetto |
| `dsp/additive` | codice nostro (`cex_instr_Additive`); la ricerca della nota nei WAV segue l'autocorrelazione normalizzata di McLeod e Wyvill, *A Smarter Way to Find Pitch* (2005) | AGPLv3, come il progetto |
| `dsp/gendy` | codice nostro (`cex_instr_Gendy`); idee da Iannis Xenakis, *Formalized Music*, cap. XIII-XIV, da Eric Lyon, *Designing Audio Objects for Max/MSP and Pd*, cap. 13, e, per il dente di sega, da Wakefield e Taylor, *Generating Sound & Organizing Time*, cap. 10 | AGPLv3, come il progetto |
| `dsp/pulsar` | codice nostro (`cex_instr_Pulsar`); la sintesi pulsar è di Curtis Roads, *Microsound*, cap. 4 | AGPLv3, come il progetto |
| `dsp/terrain` | codice nostro (`cex_instr_Terrain`); l'idea dell'orbita su una superficie è di Wakefield e Taylor, *Generating Sound & Organizing Time*, cap. 9 | AGPLv3, come il progetto |
| `dsp/ambient` | codice nostro (`cex_instr_Ambient`); l'idea di riunire grani, corde, ritmi e delay viene da AMBIENTWS: nessun codice preso | AGPLv3, come il progetto |
| `libs/plaits` | `plaits/dsp` e `stmlib`, stesso repository, Copyright 2012-2021 Emilie Gillet; versione a 64 bit per Max di [Volker Böhm](https://vboehm.net), Copyright 2019 | MIT, testo sotto; modifiche del 2026 elencate in `libs/plaits/README.md` |
| `dsp/macrovoice` | codice nostro (`cex_instr_MacroVoice`) intorno a `libs/plaits` | AGPLv3, come il progetto |
| `dsp/strings` | codice nostro (`cex_instr_Strings`) intorno a `dsp/resonator/Voices.h` | AGPLv3, come il progetto |
| `libs/braids` | `braids` e `stmlib`, stesso repository, Copyright 2012-2015 Emilie Gillet; versione a 64 bit per Max di [Volker Böhm](https://vboehm.net), Copyright 2019 | MIT, testo sotto; modifiche del 2026 elencate in `libs/braids/README.md` |
| `dsp/shapeosc` | codice nostro (`cex_instr_ShapeOsc`) intorno a `libs/braids` | AGPLv3, come il progetto |
| `libs/elements` | `elements` e `stmlib`, stesso repository, Copyright 2012-2015 Emilie Gillet; versione a 64 bit per Max di [Volker Böhm](https://vboehm.net), Copyright 2019 | MIT, testo sotto; modifiche del 2026 elencate in `libs/elements/README.md` |
| `dsp/modalvoice` | codice nostro (`cex_instr_ModalVoice`) intorno a `libs/elements` | AGPLv3, come il progetto |
| `libs/tides2`, accordi di `dsp/tideosc/Synth.h` | `tides2` e `stmlib`, stesso repository, Copyright 2017 Emilie Gillet; versione a 64 bit per Max di [Volker Böhm](https://vboehm.net), Copyright 2020; quattro copie sfasate da `cex.tide4~`, nostro | MIT, testo sotto; vedi `libs/tides2/README.md` |
| `dsp/tideosc` | codice nostro (`cex_instr_TideOsc`) intorno a `libs/tides2` | AGPLv3, come il progetto |
| `dsp/wavetable/Waves.cpp`, `dsp/wavetable/Model.h` | onde e algoritmo di `tides`, stesso repository, Copyright 2013-2014 Emilie Gillet; riscritto in virgola mobile | MIT, testo sotto e in `Waves.cpp` |
| `dsp/wavetable/Synth.h` | codice nostro (`cex_instr_Wavetable`) | AGPLv3, come il progetto |
| `dsp/harmosc/Model.h` | modo Two Bumps di Matthias Puech (Parasites), da `tides`, Copyright 2014 Emilie Gillet; riscritto in virgola mobile | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/harmosc/Synth.h` | codice nostro (`cex_instr_HarmOsc`) | AGPLv3, come il progetto |
| `dsp/orbitdrum/*` | codice nostro (`cex_instr_OrbitDrum`), anche i suoni interni; il filtro usa le formule pubblicate da Andrew Simper (Cytomic) | AGPLv3, come il progetto |
| `dsp/amenbreak/*` | codice nostro (`cex_instr_amenbreak`), anche i suoni interni; il primo ritmo segue la trascrizione di "Amen, Brother" su Wikipedia. I campioni di Splice non sono distribuiti | AGPLv3, come il progetto |
| `dsp/permute/*` | codice nostro (`cex_midi_Permute`); l'idea viene dalle permutazioni di Mersenne nel libro di van der Miesen, Swap dai "plain changes" delle campane inglesi | AGPLv3, come il progetto |
| `dsp/randomseq/Chance.h`, `Tables.h` | algoritmi e tabelle di `marbles`, [pichenettes/eurorack](https://github.com/pichenettes/eurorack), Copyright 2015 Emilie Gillet; collegamenti della versione per Max di [Volker Böhm](https://vboehm.net) | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/randomseq/Patterns.h`, `Player.h` | codice nostro (`cex_midi_RandomSeq`); idee dei ritmi dal libro di Hollos, *Creating Rhythms* | AGPLv3, come il progetto |
| `dsp/drummap/Map.h` | mappa e interpolazione di `grids`, [pichenettes/eurorack](https://github.com/pichenettes/eurorack), Copyright 2011-2012 Emilie Gillet | GNU GPL v3 o successiva; versione modificata nel 2026 |
| `dsp/drummap/Pattern.h`, `Player.h` | codice nostro (`cex_midi_DrumMap`) | AGPLv3, come il progetto |
| `dsp/conductor/*` | codice nostro (`cex_midi_Conductor`, `cex_midi_Part`). L'idea viene da AMBIENTWS: nessun codice letto o usato | AGPLv3, come il progetto |
| `dsp/mod/Tide.h` | generatore di pendenze di `tides2`, stesso repository, Copyright 2017 Emilie Gillet | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/mod/Drunk.h` | modo Two Drunks di Matthias Puech (Parasites), da `tides`, Copyright 2014 Emilie Gillet; Evolve e Breath sono nostri | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/mod/segments.genexpr`, `keyframer.genexpr` | algoritmi di `stages` e `frames`, stesso repository, Copyright Emilie Gillet | MIT, testo sotto; versione modificata nel 2026 |
| `dsp/mod/ModTables.h`, onde di `Modulators.h` | tabelle di `tides2`, `tides` e `frames`, stesso repository, Copyright Emilie Gillet | MIT, testo sotto |
| `dsp/mod/euclid.genexpr` | codice nostro (`cex_mod_Euclid`) | AGPLv3, come il progetto |
| `dsp/resonator/comb.genexpr` | idea delle quattro corde su due lati: Parasites di Matthias Puech | codice nostro |
| `dsp/resonator/Materials.h` | rapporti dei modi dal manuale di Csound (appendice) e, per la campana da chiesa, da Fletcher 1993 | solo dati numerici |
| `dsp/crossmod/modes.genexpr` | idea dei modi Doppler, Chebyshev e bit: Parasites di Matthias Puech | codice nostro |
| `dsp/shatter/*` | codice nostro (`cex_audio_Shatter`). L'idea viene da [Glitch²](https://illformed.com/glitch/) di Illformed, di cui è stata letta solo la pagina pubblica: codice, grafica, nome e parametri sono nostri | AGPLv3, come il progetto |
| `libs/clap-juce-extensions`, CLAP | [free-audio](https://github.com/free-audio) | MIT |
| JUCE | [juce-framework](https://github.com/juce-framework/JUCE) | usato con AGPLv3 |

Questo non è un prodotto Mutable Instruments.

## MIT

Copyright 2012-2021 Emilie Gillet. Copyright 2019-2020 Volker Böhm (`Plate.h`, `Resonator.h`, `Xmod.h`, `Voices.h`, `Grains.h`, `libs/plaits`, `libs/braids`, `libs/elements`, `libs/tides2`).

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
