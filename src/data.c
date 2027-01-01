/* Penyimpanan: setelan, antrean, favorit, playlist buatan sendiri, dan album atau playlist yang disimpan */
#include "data.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#define MG 0x314F474Du
Setel S; Lagu Q[MAXQ]; u16 urut[MAXQ]; int nq, qi, awal_ms; Lagu FV[MAXBT]; int nfv; Lagu DL[MAXBT]; int ndl; Pl PL_[MAXPL]; int npl; Butir SV[MAXSV]; int nsv; Halaman HL[H_N];
void salin(char *o, int cap, const char *s) { int n = strlen(s); if (n >= cap) { n = cap - 1; while (n > 0 && (s[n] & 0xC0) == 0x80) n--; } memmove(o, s, n); o[n] = 0; }
u32 cincang(const char *s) { u32 h = 2166136261u; while (*s) h = (h ^ (u8)*s++) * 16777619u; return h ? h : 1; }
static int hari(int y, int m, int d) { y -= m <= 2; int e = y / 400, a = y - e * 400, t = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return e * 146097 + a * 365 + a / 4 - a / 100 + t - 730425; }   /* 2000-01-01 = 0 */
u32 menit2000(int y, int b, int d, int j, int m) { int h = hari(y, b, d); return h < 0 ? 0 : (u32)h * 1440 + j * 60 + m; }
void dari_menit(u32 m, int *th, int *bl, int *tg, int *jam, int *mnt) { *jam = m % 1440 / 60; *mnt = m % 60; int z = m / 1440 + 730425, e = z / 146097, a = z - e * 146097, y = (a - a / 1460 + a / 36524 - a / 146096) / 365, d = a - (365 * y + y / 4 - y / 100), p = (5 * d + 2) / 153; *tg = d - (153 * p + 2) / 5 + 1; *bl = p + (p < 10 ? 3 : -9); *th = y + e * 400 + (*bl <= 2); }
u32 sekarang(void) { Waktu w; plat_now(&w); int t = (int)menit2000(w.th, w.bl, w.tg, w.jam, w.mnt) - plat_zona(); return t > 0 ? t : 0; }
u32 baca_tanggal(const char *s) { static const char B[] = "JanFebMarAprMayJunJulAugSepOctNovDec"; int d, y, j, m; char b[4]; const char *k = strchr(s, ','); if (sscanf(k ? k + 1 : s, " %d %3s %d %d:%d", &d, b, &y, &j, &m) != 5) return 0; const char *q = strstr(B, b); return q ? menit2000(y, (q - B) / 3 + 1, d, j, m) : 0; }   /* kepala Date dari server */
/* ----- berkas: kepala {magik, ukuran rekaman, jumlah, tambahan} lalu rekaman ----- */
typedef struct { u32 m, z, n, x; } Kp;
static int tulis(const char *nm, const void *p, int z, int n, u32 x) { u8 *b = malloc(sizeof(Kp) + z * n); if (!b) return 0; *(Kp *)b = (Kp){MG, z, n, x}; memcpy(b + sizeof(Kp), p, z * n); int r = plat_write(nm, b, sizeof(Kp) + z * n); free(b); return r; }
static int baca(const char *nm, void *p, int z, int maks, u32 *x) { int u = sizeof(Kp) + z * maks; u8 *b = malloc(u); if (!b) return 0; int r = plat_read(nm, b, u), n = 0; Kp *k = (Kp *)b; if (r >= (int)sizeof *k && k->m == MG && (int)k->z == z && (int)k->n <= maks && r >= (int)(sizeof *k + z * k->n)) { memcpy(p, k + 1, z * k->n); n = k->n; if (x) *x = k->x; } free(b); return n; }
int simpan_setel(void) { return tulis("data/setelan.dat", &S, sizeof S, 1, 0); }
int simpan_antrean(int ms) { return tulis("data/antrean.dat", Q, sizeof *Q, nq, ms) & tulis("data/urutan.dat", urut, 2, nq, qi); }
static void nama_pl(char *o, u32 no) { sprintf(o, "data/daftar%u.dat", (unsigned)no); }
int pl_muat(u32 no, Lagu *l, int m) { char a[40]; nama_pl(a, no); return baca(a, l, sizeof *l, m, 0); }
static void simpan_pl(void) { tulis("data/playlist.dat", PL_, sizeof *PL_, npl, 0); }
int pl_simpan(u32 no, const Lagu *l, int n) { char a[40]; nama_pl(a, no); for (int i = 0; i < npl; i++) if (PL_[i].no == no) { PL_[i].n = n; PL_[i].seni[0] = 0; if (n) { if (l[0].seni[0]) strcpy(PL_[i].seni, l[0].seni); else snprintf(PL_[i].seni, 20, "yt:%s", l[0].id); } simpan_pl(); } return tulis(a, l, sizeof *l, n, 0); }
u32 pl_baru(const char *nm) { if (npl >= MAXPL) return 0; u32 no = PL_AWAL; for (int i = 0; i < npl; i++) if (PL_[i].no >= no) no = PL_[i].no + 1; memset(&PL_[npl], 0, sizeof *PL_); PL_[npl].no = no; salin(PL_[npl++].nama, 40, nm); simpan_pl(); return no; }
void pl_hapus(u32 no) { for (int i = 0; i < npl; i++) if (PL_[i].no == no) { char a[40]; nama_pl(a, no); plat_del(a); memmove(&PL_[i], &PL_[i + 1], (--npl - i) * sizeof *PL_); simpan_pl(); return; } }
int pl_tambah(u32 no, const Lagu *l) { Lagu *b = malloc(sizeof(Lagu) * MAXBT); if (!b) return 0; int n = pl_muat(no, b, MAXBT), r = 1; for (int i = 0; i < n; i++) if (!strcmp(b[i].id, l->id)) r = 2; if (n >= MAXBT) r = 0; if (r == 1) { b[n++] = *l; pl_simpan(no, b, n); } free(b); return r; }
int suka(const char *id) { for (int i = 0; i < nfv; i++) if (!strcmp(FV[i].id, id)) return 1; return 0; }
void ubah_suka(const Lagu *l) { Lagu t = *l; for (int i = 0; i < nfv; i++) if (!strcmp(FV[i].id, t.id)) { memmove(&FV[i], &FV[i + 1], (--nfv - i) * sizeof *FV); pl_simpan(PL_SUKA, FV, nfv); return; } if (nfv >= MAXBT) nfv--; memmove(FV + 1, FV, nfv * sizeof *FV); FV[0] = t; nfv++; pl_simpan(PL_SUKA, FV, nfv); }
#define NRW 60
static Lagu RW[NRW]; static int nrw;
void riwayat(const Lagu *l) { Lagu t = *l; int k = nrw < NRW ? nrw : NRW - 1; for (int i = 0; i < nrw; i++) if (!strcmp(RW[i].id, t.id)) { k = i; break; } memmove(RW + 1, RW, k * sizeof *RW); RW[0] = t; if (k == nrw) nrw++; pl_simpan(PL_RIWAYAT, RW, nrw); }
int tersimpan(const char *x) { for (int i = 0; i < nsv; i++) if (!strcmp(SV[i].idx, x)) return 1; return 0; }
void ubah_simpan(const Butir *b) { Butir t = *b; for (int i = 0; i < nsv; i++) if (!strcmp(SV[i].idx, t.idx)) { memmove(&SV[i], &SV[i + 1], (--nsv - i) * sizeof *SV); goto x; } if (nsv >= MAXSV) nsv--; memmove(SV + 1, SV, nsv * sizeof *SV); SV[0] = t; nsv++; x: tulis("data/simpanan.dat", SV, sizeof *SV, nsv, 0); }
static void tb(Halaman *h, int j, int rak, const char *jd, const char *kt, const char *sn, u32 w) { if (h->n >= MAXBT) return; Butir *b = &h->b[h->n++]; memset(b, 0, sizeof *b); b->jenis = j; b->rak = rak; b->warna = w; b->no = h->n - 1; salin(b->l.judul, 96, jd); salin(b->l.artis, 72, kt); salin(b->l.seni, 160, sn); }
void pustaka_susun(void) {
    Halaman *h = &HL[H_PUSTAKA]; h->st = KJ_OK; h->n = 0; h->nrak = 1; h->gen++; strcpy(h->rak[0], T_("My collection")); char k[40]; sprintf(k, T_("%d song%s"), nfv, JM(nfv)); tb(h, B_LOKAL, 0, T_("Favorites"), k, "", PL_SUKA); sprintf(k, T_("%d song%s"), ndl, JM(ndl)); tb(h, B_LOKAL, 0, T_("Downloads"), k, "", PL_UNDUH); sprintf(k, T_("%d song%s"), nrw, JM(nrw)); tb(h, B_LOKAL, 0, T_("Recent"), k, "", PL_RIWAYAT);
    for (int i = 0; i < npl; i++) { sprintf(k, T_("%d song%s"), PL_[i].n, JM(PL_[i].n)); tb(h, B_LOKAL, 0, PL_[i].nama, k, PL_[i].seni, PL_[i].no); } if (npl < MAXPL) tb(h, B_BUATPL, 0, T_("New playlist"), "", "", 0);
    if (nsv) { strcpy(h->rak[1], T_("Saved albums and playlists")); h->nrak = 2; for (int i = 0; i < nsv && h->n < MAXBT; i++) { h->b[h->n] = SV[i]; h->b[h->n].rak = 1; h->b[h->n].no = h->n; h->n++; } }
}
void lokal_buka(Halaman *h, u32 no) {
    memset(h, 0, offsetof(Halaman, b)); h->gen = plat_ms() | 1; h->st = KJ_OK; h->lokal = no; h->nrak = 1; h->kol = 0; static Lagu t[MAXBT]; int n = no == PL_SUKA ? nfv : no == PL_RIWAYAT ? nrw : no == PL_UNDUH ? ndl : pl_muat(no, t, MAXBT); const Lagu *a = no == PL_SUKA ? FV : no == PL_RIWAYAT ? RW : no == PL_UNDUH ? DL : t; strcpy(h->judul, no == PL_SUKA ? T_("Favorites") : no == PL_UNDUH ? T_("Downloads") : T_("Recent")); for (int i = 0; i < npl; i++) if (PL_[i].no == no) strcpy(h->judul, PL_[i].nama), strcpy(h->seni, PL_[i].seni);
    for (int i = 0; i < n; i++) { Butir *b = &h->b[i]; memset(b, 0, sizeof *b); b->no = i; b->l = a[i]; } h->n = n; sprintf(h->sub, T_("%d song%s"), n, JM(n));
}
void data_muat(void) {
    plat_mkdir("data"); plat_mkdir("tembolok"); plat_mkdir("data/sampul"); if (!baca("data/setelan.dat", &S, sizeof S, 1, 0)) S = (Setel){.magik = MG, .negara = 3, .rata = 1, .hemat = 1, .temb = 1, .profil = -1};
    u32 x = 0; nq = baca("data/antrean.dat", Q, sizeof *Q, MAXQ, &x); awal_ms = x; x = 0; if (baca("data/urutan.dat", urut, 2, MAXQ, &x) != nq) { for (int i = 0; i < nq; i++) urut[i] = i; x = 0; } for (int i = 0; i < nq; i++) if (urut[i] >= nq) urut[i] = 0; qi = (int)x < nq ? (int)x : 0;
    nfv = pl_muat(PL_SUKA, FV, MAXBT); ndl = pl_muat(PL_UNDUH, DL, MAXBT); nrw = pl_muat(PL_RIWAYAT, RW, NRW); npl = baca("data/playlist.dat", PL_, sizeof *PL_, MAXPL, 0); nsv = baca("data/simpanan.dat", SV, sizeof *SV, MAXSV, 0); pustaka_susun();
}
