/* Klien HTTP/HTTPS kecil: pengalihan, chunked, Range, bisa dibatalkan. TLS 1.2 dengan verifikasi sertifikat. */
#include "data.h"
#include "ca.h"
#include "../lib/miniz/miniz_tinfl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/platform_time.h>
#define SABAR 25000                                                      /* ms tanpa data sama sekali = putus */
typedef struct { int s, tls, jam; char host[128]; int port; u32 pakai; int umur; mbedtls_ssl_context ssl; mbedtls_ssl_config cf; mbedtls_ctr_drbg_context rng; mbedtls_entropy_context ent; u8 *b; int p, n; Http *h; } Kon;
#define BUF 8192
/* ===== DNS sendiri: cadangan bila resolver PSP gagal atau alamat pertamanya mati ===== */
int dns_tanya(u8 *b, int maks, const char *host, u16 id) {
    int n = 12, l = strlen(host); if (l > 200 || n + l + 6 > maks) return 0; memset(b, 0, 12); b[0] = id >> 8; b[1] = id; b[2] = 1; b[5] = 1; while (*host) { int k = strcspn(host, "."); if (k < 1 || k > 63) return 0; b[n++] = k; memcpy(b + n, host, k); n += k; host += k; if (*host) host++; } b[n++] = 0; b[n++] = 0; b[n++] = 1; b[n++] = 0; b[n++] = 1; return n;
}
static int dns_lewat(const u8 *b, int n, int i) { while (i < n) { int c = b[i]; if (!c) return i + 1; if (c >= 0xC0) return i + 2; i += c + 1; } return n; }
int dns_urai(const u8 *b, int n, u16 id, u32 *ip, int maks) {             /* semua alamat A, apa pun rantai CNAME-nya; ip dalam urutan jaringan */
    if (n < 12 || (b[0] << 8 | b[1]) != id || !(b[2] & 128)) return 0; int q = b[4] << 8 | b[5], a = b[6] << 8 | b[7], i = 12, k = 0; while (q--) i = dns_lewat(b, n, i) + 4;
    while (a-- && k < maks) { i = dns_lewat(b, n, i); if (i + 10 > n) break; int t = b[i] << 8 | b[i + 1], l = b[i + 8] << 8 | b[i + 9]; i += 10; if (i + l > n) break; if (t == 1 && l == 4) memcpy(&ip[k++], b + i, 4); i += l; } return k;
}
mbedtls_ms_time_t mbedtls_ms_time(void) { return plat_ms(); }
int mbedtls_hardware_poll(void *d, unsigned char *o, size_t n, size_t *k) { (void)d; plat_acak(o, n); *k = n; return 0; }
#ifdef UJI
static u8 uji_ca[4096]; static int uji_n;
#endif
/* hanya akar yang dibutuhkan yang diurai, supaya hemat RAM */
/* sesi TLS terakhir tiap server: sambungan ulang tanpa kriptografi berat */
#define NSES 10
static struct { char host[72]; int ada; u32 t; mbedtls_ssl_session s; } ses[NSES];
static void ses_pakai(Kon *k, const char *host) { kunci(KU_TLS); for (int i = 0; i < NSES; i++) if (ses[i].ada && !strcmp(ses[i].host, host)) { mbedtls_ssl_set_session(&k->ssl, &ses[i].s); ses[i].t = plat_ms(); } lepas(KU_TLS); }
static void ses_simpan(Kon *k, const char *host) {
    if (strlen(host) >= sizeof ses[0].host) return; kunci(KU_TLS); int p = 0; for (int i = 0; i < NSES; i++) { if (ses[i].ada && !strcmp(ses[i].host, host)) { p = i; break; } if (!ses[i].ada || (ses[p].ada && ses[i].t < ses[p].t)) p = i; }
    if (ses[p].ada) mbedtls_ssl_session_free(&ses[p].s); mbedtls_ssl_session_init(&ses[p].s); ses[p].ada = !mbedtls_ssl_get_session(&k->ssl, &ses[p].s); strcpy(ses[p].host, host); ses[p].t = plat_ms(); lepas(KU_TLS);
}
static int cari_akar(void *c, const mbedtls_x509_crt *anak, mbedtls_x509_crt **o) {
    (void)c; mbedtls_x509_crt *r = 0;
    for (int i = 0; i < CA_N; i++) if (CA_I[i].sn == anak->issuer_raw.len && !memcmp(CA_D + CA_I[i].o + CA_I[i].s, anak->issuer_raw.p, CA_I[i].sn)) {
        if (!r) { r = calloc(1, sizeof *r); if (!r) return MBEDTLS_ERR_X509_ALLOC_FAILED; mbedtls_x509_crt_init(r); }
        mbedtls_x509_crt_parse_der(r, CA_D + CA_I[i].o, CA_I[i].n);
    }
#ifdef UJI
    if (!uji_n) uji_n = plat_read("uji-ca.der", uji_ca, sizeof uji_ca);
    if (!r && uji_n > 0) { r = calloc(1, sizeof *r); mbedtls_x509_crt_init(r); mbedtls_x509_crt_parse_der(r, uji_ca, uji_n); }
#endif
    *o = r; return 0;
}
/* Jam PSP sering meleset (baterai habis, belum disetel). Kalau sertifikat ditolak karena tanggal, jam diambil dari internet. */
#define MENIT_BUAT 14190000u                                              /* pertengahan Desember 2026; jam sebelum ini pasti salah */
static volatile int koreksi;                                             /* menit */
time_t siar_time(time_t *t) { time_t v = 946684800 + (time_t)((int)sekarang() + koreksi) * 60; if (t) *t = v; return v; }
static int perbaiki_jam(volatile int *batal) {
    static const char *const U[] = {"http://captive.apple.com/hotspot-detect.html", "http://www.google.com/generate_204"}; Http *h = malloc(sizeof *h); int ok = 0; if (!h) return 0;
    for (int i = 0; i < 2 && !ok; i++) { memset(h, 0, sizeof *h); strcpy(h->url, U[i]); h->batal = batal; http_get(h); u32 m = h->tgl[0] ? baca_tanggal(h->tgl) : 0; if (m > MENIT_BUAT) { int k = (int)(m - sekarang()); if (abs(k - koreksi) > 5) { koreksi = k; ok = 1; } else break; } }
    free(h); if (ok && !ada_kabar) { strcpy(kabar, T_("PSP clock is off. Music GO uses internet time.")); ada_kabar = 1; } return ok;
}
static int bio_k(void *c, const unsigned char *b, size_t n) { Kon *k = c; int r = so_kirim(k->s, b, n); return r > 0 ? r : r == -1 ? MBEDTLS_ERR_SSL_WANT_WRITE : -0x4E; }
static int bio_b(void *c, unsigned char *b, size_t n) { Kon *k = c; int r = so_baca(k->s, b, n); return r > 0 ? r : r == 0 ? 0 : r == -1 ? MBEDTLS_ERR_SSL_WANT_READ : -0x4C; }
static int batal(Http *h) { return h->batal && *h->batal; }
static void gal(Http *h, const char *s) { if (!h->galat[0]) salin(h->galat, sizeof h->galat, s); }
static int tunggu(Kon *k, u32 t0) { if (batal(k->h)) { gal(k->h, T_("Cancelled")); return 0; } if (plat_ms() - t0 > (u32)(k->h->sabar ? k->h->sabar : SABAR)) { gal(k->h, T_("The server did not answer")); return 0; } plat_tidur(2); return 1; }
static void putus(Kon *k) {
    if (k->tls) { mbedtls_ssl_free(&k->ssl); mbedtls_ssl_config_free(&k->cf); mbedtls_ctr_drbg_free(&k->rng); mbedtls_entropy_free(&k->ent); k->tls = 0; }
    if (k->s >= 0) so_tutup(k->s); k->s = -1; k->p = k->n = 0;
}
static int sambung(Kon *k, const char *host, int port, int tls) {
    Http *h = k->h;  k->s = so_buka(host, port, h->batal); char g[72];
    static volatile int gagal_so; extern volatile u32 net_hidup; if (k->s >= 0) gagal_so = 0; else if (!batal(h) && plat_wifi_siap() && ++gagal_so >= 3 && plat_ms() - net_hidup > 15000) { gagal_so = 0; plat_wifi_rusak(); }   /* tersambung hanya di atas kertas: paksa sambung ulang */
    if (k->s < 0) { if (batal(h)) gal(h, T_("Cancelled")); snprintf(g, 72, k->s == -1 ? T_("Address %.40s not found") : T_("Cannot reach %.40s"), host); gal(h, g); k->s = -1; return 0; }
    if (!tls) { return 1; }
    k->tls = 1; mbedtls_ssl_init(&k->ssl); mbedtls_ssl_config_init(&k->cf); mbedtls_ctr_drbg_init(&k->rng); mbedtls_entropy_init(&k->ent);
    if (mbedtls_ctr_drbg_seed(&k->rng, mbedtls_entropy_func, &k->ent, (const u8 *)"musicgo", 7) || mbedtls_ssl_config_defaults(&k->cf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) { gal(h, T_("TLS could not be started")); return 0; }
    static const int cs[] = {MBEDTLS_TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256, MBEDTLS_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256, MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256, MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384,
        MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA, MBEDTLS_TLS_RSA_WITH_AES_128_GCM_SHA256, MBEDTLS_TLS_RSA_WITH_AES_256_GCM_SHA384, MBEDTLS_TLS_RSA_WITH_AES_128_CBC_SHA, 0};
    static const uint16_t gr[] = {MBEDTLS_SSL_IANA_TLS_GROUP_SECP256R1, MBEDTLS_SSL_IANA_TLS_GROUP_X25519, MBEDTLS_SSL_IANA_TLS_GROUP_SECP384R1, MBEDTLS_SSL_IANA_TLS_GROUP_SECP521R1, 0};
    mbedtls_ssl_conf_ciphersuites(&k->cf, cs); mbedtls_ssl_conf_groups(&k->cf, gr);
    mbedtls_ssl_conf_rng(&k->cf, mbedtls_ctr_drbg_random, &k->rng); mbedtls_ssl_conf_authmode(&k->cf, MBEDTLS_SSL_VERIFY_REQUIRED); mbedtls_ssl_conf_ca_cb(&k->cf, cari_akar, 0);
    if (mbedtls_ssl_setup(&k->ssl, &k->cf) || mbedtls_ssl_set_hostname(&k->ssl, host)) { gal(h, T_("Not enough memory for TLS")); return 0; }
    mbedtls_ssl_set_bio(&k->ssl, k, bio_k, bio_b, 0); ses_pakai(k, host); u32 t0 = plat_ms(); int r;
    while ((r = mbedtls_ssl_handshake(&k->ssl))) {
        if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) { if (!tunggu(k, t0)) return 0; continue; }
        if (r == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED) { u32 f = mbedtls_ssl_get_verify_result(&k->ssl); int tg = f & (MBEDTLS_X509_BADCERT_EXPIRED | MBEDTLS_X509_BADCERT_FUTURE), lain = f & ~(MBEDTLS_X509_BADCERT_EXPIRED | MBEDTLS_X509_BADCERT_FUTURE); k->jam = !!tg;
            if (lain & MBEDTLS_X509_BADCERT_CN_MISMATCH) snprintf(g, 72, T_("Certificate is not for %.40s"), host); else if (lain) snprintf(g, 72, T_("Certificate of %.30s not trusted (%X)"), host, (unsigned)f); else { Waktu w; plat_now(&w); snprintf(g, 72, T_("Certificate date refused. PSP clock: %d-%02d-%02d %02d:%02d"), w.th, w.bl, w.tg, w.jam, w.mnt); } gal(h, g); }
        else { snprintf(g, 72, T_("Secure connection failed (-0x%04X)"), (unsigned)-r); gal(h, g); } return 0;
    }
    ses_simpan(k, host);
    return 1;
}
static int kirim(Kon *k, const char *b, int n) {
    u32 t0 = plat_ms(); while (n > 0) { int r = k->tls ? mbedtls_ssl_write(&k->ssl, (const u8 *)b, n) : so_kirim(k->s, b, n);
        if (r > 0) { b += r; n -= r; t0 = plat_ms(); continue; } if (k->tls ? (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) : r == -1) { if (!tunggu(k, t0)) return 0; continue; } gal(k->h, T_("Connection lost")); return 0; } return 1;
}
static int isi_buf(Kon *k) {                                             /* 1 ada data, 0 selesai, -1 galat */
    if (k->p < k->n) return 1; k->p = k->n = 0; u32 t0 = plat_ms();
    for (;;) {
        if (batal(k->h)) { gal(k->h, T_("Cancelled")); return -1; }
        int r = k->tls ? mbedtls_ssl_read(&k->ssl, k->b, BUF) : so_baca(k->s, k->b, BUF); if (r > 0) { k->n = r; return 1; }
        if (r == 0 || (k->tls && r == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)) return 0;
        if (k->tls ? (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) : r == -1) { if (!tunggu(k, t0)) return -1; continue; }
        gal(k->h, T_("Connection lost")); return -1;
    }
}
static int baris(Kon *k, char *o, int m) { int n = 0; for (;;) { int r = isi_buf(k); if (r <= 0) { if (!r) gal(k->h, T_("The server's reply was cut short")); return -1; } int c = k->b[k->p++]; if (c == '\n') break; if (c != '\r' && n < m - 1) o[n++] = c; } o[n] = 0; return n; }
static int urai(const char *u, char *host, int m, int *port, const char **jalan) {
    int tls; if (!strncasecmp(u, "https://", 8)) { tls = 1; u += 8; } else if (!strncasecmp(u, "http://", 7)) { tls = 0; u += 7; } else return -1;
    int n = 0; const char *at = u; while (*at && !strchr("/?#@", *at)) at++; if (*at == '@') u = at + 1;
    while (*u && !strchr("/?#:", *u) && n < m - 1) host[n++] = *u++; host[n] = 0; if (!n) return -1; *port = tls ? 443 : 80; if (*u == ':') { *port = atoi(u + 1); while (*u && !strchr("/?#", *u)) u++; } *jalan = u; return tls;
}
static void gabung(char *o, int m, const char *dasar, const char *l) {
    if (!strncasecmp(l, "http://", 7) || !strncasecmp(l, "https://", 8)) { snprintf(o, m, "%s", l); return; }
    const char *s = strstr(dasar, "://"); if (!s) { o[0] = 0; return; } if (l[0] == '/' && l[1] == '/') { snprintf(o, m, "%.*s:%s", (int)(s - dasar), dasar, l); return; }
    const char *e = s + 3 + strcspn(s + 3, "/?#"); if (*l != '/') { const char *q = e + strcspn(e, "?#"), *z = q; while (z > e && z[-1] != '/') z--; if (z > e) { snprintf(o, m, "%.*s%s", (int)(z - dasar), dasar, l); return; } snprintf(o, m, "%.*s/%s", (int)(e - dasar), dasar, l); return; }
    snprintf(o, m, "%.*s%s", (int)(e - dasar), dasar, l);
}
void http_hangat(const char *u, volatile int *batal) {
    Http *h = calloc(1, sizeof *h); Kon *k = calloc(1, sizeof *k); char host[128]; int port; const char *j; if (h && k && urai(u, host, sizeof host, &port, &j) == 1) { int ada = 0; kunci(KU_TLS); for (int i = 0; i < NSES; i++) ada |= ses[i].ada && !strcmp(ses[i].host, host); lepas(KU_TLS); if (!ada) { h->batal = batal; k->h = h; k->s = -1; sambung(k, host, port, 1); putus(k); } } free(h); free(k);
}
/* ===== isi: gzip bila server mengompresnya ===== */
typedef struct { tinfl_decompressor d; u8 kamus[TINFL_LZ_DICT_SIZE]; int pos, kp, selesai, lewat; u8 kb[10]; } Gz;
static int gz_suap(Http *h, Gz *g, const u8 *p, int n) {                  /* 1 = berhenti atas permintaan penerima, -1 rusak */
    while (n && g->kp < 10) { g->kb[g->kp++] = *p++; n--; if (g->kp == 10) { if (g->kb[0] != 0x1f || g->kb[1] != 0x8b) return -1; g->lewat = g->kb[3] & 0x18; if (g->kb[3] & 0x26) return -1; } }
    while (n && g->lewat) { if (!*p++) g->lewat &= g->lewat - 1; n--; }      /* nama berkas dan komentar, diakhiri nol */
    while (n > 0 && !g->selesai) {
        size_t in = n, out = TINFL_LZ_DICT_SIZE - g->pos; 
        tinfl_status s = tinfl_decompress(&g->d, p, &in, g->kamus, g->kamus + g->pos, &out, TINFL_FLAG_HAS_MORE_INPUT);
        p += in; n -= in;
        if (out && h->isi && h->isi(h, g->kamus + g->pos, out)) return 1; g->pos = (g->pos + out) & (TINFL_LZ_DICT_SIZE - 1); if (s == TINFL_STATUS_DONE) g->selesai = 1; else if (s < 0) return -1; else if (!in && !out) break;
    } return 0;
}
volatile u32 net_hidup; static Kon *simpanan[5];                                                  /* sambungan yang dibiarkan terbuka, satu tiap utas */
static Kon *kon_ambil(int i) { kunci(KU_TLS); Kon *k = simpanan[i]; simpanan[i] = 0; lepas(KU_TLS); return k; }
static void kon_buang(Kon *k) { if (k) { putus(k); free(k->b); free(k); } }
void http_lepas(void) { for (int i = 0; i < 5; i++) kon_buang(kon_ambil(i)); }   /* sebelum WiFi diputus atau disambung ulang */
int http_get(Http *h) {
    Kon *k = 0; char *b = malloc(4600), *lok = malloc(3072); Gz *gz = 0; h->galat[0] = 0; h->status = -1; int hasil = -1, sudah = 0, tetap = 0, lama = 0, terima = 0, sudah_tidur = plat_habis_tidur;
    if (h->jalur) k = kon_ambil(h->jalur - 1); if (!k) { if ((k = calloc(1, sizeof *k))) { k->s = -1; k->b = malloc(BUF); } }
    if (!k || !b || !lok || !k->b) { gal(h, T_("Not enough memory")); goto beres; } k->h = h;
    for (int alih = 0; alih < 8; alih++) {
        char host[128]; int port; const char *jl; int tls = urai(h->url, host, sizeof host, &port, &jl); if (tls < 0) { gal(h, T_("Address not recognised")); goto beres; }
        lama = k->s >= 0 && k->tls == tls && k->port == port && !strcmp(k->host, host) && plat_ms() - k->pakai < 25000 && plat_wifi_siap();
        if (!lama) { putus(k); if (!sambung(k, host, port, tls)) { if (!k->jam || sudah) goto beres; sudah = 1; k->jam = 0; putus(k); if (!perbaiki_jam(h->batal)) goto beres; h->galat[0] = 0; alih--; continue; } salin(k->host, sizeof k->host, host); k->port = port; }
        k->p = k->n = 0; tetap = terima = 0; int n = snprintf(b, 4600, "%s %s", h->kirim ? "POST" : "GET", *jl == '/' ? "" : "/"); for (const char *p = jl; *p && *p != '#' && n < 3700; p++) { u8 c = *p; if (c <= ' ' || c >= 127) n += sprintf(b + n, "%%%02X", c); else b[n++] = c; }
        n += snprintf(b + n, 4600 - n, " HTTP/1.1\r\nHost: %s", host); if (port != (tls ? 443 : 80)) n += snprintf(b + n, 4600 - n, ":%d", port);
        n += snprintf(b + n, 4600 - n, "\r\nUser-Agent: %s\r\nAccept: */*\r\nAccept-Encoding: %s\r\nConnection: %s\r\n%s", h->ua ? h->ua : "MusicGO/1.0 (PlayStation Portable; github.com/deavega)", h->gzip ? "gzip" : "identity", h->jalur ? "keep-alive" : "close", h->tambah ? h->tambah : "");
        if (h->mulai > 0) n += snprintf(b + n, 4600 - n, "Range: bytes=%d-\r\n", h->mulai);
        if (h->kirim) n += snprintf(b + n, 4600 - n, "Content-Type: application/json\r\nContent-Length: %d\r\n", (int)strlen(h->kirim));
        n += snprintf(b + n, 4600 - n, "\r\n"); if (n > 4590) { gal(h, "Alamat terlalu panjang"); goto beres; }
        if (!kirim(k, b, n) || (h->kirim && !kirim(k, h->kirim, strlen(h->kirim)))) { if (lama && !batal(h)) { putus(k); h->galat[0] = 0; alih--; continue; } goto beres; }
        int ch, st, ulang = 0; do { ch = 0; st = 0; h->panjang = h->total = -1; h->tipe[0] = lok[0] = 0; int zip = 0; if (baris(k, b, 4600) < 0) { ulang = lama && !terima; break; } terima = 1; char *q = strchr(b, ' '); if (strncmp(b, "HTTP/", 5) || !q) { gal(h, T_("The server's reply was not recognised")); goto beres; } st = atoi(q + 1); tetap = b[7] == '1';
            for (;;) { int m = baris(k, b, 4600); if (m < 0) goto beres; if (!m) break; char *v = strchr(b, ':'); if (!v) continue; *v++ = 0; while (*v == ' ') v++;
                if (!strcasecmp(b, "content-length")) h->panjang = strlen(v) > 9 ? 0x7fffffff : atoi(v); else if (!strcasecmp(b, "transfer-encoding")) ch = !!strcasestr(v, "chunked"); else if (!strcasecmp(b, "location")) salin(lok, 3072, v);
                else if (!strcasecmp(b, "content-range")) { char *z = strchr(v, '/'); if (z && z[1] != '*') h->total = atoi(z + 1); } else if (!strcasecmp(b, "date")) salin(h->tgl, 40, v); else if (!strcasecmp(b, "content-type")) salin(h->tipe, 48, v);
                else if (!strcasecmp(b, "content-encoding")) zip = !!strcasestr(v, "gzip"); else if (!strcasecmp(b, "connection") && strcasestr(v, "close")) tetap = 0; }
            if (zip && !gz) { gz = malloc(sizeof *gz); if (!gz) { gal(h, T_("Not enough memory")); goto beres; } } if (zip) { tinfl_init(&gz->d); gz->pos = gz->kp = gz->selesai = gz->lewat = 0; } else { free(gz); gz = 0; }
        } while (st >= 100 && st < 200);
        if (ulang && !batal(h)) { putus(k); h->galat[0] = 0; alih--; continue; } if (!terima) goto beres;   /* server sudah menutup sambungan lama */
        h->status = st; if (st >= 300 && st < 400 && st != 304 && lok[0]) { char *t = malloc(3072); if (!t) { gal(h, T_("Not enough memory")); goto beres; } gabung(t, 3072, h->url, lok); strcpy(h->url, t); free(t); putus(k); if (alih == 7) gal(h, T_("Too many redirects")); continue; }
        if (h->total < 0 && st == 200) h->total = h->panjang; if (h->kepala && h->kepala(h)) { hasil = st; tetap = 0; goto beres; }
        if (st == 304 || st == 204) { hasil = st; goto beres; }
        int sisa = ch ? 0 : h->panjang, awal = 1; if (!ch && sisa < 0) tetap = 0;
        for (;;) {
            if (ch && !sisa) { if (!awal && baris(k, b, 64) < 0) goto beres; awal = 0; if (baris(k, b, 64) < 0) goto beres; sisa = strtol(b, 0, 16); if (sisa <= 0) { while (baris(k, b, 200) > 0) ; break; } }
            if (!sisa) break; int r = isi_buf(k); if (r < 0) { tetap = 0; goto beres; } if (!r) { tetap = 0; if (sisa < 0) break; gal(h, T_("Connection lost midway")); goto beres; }
            int m = k->n - k->p; if (sisa > 0 && m > sisa) m = sisa; int z = gz ? gz_suap(h, gz, k->b + k->p, m) : h->isi ? h->isi(h, k->b + k->p, m) : 0; if (z) { tetap = 0; if (z < 0) { gal(h, T_("The reply was damaged")); goto beres; } hasil = st; goto beres; } k->p += m; if (sisa > 0) sisa -= m;
        }
        hasil = st; goto beres;
    }
beres:
    if (k && h->jalur && hasil >= 0 && tetap && k->s >= 0) { k->pakai = plat_ms(); k->h = 0; kunci(KU_TLS); simpanan[h->jalur - 1] = k; lepas(KU_TLS); } else kon_buang(k);
    if (hasil > 0) net_hidup = plat_ms();
    if (hasil > 0 && sudah_tidur) plat_habis_tidur = 0;                                 /* jaringan terbukti hidup lagi */
    free(b); free(lok); free(gz); if (hasil >= 0) h->galat[0] = 0; return hasil;
}
