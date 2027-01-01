/* Data bersama. Semua yang di sini dijaga KU_DATA. */
#pragma once
#include "plat.h"
#define VERSI "1.9"
#define JM(n) ((n) == 1 || S.bahasa ? "" : "s")            /* English plural */
#define MAXBT 250                                          /* butir tiap halaman, juga batas lagu satu playlist */
#define MAXRAK 16
#define MAXQ 300
#define MAXPL 20
#define MAXSV 40
typedef struct { char id[12], judul[96], artis[72], seni[160], ida[26], idb[20]; u16 dur, _; } Lagu;   /* id = id video; ida, idb = halaman artis dan album; dur detik */
enum { B_LAGU, B_ALBUM, B_PLAYLIST, B_ARTIS, B_SUASANA, B_LOKAL, B_BUATPL };
typedef struct { u8 jenis, rak; u16 no; u32 warna; char idx[64], param[56]; Lagu l; } Butir;           /* selain lagu: l.judul = judul, l.artis = keterangan, idx = alamat halaman */
enum { KJ_DIAM, KJ_JALAN, KJ_OK, KJ_GAGAL };
enum { H_BERANDA, H_POPULER, H_CARI, H_PUSTAKA, H_TUMPUK, H_N = H_TUMPUK + 5 };
typedef struct { u8 jenis, tokj, lanjut, lokal; int st, n, nrak; u32 gen; char id[64], param[56], judul[96], sub[96], seni[160], gal[72]; char rak[MAXRAK][52]; char tok[2600];
    int kol, atas; s16 rp[MAXRAK]; int rs; float gy, gx[MAXRAK]; Butir b[MAXBT]; } Halaman;              /* kol = pilihan pada daftar (-1 tombol atas), rs/rp = rak dan kartu terpilih, gy/gx = gulir halus */
extern Halaman HL[H_N];
typedef struct { u32 magik; u8 tema, mutu, rata, negara, hemat, acak, ulang, eq; s8 pita[5]; u8 temb, lirik, lantang; s32 profil; u8 bahasa, vmutu, kartu, sisa_[1]; u32 cadang[5]; } Setel;   /* mutu 0 = 128 kbps, 1 = 48 kbps; temb = batas tembolok */
const char *T_(const char *s);            /* bahasa.c: teks Inggris ke bahasa pilihan (S.bahasa 0 Inggris, 1 Indonesia) */
extern Setel S;
extern Lagu Q[MAXQ]; extern u16 urut[MAXQ]; extern int nq, qi;   /* antrean; urut = urutan putar, qi = letak di urut */
extern Lagu FV[MAXBT]; extern int nfv; extern Lagu DL[MAXBT]; extern int ndl;   /* DL = unduhan: berkasnya di tembolok, tetapi tidak pernah dipangkas */
 typedef struct { u32 no; char nama[40]; int n; char seni[160]; } Pl; extern Pl PL_[MAXPL]; extern int npl; extern Butir SV[MAXSV]; extern int nsv;
void salin(char *o, int cap, const char *s);
u32 cincang(const char *s); u32 sekarang(void); u32 menit2000(int th, int bl, int tg, int jam, int mnt);
void dari_menit(u32 m, int *th, int *bl, int *tg, int *jam, int *mnt); u32 baca_tanggal(const char *s);
void data_muat(void); int simpan_setel(void); int simpan_antrean(int ms); extern int awal_ms;
int suka(const char *id); void ubah_suka(const Lagu *l); int pl_muat(u32 no, Lagu *l, int maks); int pl_simpan(u32 no, const Lagu *l, int n); u32 pl_baru(const char *nama); void pl_hapus(u32 no); int pl_tambah(u32 no, const Lagu *l);
void riwayat(const Lagu *l); int tersimpan(const char *idx); void ubah_simpan(const Butir *b); void pustaka_susun(void); void lokal_buka(Halaman *h, u32 no);
enum { PL_SUKA = 1, PL_RIWAYAT = 2, PL_UNDUH = 3, PL_AWAL = 10 };        /* nomor daftar lokal */
/* ===== json.c ===== */
#define JD 72
#define JBUF 98304
typedef struct Json { int st, d, u, uni, tinggi, rekam, rn, kn, vn, lewat; u8 t[JD]; char nm[JD][48]; char k[48]; char *r; int rd; char v[2700];
    int (*mau)(struct Json *, const char *nama); void (*obj)(struct Json *, const char *nama, const char *p, int n); void (*teks)(struct Json *, const char *nama, const char *v); void *p; } Json;   /* mau: 1 rekam objek ini */
void json_mulai(Json *j); int json_suap(Json *j, const u8 *p, int n); int json_di(const Json *j, const char *nama);   /* sedang di dalam objek bernama itu? */
const char *jj(const char *p, const char *jalan);          /* "a.b.0.c" -> letak nilainya, 0 = tidak ada */
int jteks(const char *p, char *o, int m); int jrun(const char *p, char *o, int m); int jangka(const char *p, int lain); const char *jisi(const char *p, const char *lalu);   /* jrun: {"runs":[...]} atau simpleText; jisi: anggota larik berikutnya */
/* ===== net.c ===== */
typedef struct Http { char url[3072]; int mulai, jalur, gzip, sabar; const char *ua, *tambah, *kirim; volatile int *batal; int (*kepala)(struct Http *); int (*isi)(struct Http *, const u8 *, int); void *p;
    int status, panjang, total; char tipe[48], tgl[40], galat[72]; } Http;   /* jalur 1..3: sambungan dibiarkan terbuka untuk permintaan berikutnya */
int http_get(Http *h); void http_lepas(void);         /* status HTTP, atau <0 (galat terisi) */
/* ===== yt.c ===== */
int yt_halaman(Halaman *h, u32 gen, volatile int *batal, char *g);           /* isi halaman; 1 berhasil */
int yt_lanjut(Halaman *h, u32 gen, volatile int *batal, char *g);
int yt_mix(const char *id, Lagu *o, int maks, char *lirik, char *g);         /* lagu-lagu serupa; lirik = id halaman lirik */
typedef struct { char url[2600], hls[2600]; int byte, dur, itag, dibatasi; float db; const char *ua; char vurl[2600]; int vbyte, vidx, vitag; } Alir; int yt_alir(const char *id, int klien, Alir *a, volatile int *batal, char *g);   /* 1 ok, 0 coba klien lain, -1 tidak ada jaringan */
void yt_hangat(volatile int *batal); int yt_nklien(void); void yt_tamu_baru(void); const char *yt_nama(int klien); const char *yt_kode(int negara);
typedef struct { int ms; char t[120]; } Brs; int yt_lirik(const Lagu *l, Brs *b, int maks, char *sumber);   /* jumlah baris; ms -1 = tanpa waktu */
void enkode(char *o, int m, const char *s); extern volatile u32 terpakai;
/* ===== kerja.c ===== */
extern volatile int pilih_wifi, wifi_st, ada_kabar, berubah; extern char kabar[96]; extern char tahap[56];
extern int un_dapat, un_total, un_laju; extern u32 un_id;
void kerja_mulai(void); void minta_halaman(int i); void minta_lanjut(int i); void minta_mix(const char *id, int ganti); extern volatile int mix_st; int sibuk_jaringan(void); int siap_wifi(volatile int *batal, char *g, int m);
typedef struct { u32 id; int st; u32 warna, pakai; u32 *px, *kc; } Seni; Seni *seni(u32 id, const char *url); u32 seni_id(const Lagu *l);   /* st 2 = siap */
#define MAXLR 160
extern Brs LR[MAXLR]; extern int nlr, lr_st; extern char lr_id[12], lr_sumber[32]; void minta_lirik(void);
extern const char *const NEGARA[][2]; extern const int NNEG; int tembolok_mb(void); void tembolok_pakai(u32 id); void tembolok_kosongkan(void);
void kabari(const char *s);
enum { U_TIDAK, U_TUNGGU, U_JALAN, U_SIAP, U_GAGAL, U_KARTU }; int tembolok_ada(u32 id); int unduh_st(u32 id); int unduh_tambah(const Lagu *l); void unduh_hapus(u32 id); void unduh_kosongkan(void); int unduh_jumlah(int *mb); int unduh_di_kartu(void); int unduh_antre_pindah(void); int unduh_pindah(int ke); void unduh_pindah_batal(void); int lagu_di_kartu_lepas(u32 id); int bk_pindah(u32 id, int ke, int (*terus)(void));   /* U_KARTU: ada di M2, tetapi kartunya sedang tidak terpasang */ extern volatile u32 luring;   /* luring: sampai kapan WiFi dianggap tidak ada */
/* ===== putar.c ===== */
typedef struct { u32 id; int main, tunggu, rate, dur, akhir, galat, he; } Putar; extern volatile Putar P_;
void putar_mulai(void); void putar_buka(const Lagu *l, int ms, int jalan); void putar_tutup(void); void putar_jeda(int j); void putar_ke(int ms); int putar_pos(void);
void putar_ambil(s16 *o, int n); int putar_rate(void); void eq_atur(void); extern const char *const EQ_N[]; extern const s8 EQ_P[][5]; extern const int NEQ;
/* berkas lagu bersama antara pengunduh dan pemutar: aliran ADTS dengan daftar letak bingkai */
int bk_ada(u32 id); int bk_mulai(u32 id, int hz, int saluran, int he); int bk_bingkai(u32 id, const u8 *p, int n, int adts); int bk_buang(u32 id); void bk_selesai(u32 id, int utuh, int dur, float db); int bk_jumlah(u32 id);   /* jumlah bingkai yang sudah ditulis */
int adts_kepala(const u8 *b, int n, int *hz);
/* ===== vid.c ===== */
typedef struct { int st, w, h, dek, ujung, jadi, buang, tampil, loncat; u32 us_dek, us_warna; char galat[72]; } Vid; extern volatile Vid V_;   /* st 1 memuat, 2 tampil, 3 gagal */
void vid_buka(void); void vid_tutup(void); int vid_baru(void); void vid_gambar(void);   /* vid_baru: ada gambar yang sudah waktunya tampil */
/* ===== alir.c ===== */
typedef struct { int st, perlu, n, hzi, saluran, he, hz, ukt; u8 h[16]; u8 *kot; int kn, km; u32 nama; int nuk, ku; u16 *uk; int tetap; u32 id; int lewati; int siap; int mulai_dari; } Pisah;   /* MP4 berpenggal (DASH) -> bingkai AAC */
void pisah_mulai(Pisah *p, u32 id, int lewati); int pisah_suap(Pisah *p, const u8 *b, int n); void pisah_tutup(Pisah *p);   /* 0 lanjut, <0 bentuk tidak dikenal */
