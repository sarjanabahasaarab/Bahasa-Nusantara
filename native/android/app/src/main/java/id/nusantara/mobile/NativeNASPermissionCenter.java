package id.nusantara.mobile;

import org.json.JSONArray;
import org.json.JSONObject;

/** Read-only classification of permissions declared by NAS manifests. */
final class NativeNASPermissionCenter {
    private NativeNASPermissionCenter() { }

    static JSONObject classify(String permission) throws Exception {
        JSONObject item = new JSONObject();
        item.put("izin", permission == null ? "" : permission);
        if ("berkas-baca".equals(permission)) {
            item.put("kelompok", "Berkas"); item.put("risiko", "rendah");
            item.put("keterangan", "Meminta kemampuan membaca berkas melalui adaptor host.");
        } else if ("berkas-tulis".equals(permission)) {
            item.put("kelompok", "Berkas"); item.put("risiko", "tinggi");
            item.put("keterangan", "Meminta kemampuan membuat atau mengubah berkas melalui adaptor host.");
        } else if ("jaringan".equals(permission)) {
            item.put("kelompok", "Jaringan"); item.put("risiko", "tinggi");
            item.put("keterangan", "Meminta kemampuan komunikasi jaringan; tujuan dan data perlu ditinjau.");
        } else if ("kamera".equals(permission)) {
            item.put("kelompok", "Sensor perangkat"); item.put("risiko", "tinggi");
            item.put("keterangan", "Meminta akses kamera; dapat menangkap gambar atau video jika host mendukungnya.");
        } else if ("mikrofon".equals(permission)) {
            item.put("kelompok", "Sensor perangkat"); item.put("risiko", "tinggi");
            item.put("keterangan", "Meminta akses mikrofon; dapat menangkap audio jika host mendukungnya.");
        } else if ("lokasi".equals(permission)) {
            item.put("kelompok", "Lokasi"); item.put("risiko", "tinggi");
            item.put("keterangan", "Meminta data lokasi perangkat jika host mendukungnya.");
        } else if ("notifikasi".equals(permission)) {
            item.put("kelompok", "Notifikasi"); item.put("risiko", "sedang");
            item.put("keterangan", "Meminta kemampuan mengirim notifikasi melalui host.");
        } else {
            item.put("kelompok", "Tidak dikenal"); item.put("risiko", "tidak-dikenal");
            item.put("keterangan", "Izin tidak termasuk daftar resmi NAS; jangan menganggapnya aman.");
        }
        return item;
    }

    static JSONObject summarize(JSONArray applications) throws Exception {
        JSONObject result = new JSONObject();
        int appCount = 0, permissionCount = 0, high = 0, medium = 0, low = 0, unknown = 0;
        JSONArray rows = new JSONArray();
        if (applications != null) for (int i = 0; i < applications.length(); i++) {
            JSONObject app = applications.optJSONObject(i);
            if (app == null) continue;
            appCount++;
            JSONArray declared = app.optJSONArray("izin");
            JSONArray classified = new JSONArray();
            if (declared != null) for (int j = 0; j < declared.length(); j++) {
                JSONObject permission = classify(declared.optString(j));
                classified.put(permission);
                permissionCount++;
                String risk = permission.optString("risiko");
                if ("tinggi".equals(risk)) high++;
                else if ("sedang".equals(risk)) medium++;
                else if ("rendah".equals(risk)) low++;
                else unknown++;
            }
            JSONObject row = new JSONObject();
            row.put("id", app.optString("id"));
            row.put("nama", app.optString("nama", app.optString("id")));
            row.put("izin", classified);
            rows.put(row);
        }
        result.put("jumlahAplikasi", appCount);
        result.put("jumlahIzin", permissionCount);
        result.put("risikoTinggi", high);
        result.put("risikoSedang", medium);
        result.put("risikoRendah", low);
        result.put("izinTidakDikenal", unknown);
        result.put("aplikasi", rows);
        return result;
    }
}
