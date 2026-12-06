package id.nusantara.mobile;

import org.json.JSONArray;
import org.json.JSONObject;

/** Pure aggregation for the read-only NAS Security Center. */
final class NativeNASSecuritySummary {
    private NativeNASSecuritySummary() { }

    static JSONObject summarize(JSONObject catalog, JSONObject installed, JSONObject health, JSONObject trusted) throws Exception {
        JSONObject result = new JSONObject();
        if (catalog == null || installed == null || health == null || trusted == null
                || !catalog.optBoolean("sukses") || !installed.optBoolean("sukses")
                || !health.optBoolean("sukses") || !trusted.optBoolean("sukses")) {
            result.put("sukses", false);
            result.put("pesan", "Satu atau lebih sumber keamanan NAS tidak dapat diverifikasi.");
            return result;
        }
        JSONArray packages = catalog.optJSONArray("paket");
        JSONArray findings = catalog.optJSONArray("temuan");
        JSONArray apps = installed.optJSONArray("aplikasi");
        JSONArray healthRows = health.optJSONArray("aplikasi");
        JSONArray publishers = trusted.optJSONArray("penerbit");
        int signedTrusted = 0;
        int signedUntrusted = 0;
        int unsigned = 0;
        if (packages != null) for (int i = 0; i < packages.length(); i++) {
            JSONObject item = packages.getJSONObject(i);
            if (item.optBoolean("ditandatangani")) {
                if (item.optBoolean("tepercaya")) signedTrusted++;
                else signedUntrusted++;
            } else unsigned++;
        }
        int healthy = 0;
        int unhealthy = 0;
        if (healthRows != null) for (int i = 0; i < healthRows.length(); i++) {
            if (healthRows.getJSONObject(i).optBoolean("sehat")) healthy++;
            else unhealthy++;
        }
        result.put("sukses", true);
        result.put("jumlahPaket", packages == null ? 0 : packages.length());
        result.put("ditandatanganiTepercaya", signedTrusted);
        result.put("ditandatanganiBelumTepercaya", signedUntrusted);
        result.put("tanpaTandaTangan", unsigned);
        result.put("temuanKatalog", findings == null ? 0 : findings.length());
        result.put("jumlahPenerbit", publishers == null ? 0 : publishers.length());
        result.put("jumlahTerpasang", apps == null ? 0 : apps.length());
        result.put("instalasiSehat", healthy);
        result.put("instalasiBermasalah", unhealthy);
        return result;
    }
}
