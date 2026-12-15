#include "verifikasi_ed25519.h"
#include <openssl/evp.h>
int nusantara_ed25519_verifikasi(const uint8_t *kunci, size_t panjang_kunci,
 const uint8_t *pesan, size_t panjang_pesan,
 const uint8_t *tanda_tangan, size_t panjang_tanda_tangan) {
 if (!kunci || panjang_kunci != 32 || !pesan || panjang_pesan == 0 ||
     !tanda_tangan || panjang_tanda_tangan != 64) return 0;
 EVP_PKEY *pkey = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, NULL, kunci, panjang_kunci);
 if (!pkey) return 0;
 EVP_MD_CTX *ctx = EVP_MD_CTX_new();
 if (!ctx) { EVP_PKEY_free(pkey); return 0; }
 int valid = 0;
 if (EVP_DigestVerifyInit(ctx, NULL, NULL, NULL, pkey) == 1)
   valid = EVP_DigestVerify(ctx, tanda_tangan, panjang_tanda_tangan, pesan, panjang_pesan) == 1;
 EVP_MD_CTX_free(ctx); EVP_PKEY_free(pkey);
 return valid;
}
