TARGET = MusicGO
TLS = aes asn1parse asn1write bignum bignum_core bignum_mod bignum_mod_raw chacha20 chachapoly cipher cipher_wrap constant_time ctr_drbg ecdh ecdsa ecp ecp_curves ecp_curves_new entropy gcm md oid pk pk_ecc pk_wrap pkparse platform platform_util poly1305 rsa rsa_alt_helpers sha1 sha256 sha512 ssl_ciphersuites ssl_client ssl_msg ssl_tls ssl_tls12_client x509 x509_crt block_cipher
AAC = aacdec aactabs bitstream buffers dct4 decelmnt dequant fft filefmt huffman hufftabs imdct noiseless pns sbr sbrfft sbrfreq sbrhfadj sbrhfgen sbrhuff sbrimdct sbrmath sbrqmf sbrside sbrtabs stproc tns trigtabs
OBJS = notekey/stub.o $(addprefix src/,main.o app.o bahasa.o aset.o data.o json.o yt.o alir.o net.o ca.o kerja.o putar.o vid.o huruf.o) lib/miniz/miniz_tinfl.o $(addprefix lib/mbedtls/library/,$(addsuffix .o,$(TLS))) $(addprefix lib/helix-aac/,$(addsuffix .o,$(AAC)))
CFLAGS = -O2 -G0 -Wall -Wno-misleading-indentation -Wno-format-truncation -Wno-stringop-truncation -D_GNU_SOURCE -DMBEDTLS_CONFIG_FILE='"tls_konfig.h"' $(EXTRA)
INCDIR = src lib/ffmpeg/include lib/mbedtls/include lib/helix-aac lib/miniz
LIBS = lib/ffmpeg/libavcodec.a lib/ffmpeg/libavutil.a -lpspsystemctrl_user -lpspgu -lpspge -lpspdisplay -lpspctrl -lpsppower -lpspkubridge -lpsprtc -lpspaudio -lpsphprm -lpsputility -lpspnet_inet -lpspnet_apctl -lpspnet_resolver -lpspnet -lpspwlan -lm
BUILD_PRX = 1
PSP_LARGE_MEMORY = 0
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Music GO
PSP_EBOOT_ICON = media/ICON0.PNG
PSP_EBOOT_PIC1 = media/PIC1.PNG
PSP_EBOOT_PSAR = media/huruf.bin
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
src/putar.o src/kerja.o src/json.o src/vid.o lib/miniz/miniz_tinfl.o $(addprefix lib/mbedtls/library/,$(addsuffix .o,$(TLS))): CFLAGS += -O3
$(addprefix lib/helix-aac/,$(addsuffix .o,$(AAC))): CFLAGS += -O3 -DSIAR -w -Wno-implicit-function-declaration

src/main.o: src/notekey_prx.h
src/notekey_prx.h: notekey/main.c notekey/impose.S notekey/exports.exp
	$(MAKE) -C notekey
	python3 -c "d=open('notekey/notekey.prx','rb').read();print('/* hasil bangun notekey/ */\nstatic const unsigned char notekey_prx[%d] = {%s};'%(len(d),','.join(map(str,d))))" > $@.baru && mv $@.baru $@
