package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.json.JSONArray;
import org.json.JSONObject;
import org.junit.Test;

public final class NativeNASSecuritySummaryTest {
    @Test public void summarizesTrustAndIntegrityStates() throws Exception {
        JSONObject catalog = new JSONObject()
            .put("sukses", true)
            .put("paket", new JSONArray()
                .put(new JSONObject().put("ditandatangani", true).put("tepercaya", true))
                .put(new JSONObject().put("ditandatangani", true).put("tepercaya", false))
                .put(new JSONObject().put("ditandatangani", false)))
            .put("temuan", new JSONArray().put("paket unsigned"));
        JSONObject installed = new JSONObject().put("sukses", true)
            .put("aplikasi", new JSONArray().put(new JSONObject().put("id", "contoh")));
        JSONObject health = new JSONObject().put("sukses", true)
            .put("aplikasi", new JSONArray()
                .put(new JSONObject().put("sehat", true).put("statusTandaTangan", "valid-tepercaya"))
                .put(new JSONObject().put("sehat", false).put("statusTandaTangan", "valid-tidak-tepercaya"))
                .put(new JSONObject().put("sehat", true).put("statusTandaTangan", "tanpa-tanda-tangan"))
                .put(new JSONObject().put("sehat", true).put("statusTandaTangan", "tanda-tangan-tidak-valid"))
                .put(new JSONObject().put("sehat", true).put("statusTandaTangan", "trust-store-tidak-tersedia")));
        JSONObject trusted = new JSONObject().put("sukses", true)
            .put("penerbit", new JSONArray().put(new JSONObject().put("idPenerbit", "penerbit-a")));

        JSONObject summary = NativeNASSecuritySummary.summarize(catalog, installed, health, trusted);
        assertTrue(summary.getBoolean("sukses"));
        assertEquals(3, summary.getInt("jumlahPaket"));
        assertEquals(1, summary.getInt("ditandatanganiTepercaya"));
        assertEquals(1, summary.getInt("ditandatanganiBelumTepercaya"));
        assertEquals(1, summary.getInt("tanpaTandaTangan"));
        assertEquals(1, summary.getInt("temuanKatalog"));
        assertEquals(1, summary.getInt("jumlahPenerbit"));
        assertEquals(1, summary.getInt("jumlahTerpasang"));
        assertEquals(4, summary.getInt("instalasiSehat"));
        assertEquals(1, summary.getInt("instalasiBermasalah"));
        assertEquals(1, summary.getInt("instalasiDitandatanganiTepercaya"));
        assertEquals(1, summary.getInt("instalasiDitandatanganiBelumTepercaya"));
        assertEquals(1, summary.getInt("instalasiTanpaTandaTangan"));
        assertEquals(1, summary.getInt("instalasiTandaTanganTidakValid"));
        assertEquals(1, summary.getInt("instalasiTrustStoreTidakTersedia"));
    }

    @Test public void failsClosedWhenAnySecuritySourceIsUnavailable() throws Exception {
        JSONObject valid = new JSONObject().put("sukses", true);
        JSONObject invalid = new JSONObject().put("sukses", false);
        JSONObject summary = NativeNASSecuritySummary.summarize(valid, valid, invalid, valid);
        assertFalse(summary.getBoolean("sukses"));
        assertTrue(summary.getString("pesan").contains("tidak dapat diverifikasi"));
    }
}
