/* Video YouTube: utas "video-net" mengunduh MP4 berpenggal (H.264) ke cincin di memori, utas "video" mendekode dengan libavcodec.
   Jam = suara: gambar selalu mengikuti putar_pos(); kalau CPU tidak sempat, yang dikorbankan gambarnya, bukan suaranya. */
#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <libavcodec/avcodec.h>
#define B4(p) ((u32)(p)[0] << 24 | (p)[1] << 16 | (p)[2] << 8 | (p)[3])
#define CC(s) ((u32)(s)[0] << 24 | (s)[1] << 16 | (s)[2] << 8 | (s)[3])
#define RING (1 << 20)
#define POTONG (192 << 10)
#define NSL 5
#define MSEG 3000
volatile Vid V_; static volatile int mau;                                 /* mau: layar video terbuka */
static u8 *cin; static volatile u32 cr_, cw_;                             /* cincin satu penulis satu pembaca; angka terus naik */
static volatile u32 vid_id, sg_minta, sg_dapat; static volatile int sg_ke, siap_;   /* siap_: moov dan sidx lagu vid_id sudah terbaca */
static u32 *seg_of; static s32 *seg_ms; static volatile int nseg; static u8 ekstra[512]; static int nekstra; static u32 skala, dur_tetap; static s32 geser_mula; static int vbyte;
/* ================= kotak MP4 ================= */
static const u8 *cari_kotak(const u8 *b, const u8 *e, const char *t, int *n) { for (const u8 *p = b; p + 8 <= e; p++) if (p[4] == (u8)t[0] && !memcmp(p + 4, t, 4)) { u32 z = B4(p); if (z >= 8 && z <= (u32)(e - p)) { *n = z - 8; return p + 8; } } return 0; }
static int baca_awal(const u8 *b, int n) {                                /* moov + sidx */
    const u8 *e = b + n, *q; int z; if (!(q = cari_kotak(b, e, "mdhd", &z)) || z < 24) return 0; skala = q[0] ? B4(q + 20) : B4(q + 12); if (!skala) return 0;
    if (!(q = cari_kotak(b, e, "avcC", &z)) || z < 7 || z > (int)sizeof ekstra || (q[4] & 3) != 3) return 0; memcpy(ekstra, q, z); nekstra = z;
    dur_tetap = 0; if ((q = cari_kotak(b, e, "trex", &z)) && z >= 24) dur_tetap = B4(q + 12); geser_mula = 0; if ((q = cari_kotak(b, e, "elst", &z)) && z >= 20 && B4(q + 4) == 1) { s32 m = q[0] ? (z >= 28 ? (s32)B4(q + 20) : 0) : (s32)B4(q + 12); if (m > 0) geser_mula = m; }
    if (!(q = cari_kotak(b, e, "sidx", &z)) || z < 24) return 0; const u8 *ak = q + z; u32 sk = B4(q + 8); int v = q[0]; q += 12; uint64_t t = v ? (uint64_t)B4(q) << 32 | B4(q + 4) : B4(q), o = v ? B4(q + 12) : B4(q + 4); q += v ? 16 : 8; int k = q[2] << 8 | q[3]; q += 4; if (!sk || !k || k > MSEG || q + k * 12 > ak) return 0; o += ak - b;
    for (int i = 0; i < k; i++, q += 12) { if (q[0] & 128) return 0; seg_of[i] = o; seg_ms[i] = t * 1000 / sk; o += B4(q); t += B4(q + 4); } seg_of[k] = o; seg_ms[k] = t * 1000 / sk; nseg = k; return 1;
}
static int seg_di(int ms) { int a = 0, b = nseg - 1; while (a < b) { int t = (a + b + 1) / 2; if (seg_ms[t] <= ms) a = t; else b = t - 1; } return a; }
/* ================= jaringan ================= */
static Alir va; static Http hv; static u8 *aw_; static int naw, masuk; static u32 gen_n; static char gv[72];
static int masih(void) { return mau && vid_id == P_.id && sg_minta == gen_n; }
static int v_kep(Http *h) { return h->status != 200 && h->status != 206; }
static int v_awal(Http *h, const u8 *p, int n) { (void)h; if (naw + n > 65536) return 1; memcpy(aw_ + naw, p, n); naw += n; return !mau; }
static int v_isi(Http *h, const u8 *p, int n) { (void)h; if (!masih() || RING - (int)(cw_ - cr_) < n) return 1; u32 w = cw_ & (RING - 1); int k = RING - w; if (k > n) k = n; memcpy(cin + w, p, k); memcpy(cin, p + k, n - k); __sync_synchronize(); cw_ += n; masuk += n; return 0; }   /* bukan 0 = hentikan */
static int minta_(int a, int b, int (*isi)(Http *, const u8 *, int)) { memset(&hv, 0, sizeof hv); snprintf(hv.url, sizeof hv.url, "%s&range=%d-%d", va.vurl, a, b); hv.ua = va.ua; hv.jalur = 5; hv.sabar = 9000; hv.kepala = v_kep; hv.isi = isi; terpakai = plat_ms(); return http_get(&hv); }
static int alamat(const char *id, int baru) {                             /* 1 siap; baru = alamat lama ditolak */
    static volatile int bt; char g[72] = ""; bt = 0; if (!siap_wifi(&bt, gv, 72)) return 0;
    for (int kl = 0, ul = 0; kl < yt_nklien() && mau && vid_id == P_.id;) {
        if (baru) { yt_tamu_baru(); baru = 0; } int r = yt_alir(id, kl, &va, &bt, g); if (r <= 0 || !va.vurl[0]) { salin(gv, 72, g[0] ? g : T_("This song has no video")); if (r < 0 && ++ul < 3) { plat_tidur(500); continue; } kl++; ul = 0; continue; }
        if (strstr(va.vurl, "52227522") && ul < 3) { ul++; baru = 1; continue; }
        naw = 0; r = minta_(0, va.vidx, v_awal); if (r > 0 && r < 300 && naw > va.vidx && baca_awal(aw_, naw)) { vbyte = va.vbyte; if (vbyte <= 0) vbyte = seg_of[nseg]; return 1; }
        if (r > 0 && r < 300) snprintf(gv, 72, "%s", T_("Video format not recognised")); else if (r > 0) snprintf(gv, 72, T_("The video server refused (%d)"), r); else salin(gv, 72, hv.galat); if (++ul < 3) baru = 1; else { kl++; ul = 0; } }
    return 0;
}
static void utas_net(void) {
    for (;;) {
        if (!mau) { plat_tidur(40); continue; }
        if (!cin) { cin = malloc(RING); aw_ = malloc(65536); seg_of = malloc((MSEG + 1) * 4); seg_ms = malloc((MSEG + 1) * 4); if (!cin || !aw_ || !seg_of || !seg_ms) { free(cin); free(aw_); free(seg_of); free(seg_ms); cin = aw_ = 0; seg_of = 0; seg_ms = 0; salin((char *)V_.galat, 72, T_("Not enough memory")); V_.st = 3; while (mau) plat_tidur(60); continue; } }
        char id[12] = ""; kunci(KU_DATA); u32 ni = P_.id; if (ni && nq && qi < nq && cincang(Q[urut[qi]].id) == ni) strcpy(id, Q[urut[qi]].id); lepas(KU_DATA); if (!id[0]) { plat_tidur(40); continue; }
        siap_ = 0; vid_id = ni; V_.st = 1; __sync_synchronize(); while (V_.dek) plat_tidur(5);        /* dekoder melepas lagu sebelumnya */
        if (!alamat(id, 0)) { if (mau && vid_id == P_.id) { salin((char *)V_.galat, 72, gv); V_.st = 3; berubah = 1; while (mau && vid_id == P_.id) plat_tidur(60); } continue; }
        cr_ = cw_ = 0; sg_ke = seg_di(putar_pos() + 200); sg_minta++; siap_ = 1; int of = 0, gagal = 0, tolak = 0;
        while (mau && vid_id == P_.id) {
            if (gen_n != sg_minta || !of) { gen_n = sg_minta; cr_ = cw_ = 0; of = seg_of[sg_ke]; __sync_synchronize(); sg_dapat = gen_n; }
            if (of >= vbyte || RING - (int)(cw_ - cr_) < POTONG) { plat_tidur(20); continue; }
            int b = of + POTONG - 1; if (b >= vbyte) b = vbyte - 1; masuk = 0; int r = minta_(of, b, v_isi); of += masuk; if (!masih()) continue; if (masuk) gagal = 0; if (of > b) continue;
            if (r >= 400 && ++tolak <= 4) { if (alamat(id, 1)) continue; } else if (r < 400 && ++gagal < 12) { plat_tidur(600); siap_wifi(0, gv, 72); continue; }
            if (r >= 400) snprintf(gv, 72, T_("The video server refused (%d)"), r); else salin(gv, 72, hv.galat); salin((char *)V_.galat, 72, gv); V_.st = 3; berubah = 1; while (mau && vid_id == P_.id) plat_tidur(60); }
        siap_ = 0;
    }
}
/* ================= gambar ================= */
typedef struct { u16 *px; volatile s32 pts; volatile int st; } Slot; static Slot sl[NSL]; static int tw_, th_, kini_ = -1;   /* st 0 kosong, 1 siap, 2 tampil */
static u16 KR[900], KG[900], KB[900]; static s16 yT[256], rV[256], gU[256], gV[256], bU[256];
static void tabel(void) { if (KG[899]) return; for (int i = 0; i < 256; i++) { yT[i] = 322 + (298 * (i - 16) + 128) / 256; rV[i] = 409 * (i - 128) / 256; gU[i] = -100 * (i - 128) / 256; gV[i] = -208 * (i - 128) / 256; bU[i] = 516 * (i - 128) / 256; } for (int i = 0; i < 900; i++) { int v = i - 322; v = v < 0 ? 0 : v > 255 ? 255 : v; KR[i] = v >> 3; KG[i] = (v >> 2) << 5; KB[i] = (v >> 3) << 11; } }
static void ke565(const AVFrame *f, u16 *o, int tw) {                       /* dua baris sekaligus: satu pasang warna dipakai empat titik */
    int w = f->width & ~1, h = f->height & ~1, ly = f->linesize[0]; for (int y = 0; y < h; y += 2) { const u8 *Y = f->data[0] + y * ly, *Z = Y + ly, *U = f->data[1] + (y >> 1) * f->linesize[1], *V = f->data[2] + (y >> 1) * f->linesize[2]; u32 *d = (u32 *)(o + y * tw), *e = (u32 *)(o + (y + 1) * tw), *ak = d + w / 2;
        while (d < ak) { int u = *U++, v = *V++, a; const u16 *r = KR + rV[v], *g = KG + gU[u] + gV[v], *b = KB + bU[u]; u32 q; a = yT[Y[0]]; q = r[a] | g[a] | b[a]; a = yT[Y[1]]; *d++ = q | (u32)(r[a] | g[a] | b[a]) << 16; a = yT[Z[0]]; q = r[a] | g[a] | b[a]; a = yT[Z[1]]; *e++ = q | (u32)(r[a] | g[a] | b[a]) << 16; Y += 2; Z += 2; }
        if (w < tw) *(u16 *)d = ((u16 *)d)[-1], *(u16 *)e = ((u16 *)e)[-1]; }
    if (h < th_) memcpy(o + h * tw, o + (h - 1) * tw, tw * 2);                /* pinggir diulang supaya penghalusan tidak mengambil titik sampah */
}
static int siapkan(int w, int h) { int tw = 16, th = 16; while (tw < w) tw *= 2; while (th < h) th *= 2; if (tw > 512 || th > 512) return 0; if (sl[0].px && tw == tw_ && th == th_) { V_.w = w; V_.h = h; return 1; } kunci(KU_VIDEO); kini_ = -1; int ok = 1; for (int i = 0; i < NSL; i++) { free(sl[i].px); sl[i].st = 0; if (!(sl[i].px = memalign(64, tw * th * 2))) ok = 0; } tw_ = tw; th_ = th; V_.w = w; V_.h = h; if (!ok) for (int i = 0; i < NSL; i++) { free(sl[i].px); sl[i].px = 0; } lepas(KU_VIDEO); return ok; }
static int pilih(void) { int p = putar_pos() + 12, k = -1; for (int i = 0; i < NSL; i++) if (sl[i].st == 1) { if (sl[i].pts > p) { if (sl[i].pts > p + 3000) sl[i].st = 0; continue; } if (k < 0 || sl[i].pts > sl[k].pts) k = i; } return k; }
int vid_baru(void) { if (!mau) return 0; kunci(KU_VIDEO); int k = pilih(); if (k >= 0) { for (int i = 0; i < NSL; i++) if (i != k && ((sl[i].st == 1 && sl[i].pts < sl[k].pts) || sl[i].st == 2)) sl[i].st = 0; sl[k].st = 2; kini_ = k; V_.tampil++; } lepas(KU_VIDEO); return k >= 0; }
void vid_gambar(void) { kunci(KU_VIDEO); if (kini_ >= 0 && sl[kini_].px && V_.st == 2) { int w = SW, h = V_.h * SW / V_.w; if (h > SH) { h = SH; w = V_.w * SH / V_.h; } px_video(sl[kini_].px, tw_, th_, V_.w, V_.h, (SW - w) / 2, (SH - h) / 2, w, h); } lepas(KU_VIDEO); }
/* ================= dekoder ================= */
static u32 lagu_d, gen_d; static AVCodecContext *cx; static AVFrame *fr; static AVPacket *pk; static u8 *sm; static int smz;
static struct { u32 z, d; s32 c; } *ct_; static int nu, ku, ada_moof;   /* contoh dalam penggal: ukuran, lama, geseran tampil */
static s32 dts_ms; static u32 dts; static int lompat_;
static int jalan_(void) { return mau && siap_ && vid_id == lagu_d && P_.id == lagu_d && gen_d == sg_minta; }
static int ambil(u8 *o, int n) { for (;;) { if (!jalan_()) return 0; if (sg_dapat == gen_d && (int)(cw_ - cr_) >= n) break; plat_tidur(6); } if (o) { u32 r = cr_ & (RING - 1); int k = RING - r; if (k > n) k = n; memcpy(o, cin + r, k); memcpy(o + k, cin, n - k); } __sync_synchronize(); cr_ += n; return 1; }
static int lewati(int n) { while (n > 0) { int k = n > 32768 ? 32768 : n; if (!ambil(0, k)) return 0; n -= k; } return 1; }
static int muat_moof(int n) {                                             /* daftar contoh satu penggal; 1 ok, 0 berhenti, -1 rusak */
    if (n > 65000) return -1; u8 *b = malloc(n); if (!b) return -1; if (!ambil(b, n)) { free(b); return 0; } const u8 *e = b + n, *q; int z, r = -1; u32 tz = 0, td = dur_tetap; nu = ku = 0;
    if ((q = cari_kotak(b, e, "tfhd", &z)) && z >= 8) { u32 f = B4(q) & 0xffffff; const u8 *x = q + 8 + (f & 1 ? 8 : 0) + (f & 2 ? 4 : 0); if (f & 8 && x + 4 <= e) { td = B4(x); x += 4; } if (f & 16 && x + 4 <= e) tz = B4(x); }
    if ((q = cari_kotak(b, e, "tfdt", &z)) && z >= 8) dts = q[0] && z >= 12 ? B4(q + 8) : B4(q + 4);
    for (const u8 *a = b; (q = cari_kotak(a, e, "trun", &z)) && z >= 8; a = q + z) { u32 f = B4(q) & 0xffffff; int k = B4(q + 4); const u8 *x = q + 8 + (f & 1 ? 4 : 0) + (f & 4 ? 4 : 0); int lb = ((f >> 8 & 1) + (f >> 9 & 1) + (f >> 10 & 1) + (f >> 11 & 1)) * 4; if (k < 0 || nu + k > 2000 || x + lb * k > q + z) goto x;
        for (int i = 0; i < k; i++, x += lb) { const u8 *y = x; u32 d = td, s = tz; s32 c = 0; if (f & 0x100) { d = B4(y); y += 4; } if (f & 0x200) { s = B4(y); y += 4; } if (f & 0x400) y += 4; if (f & 0x800) c = (s32)B4(y); if (s > 65535 * 16 || c > 600000 || c < -600000) goto x; ct_[nu].z = s; ct_[nu].d = d; ct_[nu].c = c; nu++; } }
    r = nu ? 1 : -1;
x:  free(b); return r;
}
static s32 kems(s32 t) { return (int64_t)t * 1000 / (s32)skala; }
static int cari_ulang(int pos) { int k = seg_di(pos + 250); sg_ke = k; __sync_synchronize(); sg_minta++; return k; }
static void tutup_cx(void) { avcodec_free_context(&cx); av_frame_free(&fr); av_packet_free(&pk); }
static int buka_cx(void) {
    tutup_cx(); const AVCodec *c = avcodec_find_decoder(AV_CODEC_ID_H264); if (!c) return 0; cx = avcodec_alloc_context3(c); fr = av_frame_alloc(); pk = av_packet_alloc(); if (!cx || !fr || !pk) return 0; cx->extradata = av_mallocz(nekstra + AV_INPUT_BUFFER_PADDING_SIZE); if (!cx->extradata) return 0; memcpy(cx->extradata, ekstra, nekstra); cx->extradata_size = nekstra;
    cx->thread_count = 1; cx->flags2 |= AV_CODEC_FLAG2_FAST; return avcodec_open2(cx, c, 0) >= 0;
}
static void hasil(void) {                                                 /* semua gambar yang keluar dari dekoder */
    while (avcodec_receive_frame(cx, fr) >= 0) {
        V_.jadi++; s32 pt = kems((s32)fr->pts - geser_mula); if (fr->format != AV_PIX_FMT_YUV420P && fr->format != AV_PIX_FMT_YUVJ420P) continue; if (!siapkan(fr->width, fr->height)) { salin((char *)V_.galat, 72, T_("Not enough memory")); V_.st = 3; return; }
        int pos = putar_pos(); static s32 akhir_; if (pt < pos - 70 && V_.st == 2 && pt >= akhir_ && pt - akhir_ < 500) { V_.buang++; continue; } if (pt < pos - 250 && lompat_) { V_.buang++; continue; }
        int k; for (;;) { if (!jalan_()) return; pos = putar_pos(); if (pt > pos + 3000 || pos > pt + 3000) return; kunci(KU_VIDEO); for (k = 0; k < NSL && sl[k].st; k++); lepas(KU_VIDEO); if (k < NSL) break; plat_tidur(5); }
        u32 t = plat_us(); ke565(fr, sl[k].px, tw_); plat_dorong(sl[k].px, tw_ * th_ * 2); V_.us_warna += plat_us() - t; sl[k].pts = pt; akhir_ = pt; __sync_synchronize(); sl[k].st = 1; lompat_ = 0; if (V_.st != 2) { V_.st = 2; berubah = 1; } }
}
static void catat_v(void) { char t[300]; int j = V_.jadi ? V_.jadi : 1, w = j - V_.buang > 0 ? j - V_.buang : 1; int n = snprintf(t, 300, "%dx%d | didekode %d, dibuang %d, tampil %d, lompat %d | dekode %d us, warna %d us per gambar | galat '%s'\r\n", V_.w, V_.h, V_.jadi, V_.buang, V_.tampil, V_.loncat, (int)(V_.us_dek / j), (int)(V_.us_warna / w), (char *)V_.galat); plat_write("data/video.txt", t, n); }
static void utas_dek(void) {
    tabel(); for (;;) {
        if (!mau || !siap_ || vid_id != P_.id) { if (V_.dek) { if (V_.jadi) catat_v(); tutup_cx(); free(sm); sm = 0; smz = 0; } V_.dek = 0; plat_tidur(20); continue; }
        if (!V_.dek || lagu_d != vid_id) { V_.dek = 1; __sync_synchronize(); if (!siap_) continue; lagu_d = vid_id; V_.jadi = V_.buang = V_.tampil = V_.loncat = 0; V_.us_dek = V_.us_warna = 0; V_.galat[0] = 0; kunci(KU_VIDEO); kini_ = -1; for (int i = 0; i < NSL; i++) sl[i].st = 0; lepas(KU_VIDEO); if (!ct_) ct_ = malloc(2001 * sizeof *ct_); if (!ct_ || !buka_cx()) { salin((char *)V_.galat, 72, T_("Not enough memory")); V_.st = 3; while (mau && P_.id == lagu_d) plat_tidur(50); continue; } gen_d = sg_minta - 1; }
        if (gen_d != sg_minta) { gen_d = sg_minta; avcodec_flush_buffers(cx); nu = ku = ada_moof = 0; V_.ujung = 0; lompat_ = 1; }
        if (ku >= nu) { u8 h[16]; if ((int)seg_of[nseg] - (int)seg_of[0] <= 0) { plat_tidur(50); continue; }
            /* di ujung berkas: tunggu lagu berganti atau digeser mundur */
            if (V_.ujung && cw_ == cr_) { int p = putar_pos(); if (p < seg_ms[nseg] - 6000) { V_.ujung = 0; cari_ulang(p); } plat_tidur(30); continue; }
            if (!ambil(h, 8)) continue; u32 z = B4(h), nm = CC(h + 4); if (z < 8 || z > 1u << 28) { V_.loncat++; cari_ulang(putar_pos() + 3000); plat_tidur(100); continue; }
            if (nm == CC("moof")) { int r = muat_moof(z - 8); ku = nu; ada_moof = r > 0; if (r < 0) { V_.loncat++; cari_ulang(putar_pos() + 3000); plat_tidur(100); } } else if (nm == CC("mdat") && ada_moof) { ku = ada_moof = 0; } else lewati(z - 8); continue; }
        u32 z = ct_[ku].z; s32 ct = ct_[ku].c; dts_ms = kems((s32)dts - geser_mula); int pos = putar_pos(), telat = pos - dts_ms;
        int sek = seg_di(dts_ms), tj = seg_di(pos + 250); if (telat < -3000 || (telat > 1200 && tj > sek)) { V_.loncat++; cari_ulang(pos); continue; }   /* digeser pengguna, atau tertinggal jauh: lompat ke bingkai kunci terdekat */
        if ((int)z + AV_INPUT_BUFFER_PADDING_SIZE > smz) { free(sm); smz = z + AV_INPUT_BUFFER_PADDING_SIZE + 8192; if (!(sm = malloc(smz))) { smz = 0; plat_tidur(100); continue; } } if (!ambil(sm, z)) continue; memset(sm + z, 0, AV_INPUT_BUFFER_PADDING_SIZE);
        cx->skip_loop_filter = telat > 60 ? AVDISCARD_ALL : telat > 0 ? AVDISCARD_NONREF : AVDISCARD_DEFAULT; cx->skip_frame = telat > 180 ? AVDISCARD_NONREF : AVDISCARD_DEFAULT;
        pk->data = sm; pk->size = z; pk->dts = dts; pk->pts = (s32)dts + ct; pk->flags = 0; u32 t = plat_us(); avcodec_send_packet(cx, pk); V_.us_dek += plat_us() - t; hasil(); dts += ct_[ku].d; ku++; V_.ujung = seg_of[nseg] && ku >= nu && kems((s32)dts - geser_mula) >= seg_ms[nseg] - 300;
    }
}
void vid_buka(void) { static int mulai; if (!mulai) { mulai = 1; plat_utas("video-net", utas_net, 5, 64); plat_utas("video", utas_dek, 4, 192); } V_.galat[0] = 0; V_.st = 1; mau = 1; }
void vid_tutup(void) { mau = 0; }
