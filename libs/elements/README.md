# elements, stmlib

Motore di [Cex ModalVoice](../../docs/ModalVoice.md): sorgenti di `elements` e `stmlib` da [pichenettes/eurorack](https://github.com/pichenettes/eurorack), Copyright 2012-2015 Emilie Gillet, nella versione a 64 bit per Max di [Volker Böhm](https://github.com/v7b1/vb.mi-dev), Copyright 2019. Licenza MIT: il testo è in ogni file e in [docs/CREDITI.md](../../docs/CREDITI.md). Mancano i file che qui non servono.

Modifiche del 2026, segnate con `cex` nel codice:

- `elements/dsp/resonator.*`: i modi si possono leggere da una tabella, quella dei materiali (`common/cex_material.h`, nostro), con *Inharm* e *Buzz*. Con le istruzioni AVX lavora su quattro modi alla volta.
- `elements/dsp/part.h`: `Quiet()` spegne i corpi quando se ne sceglie un altro.
- `stmlib/utils/random.*`: i numeri casuali sono separati per ogni thread, e ogni voce tiene i suoi.

La memoria di una voce si azzera prima di partire (`dsp/modalvoice/Model.cpp`), perché l'originale non dà un valore a tutti i suoi dati. La frequenza è sempre 48 kHz.

Questo non è un prodotto Mutable Instruments.
