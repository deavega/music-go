/* MP4 berpenggal (DASH) dari YouTube -> bingkai AAC satu per satu, sambil mengunduh. */
#include "data.h"
#include <stdlib.h>
#include <string.h>
#define B4(p) ((u32)(p)[0] << 24 | (p)[1] << 16 | (p)[2] << 8 | (p)[3])
#define CC(s) ((u32)(s)[0] << 24 | (s)[1] << 16 | (s)[2] << 8 | (s)[3])
static const int HZ[13] = {96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350};
void pisah_tutup(Pisah *p) { free(p->kot); free(p->uk); p->kot = 0; p->uk = 0; }
void pisah_mulai(Pisah *p, u32 id, int lewati) { pisah_tutup(p); memset(p, 0, sizeof *p); p->id = id; p->lewati = lewati; p->perlu = 8; }
static const u8 *isi_kotak(const u8 *b, int n, const char *t) { for (int i = 4; i + 4 <= n; i++) if (b[i] == (u8)t[0] && !memcmp(b + i, t, 4)) return b + i + 4; return 0; }   /* isi kotak bernama t */
static int moov(Pisah *p) {
    const u8 *b = p->kot, *e = b + p->kn, *q = isi_kotak(b, p->kn, "trex"); if (q && q + 24 <= e) p->tetap = B4(q + 16); q = isi_kotak(b, p->kn, "esds"); if (!q) return -1; q += 4;
    while (q + 2 < e) { int t = *q++, l = 0, c; do { if (q >= e) return -1; c = *q++; l = l << 7 | (c & 127); } while (c & 128); if (t == 3) { if (q + 3 > e) return -1; int f = q[2]; q += 3 + (f & 128 ? 2 : 0) + (f & 32 ? 2 : 0); if (f & 64) q += 1 + (q < e ? *q : 0); } else if (t == 4) q += 13;
        else if (t == 5) { if (l < 2 || q + l > e) return -1; u32 w = q[0] << 8 | q[1]; int ot = w >> 11, fi = w >> 7 & 15, ch = w >> 3 & 15; if (fi > 12 || (ot != 2 && ot != 5 && ot != 29) || ch < 1 || ch > 2) return -1; p->hzi = fi; p->hz = HZ[fi]; p->saluran = ch; p->he = ot != 2 || HZ[fi] <= 24000; if (!bk_mulai(p->id, p->hz, ch, p->he)) return -2; if (!bk_jumlah(p->id)) p->lewati = 0; return p->siap = 1; } else q += l; } return -1;
}
static int moof(Pisah *p) {
    const u8 *b = p->kot, *e = b + p->kn; int tetap = p->tetap; const u8 *q = isi_kotak(b, p->kn, "tfhd"); if (q && q + 8 <= e) { u32 f = B4(q) & 0xffffff; const u8 *x = q + 8 + (f & 1 ? 8 : 0) + (f & 2 ? 4 : 0) + (f & 8 ? 4 : 0); if (f & 16 && x + 4 <= e) tetap = B4(x); }
    p->nuk = p->ku = 0; free(p->uk); p->uk = 0; const u8 *a = b; while ((q = isi_kotak(a, e - a, "trun"))) { if (q + 8 > e) return -1; u32 f = B4(q) & 0xffffff; int n = B4(q + 4); if (n < 0 || n > 20000) return -1; const u8 *x = q + 8 + (f & 1 ? 4 : 0) + (f & 4 ? 4 : 0); int lb = (f >> 8 & 1) * 4 + (f >> 9 & 1) * 4 + (f >> 10 & 1) * 4 + (f >> 11 & 1) * 4, o = f & 0x100 ? 4 : 0; if (x + (long)lb * n > e) return -1; u16 *u = realloc(p->uk, (p->nuk + n + 1) * 2); if (!u) return -2; p->uk = u; for (int i = 0; i < n; i++, x += lb) { u32 z = f & 0x200 ? B4(x + o) : (u32)tetap; if (z > 8000) return -1; p->uk[p->nuk++] = z; } a = x; }
    return p->nuk ? 0 : -1;
}
static u8 bg[8200]; static int bn;                                        /* bingkai yang sedang dirakit, di belakang kepala ADTS */
int pisah_suap(Pisah *p, const u8 *b, int n) {
    while (n > 0) {
        if (p->st == 0) {                                                /* kepala kotak */
            int k = p->perlu - p->n; if (k > n) k = n; memcpy(p->h + p->n, b, k); p->n += k; b += k; n -= k; if (p->n < p->perlu) return 0; u32 z = B4(p->h); if (z == 1 && p->perlu == 8) { p->perlu = 16; continue; } p->nama = CC(p->h + 4); if (p->perlu == 16) z = B4(p->h + 12); if (z < (u32)p->perlu || z > 0x3fffffff) return -1; p->ukt = z - p->perlu; p->n = 0; p->perlu = 8;
            if (p->nama == CC("moov") || p->nama == CC("moof")) { if (p->ukt > 400000) return -1; free(p->kot); if (!(p->kot = malloc(p->ukt + 1))) return -2; p->kn = 0; p->st = 1; } else if (p->nama == CC("mdat")) { if (!p->siap || !p->nuk) return -1; p->st = 2; bn = 0; } else p->st = 3; if (!p->ukt) p->st = 0; continue; }
        int k = n < p->ukt ? n : p->ukt;
        if (p->st == 1) { memcpy(p->kot + p->kn, b, k); p->kn += k; } else if (p->st == 2) {
            const u8 *q = b; int s = k; while (s > 0 && p->ku < p->nuk) { int u = p->uk[p->ku], m = u - bn; if (m > s) m = s; memcpy(bg + 7 + bn, q, m); bn += m; q += m; s -= m; if (bn < u) break;
                if (u) { if (p->lewati > 0) p->lewati--; else { int z = u + 7; bg[0] = 0xff; bg[1] = 0xf1; bg[2] = 1 << 6 | p->hzi << 2 | p->saluran >> 2; bg[3] = (p->saluran & 3) << 6 | z >> 11; bg[4] = z >> 3; bg[5] = (z & 7) << 5 | 0x1f; bg[6] = 0xfc; if (!bk_bingkai(p->id, bg, z, 1)) return -2; } } p->ku++; bn = 0; } }
        b += k; n -= k; p->ukt -= k; if (!p->ukt) { int s = p->st; p->st = 0; if (s == 1) { int r = p->nama == CC("moov") ? moov(p) : moof(p); free(p->kot); p->kot = 0; if (r < 0) return r; } }
    } return 0;
}
int adts_kepala(const u8 *b, int n, int *hz) { if (n < 7 || b[0] != 0xFF || (b[1] & 0xF6) != 0xF0 || (b[2] >> 2 & 15) > 12) return 0; int l = (b[3] & 3) << 11 | b[4] << 3 | b[5] >> 5; if (l < 8) return 0; if (hz) *hz = HZ[b[2] >> 2 & 15]; return l; }
