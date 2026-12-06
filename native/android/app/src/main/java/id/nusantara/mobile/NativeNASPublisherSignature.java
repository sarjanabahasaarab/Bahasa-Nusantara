package id.nusantara.mobile;

import org.bouncycastle.util.encoders.Base64;

import org.bouncycastle.asn1.ASN1Primitive;
import org.bouncycastle.asn1.x509.SubjectPublicKeyInfo;
import org.bouncycastle.crypto.params.Ed25519PublicKeyParameters;
import org.bouncycastle.crypto.signers.Ed25519Signer;

import org.json.JSONObject;

import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Locale;

/** Verifikasi metadata tanda tangan paket NAS yang kompatibel dengan minSdk 24. */
final class NativeNASPublisherSignature {
    private NativeNASPublisherSignature() { }

    static String fingerprint(String publicKeyPem) throws Exception {
        byte[] digest = MessageDigest.getInstance("SHA-256")
            .digest(publicKeyPem.getBytes(StandardCharsets.UTF_8));
        StringBuilder hex = new StringBuilder(64);
        for (byte value : digest) hex.append(String.format(Locale.ROOT, "%02x", value & 255));
        return hex.toString();
    }

    static byte[] decodePublicKey(String pem) throws Exception {
        if (pem == null || pem.length() > 8192 ||
                !pem.startsWith("-----BEGIN PUBLIC KEY-----") ||
                !pem.contains("-----END PUBLIC KEY-----")) {
            throw new IllegalArgumentException("Kunci publik Ed25519 harus berupa PEM PUBLIC KEY.");
        }
        String base64 = pem.replace("-----BEGIN PUBLIC KEY-----", "")
            .replace("-----END PUBLIC KEY-----", "").replaceAll("\\s", "");
        byte[] der = Base64.decode(base64);
        SubjectPublicKeyInfo info = SubjectPublicKeyInfo.getInstance(ASN1Primitive.fromByteArray(der));
        if (!"1.3.101.112".equals(info.getAlgorithm().getAlgorithm().getId())) {
            throw new IllegalArgumentException("Algoritma kunci publik bukan Ed25519.");
        }
        byte[] raw = info.getPublicKeyData().getBytes();
        if (raw.length != Ed25519PublicKeyParameters.KEY_SIZE) {
            throw new IllegalArgumentException("Panjang kunci publik Ed25519 tidak valid.");
        }
        return raw;
    }

    static byte[] rotationPayload(String publisher, String oldFingerprint, String newPem, String newFingerprint) {
        String payload = "NUSANTARA-NAS-KEY-ROTATION\n1\n" + publisher + "\n" +
            oldFingerprint.toLowerCase(Locale.ROOT) + "\n" + newFingerprint.toLowerCase(Locale.ROOT) +
            "\n" + newPem;
        return payload.getBytes(StandardCharsets.UTF_8);
    }

    static JSONObject verifyRotation(byte[] rotationJson, String oldPublicKeyPem) throws Exception {
        if (rotationJson == null || rotationJson.length == 0 || rotationJson.length > 32 * 1024) {
            throw new IllegalArgumentException("Pernyataan rotasi kosong atau terlalu besar.");
        }
        JSONObject metadata = new JSONObject(new String(rotationJson, StandardCharsets.UTF_8));
        if (!"NUSANTARA-NAS-KEY-ROTATION".equals(metadata.optString("format")) ||
                metadata.optInt("versi", -1) != 1 || !"Ed25519".equals(metadata.optString("algoritma"))) {
            throw new IllegalArgumentException("Format pernyataan rotasi kunci tidak didukung.");
        }
        String publisher = metadata.optString("idPenerbit");
        String oldFingerprint = metadata.optString("sidikJariKunciLama");
        String newPem = metadata.optString("kunciPublikBaruPEM");
        String newFingerprint = metadata.optString("sidikJariKunciBaru");
        String signatureText = metadata.optString("tandaTangan");
        if (publisher.trim().isEmpty() || publisher.length() > 160 ||
                newPem.trim().isEmpty() || signatureText.trim().isEmpty()) {
            throw new IllegalArgumentException("Identitas atau materi rotasi kunci tidak lengkap.");
        }
        String actualOldFingerprint = fingerprint(oldPublicKeyPem);
        if (!actualOldFingerprint.equalsIgnoreCase(oldFingerprint)) {
            throw new IllegalArgumentException("Sidik jari kunci lama tidak cocok dengan trust store.");
        }
        decodePublicKey(newPem);
        if (!fingerprint(newPem).equalsIgnoreCase(newFingerprint)) {
            throw new IllegalArgumentException("Sidik jari kunci baru tidak cocok.");
        }
        byte[] signature = Base64.decode(signatureText);
        if (signature.length != 64) throw new IllegalArgumentException("Panjang tanda tangan rotasi Ed25519 tidak valid.");
        Ed25519Signer verifier = new Ed25519Signer();
        verifier.init(false, new Ed25519PublicKeyParameters(decodePublicKey(oldPublicKeyPem), 0));
        byte[] payload = rotationPayload(publisher, oldFingerprint, newPem, newFingerprint);
        verifier.update(payload, 0, payload.length);
        if (!verifier.verifySignature(signature)) {
            throw new IllegalArgumentException("Rotasi tidak disahkan oleh kunci penerbit lama.");
        }
        JSONObject result = new JSONObject();
        result.put("idPenerbit", publisher);
        result.put("sidikJariKunciLama", actualOldFingerprint);
        result.put("kunciPublikBaruPEM", newPem);
        result.put("sidikJariKunciBaru", newFingerprint.toLowerCase(Locale.ROOT));
        result.put("valid", true);
        return result;
    }

    static JSONObject verify(byte[] signatureJson, byte[] manifestBytes) throws Exception {
        if (signatureJson == null || signatureJson.length == 0 || signatureJson.length > 32 * 1024) {
            throw new IllegalArgumentException("Metadata tanda tangan NAS kosong atau terlalu besar.");
        }
        JSONObject metadata = new JSONObject(new String(signatureJson, StandardCharsets.UTF_8));
        if (!"NUSANTARA-NAS-SIGNATURE".equals(metadata.optString("format")) ||
                metadata.optInt("versi", -1) != 1 ||
                !"Ed25519".equals(metadata.optString("algoritma"))) {
            throw new IllegalArgumentException("Format tanda tangan NAS tidak didukung.");
        }
        String publisher = metadata.optString("idPenerbit");
        String pem = metadata.optString("kunciPublikPEM");
        String fingerprint = metadata.optString("sidikJariKunci");
        String signatureText = metadata.optString("tandaTangan");
        if (publisher.trim().isEmpty() || publisher.length() > 160 ||
                pem.trim().isEmpty() || signatureText.trim().isEmpty()) {
            throw new IllegalArgumentException("Identitas penerbit atau materi tanda tangan tidak lengkap.");
        }
        if (!fingerprint.equals(fingerprint(pem))) {
            throw new IllegalArgumentException("Sidik jari kunci penerbit tidak cocok.");
        }
        byte[] signature = Base64.decode(signatureText);
        if (signature.length != 64) throw new IllegalArgumentException("Panjang tanda tangan Ed25519 tidak valid.");
        Ed25519Signer verifier = new Ed25519Signer();
        verifier.init(false, new Ed25519PublicKeyParameters(decodePublicKey(pem), 0));
        verifier.update(manifestBytes, 0, manifestBytes.length);
        if (!verifier.verifySignature(signature)) {
            throw new IllegalArgumentException("Tanda tangan Ed25519 paket NAS tidak valid.");
        }
        JSONObject result = new JSONObject();
        result.put("idPenerbit", publisher);
        result.put("sidikJariKunci", fingerprint);
        result.put("kunciPublikPEM", pem);
        result.put("valid", true);
        return result;
    }
}
