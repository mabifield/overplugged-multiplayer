#!/bin/bash
# Compila el plugin en el contenedor pspdev y lo copia a dist/ y a los perfiles de laboratorio indicados.
# Uso: tools/build.sh [p1 p2 ...]
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT/plugin"
rm -f rbmulti.prx                       # si la compilación falla, que no se instale el de antes
podman run --rm --network=none -v "$PWD":/src -w /src docker.io/pspdev/pspdev:latest make 2>&1 | grep -E "error|warning|Error|undefined" || true
[ -f rbmulti.prx ] || { echo "no se generó rbmulti.prx"; exit 1; }
cp rbmulti.prx "$ROOT/dist/rbmulti/"
for p in "$@"; do
  d="$HOME/rbu-re/lab/$p/ppsspp/PSP/PLUGINS/rbmulti"
  mkdir -p "$d"; cp "$ROOT/dist/rbmulti/plugin.ini" "$ROOT/dist/rbmulti/rbmulti.prx" "$d/"
  echo "instalado en $p"
done
