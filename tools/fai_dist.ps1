# Prepara i quattro pacchetti VST3 di dist, con licenza e crediti
# Uso: fai_dist.ps1                    tutti
#      fai_dist.ps1 -Solo DrumMachine  solo quelli indicati
param([string[]]$Solo)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot; $dist = Join-Path $root 'dist'
$sets = [ordered]@{
	'Effetti'     = 'CrossMod', 'Dynamics', 'Filter', 'GrainDelay', 'Granular', 'ModalFx', 'Resonator', 'Reverb', 'Shatter', 'Spectral'
	'Strumenti'   = 'Additive', 'Ambient', 'Gendy', 'HarmOsc', 'MacroVoice', 'ModalVoice', 'Pulsar', 'ShapeOsc', 'Strings', 'TableOsc', 'Terrain', 'TideOsc', 'Wavetable'
	'DrumMachine' = 'AmenBreak', 'OrbitDrum'
	'MIDI'        = 'Conductor', 'DrumMap', 'Permute', 'RandomSeq'
}
$tmp = Join-Path ([IO.Path]::GetTempPath()) ('cex_dist_' + [guid]::NewGuid()); New-Item -ItemType Directory $tmp | Out-Null
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $tmp 'LICENSE.txt'); Copy-Item (Join-Path $root 'docs\CREDITI.md') $tmp
@'
Cex: plug-in VST3 per Windows a 64 bit

1. Chiudi la DAW.
2. Copia le cartelle "Cex ... .vst3" intere in C:\Program Files\Common Files\VST3
3. Riapri la DAW e, se serve, rifai la scansione dei plug-in.

Guida e codice sorgente: https://github.com/cexmax72/cex_vst3_device
Licenza: GNU AGPLv3 (LICENSE.txt). Crediti: CREDITI.md
'@ | Set-Content (Join-Path $tmp 'LEGGIMI.txt') -Encoding utf8
if ($Solo) { foreach ($k in $Solo) { if (-not $sets.Contains($k)) { throw "Pacchetto sconosciuto: $k" } } }
foreach ($k in $sets.Keys) {
	if ($Solo -and $Solo -notcontains $k) { continue }
	$zip = Join-Path $dist "Cex-VST3-$k.zip"; $names = $sets[$k] | ForEach-Object { "Cex $_.vst3" }
	& "$env:SystemRoot\System32\tar.exe" -a -c -f $zip -C $tmp LEGGIMI.txt LICENSE.txt CREDITI.md -C (Join-Path $dist 'VST3') @names
	if ($LASTEXITCODE) { throw "tar: $k" }
	'{0}: {1} plug-in, {2:N1} MB' -f (Split-Path $zip -Leaf), $names.Count, ((Get-Item $zip).Length / 1MB)
}
