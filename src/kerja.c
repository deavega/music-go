/* Tiga utas latar: A halaman, mix, dan lirik; B alamat suara dan unduhan; C sampul */
#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_SIMD
#define STBI_NO_THREAD_LOCALS
#define STBI_MAX_DIMENSIONS 700
#define STB_IMAGE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../lib/stb_image.h"
#pragma GCC diagnostic pop

const char *const NEGARA[][2] = {{"id", "Indonesia"}, {"my", "Malaysia"}, {"sg", "Singapore"}, {"us", "United States"}, {"gb", "United Kingdom"}, {"au", "Australia"}, {"nl", "Netherlands"}, {"jp", "Japan"}, {"kr", "South Korea"}, {"in", "India"}, {"sa", "Saudi Arabia"}}; const int NNEG = 11;
volatile int pilih_wifi, wifi_st, ada_kabar, berubah; char kabar[96], tahap[56]; int un_dapat, un_total, un_laju; u32 un_id; volatile int mix_st; Brs LR[MAXLR]; int nlr, lr_st; char lr_id[12], lr_sumber[32];
void kabari(const char *s) { salin(kabar, sizeof kabar, s); ada_kabar = 1; }
/* ================= WiFi ================= */
static volatile int batalA, batalB, kerjaA, kerjaB, kerjaC;
int siap_wifi(volatile int *batal, char *g, int m) {
    terpakai = plat_ms(); if (plat_wifi_siap()) { wifi_st = 2; return 1; } kunci(KU_WIFI); int ok = plat_wifi_siap(); if (!ok) {
        int id[10], n = plat_profil(id, (char (*)[40])(char [10][40]){{0}}, 10), k = S.profil, ada = 0; for (int i = 0; i < n; i++) ada |= id[i] == k;
        if (!n) snprintf(g, m, "%s", T_("No WiFi connection set up on this PSP"));
        else { if (!ada) { if (n == 1) k = id[0]; else { pilih_wifi = 1; berubah = 1; while (pilih_wifi == 1 && !(batal && *batal)) plat_tidur(50); k = pilih_wifi == 3 ? S.profil : -1; pilih_wifi = 0; berubah = 1; if (k < 0) snprintf(g, m, "%s", T_("No WiFi connection chosen")); } }
            if (k > 0) { wifi_st = 1; berubah = 1; http_lepas(); ok = plat_wifi(k, batal, g, m); } } wifi_st = ok ? 2 : 0; berubah = 1; }
    lepas(KU_WIFI); terpakai = plat_ms(); return ok;
}
/* ================= A ================= */
static volatile u32 t_hal; static volatile int t_dulu, sedang_h = -1;   /* halaman yang menunggu, satu bit tiap halaman */
static volatile int t_lanjut = -1, t_mix, t_lirik; static char mix_id[12]; static int mix_ganti;
static void selesai_hal(int i, u32 gen, int ok, const char *g) { kunci(KU_DATA); Halaman *h = &HL[i]; if (h->gen == gen) { if (ok || h->n) h->st = KJ_OK; else { h->st = KJ_GAGAL; salin(h->gal, sizeof h->gal, g); } h->lanjut = 0; berubah = 1; } lepas(KU_DATA); }
static void kerja_mix(void) {
    static Lagu t[60]; char g[72] = "", id[12]; strcpy(id, mix_id); int gn = mix_ganti, n = siap_wifi(0, g, 72) ? yt_mix(id, t, 60, 0, g) : -1; kunci(KU_DATA);
    if (n > 0 && !strcmp(id, mix_id)) { if (gn) { int k = nq ? urut[qi] : 0; Lagu l = Q[k]; if (!strcmp(l.id, id)) { Q[0] = l; nq = 1; urut[0] = qi = 0; } }
        for (int i = 0; i < n; i++) { int ada = 0; for (int k = 0; k < nq && !ada; k++) ada = !strcmp(Q[k].id, t[i].id); if (ada) continue; if (nq >= MAXQ) { int b = urut[0]; if (!qi) break; memmove(&Q[b], &Q[b + 1], (--nq - b) * sizeof *Q); memmove(urut, urut + 1, nq * 2); for (int k = 0; k < nq; k++) if (urut[k] > b) urut[k]--; qi--; } Q[nq] = t[i]; urut[nq] = nq; nq++; }
        if (S.acak) for (int i = nq - 1; i > qi + 1; i--) { u8 r[2]; plat_acak(r, 2); int k = qi + 1 + (r[0] << 8 | r[1]) % (i - qi); u16 x = urut[i]; urut[i] = urut[k]; urut[k] = x; } }
    mix_st = n > 0 ? KJ_OK : KJ_GAGAL; if (n <= 0 && g[0]) kabari(g); berubah = 1; lepas(KU_DATA);
}
static void kerja_lirik(void) {
    static Lagu l; static Brs b[MAXLR]; char g[72], sb[32] = ""; kunci(KU_DATA); int ada = nq > 0; if (ada) { l = Q[urut[qi]]; strcpy(lr_id, l.id); nlr = 0; lr_st = KJ_JALAN; } lepas(KU_DATA); if (!ada) return; int n = siap_wifi(0, g, 72) ? yt_lirik(&l, b, MAXLR, sb) : 0;
    kunci(KU_DATA); if (!strcmp(lr_id, l.id)) { memcpy(LR, b, sizeof *b * n); nlr = n; strcpy(lr_sumber, sb); lr_st = n ? KJ_OK : KJ_GAGAL; berubah = 1; } lepas(KU_DATA);
}
static void utasA(void) {
    for (;;) { kunci(KU_DATA); int h = -1, l = -1, m = 0, r = 0; if (t_hal) { h = t_dulu; if (!(t_hal >> h & 1)) for (h = 0; !(t_hal >> h & 1);) h++; t_hal &= ~(1u << h); } sedang_h = h; if (h < 0) { if (t_mix) { m = 1; t_mix = 0; } else if (t_lanjut >= 0) { l = t_lanjut; t_lanjut = -1; } else if (t_lirik) { r = 1; t_lirik = 0; } } kerjaA = h >= 0 || l >= 0 || m || r; batalA = 0; u32 gen = h >= 0 ? HL[h].gen : l >= 0 ? HL[l].gen : 0; lepas(KU_DATA);
        if (!kerjaA) { plat_tidur(50); if (S.hemat && !kerjaB && !kerjaC && plat_wifi_siap() && plat_ms() - terpakai > 60000) { kunci(KU_WIFI); if (!kerjaB && !kerjaC) { http_lepas(); plat_wifi_putus(); wifi_st = 0; berubah = 1; } lepas(KU_WIFI); } if (wifi_st == 2 && !plat_wifi_siap()) { wifi_st = 0; berubah = 1; } continue; }
        char g[72] = ""; if (h >= 0) { int ok = siap_wifi(0, g, 72) && (batalA || yt_halaman(&HL[h], gen, &batalA, g)); kunci(KU_DATA); int geser = batalA && HL[h].gen == gen; if (geser && HL[h].n) HL[h].gen = 0x40000000u + plat_ms(); if (geser) { HL[h].n = HL[h].nrak = 0; HL[h].tok[0] = 0; HL[h].st = KJ_JALAN; t_hal |= 1u << h; } lepas(KU_DATA); if (!geser) selesai_hal(h, gen, ok, g); }   /* tergeser halaman lain: diulang sesudahnya */ else if (l >= 0) { int ok = siap_wifi(0, g, 72) && yt_lanjut(&HL[l], gen, &batalA, g); selesai_hal(l, gen, ok, g); } else if (m) kerja_mix(); else kerja_lirik(); terpakai = plat_ms(); kerjaA = 0; }
}
/* dipanggil antarmuka, KU_DATA sudah dipegang */
void minta_halaman(int i) { static u32 g; Halaman *h = &HL[i]; h->gen = ++g; h->st = KJ_JALAN; h->n = h->nrak = h->atas = h->rs = h->lanjut = 0; h->kol = 0; h->tok[0] = h->gal[0] = 0; h->gy = 0; memset(h->rp, 0, sizeof h->rp); memset(h->gx, 0, sizeof h->gx); t_hal |= 1u << i; t_dulu = i; batalA = 1; }
void minta_lanjut(int i) { Halaman *h = &HL[i]; if (h->lanjut || !h->tok[0] || h->st != KJ_OK || h->n >= MAXBT) return; h->lanjut = 1; t_lanjut = i; }
void minta_mix(const char *id, int ganti) { strcpy(mix_id, id); mix_ganti = ganti; mix_st = KJ_JALAN; t_mix = 1; }
void minta_lirik(void) { if (!nq || !strcmp(lr_id, Q[urut[qi]].id)) return; nlr = 0; lr_st = KJ_JALAN; t_lirik = 1; }
int sibuk_jaringan(void) { return kerjaA || kerjaB || t_hal || t_mix; }
/* ================= tembolok lagu ================= */
static u32 gagal_id[4]; static int gagal_n[4];
#define MTB 500
typedef struct { u32 id, byte, pakai; } Tb; static struct { u32 n; Tb t[MTB]; } tbk; static u32 tbj; static const int TBM[] = {100, 300, 700, 1500};
#define TB_LUAR (1u << 31)                                                 /* dua bit teratas Tb.byte: ada di simpanan kedua; harus dipindah ke simpanan satunya */
#define TB_PINDAH (1u << 30)
#define TB_B(t) ((t)->byte & (TB_PINDAH - 1))
static int dl_luar, dl_pindah, dl_kt = -1;
static int dl_kotor = 1, dl_k, dl_siap, dl_mb, ndg; static u32 dg[MAXBT]; static volatile int dl_mau, smp_i; volatile u32 luring;   /* dg: unduhan yang gagal sampai dicoba lagi; dl_mau: pengguna baru saja meminta, WiFi boleh dinyalakan */
static int di_dl(u32 id) { for (int i = 0; i < ndl; i++) if (cincang(DL[i].id) == id) return i; return -1; }
static Tb *tb_cari(u32 id) { for (u32 i = 0; i < tbk.n; i++) if (tbk.t[i].id == id) return &tbk.t[i]; return 0; }
static void dl_hitung(void) { int kt = plat_kartu() != 0; if (!dl_kotor && kt == dl_kt) return; dl_kotor = 0; dl_kt = kt; dl_luar = dl_pindah = 0; dl_k = -1; dl_siap = 0; unsigned long long s = 0; for (int i = 0; i < ndl; i++) { u32 id = cincang(DL[i].id); Tb *t = tb_cari(id); if (t) { dl_luar += t->byte >> 31; dl_pindah += t->byte >> 30 & 1; if (kt || !(t->byte & TB_LUAR)) dl_siap++; s += TB_B(t); continue; } int g = 0; for (int j = 0; j < ndg; j++) g |= dg[j] == id; if (!g && dl_k < 0) dl_k = i; } dl_mb = (int)(s >> 20); }
int tembolok_mb(void) { unsigned long long s = 0; for (u32 i = 0; i < tbk.n; i++) if (di_dl(tbk.t[i].id) < 0) s += TB_B(&tbk.t[i]); return (int)(s >> 20); }
static u32 idq(int k) { return k >= 0 && k < nq ? cincang(Q[urut[k]].id) : 0; }
static void tb_simpan(void) { plat_write("data/tembolok.dat", &tbk, 4 + tbk.n * sizeof(Tb)); }
static void tb_pangkas(int mb) { while (tbk.n && (tembolok_mb() > mb || tbk.n >= MTB)) { int k = -1; for (u32 i = 0; i < tbk.n; i++) if (tbk.t[i].id != P_.id && tbk.t[i].id != idq(qi + 1) && di_dl(tbk.t[i].id) < 0 && (k < 0 || tbk.t[i].pakai < tbk.t[k].pakai)) k = i; if (k < 0) break; bk_buang(tbk.t[k].id); tbk.t[k] = tbk.t[--tbk.n]; } }
static void tb_catat(u32 id, u32 byte) { for (u32 i = 0; i < tbk.n; i++) if (tbk.t[i].id == id) { tbk.t[i].pakai = ++tbj; if (byte) tbk.t[i].byte = byte; tb_simpan(); return; } if (!byte) return; dl_kotor = 1; tb_pangkas(TBM[S.temb & 3]); tbk.t[tbk.n++] = (Tb){id, byte, ++tbj}; tb_simpan(); }
void tembolok_pakai(u32 id) { tb_catat(id, 0); for (int i = 0; i < 4; i++) if (gagal_id[i] == id) gagal_n[i] = 0; }
void tembolok_kosongkan(void) { tb_pangkas(0); tb_simpan(); }
/* ----- unduhan ----- */
int lagu_di_kartu_lepas(u32 id) { Tb *t = tb_cari(id); return t && t->byte & TB_LUAR && !plat_kartu(); }
int tembolok_ada(u32 id) { return tb_cari(id) != 0 && !lagu_di_kartu_lepas(id); }
int unduh_di_kartu(void) { dl_hitung(); return dl_luar; } int unduh_antre_pindah(void) { dl_hitung(); return dl_pindah; }
static int pd_minta; void unduh_pindah_batal(void) { for (u32 i = 0; i < tbk.n; i++) tbk.t[i].byte &= ~TB_PINDAH; tb_simpan(); dl_kotor = 1; pd_minta = 0; }
int unduh_pindah(int ke) { int n = 0; pd_minta = 1; for (int i = 0; i < ndl; i++) { Tb *t = tb_cari(cincang(DL[i].id)); if (!t) continue; if ((int)(t->byte >> 31) != ke) { t->byte |= TB_PINDAH; n++; } else t->byte &= ~TB_PINDAH; } tb_simpan(); dl_kotor = 1; return n; }   /* ke 1 = simpanan kedua */
static void tb_tandai(u32 id) { Tb *t = tb_cari(id); if (t && S.kartu && plat_kartu_jenis() && !(t->byte & TB_LUAR)) { t->byte |= TB_PINDAH; tb_simpan(); } dl_kotor = 1; }   /* unduhan baru mengikuti setelan */
int unduh_st(u32 id) { int k = di_dl(id); if (k < 0) return U_TIDAK; if (tb_cari(id)) return lagu_di_kartu_lepas(id) ? U_KARTU : U_SIAP; if (un_id == id) return U_JALAN; for (int i = 0; i < ndg; i++) if (dg[i] == id) return U_GAGAL; return U_TUNGGU; }
int unduh_jumlah(int *mb) { dl_hitung(); if (mb) *mb = dl_mb; return dl_siap; }
static void dg_buang(u32 id) { for (int i = 0; i < ndg; i++) if (dg[i] == id) dg[i--] = dg[--ndg]; }
int unduh_tambah(const Lagu *l) { u32 id = cincang(l->id); int st = unduh_st(id); dl_kotor = dl_mau = 1; luring = 0; if (st == U_GAGAL) { dg_buang(id); return 1; } if (st) return 2; if (ndl >= MAXBT) return 0; DL[ndl++] = *l; smp_i = 0; tb_tandai(id); return 1; }   /* 1 masuk, 2 sudah ada, 0 penuh; pemanggil menyimpan daftarnya */
static void berkas_hapus(u32 id) { if (un_id == id && id != P_.id) batalB = 1; if (id == P_.id) return; Tb *t = tb_cari(id); bk_buang(id); if (t) { *t = tbk.t[--tbk.n]; tb_simpan(); } }   /* yang sedang diputar tetap ada sebagai tembolok biasa */
void unduh_hapus(u32 id) { int k = di_dl(id); if (k < 0) return; memmove(&DL[k], &DL[k + 1], (--ndl - k) * sizeof *DL); pl_simpan(PL_UNDUH, DL, ndl); dg_buang(id); berkas_hapus(id); dl_kotor = 1; }
void unduh_kosongkan(void) { int n = ndl; ndl = ndg = 0; pl_simpan(PL_UNDUH, DL, 0); for (int i = 0; i < n; i++) berkas_hapus(cincang(DL[i].id)); dl_kotor = 1; }   /* DL masih berisi walau ndl 0 */
static void yatim(const char *n) { char *e, a[60]; u32 id = strtoul(n, &e, 16); if (e != n + 8) return; int ada = 0; for (u32 i = 0; i < tbk.n; i++) ada |= tbk.t[i].id == id && !(tbk.t[i].byte & TB_LUAR); if (!ada || !strcmp(e, ".bagian")) { snprintf(a, 60, "tembolok/%.40s", n); plat_del(a); } }
static u32 *sid; static int nsid; static void s_yatim(const char *n) { u32 id = strtoul(n, 0, 16); for (int i = 0; i < nsid; i++) if (sid[i] == id) return; char a[60]; snprintf(a, 60, "data/sampul/%.40s", n); plat_del(a); }
/* ================= B: alamat suara dan unduhan ================= */
static Lagu lu; static Alir al; static Http hb; static Pisah ps; static u32 ut, ulj; static int ulb, gagal_u, geser_; static u32 da_id; static int da_byte, da_itag, da_n;          /* unduhan langsung yang bisa disambung dari byte terakhir */
static char js_[2400]; static int jsn = 0; static void catat_s(const char *f, const char *a, int b, int c) { if (jsn > 2200) { memmove(js_, js_ + 1000, jsn - 1000); jsn -= 1000; } jsn += snprintf(js_ + jsn, 24, "%u.%u ", (unsigned)(plat_ms() / 1000), (unsigned)(plat_ms() / 100 % 10)); int n = snprintf(js_ + jsn, 160, f, a, b, c); jsn += n > 159 ? 159 : n; jsn += snprintf(js_ + jsn, 4, "\r\n"); plat_write("data/suara.txt", js_, jsn); }   /* jejak tiap langkah, untuk melacak lagu yang tidak mau dimuat */
static int tanpa_wifi(void) { return luring && !plat_wifi_siap() && (s32)(luring - plat_ms()) > 0; }
static u32 target_q(int *k) { if (!P_.id || !nq) return 0; u32 a = idq(qi); if (a != P_.id) return 0; for (int i = 0; i < 2; i++) { if (i && tanpa_wifi()) break; int q = qi + i; if (i && S.ulang == 2) break; if (i && q >= nq) { if (S.ulang == 1) q = 0; else break; } u32 id = idq(q); int g = 0; for (int x = 0; x < 4; x++) if (gagal_id[x] == id) g = gagal_n[x]; if (g > (i ? 0 : 2)) continue; if (!bk_ada(id)) { *k = q; return id; } if (!i && !P_.main) break; } return 0; }
static u32 target(int *k) { u32 id = target_q(k); if (id) return id; dl_hitung(); if (dl_k < 0 || (!plat_wifi_siap() && (!dl_mau || tanpa_wifi()))) return 0; *k = -1 - dl_k; return cincang(DL[dl_k].id); }   /* k < 0: unduhan, dikerjakan kalau pemutar tidak butuh apa-apa */
static volatile u32 pd_id; static int pd_gagal, pd_kt;
static int nluar_(void) { int n = 0; for (u32 i = 0; i < tbk.n; i++) n += tbk.t[i].byte >> 31; return n; }
static void k_yatim(const char *n) { char *e, a[60]; u32 id = strtoul(n, &e, 16); if (e != n + 8 || *e != '.') return; Tb *t = tb_cari(id); if (!strcmp(e, ".tmp") || !strcmp(e, ".ix-") || (nluar_() && !(t && t->byte & TB_LUAR))) { const char *d = plat_kartu(); if (d) { snprintf(a, 60, "%s%.20s", d, n); plat_del(a); } } }   /* lagu yang dihapus selagi kartunya dilepas */ static int pd_terus(void) { int k; kunci(KU_DATA); Tb *t = tb_cari(pd_id); int r = t && t->byte & TB_PINDAH && !target_q(&k); lepas(KU_DATA); return r && plat_kartu(); }
static int pindahkan(void) {                                              /* satu lagu; 1 = ada yang dikerjakan */
    int ke = 0, mb = 0; u32 id = 0; const char *kt = plat_kartu(); if (!kt) { pd_kt = 0; return 0; } if (!pd_kt) { char d[40]; salin(d, sizeof d, kt); d[strlen(d) - 1] = 0; kunci(KU_DATA); plat_list(d, k_yatim); pd_kt = 1; lepas(KU_DATA); } kunci(KU_DATA); for (u32 i = 0; i < tbk.n; i++) if (tbk.t[i].byte & TB_PINDAH) { id = tbk.t[i].id; ke = !(tbk.t[i].byte & TB_LUAR); mb = TB_B(&tbk.t[i]) >> 20; break; } lepas(KU_DATA); if (!id) return 0;
    pd_id = id; int sisa = ke ? plat_kartu_sisa() : plat_sisa_mb(), penuh = sisa >= 0 && sisa < mb + 3, r = penuh ? 0 : bk_pindah(id, ke, pd_terus); if (!r && !penuh && !plat_kartu()) r = -1;
    kunci(KU_DATA); Tb *t = tb_cari(id); if (r == 1) { pd_gagal = 0; if (t) { t->byte = TB_B(t) | (ke ? TB_LUAR : 0); tb_simpan(); dl_kotor = 1; int ada = 0; for (u32 i = 0; i < tbk.n; i++) ada |= tbk.t[i].byte & TB_PINDAH; dl_hitung(); if (!ada && pd_minta) pd_minta = 0, kabari(T_("Songs moved")); } }
    else if (!r && (penuh || ++pd_gagal > 3)) { pd_gagal = 0; for (u32 i = 0; i < tbk.n; i++) if ((tbk.t[i].byte & TB_LUAR ? 0 : 1) == ke) tbk.t[i].byte &= ~TB_PINDAH; tb_simpan(); dl_kotor = 1; pd_minta = 0; kabari(penuh ? T_("Not enough space: the remaining songs stay where they are") : T_("Some songs could not be moved")); }
    berubah = 1; if (!t && r == 1) bk_buang(id); lepas(KU_DATA); if (!r) plat_tidur(400); return 1;
}
static int masih(void) { u32 t = plat_ms(); terpakai = t; if (t - ut > 300) { ut = t; int k; kunci(KU_DATA); if (target(&k) != cincang(lu.id)) batalB = 1; if (t - ulj > 1500) { un_laju = (int)((long long)(un_dapat - ulb) * 1000 / (t - ulj)) / 1024; ulb = un_dapat; ulj = t; } lepas(KU_DATA); berubah = 2; } return batalB; }
static int b_kep(Http *h) { return h->status != 200 && h->status != 206; }
static u32 lb_t; static int lb_g, lb_n, lambat;                          /* penjaga kecepatan: di bawah 6 KB/dtk selama 8 detik = minta server lain, paling banyak tiga kali tiap lagu */
static int b_dash(Http *h, const u8 *p, int n) { (void)h; int r = pisah_suap(&ps, p, n); if (r < 0) { gagal_u = r; return 1; } geser_ += n; un_dapat = geser_; u32 w = plat_ms() - lb_t; if (w > 8000) { if (geser_ - lb_g < (int)(w * 6) && lb_n < 3) { lb_n++; lambat = 1; return 1; } lb_t += w; lb_g = geser_; } return masih(); }
/* alamat langsung: berkas diminta per potong; 1 selesai, 0 ditolak di tengah jalan, -1 batal atau jaringan putus */
static int lewat_dash(u32 id, char *g) {
    gagal_u = 0; int smb = da_id == id && da_byte == al.byte && da_itag == al.itag && geser_ > 0 && ps.siap && bk_jumlah(id) == da_n; if (!smb) { geser_ = 0; pisah_mulai(&ps, id, bk_jumlah(id)); } da_id = id; da_byte = al.byte; da_itag = al.itag; un_total = al.byte; un_dapat = geser_; int putus_ = 0; ulb = geser_; ulj = plat_ms(); if (al.byte <= 0 || al.byte > 400 << 20) return 0;
    while (geser_ < al.byte) { int b = geser_ + (geser_ ? 1 << 20 : 1 << 18) - 1, awal = geser_; if (b >= al.byte) b = al.byte - 1; memset(&hb, 0, sizeof hb); snprintf(hb.url, sizeof hb.url, "%s&range=%d-%d", al.url, geser_, b); hb.ua = al.ua; hb.jalur = 2; hb.sabar = 9000; hb.batal = &batalB; hb.kepala = b_kep; hb.isi = b_dash; lb_t = plat_ms(); lb_g = geser_; lambat = 0; int r = http_get(&hb); da_n = bk_jumlah(id); if (batalB) return -1; if (lambat) { snprintf(g, 72, "%s", T_("The audio server is too slow")); return -1; }
        if (gagal_u) { da_id = 0; snprintf(g, 72, "%s", gagal_u == -2 ? T_("Cannot write to storage") : T_("Audio format not recognised")); return gagal_u == -2 ? -2 : 0; } if (r > 0 && r != 200 && r != 206) { snprintf(g, 72, T_("The audio server refused (%d)"), r); return 0; } if (geser_ == awal || r < 0) { if (r < 0) salin(g, 72, hb.galat); if (++putus_ > 2) return -1; plat_tidur(500); } else if (geser_ > awal) putus_ = 0; }
    return 1;
}
/* HLS: daftar potongan pendek berisi ADTS */
#define HF "data/hls.tmp"
static int hf = -1, hn_; static int s_file(Http *h, const u8 *p, int n) { (void)h; terpakai = plat_ms(); if (fl_tulis(hf, hn_, p, n) != n) return 1; hn_ += n; return hn_ > 6 << 20 || batalB; }
static int ambil_teks(const char *u, char *g) { hn_ = 0; plat_del(HF); if ((hf = fl_buka(HF, 1)) < 0) return 0; memset(&hb, 0, sizeof hb); salin(hb.url, sizeof hb.url, u); hb.ua = al.ua; hb.gzip = 1; hb.jalur = 2; hb.sabar = 9000; hb.batal = &batalB; hb.kepala = b_kep; hb.isi = s_file; int r = http_get(&hb); if (r != 200) { if (r > 0) snprintf(g, 72, T_("Segment list refused (%d)"), r); else salin(g, 72, hb.galat); fl_tutup(hf); hf = -1; return 0; } return 1; }
static int brs_file(int *pos, char *o, int m) { int r = fl_baca(hf, *pos, o, m - 1); if (r < 0) return -2; if (!r) return -1; o[r] = 0; char *e = memchr(o, '\n', r); if (!e) { if (r == m - 1) { *pos += r; return 0; } *pos += r; return r; } *e = 0; *pos += e - o + 1; if (e > o && e[-1] == '\r') e[-1] = 0; return strlen(o); }
static struct { int st, n, id3; u8 b[8200]; } hs;                         /* perakit bingkai ADTS */
static int b_hls(Http *h, const u8 *p, int n) {
    (void)h; un_dapat += n; while (n > 0) { if (hs.id3 > 0) { int k = n < hs.id3 ? n : hs.id3; hs.id3 -= k; p += k; n -= k; continue; } int k = sizeof hs.b - hs.n; if (k > n) k = n; memcpy(hs.b + hs.n, p, k); hs.n += k; p += k; n -= k; int o = 0;
        for (;;) { int s = hs.n - o, l; u8 *b = hs.b + o; if (s < 10) break; if (!memcmp(b, "ID3", 3)) { int z = 10 + ((b[6] & 127) << 21 | (b[7] & 127) << 14 | (b[8] & 127) << 7 | (b[9] & 127)); if (z <= s) o += z; else { hs.id3 = z - s; o = hs.n; } continue; }
            int hz; if (!(l = adts_kepala(b, s, &hz))) { o++; continue; } if (l > s) break; if (!ps.siap) { ps.siap = 1; ps.hz = hz; if (!bk_mulai(ps.id, hz, (b[2] & 1) << 2 | b[3] >> 6, hz <= 24000)) { gagal_u = -2; return 1; } } if (ps.lewati > 0) ps.lewati--; else if (!bk_bingkai(ps.id, b, l, 1)) { gagal_u = -2; return 1; } o += l; }
        memmove(hs.b, hs.b + o, hs.n - o); hs.n -= o; } return masih();
}
static int lewat_hls(u32 id, char *g) {
    static char br[3000], u[2800]; int p = 0, bagus = 0; da_id = 0; if (!al.hls[0] || !ambil_teks(al.hls, g)) return batalB ? -1 : 0; const char *grp = S.mutu ? "GROUP-ID=\"233\"" : "GROUP-ID=\"234\""; u[0] = 0; int k;
    while ((k = brs_file(&p, br, sizeof br)) >= 0) if (!strncmp(br, "#EXT-X-MEDIA:", 13) && strstr(br, "TYPE=AUDIO")) { char *q = strstr(br, "URI=\""); int nl = (strstr(br, grp) ? 4 : 1) + (strstr(br, "DEFAULT=YES") ? 1 : 0) + (strstr(br, "original") ? 2 : 0); if (q && nl > bagus) { bagus = nl; char *e = strchr(q + 5, '"'); if (e) { *e = 0; salin(u, sizeof u, q + 5); } } }
    fl_tutup(hf); hf = -1; if (!u[0]) { strcpy(g, T_("No audio stream for this song")); return 0; } if (!ambil_teks(u, g)) return batalB ? -1 : 0;
    /* lanjut dari bingkai yang sudah ada, kalau alamat langsung sempat berjalan */
    int punya = bk_jumlah(id), hz = ps.siap ? ps.hz : 0; pisah_mulai(&ps, id, 0); if (punya && hz) { ps.siap = 1; ps.hz = hz; } else punya = 0; double t = 0, dr = 0, tot = 0; int r = 0, putus_ = 0, mulai = !punya, n = 0; double mau = punya ? (double)punya * 1024 / hz : 0; p = 0; while (brs_file(&p, br, sizeof br) >= 0) if (!strncmp(br, "#EXTINF:", 8)) tot += atof(br + 8); un_total = 0; un_dapat = 0; ulb = 0; ulj = plat_ms(); p = 0;
    while ((k = brs_file(&p, br, sizeof br)) >= 0) {
        if (!strncmp(br, "#EXTINF:", 8)) { dr = atof(br + 8); continue; } if (!k || br[0] == '#') continue; if (!mulai) { if (t + dr <= mau + .01) { t += dr; continue; } mulai = 1; ps.lewati = punya - (int)(t * hz / 1024 + .5); if (ps.lewati < 0) ps.lewati = 0; }
        for (;;) { int aw = bk_jumlah(id), lw = ps.lewati; memset(&hb, 0, sizeof hb); salin(hb.url, sizeof hb.url, br); hb.ua = al.ua; hb.jalur = 2; hb.sabar = 9000; hb.batal = &batalB; hb.kepala = b_kep; hb.isi = b_hls; hs.n = hs.id3 = 0; gagal_u = 0; r = http_get(&hb); if (batalB) { r = -1; goto x; } if (gagal_u) { strcpy(g, T_("Cannot write to storage")); r = -2; goto x; } if (r == 200) { putus_ = 0; break; }
            if (r > 0) { snprintf(g, 72, T_("Audio segment refused (%d)"), r); r = 0; goto x; } salin(g, 72, hb.galat); if (++putus_ > 4) { r = -1; goto x; } ps.lewati = lw + bk_jumlah(id) - aw; plat_tidur(600); }
        t += dr; n++; if (n == 2 && tot > 0) { un_total = 0; } if (tot > 0 && t > 0) un_total = (int)((double)un_dapat * tot / t); }
    r = k == -2 ? -1 : n > 0;
x: fl_tutup(hf); hf = -1; plat_del(HF); return r;
}
static void utasB(void) {
    for (;;) {
        kunci(KU_DATA); int k = 0; u32 id = target_q(&k); lepas(KU_DATA); if (!id && pindahkan()) continue;      /* dipindah dulu sebelum mengunduh lagi, supaya memori dalam tidak penuh */
        kunci(KU_DATA); k = 0; id = target(&k); if (id) lu = k < 0 ? DL[-1 - k] : Q[urut[k]]; kerjaB = !!id; un_id = id; if (!id) un_laju = 0; int utama = id && id == P_.id; lepas(KU_DATA); if (!id) { static int hangat; if (hangat < 2 && plat_wifi_siap() && HL[H_BERANDA].st != KJ_JALAN) { hangat++; batalB = 0; yt_nklien(); yt_hangat(&batalB); } plat_tidur(70); continue; }
        char g[72] = ""; batalB = 0; ut = plat_ms(); un_total = un_dapat = 0; int ok = 0, r = -1; if (!siap_wifi(0, g, 72)) { kunci(KU_DATA); kabari(g); if (utama && P_.id == id) { P_.galat = 3; P_.main = 0; } kerjaB = 0; luring = (plat_ms() + 300000) | 1; if (k < 0) dl_mau = 0; berubah = 1; lepas(KU_DATA); if (!utama) { plat_tidur(3000); } else while (P_.galat == 3 && P_.id == id) plat_tidur(60); continue; }
        lb_n = 0; catat_s("LAGU %s %d dari %d", lu.id, k + 1, nq);
        for (int kl = 0, ul = 0; kl < yt_nklien() && !batalB && !ok;) {   /* jalur utama dicoba sampai empat kali dengan jawaban baru sebelum pindah jalur */
            salin(tahap, sizeof tahap, !kl && !ul ? T_("Finding the song on YouTube…") : T_("Trying another route…")); u32 t0 = plat_ms(); int a = yt_alir(lu.id, kl, &al, &batalB, g); if (batalB) break;
            if (a <= 0) { catat_s(a < 0 ? "%s jaringan (%d ms)" : "%s tidak memberi alamat (%d ms)", yt_nama(kl), plat_ms() - t0, 0); catat_s("  %s", g, 0, 0); r = a; if (a < 0) { if (++ul > 2 || !plat_wifi_siap()) break; plat_tidur(400); } else { kl++; ul = 0; } continue; }
            catat_s(al.dibatasi ? "%s ok %d ms, DIBATASI, itag %d" : "%s ok %d ms, itag %d", yt_nama(kl), plat_ms() - t0, al.itag); kunci(KU_DATA); if (utama && P_.id == id && al.dur > 0) P_.dur = al.dur; lepas(KU_DATA); int akhir_ = kl ? ul >= 1 : ul >= 3; r = 0;
            if (al.dibatasi && !akhir_) { yt_tamu_baru(); ul++; continue; }                  /* minta jawaban lain yang tidak dibatasi */
            if (al.url[0]) { salin(tahap, sizeof tahap, T_("Loading audio…")); t0 = plat_ms(); int g0 = geser_; g[0] = 0; r = lewat_dash(id, g); catat_s("  langsung: hasil %s%d, %d KB", r < 0 ? "-" : "", r < 0 ? -r : r, (geser_ - (geser_ > g0 ? g0 : 0)) / 1024); catat_s("  %s dalam %d ms", g[0] ? g : "done", plat_ms() - t0, 0); if (r == 1) { ok = 1; break; } if (r == -2 || batalB) break; if (!akhir_) { yt_tamu_baru(); ul++; continue; } }
            if (al.hls[0]) { salin(tahap, sizeof tahap, T_("Loading audio by the backup route…")); t0 = plat_ms(); r = lewat_hls(id, g); catat_s("  potongan: hasil %s%d (%d ms)", r < 0 ? "-" : "", r < 0 ? -r : r, plat_ms() - t0); if (r == 1) { ok = 1; break; } if (r == -2 || batalB) break; }
            if (r < 0 && !plat_wifi_siap()) break; kl++; ul = 0; }
        if (ok) { bk_selesai(id, 1, al.dur, al.db); kunci(KU_DATA); int by = geser_ > un_dapat ? geser_ : un_dapat; tb_catat(id, by > 0 ? by : 1); if (di_dl(id) >= 0) tb_tandai(id); if (P_.id == id && al.dur > 0) P_.dur = al.dur; if (k < 0) { dl_hitung(); if (dl_k < 0) { char s[96]; snprintf(s, 96, ndg ? T_("Downloads finished, %d failed") : T_("Downloads finished"), ndg); kabari(s); } } berubah = 1; lepas(KU_DATA); }
        else if (!batalB) { kunci(KU_DATA); int s = 0; for (int i = 0; i < 4; i++) if (gagal_id[i] == id) { s = i; break; } else if (gagal_n[i] < gagal_n[s]) s = i; if (gagal_id[s] != id) gagal_id[s] = id, gagal_n[s] = 0; if (r != -1) gagal_n[s] = 3; else gagal_n[s]++; if (gagal_n[s] > 2 && P_.id == id) { P_.galat = 4; P_.main = 0; salin(tahap, sizeof tahap, g); gagal_n[s] = 0; } else if (gagal_n[s] > 2 && k < 0) { gagal_n[s] = 0; if (di_dl(id) >= 0 && ndg < MAXBT) dg[ndg++] = id; dl_kotor = 1; dl_hitung(); if (dl_k < 0) { char m[96]; snprintf(m, 96, T_("Downloads finished, %d failed"), ndg); kabari(m); } } else if (gagal_n[s] <= 2) { berubah = 1; } berubah = 1; lepas(KU_DATA);
            char t[300]; int n = snprintf(t, 300, "%s | %s | hasil %d | byte %d dari %d\r\n", lu.id, g, r, geser_, al.byte); plat_write("data/gagal.txt", t, n); if (P_.id == id && P_.galat == 4) while (P_.galat == 4 && P_.id == id) plat_tidur(60); else plat_tidur(1200); }
        if (ok) { pisah_tutup(&ps); da_id = 0; }
    }
}
/* ================= C: sampul ================= */
#define NSE 30
static Seni SE[NSE]; static char seu[NSE][164]; static u8 net_[NSE]; static u32 lagi[NSE]; static u32 pxb[NSE][128 * 128] __attribute__((aligned(64))), kcb[NSE][32 * 32] __attribute__((aligned(64))); static u32 detak; static volatile int sekarang_c = -1;
static struct { u32 m, w; u32 a[128 * 128], b[32 * 32]; } __attribute__((aligned(64))) sb; static u8 jb[160000]; static int jn; static Http hc;
u32 seni_id(const Lagu *l) { char t[20]; if (l->seni[0]) return cincang(l->seni); if (!l->id[0]) return 0; snprintf(t, 20, "yt:%s", l->id); return cincang(t); }
Seni *seni(u32 id, const char *url) {
    detak++; int k = -1; for (int i = 0; i < NSE; i++) if (SE[i].st && SE[i].id == id) { SE[i].pakai = detak; if (SE[i].st == 3 && wifi_st == 2 && (!net_[i] || (net_[i] < 4 && (s32)(plat_ms() - lagi[i]) >= 0))) SE[i].st = 1; return &SE[i]; }
    for (int i = 0; i < NSE; i++) if (i != sekarang_c && (k < 0 || !SE[i].st || (SE[k].st && SE[i].pakai < SE[k].pakai))) k = i;
    SE[k] = (Seni){id, 1, 0, detak, pxb[k], kcb[k]}; net_[k] = 0; salin(seu[k], 164, url); return &SE[k];
}
static int c_kepala(Http *h) { return h->status != 200 || h->panjang > (int)sizeof jb; }
static int c_isi(Http *h, const u8 *p, int n) { (void)h; if (jn + n > (int)sizeof jb) return 1; memcpy(jb + jn, p, n); jn += n; return 0; }
static int ambil_gbr(const char *u) { memset(&hc, 0, sizeof hc); salin(hc.url, sizeof hc.url, u); hc.jalur = 4; hc.kepala = c_kepala; hc.isi = c_isi; jn = 0; return http_get(&hc) == 200 && jn > 200; }
static void kecilkan(const u8 *s, int w, int h, u32 *o, int z, float r) {     /* rata-rata area + sudut membulat */
    int sd = w < h ? w : h, ox = (w - sd) / 2, oy = (h - sd) / 2;
    for (int y = 0; y < z; y++) for (int x = 0; x < z; x++) {
        int x0 = ox + x * sd / z, x1 = ox + (x + 1) * sd / z, y0 = oy + y * sd / z, y1 = oy + (y + 1) * sd / z, n = 0, c[3] = {0}; if (x1 <= x0) x1 = x0 + 1; if (y1 <= y0) y1 = y0 + 1;
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++, n++) for (int k = 0; k < 3; k++) c[k] += s[(j * w + i) * 3 + k];
        float dx = x < r ? r - x - .5f : x >= z - r ? x - (z - r) + .5f : 0, dy = y < r ? r - y - .5f : y >= z - r ? y - (z - r) + .5f : 0, d = dx * dx + dy * dy, a = 255; if (dx > 0 && dy > 0 && d > (r - 1) * (r - 1)) { float q = r + .5f, t = q * q - d; a = t <= 0 ? 0 : t / (2 * r) * 255; if (a > 255) a = 255; }
        o[y * z + x] = c[0] / n | c[1] / n << 8 | c[2] / n << 16 | (u32)a << 24; }
}
static u32 warna(const u32 *p, int n) { float s[3] = {0}, w = 0; for (int i = 0; i < n; i++) { int r = p[i] & 255, g = p[i] >> 8 & 255, b = p[i] >> 16 & 255, mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b); float t = (mx - mn) * (mx - mn) / 255.f + 1; s[0] += r * t; s[1] += g * t; s[2] += b * t; w += t; } return 0xff000000u | (u32)(s[0] / w) | (u32)(s[1] / w) << 8 | (u32)(s[2] / w) << 16; }
static int tetap_(u32 id) { for (int i = 0; i < nq; i++) if (seni_id(&Q[i]) == id) return 1; for (int i = 0; i < nfv; i++) if (seni_id(&FV[i]) == id) return 1; for (int i = 0; i < ndl; i++) if (seni_id(&DL[i]) == id) return 1; for (int i = 0; i < npl; i++) if (PL_[i].seni[0] && cincang(PL_[i].seni) == id) return 1; for (int i = 0; i < nsv; i++) if (seni_id(&SV[i].l) == id) return 1; return 0; }
static void utasC(void) {
    for (;;) {
        kunci(KU_DATA); int k = -1; for (int i = 0; i < NSE; i++) if (SE[i].st == 1 && (k < 0 || SE[i].pakai > SE[k].pakai)) k = i; sekarang_c = k; char u[260] = "", v[164] = ""; u32 id = 0; int tetap = 0; if (k >= 0) { id = SE[k].id; strcpy(v, seu[k]); tetap = tetap_(id); } if (k < 0 && smp_i < ndl && plat_wifi_siap()) {        /* sampul unduhan ikut disimpan supaya tampil tanpa WiFi */
            Lagu *l = &DL[smp_i++]; u32 i2 = seni_id(l), m; char f2[48], y[24]; sprintf(f2, "data/sampul/%08x.img", (unsigned)i2); if (plat_read(f2, &m, 4) != 4) { snprintf(y, 24, "yt:%s", l->id); Seni *q = seni(i2, l->seni[0] ? l->seni : y); int j = q - SE; if (q->st == 2) { sb.m = 0x31474D49; sb.w = q->warna; memcpy(sb.a, pxb[j], sizeof sb.a); memcpy(sb.b, kcb[j], sizeof sb.b); plat_write(f2, &sb, sizeof sb); } } }
        lepas(KU_DATA); if (k < 0) { plat_tidur(40); continue; }
        char f[48]; sprintf(f, "data/sampul/%08x.img", (unsigned)id); int ok = plat_read(f, &sb, sizeof sb) == sizeof sb && sb.m == 0x31474D49, simpan = 0;
        if (!ok && v[0] && plat_wifi_siap()) {
            kerjaC = 1; terpakai = plat_ms(); net_[k]++; int w = 0, h = 0, c; if (!strncmp(v, "yt:", 3)) snprintf(u, sizeof u, "https://i.ytimg.com/vi/%s/mqdefault.jpg", v + 3); else snprintf(u, sizeof u, "%s%s", v, strstr(v, "googleusercontent.com") || strstr(v, "ggpht.com") ? "=w226-h226-l90-rj" : "");
            u8 *g = ambil_gbr(u) ? stbi_load_from_memory(jb, jn, &w, &h, &c, 3) : 0; if (g) { if (w > 15 && h > 15) { kecilkan(g, w, h, sb.a, 128, 13); kecilkan(g, w, h, sb.b, 32, 6); sb.w = warna(sb.b, 1024); sb.m = 0x31474D49; ok = simpan = 1; } free(g); } terpakai = plat_ms(); kerjaC = 0; }
        kunci(KU_DATA); if (SE[k].id == id) { if (ok) { memcpy(pxb[k], sb.a, sizeof sb.a); memcpy(kcb[k], sb.b, sizeof sb.b); plat_dorong(pxb[k], sizeof pxb[k]); plat_dorong(kcb[k], sizeof kcb[k]); SE[k].warna = sb.w; SE[k].st = 2; } else { SE[k].st = 3; lagi[k] = plat_ms() + 3000 * net_[k]; } berubah = 2; } sekarang_c = -1; lepas(KU_DATA); if (simpan && tetap) plat_write(f, &sb, sizeof sb);
    }
}
void kerja_mulai(void) {
    if (plat_read("data/tembolok.dat", &tbk, sizeof tbk) < 4 || tbk.n > MTB) tbk.n = 0; for (u32 i = 0; i < tbk.n; i++) if (tbk.t[i].pakai > tbj) tbj = tbk.t[i].pakai; plat_list("tembolok", yatim);
    sid = malloc((MAXQ + MAXBT * 2 + MAXPL + MAXSV) * 4); if (sid) { for (int i = 0; i < nq; i++) sid[nsid++] = seni_id(&Q[i]); for (int i = 0; i < nfv; i++) sid[nsid++] = seni_id(&FV[i]); for (int i = 0; i < ndl; i++) sid[nsid++] = seni_id(&DL[i]); for (int i = 0; i < npl; i++) sid[nsid++] = cincang(PL_[i].seni); for (int i = 0; i < nsv; i++) sid[nsid++] = seni_id(&SV[i].l); plat_list("data/sampul", s_yatim); free(sid); }
    plat_utas("jaringan", utasA, 2, 64); plat_utas("suara-net", utasB, 2, 64); plat_utas("sampul", utasC, 3, 64);
}
