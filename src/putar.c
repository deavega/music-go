/* Pemutar: berkas ADTS (boleh masih diunduh) -> Helix AAC -> cincin PCM -> equalizer -> utas suara */
#include "data.h"
#include "../lib/helix-aac/aacdec.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
volatile Putar P_;
#ifdef UJI
volatile u32 uji_dek; u32 uji_us(void);
#endif
/* ================= berkas lagu =================
   Tiga lagu sekaligus: yang diputar, yang disiapkan sesudahnya, dan yang diunduh untuk disimpan. ix menyimpan letak tiap beberapa bingkai supaya lompatan tepat. */
#define NIX 12000
typedef struct { u32 id; int f, baca, utuh, hz, saluran, he, langkah, n, tulis, siram, dur; float db; u32 pakai; u32 *o; u8 *b; int bn, luar; } Bk;   /* n bingkai yang sudah tersiram ke berkas, siram = byte tersiram */
static Bk bk[3]; static int nb[3];                                        /* nb: bingkai termasuk yang masih di penyangga */
#define PB 32768
typedef struct { u32 m; int hz, saluran, he, langkah, n, byte, dur; float db; int no; } Kx;
#define MGX 0x3149474Du
static int namal(char *o, int luar, u32 id, const char *x) { const char *d = luar ? plat_kartu() : "tembolok/"; if (!d) { o[0] = 0; return 0; } snprintf(o, 40, "%s%08x.%s", d, (unsigned)id, x); return 1; }   /* luar: kartu M2 */
static void nama(char *o, u32 id, const char *x) { namal(o, 0, id, x); }
static Bk *cari(u32 id) { for (int i = 0; i < 3; i++) if (bk[i].id == id && id) return &bk[i]; return 0; }
static void tutup_(Bk *k) { if (k->f >= 0 && k->id) fl_tutup(k->f); k->f = -1; k->id = 0; k->n = k->siram = k->bn = k->utuh = k->luar = 0; }
static Bk *kosong(u32 id) {                                               /* pakai tempat yang tidak sedang diputar */
    Bk *k = cari(id); if (!k) { int n = -1; for (int i = 0; i < 3; i++) { int v = !bk[i].id ? 4 : bk[i].id == P_.id ? 0 : bk[i].utuh ? 2 : 1; if (v > n) n = v, k = &bk[i]; } } if (!k->o) k->o = malloc(NIX * 4); if (!k->b) k->b = malloc(PB); if (!k->o || !k->b) return 0; if (k->id && !k->utuh) { char a[40]; nama(a, k->id, "bagian"); tutup_(k); plat_del(a); } else tutup_(k); return k;
}
int bk_ada(u32 id) {                                                      /* sudah lengkap di tembolok? sekalian dibuka */
    kunci(KU_BERKAS); Bk *k = cari(id); if (k) { int r = k->utuh; lepas(KU_BERKAS); return r; } char a[40]; Kx x; int ok = 0; for (int lu = 0; lu < 2 && !ok; lu++) { if (!namal(a, lu, id, "ix")) break; int f = fl_buka(a, 0);
    if (f >= 0) { if (fl_baca(f, 0, &x, sizeof x) == sizeof x && x.m == MGX && x.no > 0 && x.no <= NIX && (k = kosong(id)) && fl_baca(f, sizeof x, k->o, x.no * 4) == x.no * 4) { namal(a, lu, id, "aac"); k->f = fl_buka(a, 0); if (k->f >= 0) { k->id = id; k->luar = lu; if (fl_ukuran(k->f) == x.byte) { k->hz = x.hz; k->saluran = x.saluran; k->he = x.he; k->langkah = x.langkah; k->n = x.n; k->siram = x.byte; k->dur = x.dur; k->db = x.db; k->utuh = 1; nb[k - bk] = x.n; ok = 1; } else tutup_(k); } } fl_tutup(f); } }
    lepas(KU_BERKAS); return ok;
}
int bk_mulai(u32 id, int hz, int sal, int he) { kunci(KU_BERKAS); Bk *k = cari(id); if (k && k->hz == hz && !k->utuh) { lepas(KU_BERKAS); return 1; } int ok = 0; if ((k = kosong(id))) { char a[40]; nama(a, id, "bagian"); plat_del(a); k->f = fl_buka(a, 1); if (k->f >= 0) { k->id = id; k->hz = hz; k->saluran = sal; k->he = he; k->langkah = 8; k->tulis = 0; k->db = 0; k->dur = 0; nb[k - bk] = 0; ok = 1; } } lepas(KU_BERKAS); return ok; }
/* PSP yang tidur membuat pegangan berkas mati: buka lagi, lalu coba sekali lagi */
static int buka_lagi(Bk *k) { char a[40]; if (k->f >= 0) fl_tutup(k->f); k->f = -1; if (!namal(a, k->luar, k->id, k->utuh ? "aac" : "bagian")) return 0; k->f = fl_buka(a, !k->utuh); return k->f >= 0 && fl_ukuran(k->f) >= k->siram; }
static int siram(Bk *k) { if (!k->bn) return 1; if (fl_tulis(k->f, k->siram, k->b, k->bn) != k->bn && (!buka_lagi(k) || fl_tulis(k->f, k->siram, k->b, k->bn) != k->bn)) return 0; k->siram += k->bn; k->bn = 0; k->n = nb[k - bk]; return 1; }
int bk_bingkai(u32 id, const u8 *p, int n, int adts) { (void)adts; kunci(KU_BERKAS); Bk *k = cari(id); int ok = 0; if (k && !k->utuh) { int i = k - bk; if (k->bn + n > PB || (k->siram < 65536 && k->bn >= 4096)) ok = siram(k); else ok = 1; if (ok) { if (nb[i] % k->langkah == 0) { int s = nb[i] / k->langkah; if (s >= NIX) { for (int q = 0; q < NIX / 2; q++) k->o[q] = k->o[q * 2]; k->langkah *= 2; s = nb[i] / k->langkah; } if (nb[i] % k->langkah == 0) k->o[s] = k->siram + k->bn; } memcpy(k->b + k->bn, p, n); k->bn += n; nb[i]++; } } lepas(KU_BERKAS); return ok; }
int bk_jumlah(u32 id) { kunci(KU_BERKAS); Bk *k = cari(id); int r = k ? nb[k - bk] : 0; lepas(KU_BERKAS); return r; }
int bk_buang(u32 id) { char a[40]; kunci(KU_BERKAS); Bk *k = cari(id); if (k) tutup_(k); static const char *const X[] = {"bagian", "aac", "ix"}; for (int i = 0; i < 6; i++) if (namal(a, i / 3, id, X[i % 3])) plat_del(a); lepas(KU_BERKAS); return 1; }
/* salin lagu utuh ke simpanan lain lalu hapus asalnya; pemutar yang sedang membacanya pindah tanpa terputus. 1 ok, 0 gagal, -1 dihentikan */
int bk_pindah(u32 id, int ke, int (*terus)(void)) {
    static const char *const X[] = {"aac", "ix"}; char a[40], b[40], c[40]; u8 *p = malloc(PB); if (!p) return 0; int r = 1;
    for (int i = 0; i < 2 && r == 1; i++) { if (!namal(a, !ke, id, X[i]) || !namal(b, ke, id, i ? "ix-" : "tmp")) { r = 0; break; } int f = fl_buka(a, 0), g = f >= 0 ? (plat_del(b), fl_buka(b, 1)) : -1, z = f >= 0 ? fl_ukuran(f) : 0, o = 0; if (g < 0 || z <= 0) r = 0;
        while (r == 1 && o < z) { int n = z - o < PB ? z - o : PB; if (!terus()) r = -1; else if (fl_baca(f, o, p, n) != n || fl_tulis(g, o, p, n) != n) r = 0; o += n; plat_tidur(2); } if (r == 1 && fl_ukuran(g) != z) r = 0; if (f >= 0) fl_tutup(f); if (g >= 0) fl_tutup(g); }
    free(p); kunci(KU_BERKAS);
    if (r == 1) { for (int i = 0; i < 2 && r == 1; i++) if (!namal(a, ke, id, i ? "ix-" : "tmp") || !namal(b, ke, id, X[i]) || !plat_nama(a, b)) r = 0; }
    if (r == 1) { Bk *k = cari(id); if (k) { namal(c, ke, id, "aac"); int f = fl_buka(c, 0); if (f >= 0) { if (k->f >= 0) fl_tutup(k->f); k->f = f; k->luar = ke; } } for (int i = 0; i < 2; i++) if (namal(a, !ke, id, X[i])) plat_del(a); }
    else for (int i = 0; i < 2; i++) if (namal(a, ke, id, i ? "ix-" : "tmp")) plat_del(a);
    lepas(KU_BERKAS); return r;
}
void bk_selesai(u32 id, int utuh, int dur, float db) {
    kunci(KU_BERKAS); Bk *k = cari(id); if (k && !k->utuh) { k->dur = dur; k->db = db; if (utuh && siram(k)) { char a[40], b[40]; fl_tutup(k->f); nama(a, id, "bagian"); nama(b, id, "aac"); plat_nama(a, b); k->f = fl_buka(b, 0); int no = (k->n + k->langkah - 1) / k->langkah; Kx *x = malloc(sizeof *x + no * 4); if (x) { *x = (Kx){MGX, k->hz, k->saluran, k->he, k->langkah, k->n, k->siram, dur, db, no}; memcpy(x + 1, k->o, no * 4); nama(a, id, "ix"); plat_write(a, x, sizeof *x + no * 4); free(x); } k->utuh = 1; } } lepas(KU_BERKAS);
}
static int bk_baca(u32 id, int pos, u8 *p, int n, int *ada, int *utuh) { kunci(KU_BERKAS); Bk *k = cari(id); int r = 0; *ada = 0; *utuh = 0; if (k) { *ada = k->siram; *utuh = k->utuh; if (n > k->siram - pos) n = k->siram - pos; if (n > 0 && (r = fl_baca(k->f, pos, p, n)) <= 0) { r = buka_lagi(k) ? fl_baca(k->f, pos, p, n) : 0; if (r <= 0 && k->luar) { tutup_(k); *ada = *utuh = 0; } } }   /* kartu dicabut: lagunya diambil lagi lewat WiFi */ lepas(KU_BERKAS); return r < 0 ? 0 : r; }
static int bk_letak(u32 id, int bingkai, int *dari, int *hz, float *db) { kunci(KU_BERKAS); Bk *k = cari(id); int r = -1; if (k && k->n > 0) { *hz = k->hz; *db = k->db; if (bingkai < k->n) { int s = bingkai / k->langkah; r = k->o[s]; *dari = s * k->langkah; } else if (k->utuh) r = -2; } lepas(KU_BERKAS); return r; }
/* ================= equalizer: lima pita ================= */
const char *const EQ_N[] = {"Flat", "Bass", "Vocal", "Pop", "Rock", "Electronic", "Acoustic", "Clear", "Small earphones", "Custom"}; const int NEQ = 10;
const s8 EQ_P[][5] = {{0, 0, 0, 0, 0}, {6, 4, 0, 0, 1}, {-3, 0, 4, 3, 0}, {-1, 2, 4, 2, -1}, {4, 2, -2, 2, 4}, {5, 2, -1, 2, 5}, {3, 1, 1, 2, 3}, {0, -1, 0, 3, 5}, {7, 3, -1, 1, 3}};
static const float FQ[5] = {70, 240, 900, 3200, 10500}; static struct { float b0, b1, b2, a1, a2; } kf[5]; static float zf[5][2][2], pra = 1; static int eq_hz, eq_ada; static volatile int eq_baru = 1; static volatile float ratakan = 1;
void eq_atur(void) { eq_baru = 1; }
static void eq_hitung(int hz) {
    eq_baru = 0; eq_hz = hz; const s8 *g = S.eq < NEQ - 1 ? EQ_P[S.eq] : S.pita; int mx = 0; eq_ada = 0; for (int i = 0; i < 5; i++) { if (g[i]) eq_ada = 1; if (g[i] > mx) mx = g[i]; } pra = powf(10, -mx * .75f / 20);
    for (int i = 0; i < 5; i++) { float f = FQ[i] < hz * .45f ? FQ[i] : hz * .45f, A = powf(10, g[i] / 40.f), w = 6.2831853f * f / hz, c = cosf(w), s = sinf(w), a0; if (i == 0 || i == 4) { float al = s / 2 * 1.4142f, q = 2 * sqrtf(A) * al, z = i ? -1 : 1; a0 = (A + 1) + z * (A - 1) * c + q; kf[i].b0 = A * ((A + 1) - z * (A - 1) * c + q) / a0; kf[i].b1 = 2 * z * A * ((A - 1) - z * (A + 1) * c) / a0; kf[i].b2 = A * ((A + 1) - z * (A - 1) * c - q) / a0; kf[i].a1 = -2 * z * ((A - 1) + z * (A + 1) * c) / a0; kf[i].a2 = ((A + 1) + z * (A - 1) * c - q) / a0; }
        else { float al = s / 2; a0 = 1 + al / A; kf[i].b0 = (1 + al * A) / a0; kf[i].b1 = kf[i].a1 = -2 * c / a0; kf[i].b2 = (1 - al * A) / a0; kf[i].a2 = (1 - al / A) / a0; } }
}
/* penguat: puncak ditahan pembatas halus, jadi lebih keras tanpa pecah */
static const float KUAT[] = {1, 1.413f, 1.995f, 2.818f};
static void batasi(float (*t)[1024], int n) {
    static float g = 1; float m[33]; int k = (n + 31) / 32; for (int b = 0; b < k; b++) { float p = 1; int e = b * 32 + 32 < n ? b * 32 + 32 : n; for (int c = 0; c < 2; c++) for (int i = b * 32; i < e; i++) { float v = t[c][i] < 0 ? -t[c][i] : t[c][i]; if (v > p) p = v; } m[b] = p > 30000 ? 30000 / p : 1; } m[k] = 1;
    for (int b = 0; b < k; b++) { float a = m[b] < m[b + 1] ? m[b] : m[b + 1], z = a < g ? a : g + (a - g) * .006f; int e = b * 32 + 32 < n ? b * 32 + 32 : n; float d = (z - g) / 32; for (int i = b * 32; i < e; i++) { g += d; t[0][i] *= g; t[1][i] *= g; } g = z; }   /* turun dalam 0,7 ms, naik lagi dalam sekitar 0,1 detik */
}
static void eq_jalan(s16 *o, int n) {
    if (eq_baru || P_.rate != eq_hz) eq_hitung(P_.rate > 0 ? P_.rate : 44100); int ku = S.lantang & 3; float g = pra * ratakan * KUAT[ku]; if (!eq_ada && !ku && g > .999f) return;
    static float t[2][1024]; if (n > 1024) n = 1024; for (int c = 0; c < 2; c++) { float *q = t[c]; for (int i = 0; i < n; i++) q[i] = o[i * 2 + c] * g + 1e-6f;
        if (eq_ada) for (int k = 0; k < 5; k++) { float b0 = kf[k].b0, b1 = kf[k].b1, b2 = kf[k].b2, a1 = kf[k].a1, a2 = kf[k].a2, z1 = zf[k][c][0], z2 = zf[k][c][1]; for (int i = 0; i < n; i++) { float x = q[i], y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; q[i] = y; } zf[k][c][0] = z1; zf[k][c][1] = z2; } }
    batasi(t, n); for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) { float v = t[c][i]; o[i * 2 + c] = v > 32700 ? 32700 : v < -32700 ? -32700 : (s16)v; }
}
/* ================= cincin PCM ================= */
#define CR 32768
static s16 cin[CR * 2]; static volatile int cw, cr;
static int cisi(void) { return (cw - cr) & 0x3fffffff; }
static void ctulis(const s16 *p, int n) { int a = cw & (CR - 1), m = CR - a < n ? CR - a : n; memcpy(cin + a * 2, p, m * 4); memcpy(cin, p + m * 2, (n - m) * 4); cw = (cw + n) & 0x3fffffff; }
/* ================= dekoder ================= */
#define IB 12288
static HAACDecoder D; static u8 ib[IB + 8]; static int in, ipos, bing, hzi_; static int gen, ggen, mau_ms; static volatile int dek_ms; static s16 pcm[2048 * 2], stp[2048 * 2];
void putar_buka(const Lagu *l, int ms, int jalan) { kunci(KU_PUTAR); P_.id = cincang(l->id); mau_ms = dek_ms = ms; P_.dur = l->dur * 1000; P_.akhir = P_.galat = 0; P_.main = jalan; P_.tunggu = 1; gen++; cr = cw; lepas(KU_PUTAR); }
void putar_tutup(void) { kunci(KU_PUTAR); P_.id = 0; P_.main = 0; gen++; cr = cw; lepas(KU_PUTAR); }
void putar_jeda(int j) { kunci(KU_PUTAR); if (P_.id) P_.main = !j; lepas(KU_PUTAR); }
void putar_ke(int ms) { kunci(KU_PUTAR); if (P_.id) { if (P_.dur > 0 && ms > P_.dur - 1000) ms = P_.dur - 1000; if (ms < 0) ms = 0; mau_ms = dek_ms = ms; P_.akhir = 0; P_.tunggu = 1; gen++; cr = cw; } lepas(KU_PUTAR); }
int putar_pos(void) { kunci(KU_PUTAR); int r = P_.rate ? P_.rate : 44100, p = dek_ms - cisi() * 10 / (r / 100); lepas(KU_PUTAR); return p < 0 ? 0 : p; }
static void tamat(int g) { while (cisi() > 0 && g == gen && P_.main) plat_tidur(15); if (g == gen && (P_.main || !cisi())) { kunci(KU_PUTAR); if (g == gen) { P_.akhir = 1; P_.main = 0; } lepas(KU_PUTAR); } else plat_tidur(20); }
static void dekoder(void) {
    static int cari_, bisu, pernah, rusak, sela; for (;;) {
        kunci(KU_PUTAR); u32 id = P_.id; int baru = gen != ggen, ms = mau_ms, g = gen; ggen = gen; lepas(KU_PUTAR); if (!id || P_.akhir || P_.galat) { plat_tidur(25); continue; }
        if (baru) { cari_ = 1; in = 0; static u32 lalu; if (lalu != id) { lalu = id; pernah = 0; } }
        if (cari_) {                                                      /* tunggu sampai letak yang diminta tersedia */
            int hz, dari = 0; float db = 0; int o = bk_letak(id, 0, &dari, &hz, &db); if (o < 0) { P_.tunggu = 1; plat_tidur(20); continue; } int mb = (int)((long long)ms * hz / 1024000), awal = mb > 1 ? mb - 1 : 0; o = bk_letak(id, awal, &dari, &hz, &db);
            if (o == -2) { tamat(g); continue; } if (o < 0) { P_.tunggu = 1; plat_tidur(30); continue; } if (!D) D = AACInitDecoder(); else AACFlushCodec(D); if (!D) { P_.galat = 2; continue; } ipos = o; bing = dari; hzi_ = hz; cari_ = 0; sela = 1; rusak = 0; bisu = dari != 0; }
        if (cisi() > CR - 4200) { plat_tidur(12); continue; }
        int ada, utuh; if (in < 4096) { int n = bk_baca(id, ipos + in, ib + in, IB - in, &ada, &utuh); in += n; int habis = utuh && ipos + in >= ada; if (!habis && (in < 1800 || (sela && ada - ipos < (pernah ? 60000 : 16000)))) { if (!sela) pernah = 1; sela = 1; if (cisi() < 2048) P_.tunggu = 1; plat_tidur(15); continue; } if (habis && in < 16) { tamat(g); continue; } }
        sela = 0; int hz, l = adts_kepala(ib, in, &hz); if (!l || l > in) { int k = 1; while (k < in - 7 && !adts_kepala(ib + k, in - k, 0)) k++; if (l > in && in >= 8191) l = 0; memmove(ib, ib + k, in - k); in -= k; ipos += k; if (++rusak > 60) P_.galat = 2, P_.main = 0; continue; }
#ifdef UJI
        u32 u0 = uji_us();
#endif
        unsigned char *q = ib; int sisa = l, r = AACDecode(D, &q, &sisa, pcm); AACFrameInfo f; memset(&f, 0, sizeof f); if (!r) AACGetLastFrameInfo(D, &f);
#ifdef UJI
        uji_dek = (uji_dek * 15 + uji_us() - u0) / 16;
#endif
        memmove(ib, ib + l, in - l); in -= l; ipos += l; bing++; if (r || f.nChans < 1 || f.nChans > 2) { AACFlushCodec(D); if (++rusak > 60) { P_.galat = 2; P_.main = 0; } continue; } rusak = 0; int s = f.outputSamps / f.nChans; hz = f.sampRateOut;
        if (hz != P_.rate) { while (cisi() > 0 && g == gen && P_.main) plat_tidur(10); P_.rate = hz; } P_.he = s > 1024;
        if (bisu) { bisu = 0; int a = (int)((long long)ms * hzi_ / 1024000); if (bing <= a - 1) bisu = 1; continue; }   /* dari titik indeks terdekat sampai letak yang diminta: didekode tanpa suara */
        if (f.nChans == 1) for (int i = 0; i < s; i++) stp[i * 2] = stp[i * 2 + 1] = pcm[i]; else memcpy(stp, pcm, s * 4);
        kunci(KU_PUTAR); if (g == gen) { ctulis(stp, s); dek_ms = (int)((long long)bing * 1024000 / hzi_); P_.tunggu = 0; } lepas(KU_PUTAR);
        { static u32 k; if (k != id || ratakan == 1) { int a, b; float db = 0; bk_letak(id, 0, &a, &b, &db); ratakan = S.rata && db > 0 ? powf(10, -db / 20) : 1; k = id; } if (!S.rata) ratakan = 1; }
    }
}
void putar_ambil(s16 *o, int n) {
    static int nyala; kunci(KU_PUTAR); int a = P_.main ? cisi() : 0, m = P_.main; if (!m && nyala) a = cisi() < 256 ? cisi() : 256; if (a > n) a = n;
    for (int i = 0; i < a; i++) { int k = (cr + i) & (CR - 1); o[i * 2] = cin[k * 2]; o[i * 2 + 1] = cin[k * 2 + 1]; } cr = (cr + a) & 0x3fffffff; lepas(KU_PUTAR); if (a) eq_jalan(o, a);
    if (!nyala && a) for (int i = 0; i < a && i < 256; i++) { o[i * 2] = o[i * 2] * i >> 8; o[i * 2 + 1] = o[i * 2 + 1] * i >> 8; }
    if (nyala && a < n) for (int i = 0; i < 256 && i < a; i++) { int k = a - 1 - i; o[k * 2] = o[k * 2] * i >> 8; o[k * 2 + 1] = o[k * 2 + 1] * i >> 8; } nyala = a == n; memset(o + a * 2, 0, (n - a) * 4);
}
int putar_rate(void) { return P_.rate; }
void putar_mulai(void) { bk[0].f = bk[1].f = -1; plat_utas("dekoder", dekoder, 1, 64); }
