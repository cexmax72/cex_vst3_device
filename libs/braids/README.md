# braids, stmlib

Motore di [Cex ShapeOsc](../../docs/ShapeOsc.md): sorgenti di `braids` e `stmlib` da [pichenettes/eurorack](https://github.com/pichenettes/eurorack), Copyright 2012-2015 Emilie Gillet, nella versione a 64 bit per Max di [Volker Böhm](https://github.com/v7b1/vb.mi-dev), Copyright 2019. Licenza MIT: il testo è in ogni file e in [docs/CREDITI.md](../../docs/CREDITI.md). Mancano i file che qui non servono.

Modifiche del 2026, segnate con `cex` nel codice:

- `stmlib/utils/random.*`: i numeri casuali sono separati per ogni thread, e ogni oscillatore tiene i suoi.

La memoria dell'oscillatore si azzera prima di partire (`dsp/shapeosc/Model.cpp`), perché l'originale non dà un valore a tutti i suoi dati.

Questo non è un prodotto Mutable Instruments.
