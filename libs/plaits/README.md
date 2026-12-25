# plaits, stmlib

Motore di [Cex MacroVoice](../../docs/MacroVoice.md): sorgenti di `plaits/dsp` e `stmlib` da [pichenettes/eurorack](https://github.com/pichenettes/eurorack), Copyright 2012-2021 Emilie Gillet, nella versione a 64 bit per Max di [Volker Böhm](https://github.com/v7b1/vb.mi-dev), Copyright 2019. Licenza MIT: il testo è in ogni file e in [docs/CREDITI.md](../../docs/CREDITI.md). Mancano i file che qui non servono.

Modifiche del 2026, segnate con `cex` nel codice:

- `plaits/dsp/dsp.h`, `stmlib/utils/random.*`: frequenza di campionamento e numeri casuali sono separati per ogni thread.
- `plaits/dsp/fm/dx_units.h`: `int64_t(1) << 52` invece di `1L << 52`, sbagliato su Windows.
- `plaits/dsp/engine/wavetable_engine.cc`: con un comando al 100% leggeva fuori dalla tabella delle onde.
- `stmlib/utils/buffer_allocator.h`: tolta una scritta di prova sulla console.

Questo non è un prodotto Mutable Instruments.
