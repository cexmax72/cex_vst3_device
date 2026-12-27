# Compilare

Servono CMake, Ninja e Visual Studio Build Tools 2022, dopo `git submodule update --init --recursive`.

```
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CexFilter_VST3 CexFilter_CLAP
```

Il nome di ogni plug-in è `Cex` più il nome, per esempio `CexGrainDelay` o `CexOrbitDrum`, seguito da `_VST3` o `_CLAP`. Senza `--target` si compila tutto, prove comprese: ci vuole molto di più.

I file si trovano in `build/plugins/Cex<Nome>_artefacts/Release`. I CLAP vanno in `C:\Program Files\Common Files\CLAP`.

## Preparare i pacchetti

Con i VST3 aggiornati in `dist/VST3`:

```powershell
powershell -ExecutionPolicy Bypass -File tools/fai_dist.ps1
```

Crea i quattro zip di `dist`, con licenza e crediti. Solo gli zip vanno nel repository: le cartelle `dist/VST3` e `dist/CLAP` restano fuori.

## Pubblicare una release

1. Rifare i pacchetti e scrivere le note in `docs/release/v<versione>.md`.
2. Commit e push, poi un tag con lo stesso nome: `git tag v<versione>` e `git push origin v<versione>`.

Il workflow `.github/workflows/release.yml` crea la release e allega gli zip di `dist`.
