#pragma once
#include "aset.h"
extern const Tex TD[2]; const Gl *huruf(int f, int cp); void huruf_bingkai(void); int utf(const char **s); int kanan_kiri(int c);
int visual(const char *s, int n, u16 *o, int maks);          /* bit 16: arah dasar kanan-ke-kiri */
