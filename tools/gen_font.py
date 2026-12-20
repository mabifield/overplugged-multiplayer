#!/usr/bin/env python3
"""Genera plugin/src/font.h: atlas 256x128 CLUT4 (celdas 16x16, 128 glifos) a partir de Noto Sans Bold (OFL).
Uso: gen_font.py salida.h [previsualización.png]"""
import sys
from PIL import Image, ImageDraw, ImageFont

FONT = "/usr/share/fonts/noto/NotoSans-Bold.ttf"
SIZE = 12
EXTRA = "áéíóúñüÁÉÍÓÚÑÜ¿¡ºª·…«»◄►▲▼✓×●○△□♪"
SHAPES = "◄►▲▼✓●○△□♪"
chars = [chr(c) for c in range(32, 127)] + list(EXTRA)
assert len(chars) == 128, len(chars)

font = ImageFont.truetype(FONT, SIZE)
S = 4  # supermuestreo para las formas dibujadas a mano
atlas = Image.new("L", (256, 128), 0)
adv = []
BASE = 12

def shape(ch):
    im = Image.new("L", (16 * S, 16 * S), 0)
    d = ImageDraw.Draw(im)
    a, b, m = 3 * S, 12 * S, 7.5 * S
    if ch == "◄": d.polygon([(b, a), (b, b), (a, m)], fill=255)
    elif ch == "►": d.polygon([(a, a), (a, b), (b, m)], fill=255)
    elif ch == "▲": d.polygon([(a - S, b), (b + S, b), (m, a)], fill=255)
    elif ch == "▼": d.polygon([(a - S, a), (b + S, a), (m, b)], fill=255)
    elif ch == "✓": d.line([(2 * S, 8 * S), (5.5 * S, 11.5 * S), (12 * S, 4 * S)], fill=255, width=int(2.2 * S))
    elif ch == "●": d.ellipse([a, a, b, b], fill=255)
    elif ch == "○": d.ellipse([a - S, a - S, b + S, b + S], outline=255, width=int(1.6 * S))
    elif ch == "△": d.polygon([(a - S, b), (b + S, b), (m, a - S)], outline=255, width=int(1.6 * S))
    elif ch == "□": d.rectangle([a - S, a - S, b + S, b + S], outline=255, width=int(1.6 * S))
    elif ch == "♪":
        d.ellipse([3 * S, 9 * S, 8 * S, 13 * S], fill=255)
        d.line([(7.4 * S, 11 * S), (7.4 * S, 3 * S)], fill=255, width=int(1.4 * S))
        d.line([(7.4 * S, 3 * S), (11.5 * S, 5 * S)], fill=255, width=int(1.8 * S))
    return im.resize((16, 16), Image.LANCZOS), 15

for i, ch in enumerate(chars):
    cx, cy = (i % 16) * 16, (i // 16) * 16
    if ch in SHAPES:
        cell, a = shape(ch)
    else:
        cell = Image.new("L", (16, 16), 0)
        d = ImageDraw.Draw(cell)
        d.text((0, BASE), ch, font=font, fill=255, anchor="ls")
        a = int(round(font.getlength(ch)))
        bb = font.getbbox(ch, anchor="ls")
        if bb[2] > 16 or bb[1] + BASE < 0 or bb[3] + BASE > 16:
            print("aviso: recorte en", repr(ch), bb, file=sys.stderr)
    atlas.paste(cell, (cx, cy))
    adv.append(max(1, min(16, a)))

px = atlas.load()
data = bytearray()
for y in range(128):
    for x in range(0, 256, 2):
        lo = px[x, y] * 15 // 255 if px[x, y] else 0
        hi = px[x + 1, y] * 15 // 255 if px[x + 1, y] else 0
        lo = (px[x, y] + 8) // 17; hi = (px[x + 1, y] + 8) // 17
        data.append(lo | (hi << 4))

with open(sys.argv[1], "w") as f:
    f.write("// Generado por tools/gen_font.py a partir de Noto Sans Bold (SIL Open Font License). No editar.\n")
    f.write("#define FONT_TEX_W 256\n#define FONT_TEX_H 128\n#define FONT_CELL 16\n#define FONT_NEXTRA %d\n" % len(EXTRA))
    f.write("static const unsigned short font_extra[FONT_NEXTRA] = {%s};\n" % ",".join("0x%04x" % ord(c) for c in EXTRA))
    f.write("static const unsigned char font_adv[128] = {%s};\n" % ",".join(str(a) for a in adv))
    f.write("static const unsigned char font_tex[%d] __attribute__((aligned(16))) = {\n" % len(data))
    for i in range(0, len(data), 32):
        f.write(",".join(str(b) for b in data[i:i + 32]) + ",\n")
    f.write("};\n")
if len(sys.argv) > 2:
    atlas.resize((768, 384), Image.NEAREST).save(sys.argv[2])
