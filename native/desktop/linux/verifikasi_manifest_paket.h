#ifndef NUSANTARA_VERIFIKASI_MANIFEST_PAKET_H
#define NUSANTARA_VERIFIKASI_MANIFEST_PAKET_H
#include <stddef.h>
#include <stdint.h>
typedef enum {
  NUSANTARA_MANIFEST_VALID = 1,
  NUSANTARA_MANIFEST_INPUT_INVALID = 0,
  NUSANTARA_MANIFEST_FORMAT_INVALID = -1,
  NUSANTARA_MANIFEST_SIGNATURE_INVALID = -2,
  NUSANTARA_MANIFEST_PACKAGE_MISMATCH = -3
} NusantaraManifestResult;
/* Kunci publik harus berasal dari trust store native yang telah diaudit.
 * manifest adalah byte mentah yang ditandatangani; jangan parse lalu serialisasi ulang.
 */
NusantaraManifestResult nusantara_manifest_paket_verifikasi(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *kunci_publik, size_t panjang_kunci,
  const uint8_t *paket, size_t ukuran_paket);
#endif
