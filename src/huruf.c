/* Huruf non-Latin: dibaca per huruf dari EBOOT.PBP ke tembolok kecil di RAM, plus penyambungan huruf Arab dan arah kanan-ke-kiri. */
#include "huruf.h"
#include <string.h>
#include <stdlib.h>
typedef struct { u32 k, o; s8 l, t; u8 w, h, adv, _[3]; } Vr;
typedef struct { u32 px, cw, ch, bl, cb; } Cj;
static struct { char m[4]; u32 nv, bm, nr, ca[2]; struct { u32 s, n; } r[7]; Cj c[2]; } K; static Vr *V; static int siap;   /* siap: 0 belum, 1 ada, -1 tidak ada */
#define SETN 84
#define JALUR 8
static u8 px_[2][512 * 256] __attribute__((aligned(64))); const Tex TD[2] = {{px_[0], 512, 512}, {px_[1], 512, 512}};
static struct { u32 k, p; Gl g; } sel[SETN * JALUR]; static u32 detak;
void huruf_bingkai(void) { detak++; }
static void muat(void) { siap = -1; if (plat_huruf(0, &K, sizeof K) != sizeof K || memcmp(K.m, "SHRF", 4) || K.nr != 7 || K.nv > 20000) return; if (!(V = malloc(K.nv * sizeof *V))) return; if (plat_huruf(sizeof K, V, K.nv * sizeof *V) == (int)(K.nv * sizeof *V)) siap = 1; }
const Gl *huruf(int f, int cp) {
    if (!siap) muat(); if (siap < 0 || cp < 0x180 || cp > 0xffff) return 0; static u8 b[400]; int w = 0, h = 0, l = 0, t = 0, adv = 0, bpp = 4, n; u32 off = 0, k; int z = f == F_P16;
    int c = -1, base = 0; for (int i = 0; i < 7; i++) { if ((u32)cp - K.r[i].s < K.r[i].n) { c = base + cp - K.r[i].s; break; } base += K.r[i].n; }
    k = c >= 0 ? 0x80000000u | z << 16 | cp : (u32)f << 16 | cp; int s = (k * 2654435761u >> 12) % SETN * JALUR, q = s; for (int i = s; i < s + JALUR; i++) { if (sel[i].k == k && sel[i].p) { sel[i].p = detak + 1; return &sel[i].g; } if (sel[i].p < sel[q].p) q = i; }
    if (c >= 0) { Cj *j = &K.c[z]; w = j->cw; h = j->ch; t = j->bl; adv = j->px * 4; bpp = 2; off = K.ca[z] + c * j->cb; n = j->cb; }
    else { int a = 0, e = K.nv; while (a < e) { int m = (a + e) / 2; if (V[m].k < k) a = m + 1; else e = m; } if (a >= (int)K.nv || V[a].k != k) return 0; w = V[a].w; h = V[a].h; l = V[a].l; t = V[a].t; adv = V[a].adv; off = K.bm + V[a].o; n = (w + 1) / 2 * h; }
    if (n > (int)sizeof b || (n && plat_huruf(off, b, n) != n)) return 0;
    int hl = q / 336, x = q % 336 % 16 * 32, y = q % 336 / 16 * 24, sb = bpp == 4 ? (w + 1) / 2 : (w + 3) / 4; u8 *d = px_[hl];
    for (int j = 0; j < 24; j++) for (int i = 0; i < 32; i++) { int v = 0; if (j < h && i < w) v = bpp == 4 ? b[j * sb + i / 2] >> (i & 1) * 4 & 15 : (b[j * sb + i / 4] >> (i & 3) * 2 & 3) * 5; int X = (x + i) >> 1, Y = y + j; u8 *o = d + Y / 8 * 2048 + X / 16 * 128 + Y % 8 * 16 + X % 16; *o = (x + i) & 1 ? (*o & 15) | v << 4 : (*o & 0xF0) | v; }
    for (int j = 0; j < 3; j++) plat_tekstur_ubah(d + (y / 8 + j) * 2048 + x / 32 * 128, 128);
    sel[q].k = k; sel[q].p = detak + 1; sel[q].g = (Gl){cp, x, y, w, h, l, t, adv, TEX_N + hl}; return &sel[q].g;
}
/* ===== Arab ===== */
int kanan_kiri(int c) { return (c >= 0x5D0 && c <= 0x5EA) || (c >= 0x620 && c <= 0x64A) || (c >= 0x66E && c <= 0x6D5) || (c >= 0xFB50 && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFC) || c == 0x60C || c == 0x61B || c == 0x61F; }
static int harakat(int c) { return (c >= 0x64B && c <= 0x65F) || c == 0x670 || (c >= 0x6D6 && c <= 0x6ED && c != 0x6DD && c != 0x6DE) || (c >= 0x610 && c <= 0x61A) || (c >= 0x591 && c <= 0x5C7) || c == 0x200E || c == 0x200F || c == 0x200D || (c >= 0x202A && c <= 0x202E) || (c >= 0x2066 && c <= 0x2069) || c == 0xFEFF; }
static int sambung(int c, int *b) {                                      /* 0 lepas, 1 hanya ke kanan, 2 dua arah; b = bentuk lepas */
    static const u16 A[] = {0xFE80, 0xFE81, 0xFE83, 0xFE85, 0xFE87, 0xFE89, 0xFE8D, 0xFE8F, 0xFE93, 0xFE95, 0xFE99, 0xFE9D, 0xFEA1, 0xFEA5, 0xFEA9, 0xFEAB, 0xFEAD, 0xFEAF, 0xFEB1, 0xFEB5, 0xFEB9, 0xFEBD, 0xFEC1, 0xFEC5, 0xFEC9, 0xFECD}, Q[] = {0xFED1, 0xFED5, 0xFED9, 0xFEDD, 0xFEE1, 0xFEE5, 0xFEE9, 0xFEED, 0xFEEF, 0xFEF1};
    static const struct { u16 c, b; u8 j; } X[] = {{0x67E, 0xFB56, 2}, {0x686, 0xFB7A, 2}, {0x698, 0xFB8A, 1}, {0x6A9, 0xFB8E, 2}, {0x6AF, 0xFB92, 2}, {0x6CC, 0xFBFC, 2}, {0x679, 0xFB66, 2}, {0x688, 0xFB88, 1}, {0x691, 0xFB8C, 1}, {0x6BA, 0xFB9E, 1}, {0x6BE, 0xFBAA, 2}, {0x6C1, 0xFBA6, 2}, {0x6D2, 0xFBAE, 1}};
    *b = c; if (c == 0x640) return 3; if (c == 0x621) { *b = 0xFE80; return 0; } if (c >= 0x622 && c <= 0x63A) { *b = A[c - 0x621]; return c <= 0x625 || c == 0x627 || c == 0x629 || (c >= 0x62F && c <= 0x632) ? 1 : 2; } if (c >= 0x641 && c <= 0x64A) { *b = Q[c - 0x641]; return c == 0x648 || c == 0x649 ? 1 : 2; }
    for (unsigned i = 0; i < sizeof X / sizeof *X; i++) if (X[i].c == c) { *b = X[i].b; return X[i].j; } return 0;
}
int visual(const char *s, int n, u16 *o, int maks) {                     /* urutan gambar kiri ke kanan; -1 = tidak ada huruf kanan-ke-kiri, pakai jalur biasa */
    int ada = 0; for (int i = 0; i < n && s[i]; i++) if ((u8)s[i] >= 0xD7 && (u8)s[i] <= 0xDB) { ada = 1; break; } if (!ada) return -1;
    static u16 a[420], g[420]; static u8 lv[420]; int m = 0, k = 0; const char *e = s + n; if (maks > 420) maks = 420; while (s < e && *s && m < maks) { int c = utf(&s); if (!harakat(c)) a[m++] = c; } while (m && a[m - 1] == ' ') m--;
    for (int i = 0; i < m; i++) { int b, j = sambung(a[i], &b), x, kiri = i && sambung(a[i - 1], &x) >= 2 && j >= 1; if (a[i] == 0x644 && i + 1 < m) { int y = a[i + 1], lm = y == 0x622 ? 0xFEF5 : y == 0x623 ? 0xFEF7 : y == 0x625 ? 0xFEF9 : y == 0x627 ? 0xFEFB : 0; if (lm) { g[k++] = lm + kiri; i++; continue; } }
        int kn = j >= 2 && i + 1 < m && sambung(a[i + 1], &x) >= 1; g[k++] = j == 0 || j == 3 ? b : j == 1 ? b + kiri : b + (kiri ? (kn ? 3 : 1) : kn ? 2 : 0); }
    /* arah: huruf Arab/Ibrani 1, Latin dan angka 2 (di dalam teks kanan-ke-kiri), netral ikut kedua tetangganya */
    int dasar = 0; for (int i = 0; i < k; i++) { int c = g[i]; if (kanan_kiri(c)) { dasar = 1; break; } if (((c | 32) >= 'a' && (c | 32) <= 'z') || c >= 0x3040 || (c >= 0xC0 && c < 0x590)) break; }
    for (int i = 0; i < k; i++) { int c = g[i]; lv[i] = kanan_kiri(c) ? 1 : (c >= '0' && c <= '9') || (c >= 0x660 && c <= 0x669) || (c >= 0x6F0 && c <= 0x6F9) ? 3 : ((c | 32) >= 'a' && (c | 32) <= 'z') || c >= 0xC0 ? 2 : 0; }
    for (int i = 1; i + 1 < k; i++) if (!lv[i] && lv[i - 1] == 3 && lv[i + 1] == 3 && strchr(".,:/-", g[i] < 128 ? g[i] : 1)) lv[i] = 3;
    for (int i = 0; i < k;) { if (lv[i]) { i++; continue; } int j = i; while (j < k && !lv[j]) j++; int p = i ? lv[i - 1] : 0, q = j < k ? lv[j] : 0; int pa = p == 1 || (p == 3 && dasar) ? 1 : p ? 2 : dasar ? 1 : 2, qa = q == 1 || (q == 3 && (dasar || pa == 1)) ? 1 : q ? 2 : dasar ? 1 : 2; int v = pa == qa ? pa : dasar ? 1 : 2; while (i < j) lv[i++] = v; }
    for (int i = 0; i < k; i++) lv[i] = lv[i] == 1 ? 1 : lv[i] == 3 ? 2 : dasar ? 2 : 0;
    if (!dasar) for (int i = 0; i < k; i++) if (lv[i] == 2) { int j = i; while (j < k && lv[j] == 2) j++; if (!i || lv[i - 1] != 1) for (int q = i; q < j; q++) lv[q] = 0; i = j - 1; }   /* angka di awal teks Latin tetap Latin */
    for (int i = 0; i < k; i++) if (lv[i] == 1) { static const char P[] = "()[]{}<>"; const char *p = g[i] < 128 && g[i] ? strchr(P, g[i]) : 0; if (p) g[i] = P[(p - P) ^ 1]; }
    for (int t = 2; t; t--) for (int i = 0; i < k; i++) if (lv[i] >= t) { int j = i; while (j < k && lv[j] >= t) j++; for (int x = i, y = j - 1; x < y; x++, y--) { u16 c = g[x]; g[x] = g[y]; g[y] = c; u8 l = lv[x]; lv[x] = lv[y]; lv[y] = l; } i = j; }
    memcpy(o, g, k * 2); return dasar ? k | 0x10000 : k;
}
