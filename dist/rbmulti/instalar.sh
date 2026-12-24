#!/bin/bash
# Instala el plugin rbmulti en PPSSPP (flatpak o normal) y activa la red. Igual en las dos consolas: sin IPs.
# Uso:  ./instalar.sh
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
PSP=""
for c in "$HOME/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP" "$HOME/.config/ppsspp/PSP"; do
  [ -d "$c" ] && { PSP="$c"; break; }
done
[ -n "$PSP" ] || { echo "No encuentro la carpeta PSP de PPSSPP (ábrelo una vez antes)."; exit 1; }
if pgrep -x PPSSPPSDL >/dev/null || pgrep -x PPSSPPQt >/dev/null; then echo "Cierra PPSSPP antes de instalar."; exit 1; fi
mkdir -p "$PSP/PLUGINS/rbmulti"
cp "$DIR/plugin.ini" "$DIR/rbmulti.prx" "$DIR/intro.snd" "$DIR/LEEME.md" "$PSP/PLUGINS/rbmulti/"
INI="$PSP/SYSTEM/ppsspp.ini"
cp "$INI" "$INI.antes-de-rbmulti.$(date +%Y%m%d-%H%M%S)"
poner() {  # clave valor (estas claves solo existen una vez en el ini)
  if grep -q "^$1 = " "$INI"; then sed -i "s|^$1 = .*|$1 = $2|" "$INI"; else echo "aviso: no encuentro la clave $1 en ppsspp.ini (actívala a mano en Ajustes)"; fi
}
poner EnableWlan True
poner LoadPlugins True
echo "Instalado. Las consolas se encuentran solas en la red de casa: no hace falta ninguna IP."
grep -E "^(EnableWlan|LoadPlugins) = " "$INI"
