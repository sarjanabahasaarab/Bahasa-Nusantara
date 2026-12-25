#define _GNU_SOURCE
/*
 * NUSANTARA OS — Linux native desktop host (Phase 391)
 * WebKitGTK 4.1 + GTK3. Only loopback or packaged file:// UI origins are trusted.
 * SPDX-License-Identifier: Apache-2.0
 */
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <json-glib/json-glib.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

typedef struct {
  const gchar *uri;
  GtkWidget *window;
  WebKitWebView *webview;
} HostState;

static GUri *urai_uri(const gchar *uri) {
  GError *error = NULL;
  GUri *parsed = g_uri_parse(uri, G_URI_FLAGS_NONE, &error);
  if (error) g_error_free(error);
  return parsed;
}

static gboolean uri_tepercaya(const gchar *uri) {
  if (!uri) return FALSE;
  GUri *parsed = urai_uri(uri);
  if (!parsed) return FALSE;
  const gchar *scheme = g_uri_get_scheme(parsed);
  const gchar *host = g_uri_get_host(parsed);
  const gchar *path = g_uri_get_path(parsed);
  gboolean file_ok = scheme && g_ascii_strcasecmp(scheme, "file") == 0 &&
    path && g_path_is_absolute(path) &&
    (!host || !*host || g_ascii_strcasecmp(host, "localhost") == 0);
  gint port = g_uri_get_port(parsed);
  gboolean loopback_ok = scheme && g_ascii_strcasecmp(scheme, "http") == 0 &&
    host && (g_ascii_strcasecmp(host, "127.0.0.1") == 0 ||
             g_ascii_strcasecmp(host, "localhost") == 0) &&
    port > 0 && port <= 65535;
  g_uri_unref(parsed);
  return file_ok || loopback_ok;
}

static gchar *kanonisasi_uri_awal(const gchar *uri) {
  GUri *parsed = urai_uri(uri);
  if (!parsed) return NULL;
  const gchar *scheme = g_uri_get_scheme(parsed);
  if (!scheme || g_ascii_strcasecmp(scheme, "file") != 0) {
    g_uri_unref(parsed);
    return g_strdup(uri);
  }
  g_uri_unref(parsed);

  GError *error = NULL;
  gchar *path = g_filename_from_uri(uri, NULL, &error);
  if (error) { g_error_free(error); error = NULL; }
  if (!path) return NULL;

  gchar *path_real = realpath(path, NULL);
  g_free(path);
  if (!path_real) return NULL;

  struct stat info;
  if (stat(path_real, &info) != 0 || !S_ISREG(info.st_mode)) {
    free(path_real);
    return NULL;
  }
  gchar *kanonis = g_filename_to_uri(path_real, NULL, &error);
  free(path_real);
  if (error) { g_error_free(error); g_free(kanonis); return NULL; }
  return kanonis;
}

static gboolean navigasi_dalam_origin_tepercaya(const gchar *awal, const gchar *tujuan) {
  GUri *a = urai_uri(awal);
  GUri *b = urai_uri(tujuan);
  if (!a || !b) { if (a) g_uri_unref(a); if (b) g_uri_unref(b); return FALSE; }
  const gchar *as = g_uri_get_scheme(a), *bs = g_uri_get_scheme(b);
  gboolean sama = as && bs && g_ascii_strcasecmp(as, bs) == 0;
  if (sama && g_ascii_strcasecmp(as, "http") == 0) {
    sama = g_strcmp0(g_uri_get_host(a), g_uri_get_host(b)) == 0 &&
      g_uri_get_port(a) == g_uri_get_port(b);
  } else if (sama && g_ascii_strcasecmp(as, "file") == 0) {
    GError *error = NULL;
    gchar *awal_path = g_filename_from_uri(awal, NULL, &error);
    if (error) { g_error_free(error); error = NULL; }
    gchar *tujuan_path = g_filename_from_uri(tujuan, NULL, &error);
    if (error) { g_error_free(error); error = NULL; }
    if (!awal_path || !tujuan_path) sama = FALSE;
    else {
      // Canonicalisasi leksikal saja tidak menyelesaikan symlink. Gunakan realpath
      // agar navigasi file:// melalui symlink tidak dapat keluar dari direktori UI.
      gchar *awal_real = realpath(awal_path, NULL);
      gchar *tujuan_real = realpath(tujuan_path, NULL);
      if (!awal_real || !tujuan_real) sama = FALSE;
      else {
        gchar *akar_real = g_path_get_dirname(awal_real);
        gchar *prefix = g_strconcat(akar_real, G_DIR_SEPARATOR_S, NULL);
        sama = g_str_has_prefix(tujuan_real, prefix) ||
          g_strcmp0(tujuan_real, akar_real) == 0;
        g_free(prefix);
        g_free(akar_real);
      }
      free(awal_real);
      free(tujuan_real);
    }
    g_free(awal_path); g_free(tujuan_path);
  } else sama = FALSE;
  g_uri_unref(a); g_uri_unref(b);
  return sama;
}

static gchar *jalankan(const gchar *program, const gchar *arg1,
                       const gchar *arg2, const gchar *arg3,
                       gint *status) {
  gchar *argv[5] = { (gchar *)program, (gchar *)arg1,
                     (gchar *)arg2, (gchar *)arg3, NULL };
  gchar *stdout_text = NULL;
  gchar *stderr_text = NULL;
  GError *error = NULL;
  gboolean ok = g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH,
                             NULL, NULL, &stdout_text, &stderr_text,
                             status, &error);
  if (!ok) {
    if (error) g_error_free(error);
    g_free(stdout_text);
    g_free(stderr_text);
    *status = -1;
    return NULL;
  }
  g_free(stderr_text);
  return stdout_text ? stdout_text : g_strdup("");
}

static gboolean baca_wifi(gboolean *nilai) {
  gint status = -1;
  gchar *out = jalankan("nmcli", "radio", "wifi", NULL, &status);
  if (!out || status != 0) { g_free(out); return FALSE; }
  g_strstrip(out);
  if (g_ascii_strcasecmp(out, "enabled") == 0) *nilai = TRUE;
  else if (g_ascii_strcasecmp(out, "disabled") == 0) *nilai = FALSE;
  else { g_free(out); return FALSE; }
  g_free(out);
  return TRUE;
}

static gboolean baca_bluetooth(gboolean *nilai) {
  gint status = -1;
  gchar *out = jalankan("bluetoothctl", "show", NULL, NULL, &status);
  if (!out || status != 0) { g_free(out); return FALSE; }
  gchar **baris = g_strsplit(out, "\n", -1);
  gboolean ditemukan = FALSE;
  for (guint i = 0; baris[i]; i++) {
    gchar *line = g_strstrip(baris[i]);
    if (g_str_has_prefix(line, "Powered:")) {
      gchar *v = g_strstrip(line + strlen("Powered:"));
      if (g_ascii_strcasecmp(v, "yes") == 0) { *nilai = TRUE; ditemukan = TRUE; }
      else if (g_ascii_strcasecmp(v, "no") == 0) { *nilai = FALSE; ditemukan = TRUE; }
      break;
    }
  }
  g_strfreev(baris);
  g_free(out);
  return ditemukan;
}

static gboolean baca_volume(gint *nilai) {
  gint status = -1;
  gchar *out = jalankan("wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@", NULL, &status);
  if (!out || status != 0) { g_free(out); return FALSE; }
  gchar *p = strstr(out, "Volume:");
  if (!p) { g_free(out); return FALSE; }
  p += strlen("Volume:");
  while (g_ascii_isspace(*p)) p++;
  gchar *akhir = NULL;
  gdouble f = g_ascii_strtod(p, &akhir);
  gboolean ok = akhir != p && isfinite(f) && f >= 0.0 && f <= 1.0;
  if (ok) *nilai = (gint)llround(f * 100.0);
  g_free(out);
  return ok;
}

static gboolean baca_mute_audio(gboolean *nilai) {
  gint status = -1;
  gchar *out = jalankan("wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@", NULL, &status);
  if (!out || status != 0) { g_free(out); return FALSE; }
  gboolean valid = strstr(out, "Volume:") != NULL;
  if (valid) *nilai = strstr(out, "[MUTED]") != NULL;
  g_free(out);
  return valid;
}

static gboolean baca_mute_mikrofon(gboolean *nilai) {
  gint status = -1;
  gchar *out = jalankan("wpctl", "get-volume", "@DEFAULT_AUDIO_SOURCE@", NULL, &status);
  if (!out || status != 0) { g_free(out); return FALSE; }
  gboolean valid = strstr(out, "Volume:") != NULL;
  if (valid) *nilai = strstr(out, "[MUTED]") != NULL;
  g_free(out);
  return valid;
}

static gboolean baca_kecerahan(gint *nilai) {
  gint status_aktif = -1, status_maksimum = -1;
  gchar *aktif = jalankan("brightnessctl", "get", NULL, NULL, &status_aktif);
  gchar *maksimum = jalankan("brightnessctl", "max", NULL, NULL, &status_maksimum);
  if (!aktif || !maksimum || status_aktif != 0 || status_maksimum != 0) {
    g_free(aktif); g_free(maksimum); return FALSE;
  }
  gchar *teks_aktif = g_strstrip(aktif);
  gchar *teks_maksimum = g_strstrip(maksimum);
  gchar *akhir_aktif = NULL, *akhir_maksimum = NULL;
  guint64 sekarang = g_ascii_strtoull(teks_aktif, &akhir_aktif, 10);
  guint64 batas = g_ascii_strtoull(teks_maksimum, &akhir_maksimum, 10);
  gboolean valid = akhir_aktif != teks_aktif && akhir_maksimum != teks_maksimum &&
    akhir_aktif && *akhir_aktif == '\0' && akhir_maksimum && *akhir_maksimum == '\0' &&
    batas > 0 && sekarang <= batas && batas <= G_MAXINT64;
  if (valid) *nilai = (gint)llround(((gdouble)sekarang / (gdouble)batas) * 100.0);
  g_free(aktif); g_free(maksimum);
  return valid;
}

static gchar *status_nilai(gboolean berhasil, const gchar *nilai_json,
                           const gchar *kode, const gchar *pesan) {
  if (berhasil) return g_strdup_printf("{\"berhasil\":true,\"nilai\":%s}", nilai_json);
  return g_strdup_printf("{\"berhasil\":false,\"kode\":\"%s\",\"pesan\":\"%s\"}",
                         kode ? kode : "LAYANAN_GAGAL",
                         pesan ? pesan : "Layanan sistem gagal.");
}

static gchar *baca_pengaturan(const gchar *kunci) {
  gboolean b = FALSE;
  gint n = 0;
  if (g_strcmp0(kunci, "wifi") == 0 && baca_wifi(&b))
    return status_nilai(TRUE, b ? "true" : "false", NULL, NULL);
  if (g_strcmp0(kunci, "bluetooth") == 0 && baca_bluetooth(&b))
    return status_nilai(TRUE, b ? "true" : "false", NULL, NULL);
  if (g_strcmp0(kunci, "volume") == 0 && baca_volume(&n)) {
    gchar *v = g_strdup_printf("%d", n);
    gchar *r = status_nilai(TRUE, v, NULL, NULL);
    g_free(v);
    return r;
  }
  if (g_strcmp0(kunci, "mute") == 0 && baca_mute_audio(&b))
    return status_nilai(TRUE, b ? "true" : "false", NULL, NULL);
  if (g_strcmp0(kunci, "mute-mikrofon") == 0 && baca_mute_mikrofon(&b))
    return status_nilai(TRUE, b ? "true" : "false", NULL, NULL);
  if (g_strcmp0(kunci, "kecerahan") == 0 && baca_kecerahan(&n)) {
    gchar *v = g_strdup_printf("%d", n);
    gchar *r = status_nilai(TRUE, v, NULL, NULL);
    g_free(v);
    return r;
  }
  if (g_strcmp0(kunci, "wifi") && g_strcmp0(kunci, "bluetooth") &&
      g_strcmp0(kunci, "volume") && g_strcmp0(kunci, "mute") && g_strcmp0(kunci, "mute-mikrofon") && g_strcmp0(kunci, "kecerahan"))
    return status_nilai(FALSE, NULL, "TIDAK_DIDUKUNG", "Pengaturan belum didukung host Linux.");
  return status_nilai(FALSE, NULL, "LAYANAN_GAGAL", "Perangkat atau layanan sistem tidak tersedia.");
}

static gchar *kapabilitas(void) {
  gboolean wifi = FALSE, bt = FALSE;
  gint volume = 0, kecerahan = 0;
  gboolean mute = FALSE, mute_mikrofon = FALSE;
  return g_strdup_printf("{\"wifi\":%s,\"bluetooth\":%s,\"volume\":%s,\"mute\":%s,\"mute-mikrofon\":%s,\"kecerahan\":%s}",
    baca_wifi(&wifi) ? "true" : "false",
    baca_bluetooth(&bt) ? "true" : "false",
    baca_volume(&volume) ? "true" : "false",
    baca_mute_audio(&mute) ? "true" : "false",
    baca_mute_mikrofon(&mute_mikrofon) ? "true" : "false",
    baca_kecerahan(&kecerahan) ? "true" : "false");
}

/* Radio jaringan mengubah konektivitas perangkat. Konfirmasi dilakukan
 * oleh proses host GTK, bukan dialog HTML yang dapat dipalsukan renderer. */
static gchar *baca_status_jaringan(void) {
  gboolean wifi = FALSE, bluetooth = FALSE;
  gboolean ada_data = FALSE;
  JsonBuilder *builder = json_builder_new();
  json_builder_begin_object(builder);

  if (baca_wifi(&wifi)) {
    json_builder_set_member_name(builder, "wifiAktif");
    json_builder_add_boolean_value(builder, wifi);
    ada_data = TRUE;
  }
  if (baca_bluetooth(&bluetooth)) {
    json_builder_set_member_name(builder, "bluetoothAktif");
    json_builder_add_boolean_value(builder, bluetooth);
    ada_data = TRUE;
  }

  /* Perintah dan seluruh argumen ditetapkan oleh host, bukan renderer. */
  gchar *argv[] = { "nmcli", "-t", "-f",
    "DEVICE,TYPE,STATE,CONNECTION", "device", "status", NULL };
  gchar *stdout_text = NULL, *stderr_text = NULL;
  GError *error = NULL;
  gint status = -1;
  gboolean dijalankan = g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH,
    NULL, NULL, &stdout_text, &stderr_text, &status, &error);
  if (error) g_error_free(error);
  g_free(stderr_text);

  if (dijalankan && status == 0 && stdout_text &&
      strlen(stdout_text) <= 1024 * 1024) {
    gboolean ethernet_ditemukan = FALSE;
    gboolean ethernet_aktif = FALSE;
    gchar *nama_wifi = NULL;
    gchar **baris = g_strsplit(stdout_text, "\n", -1);
    for (guint i = 0; baris[i]; i++) {
      gchar *line = g_strstrip(baris[i]);
      if (!*line) continue;
      gchar **kolom = g_strsplit(line, ":", 4);
      if (kolom[0] && kolom[1] && kolom[2]) {
        const gboolean terhubung = g_str_has_prefix(kolom[2], "connected");
        if (g_strcmp0(kolom[1], "ethernet") == 0) {
          ethernet_ditemukan = TRUE;
          ethernet_aktif = ethernet_aktif || terhubung;
        } else if ((g_strcmp0(kolom[1], "wifi") == 0 ||
                    g_strcmp0(kolom[1], "wifi-p2p") == 0) &&
                   terhubung && kolom[3] && *kolom[3]) {
          g_free(nama_wifi);
          nama_wifi = g_strdup(kolom[3]);
        }
      }
      g_strfreev(kolom);
    }
    g_strfreev(baris);
    if (ethernet_ditemukan) {
      json_builder_set_member_name(builder, "ethernetTerhubung");
      json_builder_add_boolean_value(builder, ethernet_aktif);
      ada_data = TRUE;
    }
    if (nama_wifi) {
      json_builder_set_member_name(builder, "namaWifi");
      json_builder_add_string_value(builder, nama_wifi);
      ada_data = TRUE;
      g_free(nama_wifi);
    }
  }
  g_free(stdout_text);

  if (!ada_data) {
    g_object_unref(builder);
    return g_strdup("null");
  }
  json_builder_end_object(builder);
  JsonGenerator *generator = json_generator_new();
  JsonNode *root = json_builder_get_root(builder);
  json_generator_set_root(generator, root);
  gchar *json = json_generator_to_data(generator, NULL);
  json_node_free(root);
  g_object_unref(generator);
  g_object_unref(builder);
  return json ? json : g_strdup("null");
}

static gboolean konfirmasi_perubahan_radio(HostState *state,
                                            const gchar *kunci,
                                            gboolean aktif) {
  const gchar *nama = g_strcmp0(kunci, "wifi") == 0 ? "Wi-Fi" : "Bluetooth";
  gchar *pesan = g_strdup_printf(
    "Izinkan host NUSANTARA mengubah radio %s menjadi %s?",
    nama, aktif ? "aktif" : "nonaktif");
  GtkWidget *dialog = gtk_message_dialog_new(
    state && state->window ? GTK_WINDOW(state->window) : NULL,
    GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
    GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE, "%s", pesan);
  g_free(pesan);
  gtk_dialog_add_button(GTK_DIALOG(dialog), "_Batal", GTK_RESPONSE_CANCEL);
  gtk_dialog_add_button(GTK_DIALOG(dialog), "_Izinkan perubahan", GTK_RESPONSE_ACCEPT);
  gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_CANCEL);
  gint respons = gtk_dialog_run(GTK_DIALOG(dialog));
  gtk_widget_destroy(dialog);
  return respons == GTK_RESPONSE_ACCEPT;
}

static gchar *terapkan_pengaturan(HostState *state, const gchar *kunci, JsonNode *nilai_node) {
  gint status = -1;
  gchar *out = NULL;
  gboolean nilai_bool = FALSE;
  if (g_strcmp0(kunci, "wifi") == 0 || g_strcmp0(kunci, "bluetooth") == 0) {
    if (!nilai_node || !JSON_NODE_HOLDS_VALUE(nilai_node) ||
        json_node_get_value_type(nilai_node) != G_TYPE_BOOLEAN)
      return status_nilai(FALSE, NULL, "NILAI_TIDAK_VALID", "Nilai harus berupa boolean.");
    nilai_bool = json_node_get_boolean(nilai_node);
    if (!konfirmasi_perubahan_radio(state, kunci, nilai_bool))
      return status_nilai(FALSE, NULL, "OPERASI_DIBATALKAN",
        "Perubahan radio dibatalkan atau tidak diizinkan pada dialog host native.");
    if (g_strcmp0(kunci, "wifi") == 0)
      out = jalankan("nmcli", "radio", "wifi", nilai_bool ? "on" : "off", &status);
    else
      out = jalankan("bluetoothctl", "power", nilai_bool ? "on" : "off", NULL, &status);
  } else if (g_strcmp0(kunci, "volume") == 0) {
    if (!nilai_node || !JSON_NODE_HOLDS_VALUE(nilai_node) ||
        (json_node_get_value_type(nilai_node) != G_TYPE_INT64 &&
         json_node_get_value_type(nilai_node) != G_TYPE_DOUBLE))
      return status_nilai(FALSE, NULL, "NILAI_TIDAK_VALID", "Volume harus berupa angka.");
    GType tipe = json_node_get_value_type(nilai_node);
    gdouble v = tipe == G_TYPE_INT64 ? (gdouble)json_node_get_int(nilai_node) : json_node_get_double(nilai_node);
    if (!isfinite(v) || v < 0 || v > 100)
      return status_nilai(FALSE, NULL, "NILAI_TIDAK_VALID", "Volume harus antara 0 sampai 100.");
    gchar *fraksi = g_strdup_printf("%.2f", v / 100.0);
    out = jalankan("wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", fraksi, &status);
    g_free(fraksi);
  } else if (g_strcmp0(kunci, "mute") == 0) {
    if (!nilai_node || !JSON_NODE_HOLDS_VALUE(nilai_node) ||
        json_node_get_value_type(nilai_node) != G_TYPE_BOOLEAN)
      return status_nilai(FALSE, NULL, "NILAI_TIDAK_VALID", "Mute harus berupa boolean.");
    out = jalankan("wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@",
      json_node_get_boolean(nilai_node) ? "1" : "0", &status);
  } else if (g_strcmp0(kunci, "mute-mikrofon") == 0) {
    if (!nilai_node || !JSON_NODE_HOLDS_VALUE(nilai_node) ||
        json_node_get_value_type(nilai_node) != G_TYPE_BOOLEAN)
      return status_nilai(FALSE, NULL, "NILAI_TIDAK_VALID", "Mute mikrofon harus berupa boolean.");
    out = jalankan("wpctl", "set-mute", "@DEFAULT_AUDIO_SOURCE@",
      json_node_get_boolean(nilai_node) ? "1" : "0", &status);
  } else if (g_strcmp0(kunci, "kecerahan") == 0) {
    if (!nilai_node || !JSON_NODE_HOLDS_VALUE(nilai_node) ||
        (json_node_get_value_type(nilai_node) != G_TYPE_INT64 &&
         json_node_get_value_type(nilai_node) != G_TYPE_DOUBLE))
      return status_nilai(FALSE, NULL, "NILAI_TIDAK_VALID", "Kecerahan harus berupa angka.");
    GType tipe = json_node_get_value_type(nilai_node);
    gdouble v = tipe == G_TYPE_INT64 ? (gdouble)json_node_get_int(nilai_node) : json_node_get_double(nilai_node);
    if (!isfinite(v) || v < 0 || v > 100)
      return status_nilai(FALSE, NULL, "NILAI_TIDAK_VALID", "Kecerahan harus antara 0 sampai 100.");
    gchar *persen = g_strdup_printf("%d%%", (gint)llround(v));
    out = jalankan("brightnessctl", "set", persen, NULL, &status);
    g_free(persen);
  } else {
    return status_nilai(FALSE, NULL, "TIDAK_DIDUKUNG", "Pengaturan belum didukung host Linux.");
  }
  g_free(out);
  if (status != 0)
    return status_nilai(FALSE, NULL, "LAYANAN_GAGAL", "Perintah sistem ditolak atau gagal.");
  return baca_pengaturan(kunci);
}


static gchar *id_paket_aman(const gchar *nama) {
  GString *id = g_string_new("linux.dpkg.");
  for (const gchar *p = nama; p && *p && id->len < 120; p++) {
    if (g_ascii_isalnum(*p) || *p == '.' || *p == '_' || *p == '-') {
      g_string_append_c(id, g_ascii_tolower(*p));
    } else {
      g_string_append_c(id, '.');
    }
  }
  while (id->len > 0 && id->str[id->len - 1] == '.') g_string_truncate(id, id->len - 1);
  return g_string_free(id, FALSE);
}

static gchar *id_aplikasi_sumber_aman(const gchar *sumber, const gchar *nama) {
  GString *id = g_string_new("linux.");
  for (const gchar *p = sumber; p && *p && id->len < 32; p++)
    if (g_ascii_isalnum(*p) || *p == '-') g_string_append_c(id, g_ascii_tolower(*p));
  g_string_append_c(id, '.');
  for (const gchar *p = nama; p && *p && id->len < 120; p++) {
    if (g_ascii_isalnum(*p) || *p == '.' || *p == '_' || *p == '-')
      g_string_append_c(id, g_ascii_tolower(*p));
    else
      g_string_append_c(id, '.');
  }
  while (id->len && id->str[id->len - 1] == '.') g_string_truncate(id, id->len - 1);
  return g_string_free(id, FALSE);
}

static void tambah_aplikasi(JsonBuilder *builder, GHashTable *ids, guint *jumlah,
                            const gchar *sumber, const gchar *id_asal,
                            const gchar *nama, const gchar *versi, gint64 ukuran) {
  if (*jumlah >= 2000 || !nama || !*nama || strlen(nama) > 120 ||
      (versi && strlen(versi) > 80) || !id_asal || !*id_asal) return;
  gchar *id = g_strcmp0(sumber, "dpkg") == 0 ? id_paket_aman(id_asal) : id_aplikasi_sumber_aman(sumber, id_asal);
  if (g_hash_table_contains(ids, id)) { g_free(id); return; }
  g_hash_table_add(ids, g_strdup(id));
  json_builder_begin_object(builder);
  json_builder_set_member_name(builder, "id");
  json_builder_add_string_value(builder, id);
  json_builder_set_member_name(builder, "nama");
  json_builder_add_string_value(builder, nama);
  json_builder_set_member_name(builder, "versi");
  json_builder_add_string_value(builder, versi ? versi : "");
  json_builder_set_member_name(builder, "ukuranByte");
  if (ukuran >= 0) json_builder_add_int_value(builder, ukuran);
  else json_builder_add_null_value(builder);
  json_builder_set_member_name(builder, "sumber");
  json_builder_add_string_value(builder, sumber);
  json_builder_set_member_name(builder, "status");
  json_builder_add_string_value(builder, "tidak-diketahui");
  json_builder_set_member_name(builder, "izin");
  json_builder_begin_array(builder);
  json_builder_end_array(builder);
  json_builder_end_object(builder);
  (*jumlah)++;
  g_free(id);
}

static void inventaris_dpkg(JsonBuilder *builder, GHashTable *ids, guint *jumlah) {
  gint status = -1;
  gchar *out = jalankan("dpkg-query", "-W",
    "-f=${binary:Package}\\t${Version}\\t${db:Status-Status}\\n", NULL, &status);
  if (!out || status != 0 || strlen(out) > 12 * 1024 * 1024) {
    g_free(out);
    return;
  }
  gchar **baris = g_strsplit(out, "\n", -1);
  for (guint i = 0; baris[i] && *jumlah < 2000; i++) {
    gchar **kolom = g_strsplit(baris[i], "\t", 4);
    if (kolom[0] && *kolom[0] && kolom[1] && *kolom[1] && kolom[2] &&
        g_strcmp0(g_strstrip(kolom[2]), "installed") == 0) {
      gchar *nama = g_strstrip(kolom[0]);
      gchar *versi = g_strstrip(kolom[1]);
      tambah_aplikasi(builder, ids, jumlah, "dpkg", nama, nama, versi, -1);
    }
    g_strfreev(kolom);
  }
  g_strfreev(baris);
  g_free(out);
}

static void inventaris_flatpak(JsonBuilder *builder, GHashTable *ids, guint *jumlah) {
  gint status = -1;
  gchar *out = jalankan("flatpak", "list", "--app", "--columns=application,name,version", &status);
  if (!out || status != 0 || strlen(out) > 12 * 1024 * 1024) {
    g_free(out);
    return;
  }
  gchar **baris = g_strsplit(out, "\n", -1);
  for (guint i = 0; baris[i] && *jumlah < 2000; i++) {
    gchar **kolom = g_strsplit(baris[i], "\t", 4);
    if (kolom[0] && *kolom[0] && kolom[1] && *kolom[1]) {
      gchar *app_id = g_strstrip(kolom[0]);
      gchar *nama = g_strstrip(kolom[1]);
      gchar *versi = kolom[2] ? g_strstrip(kolom[2]) : "";
      if (g_strcmp0(app_id, "Application") != 0)
        tambah_aplikasi(builder, ids, jumlah, "flatpak", app_id, nama, versi, -1);
    }
    g_strfreev(kolom);
  }
  g_strfreev(baris);
  g_free(out);
}

static void inventaris_snap(JsonBuilder *builder, GHashTable *ids, guint *jumlah) {
  gint status = -1;
  gchar *out = jalankan("snap", "list", NULL, NULL, &status);
  if (!out || status != 0 || strlen(out) > 12 * 1024 * 1024) {
    g_free(out);
    return;
  }
  gchar **baris = g_strsplit(out, "\n", -1);
  for (guint i = 0; baris[i] && *jumlah < 2000; i++) {
    gchar **bagian = g_strsplit_set(g_strstrip(baris[i]), " \t", -1);
    const gchar *kolom[3] = { NULL, NULL, NULL };
    guint ditemukan = 0;
    for (guint j = 0; bagian[j] && ditemukan < 3; j++) {
      if (*bagian[j]) kolom[ditemukan++] = bagian[j];
    }
    if (ditemukan >= 2 && g_strcmp0(kolom[0], "Name") != 0)
      tambah_aplikasi(builder, ids, jumlah, "snap", kolom[0], kolom[0], kolom[1], -1);
    g_strfreev(bagian);
  }
  g_strfreev(baris);
  g_free(out);
}

static void inventaris_appimage_direktori(JsonBuilder *builder, GHashTable *ids,
                                           guint *jumlah, const gchar *direktori) {
  GError *error = NULL;
  GDir *dir = g_dir_open(direktori, 0, &error);
  if (!dir) { if (error) g_error_free(error); return; }
  const gchar *nama_file = NULL;
  while (*jumlah < 2000 && (nama_file = g_dir_read_name(dir)) != NULL) {
    gsize panjang = strlen(nama_file);
    if (panjang <= 9 || g_ascii_strcasecmp(nama_file + panjang - 9, ".appimage") != 0)
      continue;
    gchar *path = g_build_filename(direktori, nama_file, NULL);
    struct stat info;
    if (stat(path, &info) == 0 && S_ISREG(info.st_mode) &&
        (info.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH))) {
      gchar *label = g_strndup(nama_file, panjang - 9);
      tambah_aplikasi(builder, ids, jumlah, "appimage", nama_file, label, "", (gint64)info.st_size);
      g_free(label);
    }
    g_free(path);
  }
  g_dir_close(dir);
}

static void inventaris_appimage(JsonBuilder *builder, GHashTable *ids, guint *jumlah) {
  gchar *lokasi_pengguna = g_build_filename(g_get_home_dir(), "Applications", NULL);
  inventaris_appimage_direktori(builder, ids, jumlah, lokasi_pengguna);
  inventaris_appimage_direktori(builder, ids, jumlah, "/opt/appimages");
  inventaris_appimage_direktori(builder, ids, jumlah, "/usr/local/share/appimages");
  g_free(lokasi_pengguna);
}

static gchar *inventaris_aplikasi_linux(void) {
  JsonBuilder *builder = json_builder_new();
  json_builder_begin_object(builder);
  json_builder_set_member_name(builder, "berhasil");
  json_builder_add_boolean_value(builder, TRUE);
  json_builder_set_member_name(builder, "aplikasi");
  json_builder_begin_array(builder);

  guint jumlah = 0;
  GHashTable *ids = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
  inventaris_dpkg(builder, ids, &jumlah);
  inventaris_flatpak(builder, ids, &jumlah);
  inventaris_snap(builder, ids, &jumlah);
  inventaris_appimage(builder, ids, &jumlah);
  g_hash_table_unref(ids);

  json_builder_end_array(builder);
  json_builder_end_object(builder);
  JsonGenerator *generator = json_generator_new();
  JsonNode *root = json_builder_get_root(builder);
  json_generator_set_root(generator, root);
  gchar *json = json_generator_to_data(generator, NULL);
  if (json && strlen(json) > 12 * 1024 * 1024) {
    g_free(json);
    json = g_strdup("{\"berhasil\":false,\"aplikasi\":[],\"pesan\":\"Katalog aplikasi melewati batas keluaran aman.\"}");
  }
  json_node_free(root);
  g_object_unref(generator);
  g_object_unref(builder);
  return json;
}


/*
 * Fase 401: kontrak NAS Linux sudah dipublikasikan, tetapi operasi sistem
 * tetap ditolak sampai verifikasi tanda tangan, trust store, staging,
 * otorisasi administrator, jurnal, rollback, dan audit tersedia.
 */
static gchar *status_keamanan_nas_linux(void) {
  return g_strdup(
    "{\"tersedia\":false,\"api\":1,"
    "\"kemampuan\":{"
    "\"pemilihBerkasNative\":false,"
    "\"otorisasiAdministrator\":false,"
    "\"auditPersisten\":false,"
    "\"direktoriTerlindungi\":false,"
    "\"trustStoreTerlindungi\":false},"
    "\"alasan\":["
    "\"Pemilih paket .NAS native belum diimplementasikan.\","
    "\"Otorisasi administrator dan direktori aplikasi terlindungi belum tersedia.\","
    "\"Verifikasi tanda tangan, trust store, transaksi, rollback, dan audit persisten belum tersedia.\"]}");
}

static gchar *tolak_operasi_nas_linux(const gchar *operasi) {
  (void)operasi;
  return g_strdup(
    "{\"berhasil\":false,"
    "\"pesan\":\"Operasi .NAS dikunci oleh host Linux: kontrol keamanan native belum siap. Tidak ada perubahan sistem yang dilakukan.\"}");
}


static gchar *verifikasi_paket_native(HostState *state) {
  GtkWidget *dialog = gtk_file_chooser_dialog_new("Pilih paket untuk pemeriksaan integritas",
    state && state->window ? GTK_WINDOW(state->window) : NULL,
    GTK_FILE_CHOOSER_ACTION_OPEN, "_Batal", GTK_RESPONSE_CANCEL,
    "_Periksa", GTK_RESPONSE_ACCEPT, NULL);
  GtkFileFilter *filter = gtk_file_filter_new();
  gtk_file_filter_set_name(filter, "Paket aplikasi NUSANTARA");
  gtk_file_filter_add_pattern(filter, "*.deb");
  gtk_file_filter_add_pattern(filter, "*.rpm");
  gtk_file_filter_add_pattern(filter, "*.flatpak");
  gtk_file_filter_add_pattern(filter, "*.snap");
  gtk_file_filter_add_pattern(filter, "*.AppImage");
  gtk_file_filter_add_pattern(filter, "*.appimage");
  gtk_file_filter_add_pattern(filter, "*.NAS");
  gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);
  gtk_file_chooser_set_local_only(GTK_FILE_CHOOSER(dialog), TRUE);
  gint pilihan = gtk_dialog_run(GTK_DIALOG(dialog));
  gchar *path = pilihan == GTK_RESPONSE_ACCEPT ? gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog)) : NULL;
  gtk_widget_destroy(dialog);
  if (!path) return g_strdup("{\"berhasil\":false,\"kode\":\"DIBATALKAN\"}");

  gint fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
  g_free(path);
  if (fd < 0) return g_strdup("{\"berhasil\":false,\"kode\":\"BERKAS_TIDAK_DAPAT_DIBUKA\"}");

  struct stat awal, akhir;
  const guint64 batas = G_GUINT64_CONSTANT(4294967296);
  if (fstat(fd, &awal) != 0 || !S_ISREG(awal.st_mode) ||
      awal.st_size <= 0 || (guint64)awal.st_size > batas) {
    close(fd);
    return g_strdup("{\"berhasil\":false,\"kode\":\"BERKAS_TIDAK_VALID\"}");
  }

  GChecksum *checksum = g_checksum_new(G_CHECKSUM_SHA256);
  guint8 buffer[65536];
  guint64 total = 0;
  gboolean berhasil = TRUE;
  for (;;) {
    ssize_t n = read(fd, buffer, sizeof(buffer));
    if (n == 0) break;
    if (n < 0) {
      if (errno == EINTR) continue;
      berhasil = FALSE;
      break;
    }
    total += (guint64)n;
    if (total > batas) {
      berhasil = FALSE;
      break;
    }
    g_checksum_update(checksum, buffer, (gsize)n);
  }

  gboolean metadata_tetap =
    fstat(fd, &akhir) == 0 &&
    awal.st_dev == akhir.st_dev &&
    awal.st_ino == akhir.st_ino &&
    awal.st_size == akhir.st_size &&
    awal.st_mtim.tv_sec == akhir.st_mtim.tv_sec &&
    awal.st_mtim.tv_nsec == akhir.st_mtim.tv_nsec &&
    awal.st_ctim.tv_sec == akhir.st_ctim.tv_sec &&
    awal.st_ctim.tv_nsec == akhir.st_ctim.tv_nsec &&
    total == (guint64)awal.st_size;
  close(fd);

  if (!berhasil || !metadata_tetap) {
    g_checksum_free(checksum);
    return g_strdup("{\"berhasil\":false,\"kode\":\"BERKAS_BERUBAH_SAAT_DIBACA\"}");
  }

  gchar *hasil = g_strdup_printf("{\"berhasil\":true,\"sumber\":\"host-native\",\"berkasDipilihNative\":true,\"ukuranByte\":%llu,\"sha256\":\"%s\"}",
    (unsigned long long)total, g_checksum_get_string(checksum));
  g_checksum_free(checksum);
  return hasil;
}


static gboolean id_valid(const gchar *id) {
  if (!id || !*id || strlen(id) > 64) return FALSE;
  for (const gchar *p = id; *p; p++)
    if (!(g_ascii_isalnum(*p) || *p == '_' || *p == '-')) return FALSE;
  return TRUE;
}

static void kirim_balasan(WebKitWebView *view, const gchar *id,
                          gboolean ok, const gchar *data_json) {
  gchar *id_json = g_strescape(id ? id : "", NULL);
  gchar *payload = ok
    ? g_strdup_printf("{\"id\":\"%s\",\"berhasil\":true,\"data\":%s}", id_json, data_json ? data_json : "null")
    : g_strdup_printf("{\"id\":\"%s\",\"berhasil\":false,\"galat\":\"Permintaan native tidak valid atau gagal.\"}", id_json);
  gchar *payload_json = g_strescape(payload, NULL);
  gchar *script = g_strdup_printf("window.__nusantaraHostSelesaikan(JSON.parse(\"%s\"));", payload_json);
  webkit_web_view_run_javascript(view, script, NULL, NULL, NULL);
  g_free(script); g_free(payload_json); g_free(payload); g_free(id_json);
}

static void pesan_host(WebKitUserContentManager *manager,
                       WebKitJavascriptResult *result, gpointer user_data) {
  (void)manager;
  HostState *state = (HostState *)user_data;
  JSCValue *js = webkit_javascript_result_get_js_value(result);
  gchar *raw = jsc_value_to_string(js);
  JsonParser *parser = json_parser_new();
  GError *error = NULL;
  if (!json_parser_load_from_data(parser, raw, -1, &error)) {
    if (error) g_error_free(error);
    g_free(raw); g_object_unref(parser); return;
  }
  JsonNode *root = json_parser_get_root(parser);
  if (!root || !JSON_NODE_HOLDS_OBJECT(root)) {
    g_free(raw); g_object_unref(parser); return;
  }
  JsonObject *obj = json_node_get_object(root);
  JsonNode *id_node = json_object_get_member(obj, "id");
  JsonNode *method_node = json_object_get_member(obj, "method");
  JsonNode *args_node = json_object_get_member(obj, "args");
  const gchar *id = (id_node && JSON_NODE_HOLDS_VALUE(id_node) &&
    json_node_get_value_type(id_node) == G_TYPE_STRING) ? json_node_get_string(id_node) : NULL;
  const gchar *method = (method_node && JSON_NODE_HOLDS_VALUE(method_node) &&
    json_node_get_value_type(method_node) == G_TYPE_STRING) ? json_node_get_string(method_node) : NULL;
  JsonArray *args = (args_node && JSON_NODE_HOLDS_ARRAY(args_node))
    ? json_node_get_array(args_node) : NULL;
  if (!id_valid(id) || !method) {
    g_free(raw); g_object_unref(parser); return;
  }

  gchar *data = NULL;
  gboolean ok = TRUE;
  if (g_strcmp0(method, "aplikasiDaftar") == 0 && (!args || json_array_get_length(args) == 0)) {
    data = inventaris_aplikasi_linux();
  } else if (g_strcmp0(method, "status") == 0 && (!args || json_array_get_length(args) == 0)) {
    data = status_keamanan_nas_linux();
  } else if (g_strcmp0(method, "nasPratinjau") == 0 && (!args || json_array_get_length(args) == 0)) {
    data = tolak_operasi_nas_linux("pratinjau");
  } else if (g_strcmp0(method, "nasPasang") == 0 && args && json_array_get_length(args) == 1) {
    data = tolak_operasi_nas_linux("pasang");
  } else if (g_strcmp0(method, "nasHapus") == 0 && args && json_array_get_length(args) == 1) {
    data = tolak_operasi_nas_linux("hapus");
  } else if (g_strcmp0(method, "nasVerifikasiPaket") == 0 && (!args || json_array_get_length(args) == 0)) {
    data = verifikasi_paket_native(state);

  } else if (g_strcmp0(method, "bacaKapabilitas") == 0 && (!args || json_array_get_length(args) == 0)) {
    data = kapabilitas();
  } else if (g_strcmp0(method, "jaringanStatus") == 0 && (!args || json_array_get_length(args) == 0)) {
    data = baca_status_jaringan();
  } else if (g_strcmp0(method, "baca") == 0 && args && json_array_get_length(args) == 1) {
    JsonNode *key_node = json_array_get_element(args, 0);
    const gchar *key = (key_node && JSON_NODE_HOLDS_VALUE(key_node) &&
      json_node_get_value_type(key_node) == G_TYPE_STRING) ? json_node_get_string(key_node) : NULL;
    if (key) data = baca_pengaturan(key); else ok = FALSE;
  } else if (g_strcmp0(method, "terapkan") == 0 && args && json_array_get_length(args) == 2) {
    JsonNode *key_node = json_array_get_element(args, 0);
    const gchar *key = (key_node && JSON_NODE_HOLDS_VALUE(key_node) &&
      json_node_get_value_type(key_node) == G_TYPE_STRING) ? json_node_get_string(key_node) : NULL;
    if (key) data = terapkan_pengaturan(state, key, json_array_get_element(args, 1)); else ok = FALSE;
  } else {
    ok = FALSE;
  }
  kirim_balasan(state->webview, id, ok, data);
  g_free(data); g_free(raw); g_object_unref(parser);
}

static const gchar *skrip_bridge =
"(()=>{"
"const pending=new Map();let seq=0;"
"Object.defineProperty(window,'__nusantaraHostSelesaikan',{configurable:false,writable:false,enumerable:false,"
"value:(r)=>{const p=pending.get(r.id);if(!p)return;pending.delete(r.id);clearTimeout(p.timer);"
"r.berhasil?p.resolve(r.data):p.reject(new Error(r.galat||'Host native gagal'));}});"
"const call=(method,args=[])=>new Promise((resolve,reject)=>{"
"const id='linux_'+(++seq).toString(36);const timer=setTimeout(()=>{if(pending.delete(id))reject(new Error('Waktu tunggu host native habis'));},10000);"
"pending.set(id,{resolve,reject,timer});"
"try{window.webkit.messageHandlers.nusantaraHost.postMessage(JSON.stringify({id,method,args}));}"
"catch(e){clearTimeout(timer);pending.delete(id);reject(e);}});"
"const aplikasi=Object.freeze({listar:()=>call('aplikasiDaftar')});"
"const nas=Object.freeze({pratinjauPemasangan:()=>call('nasPratinjau'),"
"verifikasiPaket:()=>call('nasVerifikasiPaket'),"
"pasang:(input)=>call('nasPasang',[input]),hapus:(input)=>call('nasHapus',[input])});"
"const keamanan=Object.freeze({periksaTrustStore:()=>call('periksaTrustStore')});"
"const status=()=>call('status');"
"const jaringan=Object.freeze({bacaStatus:()=>call('jaringanStatus'),"
"atur:async(k,v)=>{const r=await call('terapkan',[k,v]);return !!r?.berhasil&&r.nilai===v;}});"
"const pengaturan=Object.freeze({bacaKapabilitas:()=>call('bacaKapabilitas'),"
"baca:(k)=>call('baca',[k]),terapkan:(k,v)=>call('terapkan',[k,v])});"
"Object.defineProperty(window,'nusantaraNative',{value:Object.freeze({versiApi:1,aplikasi,pengaturan,jaringan,nas,keamanan,status}),"
"configurable:false,enumerable:true,writable:false});"
"})();";

static gboolean navigasi_diizinkan(WebKitWebView *view, WebKitPolicyDecision *decision,
                                    WebKitPolicyDecisionType type, gpointer data) {
  (void)view;
  if (type != WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION) return FALSE;
  HostState *state = (HostState *)data;
  WebKitNavigationPolicyDecision *nav = WEBKIT_NAVIGATION_POLICY_DECISION(decision);
  WebKitNavigationAction *action = webkit_navigation_policy_decision_get_navigation_action(nav);
  WebKitURIRequest *request = webkit_navigation_action_get_request(action);
  const gchar *uri = webkit_uri_request_get_uri(request);
  if (uri_tepercaya(uri) && navigasi_dalam_origin_tepercaya(state->uri, uri)) return FALSE;
  webkit_policy_decision_ignore(decision);
  return TRUE;
}

static void aktifkan(HostState *state) {
  g_printerr("NUSANTARA_WEBKIT_HOST_ACTIVATE\n");
  state->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  g_signal_connect(state->window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
  gtk_window_set_title(GTK_WINDOW(state->window), "NUSANTARA OS");
  gtk_window_set_default_size(GTK_WINDOW(state->window), 1280, 800);

  WebKitUserContentManager *manager = webkit_user_content_manager_new();
  webkit_user_content_manager_register_script_message_handler(manager, "nusantaraHost");
  g_signal_connect(manager, "script-message-received::nusantaraHost", G_CALLBACK(pesan_host), state);
  WebKitUserScript *script = webkit_user_script_new(skrip_bridge,
    WEBKIT_USER_CONTENT_INJECT_TOP_FRAME, WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START, NULL, NULL);
  webkit_user_content_manager_add_script(manager, script);
  webkit_user_script_unref(script);

  state->webview = WEBKIT_WEB_VIEW(webkit_web_view_new_with_user_content_manager(manager));
  g_signal_connect(state->webview, "decide-policy", G_CALLBACK(navigasi_diizinkan), state);
  gtk_container_add(GTK_CONTAINER(state->window), GTK_WIDGET(state->webview));
  webkit_web_view_load_uri(state->webview, state->uri);
  gtk_widget_show_all(state->window);
  g_printerr("NUSANTARA_WEBKIT_HOST_READY\n");
}

int main(int argc, char **argv) {
  if (argc != 2 || !uri_tepercaya(argv[1])) {
    g_printerr("Pemakaian: nusantara-webkit-host <file:///.../dist/index.html atau http://127.0.0.1:port/>\n");
    return 2;
  }
  // Bekukan origin file:// pada target nyata saat proses dimulai. Jangan
  // menghitung ulang root dari symlink awal pada setiap navigasi.
  gchar *uri = kanonisasi_uri_awal(argv[1]);
  if (!uri) {
    g_printerr("URI awal tidak dapat dikanonisasi atau bukan berkas UI reguler.\n");
    return 2;
  }
  gtk_init(&argc, &argv);
  HostState state = { uri, NULL, NULL };
  g_printerr("NUSANTARA_WEBKIT_HOST_MAIN\n");
  aktifkan(&state);
  gtk_main();
  g_free(uri);
  return 0;
}
