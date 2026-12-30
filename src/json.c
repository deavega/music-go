/* JSON: pembaca mengalir yang merekam objek pilihan, lalu penelusur kecil untuk rekamannya. Jawaban ratusan KB tidak pernah disimpan utuh. */
#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
void json_mulai(Json *j) { char *r = j->r; int (*m)(Json *, const char *) = j->mau; void (*o)(Json *, const char *, const char *, int) = j->obj; void (*t)(Json *, const char *, const char *) = j->teks; void *p = j->p; memset(j, 0, offsetof(Json, v)); j->r = r; j->mau = m; j->obj = o; j->teks = t; j->p = p; }
int json_di(const Json *j, const char *n) { for (int i = 0; i < j->d && i < JD; i++) if (!strcmp(j->nm[i], n)) return 1; return 0; }
/* st: 0 nilai/kunci, 1 dalam teks, 2 sesudah garis miring terbalik, 3 heksa */
int json_suap(Json *j, const u8 *p, int n) {
    for (int i = 0; i < n; i++) {
        int c = p[i]; if (j->rekam) { if (j->rn < JBUF - 1) j->r[j->rn++] = c; else j->lewat = 1; }
        if (j->st == 1) {
            if (c == '\\') { j->st = 2; continue; }
            if (c == '"') { j->st = 0; if (j->rekam) continue; int d = j->d - 1; int kunci_ = d >= 0 && d < JD && j->t[d] == '{' && !(j->u & 1); j->v[j->vn] = 0; if (kunci_) { salin(j->k, sizeof j->k, j->v); } else if (j->teks) j->teks(j, j->k, j->v); continue; }
            if (!j->rekam && j->vn < (int)sizeof j->v - 1) j->v[j->vn++] = c; continue; }
        if (j->st == 2) { if (c == 'u') { j->st = 3; j->uni = 0; j->kn = 0; continue; } j->st = 1; if (!j->rekam && j->vn < (int)sizeof j->v - 1) j->v[j->vn++] = c == 'n' ? '\n' : c == 't' ? ' ' : c; continue; }
        if (j->st == 3) { j->uni = j->uni << 4 | (c <= '9' ? c - '0' : (c | 32) - 'a' + 10); if (++j->kn == 4) { j->st = 1; if (!j->rekam && j->uni < 128 && j->vn < (int)sizeof j->v - 1) j->v[j->vn++] = j->uni; } continue; }
        switch (c) {
        case '"': j->st = 1; j->vn = 0; break; case ':': j->u = 1; break; case ',': j->u = 0; break;
        case '{': case '[': {
            const char *nm = j->u || !j->d ? j->k : j->d <= JD && j->t[j->d - 1] == '[' ? j->nm[j->d - 1] : ""; if (j->d < JD) { j->t[j->d] = c; if (nm != j->nm[j->d]) strcpy(j->nm[j->d], nm); } j->d++; if (j->d > 400) return 1;
            if (!j->rekam && c == '{' && j->d <= JD && j->mau(j, j->nm[j->d - 1])) { j->rekam = 1; j->rd = j->d; j->rn = 1; j->r[0] = '{'; j->lewat = 0; } j->u = 0; if (c == '{') j->k[0] = 0; break; }
        case '}': case ']': if (j->rekam && j->d == j->rd) { j->rekam = 0; j->r[j->rn] = 0; char nm[48]; strcpy(nm, j->nm[j->d - 1]); if (!j->lewat) j->obj(j, nm, j->r, j->rn); } if (j->d) j->d--; j->u = 0; break; }
    } return 0;
}
/* ===== penelusur ===== */
static const char *sp(const char *p) { while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t' || *p == ',') p++; return p; }
static const char *lewati(const char *p) {                               /* letak sesudah satu nilai */
    p = sp(p); int d = 0; do { if (*p == '"') { p++; while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; } if (*p) p++; } else if (*p == '{' || *p == '[') { d++; p++; } else if (*p == '}' || *p == ']') { d--; p++; } else if (!*p) return p; else if (d) p++; else { while (*p && !strchr(",]} \n\r\t", *p)) p++; } } while (d > 0); return p;
}
const char *jisi(const char *p, const char *l) { if (!p) return 0; if (!l) { p = sp(p); if (*p != '[') return 0; p = sp(p + 1); } else p = sp(lewati(l)); return *p && *p != ']' ? p : 0; }
const char *jj(const char *p, const char *j) {
    while (p && *j) { int n = strcspn(j, "."); p = sp(p); if (*p == '[') { int k = atoi(j); const char *q = jisi(p, 0); while (q && k--) q = jisi(p, q); p = q; }
        else if (*p == '{') { const char *q = sp(p + 1); p = 0; while (*q == '"') { const char *a = q + 1; const char *e = lewati(q); int m = e - 1 - a; e = sp(e); if (*e == ':') e++; if (m == n && !memcmp(a, j, n)) { p = sp(e); break; } q = sp(lewati(e)); } } else return 0;
        j += n; if (*j) j++; } return p;
}
static int hx(const char *p) { int v = 0; for (int i = 0; i < 4; i++) { int c = p[i]; v = v << 4 | (c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : 0); } return v; }
int jteks(const char *p, char *o, int m) {                               /* teks JSON -> UTF-8 */
    int n = 0; o[0] = 0; if (!p || *p != '"') return 0; p++; while (*p && *p != '"') { char u[5]; int k = 1; u[0] = *p;
        if (*p == '\\') { p++; if (*p == 'u' && p[1] && p[2] && p[3] && p[4]) { u32 c = hx(p + 1); p += 4; if (c >= 0xD800 && c < 0xDC00 && p[1] == '\\' && p[2] == 'u') { u32 d = hx(p + 3); if (d >= 0xDC00 && d < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + d - 0xDC00; p += 6; } }
                if (c < 32) c = ' '; if (c < 0x80) u[0] = c; else if (c < 0x800) { u[0] = 0xC0 | c >> 6; u[1] = 0x80 | (c & 63); k = 2; } else if (c < 0x10000) { u[0] = 0xE0 | c >> 12; u[1] = 0x80 | (c >> 6 & 63); u[2] = 0x80 | (c & 63); k = 3; } else { u[0] = 0xF0 | c >> 18; u[1] = 0x80 | (c >> 12 & 63); u[2] = 0x80 | (c >> 6 & 63); u[3] = 0x80 | (c & 63); k = 4; } }
            else if (*p == 'n') u[0] = '\n'; else if (*p == 't' || *p == 'r') u[0] = ' '; else if (!*p) break; else u[0] = *p; }
        else if ((u8)*p >= 0xC0) { int w = (u8)*p >= 0xF0 ? 4 : (u8)*p >= 0xE0 ? 3 : 2; while (k < w && (p[k] & 0xC0) == 0x80) { u[k] = p[k]; k++; } p += k - 1; }
        if (n + k >= m) break; memcpy(o + n, u, k); n += k; p++; } o[n] = 0; return n;
}
int jrun(const char *p, char *o, int m) { o[0] = 0; if (!p) return 0; const char *r = jj(p, "simpleText"); if (r) return jteks(r, o, m); r = jj(p, "runs"); int n = 0; for (const char *q = jisi(r, 0); q; q = jisi(r, q)) n += jteks(jj(q, "text"), o + n, m - n); return n; }
int jangka(const char *p, int l) { if (!p) return l; if (*p == '"') p++; return (*p >= '0' && *p <= '9') || *p == '-' ? atoi(p) : l; }
