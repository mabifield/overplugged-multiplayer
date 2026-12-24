#!/usr/bin/env python3
"""Genera plugin/src/neon.h: letrero «OVERPLUGGED» del menú principal. Letras propias, dibujadas a trazos (nada del juego).
Atlas 256x256 CLUT4 donde cada texel guarda la distancia al centro del tubo (15 = centro, 0 = a R píxeles o más); las
paletas la convierten en tubo encendido con su halo, tubo apagado o mancha de luz.  Uso: gen_neon.py plugin/src/neon.h"""
import re, sys, math, random
import numpy as np
G = {'O': 'M30,0 C-8,2 -6,80 28,80 C64,80 62,-4 24,2', 'V': 'M0,2 L27,80 L57,-2', 'E': 'M52,1 L5,3 L3,79 L54,75 M5,41 L43,37',
     'R': 'M5,82 L5,3 C64,-10 60,42 7,44 L56,83', 'P': 'M6,83 L5,3 C66,-10 62,48 7,46', 'L': 'M6,0 L3,78 L50,75',
     'U': 'M3,0 C0,62 4,80 28,80 C55,80 53,40 54,-2', 'G': 'M53,15 C40,-10 1,0 2,42 C3,90 56,86 55,49 L31,50', 'D': 'M8,1 L5,80 C72,78 70,-4 0,4'}
ESC, R, X0, Y0, ANG, H, PASO, K = 3.5, 3.4, 302, 381, math.radians(13.7), 64, 49, .6 / 3.6654   # texels por píxel de PSP; margen; sitio en la maqueta
def tramos(d):
    p, out = None, []
    for op, a in re.findall(r'([MLC])([^MLC]*)', d):
        n = [float(v) for v in re.findall(r'-?\d+\.?\d*', a)]
        if op == 'M': p = n
        elif op == 'L': out.append((p, n)); p = n
        else:
            for i in range(0, len(n), 6):
                b, c, e = n[i:i+2], n[i+2:i+4], n[i+4:i+6]; q = p
                for t in range(1, 13):
                    t /= 12; w = [(1-t)**3*p[k] + 3*t*(1-t)**2*b[k] + 3*t*t*(1-t)*c[k] + t**3*e[k] for k in (0, 1)]; out.append((q, w)); q = w
                p = e
    return out
rnd = random.Random(4); letras = []
for i, c in enumerate('OVERPLUGGED'):
    k = H / 80; a = math.radians(rnd.uniform(-5, 5)); dy = rnd.uniform(-3, 3); sx = k * PASO / 66 / k
    def pt(q):
        x, y = q[0] * sx, q[1] * k; x, y = x*math.cos(a) - y*math.sin(a) + PASO*i, x*math.sin(a) + y*math.cos(a) + dy - H
        x, y = x*math.cos(ANG) - y*math.sin(ANG) + X0, x*math.sin(ANG) + y*math.cos(ANG) + Y0
        return (888 - 80.3 + 0) / 3.6654 + x * K, y * K                       # píxeles de la PSP
    letras.append([(pt(p), pt(q)) for p, q in tramos(G[c])])
def dist(segs, x0, y0, w, h):
    xs = x0 + (np.arange(w) + .5) / ESC; ys = y0 + (np.arange(h) + .5) / ESC; X, Y = np.meshgrid(xs, ys); D = np.full((h, w), 99.)
    for (ax, ay), (bx, by) in segs:
        dx, dy = bx-ax, by-ay; t = np.clip(((X-ax)*dx + (Y-ay)*dy) / max(1e-9, dx*dx+dy*dy), 0, 1); D = np.minimum(D, np.hypot(X-ax-t*dx, Y-ay-t*dy))
    return D
A = np.zeros((256, 256), np.uint8); piezas = []; ax = ay = fila = 0
for segs in letras[:4] + [sum(letras[4:], [])]:
    P = [p for s in segs for p in s]; x0, y0 = math.floor(min(p[0] for p in P) - R), math.floor(min(p[1] for p in P) - R)
    w, h = math.ceil(max(p[0] for p in P) + R) - x0, math.ceil(max(p[1] for p in P) + R) - y0
    tw, th = math.ceil(w*ESC), math.ceil(h*ESC)
    if ax + tw > 256: ax, ay, fila = 0, ay + fila + 1, 0
    assert ax + tw <= 256 and ay + th <= 256 - 32, (tw, th, ax, ay)
    A[ay:ay+th, ax:ax+tw] = np.clip(np.rint(15 * (1 - dist(segs, x0, y0, tw, th) / R)), 0, 15)
    piezas.append((x0, y0, w, h, ax, ay, round(w*ESC), round(h*ESC))); ax += tw + 1; fila = max(fila, th)
g = np.hypot(*np.meshgrid(np.arange(32) - 15.5, np.arange(32) - 15.5)) / 15.5                                   # mancha de luz redonda, abajo a la derecha
A[224:256, 224:256] = np.rint(15 * np.clip((np.exp(-(g*1.75)**2) - math.exp(-1.75**2)) / (1 - math.exp(-1.75**2)), 0, 1))
ss = lambda a, b, d: (lambda t: t*t*(3-2*t))(min(1, max(0, (d-a)/(b-a))))
def pal(f): return ','.join('0x%08x' % (lambda c: c[3] << 24 | c[2] << 16 | c[1] << 8 | c[0])([int(min(1, max(0, v)) * 255 + .5) for v in f(R * (1 - i/15))]) for i in range(16))
def on(col, nuc):
    def f(d):
        if d >= R: return 0, 0, 0, 1
        tubo, cen, halo = ss(1.0, .62, d), ss(.5, .1, d), (.42*math.exp(-(d/1.5)**2/2) + .2*math.exp(-(d/2.3)**2/2)) * (1 - (d/R)**3)
        return [c*(tubo*.95 + halo) + n*cen*.75 for c, n in zip(col, nuc)] + [1]
    return f
def off(borde, dentro):
    def f(d): t = ss(.45, .2, d); return [b*(1-t) + q*t for b, q in zip(borde, dentro)] + [ss(1.0, .62, d)]
    return f
datos = [int(A[y, x]) | int(A[y, x+1]) << 4 for y in range(256) for x in range(0, 256, 2)]
with open(sys.argv[1], 'w', newline='\n') as o:
    o.write('// Generado por tools/gen_neon.py. No editar.\nstatic const short neon_pz[5][8] = {   // O, V, E, R, PLUGGED: x, y, ancho, alto en pantalla; u, v, ancho, alto en el atlas\n')
    o.write(''.join('    {%s},\n' % ','.join(map(str, p)) for p in piezas) + '};\n')
    o.write('static const unsigned int neon_pal[6][16] __attribute__((aligned(64))) = {\n')
    for f in (on((1, .70, .12), (.5, .6, .55)), on((.93, .10, .09), (.45, .38, .34)), off((.29, .267, .157), (.09, .08, .05)), off((.29, .133, .141), (.09, .043, .047))): o.write('    {%s},\n' % pal(f))
    o.write('    {%s},\n' % ','.join('0x%08x' % (0xff000000 | (i*17) * 0x010101) for i in range(16)))
    o.write('    {%s},\n};\n' % pal(lambda d: [min(1, max(0, 1.25 - d/1.1)) * c for c in (.7, .85, 1)] + [1]))
    o.write('static const unsigned char neon_tex[%d] __attribute__((aligned(16))) = {\n' % len(datos) + ''.join(','.join(map(str, datos[i:i+64])) + ',\n' for i in range(0, len(datos), 64)) + '};\n')
print('piezas', piezas)
