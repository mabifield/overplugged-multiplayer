#!/usr/bin/env python3
"""Genera plugin/src/title.h: fuente de TÍTULOS (solo mayúsculas) a partir de Noto Sans Black Italic (OFL).
Atlas 512x128 CLUT4, celdas 32x32, 64 glifos. El contorno negro y el degradado del relleno van ya en los índices:
  0 transparente · 1-3 contorno (alfa 1/3, 2/3, 1) · 4-15 relleno de arriba (4) a abajo (15).
Cada estilo es una paleta de 16 colores (oro, cromo, rojo, blanco, verde, azul): el mismo atlas sirve para todos.
Uso: gen_title.py salida.h [previsualización.png]"""
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

FONT = "/usr/share/fonts/noto/NotoSans-BlackItalic.ttf"
SIZE = 24
CELL = 32
BASE = 25            # línea base dentro de la celda
CAP_TOP = BASE - 18  # alto aproximado de las mayúsculas
OUT = 2              # grosor del contorno
# 64 glifos: ASCII 32..95 con los que no se usan cambiados por letras acentuadas y signos españoles
chars = [chr(c) for c in range(32, 96)]
REPL = {'#': 'Á', '$': 'É', '@': 'Í', '[': 'Ó', '\\': 'Ú', ']': 'Ñ', '^': 'Ü', '_': '¡', '<': '¿', '>': '·', ';': '×', '*': '…', '"': '"'}
chars = [REPL.get(c, c) for c in chars]
assert len(chars) == 64

font = ImageFont.truetype(FONT, SIZE)
atlas = Image.new("L", (512, 128), 0)
adv = []
for i, ch in enumerate(chars):
    cx, cy = (i % 16) * CELL, (i // 16) * CELL
    fill = Image.new("L", (CELL, CELL), 0)
    d = ImageDraw.Draw(fill)
    x0 = 3
    d.text((x0, BASE), ch, font=font, fill=255, anchor="ls")
    outl = fill.filter(ImageFilter.MaxFilter(2 * OUT + 1))
    cell = Image.new("L", (CELL, CELL), 0)
    pf, po, pc = fill.load(), outl.load(), cell.load()
    for y in range(CELL):
        g = (y - CAP_TOP) / max(1, (BASE - CAP_TOP))      # 0 arriba de la mayúscula, 1 en la base
        gi = 4 + max(0, min(11, int(g * 11.99)))
        for x in range(CELL):
            if pf[x, y] >= 128: pc[x, y] = gi
            elif po[x, y] > 0: pc[x, y] = 1 + min(2, po[x, y] * 3 // 256)
    atlas.paste(cell, (cx, cy))
    a = font.getlength(ch) + 2 * OUT - 3 if ch != ' ' else 10
    adv.append(max(2, min(CELL, int(round(a)))))

def rgb(c): return (c >> 16) & 255, (c >> 8) & 255, c & 255
def lerp(a, b, t): return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))
def ramp(stops):   # stops: [(pos 0..1, 0xRRGGBB)] → 12 colores
    out = []
    for k in range(12):
        t = k / 11
        for j in range(len(stops) - 1):
            if stops[j][0] <= t <= stops[j + 1][0]:
                u = (t - stops[j][0]) / max(1e-6, stops[j + 1][0] - stops[j][0])
                out.append(lerp(rgb(stops[j][1]), rgb(stops[j + 1][1]), u)); break
    return out
STYLES = [   # (nombre, paradas del degradado de arriba a abajo)
    ("GOLD",   [(0, 0xFFFFE8), (0.38, 0xFFD040), (0.42, 0xB06010), (0.6, 0xF0A020), (1, 0xFFE070)]),
    ("CHROME", [(0, 0xFFFFFF), (0.4, 0xC8D0E0), (0.44, 0x404858), (0.62, 0x9098A8), (1, 0xF0F4FF)]),
    ("RED",    [(0, 0xFFC0A0), (0.38, 0xFF4020), (0.42, 0x801008), (0.65, 0xE02010), (1, 0xFF7050)]),
    ("WHITE",  [(0, 0xFFFFFF), (0.5, 0xF0F0F0), (1, 0xB8B8C0)]),
    ("GREEN",  [(0, 0xE0FFD0), (0.4, 0x60E050), (0.44, 0x206010), (0.65, 0x40C030), (1, 0xA0FF80)]),
    ("BLUE",   [(0, 0xE0F0FF), (0.4, 0x50A0FF), (0.44, 0x103070), (0.65, 0x3080E0), (1, 0x90C8FF)]),
]
pals = []
for name, stops in STYLES:
    p = [0x00000000, 0x55000000, 0xAA000000, 0xFF000000]
    for (r, g, b) in ramp(stops): p.append(0xFF000000 | (b << 16) | (g << 8) | r)   # ABGR
    pals.append((name, p))

px = atlas.load()
data = bytearray()
for y in range(128):
    for x in range(0, 512, 2):
        data.append(px[x, y] | (px[x + 1, y] << 4))

with open(sys.argv[1], "w") as f:
    f.write("// Generado por tools/gen_title.py a partir de Noto Sans Black Italic (SIL Open Font License). No editar.\n")
    f.write("#define TITLE_CELL %d\n#define TITLE_BASE %d\n" % (CELL, BASE))
    f.write("static const unsigned short title_map[64] = {%s};\n" % ",".join("0x%04x" % ord(c) for c in chars))
    f.write("static const unsigned char title_adv[64] = {%s};\n" % ",".join(str(a) for a in adv))
    f.write("enum { %s, TS_N };\n" % ", ".join("TS_" + n for n, _ in pals))
    f.write("static const unsigned int title_pal[TS_N][16] __attribute__((aligned(64))) = {\n")
    for n, p in pals: f.write("    {%s},   // %s\n" % (",".join("0x%08x" % c for c in p), n))
    f.write("};\n")
    f.write("static const unsigned char title_tex[%d] __attribute__((aligned(16))) = {\n" % len(data))
    for i in range(0, len(data), 48):
        f.write(",".join(str(b) for b in data[i:i + 48]) + ",\n")
    f.write("};\n")
if len(sys.argv) > 2:   # vista previa con la paleta de oro
    p = pals[0][1]
    prev = Image.new("RGBA", (512, 128))
    pp = prev.load()
    for y in range(128):
        for x in range(512):
            c = p[px[x, y]]
            pp[x, y] = (c & 255, (c >> 8) & 255, (c >> 16) & 255, c >> 24)
    bg = Image.new("RGBA", prev.size, (60, 20, 40, 255)); bg.alpha_composite(prev)
    bg.resize((1024, 256), Image.NEAREST).save(sys.argv[2])
