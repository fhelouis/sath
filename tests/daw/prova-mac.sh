#!/bin/bash
# FCP SATH: installa i plugin nel Mac, li fa validare da macOS (auval) e li prova in REAPER (VST3 e AU) sulla voce
# di prova con Drive 24 dB; poi confronta i render di REAPER con quello della riga di comando.
# Va lanciato dal Terminale (fuori dal sandbox di Claude):  bash "SATH/tests/daw/prova-mac.sh"
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/../.."
make plugins build/sath
make install-plugins
sleep 2
echo "---- auval (Audio Unit) ----"
auval -v aufx Sath Fcpl | grep -E "AU VALIDATION|Latency|PASS|FAIL" | tail -6
echo "---- REAPER ----"
mkdir -p tests/daw/out
rm -f tests/daw/out/reaper-*.wav
/Applications/REAPER.app/Contents/MacOS/REAPER -newinst -nosplash -new "$PWD/tests/daw/reaper-render.lua" || true
cat tests/daw/out/reaper-log.txt
echo "---- confronto con la riga di comando ----"
build/sath render "ascolto/voce-rap.wav" tests/daw/out/cli.wav --drive 24 --bits 32 > /dev/null
for k in vst3 au; do
  echo "== $k contro la riga di comando (cambio ~0 dB e differenza sotto -90 dB = identico)"
  build/sath measure tests/daw/out/cli.wav "tests/daw/out/reaper-$k.wav" | sed -n 1,13p
done
