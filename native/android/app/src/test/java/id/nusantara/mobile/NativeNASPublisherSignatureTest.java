package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;

import static org.junit.Assert.assertTrue;

import org.json.JSONObject;
import org.junit.Test;

import java.nio.charset.StandardCharsets;

/** RFC 8032 Ed25519 test vector 1: empty message. */
public final class NativeNASPublisherSignatureTest {
    private static final String PUBLIC_KEY =
        "-----BEGIN PUBLIC KEY-----\n" +
        "MCowBQYDK2VwAyEA11qYAYKxCrfVS/7TyWQHOg7hcvPapiMlrwIaaPcHURo=\n" +
        "-----END PUBLIC KEY-----\n";
    private static final String SIGNATURE =
        "5VZDAMNgrHKQhuLMgG6CioSHfx645dl02HPgZSJJAVVfuIIVkKM7rMYeOXAc+bRr0lv18FlbviRlUUFDjnoQCw==";

    @Test public void verifiesRfc8032Ed25519Signature() throws Exception {
        String signature = SIGNATURE;
        JSONObject metadata = new JSONObject();
        metadata.put("format", "NUSANTARA-NAS-SIGNATURE");
        metadata.put("versi", 1);
        metadata.put("algoritma", "Ed25519");
        metadata.put("idPenerbit", "penerbit-uji-rfc8032");
        metadata.put("kunciPublikPEM", PUBLIC_KEY);
        metadata.put("sidikJariKunci", NativeNASPublisherSignature.fingerprint(PUBLIC_KEY));
        metadata.put("tandaTangan", signature);
        JSONObject verified = NativeNASPublisherSignature.verify(
            metadata.toString().getBytes(StandardCharsets.UTF_8), new byte[0]);
        assertTrue(verified.optBoolean("valid"));
        assertEquals("penerbit-uji-rfc8032", verified.optString("idPenerbit"));
    }

    @Test public void rejectsTamperedManifestAndMalformedKey() throws Exception {
        JSONObject metadata = new JSONObject();
        metadata.put("format", "NUSANTARA-NAS-SIGNATURE");
        metadata.put("versi", 1);
        metadata.put("algoritma", "Ed25519");
        metadata.put("idPenerbit", "penerbit-uji-rfc8032");
        metadata.put("kunciPublikPEM", PUBLIC_KEY);
        metadata.put("sidikJariKunci", NativeNASPublisherSignature.fingerprint(PUBLIC_KEY));
        metadata.put("tandaTangan", SIGNATURE);
        try {
            NativeNASPublisherSignature.verify(metadata.toString().getBytes(StandardCharsets.UTF_8),
                "manifest-diubah".getBytes(StandardCharsets.UTF_8));
            throw new AssertionError("Tanda tangan harus gagal untuk manifest yang berubah.");
        } catch (IllegalArgumentException expected) {
            assertTrue(expected.getMessage().contains("tidak valid"));
        }
    }

    @Test public void rejectsMalformedPublicKey() throws Exception {
        try {
            NativeNASPublisherSignature.decodePublicKey("not-a-public-key");
            throw new AssertionError("Kunci publik yang tidak valid harus ditolak.");
        } catch (IllegalArgumentException expected) {
            assertTrue(expected.getMessage().contains("PEM PUBLIC KEY"));
        }
    }
}
