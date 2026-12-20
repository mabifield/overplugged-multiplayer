#!/usr/bin/env python3
"""rbu_red: las consolas de la misma red local se encuentran solas para el multijugador de PPSSPP.

Cada consola anuncia por la red de casa (UDP broadcast) que está encendida. Entre todas eligen UNA que hará de
servidor ad hoc y, mientras PPSSPP está cerrado, cada una deja su ppsspp.ini apuntando a esa IP. Así nadie tiene
que escribir IPs: se abre el juego (desde ES-DE, Steam o donde sea) y CREAR PARTIDA / UNIRSE funcionan.

Reglas de elección (iguales en todas las consolas, así coinciden sin hablar más):
  1. Si alguna consola tiene PPSSPP ABIERTO con el servidor encendido, esa es el servidor (no se le cambia nada).
  2. Si no, la de identificador más bajo entre las que se oyen (incluida esta).
Nunca se toca ppsspp.ini con PPSSPP abierto en esta consola (PPSSPP lo lee al arrancar y lo reescribe al salir).

Uso:  rbu_red.py                 (busca el ppsspp.ini del flatpak o de ~/.config)
      rbu_red.py --ini RUTA --exe RUTA_EXE --id N   (laboratorio: varias en el mismo PC)
      rbu_red.py --una-vez       (solo dice lo que haría)
"""
import argparse, json, os, random, socket, subprocess, sys, time

PUERTO = 27399
MAGIA = b"RBURED1 "
CADA = 2.0          # segundos entre anuncios
CADUCA = 7.0        # una consola que no se oye en este tiempo ya no cuenta
CLAVES = ("EnableWlan", "EnableAdhocServer", "proAdhocServer")


def log(*a):
    print(time.strftime("%H:%M:%S"), *a, flush=True)


def buscar_ini():
    h = os.path.expanduser("~")
    for c in (h + "/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/SYSTEM/ppsspp.ini",
              h + "/.config/ppsspp/PSP/SYSTEM/ppsspp.ini"):
        if os.path.isfile(c):
            return c
    return None


def mi_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("192.0.2.1", 9))          # no envía nada: solo elige la interfaz de salida
        return s.getsockname()[0]
    except OSError:
        return None
    finally:
        s.close()


def ppsspp_abierto(exe):
    """True si PPSSPP corre en esta máquina (con --exe, solo ese ejecutable concreto: laboratorio)."""
    if sys.platform.startswith("linux") and not exe:
        for p in os.listdir("/proc"):
            if p.isdigit():
                try:
                    n = open(f"/proc/{p}/comm").read().strip()
                except OSError:
                    continue
                if n.startswith("PPSSPP"):
                    return True
        return False
    if sys.platform == "win32":
        objetivo = os.path.normcase(os.path.abspath(exe)) if exe else None
        r = subprocess.run(["powershell", "-NoProfile", "-Command",
                            "Get-Process PPSSPP* -ErrorAction SilentlyContinue | ForEach-Object { $_.Path }"],
                           capture_output=True, text=True, creationflags=0x08000000)
        rutas = [os.path.normcase(l.strip()) for l in r.stdout.splitlines() if l.strip()]
        return bool(rutas) if objetivo is None else objetivo in rutas
    return False


def leer(ini):
    v = {}
    for l in open(ini, encoding="utf-8", errors="replace"):
        k, _, x = l.partition(" = ")
        if k in CLAVES:
            v[k] = x.strip()
    return v


def escribir(ini, quiero):
    lineas = open(ini, encoding="utf-8", errors="replace").read().split("\n")
    puestas = set()
    for i, l in enumerate(lineas):
        k, _, _ = l.partition(" = ")
        if k in quiero:
            lineas[i] = f"{k} = {quiero[k]}"; puestas.add(k)
    faltan = [k for k in quiero if k not in puestas]
    if faltan:
        j = next((i for i, l in enumerate(lineas) if l.strip() == "[Network]"), None)
        if j is None:
            lineas += ["[Network]"]; j = len(lineas) - 1
        for k in faltan:
            lineas.insert(j + 1, f"{k} = {quiero[k]}")
    tmp = ini + ".rbu_red.tmp"
    open(tmp, "w", encoding="utf-8", newline="").write("\n".join(lineas))
    os.replace(tmp, ini)


def elegir(yo, otros):
    """yo/otros: dicts {id, ip, pp(bool PPSSPP abierto), srv(bool servidor encendido)}. Devuelve el servidor."""
    todos = [yo] + list(otros)
    vivos = [c for c in todos if c["pp"] and c["srv"]]
    return min(vivos or todos, key=lambda c: c["id"])


def deseado(yo, srv):
    if srv["id"] == yo["id"]:
        return {"EnableWlan": "True", "EnableAdhocServer": "True", "proAdhocServer": yo["ip"]}
    return {"EnableWlan": "True", "EnableAdhocServer": "False", "proAdhocServer": srv["ip"]}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ini"); ap.add_argument("--exe"); ap.add_argument("--id", type=int)
    ap.add_argument("--una-vez", action="store_true")
    a = ap.parse_args()
    ini = a.ini or buscar_ini()
    if not a.ini and not ini:
        log("No encuentro ppsspp.ini todavía (se crea al abrir PPSSPP la primera vez). Espero.")
        while not ini:
            time.sleep(30); ini = buscar_ini()
    if not os.path.isfile(ini):
        log("No existe", ini); return 1
    ident = a.id if a.id is not None else random.getrandbits(31)
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    s.bind(("", PUERTO)); s.settimeout(0.3)
    otros, ultimo, prox = {}, None, 0.0
    log(f"rbu_red en marcha: id {ident}, ini {ini}")
    while True:
        ip = mi_ip()
        pp = ppsspp_abierto(a.exe)
        actual = leer(ini)
        yo = {"id": ident, "ip": ip, "pp": pp, "srv": actual.get("EnableAdhocServer") == "True"}
        ahora = time.time()
        if ahora >= prox and ip:
            try:
                s.sendto(MAGIA + json.dumps(yo).encode(), ("255.255.255.255", PUERTO))
            except OSError as e:
                log("no puedo anunciarme:", e)
            prox = ahora + CADA
        fin = time.time() + CADA
        while time.time() < fin:
            try:
                d, _ = s.recvfrom(512)
            except (socket.timeout, OSError):
                continue
            if d.startswith(MAGIA):
                try:
                    c = json.loads(d[len(MAGIA):])
                    if c["id"] != ident and c.get("ip"):
                        c["visto"] = time.time(); otros[c["id"]] = c
                except (ValueError, KeyError):
                    pass
        otros = {k: c for k, c in otros.items() if time.time() - c["visto"] < CADUCA}
        if not ip:
            continue
        srv = elegir(yo, otros.values())
        quiero = deseado(yo, srv)
        estado = (srv["id"], srv["ip"], len(otros), pp)
        if estado != ultimo:
            log(f"consolas oídas: {len(otros)} | servidor: {'ESTA' if srv['id'] == ident else srv['ip']}"
                f" | PPSSPP {'abierto' if pp else 'cerrado'}")
            ultimo = estado
        if a.una_vez:
            log("haría:", quiero); return 0
        if not pp and any(actual.get(k) != x for k, x in quiero.items()):
            escribir(ini, quiero)
            log("ppsspp.ini ajustado:", quiero)


if __name__ == "__main__":
    sys.exit(main() or 0)
