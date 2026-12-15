#ifndef NUSANTARA_ED25519_H
#define NUSANTARA_ED25519_H
#include <stddef.h>
#include <stdint.h>
int nusantara_ed25519_verifikasi(const uint8_t *kunci, size_t panjang_kunci,
 const uint8_t *pesan, size_t panjang_pesan,
 const uint8_t *tanda_tangan, size_t panjang_tanda_tangan);
#endif
