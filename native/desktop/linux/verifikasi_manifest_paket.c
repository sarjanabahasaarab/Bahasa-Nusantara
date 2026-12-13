#define _GNU_SOURCE
#include "verifikasi_manifest_paket.h"
#include "verifikasi_ed25519.h"
#include <json-glib/json-glib.h>
#include <openssl/evp.h>
#include <openssl/crypto.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <stdio.h>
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
static gboolean manifest_ids(const uint8_t *manifest, size_t length,
                             gchar **publisher_out, gchar **key_out) {
  if (!manifest || !length || length > BATAS_MANIFEST) return FALSE;
  JsonParser *parser = json_parser_new();
  GError *error = NULL;
  gboolean parsed = json_parser_load_from_data(parser, (const gchar *)manifest,
                                                (gssize)length, &error);
  if (!parsed) {
    if (error) g_error_free(error);
    g_object_unref(parser);
    return FALSE;
  }
  JsonNode *root = json_parser_get_root(parser);
  gboolean valid = FALSE;
  if (root && JSON_NODE_HOLDS_OBJECT(root)) {
    JsonObject *obj = json_node_get_object(root);
    const gchar *format = json_object_get_string_member_with_default(obj, "format", "");
    const gchar *publisher = json_object_get_string_member_with_default(obj, "penerbitId", "");
    const gchar *key_id = json_object_get_string_member_with_default(obj, "kunciId", "");
    if (g_strcmp0(format, "NUSANTARA-PACKAGE-MANIFEST-V1") == 0 &&
        id_valid(publisher) && id_valid(key_id) &&
        strlen(publisher) + strlen(key_id) <= 249) {
      *publisher_out = g_strdup(publisher);
      *key_out = g_strdup(key_id);
      valid = TRUE;
    }
  }
  g_object_unref(parser);
  return valid;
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
static gboolean stat_sama(const struct stat *a, const struct stat *b) {
  return a->st_dev == b->st_dev && a->st_ino == b->st_ino &&
    a->st_size == b->st_size && a->st_mtim.tv_sec == b->st_mtim.tv_sec &&
    a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
    a->st_ctim.tv_sec == b->st_ctim.tv_sec && a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}

static gboolean baca_berkas_trust_terlindungi(
  gint dfd, const gchar *nama, uid_t owner, guint8 *out, gsize expected) {
  gint fd = openat(dfd, nama, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
  if (fd < 0) return FALSE;
  struct stat before, after;
  gboolean safe = fstat(fd, &before) == 0 && S_ISREG(before.st_mode) &&
    before.st_uid == owner && (before.st_mode & 0022) == 0 &&
    before.st_size == (off_t)expected;
  ssize_t got = -1;
  if (safe) {
    do { got = read(fd, out, expected); } while (got < 0 && errno == EINTR);
  }
  safe = safe && got == (ssize_t)expected && fstat(fd, &after) == 0 &&
    stat_sama(&before, &after);
  close(fd);
  return safe;
}
static NusantaraManifestResult baca_kebijakan_kunci(
  gint dfd, const gchar *nama_policy, const gchar *publisher,
  const gchar *key_id, uid_t owner, time_t now) {
  gint fd = openat(dfd, nama_policy, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
  if (fd < 0) return NUSANTARA_MANIFEST_KEY_POLICY_INVALID;
  struct stat before, after;
  gchar data[4097];
  ssize_t n = -1;
  gboolean safe = fstat(fd, &before) == 0 && S_ISREG(before.st_mode) &&
    before.st_uid == owner && (before.st_mode & 0022) == 0 &&
    before.st_size > 0 && before.st_size <= 4096;
  if (safe) {
    do { n = read(fd, data, sizeof(data)); } while (n < 0 && errno == EINTR);
  }
  safe = safe && n > 0 && n <= 4096 && fstat(fd, &after) == 0 &&
    stat_sama(&before, &after);
  close(fd);
  if (!safe) return NUSANTARA_MANIFEST_KEY_POLICY_INVALID;
  guint8 root_key[32], policy_signature[64];
  gchar *nama_signature = g_strdup_printf("%s.sig", nama_policy);
  gboolean root_ok = baca_berkas_trust_terlindungi(
    dfd, "root-metadata.pub", owner, root_key, sizeof(root_key));
  gboolean signature_ok = baca_berkas_trust_terlindungi(
    dfd, nama_signature, owner, policy_signature, sizeof(policy_signature));
  g_free(nama_signature);
  gboolean signed_ok = root_ok && signature_ok &&
    nusantara_ed25519_verifikasi(root_key, sizeof(root_key),
      (const uint8_t *)data, (size_t)n, policy_signature, sizeof(policy_signature));
  OPENSSL_cleanse(root_key, sizeof(root_key));
  OPENSSL_cleanse(policy_signature, sizeof(policy_signature));
  if (!signed_ok) return NUSANTARA_MANIFEST_KEY_POLICY_INVALID;
  JsonParser *parser = json_parser_new();
  GError *error = NULL;
  gboolean parsed = json_parser_load_from_data(parser, data, n, &error);
  if (!parsed) {
    if (error) g_error_free(error);
    g_object_unref(parser);
    return NUSANTARA_MANIFEST_KEY_POLICY_INVALID;
  }
  JsonNode *root = json_parser_get_root(parser);
  if (!root || !JSON_NODE_HOLDS_OBJECT(root)) {
    g_object_unref(parser);
    return NUSANTARA_MANIFEST_KEY_POLICY_INVALID;
  }
  JsonObject *obj = json_node_get_object(root);
  const gchar *format = json_object_get_string_member_with_default(obj, "format", "");
  const gchar *p = json_object_get_string_member_with_default(obj, "penerbitId", "");
  const gchar *k = json_object_get_string_member_with_default(obj, "kunciId", "");
  const gchar *status = json_object_get_string_member_with_default(obj, "status", "");
  gboolean numeric = json_object_has_member(obj, "berlakuMulaiUnix") &&
    json_object_has_member(obj, "berlakuSampaiUnix") &&
    json_node_get_value_type(json_object_get_member(obj, "berlakuMulaiUnix")) == G_TYPE_INT64 &&
    json_node_get_value_type(json_object_get_member(obj, "berlakuSampaiUnix")) == G_TYPE_INT64;
  gint64 begins = numeric ? json_object_get_int_member(obj, "berlakuMulaiUnix") : 0;
  gint64 ends = numeric ? json_object_get_int_member(obj, "berlakuSampaiUnix") : 0;
  gboolean valid = g_strcmp0(format, "NUSANTARA-TRUST-KEY-POLICY-V1") == 0 &&
    g_strcmp0(p, publisher) == 0 && g_strcmp0(k, key_id) == 0 &&
    numeric && begins >= 0 && ends > begins;
  NusantaraManifestResult result = NUSANTARA_MANIFEST_KEY_POLICY_INVALID;
  if (valid) {
    if (g_strcmp0(status, "dicabut") == 0)
      result = NUSANTARA_MANIFEST_KEY_REVOKED;
    else if (g_strcmp0(status, "aktif") != 0)
      result = NUSANTARA_MANIFEST_KEY_POLICY_INVALID;
    else if ((guint64)now < (guint64)begins)
      result = NUSANTARA_MANIFEST_KEY_NOT_YET_VALID;
    else if ((guint64)now >= (guint64)ends)
      result = NUSANTARA_MANIFEST_KEY_EXPIRED;
    else
      result = NUSANTARA_MANIFEST_VALID;
  }
  g_object_unref(parser);
  return result;
}
NusantaraManifestResult nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *paket, size_t ukuran_paket,
  const char *direktori_trust, uid_t pemilik_diharapkan, time_t waktu_sekarang) {
  if (!direktori_trust || !*direktori_trust || waktu_sekarang < 0)
    return NUSANTARA_MANIFEST_INPUT_INVALID;
  gchar *publisher = NULL, *key_id = NULL;
  if (!manifest_ids(manifest, panjang_manifest, &publisher, &key_id)) {
    g_free(publisher); g_free(key_id);
    return NUSANTARA_MANIFEST_FORMAT_INVALID;
  }
  gchar *nama = g_strdup_printf("%s--%s.pub", publisher, key_id);
  gchar *nama_policy = g_strdup_printf("%s--%s.policy", publisher, key_id);
  gint dfd = open(direktori_trust, O_RDONLY | O_CLOEXEC | O_DIRECTORY | O_NOFOLLOW);
  if (dfd < 0) {
    g_free(nama); g_free(nama_policy); g_free(publisher); g_free(key_id);
    return NUSANTARA_MANIFEST_TRUST_STORE_INVALID;
  }
  struct stat ds;
  if (fstat(dfd, &ds) != 0 || !S_ISDIR(ds.st_mode) ||
      ds.st_uid != pemilik_diharapkan || (ds.st_mode & 0022) != 0) {
    close(dfd); g_free(nama); g_free(nama_policy); g_free(publisher); g_free(key_id);
    return NUSANTARA_MANIFEST_TRUST_STORE_INVALID;
  }
  NusantaraManifestResult policy_result = baca_kebijakan_kunci(
    dfd, nama_policy, publisher, key_id, pemilik_diharapkan, waktu_sekarang);
  g_free(nama_policy);
  if (policy_result != NUSANTARA_MANIFEST_VALID) {
    close(dfd); g_free(nama); g_free(publisher); g_free(key_id);
    return policy_result;
  }
  gint fd = openat(dfd, nama, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
  close(dfd); g_free(nama); g_free(publisher); g_free(key_id);
  if (fd < 0) return errno == ENOENT ? NUSANTARA_MANIFEST_TRUSTED_KEY_NOT_FOUND
                                     : NUSANTARA_MANIFEST_TRUST_STORE_INVALID;
  struct stat before, after;
  guint8 key[33];
  ssize_t count = -1;
  gboolean safe = fstat(fd, &before) == 0 && S_ISREG(before.st_mode) &&
    before.st_uid == pemilik_diharapkan && (before.st_mode & 0022) == 0 &&
    before.st_size == 32;
  if (safe) {
    do { count = read(fd, key, sizeof(key)); } while (count < 0 && errno == EINTR);
  }
  safe = safe && count == 32 && fstat(fd, &after) == 0 && stat_sama(&before, &after);
  close(fd);
  if (!safe) {
    OPENSSL_cleanse(key, sizeof(key));
    return NUSANTARA_MANIFEST_TRUST_STORE_INVALID;
  }
  NusantaraManifestResult result = nusantara_manifest_paket_verifikasi(
    manifest, panjang_manifest, signature, panjang_signature, key, 32, paket, ukuran_paket);
  OPENSSL_cleanse(key, sizeof(key));
  return result;
}
NusantaraManifestResult nusantara_manifest_paket_verifikasi_dengan_trust_store(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *paket, size_t ukuran_paket,
  const char *direktori_trust, uid_t pemilik_diharapkan) {
  time_t now = time(NULL);
  if (now < 0) return NUSANTARA_MANIFEST_INPUT_INVALID;
  return nusantara_manifest_paket_verifikasi_dengan_trust_store_pada_waktu(
    manifest, panjang_manifest, signature, panjang_signature, paket, ukuran_paket,
    direktori_trust, pemilik_diharapkan, now);
}
NusantaraManifestResult nusantara_manifest_paket_verifikasi_linux(
  const uint8_t *manifest, size_t panjang_manifest,
  const uint8_t *signature, size_t panjang_signature,
  const uint8_t *paket, size_t ukuran_paket) {
  return nusantara_manifest_paket_verifikasi_dengan_trust_store(
    manifest, panjang_manifest, signature, panjang_signature, paket, ukuran_paket,
    "/etc/nusantara/trust.d", 0);
}
