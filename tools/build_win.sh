#!/bin/bash
# Compila el plugin en el PC de Windows (WSL Ubuntu con pspdev en /opt/pspdev) y lo deja en dist/rbmulti/.
# Uso desde Git Bash:  MSYS_NO_PATHCONV=1 wsl.exe -d Ubuntu -- bash "/mnt/e/Claude Code/SteamDeck-RockBandMP/rbu-multiplayer-unstable/tools/build_win.sh"
# (En la Deck se usa tools/build.sh con podman; las dos generan el mismo .prx.)
set -e
export PSPDEV=/opt/pspdev PATH=/opt/pspdev/bin:/usr/bin:/bin
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT/plugin"
rm -f rbmulti.prx                       # si la compilación falla, que no se instale el de antes
make 2>&1 | grep -E "error|warning|Error|undefined" || true
[ -f rbmulti.prx ] || { echo "no se generó rbmulti.prx"; exit 1; }
cp rbmulti.prx "$ROOT/dist/rbmulti/"
echo "OK: dist/rbmulti/rbmulti.prx"
