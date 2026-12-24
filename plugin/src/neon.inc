// ---- «OVERPLUGGED»: el logo del menú principal como letrero de neón averiado ----
// (incluido en mp.c) El logo son 4 texturas del juego (MainMenu > RB2logo_reposition > UIElement_1 > rbu_logo01sm..04sm).
// El garabato rojo «UNPLUGGED» se borra oscureciendo los rojos de su paleta EN MEMORIA (no se reparte nada del juego) y
// encima va nuestro letrero: OVER (amarillo) falla letra a letra, PLUGGED (rojo) aguanta. Gustos del usuario (24/12/2026):
// chispas disparadas a los LADOS, solo del contorno de OVER, tenues (alfa 0,6) y cada 3-6 s; parpadea mucho más que chispea.
static u32 nl_menu, nl_node[4], nl_retry; static int nl_ok;
static float nl_lv[4], nl_pl;              // brillo de cada letra de OVER y de PLUGGED
static const u8 *nl_q[4]; static u8 nl_qn[4], nl_wait[4];   // patrón en curso por letra (en centésimas), a 25 pasos por segundo
static u32 nl_t, nl_step; static int nl_next_l, nl_next_w, nl_next_s, nl_boom;
typedef struct { float x, y, vx, vy, age, life, len; u8 col; } Chispa;
#define NCH 60
static Chispa nl_ch[NCH]; static int nl_chi;
// Dónde está OVER: origen (abajo a la izquierda de la O), inclinación, ancho, alto y fuerza de las chispas. Menú / pantalla de inicio.
typedef struct { float x, y, co, si, w, h, v0, v1; } Sitio;
static const Sitio NL_MENU = {270.0f, 62.4f, 0.9716f, 0.2368f, 32.0f, 10.5f, 3.5f, 8.2f};
static const Sitio *nl_s = &NL_MENU;
static const u8 NLP_TEMBLOR[] = {50, 64, 50}, NLP_CORTE[] = {30, 12, 10, 10, 60, 45, 110}, NLP_APAGON[] = {30, 10, 10, 12, 10, 10, 45},
                NLP_FOGONAZO[] = {150, 130, 115}, NLP_L1[] = {20, 10, 70, 20, 95}, NLP_L2[] = {25, 70, 15, 90}, NLP_L3[] = {10, 8, 50, 10, 10, 80, 30, 110},
                NLP_INICIO[] = {0, 0, 0, 0, 0, 0, 0, 60, 10, 5, 5, 80, 30, 110};
static float nl_r(float a, float b) { return a + (b - a) * (float)(rnd32() >> 16) * (1.0f / 65535.0f); }
static void nl_put(int l, const u8 *p, int n, int wait) { nl_q[l] = p; nl_qn[l] = n; nl_wait[l] = wait; }
#define NL_WORD(p, lag) do { for (int l_ = 0; l_ < 4; l_++) nl_put(l_, p, sizeof(p), (lag) && rnd32() % 3 == 0); } while (0)

// Borra los rojos de las tres texturas con garabato. Se repasa de vez en cuando por si el menú se ha vuelto a cargar.
static int nl_erase(void) {
    static const char *const nm[3] = {"rbu_logo01sm", "rbu_logo02sm", "rbu_logo03sm"};
    for (int i = 0; i < 3; i++) {
        u32 n = ui_node_find(nl_node[3], nm[i]), r = n ? R32(n + 0x164) : 0, t = valid_ptr(r) ? R32(r) : 0;
        if (!valid_ptr(t) || R32(t + 4) != (i == 1 ? 0x00400020u : 0x00400040u) || R32(t + 0xC) != 0x01080500) return 0;
        u32 pal = R32(t + 0x1C); int ch = 0;
        if (!valid_ptr(pal)) return 0;
        for (int k = 0; k < 256; k++) {
            u32 c = R32(pal + 4 * k); int cr = c & 255, cg = (c >> 8) & 255, cb = (c >> 16) & 255;
            if (cr > cg + 6 && cr > cb + 6) { R32(pal + 4 * k) = c & 0xFF000000; ch = 1; }
        }
        if (ch) ui_flush((void *)pal, 1024);
    }
    return 1;
}
static int nl_find(void) {                 // piezas de las que depende el sitio y la visibilidad del logo
    u32 m = ui_menu_ptr("MainMenu");
    if (m == nl_menu && nl_ok && nl_retry % 30) { nl_retry++; return 1; }
    if (m != nl_menu) { nl_menu = m; nl_ok = 0; nl_retry = 0; }
    if (nl_retry++ % 30 && !nl_ok) return 0;
    static const char *const nm[4] = {"front_black", "MainMenu_all", "RB2logo_reposition", "UIElement_1"};
    for (int i = 0; i < 4; i++) if (!valid_ptr(nl_node[i] = ui_node_find(i == 3 ? nl_node[2] : m, nm[i]))) return nl_ok = 0;
    return nl_ok = nl_erase();
}
static void nl_spark(float x, float y, int side, float an, float sp, int col) {
    Chispa *c = &nl_ch[nl_chi]; nl_chi = (nl_chi + 1) % NCH;
    c->x = x; c->y = y; c->vx = side * sp * fsin(an + 1.5708f); c->vy = sp * fsin(an);
    c->age = -nl_r(0, 1.6f); c->life = nl_r(13, 30); c->len = 0; c->col = col;
}
static void nl_burst2(int n, float a0, float a1, float v0, float v1) {   // salen del contorno de OVER hacia fuera; los dos extremos mandan
    const Sitio *s = nl_s; float h = s->h;
    for (int i = 0; i < n; i++) {
        float u, v; int side, k = i % 6, r = rnd32() % 100;
        if (k == 0 || r < 36) { u = -2.5f; v = nl_r(-0.93f * h, -1.0f); side = -1; }
        else if (k == 1 || r < 72) { u = s->w; v = nl_r(-0.93f * h, -1.0f); side = 1; }
        else { u = nl_r(0, s->w - 2.0f); v = (rnd32() & 1) ? 1.5f : -h - 1.5f; side = (rnd32() & 1) ? 1 : -1; }
        nl_spark(s->x + u * s->co - v * s->si, s->y + u * s->si + v * s->co, side, nl_r(a0, a1), nl_r(v0, v1), 0);
    }
}
static void nl_burst(int n) { nl_burst2(n, -0.90f, 0.28f, nl_s->v0, nl_s->v1); }
static float nl_acc;
static void nl_chispas(float dt, float vis) {
    for (int i = 0; i < NCH; i++) {        // mover y resplandor de cada chispa
        Chispa *c = &nl_ch[i];
        if (c->life <= 0) continue;
        float d = dt;
        if (c->age < 0) { c->age += dt; if (c->age <= 0) continue; d = c->age; } else c->age += dt;
        if (c->age >= c->life) { c->life = 0; continue; }
        c->x += c->vx * d; c->y += c->vy * d; c->len += d;
        float f = 1.0f - 0.085f * d; if (f < 0) f = 0;
        c->vx *= f; c->vy = c->vy * f + 0.11f * d;
        float k = c->age / c->life;
        ui_neon_glow((int)c->x, (int)c->y, 6, 1.0f, 0.75f - 0.35f * k, 0.25f * (1.0f - k), 0.34f * vis * (1.0f - k));
    }
    ui_neon_sparks_begin();
    for (int i = 0; i < NCH; i++) {
        Chispa *c = &nl_ch[i];
        if (c->life <= 0 || c->age <= 0) continue;
        float k = c->age / c->life, q = 0.75f * vis * (1.0f - k * k), l = c->len < 2.8f ? c->len : 2.8f;
        ui_neon_spark(c->x, c->y, c->x - c->vx * l, c->y - c->vy * l + 0.05f * l * l, 0.85f - 0.3f * k, q, q * (c->col ? 0.55f - 0.4f * k : 0.98f - 0.5f * k), q * (c->col ? 0.25f : 0.8f) * (1.0f - k) * (1.0f - k));
    }
}
static void nl_tick(void) {                // un paso de 40 ms
    float s = 0;
    for (int l = 0; l < 4; l++) {
        float v = 1.0f + 0.05f * fsin(nl_step * (0.48f + 0.07f * l) + l) - (rnd32() % 100 < 15 ? 0.14f : 0);   // zumbido
        if (nl_qn[l]) { if (nl_wait[l]) nl_wait[l]--; else { v = *nl_q[l]++ * 0.01f * nl_r(0.92f, 1.08f); nl_qn[l]--; } }
        nl_lv[l] = v; s += v;
    }
    nl_pl = s < 2.0f ? 0.88f : 1.0f;
    nl_step = (nl_step + 1) & 1023;        // acotado: fsin() resta vueltas una a una
    if (nl_boom && --nl_boom == 0) { NL_WORD(NLP_FOGONAZO, 0); nl_burst(8 + rnd32() % 5); return; }
    if (nl_boom) return;
    if (--nl_next_s <= 0) { NL_WORD(NLP_APAGON, 0); nl_boom = sizeof(NLP_APAGON) + 1; nl_next_s = 75 + rnd32() % 76; nl_next_w = 28 + rnd32() % 30; nl_next_l = 10 + rnd32() % 10; return; }
    if (--nl_next_w <= 0) { if (rnd32() % 5 < 3) NL_WORD(NLP_TEMBLOR, 1); else NL_WORD(NLP_CORTE, 1); nl_next_w = 30 + rnd32() % 45; }
    if (--nl_next_l <= 0) {
        int l = rnd32() & 3, k = rnd32() % 3;
        if (!nl_qn[l]) { if (k == 0) nl_put(l, NLP_L1, sizeof(NLP_L1), 0); else if (k == 1) nl_put(l, NLP_L2, sizeof(NLP_L2), 0); else nl_put(l, NLP_L3, sizeof(NLP_L3), 0); }
        nl_next_l = 9 + rnd32() % 14;
    }
}
static void neon_frame(void) {
    static int was; u32 now = sceKernelGetSystemTimeLow();
    if (!top_is("MainMenu") || !nl_find()) { was = 0; return; }
    if (!was) {                            // al llegar al menú se enciende titubeando
        was = 1; nl_t = now; nl_boom = 0; nl_next_s = 60 + rnd32() % 40; nl_next_w = 45; nl_next_l = 25; nl_s = &NL_MENU;
        NL_WORD(NLP_INICIO, 1); for (int i = 0; i < NCH; i++) nl_ch[i].life = 0;
        for (int l = 0; l < 4; l++) nl_lv[l] = 0;
        nl_pl = 0.88f;
    }
    float dt = (now - nl_t) * (1.0f / 40000.0f);      // en pasos de 40 ms
    if (dt > 5.0f) dt = 5.0f;
    nl_t = now; nl_acc += dt; while (nl_acc >= 1.0f) { nl_acc -= 1.0f; nl_tick(); }
    float vis = (1.0f - RF(nl_node[0] + 0x9C)) * RF(nl_node[1] + 0x9C) * RF(nl_node[2] + 0x9C) * RF(nl_node[3] + 0x9C);
    if (!(vis > 0.02f)) return;
    if (vis > 1.0f) vis = 1.0f;
    int dx = (int)(RF(nl_node[1] + 0x70) + RF(nl_node[2] + 0x70) + RF(nl_node[3] + 0x70) + 1000.5f) - 1249;
    int dy = (int)(RF(nl_node[1] + 0x74) + RF(nl_node[2] + 0x74) + RF(nl_node[3] + 0x74) + 1000.5f) - 1014;
    ui_neon_begin(dx, dy, 0);
    for (int i = 0; i < 5; i++) ui_neon_off(i, vis);
    float s = (nl_lv[0] + nl_lv[1] + nl_lv[2] + nl_lv[3]) * 0.25f;
    for (int l = 0; l < 4; l++) ui_neon_light(274 + l * 8, 59 + l * 2, 38, 27, 1.0f, 0.70f, 0.12f, 0.34f * nl_lv[l] * vis);   // tiñe lo que hay alrededor
    for (int k = 0; k < 3; k++) ui_neon_light(311 + k * 18, 68 + k * 4, 40, 28, 0.93f, 0.10f, 0.09f, 0.46f * nl_pl * vis);
    if (s > 1.12f) ui_neon_light(286, 62, 80, 55, 1.0f, 0.75f, 0.3f, (s - 1.0f) * 0.9f * vis);                                 // fogonazo
    for (int l = 0; l < 4; l++) ui_neon_on(l, nl_lv[l] * vis);
    ui_neon_on(4, nl_pl * vis);
    nl_chispas(dt, vis);
    ui_neon_end();
}
