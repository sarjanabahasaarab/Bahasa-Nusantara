#include "verifikasi_manifest_paket.h"
#include "verifikasi_ed25519.h"
#include <json-glib/json-glib.h>
#include <openssl/evp.h>
#include <openssl/crypto.h>
#include <string.h>
#define BATAS_MANIFEST (1024u * 1024u)
#define BATAS_PAKET (4ull * 1024ull * 1024ull * 1024ull)
static gboolean id_valid(const gchar *s) {
  if (!s || !*s || strlen(s) > 128) return FALSE;
  for (const guchar *p = (const guchar *)s; *p; p++)
    if (!(g_ascii_isalnum(*p) || *p == '.' || *p == '_' || *p == '-')) return FALSE;
  return TRUE;
}
static gboolean hash_valid(const gchar *s) {
  if (!s || strlen(s) != 64) return FALSE;
  for (guint i = 0; i < 64; i++)
    if (!g_ascii_isxdigit(s[i])) return FALSE;
  return TRUE;
}
NusantaraManifestResult nusantara_manifest_paket_verifikasi(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *kunci_publik, size_t panjang_kunci,
  const uint8_t *paket, size_t ukuran_paket) {
  if (!manifest || !panjang_manifest || panjang_manifest > BATAS_MANIFEST ||
      !signature || panjang_signature != 64 || !kunci_publik ||
      panjang_kunci != 32 || !paket || !ukuran_paket || ukuran_paket > BATAS_PAKET)
    return NUSANTARA_MANIFEST_INPUT_INVALID;
  JsonParser *parser = json_parser_new();
  GError *error = NULL;
  gboolean parsed = json_parser_load_from_data(parser, (const gchar *)manifest,
                                                (gssize)panjang_manifest, &error);
  if (!parsed) {
    if (error) g_error_free(error);
    g_object_unref(parser);
    return NUSANTARA_MANIFEST_FORMAT_INVALID;
  }
  JsonNode *root = json_parser_get_root(parser);
  if (!root || !JSON_NODE_HOLDS_OBJECT(root)) {
    g_object_unref(parser);
    return NUSANTARA_MANIFEST_FORMAT_INVALID;
  }
  JsonObject *obj = json_node_get_object(root);
  const gchar *format = json_object_get_string_member_with_default(obj, "format", "");
  const gchar *hash = json_object_get_string_member_with_default(obj, "sha256", "");
  const gchar *publisher = json_object_get_string_member_with_default(obj, "penerbitId", "");
  const gchar *key_id = json_object_get_string_member_with_default(obj, "kunciId", "");
  gboolean fields_ok = g_strcmp0(format, "NUSANTARA-PACKAGE-MANIFEST-V1") == 0 &&
    hash_valid(hash) && id_valid(publisher) && id_valid(key_id) &&
    json_object_has_member(obj, "ukuranByte") &&
    json_node_get_value_type(json_object_get_member(obj, "ukuranByte")) == G_TYPE_INT64 &&
    json_object_get_int_member(obj, "ukuranByte") > 0 &&
    (guint64)json_object_get_int_member(obj, "ukuranByte") == (guint64)ukuran_paket;
  gchar hash_copy[65] = {0};
  if (fields_ok) memcpy(hash_copy, hash, 64);
  g_object_unref(parser);
  if (!fields_ok) return NUSANTARA_MANIFEST_FORMAT_INVALID;
  /* Tanda tangan selalu memverifikasi byte mentah, bukan hasil serialisasi parser. */
  if (!nusantara_ed25519_verifikasi(kunci_publik, panjang_kunci, manifest,
                                     panjang_manifest, signature, panjang_signature))
    return NUSANTARA_MANIFEST_SIGNATURE_INVALID;
  unsigned char digest[EVP_MAX_MD_SIZE];
  unsigned int digest_len = 0;
  if (EVP_Digest(paket, ukuran_paket, digest, &digest_len, EVP_sha256(), NULL) != 1 ||
      digest_len != 32) return NUSANTARA_MANIFEST_INPUT_INVALID;
  static const char hex[] = "0123456789abcdef";
  char actual[65];
  for (guint i = 0; i < 32; i++) {
    actual[i * 2] = hex[digest[i] >> 4];
    actual[i * 2 + 1] = hex[digest[i] & 15];
  }
  actual[64] = '\0';
  if (CRYPTO_memcmp(actual, hash_copy, 64) != 0)
    return NUSANTARA_MANIFEST_PACKAGE_MISMATCH;
  return NUSANTARA_MANIFEST_VALID;
}
