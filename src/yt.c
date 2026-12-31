/* YouTube Music: beranda, tangga lagu, pencarian, halaman, mix, lirik, dan alamat suara. Semua tanpa masuk akun. */
#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define UA_WEB "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/140.0.0.0 Safari/537.36 gzip"
#define V_WEB "1.20260804.16.00"
volatile u32 terpakai;
const char *yt_kode(int n) { static char k[4]; k[0] = NEGARA[n][0][0] - 32; k[1] = NEGARA[n][0][1] - 32; return k; }
void enkode(char *o, int m, const char *s) { int n = 0; for (; *s && n < m - 4; s++) { u8 c = *s; if (((c | 32) >= 'a' && (c | 32) <= 'z') || (c >= '0' && c <= '9')) o[n++] = c; else n += sprintf(o + n, "%%%02X", c); } o[n] = 0; }
static void aman(char *o, int m, const char *s) { int n = 0; for (; *s && n < m - 3; s++) { if (*s == '"' || *s == '\\') o[n++] = '\\'; o[n++] = (u8)*s < 32 ? ' ' : *s; } o[n] = 0; }
/* ===== membaca butir ===== */
static int waktu(const char *s) { int v[3], n = 0; while (n < 3) { if (*s < '0' || *s > '9') return 0; int a = 0, k = 0; while (*s >= '0' && *s <= '9') a = a * 10 + *s++ - '0', k++; if (k > (n ? 2 : 3) || (n && k != 2)) return 0; v[n++] = a; if (!*s) break; if (*s != ':' && *s != '.') return 0; s++; } if (*s || n < 2) return 0; int d = n == 3 ? v[0] * 3600 + v[1] * 60 + v[2] : v[0] * 60 + v[1]; return d > 65000 ? 65000 : d; }
static void gbr(const char *p, char *o) {                                /* alamat sampul dipendekkan: ukuran dipasang lagi saat diambil */
    char u[420]; o[0] = 0; const char *t = p ? jj(p, "thumbnails.0.url") : 0; if (!t) return; jteks(t, u, sizeof u); if (!strncmp(u, "//", 2)) { memmove(u + 6, u, strlen(u) + 1); memcpy(u, "https:", 6); }
    char *v = strstr(u, "ytimg.com/vi/"); if (v) { snprintf(o, 20, "yt:%.11s", v + 13); return; } if (strstr(u, "googleusercontent.com") || strstr(u, "ggpht.com")) { char *q = strrchr(u, '='); if (q && q > strrchr(u, '/')) *q = 0; } if (strlen(u) < 160) strcpy(o, u);
}
static void tempel(char *o, int m, const char *s) { int n = strlen(o); salin(o + n, m - n, s); }
static void baca_run(const char *r, Lagu *l, int lagu) {                 /* runs keterangan: nama artis, album, durasi */
    int bag = 0, ada = 0; char t[120], i[64]; for (const char *q = jisi(r, 0); q; q = jisi(r, q)) { jteks(jj(q, "text"), t, sizeof t); if (!strcmp(t, " • ")) { bag++; if (!lagu && l->artis[0]) tempel(l->artis, sizeof l->artis, "  ·  "); continue; }
        int w = waktu(t); if (w && lagu) { l->dur = w; continue; } i[0] = 0; const char *b = jj(q, "navigationEndpoint.browseEndpoint.browseId"); if (b) jteks(b, i, sizeof i);
        if (!strncmp(i, "UC", 2) && !l->ida[0]) salin(l->ida, sizeof l->ida, i); if (!strncmp(i, "MPRE", 4)) { salin(l->idb, sizeof l->idb, i); if (lagu) continue; }
        if (!lagu || (bag == 0 && (!i[0] || !strncmp(i, "UC", 2)))) tempel(l->artis, sizeof l->artis, t), ada = 1; } (void)ada;
    int n = strlen(l->artis); while (n > 0 && l->artis[n - 1] == ' ') l->artis[--n] = 0;
}
static void jenisi(Butir *b, const char *idx) { salin(b->idx, sizeof b->idx, idx); b->jenis = !strncmp(idx, "MPRE", 4) ? B_ALBUM : !strncmp(idx, "UC", 2) || !strncmp(idx, "MPLA", 4) ? B_ARTIS : !strncmp(idx, "FEmusic_moods", 13) ? B_SUASANA : B_PLAYLIST; }
static int baris_(const char *p, Butir *b) {                             /* musicResponsiveListItemRenderer */
    char t[80]; Lagu *l = &b->l; const char *k = jj(p, "flexColumns"), *q = jisi(k, 0); if (!q) return 0; const char *t0 = jj(q, "musicResponsiveListItemFlexColumnRenderer.text"); jrun(t0, l->judul, sizeof l->judul); if (!l->judul[0]) return 0;
    const char *v = jj(p, "playlistItemData.videoId"); if (!v) v = jj(p, "overlay.musicItemThumbnailOverlayRenderer.content.musicPlayButtonRenderer.playNavigationEndpoint.watchEndpoint.videoId"); if (!v) v = jj(t0, "runs.0.navigationEndpoint.watchEndpoint.videoId");
    const char *i = jj(p, "navigationEndpoint.browseEndpoint.browseId"); t[0] = 0; if (i) jteks(i, t, sizeof t); if (t[0]) { if (!strncmp(t, "MPSP", 4) || !strncmp(t, "MPED", 4)) return 0; jenisi(b, t); } else if (v) { jteks(v, l->id, 12); if (strlen(l->id) != 11) return 0; } else return 0;   /* tanpa id video = tidak tersedia */
    int lagu = b->jenis == B_LAGU, c = 0; for (q = jisi(k, q); q; q = jisi(k, q), c++) { const char *r = jj(q, "musicResponsiveListItemFlexColumnRenderer.text.runs"); if (!r) continue; if (!c) baca_run(r, l, lagu); else if (lagu && !l->idb[0]) { const char *a = jj(r, "0.navigationEndpoint.browseEndpoint.browseId"); if (a) { jteks(a, t, sizeof t); if (!strncmp(t, "MPRE", 4)) salin(l->idb, 20, t); } } else if (!lagu && b->jenis != B_ARTIS && c == 1 && !l->artis[0]) baca_run(r, l, 0); }
    if (lagu) { jrun(jj(p, "fixedColumns.0.musicResponsiveListItemFixedColumnRenderer.text"), t, sizeof t); int w = waktu(t); if (w) l->dur = w; } gbr(jj(p, "thumbnail.musicThumbnailRenderer.thumbnail"), l->seni); return 1;
}
static int dua(const char *p, Butir *b) {                                /* musicTwoRowItemRenderer */
    char t[80]; Lagu *l = &b->l; jrun(jj(p, "title"), l->judul, sizeof l->judul); if (!l->judul[0]) return 0; const char *n = jj(p, "navigationEndpoint"), *v = jj(n, "browseEndpoint.browseId"); if (!v) v = 0;
    if (v) { jteks(v, t, sizeof t); if (!strncmp(t, "MPSP", 4) || !strncmp(t, "MPED", 4) || !strncmp(t, "FEmusic_library", 15)) return 0; jenisi(b, t); } else if ((v = jj(n, "watchEndpoint.videoId"))) { jteks(v, l->id, 12); if (strlen(l->id) != 11) return 0; } else if ((v = jj(n, "watchPlaylistEndpoint.playlistId"))) { char u[70]; jteks(v, t, 60); int bisa = strncmp(t, "RD", 2) || !strncmp(t, "RDCLAK", 6); snprintf(u, sizeof u, "%s%s", bisa ? "VL" : "", t); jenisi(b, u); } else return 0;
    baca_run(jj(p, "subtitle.runs"), l, b->jenis == B_LAGU); gbr(jj(p, "thumbnailRenderer.musicThumbnailRenderer.thumbnail"), l->seni); return 1;
}
static int panel_(const char *p, Lagu *l) { memset(l, 0, sizeof *l); char t[20]; jrun(jj(p, "title"), l->judul, sizeof l->judul); jteks(jj(p, "videoId"), l->id, 12); if (strlen(l->id) != 11 || !l->judul[0]) return 0; baca_run(jj(p, "longBylineText.runs"), l, 1); jrun(jj(p, "lengthText"), t, sizeof t); l->dur = waktu(t); gbr(jj(p, "thumbnail"), l->seni); return 1; }
static int suasana(const char *p, Butir *b) { char t[80]; jrun(jj(p, "buttonText"), b->l.judul, sizeof b->l.judul); jteks(jj(p, "clickCommand.browseEndpoint.browseId"), t, sizeof t); jteks(jj(p, "clickCommand.browseEndpoint.params"), b->param, sizeof b->param); if (strncmp(t, "FEmusic_moods", 13) || !b->param[0]) return 0; jenisi(b, t); const char *c = jj(p, "solid.leftStripeColor"); u32 v = c ? strtoul(c, 0, 10) : 0; b->warna = 0xff000000u | (v & 255) << 16 | (v & 0xff00) | (v >> 16 & 255); return 1; }
/* ===== penerima ===== */
typedef struct { Halaman *h; u32 gen; int rak, tutup, daftar, album; char judul[52]; Lagu *o; int n, maks; char *lirik, sebelum[12]; int maju; } Tmp;
static int ini(Tmp *t) { return t->h->gen == t->gen; }
static void tambah(Tmp *t, Butir *b) {
    Halaman *h = t->h; kunci(KU_DATA); if (ini(t) && h->n < MAXBT) {
        if (t->judul[0] || !h->nrak) { if (h->nrak < MAXRAK) { salin(h->rak[h->nrak], 52, t->judul); h->rp[h->nrak] = 0; h->gx[h->nrak] = 0; h->nrak++; t->tutup = 0; } else t->tutup = 1; t->judul[0] = 0; }
        if (!t->tutup) { b->rak = h->nrak - 1; if (b->jenis == B_LAGU) { if (!b->l.seni[0] && t->album) strcpy(b->l.seni, h->seni); if (!b->l.artis[0] && t->album) salin(b->l.artis, sizeof b->l.artis, h->sub); if (t->album && !b->l.idb[0]) salin(b->l.idb, 20, h->id); } b->no = h->n; h->b[h->n++] = *b; if (h->st == KJ_JALAN && h->n > 5) h->st = KJ_OK; } berubah = 1; t->maju = 1; } lepas(KU_DATA);
}
static int m_hal(Json *j, const char *n) {
    Tmp *t = j->p; if (n[0] == 't') return !strcmp(n, "title") && j->d > 1 && !strcmp(j->nm[j->d - 2], "musicShelfRenderer") && !t->daftar; if (n[0] == 'g') return !strcmp(n, "gridHeaderRenderer"); if (n[0] == 'c') return !strcmp(n, "continuationItemRenderer"); if (n[0] == 'n') return !strcmp(n, "nextContinuationData"); if (n[0] == 'p') return !strcmp(n, "playlistPanelVideoRenderer") && !json_di(j, "counterpart"); if (strncmp(n, "music", 5)) return 0; n += 5;
    return !strcmp(n, "ResponsiveListItemRenderer") || (!t->daftar && (!strcmp(n, "TwoRowItemRenderer") || !strcmp(n, "NavigationButtonRenderer") || !strcmp(n, "CarouselShelfBasicHeaderRenderer"))) || !strcmp(n, "ResponsiveHeaderRenderer") || !strcmp(n, "ImmersiveHeaderRenderer") || !strcmp(n, "DetailHeaderRenderer") || !strcmp(n, "VisualHeaderRenderer");
}
static void o_hal(Json *j, const char *n, const char *p, int z) {
    (void)z; Tmp *t = j->p; Halaman *h = t->h; static Butir b; memset(&b, 0, sizeof b); if (!ini(t)) return;
    if (!strcmp(n, "musicResponsiveListItemRenderer")) { if (baris_(p, &b)) tambah(t, &b); } else if (!strcmp(n, "musicTwoRowItemRenderer")) { if (dua(p, &b)) tambah(t, &b); } else if (!strcmp(n, "musicNavigationButtonRenderer")) { if (suasana(p, &b)) tambah(t, &b); } else if (!strcmp(n, "playlistPanelVideoRenderer")) { if (panel_(p, &b.l)) tambah(t, &b); }
    else if (!strcmp(n, "title") || !strcmp(n, "gridHeaderRenderer") || !strcmp(n, "musicCarouselShelfBasicHeaderRenderer")) jrun(n[0] == 't' ? p : jj(p, "title"), t->judul, 52);
    else if (!strcmp(n, "nextContinuationData") || !strcmp(n, "continuationItemRenderer")) { int rk = json_di(j, "musicPlaylistShelfRenderer") || json_di(j, "musicShelfRenderer") || json_di(j, "musicPlaylistShelfContinuation") || json_di(j, "musicShelfContinuation") || json_di(j, "continuationItems") || json_di(j, "playlistPanelRenderer"); if (t->daftar ? !rk : json_di(j, "musicShelfRenderer")) return; int b_ = n[0] == 'c'; kunci(KU_DATA); if (ini(t)) { h->tokj = b_ ? 'b' : 'c'; if (jteks(jj(p, b_ ? "continuationEndpoint.continuationCommand.token" : "continuation"), h->tok, sizeof h->tok) > (int)sizeof h->tok - 6) h->tok[0] = 0; } lepas(KU_DATA); }
    else if (h->id[0] != 'F') { static char a[96], c[96], e[96], s[160]; jrun(jj(p, "title"), a, 96); c[0] = 0; Lagu l; memset(&l, 0, sizeof l); const char *g = jj(p, "straplineTextOne.runs"); if (g) { baca_run(g, &l, 0); salin(c, 96, l.artis); } if (!c[0] && !t->album) jrun(jj(p, "secondSubtitle"), c, 96); if (!c[0]) jrun(jj(p, "subtitle"), c, 96); g = jj(p, "thumbnail.musicThumbnailRenderer.thumbnail"); if (!g) g = jj(p, "thumbnail.croppedSquareThumbnailRenderer.thumbnail"); gbr(g, s); (void)e; kunci(KU_DATA); if (ini(t)) { if (a[0]) strcpy(h->judul, a); if (c[0]) strcpy(h->sub, c); if (s[0]) strcpy(h->seni, s); berubah = 1; } lepas(KU_DATA); }
}
static int s_json(Http *h, const u8 *p, int n) { terpakai = plat_ms(); return json_suap(h->p, p, n); }
static int s_kep(Http *h) { return h->status != 200; }
static Json *js; static Http *ha;
static int siapkan(void) { if (!js) { js = calloc(1, sizeof *js); if (js) js->r = malloc(JBUF); ha = calloc(1, sizeof *ha); } return js && js->r && ha; }
static int tolak(char *g, const char *n) { if (ha->status > 0) snprintf(g, 72, T_("%s refused (%d)"), n, ha->status); else salin(g, 72, ha->galat); return 0; }
static int minta_(const char *jalan, const char *badan, volatile int *batal, char *g) {   /* POST ke music.youtube.com */
    static char kr[4200]; memset(ha, 0, sizeof *ha); snprintf(ha->url, sizeof ha->url, "https://music.youtube.com/youtubei/v1/%s%cprettyPrint=false", jalan, strchr(jalan, '?') ? '&' : '?');
    snprintf(kr, sizeof kr, "{\"context\":{\"client\":{\"clientName\":\"WEB_REMIX\",\"clientVersion\":\"" V_WEB "\",\"hl\":\"%s\",\"gl\":\"%s\"}}%s%s}", S.bahasa ? "id" : "en", yt_kode(S.negara), badan[0] ? "," : "", badan);
    ha->ua = UA_WEB; ha->tambah = "Origin: https://music.youtube.com\r\nX-YouTube-Client-Name: 67\r\nX-YouTube-Client-Version: " V_WEB "\r\n"; ha->kirim = kr; ha->gzip = 1; ha->jalur = 1; ha->batal = batal; ha->kepala = s_kep; ha->isi = s_json; ha->p = js; json_mulai(js); int r = http_get(ha); return r == 200 ? 1 : tolak(g, "YouTube Music");
}
static int kirim_hal(Tmp *t, const char *jalan, const char *badan, volatile int *batal, char *g) { js->mau = m_hal; js->obj = o_hal; js->teks = 0; js->p = t; return minta_(jalan, badan, batal, g); }
static void atur_tmp(Tmp *t, Halaman *h, u32 gen) { memset(t, 0, sizeof *t); t->h = h; t->gen = gen; t->album = !strncmp(h->id, "MPRE", 4); t->daftar = t->album || !strncmp(h->id, "VL", 2) || !strncmp(h->id, "RD", 2) || !strcmp(h->id, "cari"); }
int yt_halaman(Halaman *h, u32 gen, volatile int *batal, char *g) {
    if (!siapkan()) { strcpy(g, T_("Not enough memory")); return 0; } Tmp t; atur_tmp(&t, h, gen); static char b[700], q[300]; 
    if (!strcmp(h->id, "cari")) { aman(q, sizeof q, h->judul); snprintf(b, sizeof b, "\"query\":\"%s\",\"params\":\"%s\"", q, h->param); return kirim_hal(&t, "search", b, batal, g); }
    if (!strncmp(h->id, "RD", 2)) { snprintf(b, sizeof b, "\"enablePersistentPlaylistPanel\":true,\"isAudioOnly\":true,\"tunerSettingValue\":\"AUTOMIX_SETTING_NORMAL\",\"playlistId\":\"%s\"", h->id); return kirim_hal(&t, "next", b, batal, g); }
    if (!strcmp(h->id, "FEmusic_charts")) {                              /* tangga lagu, lalu rilis baru dan suasana */
        snprintf(b, sizeof b, "\"browseId\":\"FEmusic_charts\",\"formData\":{\"selectedValues\":[\"%s\"]}", yt_kode(S.negara)); int r = kirim_hal(&t, "browse", b, batal, g); if (*batal || !ini(&t)) return 0; t.judul[0] = 0; h->tok[0] = 0; char g2[72] = ""; int r2 = kirim_hal(&t, "browse", "\"browseId\":\"FEmusic_explore\"", batal, g2); h->tok[0] = 0; return r | r2; }
    int n = snprintf(b, sizeof b, "\"browseId\":\"%s\"", h->id); if (h->param[0]) snprintf(b + n, sizeof b - n, ",\"params\":\"%s\"", h->param); int r = kirim_hal(&t, "browse", b, batal, g);
    if (r && !strcmp(h->id, "FEmusic_home")) for (int i = 0; i < 2 && h->tok[0] && !*batal && ini(&t); i++) if (!yt_lanjut(h, gen, batal, g)) break;
    return r;
}
int yt_lanjut(Halaman *h, u32 gen, volatile int *batal, char *g) {
    if (!siapkan()) return 0; Tmp t; atur_tmp(&t, h, gen); static char u[2900], e[2700]; kunci(KU_DATA); strcpy(e, h->tok); int j = h->tokj; h->tok[0] = 0; lepas(KU_DATA); if (!e[0]) return 0; const char *jn = !strcmp(h->id, "cari") ? "search" : !strncmp(h->id, "RD", 2) ? "next" : "browse";
    if (j == 'b') { snprintf(u, sizeof u, "\"continuation\":\"%s\"", e); return kirim_hal(&t, jn, u, batal, g); } if (strlen(e) > 1300) return 0; snprintf(u, sizeof u, "%s?ctoken=%s&continuation=%s&type=next", jn, e, e); return kirim_hal(&t, u, "", batal, g);
}
/* ===== mix ===== */
static int m_mix(Json *j, const char *n) { return !strcmp(n, "playlistPanelVideoRenderer") && !json_di(j, "counterpart"); }
static void o_mix(Json *j, const char *n, const char *p, int z) { (void)n; (void)z; Tmp *t = j->p; if (t->o && t->n < t->maks && panel_(p, &t->o[t->n])) t->n++; }
static void t_mix(Json *j, const char *n, const char *v) { Tmp *t = j->p; if (t->lirik && !strncmp(v, "MPLY", 4) && !strcmp(n, "browseId")) salin(t->lirik, 48, v); }
static volatile int tak_batal;
int yt_mix(const char *id, Lagu *o, int maks, char *lirik, char *g) {
    if (!siapkan()) return 0; Tmp t; memset(&t, 0, sizeof t); t.o = o; t.maks = maks; t.lirik = lirik; if (lirik) lirik[0] = 0; char b[300]; snprintf(b, sizeof b, "\"enablePersistentPlaylistPanel\":true,\"isAudioOnly\":true,\"tunerSettingValue\":\"AUTOMIX_SETTING_NORMAL\",\"videoId\":\"%s\",\"playlistId\":\"RDAMVM%s\",\"params\":\"wAEB\"", id, id);
    js->mau = m_mix; js->obj = o_mix; js->teks = t_mix; js->p = &t; int r = minta_("next", b, &tak_batal, g); js->teks = 0; return r ? t.n : -1;
}
/* ===== alamat suara ===== */
/* Aplikasi mana yang ditiru saat meminta alamat suara. YouTube kadang menutup salah satunya; klien.txt di folder aplikasi bisa menggantikan daftar ini tanpa memasang versi baru. */
typedef struct { char nama[24], no[6], versi[20], merek[16], model[24], os[16], osv[20], ua[190]; } Klien;
static Klien KL[6] = {
    {"VISIONOS", "101", "1.04", "Apple", "RealityDevice17,1", "visionOS", "26.6.0.23O770", "com.google.visionos.youtube/1.04(RealityDevice17,1; U; CPU visionOS 26_6_0 like Mac OS X; ID) gzip"},
    {"IOS_PRODUCER", "92", "0.147.945", "Apple", "iPhone16,2", "iPhone", "18.3.2.22D82", "com.google.ios.ytcreator/0.147.945 (iPhone16,2; U; CPU iOS 18_3_2 like Mac OS X;) gzip"},
    {"ANDROID_VR", "28", "1.65.10", "Oculus", "Quest 3", "Android", "12L", "com.google.android.apps.youtube.vr.oculus/1.65.10 (Linux; U; Android 12L; eureka-user Build/SQ3A.220605.009.A1) gzip"}};
static int nkl = 3, kl_baca;
int yt_nklien(void) {
    if (!kl_baca) { kl_baca = 1; static char t[2400]; int z = plat_read("klien.txt", t, sizeof t - 1); if (z > 20) { t[z < (int)sizeof t ? z : (int)sizeof t - 1] = 0; int n = 0; for (char *p = t; *p && n < 6;) { char *e = p + strcspn(p, "\r\n"), c = *e; *e = 0; Klien k; memset(&k, 0, sizeof k); struct { char *o; int m; } f[] = {{k.nama, 24}, {k.no, 6}, {k.versi, 20}, {k.merek, 16}, {k.model, 24}, {k.os, 16}, {k.osv, 20}, {k.ua, 190}}; int i = 0; if (*p != '#') for (char *q = p; i < 8; i++) { char *x = i < 7 ? strchr(q, '|') : 0; if (x) *x = 0; else if (i < 7) break; salin(f[i].o, f[i].m, q); q = x + 1; } if (i == 8) KL[n++] = k; p = c ? e + 1 : e; } if (n) nkl = n; } } return nkl;
}
static char vis[600]; void yt_tamu_baru(void) { vis[0] = 0; } const char *yt_nama(int k) { return KL[k].nama; } static Json *jb; static Http *hb; static void t_vis(Json *j, const char *n, const char *v) { (void)j; if (!strcmp(n, "visitorData")) salin(vis, sizeof vis, v); } static int m_nol(Json *j, const char *n) { (void)j; (void)n; return 0; }
typedef struct { Alir *a; int itag, bagus, hidup; char st[24], alasan[72]; } Cari;
static int m_alir(Json *j, const char *n) { return !strcmp(n, "adaptiveFormats") || !strcmp(n, "playabilityStatus") || (!strcmp(n, "videoDetails") && j->d == 2); }
static void o_alir(Json *j, const char *n, const char *p, int z) {
    (void)z; Cari *c = j->p; if (n[0] == 'p') { jteks(jj(p, "status"), c->st, 24); jteks(jj(p, "reason"), c->alasan, 72); return; } if (n[0] == 'v') { const char *q = jj(p, "isLive"); c->hidup = q && *q == 't'; if (!c->a->dur) c->a->dur = jangka(jj(p, "lengthSeconds"), 0) * 1000; return; }
    int it = jangka(jj(p, "itag"), 0); if (it == 160 || it == 133) { int mau = S.vmutu ? 133 : 160; const char *u = jj(p, "url"); int ix = jangka(jj(p, "indexRange.end"), 0); if (u && ix > 0 && c->a->vitag != mau) { jteks(u, c->a->vurl, sizeof c->a->vurl); c->a->vbyte = jangka(jj(p, "contentLength"), 0); c->a->vidx = ix; c->a->vitag = it; } return; } if (it != 140 && it != 139) return; const char *u = jj(p, "url"); if (!u) return; int nilai = it == c->itag ? 4 : 1; const char *t = jj(p, "audioTrack"); if (!t) nilai += 2; else { const char *d = jj(t, "audioIsDefault"); if (d && *d == 't') nilai += 2; } const char *dr = jj(p, "isDrc"); if (dr && *dr == 't') nilai--; if (nilai <= c->bagus) return;   /* video bersulih suara: ambil suara aslinya */
    c->bagus = nilai; jteks(u, c->a->url, sizeof c->a->url); c->a->byte = jangka(jj(p, "contentLength"), 0); c->a->itag = it; c->a->dur = jangka(jj(p, "approxDurationMs"), c->a->dur); const char *l = jj(p, "loudnessDb"); c->a->db = l ? strtof(l, 0) : 0;
}
static void t_alir(Json *j, const char *n, const char *v) { Cari *c = j->p; if (!strcmp(n, "hlsManifestUrl")) salin(c->a->hls, sizeof c->a->hls, v); }
static void konteks(char *o, int m, const Klien *k) { snprintf(o, m, "\"context\":{\"client\":{\"clientName\":\"%s\",\"clientVersion\":\"%s\",\"deviceMake\":\"%s\",\"deviceModel\":\"%s\",\"osName\":\"%s\",\"osVersion\":\"%s\",\"hl\":\"en\",\"gl\":\"%s\"%s%s%s}}", k->nama, k->versi, k->merek, k->model, k->os, k->osv, yt_kode(S.negara), vis[0] ? ",\"visitorData\":\"" : "", vis, vis[0] ? "\"" : ""); }
static int pos_b(const Klien *k, const char *u, const char *kr, volatile int *batal) { static char tb[900]; memset(hb, 0, sizeof *hb); strcpy(hb->url, u); snprintf(tb, sizeof tb, "X-YouTube-Client-Name: %s\r\nX-YouTube-Client-Version: %s\r\nX-Goog-Api-Format-Version: 2\r\n%s%s%s", k->no, k->versi, vis[0] ? "X-Goog-Visitor-Id: " : "", vis, vis[0] ? "\r\n" : ""); hb->ua = k->ua; hb->tambah = tb; hb->kirim = kr; hb->gzip = 1; hb->jalur = 3; hb->sabar = 12000; hb->batal = batal; hb->kepala = s_kep; hb->isi = s_json; hb->p = jb; json_mulai(jb); return http_get(hb); }
static int yt_siap_b(void) { if (!jb) { jb = calloc(1, sizeof *jb); if (jb) jb->r = malloc(JBUF); hb = calloc(1, sizeof *hb); } return jb && jb->r && hb; }
static int alir_(const char *id, int kl, Alir *a, volatile int *batal, char *g) {
    if (!yt_siap_b()) { strcpy(g, T_("Not enough memory")); return -1; } const Klien *k = &KL[kl]; static char kt[1400], kr[1700], u[200];
    for (int coba = 0; coba < 2; coba++) {
        if (!vis[0]) { konteks(kt, sizeof kt, k); snprintf(kr, sizeof kr, "{%s}", kt); jb->mau = m_nol; jb->obj = 0; jb->teks = t_vis; jb->p = 0; if (pos_b(k, "https://youtubei.googleapis.com/youtubei/v1/visitor_id?prettyPrint=false", kr, batal) < 0) { salin(g, 72, hb->galat); return -1; } }
        static const char A[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"; u8 r[28]; char cpn[17], t[13]; plat_acak(r, 28); for (int i = 0; i < 16; i++) cpn[i] = A[r[i] & 63]; cpn[16] = 0; for (int i = 0; i < 12; i++) t[i] = A[r[16 + i] & 63]; t[12] = 0;
        konteks(kt, sizeof kt, k); snprintf(kr, sizeof kr, "{%s,\"videoId\":\"%s\",\"cpn\":\"%s\",\"contentCheckOk\":true,\"racyCheckOk\":true}", kt, id, cpn); snprintf(u, sizeof u, "https://youtubei.googleapis.com/youtubei/v1/player?prettyPrint=false&t=%s&id=%s", t, id);
        memset(a, 0, sizeof *a); a->ua = k->ua; Cari c = {.a = a, .itag = S.mutu ? 139 : 140}; jb->mau = m_alir; jb->obj = o_alir; jb->teks = t_alir; jb->p = &c; int s = pos_b(k, u, kr, batal); if (*batal) return -1; if (s < 0) { salin(g, 72, hb->galat); return -1; }
        if (s == 200 && c.hidup) { strcpy(g, T_("Live streams are not supported yet")); return 0; } if (s == 200 && (a->url[0] || a->hls[0]) && !strcmp(c.st, "OK")) { a->dibatasi = strstr(a->url, "52227522") != 0; return 1; }   /* percobaan YouTube: alamat ini hanya melayani awal lagu */
        if (s != 200) snprintf(g, 72, T_("YouTube refused (%d)"), s); else if (strstr(c.alasan, "bot") || !strcmp(c.st, "LOGIN_REQUIRED")) strcpy(g, T_("YouTube asks for a sign-in for this song")); else if (c.alasan[0]) salin(g, 72, c.alasan); else strcpy(g, T_("YouTube gave no audio address"));
        if (coba || (s == 200 && strcmp(c.st, "LOGIN_REQUIRED"))) break; vis[0] = 0;                /* identitas tamu yang basi: minta yang baru sekali */
    } return 0;
}
int yt_alir(const char *id, int kl, Alir *a, volatile int *batal, char *g) { kunci(KU_ALIR); int r = *batal ? -1 : alir_(id, kl, a, batal, g); lepas(KU_ALIR); return r; }   /* dipakai utas suara dan utas video */
/* identitas tamu dan sambungan disiapkan sebelum lagu pertama dipilih, supaya suaranya lebih cepat mulai */
void yt_hangat(volatile int *batal) { static char kt[1400], kr[1500]; if (vis[0] || !yt_siap_b()) return; const Klien *k = &KL[0]; konteks(kt, sizeof kt, k); snprintf(kr, sizeof kr, "{%s}", kt); jb->mau = m_nol; jb->obj = 0; jb->teks = t_vis; jb->p = 0; pos_b(k, "https://youtubei.googleapis.com/youtubei/v1/visitor_id?prettyPrint=false", kr, batal); }
/* ===== lirik ===== */
typedef struct { char *b; int n, m; } Tp; static int s_tp(Http *h, const u8 *p, int n) { Tp *t = h->p; int k = t->m - 1 - t->n; if (n > k) n = k; memcpy(t->b + t->n, p, n); t->n += n; terpakai = plat_ms(); return t->n >= t->m - 1; }
static int lrc(char *s, Brs *b, int m) {                                 /* "[01:23.45] teks" */
    int n = 0; for (char *p = s; *p && n < m;) { char *e = p + strcspn(p, "\n"), c = *e; *e = 0; int a, d, h, k = 0; if (sscanf(p, "[%d:%d%n", &a, &d, &k) == 2 && k) { h = 0; char *q = p + k; if (*q == '.' || *q == ':') { q++; int f = 100; while (*q >= '0' && *q <= '9') { h += (*q++ - '0') * f; f /= 10; } } if (*q == ']') { q++; while (*q == ' ') q++; b[n].ms = a * 60000 + d * 1000 + h; salin(b[n].t, 120, *q ? q : "♪"); n++; } } if (!c) break; p = e + 1; } return n;
}
static int polos(char *s, Brs *b, int m) { int n = 0; for (char *p = s; *p && n < m;) { char *e = p + strcspn(p, "\n"), c = *e; *e = 0; int z = strlen(p); while (z && (p[z - 1] == '\r' || p[z - 1] == ' ')) p[--z] = 0; if (z || (n && b[n - 1].t[0])) { b[n].ms = -1; salin(b[n++].t, 120, p); } if (!c) break; p = e + 1; } return n; }
static void inti(char *o, int m, const char *s, int artis) { salin(o, m, s); for (char *p = o + 1; *o && *p; p++) if ((*p == '(' || *p == '[' || *p == '|') || (artis && (*p == ',' || *p == '&')) || (!artis && !strncmp(p, " - ", 3) && strstr(p, "ideo"))) { *p = 0; break; } int n = strlen(o); while (n && o[n - 1] == ' ') o[--n] = 0; }
static int dari_lrclib(const char *o, Brs *b, int m, char *t, int z) { const char *p = jj(o, "syncedLyrics"); int n = 0; if (p && *p == '"' && jteks(p, t, z) > 10) n = lrc(t, b, m); if (n < 3) { p = jj(o, "plainLyrics"); n = p && *p == '"' && jteks(p, t, z) > 10 ? polos(t, b, m) : 0; } return n; }
static Brs *lo; static int lm_, ln_; static int m_lr(Json *j, const char *n) { (void)j; return !strcmp(n, "timedLyricsData") || !strcmp(n, "musicDescriptionShelfRenderer"); }
static void o_lr(Json *j, const char *n, const char *p, int z) { (void)z; (void)j; if (n[0] == 't') { if (ln_ >= lm_) return; const char *w = jj(p, "cueRange.startTimeMilliseconds"); jteks(jj(p, "lyricLine"), lo[ln_].t, 120); if (!w) return; lo[ln_++].ms = jangka(w, 0); } else { char *t = malloc(9000); if (t) { jrun(jj(p, "description"), t, 9000); ln_ = polos(t, lo, lm_); free(t); } } }
int yt_lirik(const Lagu *l, Brs *b, int m, char *sb) {
    if (!siapkan()) return 0; int n = 0; enum { Z = 60000 }; char *t = malloc(Z), *u = malloc(12000); char j[100], a[80], ej[300], ea[240]; if (!t || !u) goto beres; inti(j, sizeof j, l->judul, 0); inti(a, sizeof a, l->artis, 1); enkode(ej, sizeof ej, j); enkode(ea, sizeof ea, a);
    for (int k = 0; k < 2 && !n; k++) {                                   /* 0 cocok persis, 1 pencarian */
        Tp x = {t, 0, Z}; memset(ha, 0, sizeof *ha); snprintf(ha->url, sizeof ha->url, k ? "https://lrclib.net/api/search?track_name=%s&artist_name=%s" : "https://lrclib.net/api/get?track_name=%s&artist_name=%s&duration=%d", ej, ea, l->dur); if (!k && !l->dur) continue; ha->gzip = 1; ha->kepala = s_kep; ha->isi = s_tp; ha->p = &x; int r = http_get(ha); if (r < 0) break; t[x.n] = 0; if (r != 200) continue;
        if (!k) n = dari_lrclib(t, b, m, u, 12000); else for (const char *q = jisi(t, 0); q && !n; q = jisi(t, q)) { const char *d = jj(q, "duration"); int w = d ? atoi(d) : 0; if (l->dur && abs(w - l->dur) > 4) continue; n = dari_lrclib(q, b, m, u, 12000); } }
    if (n) { strcpy(sb, "LRCLIB"); goto beres; } char g[72], li[48]; if (yt_mix(l->id, 0, 0, li, g) < 0 || !li[0]) goto beres; lo = b; lm_ = m; ln_ = 0; js->mau = m_lr; js->obj = o_lr; js->teks = 0; js->p = 0;
    static char kr[500]; memset(ha, 0, sizeof *ha); strcpy(ha->url, "https://music.youtube.com/youtubei/v1/browse?prettyPrint=false&fields=contents/elementRenderer/newElement/type/componentType/model/timedLyricsModel/lyricsData/timedLyricsData(lyricLine,cueRange)"); snprintf(kr, sizeof kr, "{\"context\":{\"client\":{\"clientName\":\"ANDROID_MUSIC\",\"clientVersion\":\"9.50.51\",\"hl\":\"en\",\"gl\":\"%s\"}},\"browseId\":\"%s\"}", yt_kode(S.negara), li);
    ha->ua = "com.google.android.apps.youtube.music/9.50.51 (Linux; U; Android 14) gzip"; ha->tambah = "X-YouTube-Client-Name: 21\r\nX-YouTube-Client-Version: 9.50.51\r\n"; ha->kirim = kr; ha->gzip = 1; ha->jalur = 1; ha->kepala = s_kep; ha->isi = s_json; ha->p = js; json_mulai(js); http_get(ha);
    if (ln_ < 3) { ln_ = 0; char bd[80]; snprintf(bd, 80, "\"browseId\":\"%s\"", li); minta_("browse", bd, &tak_batal, g); } n = ln_; if (n) strcpy(sb, "YouTube Music");
beres: free(t); free(u); return n;
}
