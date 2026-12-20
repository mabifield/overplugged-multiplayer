#!/bin/bash
# Búsqueda automática de partida en casa: instala rbu_red como servicio del usuario (arranca solo con la consola).
# Uso:  ./instalar_red.sh            instalar / actualizar
#       ./instalar_red.sh quitar     desinstalar (PPSSPP vuelve a usar lo que pongas a mano en Ajustes → Redes)
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
DEST="$HOME/.local/share/rbu-red"
UNIT="$HOME/.config/systemd/user/rbu-red.service"
if [ "$1" = "quitar" ]; then
  systemctl --user disable --now rbu-red.service 2>/dev/null || true
  rm -f "$UNIT"; rm -rf "$DEST"; systemctl --user daemon-reload
  echo "Búsqueda automática quitada."; exit 0
fi
command -v python3 >/dev/null || { echo "Falta python3 en esta consola."; exit 1; }
mkdir -p "$DEST" "$(dirname "$UNIT")"
cp "$DIR/rbu_red.py" "$DEST/"
cat > "$UNIT" <<EOF
[Unit]
Description=RBU: buscar partida en la red de casa (ajusta el servidor ad hoc de PPSSPP)
After=network-online.target

[Service]
ExecStart=/usr/bin/env python3 -u $DEST/rbu_red.py
Restart=always
RestartSec=5

[Install]
WantedBy=default.target
EOF
systemctl --user daemon-reload
systemctl --user enable --now rbu-red.service
systemctl --user restart rbu-red.service
sleep 3
echo "Instalado. Lo que está haciendo ahora mismo:"
journalctl --user -u rbu-red.service -n 5 --no-pager -o cat || true
