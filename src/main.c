/* Platform PSP: GU, tombol, berkas, utas, jaringan, suara. Menggambar hanya saat ada perubahan supaya hemat baterai. */
#include "data.h"
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <psppower.h>
#include <psprtc.h>
#include <pspaudio.h>
#include <psphprm.h>
#include <psputility.h>
#include <psputility_modules.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <pspnet_resolver.h>
#include <pspwlan.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
PSP_MODULE_INFO("MusicGO", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(10240);
PSP_MAIN_THREAD_STACK_SIZE_KB(128);

static unsigned __attribute__((aligned(64))) list[1 << 15];
static u32 __attribute__((aligned(16))) clut[16];
static volatile int quit; static char dir[256], diri[256];
typedef struct { u16 u, v; u32 c; s16 x, y, z, _; } VT;
#define MAXKW 512
static VT q[MAXKW * 2]; static int nkw; static const u8 *cur, *bound;      /* cur = tekstur antrian, 0 = polos */
static volatile int texkotor; static int texon = -1, t8888;                                            /* t8888: keadaan tekstur sedang mode gambar warna */

static void flush_(void) {
    if (!nkw) return;
    if (cur) {
        if (texon != 1) { sceGuEnable(GU_TEXTURE_2D); texon = 1; }
        VT *m = sceGuGetMemory(nkw * 2 * sizeof(VT)); memcpy(m, q, nkw * 2 * sizeof(VT));
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, nkw * 2, 0, m);
    } else {
        if (texon != 0) { sceGuDisable(GU_TEXTURE_2D); texon = 0; }
        VT *m = sceGuGetMemory(nkw * 2 * sizeof(VT)); memcpy(m, q, nkw * 2 * sizeof(VT));
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, nkw * 2, 0, m);
    }
    nkw = 0;
}
static void mode_t4(void) { if (!t8888) return; t8888 = 0; sceGuTexMode(GU_PSM_T4, 0, 0, GU_TRUE); sceGuTexFilter(GU_NEAREST, GU_NEAREST); bound = 0; }
void px_img(const u32 *p, int z, int x, int y, int w, int h) {
    flush_(); cur = 0; if (texon != 1) { sceGuEnable(GU_TEXTURE_2D); texon = 1; } if (!t8888) { t8888 = 1; sceGuTexMode(GU_PSM_8888, 0, 0, GU_FALSE); sceGuTexFilter(GU_LINEAR, GU_LINEAR); }
    sceGuTexImage(0, z, z, z, p); VT *m = sceGuGetMemory(2 * sizeof(VT)); m[0] = (VT){0, 0, 0xffffffff, x, y, 0, 0}; m[1] = (VT){z, z, 0xffffffff, x + w, y + h, 0, 0}; sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, m); mode_t4();
}
void px_video(const u16 *p, int tw, int th, int uw, int uh, int x, int y, int w, int h) {
    flush_(); cur = 0; if (texon != 1) { sceGuEnable(GU_TEXTURE_2D); texon = 1; } t8888 = 1; sceGuTexMode(GU_PSM_5650, 0, 0, GU_FALSE); sceGuTexFilter(GU_LINEAR, GU_LINEAR); sceGuTexImage(0, tw, th, tw, p); sceGuTexFlush();
    for (int i = 0; i < w; i += 64) { int n = w - i < 64 ? w - i : 64; VT *m = sceGuGetMemory(2 * sizeof(VT)); m[0] = (VT){i * uw / w, 0, 0xffffffff, x + i, y, 0, 0}; m[1] = (VT){(i + n) * uw / w, uh, 0xffffffff, x + i + n, y + h, 0, 0}; sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, m); } mode_t4();
}
void plat_tekstur_ubah(const void *p, int n) { sceKernelDcacheWritebackRange(p, n); texkotor = 1; }
void plat_dorong(const void *p, int n) { sceKernelDcacheWritebackRange(p, n); }
static void use(const Tex *t) {
    const u8 *p = t ? t->px : 0; if (nkw && (cur != p || nkw >= MAXKW)) flush_(); cur = p;
    if (t && texkotor) { flush_(); cur = p; texkotor = 0; sceGuTexFlush(); }
    if (t && bound != p) { sceGuTexImage(0, t->w, t->h, t->w, p); bound = p; }
}
static inline void quad(int u, int v, int w, int h, int x, int y, u32 c0, u32 c1) { VT *a = &q[nkw++ * 2]; a[0] = (VT){u, v, c0, x, y, 0, 0}; a[1] = (VT){u + w, v + h, c1, x + w, y + h, 0, 0}; }
void px_rect(int x, int y, int w, int h, u32 c) { if (w <= 0 || h <= 0) return; use(0); quad(0, 0, 0, 0, x, y, c, c); q[nkw * 2 - 1].x = x + w; q[nkw * 2 - 1].y = y + h; }
void px_spr(const Tex *t, int u, int v, int w, int h, int x, int y, u32 c) { if (x >= SW || y >= SH || x + w <= 0 || y + h <= 0) return; use(t); quad(u, v, w, h, x, y, c, c); }
void px_grad(int x, int y, int w, int h, u32 t, u32 b) {
    flush_(); cur = 0; if (texon != 0) { sceGuDisable(GU_TEXTURE_2D); texon = 0; }
    VT *m = sceGuGetMemory(4 * sizeof(VT)); m[0] = (VT){0, 0, t, x, y, 0, 0}; m[1] = (VT){0, 0, t, x + w, y, 0, 0}; m[2] = (VT){0, 0, b, x, y + h, 0, 0}; m[3] = (VT){0, 0, b, x + w, y + h, 0, 0};
    sceGuShadeModel(GU_SMOOTH); sceGuDrawArray(GU_TRIANGLE_STRIP, GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 4, 0, m); sceGuShadeModel(GU_FLAT);
}
void px_clip(int x, int y, int w, int h) {
    flush_(); if (!w) { sceGuScissor(0, 0, SW, SH); return; }
    int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > SW) x1 = SW; if (y1 > SH) y1 = SH; if (x1 <= x) x1 = x + 1; if (y1 <= y) y1 = y + 1;
    sceGuScissor(x, y, x1 - x, y1 - y);
}
/* ================= berkas: selalu relatif terhadap folder EBOOT ================= */
static void J(char *o, const char *n, const char *x) { snprintf(o, 400, "%s%s%s", n[0] && n[1] && n[2] && n[3] == ':' ? "" : dir, n, x); }   /* "ms0:/…" dipakai apa adanya */
static int ada(const char *a) { SceIoStat s; return sceIoGetstat(a, &s) >= 0; }
int plat_read(const char *n, void *p, int m) {
    char a[400]; J(a, n, ""); if (!ada(a)) { J(a, n, ".tmp"); if (!ada(a)) return -1; }      /* mati listrik di tengah penyimpanan */
    SceUID f = sceIoOpen(a, PSP_O_RDONLY, 0); if (f < 0) return -1; int r = 0, k; while (r < m && (k = sceIoRead(f, (char *)p + r, m - r)) > 0) r += k; int u = sceIoLseek32(f, 0, PSP_SEEK_END); sceIoClose(f); return u;
}
int plat_write(const char *n, const void *p, int z) {
    char a[400], t[400]; J(a, n, ""); J(t, n, ".tmp"); scePowerLock(0); SceUID f = sceIoOpen(t, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777); int ok = 0;
    if (f >= 0) { ok = sceIoWrite(f, p, z) == z; if (sceIoClose(f) < 0) ok = 0; } if (ok) { if (ada(a)) sceIoRemove(a); ok = sceIoRename(t, a) >= 0; } else sceIoRemove(t); scePowerUnlock(0); return ok;
}
int plat_del(const char *n) { char a[400]; J(a, n, ""); return sceIoRemove(a) >= 0; }
int plat_nama(const char *x, const char *y) { char a[400], b[400]; J(a, x, ""); J(b, y, ""); if (ada(b)) sceIoRemove(b); return sceIoRename(a, b) >= 0; }
void plat_mkdir(const char *n) { char a[400]; J(a, n, ""); sceIoMkdir(a, 0777); }
int plat_list(const char *d, void (*cb)(const char *)) { char a[400]; J(a, d, ""); SceUID q = sceIoDopen(a); if (q < 0) return -1; static SceIoDirent e; memset(&e, 0, sizeof e); while (sceIoDread(q, &e) > 0) { if (!FIO_S_ISDIR(e.d_stat.st_mode)) cb(e.d_name); memset(&e, 0, sizeof e); } sceIoDclose(q); return 0; }
int fl_buka(const char *n, int t) { char a[400]; J(a, n, ""); return sceIoOpen(a, t ? PSP_O_RDWR | PSP_O_CREAT : PSP_O_RDONLY, 0777); }
int fl_baca(int f, int p, void *b, int n) { if (sceIoLseek32(f, p, PSP_SEEK_SET) != p) return -1; return sceIoRead(f, b, n); }
int fl_tulis(int f, int p, const void *b, int n) { if (sceIoLseek32(f, p, PSP_SEEK_SET) != p) return -1; return sceIoWrite(f, b, n); }
int fl_ukuran(int f) { return sceIoLseek32(f, 0, PSP_SEEK_END); } void fl_tutup(int f) { sceIoClose(f); }
static int sisa_(const char *d) { u32 b[5] = {0}, *p = b; if (sceIoDevctl(d, 0x02425818, &p, sizeof p, 0, 0) < 0 || !b[3] || !b[4]) return -1; return (int)((unsigned long long)b[1] * b[3] * b[4] >> 20); }
int plat_sisa_mb(void) { char d[8]; snprintf(d, 8, "%.4s", dir); return d[3] == ':' ? sisa_(d) : -1; }
#ifdef UJI
#define KARTU2 "ms0:/KARTU/"
#else
#define KARTU2 "ef0:/MusicGO/"
#endif
static const char *kt_; int plat_kartu_jenis(void) { static int j = -1; if (j < 0) { j = !strncmp(dir, "ef0:", 4) ? 1 : 0; kt_ = "ms0:/MusicGO/"; if (!j) { char d[8]; snprintf(d, 8, "%.4s", KARTU2); if (sisa_(d) >= 0) { j = 2; kt_ = KARTU2; } } } return j; }
int plat_kartu_sisa(void) { char d[8]; if (!plat_kartu_jenis()) return -1; snprintf(d, 8, "%.4s", kt_); return sisa_(d); }
const char *plat_kartu(void) { static u32 t; static int ada_; if (!plat_kartu_jenis()) return 0; u32 n = plat_ms(); if (!t || n - t > 1500) { t = n | 1; int a = plat_kartu_sisa() >= 0; if (a && !ada_) { char d[40]; snprintf(d, 40, "%s", kt_); d[strlen(d) - 1] = 0; sceIoMkdir(d, 0777); } ada_ = a; } return ada_ ? kt_ : 0; }
int plat_huruf(int pos, void *p, int n) {                                 /* PBP: letak PSAR ada di byte 0x24 */
    static SceUID f = -2; static u32 dasar; if (f == -2) { u32 h[10]; f = sceIoOpen(diri, PSP_O_RDONLY, 0); if (f >= 0 && sceIoRead(f, h, 40) == 40 && h[0] == 0x50425000) dasar = h[9]; }
    if (f < 0 || !dasar) return -1; if (sceIoLseek32(f, dasar + pos, PSP_SEEK_SET) < 0) return -1; int r = sceIoRead(f, p, n);
    if (r < 0) { sceIoClose(f); f = sceIoOpen(diri, PSP_O_RDONLY, 0); if (f >= 0 && sceIoLseek32(f, dasar + pos, PSP_SEEK_SET) >= 0) r = sceIoRead(f, p, n); }      /* pegangan bisa hilang setelah PSP tidur */
    return r;
}
/* ================= waktu & utas ================= */
void plat_now(Waktu *w) { ScePspDateTime t; sceRtcGetCurrentClockLocalTime(&t); *w = (Waktu){t.year, t.month, t.day, t.hour, t.minute, t.second}; }
int plat_zona(void) { u64 u, l; if (sceRtcGetCurrentTick(&u) < 0 || sceRtcConvertUtcToLocalTime(&u, &l) < 0) return 420; long long d = (long long)(l - u) / 60000000; return d > -900 && d < 900 ? (int)d : 420; }   /* langsung dari RTC */
u32 plat_ms(void) { return (u32)(sceKernelGetSystemTimeWide() / 1000); } u32 plat_us(void) { return sceKernelGetSystemTimeLow(); }
#ifdef UJI
u32 uji_us(void) { return sceKernelGetSystemTimeLow(); }
#endif
void plat_tidur(int ms) { sceKernelDelayThread(ms * 1000); }
void plat_acak(u8 *p, int n) {                                            /* PSP tak punya sumber acak untuk program biasa: campur jam, jitter, dan MT */
    static SceKernelUtilsMt19937Context m; static int siap; static u32 h = 2166136261u; if (!siap) { u64 t; sceRtcGetCurrentTick(&t); sceKernelUtilsMt19937Init(&m, (u32)t ^ (u32)(t >> 32) ^ sceKernelGetSystemTimeLow()); siap = 1; }
    for (int i = 0; i < n; i++) { for (int k = 0; k < 4; k++) { h = (h ^ sceKernelGetSystemTimeLow()) * 16777619u; if ((i & 7) == 0) sceKernelDelayThread(1 + (h & 31)); } p[i] = (h >> 13) ^ sceKernelUtilsMt19937UInt(&m) >> 7; }
}
static int jalan(SceSize a, void *p) { (void)a; (*(void (**)(void))p)(); return 0; }
void plat_utas(const char *n, void (*f)(void), int prio, int kb) { static const int P[] = {0x12, 0x18, 0x30, 0x34, 0x32, 0x33}; SceUID t = sceKernelCreateThread(n, jalan, P[prio], kb * 1024, PSP_THREAD_ATTR_USER, 0); if (t >= 0) sceKernelStartThread(t, sizeof f, &f); }
static SceUID ku[KU_N]; void kunci(int k) { sceKernelWaitSema(ku[k], 1, 0); } void lepas(int k) { sceKernelSignalSema(ku[k], 1); }
void plat_tenaga(int t) { if (t) scePowerSetClockFrequency(333, 333, 166); else scePowerSetClockFrequency(222, 222, 111); }
void plat_bangun(void) { scePowerTick(PSP_POWER_TICK_SUSPEND); }
/* ================= jaringan ================= */
static int net_siap, modul; static volatile int perlu_ulang, tidur_, so_n; static volatile u32 so_gen; static u32 so_g[256]; volatile int plat_habis_tidur;   /* so_g: angkatan tiap soket; angkatan lama = mati */
void plat_wifi_rusak(void) { perlu_ulang = 1; so_gen++; }
int plat_profil(int *id, char nm[][40], int m) { int n = 0; static netData v; for (int i = 1; i <= 10 && n < m; i++) if (sceUtilityCheckNetParam(i) == 0) { memset(&v, 0, sizeof v); sceUtilityGetNetParam(i, PSP_NETPARAM_NAME, &v); id[n] = i; salin(nm[n], 40, v.asString); n++; } return n; }
static int nyalakan(void) { if (net_siap) return 1; if (!modul) { if (sceUtilityLoadModule(PSP_MODULE_NET_COMMON) < 0 || sceUtilityLoadModule(PSP_MODULE_NET_INET) < 0) return 0; modul = 1; } if (sceNetInit(128 * 1024, 42, 4096, 42, 4096) < 0 || sceNetInetInit() < 0 || sceNetApctlInit(0x8000, 48) < 0) return 0; sceNetResolverInit(); return net_siap = 1; }
int plat_wifi_siap(void) { int s = 0; return net_siap && !perlu_ulang && sceNetApctlGetState(&s) >= 0 && s == PSP_NET_APCTL_STATE_GOT_IP; }
void plat_wifi_putus(void) { so_gen++; if (net_siap) sceNetApctlDisconnect(); }
/* catatan singkat untuk melacak masalah WiFi, terutama setelah PSP tidur */
static char jg[1800]; static int jn = -1; static void catat(const char *f, int a, int b) { static char lm[1800]; int z = jn < 0 ? plat_read("data/jaringan.txt", lm, sizeof lm) : 0; kunci(KU_TLS); if (jn < 0) { jn = 0; if (z > (int)sizeof lm) z = sizeof lm; int d = z > 700 ? z - 700 : 0; if (z > 0) { memcpy(jg, lm + d, z - d); jn = z - d; } jn += snprintf(jg + jn, 40, "--- dibuka (%s)\r\n", VERSI); } if (jn > 1650) { memmove(jg, jg + 800, jn - 800); jn -= 800; } jn += snprintf(jg + jn, 60, "%u dtk: ", (unsigned)(plat_ms() / 1000)); jn += snprintf(jg + jn, 80, f, a, b); jn += snprintf(jg + jn, 4, "\r\n"); lepas(KU_TLS); plat_write("data/jaringan.txt", jg, jn); }
#ifdef UJI
static int uji_gagal;
#endif
int plat_wifi(int id, volatile int *batal, char *g, int n) {              /* minta sambungan berulang: setelah PSP bangun, permintaan pertama sering diabaikan */
    int st = 0, r = 0, lalu = -1, diam = 0, minta = 0; plat_tenaga(1); if (!nyalakan()) { catat("modul jaringan gagal", 0, 0); salin(g, n, T_("The PSP network modules failed to load")); return 0; } if (plat_wifi_siap()) return 1;
#ifdef UJI
    if (uji_gagal) { plat_tidur(3000); salin(g, n, "uji gagal"); catat("uji gagal", 0, 0); return 0; }
#endif
    if (!sceWlanGetSwitchState()) { catat("sakelar WLAN mati", 0, 0); salin(g, n, T_("The PSP's WLAN switch is off")); return 0; }
    if (perlu_ulang || (sceNetApctlGetState(&st) >= 0 && st)) { r = sceNetApctlDisconnect(); catat("putuskan sisa lama: keadaan %d hasil %08X", st, r); for (int i = 0; i < 30; i++) { plat_tidur(100); if (sceNetApctlGetState(&st) >= 0 && !st) break; } perlu_ulang = 0; }
    for (int i = 0; i < 350 && !quit && !(batal && *batal); i++) {
        r = sceNetApctlGetState(&st); if (r < 0) st = 0; if (st == PSP_NET_APCTL_STATE_GOT_IP) { catat("tersambung setelah %d permintaan, %d00 ms", minta, i); return 1; } if (st != lalu) { lalu = st; diam = 0; } else diam++;
        if (!st && (!minta || diam >= 20)) { r = sceNetApctlConnect(id); minta++; diam = 0; if (minta < 4 || r < 0) catat("minta sambung ke profil %d: %08X", id, r); } else if (st && diam >= 130) { catat("macet di keadaan %d, diulang (%d)", st, minta); sceNetApctlDisconnect(); diam = 0; plat_tidur(800); }
        plat_tidur(100); }
    catat("GAGAL tersambung, keadaan %d setelah %d permintaan", st, minta); sceNetApctlDisconnect(); salin(g, n, T_("WiFi did not connect. Check password and range.")); return 0;
}
/* pengaman terakhir: buka ulang aplikasi ini sendiri, seperti keluar lalu masuk lagi */
#include <psploadexec.h>
#include <psploadexec_kernel.h>
int sctrlKernelLoadExecVSHMs2(const char *f, struct SceKernelLoadExecVSHParam *p); int sctrlKernelLoadExecVSHEf2(const char *f, struct SceKernelLoadExecVSHParam *p); static int ada_fungsi(void *f);
static volatile int buka_ulang; void plat_buka_ulang(void) { if (!buka_ulang) buka_ulang = 4; }
static void muat_ulang(void) {
    int r = -1;
#ifndef UJI
    struct SceKernelLoadExecVSHParam v; memset(&v, 0, sizeof v); v.size = sizeof v; v.args = strlen(diri) + 1; v.argp = diri; v.key = "game"; int ef = !strncmp(diri, "ef0:", 4); void *fn = ef ? (void *)sctrlKernelLoadExecVSHEf2 : (void *)sctrlKernelLoadExecVSHMs2; if (ada_fungsi(fn)) r = ef ? sctrlKernelLoadExecVSHEf2(diri, &v) : sctrlKernelLoadExecVSHMs2(diri, &v); catat("buka ulang lewat CFW: %08X", r, 0);
#endif
    struct SceKernelLoadExecParam q; memset(&q, 0, sizeof q); q.size = sizeof q; q.args = strlen(diri) + 1; q.argp = diri; q.key = 0; r = sceKernelLoadExec(diri, &q); catat("buka ulang biasa: %08X", r, 0);
}
/* alamat server diingat 10 menit; resolver PSP lambat */
#ifndef UJI
static struct { char h[72]; u32 ip, t; } dns[14];
static int dns_ada(const char *h, void *ip) { int r = 0; kunci(KU_TLS); for (int i = 0; i < 14; i++) if (dns[i].ip && !strcmp(dns[i].h, h) && plat_ms() - dns[i].t < 600000) { memcpy(ip, &dns[i].ip, 4); r = 1; } lepas(KU_TLS); return r; }
static void dns_ingat(const char *h, u32 ip) { if (strlen(h) > 71) return; kunci(KU_TLS); int p = 0; for (int i = 0; i < 14; i++) { if (!strcmp(dns[i].h, h)) { p = i; break; } if (dns[i].t < dns[p].t) p = i; } strcpy(dns[p].h, h); dns[p].ip = ip; dns[p].t = plat_ms(); lepas(KU_TLS); }
#endif
static int coba_ip(u32 ip, int port, volatile int *batal, int ms) {
    int s = sceNetInetSocket(AF_INET, SOCK_STREAM, 0), ya = 1; if (s < 0) return -1; sceNetInetSetsockopt(s, SOL_SOCKET, 0x1009, &ya, sizeof ya); int bf = 32768; sceNetInetSetsockopt(s, SOL_SOCKET, SO_RCVBUF, &bf, sizeof bf);
    struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_len = sizeof a; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = ip; int r = sceNetInetConnect(s, (struct sockaddr *)&a, sizeof a); if (r == 0) return s;
    u32 gn = so_gen; for (u32 t0 = plat_ms(); plat_ms() - t0 < (u32)ms && gn == so_gen && !(batal && *batal);) { plat_tidur(8); r = sceNetInetConnect(s, (struct sockaddr *)&a, sizeof a); if (r == 0) return s; int e = sceNetInetGetErrno(); if (e == 127 || e == 106) return s; if (e != 119 && e != 120 && e != 11 && e != 114 && e != 115) break; }
    sceNetInetClose(s); return -1;
}
#ifndef UJI
static int dns_sendiri(const char *host, u32 *ip, int maks, volatile int *batal) {
    u32 sv[4]; int ns = 0; union SceNetApctlInfo in; for (int k = 0; k < 2; k++) if (sceNetApctlGetInfo(k ? PSP_NET_APCTL_INFO_SECDNS : PSP_NET_APCTL_INFO_PRIMDNS, &in) >= 0) { u32 v; if (sceNetInetInetAton(k ? in.secondaryDns : in.primaryDns, (void *)&v) && v) sv[ns++] = v; } sv[ns++] = 0x01010101; sv[ns++] = 0x08080808;
    int s = sceNetInetSocket(AF_INET, SOCK_DGRAM, 0), ya = 1, k = 0; if (s < 0) return 0; sceNetInetSetsockopt(s, SOL_SOCKET, 0x1009, &ya, sizeof ya); u8 *b = malloc(1500); u16 id; plat_acak((u8 *)&id, 2); int n = b ? dns_tanya(b, 1500, host, id) : 0; u8 q[300]; if (n > 0) memcpy(q, b, n);
    for (int i = 0; n > 0 && i < ns * 2 && !k && !(batal && *batal); i++) {
        struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_len = sizeof a; a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = sv[i % ns]; sceNetInetSendto(s, q, n, 0, (struct sockaddr *)&a, sizeof a);
        for (u32 t0 = plat_ms(); plat_ms() - t0 < 1800 && !k && !(batal && *batal);) { int r = sceNetInetRecv(s, b, 1500, 0); if (r > 0) { k = dns_urai(b, r, id, ip, maks); if (!k) break; } else plat_tidur(10); } }
    sceNetInetClose(s); free(b); return k;
}
#endif
static int so_buka_(const char *host, int port, volatile int *batal) {
    u32 ip = 0; int s;
#ifdef UJI
    if (strstr(host, "tidak-ada")) return -1; ip = 0x0100007f; s = coba_ip(ip, port == 443 ? 8443 : 8080, batal, 12000); return s >= 0 ? s : -2;
#else
    if (dns_ada(host, &ip) && (s = coba_ip(ip, port, batal, 8000)) >= 0) return s; u32 lama = ip; int tahu = ip != 0; ip = 0;
    if (!sceNetInetInetAton(host, (void *)&ip)) { char *b = malloc(1024); int id = -1; struct in_addr x; x.s_addr = 0; if (b) { if (sceNetResolverCreate(&id, b, 1024) >= 0) { if (sceNetResolverStartNtoA(id, host, &x, 3, 2) >= 0) ip = x.s_addr; sceNetResolverDelete(id); } free(b); } }
    if (ip && ip != lama) { tahu = 1; if ((s = coba_ip(ip, port, batal, 8000)) >= 0) { dns_ingat(host, ip); return s; } }
    u32 d[6]; int n = batal && *batal ? 0 : dns_sendiri(host, d, 6, batal); for (int i = 0; i < n; i++) { tahu = 1; if (d[i] == ip || d[i] == lama) continue; if ((s = coba_ip(d[i], port, batal, 6000)) >= 0) { dns_ingat(host, d[i]); return s; } }
    dns_ingat(host, 0); return tahu ? -2 : -1;
#endif
}
int so_buka(const char *host, int port, volatile int *batal) { if (!plat_wifi_siap()) return -2; u32 g = so_gen; kunci(KU_TLS); so_n++; lepas(KU_TLS); int s = so_buka_(host, port, batal); if (s >= 0) so_g[s & 255] = g; else { kunci(KU_TLS); so_n--; lepas(KU_TLS); } return s; }
int so_baca(int s, void *p, int n) { if (so_g[s & 255] != so_gen) return -2; int r = sceNetInetRecv(s, p, n, 0); if (r >= 0) return r; return sceNetInetGetErrno() == 11 ? -1 : -2; }
int so_kirim(int s, const void *p, int n) { if (so_g[s & 255] != so_gen) return -2; int r = sceNetInetSend(s, p, n, 0); if (r >= 0) return r; return sceNetInetGetErrno() == 11 ? -1 : -2; }
void so_tutup(int s) { sceNetInetClose(s); kunci(KU_TLS); so_n--; lepas(KU_TLS); }
/* ================= suara ================= */
#define NS 1024
static s16 __attribute__((aligned(64))) sb[2][NS * 2];
static void suara(void) {
    int rate = 0, k = 0, diam = 0; for (;;) {
        int r = putar_rate(); if (r == 11025) r = 11050; if (!P_.main) { if (++diam > 20) { if (rate && sceAudioSRCChRelease() >= 0) rate = 0; sceKernelDelayThread(30000); continue; } } else diam = 0; if (!r) { sceKernelDelayThread(20000); continue; }
        if (r != rate) { if (rate) { while (sceAudioSRCChRelease() < 0) sceKernelDelayThread(5000); rate = 0; } if (sceAudioSRCChReserve(NS, r, 2) < 0) { sceKernelDelayThread(50000); continue; } rate = r; }
        putar_ambil(sb[k], NS); sceKernelDcacheWritebackRange(sb[k], sizeof sb[k]); if (sceAudioSRCOutputBlocking(0x8000, sb[k]) < 0) { sceKernelDelayThread(5000); static int salah; if (++salah > 20) { salah = 0; sceAudioSRCChRelease(); rate = 0; } } k ^= 1;
    }
}
/* ================= tombol not (♪) ================= */
#include "notekey_prx.h"
#include <pspsdk.h>
#include <kubridge.h>
int snNote(int pakai); static int note_ok;
static int ada_fungsi(void *f) { volatile u32 *w = f; return w[0] != 0x03E00008 || ((w[1] & 0xFC00003F) == 0xC && w[1] != 0x54C); }   /* fungsi lemah ini tersambung? */
/* Modul ditulis di sebelah EBOOT lalu dimuat. note.tmp ada selama pemuatan: bila PSP mati di tengahnya, modul dilewati pada pembukaan berikutnya. */
static void note_init(void) {
    static u8 b[sizeof notekey_prx + 1]; char a[400]; if (plat_read("note.tmp", b, 1) >= 0) return;
    if (plat_read("notekey.prx", b, sizeof b) != sizeof notekey_prx || memcmp(b, notekey_prx, sizeof notekey_prx)) if (!plat_write("notekey.prx", notekey_prx, sizeof notekey_prx)) return;
    if (!plat_write("note.tmp", "1", 1)) return; J(a, "notekey.prx", ""); int m = ada_fungsi(kuKernelLoadModule) ? kuKernelLoadModule(a, 0, 0) : -1, r;
    if (m >= 0) m = sceKernelStartModule(m, 0, 0, &r, 0); else m = pspSdkLoadStartModule(a, PSP_MEMORY_PARTITION_KERNEL);
    if (m >= 0 && ada_fungsi(snNote)) note_ok = snNote(0) >= 0; plat_del("note.tmp");
}
static int exit_cb(int a, int b, void *c) { quit = 1; return 0; }
static int daya_cb(int a, int info, void *c) { if (info & (PSP_POWER_CB_SUSPENDING | PSP_POWER_CB_STANDBY)) { perlu_ulang = net_siap; so_gen++; } if (info & PSP_POWER_CB_RESUME_COMPLETE) { tidur_ = 1; plat_habis_tidur = 1; } return 0; }
static int cbth(SceSize a, void *b) { scePowerRegisterCallback(0, sceKernelCreateCallback("daya", daya_cb, 0)); sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, 0)); sceKernelSleepThreadCB(); return 0; }

static void *fbp[2]; static int back = 1;
int plat_foto(void) {                                                     /* BMP 24 bit di folder foto PSP */
    char d[8], a[80]; snprintf(d, 8, "%.4s", dir); if (d[3] != ':') return 0; snprintf(a, 80, "%s/PICTURE", d); sceIoMkdir(a, 0777); snprintf(a, 80, "%s/PICTURE/MusicGO", d); sceIoMkdir(a, 0777);
    ScePspDateTime t; sceRtcGetCurrentClockLocalTime(&t); snprintf(a, 80, "%s/PICTURE/MusicGO/%02d%02d_%02d%02d%02d.bmp", d, t.month, t.day, t.hour, t.minute, t.second);
    enum { UK = 54 + SW * SH * 3 }; u8 *b = malloc(UK); if (!b) return 0; memset(b, 0, 54); static const u32 H[] = {UK, 0, 54, 40, SW, SH, 1 | 24 << 16, 0, SW * SH * 3}; b[0] = 'B'; b[1] = 'M'; memcpy(b + 2, H, sizeof H);
    const u32 *v = (const u32 *)(0x44000000 + (u32)fbp[back ^ 1]); u8 *p = b + 54; for (int y = SH - 1; y >= 0; y--) for (int x = 0; x < SW; x++) { u32 c = v[y * 512 + x]; *p++ = c >> 16; *p++ = c >> 8; *p++ = c; }
    SceUID f = sceIoOpen(a, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777); int ok = 0; if (f >= 0) { ok = sceIoWrite(f, b, UK) == UK; sceIoClose(f); } free(b); return ok;
}
static void begin(void) {
    sceGuStart(GU_DIRECT, list); sceGuDrawBufferList(GU_PSM_8888, fbp[back], 512); texon = -1; t8888 = 0; cur = bound = 0; nkw = 0;
    sceGuScissor(0, 0, SW, SH);
    sceGuTexMode(GU_PSM_T4, 0, 0, GU_TRUE); sceGuClutMode(GU_PSM_8888, 0, 0xff, 0); sceGuClutLoad(2, clut); sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA); sceGuTexFilter(GU_NEAREST, GU_NEAREST); sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuEnable(GU_BLEND); sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0); sceGuShadeModel(GU_FLAT);
}
static void end(void) {
    flush_(); sceGuFinish(); sceGuSync(0, 0);
    sceDisplaySetFrameBuf((void *)(0x44000000 + (u32)fbp[back]), 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart(); back ^= 1;                               /* tunggu sampai benar-benar berganti; kalau tidak, bingkai berikutnya digambar ke layar yang masih tampil */
}
#ifdef UJI
static u32 tgb; static char ul_[8000]; static int ulq; extern volatile u32 uji_dek;
#endif
#ifdef UJI
static int uji_lanjut;
#endif
int main(int argc, char **argv) {
    int t = sceKernelCreateThread("cb", cbth, 0x11, 0x1000, 0, 0); if (t >= 0) sceKernelStartThread(t, 0, 0);
    if (argc && argv[0]) { snprintf(dir, sizeof dir, "%s", argv[0]); strcpy(diri, dir); char *s = strrchr(dir, '/'); if (s) s[1] = 0; else dir[0] = 0; }
    for (int i = 0; i < KU_N; i++) ku[i] = sceKernelCreateSema("k", 0, 1, 1, 0);
    fbp[0] = (void *)0; fbp[1] = (void *)(512 * 272 * 4);
    { u32 *v = (u32 *)0x44000000; for (int i = 0; i < 512 * 272; i++) v[i] = HEX(0xF3EFFF); sceDisplaySetMode(0, SW, SH); sceDisplaySetFrameBuf(v, 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME); }
    sceKernelDcacheWritebackAll();
    for (int i = 0; i < 16; i++) clut[i] = 0xffffffu | ((u32)(i * 17) << 24);
    sceKernelDcacheWritebackAll();
    sceGuInit(); sceGuStart(GU_DIRECT, list); sceGuDrawBuffer(GU_PSM_8888, fbp[1], 512); sceGuDispBuffer(SW, SH, fbp[0], 512); sceGuOffset(2048 - SW / 2, 2048 - SH / 2); sceGuViewport(2048, 2048, SW, SH);
    sceGuEnable(GU_SCISSOR_TEST); sceGuDisable(GU_DEPTH_TEST); sceGuDisable(GU_CULL_FACE); sceGuDisable(GU_DITHER); sceGuFinish(); sceGuSync(0, 0); sceGuDisplay(GU_TRUE);
    
#ifdef UJI
    { char c; uji_lanjut = plat_read("data/lanjut.dat", &c, 1) >= 0; }
#endif
    plat_tenaga(1); app_init(); plat_utas("suara", suara, 0, 16); sceKernelDcacheWritebackAll();
    sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    note_init();
    static const u32 M[12] = {PSP_CTRL_UP, PSP_CTRL_DOWN, PSP_CTRL_LEFT, PSP_CTRL_RIGHT, PSP_CTRL_CROSS, PSP_CTRL_CIRCLE, PSP_CTRL_SQUARE, PSP_CTRL_TRIANGLE, PSP_CTRL_LTRIGGER, PSP_CTRL_RTRIGGER, PSP_CTRL_START, PSP_CTRL_SELECT};
    while (!quit) {
        if (tidur_) { tidur_ = 0; plat_tenaga(1); berubah = 1; catat("PSP bangun dari tidur", 0, 0); }
        if (buka_ulang && !--buka_ulang) { app_flush(); muat_ulang(); plat_del("data/lanjut.dat"); } SceCtrlData c; sceCtrlPeekBufferPositive(&c, 1);
#ifdef UJI
        c.Buttons = 0; c.Lx = c.Ly = 128;
#endif
        u32 k = 0; for (int i = 0; i < 12; i++) if (c.Buttons & M[i]) k |= 1u << i;
        if (note_ok && snNote(1) > 0) k |= R_MAIN;
        { static int hp = 0; static u32 h; if (++hp >= 3) { hp = 0; h = 0; sceHprmPeekCurrentKey(&h); } if (h & PSP_HPRM_PLAYPAUSE) k |= R_MAIN; if (h & PSP_HPRM_FORWARD) k |= R_MAJU; if (h & PSP_HPRM_BACK) k |= R_MUNDUR; }
        int ax = c.Lx - 128, ay = c.Ly - 128; if (abs(ax) > abs(ay)) ay = 0; else ax = 0;
        if (ax < -80) k |= A_LEFT; if (ax > 80) k |= A_RIGHT; if (ay < -80) k |= A_UP; if (ay > 80) k |= A_DOWN;
#ifdef UJI   /* tombol dari naskah.txt: huruf = tombol, angka = ulangi, '.' = tunggu 30 bingkai, '@' = simpan layar, '!' = berhenti */
        { static char nk[2000]; static int p = -1, t, n, ns; static const char K[] = "udlrxostLRPE^v<>"; if (p < 0) { p = 0; int z = plat_read(uji_lanjut ? "naskah2.txt" : "naskah.txt", nk, 1999); if (z < 0) z = 0; nk[z] = 0; }
          k = 0; if (t > 0) t--; else if (!nk[p] || nk[p] == '!') { if (nk[p]) { p = 1999; nk[1999] = 0; app_flush(); plat_write("hasil.txt", ul_, ulq); sceKernelDelayThread(300000); sceKernelExitGame(); } } else if (nk[p] == '.') { t = 30; p++; } else if (nk[p] == 'Z') { p++; daya_cb(0, PSP_POWER_CB_SUSPENDING, 0); if (net_siap) sceNetApctlDisconnect(); daya_cb(0, PSP_POWER_CB_RESUME_COMPLETE, 0); } else if (nk[p] == 'W') { p++; uji_gagal = 1; }
          else if (nk[p] == '@') { p++; char o[40]; snprintf(o, 40, "layar%02d.raw", ns++); void *v; int bw, pf; sceDisplayGetFrameBuf(&v, &bw, &pf, 0); plat_write(o, (void *)((u32)v | 0x44000000), 512 * 272 * 4);
            ulq += snprintf(ul_ + ulq, sizeof ul_ - ulq, "%d: t %u hal1 %d/%d h4 %d/%d bebas %dK terbesar %dK, gambar %u us, main %d tunggu %d galat %d rate %d dur %d pos %d unduh %d/%d nkw %d qi %d lirik %d/%d hal %d/%d '%s' kabar '%s' tahap '%s' dek %u us, vid st %d %dx%d jadi %d buang %d tampil %d loncat %d dek %d us warna %d us\n", ns - 1, (unsigned)plat_ms(), HL[1].st, HL[1].n, HL[4].st, HL[4].n, (int)sceKernelTotalFreeMemSize() / 1024, (int)sceKernelMaxFreeMemSize() / 1024, (unsigned)tgb, P_.main, P_.tunggu, P_.galat, P_.rate, P_.dur, putar_pos(), un_dapat, un_total, nq, qi, lr_st, nlr, HL[0].st, HL[0].n, HL[0].gal, kabar, tahap, (unsigned)uji_dek, V_.st, V_.w, V_.h, V_.jadi, V_.buang, V_.tampil, V_.loncat, (int)(V_.us_dek / (V_.jadi + 1)), (int)(V_.us_warna / (V_.jadi + 1))); }
          else if (nk[p] >= '0' && nk[p] <= '9') { n = 0; while (nk[p] >= '0' && nk[p] <= '9') n = n * 10 + nk[p++] - '0'; } else { const char *q = strchr(K, nk[p]); if (q) { k = 1u << (q - K); t = 2; if (n > 1) n--; else p++, n = 0; } else p++; } }
        u32 t0 = sceKernelGetSystemTimeLow(); if (app_update(k)) { begin(); app_draw(); flush_(); tgb = sceKernelGetSystemTimeLow() - t0; end(); } else sceDisplayWaitVblankStart(); continue;
#endif
        if (app_update(k)) { begin(); app_draw(); end(); } else sceDisplayWaitVblankStart();
    }
    app_flush(); sceGuTerm(); sceKernelExitGame(); return 0;
}
