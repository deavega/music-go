"""Bundel sertifikat akar Mozilla (dari certifi) -> src/ca.c"""
import ssl,certifi,os,sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
def tlv(d,o):
    n=d[o+1];h=2
    if n&128:k=n&127;n=int.from_bytes(d[o+2:o+2+k],'big');h=2+k
    return h,n
def subjek(d):
    o=tlv(d,0)[0];o+=tlv(d,o)[0]                      # Certificate, TBSCertificate
    if d[o]==0xA0:h,n=tlv(d,o);o+=h+n                 # versi
    for _ in range(4):h,n=tlv(d,o);o+=h+n             # serial, algoritma, penerbit, masa berlaku
    h,n=tlv(d,o);return o,h+n
t=open(certifi.where()).read();b=b'';I=[]
for p in t.split('-----BEGIN CERTIFICATE-----')[1:]:
    d=ssl.PEM_cert_to_DER_cert('-----BEGIN CERTIFICATE-----'+p.split('-----END')[0]+'-----END CERTIFICATE-----\n');s,n=subjek(d);I.append((len(b),len(d),s,n));b+=d
open('../src/ca.c','w').write('/* dibuat otomatis oleh tools/ca.py dari bundel CA Mozilla (MPL 2.0) */\n#include "ca.h"\nconst unsigned char CA_D[%d] = {'%len(b)+','.join(map(str,b))+'};\nconst Ca CA_I[] = {'+','.join('{%d,%d,%d,%d}'%i for i in I)+'};\nconst int CA_N = %d;\n'%len(I))
open('../src/ca.h','w').write('#pragma once\ntypedef struct { unsigned int o; unsigned short n, s, sn; } Ca;\nextern const unsigned char CA_D[]; extern const Ca CA_I[]; extern const int CA_N;\n')
print(len(I),len(b))
