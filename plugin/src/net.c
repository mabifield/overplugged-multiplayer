// Red local con sockets UDP normales (sceNetInet), sin servidor ad hoc ni IPs: las dos consolas se encuentran solas
// en la red de casa. Mientras no hay compañero, todo sale por difusión (255.255.255.255); en cuanto se oye a la otra
// consola, se le habla directamente a su IP (la difusión por Wi-Fi va lenta y se pierde más). Solo 2 jugadores: el
// compañero es la primera IP distinta de la nuestra que se oye, hasta que se cierra la sesión.
// Un hilo propio hace el arranque (llamadas bloqueantes); envío y recepción son no bloqueantes.
#include "common.h"
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <psputility_netmodules.h>
#include <pspwlan.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MP_PORT 19733          // partida; la descarga de canciones va en NET_XPORT (common.h)

volatile int g_net_state = NET_OFF;
volatile int g_net_peers;
volatile u32 g_net_my_ip, g_net_peer_ip;   // en orden de red; 0 = sin saber
static volatile int want_on;
static int sock = -1, inet_ready;
static volatile u32 peer_seen;

void net_request(int on) { want_on = on; }

static u16 hs(u16 v) { return (u16)((v >> 8) | (v << 8)); }
static u32 parse_ip(const char *s) {        // "192.168.1.5" -> orden de red
    u32 r = 0; int part = 0, n = 0;
    for (;; s++) {
        if (*s >= '0' && *s <= '9') { part = part * 10 + (*s - '0'); if (part > 255) return 0; }
        else if (*s == '.' || !*s) { ((u8 *)&r)[n++] = (u8)part; part = 0; if (!*s || n == 4) break; }
        else return 0;
    }
    return n == 4 ? r : 0;
}

static int inet_up(void) {                  // una vez por arranque del juego; no se apaga al salir de la sesión
    if (inet_ready) return 1;
    int r = sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON);
    logf("net: modulo COMMON %08x", r);
    r = sceUtilityLoadNetModule(PSP_NET_MODULE_INET);
    logf("net: modulo INET %08x", r);
    r = sceNetInit(0x20000, 0x20, 0x1000, 0x20, 0x1000);
    logf("net: sceNetInit %08x", r);
    r = sceNetInetInit();
    logf("net: sceNetInetInit %08x", r);
    r = sceNetApctlInit(0x1600, 0x30);
    logf("net: sceNetApctlInit %08x", r);
    r = sceNetApctlConnect(1);
    logf("net: sceNetApctlConnect %08x", r);
    int st = 0;
    for (int i = 0; i < 150 && want_on; i++) {          // PPSSPP tarda ~6 s en «conseguir IP»
        sceNetApctlGetState(&st);
        if (st == 4) break;
        sceKernelDelayThread(100 * 1000);
    }
    if (st != 4) { logf("net: sin IP (estado %d)", st); return 0; }
    SceNetApctlInfo inf;
    memset(&inf, 0, sizeof(inf));
    if (sceNetApctlGetInfo(8, &inf) == 0) g_net_my_ip = parse_ip(inf.ip);   // 8 = PSP_NET_APCTL_INFO_IP
    logf("net: mi IP %s", inf.ip);
    inet_ready = 1;
    return 1;
}

int net_sock_open(int port) {
    int s = sceNetInetSocket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { logf("net: socket %08x", s); return -1; }
    int uno = 1, buf = 0x40000;
    sceNetInetSetsockopt(s, SOL_SOCKET, SO_BROADCAST, &uno, sizeof(uno));
    sceNetInetSetsockopt(s, SOL_SOCKET, SO_REUSEADDR, &uno, sizeof(uno));
    sceNetInetSetsockopt(s, SOL_SOCKET, SO_NONBLOCK, &uno, sizeof(uno));
    sceNetInetSetsockopt(s, SOL_SOCKET, SO_RCVBUF, &buf, sizeof(buf));
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_len = sizeof(a); a.sin_family = AF_INET; a.sin_port = hs((u16)port);
    int r = sceNetInetBind(s, (struct sockaddr *)&a, sizeof(a));
    if (r < 0) { logf("net: bind %d %08x errno %d", port, r, sceNetInetGetErrno()); sceNetInetClose(s); return -1; }
    return s;
}

void net_sock_close(int s) { if (s >= 0) sceNetInetClose(s); }

int net_sock_send(int s, int port, const void *data, int len) {
    struct sockaddr_in d;
    memset(&d, 0, sizeof(d));
    d.sin_len = sizeof(d); d.sin_family = AF_INET; d.sin_port = hs((u16)port);
    d.sin_addr.s_addr = g_net_peer_ip ? g_net_peer_ip : 0xFFFFFFFFu;
    return sceNetInetSendto(s, data, len, 0, (struct sockaddr *)&d, sizeof(d));
}

int net_sock_recv(int s, void *data, int maxlen) {   // >0 = bytes del compañero; 0 = nada
    for (int i = 0; i < 8; i++) {
        struct sockaddr_in f;
        socklen_t fl = sizeof(f);
        memset(&f, 0, sizeof(f));
        int n = (int)sceNetInetRecvfrom(s, data, maxlen, 0, (struct sockaddr *)&f, &fl);
        if (n <= 0) return 0;
        u32 ip = f.sin_addr.s_addr;
        if (ip == g_net_my_ip) continue;                 // nuestra propia difusión
        if (!g_net_peer_ip) {
            g_net_peer_ip = ip;
            const u8 *b = (const u8 *)&ip;
            logf("net: compañero en %d.%d.%d.%d", b[0], b[1], b[2], b[3]);
        } else if (ip != g_net_peer_ip) continue;        // otra consola de la casa: no es de esta partida
        peer_seen = sceKernelGetSystemTimeLow();
        return n;
    }
    return 0;
}

int net_send(const void *data, int len) {
    if (g_net_state != NET_READY || sock < 0) return -1;
    int r = net_sock_send(sock, MP_PORT, data, len);
    static u32 last_log;
    if (r < 0) {
        u32 now = sceKernelGetSystemTimeLow() / 1000000;
        if (now != last_log) { last_log = now; logf("net: error al enviar %08x errno %d (len %d)", r, sceNetInetGetErrno(), len); }
    }
    return r;
}

int net_recv(void *data, int maxlen) {
    if (g_net_state != NET_READY || sock < 0) return 0;
    return net_sock_recv(sock, data, maxlen);
}

static void do_connect(void) {
    g_net_state = NET_STARTING;
    if (!sceWlanGetSwitchState()) {
        g_net_state = NET_NO_WLAN;
        return;
    }
    g_net_state = NET_CONNECTING;
    if (!inet_up()) { g_net_state = NET_ERROR; return; }
    g_net_peer_ip = 0; peer_seen = 0;
    sock = net_sock_open(MP_PORT);
    logf("net: socket partida %d", sock);
    g_net_state = sock >= 0 ? NET_READY : NET_ERROR;
}

static void do_disconnect(void) {
    g_net_state = NET_OFF;
    g_net_peers = 0;
    net_sock_close(sock); sock = -1;
    g_net_peer_ip = 0;
    logf("net: desconectado");
}

static int net_thread(SceSize args, void *argp) {
    int tick = 0;
    sceKernelDelayThread(3000 * 1000);
    hooks_install_stubs();
    for (;;) {
        mp_watchdog();
        log_flush();
        fp_tick();
        if (want_on && (g_net_state == NET_OFF || ((g_net_state == NET_NO_WLAN || g_net_state == NET_ERROR) && (tick % 30) == 0)))
            do_connect();
        if (!want_on && g_net_state != NET_OFF) do_disconnect();
        if (g_net_state == NET_READY)
            g_net_peers = g_net_peer_ip && sceKernelGetSystemTimeLow() - peer_seen < 3000000;
        tick++;
        sceKernelDelayThread(100 * 1000);
    }
    return 0;
}

int net_start(void) {
    SceUID th = sceKernelCreateThread("rbmulti_net", net_thread, 0x18, 0x4000, 0, 0);
    if (th < 0) return th;
    return sceKernelStartThread(th, 0, 0);
}
