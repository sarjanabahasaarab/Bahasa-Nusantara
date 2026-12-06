package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertTrue;

import org.json.JSONArray;
import org.json.JSONObject;
import org.junit.Test;

public final class NativeNASPermissionCenterTest {
    @Test public void classifiesAllSupportedNasPermissions() throws Exception {
        assertEquals("rendah", NativeNASPermissionCenter.classify("berkas-baca").getString("risiko"));
        assertEquals("tinggi", NativeNASPermissionCenter.classify("berkas-tulis").getString("risiko"));
        assertEquals("tinggi", NativeNASPermissionCenter.classify("jaringan").getString("risiko"));
        assertEquals("tinggi", NativeNASPermissionCenter.classify("kamera").getString("risiko"));
        assertEquals("tinggi", NativeNASPermissionCenter.classify("mikrofon").getString("risiko"));
        assertEquals("tinggi", NativeNASPermissionCenter.classify("lokasi").getString("risiko"));
        assertEquals("sedang", NativeNASPermissionCenter.classify("notifikasi").getString("risiko"));
    }

    @Test public void summarizesDeclaredPermissionsPerApplication() throws Exception {
        JSONArray apps = new JSONArray()
            .put(new JSONObject().put("id", "app.satu").put("nama", "Aplikasi Satu")
                .put("izin", new JSONArray().put("berkas-baca").put("kamera").put("notifikasi")))
            .put(new JSONObject().put("id", "app.dua").put("izin", new JSONArray()));
        JSONObject summary = NativeNASPermissionCenter.summarize(apps);
        assertEquals(2, summary.getInt("jumlahAplikasi"));
        assertEquals(3, summary.getInt("jumlahIzin"));
        assertEquals(1, summary.getInt("risikoTinggi"));
        assertEquals(1, summary.getInt("risikoSedang"));
        assertEquals(1, summary.getInt("risikoRendah"));
        assertEquals(0, summary.getInt("izinTidakDikenal"));
        assertEquals(2, summary.getJSONArray("aplikasi").length());
    }

    @Test public void treatsUnknownPermissionAsUntrustedMetadata() throws Exception {
        JSONObject item = NativeNASPermissionCenter.classify("akses-rahasia");
        assertEquals("tidak-dikenal", item.getString("risiko"));
        assertTrue(item.getString("keterangan").contains("Tidak termasuk"));
    }
}
