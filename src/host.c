/* Simulator di komputer: host folder outdir < skrip tombol. Server: 127.0.0.1:8443 (https) dan :8080 (http). */
#include "plat.h"
#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
static u32 fb[SW * SH]; static int c0, c1 = SH, l0, l1 = SW; static const char *D; static volatile int wifi_nyala, wifi_rusak; static FILE *wav; static int senyap, bunyi; static int cepat = 1;
static void put(int x, int y, u32 c, int a) { if (x < l0 || x >= l1 || y < c0 || y >= c1) return; u32 *d = &fb[y * SW + x], o = 0; for (int s = 0; s < 24; s += 8) { int q = (*d >> s) & 255, p = (c >> s) & 255; o |= (u32)((q * (255 - a) + p * a + 127) / 255) << s; } *d = o; }
void px_clip(int x, int y, int w, int h) { if (!w) { l0 = c0 = 0; l1 = SW; c1 = SH; return; } l0 = x < 0 ? 0 : x; c0 = y < 0 ? 0 : y; l1 = x + w > SW ? SW : x + w; c1 = y + h > SH ? SH : y + h; }
void px_rect(int x, int y, int w, int h, u32 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) put(i, j, c, c >> 24); }
void px_grad(int x, int y, int w, int h, u32 t, u32 b) { for (int j = 0; j < h; j++) { u32 c = 0; for (int s = 0; s < 32; s += 8) c |= (u32)(((t >> s & 255) * (h - j) + (b >> s & 255) * j) / h) << s; px_rect(x, y + j, w, 1, c); } }
void px_spr(const Tex *t, int u, int v, int w, int h, int x, int y, u32 c) {
    if (!t->px || u + w > t->w || v + h > t->h) { printf("SPRITE SALAH %d %d %d %d\n", u, v, w, h); abort(); }
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int X = (u + i) >> 1, Y = v + j, bw = t->w >> 1; int off = (Y / 8) * bw * 8 + (X / 16) * 128 + (Y % 8) * 16 + X % 16; int a = t->px[off] >> (((u + i) & 1) * 4) & 15; if (a) put(x + i, y + j, c, a * 17 * (int)(c >> 24) / 255); }
}
void px_img(const u32 *p, int z, int x, int y, int w, int h) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { float u = (i + .5f) * z / w - .5f, v = (j + .5f) * z / h - .5f; if (u < 0) u = 0; if (v < 0) v = 0; int a = u, b = v; float fu = u - a, fv = v - b; int a1 = a + 1 < z ? a + 1 : a, b1 = b + 1 < z ? b + 1 : b; u32 q[4] = {p[b * z + a], p[b * z + a1], p[b1 * z + a], p[b1 * z + a1]}; u32 o = 0; for (int s = 0; s < 32; s += 8) { float t = ((q[0] >> s & 255) * (1 - fu) + (q[1] >> s & 255) * fu) * (1 - fv) + ((q[2] >> s & 255) * (1 - fu) + (q[3] >> s & 255) * fu) * fv; o |= (u32)t << s; } put(x + i, y + j, o, o >> 24); }
}
void px_video(const u16 *p, int tw, int th, int uw, int uh, int x, int y, int w, int h) { (void)th; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { u16 c = p[(j * uh / h) * tw + i * uw / w]; put(x + i, y + j, 0xff000000 | (c >> 11) << 19 | (c >> 5 & 63) << 10 | (c & 31) << 3, 255); } }
void plat_tekstur_ubah(const void *p, int n) { (void)p; (void)n; } int plat_huruf(int o, void *p, int n) { static int f = -1; if (f < 0) f = open("media/huruf.bin", O_RDONLY); return pread(f, p, n, o); }
void plat_dorong(const void *p, int n) { (void)p; (void)n; }
void plat_now(Waktu *w) { static int g = -1; if (g < 0) g = getenv("GESER") ? 1 : 0; time_t t = time(0) + 7 * 3600 + (g ? atol(getenv("GESER")) * 86400 : 0); struct tm m; gmtime_r(&t, &m); *w = (Waktu){m.tm_year + 1900, m.tm_mon + 1, m.tm_mday, m.tm_hour, m.tm_min, m.tm_sec}; } int plat_zona(void) { return 420; }
u32 plat_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000 + t.tv_nsec / 1000000; } void plat_tidur(int m) { usleep(m * 1000); } void plat_acak(u8 *p, int n) { int f = open("/dev/urandom", 0); if (read(f, p, n) != n) abort(); close(f); }
static char *J(const char *n) { static __thread char b[4][400]; static __thread int k; k = (k + 1) & 3; if (!strncmp(n, "ms0:/", 5)) snprintf(b[k], 400, "%s/KARTU/%s", D, n + 5); else snprintf(b[k], 400, "%s/%s", D, n); return b[k]; }
int plat_read(const char *n, void *p, int m) { FILE *f = fopen(J(n), "rb"); if (!f) return -1; int r = fread(p, 1, m, f); (void)r; fseek(f, 0, 2); r = ftell(f); fclose(f); return r; }
int plat_write(const char *n, const void *p, int k) { char t[420]; snprintf(t, 420, "%s.tmp", J(n)); FILE *f = fopen(t, "wb"); if (!f) return 0; fwrite(p, 1, k, f); fclose(f); return !rename(t, J(n)); }
int plat_del(const char *n) { return !unlink(J(n)); } int plat_nama(const char *a, const char *b) { return !rename(J(a), J(b)); } void plat_mkdir(const char *n) { mkdir(J(n), 0777); }
static int ktk = 1, kts = 999; int plat_kartu_jenis(void) { return 1; } int plat_kartu_sisa(void) { return ktk ? kts : -1; } const char *plat_kartu(void) { if (ktk) { mkdir(J("KARTU"), 0777); mkdir(J("KARTU/MusicGO"), 0777); } return ktk ? "ms0:/MusicGO/" : 0; }   /* CABUT dan PASANG di skrip mengganti nama foldernya */
int plat_list(const char *d, void (*cb)(const char *)) { DIR *q = opendir(J(d)); if (!q) return -1; struct dirent *e; while ((e = readdir(q))) if (e->d_name[0] != '.') cb(e->d_name); closedir(q); return 0; }
extern volatile int fl_ada[]; int fl_buka(const char *n, int t) { int f = open(J(n), t ? O_RDWR | O_CREAT : O_RDONLY, 0666); if (f >= 0) fl_ada[f & 4095] = 1; return f; } static char mati[4096]; volatile int fl_ada[4096];   /* berkas yang pegangannya hilang karena PSP tidur */
int fl_baca(int f, int p, void *b, int n) { if (mati[f & 4095]) return -1; return pread(f, b, n, p); } int fl_tulis(int f, int p, const void *b, int n) { if (mati[f & 4095]) return -1; return pwrite(f, b, n, p); } int fl_ukuran(int f) { if (mati[f & 4095]) return -1; return lseek(f, 0, 2); } void fl_tutup(int f) { if (f < 0) return; mati[f & 4095] = 0; fl_ada[f & 4095] = 0; close(f); } int plat_sisa_mb(void) { return 500; }
u32 plat_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000 + t.tv_nsec / 1000; }
u32 uji_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000 + t.tv_nsec / 1000; }
static void *jl(void *f) { ((void (*)(void))f)(); return 0; } void plat_utas(const char *n, void (*f)(void), int p, int t) { (void)n; (void)p; (void)t; pthread_t h; pthread_create(&h, 0, jl, f); }
static pthread_mutex_t mt[KU_N]; void kunci(int k) { pthread_mutex_lock(&mt[k]); } void lepas(int k) { pthread_mutex_unlock(&mt[k]); }
int plat_profil(int *id, char nm[][40], int m) { (void)m; id[0] = 1; strcpy(nm[0], "Rumah 2.4G"); id[1] = 3; strcpy(nm[1], "Hotspot HP"); return 2; }
int plat_wifi(int id, volatile int *b, char *g, int n) { (void)id; for (int i = 0; i < 12 && !(b && *b); i++) plat_tidur(50); if (wifi_rusak) { snprintf(g, n, "WiFi tidak tersambung. Cek sandi dan jaraknya."); return 0; } wifi_nyala = 1; return 1; } void plat_wifi_putus(void) { wifi_nyala = 0; } volatile int plat_habis_tidur; void plat_buka_ulang(void) { printf("BUKA ULANG\n"); } void plat_wifi_rusak(void) { wifi_nyala = 0; } int plat_wifi_siap(void) { return wifi_nyala; }
int so_buka(const char *h, int p, volatile int *b) { (void)b; if (strstr(h, "tidak-ada")) return -1; int s = socket(AF_INET, SOCK_STREAM, 0); struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(p == 443 ? 8443 : 8080), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)}; if (connect(s, (void *)&a, sizeof a)) { close(s); return -2; } fcntl(s, F_SETFL, O_NONBLOCK); return s; }
int so_baca(int s, void *p, int n) { if (!wifi_nyala) return -2; int r = recv(s, p, n, 0); return r >= 0 ? r : errno == EAGAIN ? -1 : -2; } int so_kirim(int s, const void *p, int n) { int r = send(s, p, n, MSG_NOSIGNAL); return r >= 0 ? r : errno == EAGAIN ? -1 : -2; } void so_tutup(int s) { close(s); }
void plat_tenaga(int t) { (void)t; } void plat_bangun(void) {}
int plat_foto(void) { printf("FOTO\n"); return 1; }
static void shot(const char *d, const char *n) { char b[300]; snprintf(b, 300, "%s/%s.ppm", d, n); FILE *f = fopen(b, "wb"); fprintf(f, "P6 %d %d 255\n", SW, SH); for (int i = 0; i < SW * SH; i++) { u8 q[3] = {fb[i], fb[i] >> 8, fb[i] >> 16}; fwrite(q, 1, 3, f); } fclose(f); }
static void *suara(void *x) { (void)x; static s16 b[2048]; double sisa_ = 0; for (;;) { int r = putar_rate(); if (!r) r = 44100; putar_ambil(b, 1024); int e = 0; for (int i = 0; i < 2048; i++) e |= b[i]; if (e) bunyi++; else senyap++; if (wav && P_.main) fwrite(b, 4, 1024, wav); sisa_ += 1024e6 / r / cepat; usleep((int)sisa_); sisa_ = 0; } return 0; }
static void up(u32 b) { usleep(16000 / cepat); if (app_update(b)) app_draw(); } static void tekan(u32 b) { up(b); up(0); up(0); }
static void kartu_uji(int pasang) {
    if (pasang == ktk) return; if (pasang) { rename(J("KARTU-lepas"), J("KARTU")); ktk = 1; return; } ktk = 0; rename(J("KARTU"), J("KARTU-lepas"));
    for (int i = 0; i < 4096; i++) if (fl_ada[i]) { char a[40], b[420]; snprintf(a, 40, "/proc/self/fd/%d", i); int z = readlink(a, b, 419); if (z > 0) { b[z] = 0; if (strstr(b, "KARTU")) mati[i] = 1; } }
}
int main(int c, char **v) {
    (void)c; D = v[1]; for (int i = 0; i < KU_N; i++) pthread_mutex_init(&mt[i], 0); setvbuf(stdout, 0, _IONBF, 0); app_init(); pthread_t t; pthread_create(&t, 0, suara, 0); char w[256]; const char *K = "udlrxostLRPE^v<>";
    while (scanf("%255s", w) == 1) {
        if (*w == '@') { app_draw(); shot(v[2], w + 1); continue; } if (*w == '.') { int k = atoi(w + 1); while (k--) up(0); continue; }
        if (*w == '=') { extern void uji_ketik(const char *); uji_ketik(w + 1); continue; }
        if (!strcmp(w, "ISI")) { for (int i = 0; i < H_N; i++) for (int k = 0; k < HL[i].n; k++) { Butir *q = &HL[i].b[k]; printf("%d.%d r%d j%d [%s] %s | %s | %d | %s | %s %s | %.60s\n", i, k, q->rak, q->jenis, HL[i].rak[q->rak], q->l.judul, q->l.artis, q->l.dur, q->jenis ? q->idx : q->l.id, q->l.ida, q->l.idb, q->l.seni); } continue; }
        if (!strcmp(w, "TIDUR")) { for (int i = 0; i < 4096; i++) if (fl_ada[i]) mati[i] = 1; wifi_nyala = 0; plat_habis_tidur = 1; continue; }
        if (!strcmp(w, "CABUT")) { kartu_uji(0); continue; } if (!strcmp(w, "PASANG")) { kartu_uji(1); continue; } if (!strcmp(w, "PENUH")) { kts = 1; continue; } if (!strcmp(w, "PUTUS")) { wifi_nyala = 0; continue; } if (!strcmp(w, "RUSAK")) { wifi_rusak ^= 1; wifi_nyala = 0; continue; } if (*w == 'C') { cepat = atoi(w + 1); continue; } if (!strcmp(w, "WAV")) { wav = fopen("/tmp/k.pcm", "wb"); continue; }
        if (!strcmp(w, "INFO")) { printf("main %d tunggu %d galat %d rate %d dur %d pos %d | unduh %d/%d %dK/s | nq %d qi %d mix %d lirik %d/%d %s | bunyi %d senyap %d | %s | %s\n", P_.main, P_.tunggu, P_.galat, P_.rate, P_.dur, putar_pos(), un_dapat, un_total, un_laju, nq, qi, mix_st, lr_st, nlr, lr_sumber, bunyi, senyap, kabar, tahap); for (int i = 0; i < H_N; i++) if (HL[i].st) printf("  hal %d st %d n %d rak %d tok %d id %s '%s' '%s' %s\n", i, HL[i].st, HL[i].n, HL[i].nrak, (int)strlen(HL[i].tok), HL[i].id, HL[i].judul, HL[i].sub, HL[i].gal); continue; }
        if (!strncmp(w, "RAND", 4)) { srand(atoi(w + 4)); for (int i = 0; i < 12000; i++) { u32 k = rand() % 3 ? 0 : 1u << (rand() % 19); int h = rand() % 9 ? 1 : 30; while (h--) { if (app_update(k)) if (rand() % 3 == 0) app_draw(); usleep(300); } app_update(0); if (rand() % 6 == 0) app_draw(); if (rand() % 900 == 0) wifi_nyala ^= 1; if (rand() % 700 == 0) kartu_uji(!ktk); if (rand() % 1500 == 0) { for (int q = 0; q < 4096; q++) if (fl_ada[q]) mati[q] = 1; wifi_nyala = 0; } } printf("RAND ok\n"); continue; }
        int m = 1; char *p = w; if (*p >= '0' && *p <= '9') m = strtol(p, &p, 10); const char *q = strchr(K, *p); if (q) while (m--) tekan(1u << (q - K)); }
    app_flush(); if (getenv("BOCOR")) { extern int __lsan_do_recoverable_leak_check(void); __lsan_do_recoverable_leak_check(); } _exit(0);
}
