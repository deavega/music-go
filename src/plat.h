/* Batas antara inti aplikasi dan platform (main.c di PSP, host.c di komputer) */
#pragma once
#include <stdint.h>
typedef uint32_t u32; typedef uint16_t u16; typedef uint8_t u8; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;
#define SW 480
#define SH 272
#define HEX(h) (0xff000000u | (((h) & 0xff) << 16) | ((h) & 0xff00) | (((h) >> 16) & 0xff))   /* ABGR */
#define ALPHA(c, a) (((c) & 0xffffffu) | ((u32)(a) << 24))
/* gambar */
typedef struct { const u8 *px; u16 w, h; } Tex;            /* T4 swizzled */
void px_rect(int x, int y, int w, int h, u32 c);
void px_grad(int x, int y, int w, int h, u32 top, u32 bot);
void px_spr(const Tex *t, int u, int v, int w, int h, int x, int y, u32 c);
void px_img(const u32 *px, int sisi, int x, int y, int w, int h);   /* gambar persegi RGBA, sisi = 32 atau 128 */
void px_video(const u16 *px, int tw, int th, int uw, int uh, int x, int y, int w, int h);   /* RGB565, baris selebar tw */
void px_clip(int x, int y, int w, int h);
void plat_dorong(const void *p, int n);                    /* tulis cache CPU ke memori sebelum dibaca GPU */
void plat_tekstur_ubah(const void *p, int n);              /* sebagian tekstur T4 berubah */
int plat_huruf(int pos, void *p, int n);                   /* baca huruf.bin (di PSP: bagian PSAR pada EBOOT.PBP) */
int plat_foto(void);                                       /* simpan layar yang sedang tampil */
/* waktu */
typedef struct { int th, bl, tg, jam, mnt, dtk; } Waktu;
void plat_now(Waktu *w); int plat_zona(void);              /* selisih menit dari UTC */
u32 plat_ms(void); u32 plat_us(void); void plat_tidur(int ms); void plat_acak(u8 *p, int n);
/* berkas, relatif terhadap folder aplikasi */
int plat_read(const char *nama, void *p, int maks);        /* ukuran berkas, atau -1 */
int plat_write(const char *nama, const void *p, int n);    /* aman: .tmp lalu ganti nama */
int plat_del(const char *nama); int plat_nama(const char *a, const char *b); void plat_mkdir(const char *nama);
int plat_list(const char *dir, void (*cb)(const char *nama));
int fl_buka(const char *nama, int tulis);                  /* tulis = baca+tulis, dibuat bila belum ada; -1 gagal */
int fl_baca(int f, int pos, void *p, int n); int fl_tulis(int f, int pos, const void *p, int n); int fl_ukuran(int f); void fl_tutup(int f);
int plat_sisa_mb(void);
int plat_kartu_jenis(void);                               /* simpanan kedua: 0 tidak ada, 1 kartu M2 (aplikasi di memori PSP Go), 2 memori PSP Go (aplikasi di M2) */
const char *plat_kartu(void);                             /* "ms0:/MusicGO/" kalau simpanan kedua terpasang sekarang, kalau tidak 0 */
int plat_kartu_sisa(void);                                /* MB */
/* utas & kunci */
void plat_utas(const char *nama, void (*fn)(void), int prio, int tumpuk);
enum { KU_DATA, KU_BERKAS, KU_PUTAR, KU_WIFI, KU_EPS, KU_TLS, KU_VIDEO, KU_ALIR, KU_N }; void kunci(int k); void lepas(int k);
/* jaringan */
int plat_profil(int *id, char nm[][40], int maks);
int plat_wifi(int id, volatile int *batal, char *galat, int n); void plat_wifi_putus(void); int plat_wifi_siap(void); void plat_wifi_rusak(void); extern volatile int plat_habis_tidur; void plat_buka_ulang(void);   /* rusak: sambungan dianggap mati, tumpukan jaringan dimulai ulang saat menyambung lagi */
int so_buka(const char *host, int port, volatile int *batal);        /* -1 nama tak ditemukan, -2 gagal */
int dns_tanya(u8 *b, int maks, const char *host, u16 id); int dns_urai(const u8 *b, int n, u16 id, u32 *ip, int maks);
int so_baca(int s, void *p, int n);                        /* >0, 0 tutup, -1 belum ada, -2 putus */
int so_kirim(int s, const void *p, int n); void so_tutup(int s);
void plat_tenaga(int tinggi); void plat_bangun(void);      /* kecepatan CPU; cegah tidur otomatis */
enum { K_UP = 1, K_DOWN = 2, K_LEFT = 4, K_RIGHT = 8, K_X = 16, K_O = 32, K_S = 64, K_T = 128, K_L = 256, K_R = 512, K_START = 1024, K_SELECT = 2048,
       A_UP = 4096, A_DOWN = 8192, A_LEFT = 16384, A_RIGHT = 32768, R_MAIN = 65536, R_MAJU = 131072, R_MUNDUR = 262144 };   /* R_: remote kabel */
void app_init(void); int app_update(u32 held); void app_draw(void); void app_flush(void);
