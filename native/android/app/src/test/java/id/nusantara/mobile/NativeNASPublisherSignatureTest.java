package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;

import static org.junit.Assert.assertTrue;

import org.json.JSONObject;
import org.bouncycastle.crypto.params.Ed25519PrivateKeyParameters;
import org.bouncycastle.crypto.signers.Ed25519Signer;
import org.bouncycastle.util.encoders.Base64;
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


    @Test public void verifiesPublisherRotationSignedByOldKey() throws Exception {
        byte[] oldSeed = org.bouncycastle.util.encoders.Hex.decode(
            "9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60");
        Ed25519PrivateKeyParameters oldPrivate = new Ed25519PrivateKeyParameters(oldSeed, 0);
        String newPem = "-----BEGIN PUBLIC KEY-----\\n" +
            "MCowBQYDK2VwAyEAPUAXw+hDiVqStwqnTRt+vJyYLM8uxJaMwM1V8Sr0Zgw=\\n" +
            "-----END PUBLIC KEY-----\\n";
        String oldFingerprint = NativeNASPublisherSignature.fingerprint(PUBLIC_KEY);
        String newFingerprint = NativeNASPublisherSignature.fingerprint(newPem);
        byte[] payload = NativeNASPublisherSignature.rotationPayload(
            "penerbit-uji-rfc8032", oldFingerprint, newPem, newFingerprint);
        Ed25519Signer signer = new Ed25519Signer();
        signer.init(true, oldPrivate);
        signer.update(payload, 0, payload.length);
        JSONObject statement = new JSONObject();
        statement.put("format", "NUSANTARA-NAS-KEY-ROTATION");
        statement.put("versi", 1);
        statement.put("algoritma", "Ed25519");
        statement.put("idPenerbit", "penerbit-uji-rfc8032");
        statement.put("sidikJariKunciLama", oldFingerprint);
        statement.put("kunciPublikBaruPEM", newPem);
        statement.put("sidikJariKunciBaru", newFingerprint);
        statement.put("tandaTangan", Base64.toBase64String(signer.generateSignature()));

        JSONObject verified = NativeNASPublisherSignature.verifyRotation(
            statement.toString().getBytes(StandardCharsets.UTF_8), PUBLIC_KEY);
        assertTrue(verified.optBoolean("valid"));
        assertEquals(newFingerprint, verified.optString("sidikJariKunciBaru"));

        statement.put("idPenerbit", "penerbit-yang-berbeda");
        try {
            NativeNASPublisherSignature.verifyRotation(
                statement.toString().getBytes(StandardCharsets.UTF_8), PUBLIC_KEY);
            throw new AssertionError("Perubahan ID penerbit harus membatalkan tanda tangan rotasi.");
        } catch (IllegalArgumentException expected) {
            assertTrue(expected.getMessage().contains("tidak disahkan"));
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
