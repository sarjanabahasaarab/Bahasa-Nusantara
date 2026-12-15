#include "verifikasi_ed25519.h"
#include <openssl/evp.h>
#include <stdio.h>
#define CEK(k,p) do { if (!(k)) { fprintf(stderr,"GAGAL: %s\\n",p); return 1; } } while(0)
int main(void) {
 const unsigned char m[]="{\"format\":\"NUSANTARA-PACKAGE-MANIFEST-V1\",\"sha256\":\"abc\"}";
 const unsigned char palsu[]="{\"format\":\"NUSANTARA-PACKAGE-MANIFEST-V1\",\"sha256\":\"def\"}";
 EVP_PKEY_CTX *g=EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519,NULL); CEK(g,"konteks kunci");
 EVP_PKEY *k=NULL; CEK(EVP_PKEY_keygen_init(g)==1 && EVP_PKEY_keygen(g,&k)==1,"buat kunci"); EVP_PKEY_CTX_free(g);
 unsigned char pub[32]; size_t pn=32; CEK(EVP_PKEY_get_raw_public_key(k,pub,&pn)==1 && pn==32,"kunci publik 32 byte");
 EVP_MD_CTX *s=EVP_MD_CTX_new(); CEK(s,"konteks tanda tangan");
 CEK(EVP_DigestSignInit(s,NULL,NULL,NULL,k)==1,"inisialisasi tanda tangan");
 unsigned char sig[64]; size_t sn=64; CEK(EVP_DigestSign(s,sig,&sn,m,sizeof(m)-1)==1 && sn==64,"tanda tangan 64 byte"); EVP_MD_CTX_free(s);
 CEK(nusantara_ed25519_verifikasi(pub,32,m,sizeof(m)-1,sig,64),"tanda tangan sah diterima");
 CEK(!nusantara_ed25519_verifikasi(pub,32,palsu,sizeof(palsu)-1,sig,64),"manifest berubah ditolak");
 sig[0]^=1; CEK(!nusantara_ed25519_verifikasi(pub,32,m,sizeof(m)-1,sig,64),"signature rusak ditolak");
 CEK(!nusantara_ed25519_verifikasi(pub,31,m,sizeof(m)-1,sig,64),"panjang kunci salah ditolak");
 CEK(!nusantara_ed25519_verifikasi(pub,32,m,sizeof(m)-1,sig,63),"panjang signature salah ditolak");
 EVP_PKEY_free(k); puts("Fase 410 — inti verifikasi Ed25519: LULUS (8 pemeriksaan)."); return 0;
}
