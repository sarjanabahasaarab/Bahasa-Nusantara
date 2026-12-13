#ifndef NUSANTARA_VERIFIKASI_MANIFEST_PAKET_H
#define NUSANTARA_VERIFIKASI_MANIFEST_PAKET_H
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <time.h>
typedef enum {
  NUSANTARA_MANIFEST_VALID = 1,
  NUSANTARA_MANIFEST_INPUT_INVALID = 0,
  NUSANTARA_MANIFEST_FORMAT_INVALID = -1,
  NUSANTARA_MANIFEST_SIGNATURE_INVALID = -2,
  NUSANTARA_MANIFEST_PACKAGE_MISMATCH = -3,
  NUSANTARA_MANIFEST_TRUST_STORE_INVALID = -4,
  NUSANTARA_MANIFEST_TRUSTED_KEY_NOT_FOUND = -5,
  NUSANTARA_MANIFEST_KEY_REVOKED = -6,
  NUSANTARA_MANIFEST_KEY_NOT_YET_VALID = -7,
  NUSANTARA_MANIFEST_KEY_EXPIRED = -8,
  NUSANTARA_MANIFEST_KEY_POLICY_INVALID = -9
} NusantaraManifestResult;
/* Memverifikasi byte manifest asli menggunakan kunci yang diberikan pemanggil. */
NusantaraManifestResult nusantara_manifest_paket_verifikasi(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *kunci_publik, size_t panjang_kunci,
  const uint8_t *paket, size_t ukuran_paket);
/* Nama berkas kunci: <penerbitId>--<kunciId>.pub.
 * Pemilik direktori dan kunci harus sama dengan pemilik_diharapkan.
 * Produksi wajib menggunakan direktori /etc/nusantara/trust.d dan UID 0.
 * Parameter direktori/pemilik dapat diganti hanya untuk pengujian terisolasi.
 */
NusantaraManifestResult nusantara_manifest_paket_verifikasi_dengan_trust_store(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *paket, size_t ukuran_paket,
  const char *direktori_trust, uid_t pemilik_diharapkan);
NusantaraManifestResult nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *paket, size_t ukuran_paket,
  const char *direktori_trust, uid_t pemilik_diharapkan, time_t waktu_sekarang);
NusantaraManifestResult nusantara_manifest_paket_verifikasi_linux(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *paket, size_t ukuran_paket);
#endif
