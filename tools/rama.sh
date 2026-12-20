#!/bin/bash
# Elige qué rama de rbmulti usa el PPSSPP de verdad de esta Deck.
#   tools/rama.sh            → dice cuál está instalada
#   tools/rama.sh stable     → instala RBU Stable   (protocolo 9)
#   tools/rama.sh unstable   → instala RBU Unstable (protocolo 10)
# Las dos consolas tienen que llevar la MISMA rama: estable e inestable no se enlazan entre sí.
DST="$HOME/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/PLUGINS/rbmulti"
STABLE="/home/deck/Claude Code/rbu-multiplayer/dist/rbmulti/rbmulti.prx"
UNSTABLE="/home/deck/Claude Code/rbu-multiplayer-unstable/dist/rbmulti/rbmulti.prx"
cur=$(md5sum "$DST/rbmulti.prx" 2>/dev/null | cut -d' ' -f1)
which() {
  [ "$cur" = "$(md5sum "$STABLE" | cut -d' ' -f1)" ] && { echo "stable"; return; }
  [ -f "$UNSTABLE" ] && [ "$cur" = "$(md5sum "$UNSTABLE" | cut -d' ' -f1)" ] && { echo "unstable"; return; }
  echo "otra (ni la stable ni la unstable actuales)"
}
case "$1" in
  "") echo "Instalada: $(which)";;
  stable|unstable)
    src=$STABLE; [ "$1" = unstable ] && src=$UNSTABLE
    [ -f "$src" ] || { echo "No existe $src"; exit 1; }
    cp "$src" "$DST/rbmulti.prx" && cur=$(md5sum "$DST/rbmulti.prx" | cut -d' ' -f1) && echo "Instalada: $(which)  (reinicia el juego en PPSSPP para cargarla)";;
  *) echo "Uso: $0 [stable|unstable]"; exit 1;;
esac
