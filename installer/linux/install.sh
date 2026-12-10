#!/bin/sh
# FCP SATH - installazione su Linux senza permessi di amministratore.
#   ./install.sh               plugin VST3 in ~/.vst3
#   ./install.sh --uninstall   lo toglie
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
VST3="$HOME/.vst3"
if [ "${1:-}" = "--uninstall" ]; then
  rm -rf "$VST3/FCP SATH.vst3"
  echo "FCP SATH: plug-in removed / plugin tolto."
  exit 0
fi
[ -d "$HERE/FCP SATH.vst3" ] || { echo "FCP SATH.vst3 not found next to install.sh"; exit 1; }
mkdir -p "$VST3"
rm -rf "$VST3/FCP SATH.vst3"
cp -R "$HERE/FCP SATH.vst3" "$VST3/"
chmod +x "$HERE"/*.AppImage 2>/dev/null || true
echo "FCP SATH installed / installato: $VST3/FCP SATH.vst3"
echo "Rescan the plug-ins in your DAW / Fai ripetere la ricerca dei plugin alla DAW."
echo "Email: start FCP Factory once and enter it there / avvia una volta FCP Factory e inserisci li' l'email."
