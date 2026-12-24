// ---- Pantalla de inicio: el tigre raja «UNPLUGGED», OVER se enchufa a PLUGGED y cae el rayo ----
// (incluido en mp.c, detrás de neon.inc) Copia de la maqueta aprobada por el usuario el 24/12/2026 (mismas garras, trozos y tiempos:
// intro.h). El garabato rojo se borra de la paleta en memoria, como en el menú, y la palabra la dibujamos nosotros a trozos con la
// textura del propio juego. Sale entera una vez por arranque; al volver a esta pantalla, el letrero ya está puesto.
// Sonido: PLUGIN_DIR intro.snd (ADPCM 4 bits, 22050 Hz, mono), leído de la tarjeta a trocitos. Si falta, se ve igual pero muda.
#include "intro.h"
#include <pspaudio.h>

// --- sonido
static volatile int snd_run, snd_vol, snd_ready, snd_live; static short snd_buf[2][1024] __attribute__((aligned(64))); static u8 snd_in[256];
static int snd_thread(SceSize a, void *b) {
    static const short st[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
    static const s8 ia[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    u32 h[2] = {0, 0}; int ch = -1, pr = 0, ix = 0, k = 0, vol = 0, fd = sceIoOpen(PLUGIN_DIR "intro.snd", PSP_O_RDONLY, 0);
    if (fd >= 0 && sceIoRead(fd, h, 8) == 8 && h[0] == 0x4E534252) ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 1024, PSP_AUDIO_FORMAT_MONO);
    logf("inicio: sonido fd %x canal %x", fd, ch);
    while (ch >= 0) {
        int n = sceIoRead(fd, snd_in, 256);
        if (n < 256 || (!snd_run && vol <= 0)) break;
        short *o = snd_buf[k];
        for (int i = 0; i < 512; i++) {
            int c = (snd_in[i >> 1] >> ((i & 1) * 4)) & 15, s = st[ix], q = s >> 3, p0 = pr;
            if (c & 4) q += s;
            if (c & 2) q += s >> 1;
            if (c & 1) q += s >> 2;
            pr += (c & 8) ? -q : q; pr = pr > 32767 ? 32767 : pr < -32768 ? -32768 : pr;
            ix += ia[c & 7]; ix = ix < 0 ? 0 : ix > 88 ? 88 : ix;
            o[2 * i] = (p0 + pr) >> 1; o[2 * i + 1] = pr;
        }
        int w = snd_run ? snd_vol : 0;                       // al salir de la pantalla se apaga en unas décimas, sin cortes
        vol = w > vol ? w : vol - w > 0x1000 ? vol - 0x1000 : w;
        sceAudioOutputPannedBlocking(ch, vol, vol, o); k ^= 1; snd_ready = 1;
    }
    if (ch >= 0) { while (sceAudioGetChannelRestLength(ch) > 0) sceKernelDelayThread(5000); sceAudioChRelease(ch); }
    if (fd >= 0) sceIoClose(fd);
    snd_ready = 1; snd_run = 0; snd_live = 0;
    sceKernelExitDeleteThread(0);
    return 0;
}

static void snd_start(void) {
    if (snd_live) { snd_ready = 1; return; }                 // el anterior aún se está apagando
    snd_run = 1; snd_ready = 0; snd_vol = 0x8000; snd_live = 1;
    int th = sceKernelCreateThread("rbmulti_intro", snd_thread, 0x12, 0x2000, 0, 0);
    if (th < 0 || sceKernelStartThread(th, 0, 0) < 0) { snd_run = 0; snd_ready = 1; snd_live = 0; }
}

// --- cuentas
static u32 it_sd; static float it_rnd(float a, float b) { it_sd = it_sd * 1664525u + 1013904223u; return a + (b - a) * (float)(it_sd >> 16) * (1.0f / 65535.0f); }
static float cl1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float it_sqrt(float v) { float r; if (v <= 0) return 0; __asm__("sqrt.s %0, %1" : "=f"(r) : "f"(v)); return r; }
static float it_exp(float v) { if (v > 0) v = 0; v = 1.0f + v * (1.0f / 64.0f); if (v < 0) return 0; for (int i = 0; i < 6; i++) v *= v; return v; }   // e^v, v <= 0

// Tira con brillo a los dos lados: núcleo de ancho w (color c) y resplandor hasta g píxeles más allá (color cg que muere a negro).
#define PTS 33
static float qx[PTS], qy[PTS], qa[PTS], qb[PTS];              // línea y su perpendicular
static void it_perp(int n) {
    for (int i = 0; i < n; i++) {
        int a = i ? i - 1 : 0, b = i < n - 1 ? i + 1 : i; float x = qx[b] - qx[a], y = qy[b] - qy[a], l = it_sqrt(x * x + y * y);
        if (l < 0.001f) l = 0.001f;
        qa[i] = -y / l; qb[i] = x / l;
    }
}
static void it_side(int n, const float *w0, const float *w1, float m, u32 c0, u32 c1) {   // banda entre w0 y w1 píxeles del eje (m = -1 / 1: lado)
    for (int i = 0; i < n; i++) { float a = w0[i] * m, b = w1[i] * m; ui_fx_v(qx[i] + qa[i] * a, qy[i] + qb[i] * a, c0); ui_fx_v(qx[i] + qa[i] * b, qy[i] + qb[i] * b, c1); }
    ui_fx_cut();
}
static void it_line(int n, float w, float w_end, float g, u32 c, u32 cg) {
    float a[PTS] = {0}, b[PTS] = {0}, z[PTS] = {0};
    for (int i = 0; i < n; i++) { a[i] = (w + (w_end - w) * i / (n - 1)) * 0.5f; b[i] = a[i] + g; z[i] = 0; }
    if (g > 0) { it_side(n, z, b, 1, cg, 0xFF000000); it_side(n, z, b, -1, cg, 0xFF000000); }
    if (w <= 0) return;
    for (int i = 0; i < n; i++) b[i] = -a[i];
    it_side(n, b, a, 1, c, c);
}
static int it_jag(float ax, float ay, float bx, float by, float am, int lv) {      // línea quebrada (2^lv + 1 puntos)
    int n = 1 << lv; qx[0] = ax; qy[0] = ay; qx[n] = bx; qy[n] = by;
    for (int s = n; s > 1; s >>= 1) for (int i = 0; i < n; i += s) {
        float x = qx[i + s] - qx[i], y = qy[i + s] - qy[i], k = it_rnd(-am, am); int m = i + s / 2;
        qx[m] = (qx[i] + qx[i + s]) * 0.5f - y * k; qy[m] = (qy[i] + qy[i + s]) * 0.5f + x * k;
    }
    it_perp(n + 1); return n + 1;
}
#define LOCX(u, v) (IT_X0 + (u) * IT_CO - (v) * IT_SI)
#define LOCY(u, v) (IT_Y0 + (u) * IT_SI + (v) * IT_CO)

// --- zarpazos
static void it_claw(int z, float t, float vis) {
    static const float zt[2] = {IT_Z1, IT_Z2};
    t -= zt[z]; if (t < 0 || t > 0.8f) return;
    float e = cl1((t - 0.08f) / 0.6f), p = 1.0f - e, cie = cl1(1.0f - (t - 0.35f) / 0.4f), ng = 0.96f * cl1((0.8f - t) / 0.25f) * vis;
    float cr = 0.6f * p + 0.4f * it_sqrt(p), cg = 0.78f * p * p, cb = 0.51f * p * p * p * p * p, ta = t < 0.14f ? 1.0f - t / 0.14f : 0;
    u32 hot = ui_lum(cr, cg, cb, vis), hot2 = ui_lum(cr, cg, cb, vis * 0.55f), neg = (u32)(int)(ng * 255.0f) << 24;
    for (int c = 0; c < 4; c++) {
        float u = (t - it_ret[z][c] * 0.001f) / 0.075f, in[NG], ou[NG], gl[NG], wh[NG], wg[NG], ze[NG];
        if (u <= 0) continue;
        int n = u >= 1 ? NG : (int)(u * 14.0f) + 1; if (n < 3) continue;
        for (int i = 0; i < n; i++) {
            const short *g = it_garra[z][c][i]; qx[i] = g[0] * 0.0625f; qy[i] = g[1] * 0.0625f;
            float w = g[2] * 0.0625f, k = u < 1 ? cl1((n - 1 - i) / 2.2f) : 1.0f; int ex = i == 0 || i == n - 1;
            in[i] = ex ? 0 : w * cie * k * 0.5f; ou[i] = ex ? 0 : (w + 2.0f * p) * k * 0.5f; gl[i] = ou[i] + (ex ? 0 : 4.5f);
            wh[i] = ex ? 0 : (w * 1.25f + 0.8f) * k * 0.5f; wg[i] = wh[i] + (ex ? 0 : 6.0f); ze[i] = -in[i];
        }
        it_perp(n);
        ui_fx_begin(0); it_side(n, ze, in, 1, neg, neg);
        ui_fx_begin(1);
        for (int m = -1; m <= 1; m += 2) { it_side(n, in, ou, m, hot, hot); it_side(n, ou, gl, m, hot2, 0xFF000000); }
        if (ta > 0) {
            u32 w1 = ui_lum(1, 0.98f, 0.92f, ta * vis), w2 = ui_lum(1, 0.98f, 0.92f, ta * vis * 0.6f);
            for (int i = 0; i < n; i++) ze[i] = -wh[i];
            it_side(n, ze, wh, 1, w1, w1); it_side(n, wh, wg, 1, w2, 0xFF000000); it_side(n, wh, wg, -1, w2, 0xFF000000);
        }
    }
    ui_fx_end();
}

// --- la palabra a trozos
static u32 it_pal[256] __attribute__((aligned(64))), it_pix;
static void it_word(float t, float vis) {
    if (!it_pix || t > IT_Z2 + 1.0f) return;
    ui_ft_begin(it_pix, it_pal);
    float br = 1.15f + 0.9f * it_exp(-(t - IT_Z1) * 9.0f), a = cl1((t - IT_Z1 - 0.03f) / 0.06f);
    if (a <= 0) {
        u32 c = ((u32)(int)(vis * 255.0f) << 24) | 0x808080; static const u8 q[6][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 0}, {1, 1}, {0, 1}};
        for (int i = 0; i < 6; i++) { float u = q[i][0] ? 240 : 66, v = q[i][1] ? 100 : 58; ui_ft_v(u, v, u + 82, v + 75, c); }
    } else for (int k = 0; k < NTROZO; k++) {
        const Trozo *z = &it_trozo[k]; float dx = a * (z->i - 2) * 2.46f, dy = a * ((z->i & 1) ? 4.1f : -4.1f), an = a * (z->i - 2) * 0.05f, al = 1, b = br, u = t - IT_Z2 - 0.03f - z->r;
        if (u > 0) { dx += z->vx * u; dy += z->vy * u + 286.0f * u * u; an += z->g * u; al = cl1(1.4f - u / 0.6f); b += 0.7f * it_exp(-u * 5.0f); }
        if (al <= 0) continue;
        int l = (int)(b * 128.0f); if (l > 255) l = 255;
        u32 c = ((u32)(int)(al * vis * 255.0f) << 24) | (u32)l * 0x010101; float s = fsin(an), o = fsin(an + 1.5707963f);
        for (int i = 1; i < z->n - 1; i++) for (int j = 0; j < 3; j++) {
            const short *p = z->p[j == 0 ? 0 : i + j - 1]; float x = p[0] * 0.0625f, y = p[1] * 0.0625f, rx = x - z->cx, ry = y - z->cy;
            ui_ft_v(x - 82.0f, y - 75.0f, z->cx + dx + rx * o - ry * s, z->cy + dy + rx * s + ry * o, c);
        }
    }
    ui_ft_end();
}

// --- el enchufe
static float it_fly(float t) {                              // cuánto le falta a OVER para llegar a su sitio
    float u;
    if (t < IT_TV) return -230;
    if (t < IT_TV + 0.17f) { u = 1.0f - (t - IT_TV) / 0.17f; return -17.0f - 213.0f * u * u; }
    if (t < IT_TE - 0.07f) return -17.0f - 5.0f * fsin((t - IT_TV - 0.17f) / (IT_TE - IT_TV - 0.24f) * 1.5707963f);   // coge impulso…
    if (t < IT_TE) { u = (t - IT_TE + 0.07f) / 0.07f; return -22.0f * (1.0f - u * u); }                             // …y se clava
    return 2.2f * it_exp(-(t - IT_TE) * 22.0f) * fsin(t < IT_TE + 0.3f ? (t - IT_TE) * 90.0f + 1.5707963f : 0);
}
static float it_al;
static void it_box(float u0, float v0, float u1, float v1, u32 c, float d) {
    c = (c & 0xFFFFFF) | ((u32)(int)(it_al * 255.0f) << 24); v0 -= IT_ALTO * 0.5f; v1 -= IT_ALTO * 0.5f; u0 += d; u1 += d;
    ui_fx_v(LOCX(u0, v0), LOCY(u0, v0), c); ui_fx_v(LOCX(u1, v0), LOCY(u1, v0), c); ui_fx_v(LOCX(u0, v1), LOCY(u0, v1), c); ui_fx_v(LOCX(u1, v1), LOCY(u1, v1), c); ui_fx_cut();
}
#define RGBC(r, g, b) ((u32)(r) | (u32)(g) << 8 | (u32)(b) << 16)
static void it_plug(float t, float vis) {
    if (t < IT_TV - 0.15f || t > IT_TE + 0.23f) return;
    float d = it_fly(t), U = IT_PASO * 4; it_al = cl1((t - IT_TV + 0.15f) / 0.1f) * cl1(1.0f - (t - IT_TE - 0.03f) / 0.2f) * vis;
    ui_fx_begin(0);
    if (t < IT_TE) {
        it_box(U - 2.5f, -7.5f, U + 1.5f, 7.5f, RGBC(120, 124, 130), 0); it_box(U - 1.7f, -6.7f, U + 0.9f, 6.7f, RGBC(34, 36, 40), 0);
        it_box(U - 2.4f, -4.2f, U + 0.6f, -2.2f, 0, 0); it_box(U - 2.4f, 2.2f, U + 0.6f, 4.2f, 0, 0);
    }
    if (t > IT_TV) {
        for (int s = -1; s <= 1; s += 2) { it_box(U + 2, s * 3.2f - 1, U + 10, s * 3.2f + 1, RGBC(214, 206, 180), d); it_box(U + 2, s * 3.2f - 0.9f, U + 10, s * 3.2f - 0.3f, RGBC(255, 252, 236), d); }
        it_box(U - 2.5f, -5.6f, U + 3, 5.6f, RGBC(92, 96, 104), d); it_box(U - 2.5f, -5.6f, U + 3, -3.6f, RGBC(150, 155, 164), d); it_box(U - 3.5f, -3.8f, U - 1.5f, 3.8f, RGBC(60, 63, 70), d);
        float lat = t > IT_TE ? (t - IT_TE) * 9.0f : 0;
        for (int j = 0; j < PTS; j++) { float u = -2.0f - j * 7 + d, v = -IT_ALTO * 0.5f + 7.0f * fsin(j * 0.55f + t * 16.0f) * (j < 4 ? j * 0.25f : 1) * (1 + lat) + j * j * 0.1f; qx[j] = LOCX(u, v); qy[j] = LOCY(u, v); }
        it_perp(PTS); u32 al = (u32)(int)(it_al * 255.0f) << 24;
        it_line(PTS, 3.5f, 3.5f, 0, al, 0); if (t < IT_TE) it_line(PTS, 2.4f, 2.4f, 0, al | RGBC(58, 61, 68), 0); it_line(PTS, 0.8f, 0.8f, 0, al | RGBC(120, 124, 134), 0);
    }
    if (t > IT_TV + 0.15f && t < IT_TE && (int)(t * 60.0f) % 3) {                                  // arcos entre la clavija y la toma
        ui_fx_begin(1);
        for (int s = -1; s <= 1; s += 2) { float v = -IT_ALTO * 0.5f + s * 3.2f; int n = it_jag(LOCX(U + 10 + d, v), LOCY(U + 10 + d, v), LOCX(U - 1, v), LOCY(U - 1, v), 0.45f, 3); it_line(n, 1.0f, 1.0f, 5.0f, ui_lum(0.75f, 0.86f, 1, vis), ui_lum(0.45f, 0.65f, 1, vis * 0.6f)); }
    }
    ui_fx_end();
}

// --- el rayo
#define IMPX (LOCX(IT_PASO * 2, -IT_ALTO * 0.5f) - 1.0f)
#define IMPY (LOCY(IT_PASO * 2, -IT_ALTO * 0.5f) - IT_ALTO * 0.42f)
static const struct { short a, b, k; u8 s; } it_ray[7] = {{0, 50, 130, 0}, {50, 110, 95, 0}, {110, 170, 40, 1}, {190, 250, 125, 2}, {250, 330, 75, 2}, {330, 400, 40, 3}, {400, 480, 18, 3}};
static u32 it_seed;
static int it_branch(float x, float y, float dx, float dy, float am) { return it_jag(x, y, x + dx, y + dy, am, 3); }
static void it_bolt(int s, float k, float vis) {
    it_sd = it_seed + s * 7919u;
    u32 c = k < 0.6f ? ui_lum(0.45f, 0.7f, 1, k * vis) : ui_lum(1, 1, 1, k * vis), g1 = ui_lum(0.35f, 0.6f, 1, k * vis * 0.8f), g2 = ui_lum(0.35f, 0.6f, 1, k * vis * 0.32f), c2 = ui_lum(0.6f, 0.8f, 1, k * vis * 0.6f), g3 = ui_lum(0.35f, 0.6f, 1, k * vis * 0.3f);
    ui_fx_begin(1);
    for (int q = 0; q < 3; q++) {                             // tres troncos: el gordo en medio
        float bx[12], by[12], x0 = q == 0 ? 250 : q == 1 ? 95 : 372; int nb = q ? 3 : 9;
        int n = it_jag(x0 + it_rnd(-22, 22), -6, IMPX, IMPY, 0.22f, 5);
        for (int i = 0; i < nb; i++) { int j = 2 + (int)it_rnd(0, 24); bx[i] = qx[j]; by[i] = qy[j]; }
        it_line(n, q ? 2.2f : 5.2f, q ? 1.6f : 3.6f, q ? 6 : 9, c, g1);
        for (int i = 0; i <= n / 2; i++) { qx[i] = qx[2 * i]; qy[i] = qy[2 * i]; }     // resplandor ancho: con la mitad de puntos basta
        it_perp(n / 2 + 1); it_line(n / 2 + 1, 0, 0, q ? 18 : 32, 0, g2);
        for (int i = 0; i < nb; i++) { float l = it_rnd(q ? 24 : 34, q ? 60 : 95), sx = it_rnd(-1, 1) < 0 ? -1 : 1; n = it_branch(bx[i], by[i], sx * l * it_rnd(0.5f, 1), l * it_rnd(0.4f, 1), 0.23f); it_line(n, 1.4f, 0.3f, 4, c2, g3); }
    }
    for (int i = 0; i < 7; i++) { float sx = it_rnd(-1, 1) < 0 ? -1 : 1; int n = it_branch(IMPX, IMPY, sx * it_rnd(24, 95), it_rnd(-14, 30), 0.25f); it_line(n, 1.5f, 0.4f, 4, c2, g3); }
    ui_fx_end();
}
static void it_wave(float t, float vis) {                     // onda expansiva
    float u = (t - IT_TR) / 0.38f; if (u <= 0 || u >= 1) return;
    float q = 1.0f - (1.0f - u) * (1.0f - u), w = 2.0f + 5.0f * (1.0f - u); u32 c = ui_lum(0.59f, 0.76f, 1, 0.5f * (1.0f - u) * vis);
    ui_fx_begin(1);
    for (int m = -1; m <= 1; m += 2) {
        for (int i = 0; i <= 32; i++) { float a = i * 0.19634954f, x = fsin(a + 1.5707963f), y = fsin(a), rx = 4 + 117 * q, ry = 2.5f + 63 * q; ui_fx_v(IMPX + x * rx, IMPY + y * ry, c); ui_fx_v(IMPX + x * (rx + m * w), IMPY + y * (ry + m * w), 0xFF000000); }
        ui_fx_cut();
    }
    ui_fx_end();
}
static void it_rest(float t, float vis) {                     // electricidad que sigue corriendo por el cartel
    float u = t - IT_TR - 0.3f; if (u <= 0 || u >= 1.25f) return;
    it_sd = it_seed + 991u * (u32)(u / 0.07f); for (int i = 0; i < 4; i++) it_rnd(0, 1);
    if (it_rnd(0, 1) < 0.25f + u * 0.4f) return;
    float k = vis * (1.0f - u / 1.6f); ui_fx_begin(1);
    for (int i = u < 0.6f ? 3 : 1; i > 0; i--) {
        float a = it_rnd(-6, 170), r = it_rnd(0, 3), v = r < 1 ? 3 : r < 2 ? -IT_ALTO - 3 : -IT_ALTO * 0.5f, l = it_rnd(22, 48), h = it_rnd(-9, 9);
        int n = it_jag(LOCX(a, v), LOCY(a, v), LOCX(a + l, v + h), LOCY(a + l, v + h), 0.3f, 4); it_line(n, 1.0f, 0.5f, 4.5f, ui_lum(0.78f, 0.88f, 1, k), ui_lum(0.4f, 0.6f, 1, k * 0.5f));
    }
    ui_fx_end();
}
static void it_full(int m, u32 c) { ui_fx_begin(m); ui_fx_v(0, 0, c); ui_fx_v(480, 0, c); ui_fx_v(0, 272, c); ui_fx_v(480, 272, c); ui_fx_cut(); ui_fx_end(); }

// --- todo junto
static const Sitio IT_SITIO = {IT_X0, IT_Y0, IT_CO, IT_SI, IT_PASO * 4, IT_ALTO, 4.2f, 9.5f};
static u32 it_black, it_all, it_logo[2], it_last; static int it_on, it_done, it_ev, it_frames; static float it_t;
static int it_erase(int guarda) {                             // borra el garabato (y la primera vez se queda con sus rojos para los trozos)
    u32 m = ui_menu_ptr("StartScreen"), lg = m ? ui_node_find(m, "RB2logo_reposition") : 0;
    if (!valid_ptr(lg)) return 0;
    for (int i = 0; i < 2; i++) {
        u32 n = ui_node_find(lg, i ? "RBU_logo02" : "RBU_logo01"), r = n ? R32(n + 0x164) : 0, t = valid_ptr(r) ? R32(r) : 0;
        if (!valid_ptr(t) || R32(t + 4) != (i ? 0x00800040u : 0x00800100u) || R32(t + 0xC) != 0x01080500) return 0;
        u32 pal = R32(t + 0x1C); int ch = 0; if (!valid_ptr(pal) || !valid_ptr(R32(t + 0x18))) return 0;
        if (!i) it_pix = R32(t + 0x18);
        for (int k = 0; k < 256; k++) {
            u32 c = R32(pal + 4 * k); int cr = c & 255, cg = (c >> 8) & 255, cb = (c >> 16) & 255, x = cr - (cg > cb ? cg : cb), a = (x - 5) * 4;
            if (guarda && !i) it_pal[k] = (c & 0xFFFFFF) | ((u32)(a < 0 ? 0 : a > 255 ? 255 : a) << 24);
            if (x > 6) { R32(pal + 4 * k) = c & 0xFF000000; ch = 1; }
        }
        if (ch) ui_flush((void *)pal, 1024);
    }
    if (guarda) ui_flush(it_pal, 1024);
    return 1;
}
static void intro_frame(void) {
    u32 now = sceKernelGetSystemTimeLow(), m = top_is("StartScreen") ? ui_menu_ptr("StartScreen") : 0;
    if (!m) { if (it_on) { it_on = 0; it_done = 1; snd_run = 0; it_pix = 0; } return; }
    if (!it_on) {
        it_black = ui_node_find(m, "front_black"); it_all = ui_node_find(m, "startScrene_all");
        if (!valid_ptr(it_black) || !valid_ptr(it_all) || !it_erase(!it_done)) return;
        it_logo[0] = ui_node_find(m, "RB2logo_reposition"); it_logo[1] = ui_node_find(it_logo[0], "RBU_logo01");
        if (!valid_ptr(it_logo[1])) return;
        it_on = 1; it_ev = 0; it_frames = 0; it_t = it_done ? IT_TR + 3.0f : 0; it_last = now; it_seed = rnd32(); nl_acc = 0; nl_boom = 0; nl_s = &IT_SITIO;
        for (int i = 0; i < NCH; i++) nl_ch[i].life = 0;
        for (int l = 0; l < 4; l++) { nl_lv[l] = 0; nl_qn[l] = 0; }
        nl_next_s = 99; nl_next_w = 61; nl_next_l = 37; nl_pl = 1;
        if (it_done) { NL_WORD(NLP_INICIO, 1); it_ev = 7; }
        else {
            snd_start();
        }
    }
    if (++it_frames % 30 == 0) it_erase(0);
    float dt = (now - it_last) * 0.000001f; it_last = now; if (dt > 0.1f) dt = 0.1f;
    if (it_t > 0 || snd_ready || it_done || it_frames > 20) it_t += dt;                            // la imagen espera a que arranque el sonido
    float t = it_t, vis = cl1(1.0f - RF(it_black + 0x9C)) * cl1(RF(it_all + 0x9C)) * cl1(RF(it_logo[0] + 0x9C)) * cl1(RF(it_logo[1] + 0x9C)); int sx = 0, sy = 0;
    if (snd_run) snd_vol = (int)(vis * 32768.0f);
    if (t > 60.0f) it_t = t = 30.0f;
    if (it_hold && t * 1000.0f > it_hold) it_t = t = it_hold * 0.001f;
    if (it_again) { it_again = 0; it_t = 0.001f; it_ev = 0; snd_start(); return; }
    // temblor: se mueve la pantalla del juego y lo nuestro con ella
    static const float sac[3][3] = {{IT_Z1 + 0.02f, 2.4f, 0.28f}, {IT_Z2 + 0.02f, 3.4f, 0.34f}, {IT_TR - 0.02f, 9.0f, 0.8f}};
    it_sd = it_seed + (u32)(t * 30.0f) * 7717u; it_rnd(0, 1); it_rnd(0, 1);
    for (int i = 0; i < 3; i++) { float u = (t - sac[i][0]) / sac[i][2]; if (u >= 0 && u < 1) { float k = sac[i][1] * (1 - u) * it_sqrt(1 - u); sx += (int)it_rnd(-k - 0.5f, k + 0.5f); sy += (int)it_rnd(-k - 0.5f, k + 0.5f); } }
    RF(it_all + 0x70) = sx; RF(it_all + 0x74) = sy;
    // sucesos
    if (!(it_ev & 1) && t > IT_Z1 + 0.05f) { it_ev |= 1; for (int i = 0; i < 8; i++) { const short *g = it_garra[0][i & 3][5 + rnd32() % 8]; nl_spark(g[0] * 0.0625f, g[1] * 0.0625f, -1, nl_r(-0.44f, 1.05f), nl_r(5, 10), 1); } }
    if (!(it_ev & 2) && t > IT_Z2 + 0.05f) { it_ev |= 2; for (int i = 0; i < 8; i++) { const short *g = it_garra[1][i & 3][5 + rnd32() % 8]; nl_spark(g[0] * 0.0625f, g[1] * 0.0625f, 1, nl_r(-0.44f, 1.05f), nl_r(5, 10), 1); } }
    if (!(it_ev & 4) && t > IT_TR + 0.02f) { it_ev |= 4; nl_burst2(34, -1.3f, 0.6f, 6, 15); }
    if (t > IT_TR) { nl_acc += dt * 25.0f; while (nl_acc >= 1.0f) { nl_acc -= 1.0f; nl_tick(); } }
    if (vis < 0.02f) return;
    ui_neon_begin(0, 0, 1);
    // a oscuras antes del rayo, y el fogonazo cuando cae
    float osc = 0.42f * cl1((t - IT_Z2 - 0.25f) / 0.5f) * (1.0f - cl1((t - IT_TR) / 0.08f)), fl = 0, u = t - IT_TR, ca = 0; int ry = -1;
    if (osc > 0) it_full(0, (u32)(int)(osc * vis * 255.0f) << 24);
    if (u >= 0) { ca = u < 0.12f ? 1 : it_exp(-(u - 0.12f) * 4.2f); if (u > 0.1f) fl = 0.45f * cl1(1.0f - (u - 0.12f) / 0.8f); }
    for (int i = 0; i < 7; i++) if (u * 1000.0f >= it_ray[i].a && u * 1000.0f < it_ray[i].b) ry = i;
    if (ry >= 0) fl += it_ray[ry].k * 0.01f;
    if (fl > 0) {
        fl *= vis; u32 c = ui_lum(it_sqrt(1 + 1.3f * fl) - 1, it_sqrt(1 + 1.7f * fl) - 1, it_sqrt(1 + 2.3f * fl) - 1, 1);
        it_full(2, c); it_full(2, c); float w = u >= 0 ? cl1(1.0f - u / 0.05f) * 0.55f * vis : 0;
        it_full(1, ui_lum(0.085f * fl + 0.42f * w, 0.12f * fl + 0.47f * w, 0.19f * fl + 0.55f * w, 1));
    }
    // letrero
    float sv = cl1((t - IT_Z2 - 0.35f) / 0.3f) * vis, pl = 0; int fx = 0, fy = 0;
    ui_neon_move(sx, sy);
    if (sv > 0) {
        int k = (int)((t - IT_TPL) * 25.0f); if (t >= IT_TPL) pl = k < (int)sizeof(it_plu) ? it_plu[k] * 0.01f : 1.0f;
        if (u > 0.02f) pl = nl_pl;
        ui_neon_off(4, sv); ui_neon_off(5, sv);
        if (t > IT_TV) {
            float d = it_fly(t); fx = (int)(d * IT_CO + (d < 0 ? -0.5f : 0.5f)); fy = (int)(d * IT_SI + (d > 0 ? -0.5f : 0.5f));
            ui_neon_move(sx + fx, sy + fy); for (int l = 0; l < 4; l++) { ui_neon_off(l, sv); if (u < 0) ui_neon_on(l, 0.16f * sv); }
            ui_neon_move(sx, sy);
        }
        if (u > 0.02f) for (int l = 0; l < 4; l++) ui_neon_light((int)LOCX(IT_PASO * (l + 0.5f), -11), (int)LOCY(IT_PASO * (l + 0.5f), -11), 62, 48, 1.0f, 0.70f, 0.12f, 0.40f * nl_lv[l] * (1 + 1.5f * ca) * vis);
        if (pl > 0) for (int q = 0; q < 3; q++) ui_neon_light((int)LOCX(IT_PASO * (5.5f + 2.2f * q), -11), (int)LOCY(IT_PASO * (5.5f + 2.2f * q), -11), 66, 50, 0.93f, 0.10f, 0.09f, 0.55f * pl * vis);
        if (pl > 0) for (int i = 4; i < 6; i++) { ui_neon_on(i, pl * vis); if (ca > 0.02f) ui_neon_on(i, 0.9f * ca * vis); }
        if (u > 0.02f) {
            ui_neon_move(sx + fx, sy + fy);
            for (int l = 0; l < 4; l++) { ui_neon_on(l, nl_lv[l] * (1 + 0.5f * ca) * vis); if (ca > 0.02f) ui_neon_add(l, NP_BLA, ca * vis); }
            ui_neon_move(sx, sy);
        }
    }
    it_claw(0, t, vis); it_claw(1, t, vis);
    it_word(t, vis); it_plug(t, vis); it_wave(t, vis);
    if (ry >= 0) it_bolt(it_ray[ry].s, it_ray[ry].k * 0.01f, vis);
    it_rest(t, vis);
    ui_neon_begin(sx, sy, 1);
    if (ry >= 0) { float k = it_ray[ry].k * 0.01f * vis; ui_neon_glow((int)IMPX, (int)IMPY, 74, 0.5f, 0.72f, 1, 0.75f * k); ui_neon_glow((int)IMPX, (int)IMPY, 34, 0.8f, 0.92f, 1, 0.9f * k); }
    nl_chispas(dt * 25.0f, vis); ui_neon_end();
}
