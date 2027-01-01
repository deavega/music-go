/* Music GO - pemutar musik YouTube untuk PSP. Antarmuka (bebas platform). */
#include "huruf.h"
#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stddef.h>

/* ================= tema ================= */
enum { C_BG, C_BG2, C_CARD, C_SEL, C_TX, C_MU, C_LN, C_AC, C_AF, C_ON, C_WR, C_NN };   /* AC aksen teks, AF aksen bidang, ON teks di atas AF, WR peringatan */
#define NTEMA 6
#define GELAP 5
static const char *const NT_[NTEMA] = {"Lavender", "Sky", "Mint", "Peach", "Lemon", "Dark"};
static const u32 PAL[NTEMA][C_NN] = {
    {HEX(0xF3EFFF), HEX(0xE0D8FC), HEX(0xFFFFFF), HEX(0xE6DEFF), HEX(0x1F2A3C), HEX(0x5F6680), HEX(0xD0C5F0), HEX(0x5F43B0), HEX(0xC2B0F9), HEX(0x231A40), HEX(0xB2432A)},
    {HEX(0xE6F4FF), HEX(0xCDE6FD), HEX(0xFFFFFF), HEX(0xD6ECFF), HEX(0x1F2A3C), HEX(0x5B687E), HEX(0xB9D8F2), HEX(0x1F639C), HEX(0x94CDF7), HEX(0x14283C), HEX(0xB2432A)},
    {HEX(0xE5F9F1), HEX(0xCBF0E3), HEX(0xFFFFFF), HEX(0xCDF3E6), HEX(0x1F2A3C), HEX(0x56667A), HEX(0xB4E0D2), HEX(0x14705F), HEX(0x8CE0C8), HEX(0x12302A), HEX(0xB2432A)},
    {HEX(0xFFF3E7), HEX(0xFFE1C9), HEX(0xFFFFFF), HEX(0xFFE6D0), HEX(0x2A2A3C), HEX(0x6A6472), HEX(0xF0D0B4), HEX(0x9C4A14), HEX(0xFFC195), HEX(0x3C2210), HEX(0xA83A24)},
    {HEX(0xFFFBE6), HEX(0xFBF0B8), HEX(0xFFFFFF), HEX(0xFDF2BE), HEX(0x2A2C3C), HEX(0x66677A), HEX(0xE8DC9E), HEX(0x725700), HEX(0xFADF72), HEX(0x352A06), HEX(0xA83A24)},
    {HEX(0x171E2B), HEX(0x0F141E), HEX(0x212A3A), HEX(0x2F3C53), HEX(0xEEF2F8), HEX(0x9AA8BD), HEX(0x303B4E), HEX(0x9FD3FA), HEX(0x8CC8F5), HEX(0x0F1E2E), HEX(0xF3A78D)}};
#define P(k) PAL[S.tema][k]
/* enam warna pastel untuk ubin tanpa sampul: bidang + teks */
static const u32 PD[6][2] = {{HEX(0xA9DAFB), HEX(0x1F639C)}, {HEX(0xCDBDFF), HEX(0x5F43B0)}, {HEX(0x9BE8CF), HEX(0x14705F)}, {HEX(0xFFCDA3), HEX(0x9C4A14)}, {HEX(0xFFE68A), HEX(0x725700)}, {HEX(0xC8EE9B), HEX(0x3F6810)}};
static u32 putih(u32 c, int m) { u32 o = 0xff000000u; for (int i = 0; i < 24; i += 8) { int v = c >> i & 255; o |= (u32)(v + (255 - v) * m / 255) << i; } return o; }
static u32 campur(u32 c, u32 d, int m) { u32 o = 0xff000000u; for (int i = 0; i < 24; i += 8) { int v = c >> i & 255, z = d >> i & 255; o |= (u32)(v + (z - v) * m / 255) << i; } return o; }

/* ================= huruf & bentuk ================= */
static u16 AS[F_N][95];
int utf(const char **s) {
    const u8 *p = (const u8 *)*s; int c = *p++;
    if (c >= 0xF0 && p[0] && p[1] && p[2]) { c = 0xFFFD; p += 3; } else if (c >= 0xE0 && p[0] && p[1]) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; } else if (c >= 0xC0 && p[0]) { c = (c & 31) << 6 | (p[0] & 63); p++; }
    *s = (const char *)p; return c;
}
static const Gl *glif(int f, int c) {
    if (c >= 32 && c < 127) { int k = AS[f][c - 32]; return k == 0xffff ? 0 : &GL[k]; }
    if (c < 32) return 0; int a = FO[f].g0, z = a + FO[f].n, b = z; while (a < b) { int m = (a + b) / 2; if (GL[m].cp < c) a = m + 1; else b = m; }
    if (a < z && GL[a].cp == c) return &GL[a];
    if (c == 0xA0 || (c >= 0x2002 && c <= 0x200A)) return glif(f, ' '); const Gl *h = huruf(f, c); if (h) return h; return c >= 0x064B && c <= 0x0670 ? 0 : c >= 0x200B && c <= 0x200F ? 0 : c >= 0x2190 && c != 0x3000 && (c < 0x3000 || c > 0xD7FF) ? 0 : c >= 0x300 && c < 0x370 ? 0 : glif(f, '?');
}
static int lebar4(int f, const char *s, int n) {
    u16 v[420]; int k = visual(s, n, v, 420), w = 0; if (k >= 0) { k &= 0xffff; for (int i = 0; i < k; i++) { const Gl *g = glif(f, v[i]); if (g) w += g->adv; } return w; }
    const char *e = s + n; while (s < e && *s) { const Gl *g = glif(f, utf(&s)); if (g) w += g->adv; } return w;
}
static int lebar(int f, const char *s, int n) { return (lebar4(f, s, n) + 3) / 4; }
#define LB(f, s) lebar(f, s, (int)strlen(s))
static void cetak(const Gl *g, int w, int y, u32 c) { if (g->h) px_spr(g->pg < TEX_N ? &TX[g->pg] : &TD[g->pg - TEX_N], g->x, g->y, g->w, g->h, ((w + 2) >> 2) + g->l, y - g->t, c); }
static int teks(int f, int x, int y, u32 c, const char *s, int n) {   /* y = garis dasar */
    u16 v[420]; int k = visual(s, n, v, 420), w = x * 4; if (k >= 0) { k &= 0xffff; for (int i = 0; i < k; i++) { const Gl *g = glif(f, v[i]); if (!g) continue; cetak(g, w, y, c); w += g->adv; } return (w + 3) / 4; }
    const char *e = s + n; while (s < e && *s) { const Gl *g = glif(f, utf(&s)); if (!g) continue; cetak(g, w, y, c); w += g->adv; }
    return (w + 3) / 4;
}
#define TS(f, x, y, c, s) teks(f, x, y, c, s, (int)strlen(s))
static int tekspot(int f, int x, int y, u32 c, const char *s, int maks) {   /* potong dengan elipsis */
    if (LB(f, s) <= maks) return TS(f, x, y, c, s);
    const char *p = s, *q; int w = 0, el = LB(f, "…"); while (*p) { const char *r = p; const Gl *g = glif(f, utf(&r)); if (g) w += g->adv; if ((w + 3) / 4 + el > maks) break; p = r; } q = p; while (q > s && q[-1] == ' ') q--;
    u16 v[420]; int k = visual(s, q - s, v, 420); if (k >= 0 && k & 0x10000) { x = TS(f, x, y, c, "…"); return teks(f, x, y, c, s, q - s); }
    x = teks(f, x, y, c, s, q - s); return TS(f, x, y, c, "…");
}
static void tengah(int f, int cx, int y, u32 c, const char *s) { TS(f, cx - LB(f, s) / 2, y, c, s); }
static void kanan(int f, int x, int y, u32 c, const char *s) { TS(f, x - LB(f, s), y, c, s); }
/* bungkus kata: panjang baris yang muat */
static int muat_brs(int f, const char *s, int n, int w) {
    const char *p = s, *e = s + n, *br = 0; int a = 0;
    while (p < e && *p != '\n') { const char *r = p; int c = utf(&r); const Gl *g = glif(f, c); if (g) a += g->adv; if (a > w * 4 && c != ' ' && p > s) return br ? br - s : p - s; p = r; if (p > e) p = e; if (c == ' ' || (c >= 0x2E80 && c < 0xFB00) || c >= 0xFE30) br = p; }
    return p - s;
}
static int para(int f, int x, int y, int w, int lh, int maks, u32 c, const char *s) { int n = strlen(s); while (n > 0 && maks--) { int k = muat_brs(f, s, n, w); if (!maks && k < n) { tekspot(f, x, y, c, s, w); return y + lh; } teks(f, x, y, c, s, k); s += k; n -= k; y += lh; } return y; }
static void ikon(int i, int x, int y, u32 c) { const unsigned char *r = IC_R[i]; px_spr(&TI, r[0], r[1], r[2], r[3], x, y, c); }
static void kotak(int x, int y, int w, int h, int r, u32 c) {
    static const u8 RR[6] = {3, 4, 6, 8, 11, 20}; int k = 5; while (k > 0 && (RR[k] > r || RR[k] * 2 > h || RR[k] * 2 > w)) k--;
    r = RR[k]; const unsigned char *q = IC_R[IC_D3 + k];
    px_spr(&TI, q[0], q[1], r, r, x, y, c); px_spr(&TI, q[0] + r, q[1], r, r, x + w - r, y, c); px_spr(&TI, q[0], q[1] + r, r, r, x, y + h - r, c); px_spr(&TI, q[0] + r, q[1] + r, r, r, x + w - r, y + h - r, c);
    px_rect(x + r, y, w - 2 * r, r, c); px_rect(x, y + r, w, h - 2 * r, c); px_rect(x + r, y + h - r, w - 2 * r, r, c);
}
static void bayang(int x, int y, int w, int h, int r) { u32 c = S.tema == GELAP ? 0x40000000 : ALPHA(HEX(0x2A4A6A), 16); kotak(x, y + 1, w, h, r, c); kotak(x, y + 2, w, h, r, c); }
static void kartu(int x, int y, int w, int h, int r, int pil) { bayang(x, y, w, h, r); if (pil) { kotak(x - 2, y - 2, w + 4, h + 4, r + 2, P(C_AC)); kotak(x, y, w, h, r, P(C_SEL)); } else kotak(x, y, w, h, r, P(C_CARD)); }
typedef struct { int ic; const char *t; } Hint;
static u32 pt_bg, pt_ac, pt_mu, pt_kp;                                   /* warna bilah petunjuk; 0 = ikut tema */
static void petunjuk(const Hint *h, int n) {
    u32 ac = pt_bg ? pt_ac : P(C_AC), mu = pt_bg ? pt_mu : P(C_MU), kp = pt_bg ? pt_kp : P(C_CARD); px_rect(0, 254, SW, 18, pt_bg ? pt_bg : P(C_BG2)); int x = 12; static const char *const K[] = {"L", "R", "L R", "START", "SELECT", "ANALOG"};
    for (int i = 0; i < n; i++) {
        if (h[i].ic >= 0) { ikon(h[i].ic, x, 256, ac); x += 17; }
        else if (h[i].ic == -8) { ikon(IC_BAWAH, x, 257, ac); x += 14; }
        else if (h[i].ic <= -9) { px_clip(x, h[i].ic == -9 ? 257 : 263, 12, 7); ikon(IC_BAWAH, x, h[i].ic == -9 ? 260 : 254, ac); px_clip(0, 0, 0, 0); x += 14; }
        else if (h[i].ic == -7) { ikon(IC_KIRI, x, 257, ac); ikon(IC_KANAN, x + 9, 257, ac); x += 21; }
        else { const char *t = K[-h[i].ic - 1]; int w = LB(F_R11, t) + 8; kotak(x, 257, w, 13, 4, kp); TS(F_R11, x + 4, 267, ac, t); x += w + 4; }
        x = TS(F_R11, x, 267, mu, T_(h[i].t)) + 11;
    }
}
enum { H_L = -1, H_R = -2, H_LR = -3, H_ST = -4, H_SE = -5, H_AN = -6, H_KK = -7 };
#define HINT(...) do { static const Hint h_[] = {__VA_ARGS__}; petunjuk(h_, sizeof h_ / sizeof *h_); } while (0)

/* ================= keadaan ================= */
enum { T_BER, T_POP, T_CARI, T_PUS, T_N };
enum { A_HAL, A_PUTAR, A_ANTREAN, A_EQ, A_KETIK, A_OPSI, A_SETEL, A_WIFI, A_PILPL, A_YAKIN, A_TENTANG, A_VIDEO };
static int tab, tum[16], nt; static char pesan[96]; static int tpesan, segar = 3, gerak; static Waktu W; static u32 bingkai;
#define ATAS (nt ? tum[nt - 1] : -1)
static void buka(int a) { if (nt < 16) tum[nt++] = a; segar = 2; }
static void tutup(void) { if (nt) nt--; segar = 2; }
static int terbuka(int a) { for (int i = 0; i < nt; i++) if (tum[i] == a) return 1; return 0; }
static void toast(const char *s) { salin(pesan, sizeof pesan, s); tpesan = 150; segar = 2; }
static const int TIDUR[] = {0, 15, 30, 45, 60, -1}; static int tdr; static u32 tdr_sampai;
static const struct { const char *n, *p; } SG[] = {{"Songs", "Eg-KAQwIARAAGAAgACgAMABqChAEEAUQAxAKEAk%3D"}, {"Videos", "Eg-KAQwIABABGAAgACgAMABqChAEEAUQAxAKEAk%3D"}, {"Albums", "Eg-KAQwIABAAGAEgACgAMABqChAEEAUQAxAKEAk%3D"}, {"Playlists", "Eg-KAQwIABAAGAAgACgBMABqChAEEAUQAxAKEAk%3D"}, {"Artists", "Eg-KAQwIABAAGAAgASgAMABqChAEEAUQAxAKEAk%3D"}};
static int sg, s_tunda; static char kata[100]; static int ltk;              /* ltk: jumlah halaman bertumpuk */
static int lr_atas; static float lr_y; static int as_; static float at_y;
static int hidx(void) { return ltk && terbuka(A_HAL) ? H_TUMPUK + ltk - 1 : tab; }
static int daftar_(const Halaman *h) { return h->lokal || !strncmp(h->id, "VL", 2) || !strncmp(h->id, "MPRE", 4) || !strncmp(h->id, "RD", 2) || !strcmp(h->id, "cari"); }
static int rak_awal(const Halaman *h, int r) { for (int i = 0; i < h->n; i++) if (h->b[i].rak == r) return i; return h->n; }
static int rak_n(const Halaman *h, int r) { int n = 0; for (int i = 0; i < h->n; i++) n += h->b[i].rak == r; return n; }
static void halus(float *a, float t) { float d = t - *a; if (d < .6f && d > -.6f) { *a = t; return; } *a += d * .3f; gerak = 1; }

/* ================= pemutaran ================= */
static Lagu *kini(void) { return nq && qi < nq && P_.id ? &Q[urut[qi]] : 0; }
static u32 nanti; static int n_antre; static char mix_akhir[12];
static int sudah_ulang; static int aq_h, aq_n; static u32 aq_gen;                                /* antrean berasal dari halaman ini; lagu yang menyusul dimuat ikut masuk */
static int aq_masih(void) { return aq_gen && HL[aq_h].gen == aq_gen && (HL[aq_h].tok[0] || HL[aq_h].lanjut || HL[aq_h].n > aq_n); }
static void main_ke(int k, int ms, int jalan) {
    if (!nq) return; if (k < 0) k = 0; if (k >= nq) k = nq - 1; qi = k; Lagu *l = &Q[urut[qi]]; tembolok_pakai(cincang(l->id)); putar_buka(l, ms, jalan); nanti = plat_ms() + 5000; if (!nanti) nanti = 1; n_antre = 1; lr_atas = 0; lr_y = 0; if (S.lirik && terbuka(A_PUTAR)) minta_lirik(); segar = 2;
    if (nq - qi <= 3 && aq_masih()) minta_lanjut(aq_h); else if (nq - qi <= 3 && S.ulang == 0 && mix_st != KJ_JALAN && strcmp(mix_akhir, Q[urut[nq - 1]].id) && wifi_st) { strcpy(mix_akhir, Q[urut[nq - 1]].id); minta_mix(mix_akhir, 0); }   /* antrean hampir habis: sambung dengan lagu serupa */
}
static void aq_susul(void) { if (!aq_gen) return; Halaman *h = &HL[aq_h]; if (h->gen != aq_gen) { aq_gen = 0; return; } for (; aq_n < h->n && nq < MAXQ; aq_n++) if (h->b[aq_n].jenis == B_LAGU) { Q[nq] = h->b[aq_n].l; int k = nq; if (S.acak && nq > qi + 1) { u8 r[2]; plat_acak(r, 2); k = qi + 1 + (r[0] << 8 | r[1]) % (nq - qi); memmove(urut + k + 1, urut + k, (nq - k) * 2); } urut[k] = nq++; n_antre = 1; } }
static void kocok(int dari) { for (int i = nq - 1; i > dari; i--) { u8 r[2]; plat_acak(r, 2); int k = dari + (r[0] << 8 | r[1]) % (i - dari + 1); u16 x = urut[i]; urut[i] = urut[k]; urut[k] = x; } }
static void lihat_putar(void) { if (!terbuka(A_PUTAR)) buka(A_PUTAR); else while (ATAS != A_PUTAR) tutup(); if (S.lirik) minta_lirik(); }
static void putar_satu(const Lagu *l) { Lagu t = *l; Lagu *k = kini(); if (k && !strcmp(k->id, t.id) && !P_.galat) { if (!P_.main) putar_jeda(0); lihat_putar(); return; } aq_gen = 0; Q[0] = t; nq = 1; urut[0] = 0; salin(mix_akhir, 12, t.id); main_ke(0, 0, 1); minta_mix(t.id, 1); lihat_putar(); }
static void putar_daftar(const Halaman *h, int dari, int acak) {
    char id[12] = ""; if (dari >= 0) strcpy(id, h->b[dari].l.id); Lagu *k = kini(); if (k && id[0] && !strcmp(k->id, id) && !P_.galat && !acak) { if (!P_.main) putar_jeda(0); lihat_putar(); return; }
    int n = 0, a = 0; for (int i = 0; i < h->n && n < MAXQ; i++) if (h->b[i].jenis == B_LAGU) { if (i == dari) a = n; Q[n++] = h->b[i].l; } if (!n) { toast(T_("No songs here yet")); return; } nq = n; for (int i = 0; i < n; i++) urut[i] = i; mix_akhir[0] = 0; aq_h = h - HL; aq_n = h->n; aq_gen = h->lokal ? 0 : h->gen; if (acak) S.acak = 1, simpan_setel();
    if (S.acak) { if (dari >= 0) { urut[0] = a; urut[a] = 0; kocok(1); } else kocok(0); a = 0; } main_ke(a, 0, 1); lihat_putar();
}
static void berikut(int d) { if (!nq) return; if (d < 0 && (putar_pos() > 4000 || !qi)) { if (P_.id && !P_.galat) putar_ke(0); else main_ke(qi, 0, 1); segar = 2; return; } if (d > 0 && qi + 1 >= nq) { if (S.ulang == 1 || nq > 1) { if (S.acak) kocok(0); main_ke(0, 0, 1); } else toast(mix_st == KJ_JALAN ? T_("Looking for the next song…") : T_("This is the last song in the queue")); return; } main_ke(qi + d, 0, 1); }
static u32 oto_; static int siap_luring(int dari) { for (int i = dari; i < nq; i++) { if (tembolok_ada(cincang(Q[urut[i]].id))) return i; } return -1; }   /* lagu berikutnya yang bisa diputar tanpa WiFi */
static void habis_(void) { if (TIDUR[tdr] == -1) { tdr = 0; putar_buka(&Q[urut[qi]], 0, 0); toast(T_("Sleep timer finished")); return; } if (S.ulang == 2) { main_ke(qi, 0, 1); return; } if (qi + 1 < nq) { main_ke(qi + 1, 0, 1); return; } if (S.ulang == 1) { if (S.acak) kocok(0); main_ke(0, 0, 1); return; } if (mix_st == KJ_JALAN) return; putar_buka(&Q[urut[qi]], 0, 0); toast(T_("End of queue")); }
static void habis(void) { habis_(); oto_ = P_.main ? P_.id : 0; }
static void cek_luring(void) { if (P_.galat != 3 || !oto_ || oto_ != P_.id) { if (P_.id != oto_) oto_ = 0; return; } int k = siap_luring(qi + 1); oto_ = 0; if (k >= 0) { main_ke(k, 0, 1); toast(T_("No WiFi: skipped to a song on this PSP")); } }   /* hanya untuk lagu yang menyusul sendiri, bukan pilihan pengguna */
static void main_jeda(void) { if (!P_.id) { if (nq) main_ke(qi, awal_ms, 1); else toast(T_("Choose a song first")); awal_ms = 0; return; } if (P_.galat) { main_ke(qi, putar_pos(), 1); return; } putar_jeda(P_.main); if (!P_.main) simpan_antrean(putar_pos()); segar = 2; }
static void lompat(int d) { if (P_.id && !P_.galat) { putar_ke(putar_pos() + d); segar = 2; } }
static void atur_tidur(int k) { tdr = (k + 6) % 6; tdr_sampai = plat_ms() + (TIDUR[tdr] > 0 ? TIDUR[tdr] * 60000u : 0); }
static void ubah_acak(void) { S.acak ^= 1; if (nq) { if (S.acak) kocok(qi + 1); else { int k = urut[qi]; for (int i = 0; i < nq; i++) urut[i] = i; qi = k; } n_antre = 1; } simpan_setel(); toast(S.acak ? T_("Shuffle on") : T_("Shuffle off")); }
static void ubah_ulang(void) { S.ulang = (S.ulang + 1) % 3; simpan_setel(); }
static void sisip(const Lagu *l, int berikutnya) { Lagu t = *l; if (nq >= MAXQ) { toast(T_("The queue is full")); return; } if (!nq) { Q[0] = t; nq = 1; urut[0] = qi = 0; main_ke(0, 0, 1); return; } Q[nq] = t; int k = berikutnya ? qi + 1 : nq; memmove(urut + k + 1, urut + k, (nq - k) * 2); urut[k] = nq++; n_antre = 1; toast(berikutnya ? T_("Plays after this song") : T_("Added to queue")); }
static void buang_antre(int k) { if (k == qi || k < 0 || k >= nq) return; int b = urut[k]; memmove(&Q[b], &Q[b + 1], (nq - b - 1) * sizeof *Q); memmove(urut + k, urut + k + 1, (nq - k - 1) * 2); nq--; for (int i = 0; i < nq; i++) if (urut[i] > b) urut[i]--; if (k < qi) qi--; n_antre = 1; }
static void tukar_suka(const Lagu *l) { int ada = suka(l->id); ubah_suka(l); toast(ada ? T_("Removed from Favorites") : T_("Added to Favorites")); pustaka_susun(); }

/* ================= halaman ================= */
static Halaman *tumpuk(void) { while (ATAS != A_HAL && nt) tutup(); if (ltk >= H_N - H_TUMPUK) { memmove(&HL[H_TUMPUK], &HL[H_TUMPUK + 1], (H_N - H_TUMPUK - 1) * sizeof(Halaman)); for (int i = 0; i < nt; i++) if (tum[i] == A_HAL) { memmove(&tum[i], &tum[i + 1], (--nt - i) * sizeof *tum); break; } ltk--; for (int i = H_TUMPUK; i < H_N - 1; i++) if (HL[i].st == KJ_JALAN) HL[i].st = KJ_GAGAL, HL[i].gen = 0; } Halaman *h = &HL[H_TUMPUK + ltk]; ltk++; buka(A_HAL); return h; }
static void buka_hal(int jenis, const char *idx, const char *param, const char *jd, const char *sub, const char *sn) { static char i[64], p[56], a[96], b[96], c[160]; salin(i, 64, idx); salin(p, 56, param ? param : ""); salin(a, 96, jd ? jd : ""); salin(b, 96, sub ? sub : ""); salin(c, 160, sn ? sn : ""); Halaman *h = tumpuk(); memset(h, 0, offsetof(Halaman, b)); h->jenis = jenis; strcpy(h->id, i); strcpy(h->param, p); strcpy(h->judul, a); strcpy(h->sub, b); strcpy(h->seni, c); minta_halaman(h - HL); }
static void tutup_hal(void) { tutup(); if (ltk) { ltk--; HL[H_TUMPUK + ltk].gen = 0; } }
static void mulai_ketik(int mode);
static void buka_video(void);
static void pilih_butir(Halaman *h, int i) {
    Butir *b = &h->b[i]; switch (b->jenis) { case B_LAGU: if (daftar_(h) && strcmp(h->id, "cari")) putar_daftar(h, i, 0); else { putar_satu(&b->l); if (!strcmp(h->id, "cari") && !strcmp(h->param, SG[1].p)) buka_video(); } break; case B_LOKAL: { u32 no = b->warna; lokal_buka(tumpuk(), no); break; } case B_BUATPL: mulai_ketik(1); break; default: buka_hal(b->jenis, b->idx, b->param, b->l.judul, b->jenis == B_ARTIS ? "" : b->l.artis, b->l.seni); }
}
static void muat_tab(void) { Halaman *h = &HL[tab]; if (tab == T_BER || tab == T_POP) { if (h->st == KJ_DIAM) { strcpy(h->id, tab == T_BER ? "FEmusic_home" : "FEmusic_charts"); minta_halaman(tab); } } else if (tab == T_PUS) { int r = h->rs, p0 = h->rp[0], p1 = h->rp[1]; pustaka_susun(); h->rs = r < h->nrak ? r : 0; for (int i = 0; i < h->nrak; i++) { int m = rak_n(h, i), v = i ? p1 : p0; h->rp[i] = v < m ? v : m - 1; } } }
static void ganti_tab(int d) { tab = (tab + T_N + d) % T_N; muat_tab(); segar = 2; }
static void cari_(void) { Halaman *h = &HL[H_CARI]; if (!kata[0]) return; strcpy(h->id, "cari"); salin(h->judul, 96, kata); strcpy(h->param, SG[sg].p); minta_halaman(H_CARI); }

/* ================= papan ketik ================= */
static const char *const KB[3][4] = {{"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm.,'"}, {"1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM.,'"}, {"1234567890", ":/.?=&_-+#", "@%!$*()[]~", "\"';,<>{}|^"}};
static int kl, kx = 4, ky = 2, kmode; static char ed[100]; static int en; static Lagu pl_lagu;
static void mulai_ketik(int m) { kmode = m; salin(ed, sizeof ed, m ? "" : kata); en = strlen(ed); kl = m ? 1 : 0; kx = 4; ky = 2; buka(A_KETIK); }
static void ketik(int c) { if (en < (kmode ? 38 : (int)sizeof ed - 2)) { ed[en++] = c; ed[en] = 0; if (kl == 1) kl = 0; } }
static void kirim_ketik(void) {
    while (en && ed[en - 1] == ' ') ed[--en] = 0; char *p = ed; while (*p == ' ') p++; if (!*p) return; tutup();
    if (kmode) { u32 no = pl_baru(p); if (!no) { toast(T_("You have reached 20 playlists")); return; } if (kmode == 2) { pl_tambah(no, &pl_lagu); toast(T_("Playlist created, song added")); } else toast(T_("Playlist created")); muat_tab(); if (tab != T_PUS) pustaka_susun(); return; }
    salin(kata, sizeof kata, p); while (nt) { if (ATAS == A_HAL) tutup_hal(); else tutup(); } tab = T_CARI; cari_();
}
/* ================= opsi ================= */
enum { O_BERIKUT, O_ANTRE, O_SUKA, O_PL, O_MIX, O_ARTIS, O_ALBUM, O_KELUAR, O_ACAK, O_ULANG, O_EQ, O_TIDUR, O_BUKA, O_SIMPAN, O_HAPUSPL, O_KUAT, O_VIDEO, O_UNDUH, O_HAPUSUN };
static int os_, no_; static u8 op_[14]; static Butir opb; static int op_hal, op_i, op_layar; static u32 yakin_no;
static void buka_opsi(const Butir *b, int layar, int hal, int i) {
    if (!b) return; opb = *b; op_layar = layar; op_hal = hal; op_i = i; os_ = no_ = 0;
    if (layar) { op_[no_++] = O_VIDEO; op_[no_++] = O_ACAK; op_[no_++] = O_ULANG; op_[no_++] = O_EQ; op_[no_++] = O_KUAT; op_[no_++] = O_TIDUR; }
    if (b->jenis == B_LAGU) { if (!layar) { op_[no_++] = O_BERIKUT; op_[no_++] = O_ANTRE; op_[no_++] = O_SUKA; } op_[no_++] = O_UNDUH; op_[no_++] = O_PL; op_[no_++] = O_MIX; if (b->l.ida[0]) op_[no_++] = O_ARTIS; if (b->l.idb[0]) op_[no_++] = O_ALBUM; if (!layar && hal >= 0 && HL[hal].lokal && HL[hal].lokal != PL_UNDUH) op_[no_++] = O_KELUAR; }
    else if (b->jenis == B_LOKAL) { op_[no_++] = O_BUKA; if (b->warna >= PL_AWAL) op_[no_++] = O_HAPUSPL; if (b->warna == PL_UNDUH && ndl) op_[no_++] = O_HAPUSUN; } else if (b->jenis == B_BUATPL) return; else { op_[no_++] = O_BUKA; if (b->jenis != B_SUASANA) op_[no_++] = O_SIMPAN; } buka(A_OPSI);
}
static void unduh_satu(const Lagu *l) { Lagu t = *l; u32 id = cincang(t.id); int st = unduh_st(id); if (st && st != U_GAGAL) { unduh_hapus(id); toast(T_("Download deleted")); } else { int r = unduh_tambah(&t); pl_simpan(PL_UNDUH, DL, ndl); toast(r ? T_("Added to Downloads") : T_("Downloads are full (250 songs)")); } pustaka_susun(); }
static void unduh_semua(Halaman *h) { int n = 0, p = 0, a = 0; for (int i = 0; i < h->n; i++) if (h->b[i].jenis == B_LAGU) { int r = unduh_tambah(&h->b[i].l); a++; n += r == 1; p |= !r; } if (n) pl_simpan(PL_UNDUH, DL, ndl); char s[96]; if (p) salin(s, 96, T_("Downloads are full (250 songs)")); else if (!a) salin(s, 96, T_("No songs here yet")); else if (!n) salin(s, 96, T_("Already in Downloads")); else snprintf(s, 96, T_("Downloading %d song%s"), n, JM(n)); toast(s); pustaka_susun(); }
static u32 vid_ms; static void buka_video(void) { if (!kini()) return; vid_buka(); vid_ms = plat_ms(); if (!P_.main && !P_.galat) putar_jeda(0); buka(A_VIDEO); }   /* vid_ms: kapan bilah kendali terakhir dimunculkan */
static void u_video(u32 t, u32 r) {
    if (t & (K_O | K_START | K_T)) { vid_tutup(); tutup(); return; } int tampil = plat_ms() - vid_ms < 2600; vid_ms = plat_ms(); if (t & K_X) main_jeda(); if (r & (K_LEFT | A_LEFT)) lompat(-10000); if (r & (K_RIGHT | A_RIGHT)) lompat(10000); if (t & K_L) berikut(-1); if (t & K_R) berikut(1); Lagu *l = kini(); if (l && t & K_S) tukar_suka(l); if (t & K_SELECT && tampil) vid_ms -= 2600;
}
static int pp_; static void u_opsi(u32 t, u32 r) {
    if (t & (K_O | K_T)) { tutup(); return; } if (r & K_UP) os_ = (os_ + no_ - 1) % no_; if (r & K_DOWN) os_ = (os_ + 1) % no_; int o = op_[os_];
    if (o == O_TIDUR) { if (r & (K_LEFT | K_RIGHT) || t & K_X) atur_tidur(tdr + (r & K_LEFT ? -1 : 1)); return; } if (o == O_KUAT) { if (r & (K_LEFT | K_RIGHT) || t & K_X) { S.lantang = (S.lantang + 4 + (r & K_LEFT ? -1 : 1)) % 4; simpan_setel(); } return; } if (o == O_ULANG) { if (r & (K_LEFT | K_RIGHT) || t & K_X) ubah_ulang(); return; } if (o == O_ACAK) { if (r & (K_LEFT | K_RIGHT) || t & K_X) ubah_acak(); return; }
    if (!(t & K_X)) return; Butir b = opb; tutup();
    switch (o) { case O_VIDEO: buka_video(); break; case O_UNDUH: unduh_satu(&b.l); if (op_hal >= 0 && HL[op_hal].lokal == PL_UNDUH) { Halaman *h = &HL[op_hal]; int k = h->kol; lokal_buka(h, PL_UNDUH); h->kol = k < h->n ? k : h->n - 1; } break; case O_HAPUSUN: yakin_no = PL_UNDUH; buka(A_YAKIN); break; case O_BERIKUT: sisip(&b.l, 1); break; case O_ANTRE: sisip(&b.l, 0); break; case O_SUKA: tukar_suka(&b.l); break; case O_PL: pl_lagu = b.l; if (!npl) mulai_ketik(2); else { pp_ = 0; buka(A_PILPL); } break; case O_EQ: buka(A_EQ); break;
    case O_MIX: { Lagu *k = kini(); if (k && !strcmp(k->id, b.l.id)) { Lagu x = *k; aq_gen = 0; Q[0] = x; nq = 1; urut[0] = qi = 0; minta_mix(b.l.id, 1); toast(T_("Preparing a mix from this song")); } else putar_satu(&b.l); break; }
    case O_ARTIS: buka_hal(B_ARTIS, b.l.ida, 0, b.l.artis, "", ""); break; case O_ALBUM: buka_hal(B_ALBUM, b.l.idb, 0, "", b.l.artis, b.l.seni); break;
    case O_KELUAR: { Halaman *h = &HL[op_hal]; u32 no = h->lokal; if (no == PL_SUKA) ubah_suka(&b.l); else { static Lagu l[MAXBT]; int n = 0; for (int i = 0; i < h->n; i++) if (i != op_i) l[n++] = h->b[i].l; pl_simpan(no, l, n); } int k = h->kol; lokal_buka(h, no); h->kol = k < h->n ? k : h->n - 1; pustaka_susun(); toast(T_("Removed")); break; }
    case O_BUKA: pilih_butir(&HL[op_hal], op_i); break; case O_SIMPAN: { int ada = tersimpan(b.idx); ubah_simpan(&b); toast(ada ? T_("Removed from Library") : T_("Saved to Library")); if (tab == T_PUS) muat_tab(); else pustaka_susun(); break; } case O_HAPUSPL: yakin_no = b.warna; buka(A_YAKIN); break; }
}
static void u_pilpl(u32 t, u32 r) { int n = npl + 1; if (t & K_O) { tutup(); return; } if (r & K_UP) pp_ = (pp_ + n - 1) % n; if (r & K_DOWN) pp_ = (pp_ + 1) % n; if (t & K_X) { tutup(); if (pp_ == npl) mulai_ketik(2); else { int k = pl_tambah(PL_[pp_].no, &pl_lagu); char s[96]; snprintf(s, 96, k == 1 ? T_("Added to %s") : k == 2 ? T_("Already in %s") : T_("%s is full"), PL_[pp_].nama); toast(s); pustaka_susun(); } } }
static void u_yakin(u32 t) { if (t & K_O) tutup(); if (t & K_X) { tutup(); if (yakin_no == PL_UNDUH) unduh_kosongkan(); else pl_hapus(yakin_no); muat_tab(); toast(yakin_no == PL_UNDUH ? T_("Downloads deleted") : T_("Playlist deleted")); } }
/* ================= tombol ================= */
static int beda_simpan(void) { int l = unduh_di_kartu(); return S.kartu ? unduh_jumlah(0) - l : l; }   /* unduhan yang tidak berada di simpanan pilihan */
enum { KB_MAIN, KB_ACAK, KB_SIMPAN, KB_UNDUH, KB_PINDAH }; static int kb_daftar(const Halaman *h, int *o) { int n = 0; o[n++] = KB_MAIN; o[n++] = KB_ACAK; if (!h->lokal) o[n++] = KB_SIMPAN; if (h->lokal != PL_UNDUH) o[n++] = KB_UNDUH; else if (plat_kartu() && (unduh_antre_pindah() || beda_simpan())) o[n++] = KB_PINDAH; return n; }
static int kb_;                                                          /* tombol pada kepala daftar: putar, acak, simpan */
static void simpan_hal(Halaman *h) { Butir b; memset(&b, 0, sizeof b); b.jenis = h->jenis; salin(b.idx, 64, h->id); salin(b.l.judul, 96, h->judul); salin(b.l.artis, 72, h->sub); strcpy(b.l.seni, h->seni); int ada = tersimpan(h->id); ubah_simpan(&b); toast(ada ? T_("Removed from Library") : T_("Saved to Library")); pustaka_susun(); }
static void u_hal(int ih, u32 t, u32 r) {
    Halaman *h = &HL[ih]; int at = r & (K_UP | A_UP), bw = r & (K_DOWN | A_DOWN), ki = r & (K_LEFT | A_LEFT), ka = r & (K_RIGHT | A_RIGHT); if (h->st == KJ_GAGAL && !h->n && t & K_X) { minta_halaman(ih); return; }
    if (daftar_(h)) {
        int cari = !strcmp(h->id, "cari"), min = -1; if (at && h->kol > min) h->kol--; if (bw && h->kol < h->n - 1) h->kol++;
        if (h->kol < 0) { if (!cari) { if (ki && kb_) kb_--; int ob[4], nb = kb_daftar(h, ob); if (ka) kb_++; if (kb_ >= nb) kb_ = nb - 1; if (t & K_X) { if (ob[kb_] == KB_SIMPAN) simpan_hal(h); else if (ob[kb_] == KB_UNDUH) unduh_semua(h); else if (ob[kb_] == KB_PINDAH) { if (unduh_antre_pindah()) unduh_pindah_batal(); else unduh_pindah(S.kartu); } else putar_daftar(h, -1, ob[kb_] == KB_ACAK); } } } else if (!cari) { if (ki) h->kol = h->kol > 5 ? h->kol - 5 : 0; if (ka) h->kol = h->kol + 5 < h->n ? h->kol + 5 : h->n - 1; }
        if (h->kol >= 0 && h->n) { if (t & K_X) pilih_butir(h, h->kol); else if (t & K_T && !cari) buka_opsi(&h->b[h->kol], 0, ih, h->kol); } if (h->n && h->kol > h->n - 12) minta_lanjut(ih); return; }
    if (!h->n) return; if (at && h->rs) h->rs--; if (bw) { if (h->rs < h->nrak - 1) h->rs++; else minta_lanjut(ih); } int n = rak_n(h, h->rs); if (ki && h->rp[h->rs]) h->rp[h->rs]--; if (ka && h->rp[h->rs] < n - 1) h->rp[h->rs]++; int i = rak_awal(h, h->rs) + h->rp[h->rs]; if (i >= h->n) return; if (h->rs >= h->nrak - 2) minta_lanjut(ih); if (t & K_X) pilih_butir(h, i); else if (t & K_T) buka_opsi(&h->b[i], 0, ih, i);
}
static void u_putar(u32 t, u32 r) {
    if (t & (K_O | K_START)) { tutup(); return; } if (t & K_X) main_jeda(); if (r & (K_LEFT | A_LEFT)) lompat(-10000); if (r & (K_RIGHT | A_RIGHT)) lompat(10000); if (t & K_L) berikut(-1); if (t & K_R) berikut(1); if (t & (K_UP | A_UP)) { S.lirik ^= 1; simpan_setel(); if (S.lirik) minta_lirik(); }
    if (t & (K_DOWN | A_DOWN)) { as_ = qi; at_y = as_ * 38; buka(A_ANTREAN); } if (t & K_SELECT) ubah_acak(); Lagu *l = kini(); if (l && t & K_S) tukar_suka(l); if (l && t & K_T) { static Butir b; memset(&b, 0, sizeof b); b.l = *l; buka_opsi(&b, 1, -1, 0); }
}
static void u_antrean(u32 t, u32 r) { if (t & K_O) { tutup(); return; } if (!nq) return; if (r & (K_UP | A_UP) && as_) as_--; if (r & (K_DOWN | A_DOWN) && as_ < nq - 1) as_++; if (r & K_LEFT) as_ = as_ > 5 ? as_ - 5 : 0; if (r & K_RIGHT) as_ = as_ + 5 < nq ? as_ + 5 : nq - 1; if (t & K_X) { if (as_ == qi) main_jeda(); else main_ke(as_, 0, 1); } if (t & K_S) { if (as_ == qi) toast(T_("This song is playing")); else { buang_antre(as_); if (as_ >= nq) as_ = nq - 1; } } if (t & K_T) { static Butir b; memset(&b, 0, sizeof b); b.l = Q[urut[as_]]; buka_opsi(&b, 0, -1, 0); } }
static int eb; static void u_eq(u32 t, u32 r) {
    if (t & (K_O | K_X)) { tutup(); simpan_setel(); return; } if (t & (K_L | K_R)) { S.eq = (S.eq + NEQ + (t & K_R ? 1 : -1)) % NEQ; eq_atur(); } if (r & K_LEFT) eb = (eb + 4) % 5; if (r & K_RIGHT) eb = (eb + 1) % 5; if (r & (K_UP | K_DOWN)) { if (S.eq != NEQ - 1) { memcpy(S.pita, EQ_P[S.eq], 5); S.eq = NEQ - 1; } int v = S.pita[eb] + (r & K_UP ? 1 : -1); if (v >= -12 && v <= 12) S.pita[eb] = v; eq_atur(); } if (t & K_S) { S.eq = 0; eq_atur(); }
}
static int mode_foto, foto_t, ss_, st_; enum { M_TEMA, M_BHS, M_MUTU, M_VID, M_EQ, M_KUAT, M_RATA, M_NEG, M_TIDUR, M_WIFI, M_HEMAT, M_KARTU, M_TEMB, M_KOSONG, M_FOTO, M_TTG, M_N }; static int wid_[10], nw, ws; static char wnm[10][40];
static const char *n_simpan(int luar) { int j = plat_kartu_jenis(); return j ? (j == 2) != luar ? T_("M2 card") : T_("Internal storage") : T_("Memory Stick"); }   /* luar: simpanan kedua */
static void u_setel(u32 t, u32 r) {
    if (t & (K_O | K_SELECT)) { tutup(); return; } if (r & K_UP) ss_ = (ss_ + M_N - 1) % M_N; if (r & K_DOWN) ss_ = (ss_ + 1) % M_N; if (r & (K_UP | K_DOWN)) return; int d = r & K_LEFT ? -1 : r & K_RIGHT || t & K_X ? 1 : 0; if (!d) return; int x = t & K_X;
    switch (ss_) { case M_TEMA: S.tema = (S.tema + NTEMA + d) % NTEMA; break; case M_BHS: S.bahasa ^= 1; pustaka_susun(); HL[H_BERANDA].st = HL[H_POPULER].st = KJ_DIAM; s_tunda = 60; break; case M_MUTU: S.mutu ^= 1; toast(T_("Applies from the next song")); break; case M_VID: S.vmutu ^= 1; break; case M_EQ: if (x) { eb = 0; buka(A_EQ); } else { S.eq = (S.eq + NEQ + d) % NEQ; eq_atur(); } break; case M_KUAT: S.lantang = (S.lantang + 4 + d) % 4; break; case M_RATA: S.rata ^= 1; break; case M_NEG: S.negara = (S.negara + NNEG + d) % NNEG; HL[H_BERANDA].st = HL[H_POPULER].st = KJ_DIAM; s_tunda = 60; break; case M_TIDUR: atur_tidur(tdr + d); return;
    case M_WIFI: if (x) { nw = plat_profil(wid_, wnm, 10); if (!nw) toast(T_("No WiFi connection set up on this PSP")); else { ws = 0; buka(A_WIFI); } } return; case M_HEMAT: S.hemat ^= 1; break; case M_KARTU: if (!plat_kartu_jenis()) return; if (!S.kartu && !plat_kartu()) { toast(T_("No M2 card found in this PSP")); return; } S.kartu ^= 1; toast(ndl ? T_("For new downloads. Move the old ones from the Downloads page.") : T_("For new downloads")); break; case M_TEMB: S.temb = (S.temb + 4 + d) % 4; break; case M_KOSONG: if (x) { tembolok_kosongkan(); toast(T_("Cache cleared")); } return; case M_FOTO: mode_foto ^= 1; if (mode_foto) toast(T_("START now saves screenshots")); return; case M_TTG: if (x) buka(A_TENTANG); return; } simpan_setel();
}
static void u_wifi(u32 t, u32 r) { if (t & K_O) { if (pilih_wifi == 1) pilih_wifi = 2; tutup(); return; } if (r & K_UP) ws = (ws + nw - 1) % nw; if (r & K_DOWN) ws = (ws + 1) % nw; if (t & K_X) { S.profil = wid_[ws]; simpan_setel(); if (pilih_wifi == 1) pilih_wifi = 3; else { http_lepas(); plat_wifi_putus(); wifi_st = 0; } tutup(); } }
static void u_ketik(u32 t, u32 r) { if (t & K_O) { tutup(); return; } if (t & K_START) { kirim_ketik(); return; } if (t & K_L) kl = (kl + 1) % 3; if (t & K_R) kl = kl == 2 ? 0 : 2; if (r & K_S && en) { while (en && (ed[--en] & 0xC0) == 0x80) ; ed[en] = 0; } if (r & K_T) ketik(' '); if (r & (K_LEFT | A_LEFT)) kx = (kx + 9) % 10; if (r & (K_RIGHT | A_RIGHT)) kx = (kx + 1) % 10; if (r & (K_UP | A_UP)) ky = (ky + 3) % 4; if (r & (K_DOWN | A_DOWN)) ky = (ky + 1) % 4; if (r & K_X) ketik(KB[kl][ky][kx]); }
static void u_tab(u32 t, u32 r) {
    if (t & K_SELECT) { ss_ = 0; buka(A_SETEL); return; } if (t & (K_L | K_R)) { ganti_tab(t & K_R ? 1 : -1); return; }
    if (tab == T_CARI) { Halaman *h = &HL[H_CARI]; if (t & K_T || (t & K_X && (h->kol < 0 || !h->n) && h->st != KJ_GAGAL)) { mulai_ketik(0); return; } int d = r & (K_LEFT | A_LEFT) ? -1 : r & (K_RIGHT | A_RIGHT) ? 1 : 0; if (d) { sg = (sg + 5 + d) % 5; if (kata[0]) { h->n = 0; h->st = KJ_JALAN; h->gen = 0; s_tunda = 26; } return; } }
    if (t & K_T && !HL[tab].n) { HL[tab].st = KJ_DIAM; muat_tab(); return; } u_hal(tab, t, r);
}
void app_init(void) {
    for (int f = 0; f < F_N; f++) { memset(AS[f], 0xff, sizeof AS[f]); for (int i = 0; i < FO[f].n; i++) { int c = GL[FO[f].g0 + i].cp; if (c >= 32 && c < 127) AS[f][c - 32] = FO[f].g0 + i; } }
    data_muat(); if (S.tema >= NTEMA) S.tema = 0; if (S.negara >= NNEG) S.negara = 0; if (S.eq >= NEQ) S.eq = 0; plat_now(&W); strcpy(HL[H_CARI].id, "cari"); HL[H_CARI].kol = -1; putar_mulai(); kerja_mulai(); kunci(KU_DATA); if (nq) { u32 d = 0; int l = plat_read("data/lanjut.dat", &d, 4) == 4; plat_del("data/lanjut.dat"); if (l) sudah_ulang = 1; if (l && d) { main_ke(qi, awal_ms, 1); lihat_putar(); } else putar_buka(&Q[urut[qi]], awal_ms, 0); awal_ms = 0; } muat_tab(); lepas(KU_DATA);
}
void app_flush(void) { kunci(KU_DATA); if (nq) simpan_antrean(P_.id ? putar_pos() : 0); simpan_setel(); lepas(KU_DATA); }
int app_update(u32 h) {
    static u32 lama; static int tahan, tenaga = -1; static u32 t1; kunci(KU_DATA); bingkai++; u32 ms = plat_ms(); if (berubah) { berubah = 0; segar = 2; aq_susul(); } if (ada_kabar) { ada_kabar = 0; toast(kabar); } if (gerak && segar < 2) segar = 2;
    if (pilih_wifi == 1 && ATAS != A_WIFI) { nw = plat_profil(wid_, wnm, 10); if (nw) { ws = 0; buka(A_WIFI); } else pilih_wifi = 2; } else if (pilih_wifi == 2 && ATAS == A_WIFI) tutup();
    if (s_tunda && !--s_tunda) { if (tab == T_CARI) cari_(); else muat_tab(); segar = 2; } if (P_.akhir) habis(); cek_luring(); if (nanti && (s32)(ms - nanti) >= 0 && (!P_.tunggu || !P_.main || ms - nanti > 15000)) { nanti = 0; Lagu *l = kini(); if (l && P_.main) { riwayat(l); if (tab != T_PUS || nt) pustaka_susun(); } }
    if (ms - t1 >= 1000) { t1 = ms; static int dt; int m = W.mnt; plat_now(&W); if (m != W.mnt || P_.main) segar = 2; if (P_.main || sibuk_jaringan()) plat_bangun();
        { static int mc; static u32 mi; if (P_.id && P_.main && P_.tunggu && P_.id == mi) mc++; else mc = 0, mi = P_.id; if (mc >= 90 && !sudah_ulang && wifi_st == 2) { mc = 0; sudah_ulang = 1; u32 d = 1; plat_write("data/lanjut.dat", &d, 4); toast(T_("Stuck for too long. Restarting Music GO…")); plat_buka_ulang(); } }   /* beku total: sekali saja tiap kali dibuka */
        if (plat_habis_tidur) { static int tg_; int mt = P_.id && ((P_.main && P_.tunggu) || P_.galat >= 3); if (mt || (HL[hidx()].st == KJ_JALAN) || HL[hidx()].st == KJ_GAGAL) tg_++; else tg_ = 0; if (tg_ >= 45 || (tg_ > 3 && P_.galat >= 3)) { plat_habis_tidur = tg_ = 0; u32 d = mt; plat_write("data/lanjut.dat", &d, 4); toast(T_("Restarting Music GO to bring WiFi back…")); plat_buka_ulang(); } }   /* setelah tidur tetap macet */ if (++dt >= 25) { dt = 0; if (P_.main || n_antre) { n_antre = 0; simpan_antrean(putar_pos()); } } if (tdr && TIDUR[tdr] > 0 && P_.main && (s32)(ms - tdr_sampai) >= 0) { tdr = 0; main_jeda(); toast(T_("Sleep timer finished")); } int tg = wifi_st || P_.main || nt || ms < 20000; if (tg != tenaga) { tenaga = tg; plat_tenaga(tg); } }
    if (terbuka(A_PUTAR) && S.lirik && P_.main && lr_st == KJ_OK && bingkai % 6 == 0) segar = segar > 1 ? segar : 1; if ((HL[hidx()].st == KJ_JALAN || (P_.tunggu && P_.main) || wifi_st == 1 || HL[hidx()].lanjut) && bingkai % 6 == 0) segar = segar > 1 ? segar : 1;
    if (terbuka(A_VIDEO)) { static int lb; int b = plat_ms() - vid_ms < 2600 || !P_.main || V_.st != 2; if (vid_baru() || b != lb || (b && bingkai % 12 == 0)) segar = segar > 1 ? segar : 1; lb = b; } else vid_tutup();
    if (h && tenaga != 1) { tenaga = 1; plat_tenaga(1); }
    u32 t = h & ~lama, r = t; if (h == lama && h) { tahan++; if (tahan > 20 && tahan % (tahan > 90 ? 3 : 5) == 0) r = h & (K_UP | K_DOWN | K_LEFT | K_RIGHT | A_UP | A_DOWN | A_LEFT | A_RIGHT | (ATAS == A_KETIK ? K_X | K_S | K_T : 0)); if (r && (ATAS == A_PUTAR || ATAS == A_VIDEO) && tahan % 15) r = 0; } else tahan = 0; lama = h;
    if (mode_foto && t & K_START) { t &= ~K_START; r &= ~K_START; if (!foto_t) { foto_t = 5; tpesan = 0; segar = 2; } } if (foto_t && !--foto_t) toast(plat_foto() ? T_("Saved to PICTURE/MusicGO") : T_("Could not save the screenshot"));
    if (t | r) {
        int a = ATAS; segar = 2; if (t & R_MAIN) main_jeda(); if (t & R_MAJU) berikut(1); if (t & R_MUNDUR) berikut(-1); if (t & K_S && a != A_KETIK && a != A_PUTAR && a != A_ANTREAN && a != A_EQ && a != A_VIDEO) main_jeda();
        if (t & K_START && a != A_KETIK && a != A_PUTAR && a != A_WIFI && a != A_VIDEO) { if (P_.id) lihat_putar(); else if (nq) { main_jeda(); lihat_putar(); } else toast(T_("Choose a song first")); lepas(KU_DATA); return 1; }
        switch (a) { case -1: u_tab(t, r); break; case A_HAL: if (t & K_O) { tutup_hal(); if (!nt) muat_tab(); } else u_hal(hidx(), t, r); break; case A_PUTAR: u_putar(t, r); break; case A_ANTREAN: u_antrean(t, r); break; case A_EQ: u_eq(t, r); break; case A_OPSI: u_opsi(t, r); break; case A_SETEL: u_setel(t, r); break; case A_KETIK: u_ketik(t, r); break; case A_WIFI: u_wifi(t, r); break; case A_PILPL: u_pilpl(t, r); break; case A_YAKIN: u_yakin(t); break; case A_TENTANG: if (t & (K_O | K_X)) tutup(); break; case A_VIDEO: u_video(t, r); break; } }
    if (tpesan && !--tpesan) segar = 2; int g = segar > 0; if (g) segar--; lepas(KU_DATA); return g;
}

/* ================= gambar ================= */
static void jam_(char *o, int s) { if (s < 0) s = 0; if (s >= 3600) sprintf(o, T_("%d:%02d:%02d"), s / 3600, s / 60 % 60, s % 60); else sprintf(o, T_("%d:%02d"), s / 60, s % 60); }
static u32 cerah(u32 c) { int m = 1; for (int i = 0; i < 24; i += 8) { int v = c >> i & 255; if (v > m) m = v; } u32 o = 0xff000000u; for (int i = 0; i < 24; i += 8) o |= (u32)((c >> i & 255) * 240 / m) << i; return o; }   /* warna sampul gelap pun jadi pastel */
static void latar(void) { px_grad(0, 0, SW, SH, P(C_BG), P(C_BG2)); }
static const int IKJ[] = {IC_NADA, IC_PIRING, IC_ANTRE, IC_ORANG, IC_NADA, IC_ANTRE, IC_TAMBAH};
static void ubin(const Butir *b, int x, int y, int z) {                  /* sampul, atau ubin pastel berikon */
    const Lagu *l = &b->l; u32 id = b->jenis == B_LOKAL && !l->seni[0] ? 0 : seni_id(l); if (id) { char u[24]; snprintf(u, 24, "yt:%s", l->id); Seni *s = seni(id, l->seni[0] ? l->seni : u); if (s->st == 2) { px_img(z <= 40 ? s->kc : s->px, z <= 40 ? 32 : 128, x, y, z, z); return; } }
    int k = b->jenis == B_LOKAL ? (b->warna == PL_SUKA ? 3 : b->warna == PL_UNDUH ? 2 : b->warna == PL_RIWAYAT ? 0 : (int)(b->warna % 6)) : (int)(cincang(l->judul) % 6); const u32 *w = PD[k]; kotak(x, y, z, z, z >= 100 ? 11 : z >= 50 ? 8 : 6, b->jenis == B_BUATPL ? P(C_CARD) : S.tema == GELAP ? campur(w[0], P(C_BG), 110) : putih(w[0], 60)); ikon(b->jenis == B_LOKAL ? b->warna == PL_SUKA ? IC_HATIP : b->warna == PL_UNDUH ? IC_UNDUH : b->warna == PL_RIWAYAT ? IC_JAM : IC_ANTRE : IKJ[b->jenis], x + z / 2 - 8, y + z / 2 - 8, b->jenis == B_BUATPL ? P(C_AC) : S.tema == GELAP ? P(C_BG) : w[1]);
}
static void ubin_l(const Lagu *l, int x, int y, int z) { static Butir b; b.jenis = B_LAGU; b.l = *l; ubin(&b, x, y, z); }
static void putaran(int x, int y, u32 c) { for (int i = 0; i < 3; i++) ikon(IC_TITIK, x + i * 9, y, ALPHA(c, (bingkai / 12) % 3 == (u32)i ? 255 : 90)); }
static void kepala(void) {
    const char *const T[T_N] = {T_("Home"), T_("Popular"), T_("Search"), T_("Library")}; static const int I_[T_N] = {IC_RUMAH, IC_TANGGA, IC_CARI, IC_PUSTAKA}; int WX[T_N], lx = 346; for (int i = 0; i < T_N; i++) lx -= WX[i] = LB(F_B13, T[i]) + 20; for (int i = 0; i < T_N; i++) WX[i] += lx / T_N;
    bayang(10, 8, 350, 28, 11); kotak(10, 8, 350, 28, 11, P(C_CARD)); int x = 12; for (int i = 0; i < T_N; i++) { int w = LB(F_B13, T[i]) + 20; if (i == tab) kotak(x, 10, WX[i], 24, 11, P(C_AF)); u32 c = i == tab ? P(C_ON) : P(C_MU); int X = x + (WX[i] - w) / 2; ikon(I_[i], X, 14, c); TS(F_B13, X + 20, 27, c, T[i]); x += WX[i]; }
    char s[40]; snprintf(s, 40, T_("%02d:%02d"), W.jam, W.mnt); kanan(F_P16, 468, 23, P(C_TX), s); const char *const NB[] = {"Jan", "Feb", "Mar", "Apr", T_("May"), "Jun", "Jul", T_("Aug"), "Sep", T_("Oct"), "Nov", T_("Dec")}, *const H_[] = {T_("Sun"), T_("Mon"), T_("Tue"), T_("Wed"), T_("Thu"), T_("Fri"), T_("Sat")};
    if (wifi_st == 1) kanan(F_R11, 468, 37, P(C_AC), T_("Connecting…")); else if (wifi_st == 2) kanan(F_R11, 468, 37, P(C_MU), T_("WiFi on")); else { snprintf(s, 40, "%s, %d %s", H_[(menit2000(W.th, W.bl, W.tg, 0, 0) / 1440 + 6) % 7], W.tg, NB[W.bl - 1]); kanan(F_R11, 468, 37, P(C_MU), s); }
}
static void batang(int x, int y, int w, int h, int f, u32 bg, u32 c) { kotak(x, y, w, h, h / 2, bg); int k = (int)((long long)w * f / 1000); if (k > w) k = w; if (f > 0) { if (k < h) k = h; kotak(x, y, k, h, h / 2, c); } }
#define MINI (P_.id != 0)
static int bawah(void) { return MINI ? 208 : 250; }
static void d_mini(void) {
    Lagu *l = kini(); if (!l) return; int y = 213, g = S.tema == GELAP; bayang(10, y, 460, 36, 11); kotak(10, y, 460, 36, 11, g ? P(C_SEL) : P(C_AF)); u32 on = g ? P(C_TX) : P(C_ON); ubin_l(l, 15, y + 5, 26); kotak(438, y + 5, 26, 26, 11, g ? P(C_AF) : P(C_CARD)); ikon(P_.main ? IC_JEDA : IC_MAIN, 443, y + 10, g ? P(C_ON) : P(C_AC));
    char t[32], a[16], b[16]; if (P_.galat) strcpy(t, T_("failed")); else if (P_.tunggu && P_.main) strcpy(t, T_("loading…")); else { jam_(a, putar_pos() / 1000); jam_(b, P_.dur / 1000); snprintf(t, 32, P_.dur > 0 ? "%s / %s" : "%s", a, b); } int w = LB(F_R11, t); TS(F_R11, 430 - w, y + 15, on, t); tekspot(F_B13, 50, y + 15, on, l->judul, 370 - w); tekspot(F_R11, 50, y + 29, ALPHA(on, 190), l->artis, 226); if (P_.dur > 0) batang(290, y + 23, 140, 5, putar_pos() / (P_.dur / 1000 + 1), g ? P(C_LN) : ALPHA(0xffffff, 150), g ? P(C_AF) : P(C_AC));
}
static void gulir(int x, int y, int h, int n, int muat, int a) { if (n <= muat) return; int z = h * muat / n; if (z < 14) z = 14; kotak(x, y + (h - z) * a / (n - muat), 3, z, 3, P(C_AF)); }
static void kosong(int y, int ic, const char *a, const char *b, const char *c) { kotak(218, y, 44, 44, 11, P(C_AF)); ikon(ic, 232, y + 14, P(C_ON)); tengah(F_P16, 240, y + 68, P(C_TX), a); if (b) tengah(F_R13, 240, y + 88, P(C_MU), b); if (c) tengah(F_R13, 240, y + 105, P(C_MU), c); }
static int memuat(const Halaman *h, int y) { if (h->n) return 0; if (h->st == KJ_GAGAL) kosong(y, IC_WIFI, T_("Could not open the page"), h->gal, T_("Press X to try again")); else if (h->st == KJ_OK) kosong(y, IC_NADA, T_("Empty"), h->lokal ? h->lokal == PL_UNDUH ? T_("Press △ on a song and choose Download.") : T_("Press △ on a song to add it here.") : T_("YouTube Music sent nothing for this page."), 0); else { putaran(228, y + 48, P(C_AC)); tengah(F_R13, 240, y + 76, P(C_MU), wifi_st == 1 ? T_("Connecting to WiFi…") : T_("Loading…")); } return 1; }
#define KW 82
#define KH 126
static void d_rak(Halaman *h, int y0) {                                   /* rak kartu yang digeser ke samping */
    int b = bawah(), H_ = b - y0; float t = h->rs * KH; halus(&h->gy, t); px_clip(0, y0, SW, H_);
    int i = 0; for (int r = 0; r < h->nrak; r++) {
        int n = 0, a = i; while (i < h->n && h->b[i].rak == r) i++, n++; int Y = y0 + r * KH - (int)h->gy; if (Y > b || Y + KH < y0) continue; int p = h->rp[r]; float gx = p * KW - 184; int mx = n * KW - 456; if (gx > mx) gx = mx; if (gx < 0) gx = 0; halus(&h->gx[r], gx); int ak = r == h->rs && ATAS != A_PUTAR; tekspot(F_B13, 14, Y + 13, ak ? P(C_TX) : P(C_MU), h->rak[r], 400);
        for (int k = 0; k < n; k++) { int X = 14 + k * KW - (int)h->gx[r]; if (X > SW || X + 74 < 0) continue; Butir *q = &h->b[a + k]; int pil = ak && k == p, yy = Y + 21;
            if (q->jenis == B_SUASANA) { u32 w = cerah(q->warna); if (pil) kotak(X - 3, yy - 3, 80, 78, 11, P(C_AC)); kotak(X, yy, 74, 72, 8, S.tema == GELAP ? campur(w, P(C_BG), 120) : putih(w, 110)); para(F_R11, X + 7, yy + 16, 64, 14, 4, S.tema == GELAP ? P(C_TX) : HEX(0x1F2A3C), q->l.judul); continue; }
            if (pil) kotak(X - 3, yy - 3, 78, 78, 11, P(C_AC)); else bayang(X, yy, 72, 72, 8); ubin(q, X, yy, 72); if (P_.id && q->jenis == B_LAGU && cincang(q->l.id) == P_.id) { kotak(X + 48, yy + 48, 20, 20, 8, P(C_AF)); ikon(IC_SUARA, X + 50, yy + 50, P(C_ON)); }
            tekspot(F_R11, X, yy + 85, pil ? P(C_TX) : P(C_TX), q->l.judul, 74); tekspot(F_R11, X, yy + 97, P(C_MU), q->l.artis, 74); } }
    px_clip(0, 0, 0, 0); if (h->lanjut) putaran(440, b - 12, P(C_AC));
}
static void d_baris(const Butir *q, int no, int y, int pil, int nomor) {
    const Lagu *l = &q->l; int kn = 454, X = 16, ini = q->jenis == B_LAGU && P_.id && cincang(l->id) == P_.id; kartu(11, y, 451, 34, 8, pil); if (nomor) { char s[12]; sprintf(s, "%d", no); tengah(F_R11, X + 11, y + 21, P(C_MU), s); X += 26; } ubin(q, X, y + 4, 26); X += 34;
    if (ini) { ikon(P_.main ? IC_SUARA : IC_JEDA, kn - 16, y + 9, P(C_AC)); kn -= 22; } else if (l->dur) { char s[16]; jam_(s, l->dur); kanan(F_R11, kn, y + 21, P(C_MU), s); kn -= LB(F_R11, s) + 8; } if (q->jenis == B_LAGU && ndl) { int st = unduh_st(cincang(l->id)); if (st == U_JALAN && un_total > 0) { char s[16]; snprintf(s, 16, "%d%%", (int)((int64_t)un_dapat * 100 / un_total)); kanan(F_B13, kn, y + 21, P(C_AC), s); kn -= LB(F_B13, s) + 8; } else if (st) { ikon(st == U_GAGAL ? IC_SEGAR : IC_UNDUH, kn - 14, y + 9, st == U_SIAP ? P(C_AC) : st == U_GAGAL ? P(C_WR) : ALPHA(P(C_MU), 110)); kn -= 20; } } if (q->jenis == B_LAGU && suka(l->id)) { ikon(IC_HATIP, kn - 14, y + 9, S.tema == GELAP ? P(C_WR) : HEX(0xE2688A)); kn -= 20; } if (q->jenis != B_LAGU) { ikon(IC_KANAN, kn - 6, y + 11, P(C_MU)); kn -= 14; }
    tekspot(F_B13, X, y + 15, ini ? P(C_AC) : P(C_TX), l->judul, kn - X - 6); tekspot(F_R11, X, y + 28, P(C_MU), l->artis, kn - X - 6);
}
static void d_list(Halaman *h, int y, int nomor) { int b = bawah(), H_ = b - y, c = h->kol < 0 ? 0 : h->kol, mx = h->n * 38 - 4 - H_; float t = c * 38 - (H_ - 34) / 2; if (t > mx) t = mx; if (t < 0) t = 0; halus(&h->gy, t); px_clip(0, y - 3, SW, H_ + 3); for (int i = 0; i < h->n; i++) { int Y = y + i * 38 - (int)h->gy; if (Y > b || Y < y - 40) continue; d_baris(&h->b[i], i + 1, Y, i == h->kol && ATAS != A_PUTAR, nomor); } px_clip(0, 0, 0, 0); if (mx > 0) { int z = H_ * H_ / (h->n * 38); if (z < 14) z = 14; kotak(468, y + (int)((H_ - z) * h->gy / mx), 3, z, 3, P(C_AF)); } if (h->lanjut) putaran(440, b - 12, P(C_AC)); }
static void d_hal(Halaman *h) {
    latar(); if (h->jenis == B_SUASANA || (h->jenis == B_ARTIS && !daftar_(h))) { if (h->jenis == B_ARTIS) { static Butir a; a.jenis = B_ARTIS; a.l.id[0] = 0; strcpy(a.l.seni, h->seni); strcpy(a.l.judul, h->judul); ubin(&a, 14, 8, 40); tekspot(F_P16, 64, 26, P(C_TX), h->judul, 400); tekspot(F_R11, 64, 42, P(C_MU), h->sub, 400); if (!memuat(h, 74)) d_rak(h, 54); } else { tekspot(F_P16, 14, 27, P(C_TX), h->judul, 440); if (!memuat(h, 60)) d_rak(h, 38); } return; }
    static Butir a; memset(&a, 0, sizeof a); a.jenis = h->lokal ? B_LOKAL : h->jenis; a.warna = h->lokal; strcpy(a.l.seni, h->seni); strcpy(a.l.judul, h->judul); bayang(14, 8, 60, 60, 8); ubin(&a, 14, 8, 60); tekspot(F_P16, 86, 24, P(C_TX), h->judul[0] ? h->judul : "…", 380); if (h->lokal == PL_UNDUH) { int mb, n = unduh_jumlah(&mb), pi = unduh_antre_pindah(), lu = unduh_di_kartu(); if (lu && !plat_kartu()) snprintf(h->sub, 96, T_("Insert the M2 card to play %d of these songs"), lu); else if (pi && plat_kartu()) snprintf(h->sub, 96, T_("Moving, %d left  ·  %d MB"), pi, mb); else if (n < ndl) snprintf(h->sub, 96, T_("%d of %d ready  ·  %d MB"), n, ndl, mb); else if (plat_kartu_jenis() && (!lu || lu == ndl)) snprintf(h->sub, 96, "%s  ·  %d MB", n_simpan(ndl ? lu > 0 : S.kartu), mb); else snprintf(h->sub, 96, T_("Plays without WiFi  ·  %d MB"), mb); } tekspot(F_R11, 86, 38, P(C_MU), h->sub, 380);
    const char *const N_[] = {T_("Play"), T_("Shuffle"), T_("Save"), "", unduh_antre_pindah() ? T_("Stop moving") : S.kartu == (plat_kartu_jenis() == 1) ? T_("Move to M2") : T_("Move to internal")}; static const u8 IK[] = {IC_MAIN, IC_ACAK, IC_TAMBAH, IC_UNDUH, IC_PUSTAKA}; int ada = !h->lokal && tersimpan(h->id), x = 86, ob[4], nbt = kb_daftar(h, ob); for (int q = 0; q < nbt; q++) { int i = ob[q]; if (i == KB_UNDUH) { int s = h->n > 0; for (int j = 0; j < h->n && s; j++) s = h->b[j].jenis != B_LAGU || unduh_st(cincang(h->b[j].l.id)); if (h->kol < 0 && kb_ == q) kotak(x - 2, 43, 38, 26, 11, P(C_AC)); kotak(x, 45, 34, 22, 11, P(C_CARD)); ikon(s ? IC_CEK : IC_UNDUH, x + 9, 48, P(C_AC)); x += 42; continue; } const char *s = i == 2 && ada ? T_("Saved") : N_[i]; int w = LB(F_B13, s) + 36; if (h->kol < 0 && kb_ == q) kotak(x - 2, 43, w + 4, 26, 11, P(C_AC)); kotak(x, 45, w, 22, 11, i ? P(C_CARD) : P(C_AF)); u32 c = i ? P(C_AC) : P(C_ON); ikon(i == 2 && ada ? IC_CEK : IK[i], x + 8, 48, c); TS(F_B13, x + 27, 61, c, s); x += w + 8; } if (h->n) { char s[24]; sprintf(s, h->tok[0] ? T_("%d+ songs") : T_("%d song%s"), h->n, JM(h->n)); kanan(F_R11, 462, 60, P(C_MU), s); }
    if (!memuat(h, 84)) d_list(h, 77, 1);
}
static void d_cari(void) {
    Halaman *h = &HL[H_CARI]; kartu(11, 44, 126, 24, 8, h->kol < 0); ikon(IC_CARI, 18, 48, P(C_AC)); tekspot(F_R13, 39, 61, kata[0] ? P(C_TX) : P(C_MU), kata[0] ? kata : T_("Title or artist"), 96); int x = 143; for (int i = 0; i < 5; i++) { int w = LB(F_B13, T_(SG[i].n)) + 18; kotak(x, 45, w, 22, 11, i == sg ? P(C_AF) : P(C_CARD)); TS(F_B13, x + 9, 61, i == sg ? P(C_ON) : P(C_MU), T_(SG[i].n)); x += w + 4; }
    if (!kata[0]) { kosong(86, IC_CARI, T_("Search YouTube Music"), T_("Press X to type a song, artist, or album."), 0); return; } if (!h->n && h->st == KJ_OK) { kosong(86, IC_CARI, T_("No results"), T_("Try other words, or another type with ◀ ▶."), 0); return; } if (!memuat(h, 84)) d_list(h, 75, 0);
}
static void d_tab(void) { latar(); if (tab == T_CARI) d_cari(); else if (!memuat(&HL[tab], 74)) d_rak(&HL[tab], 42); kepala(); }
static void d_lirik(int x, int y, int w, int h, u32 tx, u32 mu) {
    if (lr_st != KJ_OK) { Lagu *l = kini(); if (l && strcmp(lr_id, l->id)) minta_lirik(); if (lr_st == KJ_GAGAL) { TS(F_B13, x, y + h / 2 - 4, tx, T_("No lyrics found")); TS(F_R11, x, y + h / 2 + 12, mu, T_("Press ▲ to close the lyrics")); } else { putaran(x, y + h / 2 - 6, tx); TS(F_R11, x + 34, y + h / 2 + 1, mu, T_("Looking for lyrics…")); } return; }
    int p = putar_pos() + 250, k = -1, waktu = LR[0].ms >= 0; if (waktu) { for (int i = 0; i < nlr; i++) if (LR[i].ms <= p) k = i; } else k = P_.dur > 0 ? (int)((long long)putar_pos() * nlr / P_.dur) : 0; int Y = 0, ya = 0; static u8 nb[MAXLR]; static char ukur[12]; if (strcmp(ukur, lr_id)) { strcpy(ukur, lr_id); for (int i = 0; i < nlr; i++) { const char *s = LR[i].t; int n = strlen(s), c = 0; do { int m = muat_brs(F_B13, s, n, w); s += m; n -= m; c++; } while (n > 0 && c < 3); nb[i] = c; } }
    for (int i = 0; i < nlr; i++) { if (i == k) ya = Y + nb[i] * 8; Y += nb[i] * 17 + 7; } float t = ya - h / 2 + 8; if (t < 0) t = 0; halus(&lr_y, t); px_clip(x - 4, y, w + 8, h); Y = y - (int)lr_y;
    for (int i = 0; i < nlr; i++) { int hb = nb[i] * 17 + 7; if (Y + hb > y && Y < y + h) { int d = i - k; if (d < 0) d = -d; u32 c = !waktu ? tx : i == k ? tx : ALPHA(mu, d == 1 ? 200 : d == 2 ? 150 : 100); para(F_B13, x, Y + 13, w, 17, 3, c, LR[i].t); } Y += hb; } px_clip(0, 0, 0, 0);
}
static u32 pl_ac;
static void latar_putar(Lagu *l, u32 *tx, u32 *mu, u32 *pu, u32 *ac, u32 *di) {   /* latar mengikuti warna sampul, selalu dipucatkan supaya teks terbaca */
    char y[24]; snprintf(y, 24, "yt:%s", l->id); u32 id = seni_id(l); Seni *g = seni(id, l->seni[0] ? l->seni : y); int gl = S.tema == GELAP; u32 w0 = g->st == 2 ? g->warna : PD[id % 6][0], w = gl ? w0 : cerah(w0); if (gl) px_grad(0, 0, SW, SH, campur(w, P(C_BG), 190), P(C_BG2)); else { int t = g->st == 2 ? 180 : 90; px_grad(0, 0, SW, SH, putih(w, t + 40 > 232 ? 232 : t + 40), putih(w, t - 24)); }
    *tx = gl ? P(C_TX) : HEX(0x1F2A3C); *mu = gl ? P(C_MU) : HEX(0x4A5468); *pu = gl ? P(C_CARD) : ALPHA(0xffffff, 205); *ac = gl ? P(C_AF) : campur(w0, HEX(0x1F2A3C), 185); *di = gl ? P(C_ON) : 0xffffffff; pt_bg = gl ? P(C_BG2) : putih(w, g->st == 2 ? 140 : 50); pt_ac = gl ? P(C_AC) : *ac; pt_mu = *mu; pt_kp = *pu; pl_ac = *ac;
}
static void d_putar(void) {
    Lagu *l = kini(); if (!l) { latar(); return; } u32 tx, mu, pu, ac, di; latar_putar(l, &tx, &mu, &pu, &ac, &di); char m[96], q[40]; snprintf(m, 96, T_("%02d:%02d"), W.jam, W.mnt); kanan(F_B13, 460, 30, mu, m); int sk = suka(l->id); u32 hc_ = S.tema == GELAP ? P(C_WR) : HEX(0xD8527A);
    if (S.lirik) { bayang(20, 18, 84, 84, 11); ubin_l(l, 20, 18, 84); int y = para(F_B13, 20, 120, 132, 16, 2, tx, l->judul); tekspot(F_R11, 20, y - 1, mu, l->artis, 132); d_lirik(172, 12, 246, 144, tx, mu); if (lr_st == KJ_OK && lr_sumber[0]) kanan(F_R11, 460, 156, ALPHA(mu, 150), lr_sumber); }
    else { bayang(20, 18, 136, 136, 11); ubin_l(l, 20, 18, 136); int y = para(F_P16, 174, 54, 286, 21, 3, tx, l->judul); tekspot(F_B13, 174, y, ac, l->artis, 286); snprintf(m, 96, T_("Song %d of %d"), qi + 1, nq); TS(F_R11, 174, 30, mu, m); }
    if (P_.galat) { const char *const G[] = {"", "", T_("This song's audio cannot be read."), T_("WiFi is not connected. Press X to try again."), ""}; const char *s = P_.galat == 4 ? tahap : P_.galat == 3 && lagu_di_kartu_lepas(P_.id) ? T_("This song is on the M2 card. Insert it, then press X.") : G[P_.galat]; if (S.lirik) tekspot(F_R11, 20, 160, hc_, s, 300); else para(F_R11, 174, 142, 286, 13, 2, S.tema == GELAP ? P(C_WR) : HEX(0x9A2E1E), s); } else if (P_.tunggu && P_.main) { putaran(S.lirik ? 112 : 174, S.lirik ? 90 : 143, ac); if (!S.lirik) TS(F_R11, 206, 150, mu, wifi_st == 1 ? T_("Connecting to WiFi…") : tahap[0] ? tahap : T_("Finding the song on YouTube…")); if (!S.lirik && un_id == P_.id && un_dapat > 0) { snprintf(m, 96, T_("%d KB received  ·  %d KB/s"), un_dapat / 1024, un_laju); TS(F_R11, 206, 163, ALPHA(mu, 170), m); } } else if (0) { TS(F_R11, 0, 0, 0, ""); } else if (!S.lirik && un_id == P_.id && un_total > 0) { snprintf(m, 96, T_("Loaded %d%%"), (int)((long long)un_dapat * 100 / un_total)); TS(F_R11, 174, 150, mu, m); }
    int p = putar_pos(), d = P_.dur, f = d > 0 ? (int)((long long)p * 1000 / d) : 0; if (f > 1000) f = 1000; int bx = 20, bw = 440, by = 168; batang(bx, by, bw, 6, 0, pu, 0); if (un_id == P_.id && un_total > 0) batang(bx, by, bw, 6, (int)((long long)un_dapat * 1000 / un_total), ALPHA(0, 0), ALPHA(ac, 60)); batang(bx, by, bw, 6, f, ALPHA(0, 0), ac); { int k = bx + bw * f / 1000; if (k < bx + 6) k = bx + 6; if (k > bx + bw - 6) k = bx + bw - 6; kotak(k - 6, by - 3, 12, 12, 6, ac); }
    jam_(m, p / 1000); TS(F_R11, bx, 188, mu, m); if (d > 0) { jam_(q, d / 1000); kanan(F_R11, bx + bw, 188, mu, q); }
    kotak(220, 194, 40, 40, 20, ac); ikon(P_.main ? IC_JEDAB : IC_PUTARB, 228, 202, di); ikon(IC_SEBELUM, 174, 202, tx); ikon(IC_SESUDAH, 282, 202, tx); if (S.acak) kotak(130, 202, 26, 24, 8, pu); ikon(IC_ACAK, 135, 206, S.acak ? ac : ALPHA(mu, 150)); if (S.ulang) kotak(324, 202, 26, 24, 8, pu); ikon(S.ulang == 2 ? IC_ULANG1 : IC_ULANG, 329, 206, S.ulang ? ac : ALPHA(mu, 150));
    kotak(20, 202, 34, 24, 11, pu); ikon(sk ? IC_HATIP : IC_HATI, 29, 206, sk ? hc_ : ac); if (S.eq) { kotak(60, 202, 28, 24, 11, pu); ikon(IC_EQ, 66, 206, ac); } if (tdr) { if (TIDUR[tdr] < 0) strcpy(m, T_("End of song")); else { int k = (int)(tdr_sampai - plat_ms()); snprintf(m, 96, T_("%d min"), k > 0 ? k / 60000 + 1 : 0); } int ww = LB(F_R11, m) + 32; kotak(460 - ww, 202, ww, 24, 11, pu); ikon(IC_BULAN, 466 - ww, 206, ac); TS(F_R11, 485 - ww, 218, tx, m); } else { kotak(426, 202, 34, 24, 11, pu); ikon(IC_LIRIK, 435, 206, S.lirik ? ac : ALPHA(mu, 150)); }
}
static void d_antrean(void) {
    latar(); TS(F_P16, 14, 26, P(C_TX), T_("Queue")); char s[60]; snprintf(s, 60, T_("%d song%s%s%s"), nq, JM(nq), S.acak ? T_("  ·  shuffle") : "", S.ulang == 1 ? T_("  ·  repeat all") : S.ulang == 2 ? T_("  ·  repeat one") : ""); kanan(F_R11, 462, 25, P(C_MU), s); int y = 38, H_ = 250 - y, mx = nq * 38 - 4 - H_; float t = as_ * 38 - (H_ - 34) / 2; if (t > mx) t = mx; if (t < 0) t = 0; halus(&at_y, t); px_clip(0, y - 3, SW, H_ + 3); static Butir b; b.jenis = B_LAGU; for (int i = 0; i < nq; i++) { int Y = y + i * 38 - (int)at_y; if (Y > 250 || Y < y - 40) continue; b.l = Q[urut[i]]; d_baris(&b, i + 1, Y, i == as_, 1); } px_clip(0, 0, 0, 0); if (mx > 0) { int z = H_ * H_ / (nq * 38); if (z < 14) z = 14; kotak(468, y + (int)((H_ - z) * at_y / mx), 3, z, 3, P(C_AF)); }
}
static void d_eq(void) {
    latar(); ikon(IC_EQ, 14, 12, P(C_AC)); TS(F_P16, 38, 26, P(C_TX), "Equalizer"); const char *n = T_(EQ_N[S.eq]); int w = LB(F_B13, n) + 74; kotak(466 - w, 10, w, 24, 11, P(C_AF)); TS(F_R11, 474 - w, 26, P(C_ON), "L"); kanan(F_R11, 458, 26, P(C_ON), "R"); tengah(F_B13, 466 - w / 2, 27, P(C_ON), n); kartu(14, 44, 452, 200, 11, 0); const char *const F[] = {"Bass", T_("Warm"), T_("Vocal"), T_("Bright"), "Treble"}, *const Z[] = {"70 Hz", "240 Hz", "900 Hz", T_("3.2 kHz"), T_("10.5 kHz")}; const s8 *g = S.eq < NEQ - 1 ? EQ_P[S.eq] : S.pita; TS(F_R11, 26, 72, P(C_MU), "+12"); TS(F_R11, 26, 134, P(C_MU), "0"); TS(F_R11, 26, 196, P(C_MU), "-12"); px_rect(50, 130, 404, 1, P(C_LN));
    for (int i = 0; i < 5; i++) { int x = 92 + i * 80, y = 130 - g[i] * 62 / 12; if (i == eb) kotak(x - 34, 50, 68, 188, 11, P(C_SEL)); kotak(x - 3, 66, 6, 128, 3, P(C_LN)); if (y < 130) kotak(x - 3, y, 6, 130 - y + 3, 3, P(C_AF)); else kotak(x - 3, 127, 6, y - 127, 3, P(C_AF)); kotak(x - 11, y - 11, 22, 22, 11, P(C_AC)); char s[8]; snprintf(s, 8, "%+d", g[i]); tengah(F_R11, x, y + 4, S.tema == GELAP ? P(C_ON) : 0xffffffff, g[i] ? s : "0"); tengah(F_B13, x, 216, P(C_TX), F[i]); tengah(F_R11, x, 231, P(C_MU), Z[i]); }
}
static void selubung(void) { px_rect(0, 0, SW, SH, S.tema == GELAP ? 0xa0000000u : ALPHA(HEX(0x2A3550), 90)); }
static int panel(int w, int h) { int x = (SW - w) / 2, y = (254 - h) / 2; bayang(x, y + 1, w, h, 11); kotak(x, y, w, h, 11, P(C_CARD)); return y; }
static void nilai(int x, int y, const char *v, int pil) { int w = LB(F_B13, v); if (pil) { ikon(IC_KANAN, x + 6, y - 10, P(C_AC)); ikon(IC_KIRI, x - 12 - w, y - 10, P(C_AC)); } TS(F_B13, x - w, y, P(C_AC), v); }
static const char *n_tidur(char *m) { if (!tdr) strcpy(m, T_("Off")); else if (TIDUR[tdr] < 0) strcpy(m, T_("End of song")); else sprintf(m, T_("%d min"), TIDUR[tdr]); return m; }
static const char *const KN[] = {"Normal", "+3 dB", "+6 dB", "+9 dB"};
static void d_opsi(void) {
    const char *const N_[] = {T_("Play next"), T_("Add to queue"), T_("Add to Favorites"), T_("Add to playlist"), T_("Start a mix from this song"), T_("Go to artist"), T_("Go to album"), T_("Remove from here"), T_("Shuffle"), T_("Repeat"), "Equalizer", T_("Sleep timer"), T_("Open"), T_("Save to Library"), T_("Delete playlist"), T_("Sound booster"), T_("Watch video"), T_("Download"), T_("Delete all downloads")}; static const u8 IK[] = {IC_MAIN, IC_ANTRE, IC_HATI, IC_TAMBAH, IC_NADA, IC_ORANG, IC_PIRING, IC_SAMPAH, IC_ACAK, IC_ULANG, IC_EQ, IC_BULAN, IC_MAIN, IC_PUSTAKA, IC_SAMPAH, IC_SUARA, IC_MAIN, IC_UNDUH, IC_SAMPAH}; const char *const UL[] = {T_("Off"), T_("All"), T_("One song")};
    selubung(); int ust = opb.jenis == B_LAGU ? unduh_st(cincang(opb.l.id)) : 0, bh = no_ > 10 ? 18 : no_ > 9 ? 20 : no_ > 7 ? 22 : 25, y = panel(330, 50 + no_ * bh), x = 75; tekspot(F_B13, x + 16, y + 21, P(C_TX), opb.l.judul, 298); tekspot(F_R11, x + 16, y + 35, P(C_MU), opb.l.artis, 298); for (int i = 0; i < no_; i++) { int Y = y + 42 + i * bh, o = op_[i], me = o == O_HAPUSPL || o == O_KELUAR || o == O_HAPUSUN || (o == O_UNDUH && ust && ust != U_GAGAL); if (i == os_) kotak(x + 8, Y, 314, bh - 1, 8, P(C_SEL)); int sk = o == O_SUKA && suka(opb.l.id); ikon(sk ? IC_HATIP : IK[o], x + 18, Y + bh / 2 - 9, me ? P(C_WR) : i == os_ ? P(C_AC) : P(C_MU)); TS(F_R13, x + 44, Y + bh / 2 + 4, me ? P(C_WR) : P(C_TX), sk ? T_("Remove from Favorites") : o == O_UNDUH && ust ? ust == U_GAGAL ? T_("Try download again") : ust == U_SIAP || ust == U_KARTU ? T_("Delete download") : T_("Cancel download") : o == O_SIMPAN && tersimpan(opb.idx) ? T_("Remove from Library") : N_[o]); char m[24]; if (o == O_TIDUR) nilai(x + 300, Y + bh / 2 + 4, n_tidur(m), i == os_); if (o == O_KUAT) nilai(x + 300, Y + bh / 2 + 4, KN[S.lantang & 3], i == os_); if (o == O_ULANG) nilai(x + 300, Y + bh / 2 + 4, UL[S.ulang], i == os_); if (o == O_ACAK) nilai(x + 300, Y + bh / 2 + 4, S.acak ? T_("Yes") : T_("No"), i == os_); if (o == O_EQ) TS(F_B13, x + 300 - LB(F_B13, T_(EQ_N[S.eq])), Y + bh / 2 + 4, P(C_AC), T_(EQ_N[S.eq])); }
}
static void d_setel(void) {
    const char *const N_[] = {T_("Theme"), T_("Language"), T_("Audio quality"), T_("Video quality"), "Equalizer", T_("Sound booster"), T_("Even out volume between songs"), T_("Country"), T_("Sleep timer"), T_("Choose WiFi"), T_("Turn WiFi off when idle"), T_("Save downloads to"), T_("Song cache limit"), T_("Clear cache"), T_("Screenshot mode"), T_("About Music GO")}; static const u8 IK[] = {IC_TEMA, IC_DUNIA, IC_NADA, IC_KISI, IC_EQ, IC_SUARA, IC_LAJU, IC_DUNIA, IC_BULAN, IC_WIFI, IC_WIFI, IC_PUSTAKA, IC_UNDUH, IC_SAMPAH, IC_KISI, IC_INFO}; const char *const TBN[] = {"100 MB", "300 MB", "700 MB", T_("1.5 GB")};
    selubung(); int mu = 8, y = panel(380, 40 + mu * 24 + 8), x = 50; TS(F_P16, x + 18, y + 26, P(C_TX), T_("Settings")); if (ss_ < st_) st_ = ss_; if (ss_ >= st_ + mu) st_ = ss_ - mu + 1; for (int k = 0; k < mu; k++) { int i = st_ + k, Y = y + 38 + k * 24; if (i == ss_) kotak(x + 8, Y, 360, 23, 8, P(C_SEL)); ikon(IK[i], x + 18, Y + 3, i == ss_ ? P(C_AC) : P(C_MU)); TS(F_R13, x + 44, Y + 16, P(C_TX), N_[i]); const char *v = 0; char m[24];
        switch (i) { case M_TEMA: v = T_(NT_[S.tema]); break; case M_BHS: v = S.bahasa ? "Indonesia" : "English"; break; case M_MUTU: v = S.mutu ? T_("Data saver (48 kbps)") : T_("High (128 kbps)"); break; case M_VID: v = S.vmutu ? T_("240p (heavier)") : T_("144p (smooth)"); break; case M_EQ: v = T_(EQ_N[S.eq]); break; case M_KUAT: v = KN[S.lantang & 3]; break; case M_RATA: v = S.rata ? T_("Yes") : T_("No"); break; case M_NEG: v = T_(NEGARA[S.negara][1]); break; case M_TIDUR: v = n_tidur(m); break; case M_HEMAT: v = S.hemat ? T_("Yes") : T_("No"); break; case M_KARTU: v = n_simpan(S.kartu && plat_kartu_jenis()); break; case M_TEMB: v = TBN[S.temb & 3]; break; case M_KOSONG: snprintf(m, 24, T_("%d MB used"), tembolok_mb()); TS(F_R11, x + 346 - LB(F_R11, m), Y + 15, P(C_MU), m); break; case M_FOTO: v = mode_foto ? T_("Yes") : T_("No"); break; } if (v) nilai(x + 346, Y + 16, v, i == ss_); } gulir(x + 372, y + 38, mu * 24, M_N, mu, st_);
}
static void d_ketik(void) {
    latar(); TS(F_P16, 14, 25, P(C_TX), kmode ? T_("Playlist name") : T_("Search music")); kanan(F_R11, 466, 24, P(C_MU), kmode ? T_("Up to 38 characters") : T_("Song, artist, or album")); kartu(11, 36, 458, 30, 8, 0); const char *s = ed; while (LB(F_R13, s) > 420) utf(&s); int x = en ? TS(F_R13, 22, 56, P(C_TX), s) : 22; if (!en) TS(F_R13, 26, 56, P(C_MU), T_("Type here")); px_rect(x + 1, 43, 2, 17, P(C_AC));
    for (int r = 0; r < 4; r++) for (int i = 0; i < 10; i++) { int X = 11 + i * 46, Y = 76 + r * 34, p = r == ky && i == kx; if (!p) bayang(X, Y, 44, 30, 8); kotak(X, Y, 44, 30, 8, p ? P(C_AC) : r ? P(C_CARD) : P(C_BG2)); char c[2] = {KB[kl][r][i], 0}; tengah(F_B13, X + 22, Y + 20, p ? (S.tema == GELAP ? P(C_ON) : 0xffffffff) : P(C_TX), c); }
    const struct { int ic; const char *t; int w; } Z[] = {{IC_SHIFT, "L", 80}, {IC_SPASI, T_("Space  △"), 190}, {IC_HAPUS, T_("Delete  □"), 100}, {IC_CEK, "START", 82}}; x = 11; for (int i = 0; i < 4; i++) { kotak(x, 214, Z[i].w, 28, 8, i == 3 ? P(C_AF) : P(C_BG2)); int w = LB(F_R11, Z[i].t) + 21, X = x + (Z[i].w - w) / 2; u32 c = i == 3 ? P(C_ON) : P(C_MU); ikon(Z[i].ic, X, 220, c); TS(F_R11, X + 21, 232, c, Z[i].t); x += Z[i].w + 2; }
}
static void d_wifi(void) { selubung(); int y = panel(320, 48 + nw * 26), x = 80; ikon(IC_WIFI, x + 18, y + 11, P(C_AC)); TS(F_P16, x + 42, y + 26, P(C_TX), T_("Choose a WiFi connection")); for (int i = 0; i < nw; i++) { int Y = y + 38 + i * 26; if (i == ws) kotak(x + 8, Y, 304, 25, 8, P(C_SEL)); tekspot(F_R13, x + 20, Y + 17, P(C_TX), wnm[i], 250); if (S.profil == wid_[i]) ikon(IC_CEK, x + 286, Y + 4, P(C_AC)); } }
static void d_pilpl(void) { selubung(); int n = npl + 1, m = n > 7 ? 7 : n, a = pp_ >= m ? pp_ - m + 1 : 0, y = panel(320, 48 + m * 26), x = 80; TS(F_P16, x + 18, y + 26, P(C_TX), T_("Add to playlist")); for (int k = 0; k < m; k++) { int i = a + k, Y = y + 38 + k * 26; if (i == pp_) kotak(x + 8, Y, 304, 25, 8, P(C_SEL)); ikon(i == npl ? IC_TAMBAH : IC_ANTRE, x + 18, Y + 4, P(C_AC)); tekspot(F_R13, x + 42, Y + 17, P(C_TX), i == npl ? T_("Create a new playlist") : PL_[i].nama, 200); if (i < npl) { char s[16]; sprintf(s, T_("%d song%s"), PL_[i].n, JM(PL_[i].n)); kanan(F_R11, x + 302, Y + 16, P(C_MU), s); } } gulir(x + 313, y + 38, m * 26, n, m, a); }
static void d_yakin(void) { selubung(); int y = panel(320, 78); const char *n = ""; for (int i = 0; i < npl; i++) if (PL_[i].no == yakin_no) n = PL_[i].nama; char s[80]; snprintf(s, 80, yakin_no == PL_UNDUH ? T_("Delete all downloads?") : T_("Delete playlist %s?"), n); int k = para(F_B13, 100, y + 28, 284, 17, 2, P(C_TX), s); TS(F_R11, 100, k + 6, P(C_MU), yakin_no == PL_UNDUH ? T_("You can download them again later.") : T_("The songs stay on YouTube.")); }
static void d_tentang(void) { selubung(); int y = panel(384, 216), x = 66; kotak(x, y + 16, 40, 40, 11, P(C_AF)); ikon(IC_NADA, x + 12, y + 28, P(C_ON)); { int X = TS(F_P16, x + 52, y + 34, S.tema == GELAP ? HEX(0xFF7A80) : HEX(0xE0323C), "Music"); TS(F_P16, X + 5, y + 34, P(C_AC), "GO " VERSI); } TS(F_R11, x + 52, y + 50, P(C_MU), T_("YouTube music player for PSP")); y = para(F_R13, x, y + 80, 348, 17, 3, P(C_TX), T_("Developed by Dea Avega Editya with the Claude Opus 5.6 model.")); TS(F_B13, x, y + 1, P(C_AC), "github.com/deavega/music-go"); para(F_R11, x, y + 24, 348, 14, 6, P(C_MU), T_("Unofficial app, not affiliated with YouTube or Google. Inspired by Aeri. Lyrics from LRCLIB and YouTube Music. Libraries: mbedTLS, FFmpeg, Helix AAC, miniz, stb_image, PSPSDK. Fonts: Inter, Poppins, and Noto.")); }
static void d_video(void) {
    px_rect(0, 0, SW, SH, 0xff000000); vid_gambar(); Lagu *l = kini(); if (V_.st == 1 || (V_.st == 2 && P_.tunggu && P_.main)) putaran(SW / 2, 128, 0xffffffff);
    if (V_.st == 3) { tengah(F_P16, SW / 2, 124, 0xffffffff, T_("Video could not be played")); tengah(F_R11, SW / 2, 144, HEX(0xB9BED0), (char *)V_.galat); } else if (V_.st == 1) tengah(F_R11, SW / 2, 156, HEX(0xB9BED0), wifi_st == 1 ? T_("Connecting to WiFi…") : T_("Loading video…"));
    if (P_.main && V_.st == 2 && plat_ms() - vid_ms >= 2600) return; char a[16], b[16]; jam_(a, putar_pos() / 1000); jam_(b, P_.dur / 1000); px_grad(0, 0, SW, 44, 0xC0000000, 0); px_grad(0, 200, SW, 72, 0, 0xE0000000);
    if (l) { tekspot(F_B13, 14, 20, 0xffffffff, l->judul, 380); tekspot(F_R11, 14, 35, HEX(0xC9CDDD), l->artis, 380); } int p = P_.dur > 0 ? (int)((int64_t)putar_pos() * 372 / P_.dur) : 0; if (p > 372) p = 372; TS(F_R11, 14, 247, 0xffffffff, a); kanan(F_R11, 466, 247, 0xffffffff, b); kotak(54, 241, 372, 4, 2, 0x60ffffff); if (p > 3) kotak(54, 241, p, 4, 2, 0xffffffff); kotak(50 + p, 238, 10, 10, 5, 0xffffffff);
    pt_bg = 1; pt_ac = 0xffffffff; pt_mu = HEX(0xC9CDDD); pt_kp = 0x50ffffff; HINT({IC_BX, "pause"}, {H_KK, "10 sec"}, {H_LR, "skip"}, {IC_BS, "like"}, {IC_BO, "close video"}); pt_bg = 0;
}
void app_draw(void) {
    kunci(KU_DATA); huruf_bingkai(); gerak = 0; if (ATAS == A_VIDEO) { d_video(); lepas(KU_DATA); return; } int dasar = -1, a = ATAS; for (int i = 0; i < nt; i++) if (tum[i] <= A_KETIK) dasar = tum[i]; Halaman *h = &HL[hidx()];
    if (dasar < 0) d_tab(); else if (dasar == A_HAL) d_hal(h); else if (dasar == A_PUTAR) d_putar(); else if (dasar == A_ANTREAN) d_antrean(); else if (dasar == A_EQ) d_eq(); else d_ketik(); if (MINI && (dasar < 0 || dasar == A_HAL)) d_mini();
    switch (a) { case A_OPSI: d_opsi(); break; case A_SETEL: d_setel(); break; case A_WIFI: d_wifi(); break; case A_PILPL: d_pilpl(); break; case A_YAKIN: d_yakin(); break; case A_TENTANG: d_tentang(); } if (a != A_PUTAR) pt_bg = 0;
    switch (a) {
    case -1: if (tab == T_CARI) HINT({IC_BX, "select"}, {IC_BT, "type"}, {H_KK, "filter"}, {H_LR, "tab"}, {H_SE, "settings"}); else if (MINI) HINT({IC_BX, "select"}, {IC_BT, "options"}, {IC_BS, "pause"}, {H_ST, "player"}, {H_LR, "tab"}, {H_SE, "settings"}); else HINT({IC_BX, "select"}, {IC_BT, "options"}, {H_LR, "tab"}, {H_SE, "settings"}); break;
    case A_HAL: if (MINI) HINT({IC_BX, "play"}, {IC_BT, "options"}, {IC_BS, "pause"}, {H_ST, "player"}, {IC_BO, "back"}); else HINT({IC_BX, "play"}, {IC_BT, "options"}, {IC_BO, "back"}); break;
    case A_PUTAR: HINT({IC_BX, "pause"}, {H_LR, "skip"}, {IC_BS, "like"}, {-9, "lyrics"}, {-10, "queue"}, {H_SE, "shuffle"}, {IC_BT, "options"}); break; case A_ANTREAN: HINT({IC_BX, "play"}, {IC_BS, "remove"}, {IC_BT, "options"}, {IC_BO, "back"}); break; case A_EQ: HINT({H_LR, "preset"}, {H_KK, "band"}, {-8, "adjust"}, {IC_BS, "flat"}, {IC_BO, "done"}); break;
    case A_KETIK: if (kmode) HINT({IC_BX, "type"}, {H_L, "capitals, symbols"}, {H_ST, "save"}, {IC_BO, "cancel"}); else HINT({IC_BX, "type"}, {H_L, "capitals, symbols"}, {H_ST, "search"}, {IC_BO, "cancel"}); break; case A_YAKIN: HINT({IC_BX, "yes, delete"}, {IC_BO, "cancel"}); break; case A_SETEL: HINT({H_KK, "change"}, {IC_BX, "select"}, {IC_BO, "done"}); break; case A_TENTANG: HINT({IC_BO, "close"}); break; default: HINT({IC_BX, "select"}, {IC_BO, "cancel"}); }
    if (tpesan) { int w = LB(F_B13, pesan) + 28; if (w > 440) w = 440; int x = (SW - w) / 2, y = MINI && dasar < A_PUTAR ? 178 : 216; if (dasar == A_PUTAR) y = 5; bayang(x, y, w, 28, 11); kotak(x, y, w, 28, 11, S.tema == GELAP ? P(C_AF) : HEX(0x2A3550)); tekspot(F_B13, x + 14, y + 18, S.tema == GELAP ? P(C_ON) : 0xffffffff, pesan, w - 26); } lepas(KU_DATA);
}
#ifdef UJI
void uji_ketik(const char *s) { for (; *s; s++) ketik(*s == '_' ? ' ' : *s); segar = 2; }
#endif
