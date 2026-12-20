#!/usr/bin/env python3
"""Genera plugin/src/icons.h: atlas 256x128 CLUT4 (hasta 32 iconos de 32x32) dibujados a mano con PIL (siluetas propias).
Uso: gen_icons.py salida.h [previsualización.png]
Orden (ICON_*): batería, bajo, guitarra, micro, estrella, corona, trofeo, bomba, calavera, rayo, enlace, mando,
disco, llama, nota, reloj."""
import math, sys
from PIL import Image, ImageDraw

S = 4                 # supermuestreo
N = 32 * S


def new():
    im = Image.new("L", (N, N), 0)
    return im, ImageDraw.Draw(im)


def P(x, y):          # coordenadas en una rejilla 0..32
    return (x * S, y * S)


def rot(pts, cx, cy, ang):
    a = math.radians(ang)
    return [P(cx + (x - cx) * math.cos(a) - (y - cy) * math.sin(a), cy + (x - cx) * math.sin(a) + (y - cy) * math.cos(a)) for x, y in pts]


# v9.4: siluetas más gruesas para que se lean a 18 px (etiqueta P2/P1)
def _upright(draw_fn):
    # dibuja el instrumento en vertical (pala arriba) en una rejilla 48x48 y lo gira 45° (pala arriba a la derecha)
    G = 48 * S
    im = Image.new("L", (G, G), 0); d = ImageDraw.Draw(im)
    Q = lambda x, y: (x * S, y * S)
    draw_fn(d, Q)
    im = im.rotate(-45, resample=Image.BICUBIC, expand=True)
    im = im.crop(im.getbbox())
    k = (N - 2 * S) / max(im.size)
    im = im.resize((max(1, int(im.size[0] * k)), max(1, int(im.size[1] * k))), Image.LANCZOS)
    out = Image.new("L", (N, N), 0)
    out.paste(im, ((N - im.size[0]) // 2, (N - im.size[1]) // 2))
    return out

def guitar(bass):
    def f(d, Q):
        if bass:
            # bajo: cuerpo descentrado más pequeño, mástil largo y fino, pala larga con clavijas a un lado
            d.ellipse([*Q(14, 33), *Q(33, 48)], fill=255)
            d.ellipse([*Q(15, 26), *Q(29, 39)], fill=255)
            d.polygon([Q(15, 31), Q(13, 22), Q(19, 29)], fill=255)          # cuerno largo
            d.rectangle([*Q(22.4, 2), *Q(25.6, 33)], fill=255)              # mástil
            d.polygon([Q(21.5, 3), Q(26.5, 3), Q(27, -4), Q(22.5, -4)], fill=255)   # pala
            for y in (-3, 0):
                d.rectangle([*Q(27, y), *Q(29, y + 1.6)], fill=255)          # clavijas
            d.rectangle([*Q(19, 37), *Q(29, 39)], fill=0)                   # pastilla
            d.rectangle([*Q(20, 43), *Q(28, 44.5)], fill=0)                 # puente
        else:
            # guitarra eléctrica: cuerpo grande de dos curvas con cutaway, mástil grueso, pala ancha
            d.ellipse([*Q(11, 31), *Q(37, 48)], fill=255)
            d.ellipse([*Q(13, 22), *Q(35, 38)], fill=255)
            d.ellipse([*Q(26, 19), *Q(36, 29)], fill=0)                     # cutaway
            d.rectangle([*Q(21.6, 5), *Q(26.4, 28)], fill=255)              # mástil
            d.polygon([Q(20.5, 7), Q(27.5, 7), Q(28.5, -1), Q(19.5, -1)], fill=255)  # pala
            for y in (0, 3):
                d.rectangle([*Q(17.5, y), *Q(19.5, y + 1.6)], fill=255)
                d.rectangle([*Q(28.5, y), *Q(30.5, y + 1.6)], fill=255)
            d.rectangle([*Q(17, 32), *Q(31, 34.2)], fill=0)                 # pastillas
            d.rectangle([*Q(17, 37.5), *Q(31, 39.7)], fill=0)
            d.ellipse([*Q(29, 42), *Q(32, 45)], fill=0)                     # potenciómetro
    return _upright(f)

def drums():
    im = Image.new("L", (N, N), 0); d = ImageDraw.Draw(im)
    P = lambda x, y: (x * S, y * S)
    d.ellipse([*P(7, 12), *P(25, 30)], fill=255)                     # bombo de frente
    d.ellipse([*P(10.5, 15.5), *P(21.5, 26.5)], outline=0, width=int(1.8 * S))
    d.rectangle([*P(6, 29), *P(26, 31)], fill=255)                   # patas
    d.ellipse([*P(9, 6), *P(16, 10)], fill=255)                      # dos toms encima
    d.rectangle([*P(9, 8), *P(16, 12)], fill=255)
    d.ellipse([*P(16, 6), *P(23, 10)], fill=255)
    d.rectangle([*P(16, 8), *P(23, 12)], fill=255)
    d.line([*P(16, 6.5), *P(16, 12)], fill=0, width=S)
    for x, s_ in ((3, -1), (29, 1)):                                 # platos a los lados, con su pie
        d.line([*P(x, 6), *P(x, 31)], fill=255, width=int(1.6 * S))
        d.polygon([P(x - 5, 5 + 1.2 * s_), P(x + 5, 5 - 1.2 * s_), P(x + 5, 6.8 - 1.2 * s_), P(x - 5, 6.8 + 1.2 * s_)], fill=255)
    return im


def mic():
    im, d = new()
    d.ellipse([*P(9, 2), *P(23, 16)], fill=255)                  # rejilla
    for i in range(4):
        d.line([*P(10, 5 + i * 3), *P(22, 5 + i * 3)], fill=0, width=S)
    d.polygon([P(11, 15), P(21, 15), P(18, 29), P(14, 29)], fill=255)
    d.rectangle([*P(13, 28), *P(19, 31)], fill=255)
    return im


def star():
    im, d = new()
    pts = []
    for i in range(10):
        r = 15 if i % 2 == 0 else 6.5
        a = math.radians(-90 + i * 36)
        pts.append(P(16 + r * math.cos(a), 17 + r * math.sin(a)))
    d.polygon(pts, fill=255)
    return im


def crown():
    im, d = new()
    d.polygon([P(3, 25), P(3, 9), P(10, 17), P(16, 6), P(22, 17), P(29, 9), P(29, 25)], fill=255)
    d.rectangle([*P(3, 26), *P(29, 29)], fill=255)
    for x, y in ((3, 8), (16, 5), (29, 8)):
        d.ellipse([*P(x - 2.2, y - 2.2), *P(x + 2.2, y + 2.2)], fill=255)
    d.ellipse([*P(14, 18), *P(18, 22)], fill=0)
    return im


def trophy():
    im, d = new()
    d.polygon([P(8, 3), P(24, 3), P(23, 13), P(19, 18), P(13, 18), P(9, 13)], fill=255)
    d.arc([*P(2, 4), *P(12, 14)], 90, 270, fill=255, width=2 * S)
    d.arc([*P(20, 4), *P(30, 14)], 270, 90, fill=255, width=2 * S)
    d.rectangle([*P(14, 18), *P(18, 24)], fill=255)
    d.rectangle([*P(9, 24), *P(23, 29)], fill=255)
    return im


def bomb():
    im, d = new()
    d.ellipse([*P(3, 9), *P(25, 31)], fill=255)
    d.rectangle([*P(17, 7), *P(23, 13)], fill=255)
    d.line([*P(21, 8), *P(24, 3), *P(28, 4)], fill=255, width=2 * S)
    for a in range(0, 360, 60):
        d.line([P(28, 4), P(28 + 3.5 * math.cos(math.radians(a)), 4 + 3.5 * math.sin(math.radians(a)))], fill=255, width=S)
    d.ellipse([*P(7, 14), *P(12, 19)], fill=0)
    return im


def skull():
    im, d = new()
    d.ellipse([*P(4, 2), *P(28, 24)], fill=255)
    d.rectangle([*P(9, 20), *P(23, 29)], fill=255)
    d.ellipse([*P(8, 10), *P(14, 17)], fill=0)
    d.ellipse([*P(18, 10), *P(24, 17)], fill=0)
    d.polygon([P(16, 17), P(14, 21), P(18, 21)], fill=0)
    for x in (12, 16, 20):
        d.line([*P(x, 24), *P(x, 29)], fill=0, width=S)
    return im


def bolt():
    im, d = new()
    d.polygon([P(19, 1), P(6, 18), P(14, 18), P(11, 31), P(26, 12), P(17, 12), P(22, 1)], fill=255)
    return im


def link():
    im, d = new()
    for k in range(3):    # ondas
        r = 6 + k * 5
        d.arc([*P(16 - r, 18 - r), *P(16 + r, 18 + r)], 220, 320, fill=255, width=2 * S)
    d.ellipse([*P(13, 21), *P(19, 27)], fill=255)
    return im


def pad():
    im, d = new()
    d.rounded_rectangle([*P(2, 9), *P(30, 25)], radius=7 * S, fill=255)
    d.rectangle([*P(7, 15), *P(13, 17)], fill=0)
    d.rectangle([*P(9, 13), *P(11, 19)], fill=0)
    for x, y in ((22, 14), (25, 17), (19, 17), (22, 20)):
        d.ellipse([*P(x - 1.6, y - 1.6), *P(x + 1.6, y + 1.6)], fill=0)
    return im


def disc():
    im, d = new()
    d.ellipse([*P(2, 2), *P(30, 30)], fill=255)
    for r in (11, 8):
        d.ellipse([*P(16 - r, 16 - r), *P(16 + r, 16 + r)], outline=0, width=S)
    d.ellipse([*P(12, 12), *P(20, 20)], fill=0)
    d.ellipse([*P(14.5, 14.5), *P(17.5, 17.5)], fill=255)
    return im


def flame():
    im, d = new()
    d.polygon([P(16, 1), P(24, 12), P(27, 21), P(23, 29), P(16, 31), P(9, 29), P(5, 21), P(9, 13), P(12, 17), P(13, 9)], fill=255)
    d.polygon([P(16, 15), P(20, 22), P(19, 28), P(16, 29), P(13, 28), P(12, 22)], fill=0)
    return im


def note():
    im, d = new()
    d.ellipse([*P(4, 21), *P(13, 29)], fill=255)
    d.ellipse([*P(18, 18), *P(27, 26)], fill=255)
    d.rectangle([*P(11, 5), *P(13, 25)], fill=255)
    d.rectangle([*P(25, 2), *P(27, 22)], fill=255)
    d.polygon([P(11, 5), P(27, 2), P(27, 7), P(11, 10)], fill=255)
    return im


def clock():
    im, d = new()
    d.ellipse([*P(2, 2), *P(30, 30)], fill=255)
    d.ellipse([*P(5, 5), *P(27, 27)], fill=0)
    d.line([*P(16, 16), *P(16, 8)], fill=255, width=2 * S)
    d.line([*P(16, 16), *P(22, 19)], fill=255, width=2 * S)
    return im


# capas de la estrella "de moneda" (se tiñen por separado para imitar el relieve de la estrella dorada del juego)
def _star_pts(R=13, r=5.4, cx=16, cy=16.8):
    out = []
    for i in range(10):
        rr = R if i % 2 == 0 else r
        a = math.radians(-90 + i * 36)
        out.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    return out


def coin():
    im, d = new()
    d.ellipse([*P(1, 1), *P(31, 31)], fill=255)
    return im


def rim():
    im, d = new()
    d.ellipse([*P(1, 1), *P(31, 31)], outline=255, width=int(2.4 * S))
    return im


def star_faces(light):
    im, d = new()
    pts = _star_pts()
    cx, cy = 16, 16.8
    for i in range(0, 10, 2):           # cada punta: dos caras (izquierda = luz, derecha = sombra)
        o = pts[i]; l = pts[(i - 1) % 10]; r = pts[(i + 1) % 10]
        face = [(cx, cy), o, l] if light else [(cx, cy), o, r]
        d.polygon([P(*q) for q in face], fill=255)
    return im


def glint():
    im, d = new()
    for (x, y, k) in ((9, 8, 1.0), (23, 22, 0.6)):
        d.polygon([P(x, y - 5 * k), P(x + 1.2 * k, y - 1.2 * k), P(x + 5 * k, y), P(x + 1.2 * k, y + 1.2 * k),
                   P(x, y + 5 * k), P(x - 1.2 * k, y + 1.2 * k), P(x - 5 * k, y), P(x - 1.2 * k, y - 1.2 * k)], fill=255)
    return im


icons = [drums(), guitar(True), guitar(False), mic(), star(), crown(), trophy(), bomb(), skull(), bolt(), link(), pad(),
         disc(), flame(), note(), clock(), coin(), rim(), star_faces(True), star_faces(False), glint()]
atlas = Image.new("L", (256, 128), 0)
for i, im in enumerate(icons):
    atlas.paste(im.resize((32, 32), Image.LANCZOS), ((i % 8) * 32, (i // 8) * 32))
px = atlas.load()
data = bytearray()
for y in range(128):
    for x in range(0, 256, 2):
        data.append(((px[x, y] + 8) // 17) | (((px[x + 1, y] + 8) // 17) << 4))
names = ["DRUMS", "BASS", "GUITAR", "MIC", "STAR", "CROWN", "TROPHY", "BOMB", "SKULL", "BOLT", "LINK", "PAD", "DISC",
         "FLAME", "NOTE", "CLOCK", "COIN", "RIM", "STAR_L", "STAR_D", "GLINT"]
with open(sys.argv[1], "w") as f:
    f.write("// Generado por tools/gen_icons.py (siluetas dibujadas a mano con PIL). No editar.\n")
    # el enum ICON_* está en common.h (mismo orden que names)
    f.write("static const unsigned char icon_tex[%d] __attribute__((aligned(16))) = {\n" % len(data))
    for i in range(0, len(data), 32):
        f.write(",".join(str(b) for b in data[i:i + 32]) + ",\n")
    f.write("};\n")
if len(sys.argv) > 2:
    atlas.resize((1024, 512), Image.NEAREST).save(sys.argv[2])
