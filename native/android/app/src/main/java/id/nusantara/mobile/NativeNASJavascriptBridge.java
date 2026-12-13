package id.nusantara.mobile;

import android.content.Context;
import android.system.ErrnoException;
import android.system.Os;
import android.system.OsConstants;
import android.webkit.JavascriptInterface;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.UUID;
import java.math.BigInteger;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

/**
 * NAS host service for the trusted, bundled Android WebView.
 * Paths are rooted in app-private storage; JavaScript supplies only package
 * identity, never arbitrary filesystem paths. Installation requires explicit
 * user confirmation and never executes the installed application.
 */
public final class NativeNASJavascriptBridge {
    private static final long MAX_PACKAGE_BYTES = 257L * 1024L * 1024L;
    private static final long MAX_UNPACKED_BYTES = 256L * 1024L * 1024L;
    private static final int MAX_ENTRIES = 5001;
    private final Context applicationContext;
    private final File root;
    private final File catalog;
    private final File apps;
    private final File history;
    private final File transactions;
    private final File trustedPublishersFile;

    public NativeNASJavascriptBridge(Context context) {
        if (context == null) throw new IllegalArgumentException("Konteks Android wajib tersedia.");
        Context appContext = context.getApplicationContext();
        applicationContext = appContext == null ? context : appContext;
        root = new File(applicationContext.getFilesDir(), "nusantara-nas");
        catalog = new File(root, "catalog");
        apps = new File(root, "apps");
        history = new File(root, ".nusantara-nas-history");
        transactions = new File(root, ".nas-transactions");
        trustedPublishersFile = new File(root, "trusted-publishers.json");
        ensurePrivateDirectory(root);
        ensurePrivateDirectory(catalog);
        ensurePrivateDirectory(apps);
        ensurePrivateDirectory(history);
        ensurePrivateDirectory(transactions);
        pulihkanTransaksiTertunda();
    }

    private static boolean isSymbolicLink(File file) {
        try {
            // canonicalPath != absolutePath is not a symlink test on Android:
            // /data/user/0 and /data/data may be aliases for the same app-private
            // directory. Inspect the final path component with lstat instead,
            // so legitimate platform aliases remain valid while actual symlinks
            // are still rejected.
            return OsConstants.S_ISLNK(Os.lstat(file.getAbsolutePath()).st_mode);
        } catch (ErrnoException | SecurityException ignored) {
            // Fail closed when the filesystem entry cannot be inspected.
            return true;
        }
    }

    private static void ensurePrivateDirectory(File directory) {
        try {
            if (!directory.exists() && !directory.mkdirs()) {
                throw new IllegalStateException("Tidak dapat membuat direktori NAS privat.");
            }
            if (!directory.isDirectory() || isSymbolicLink(directory) || !directory.getCanonicalPath().startsWith(
                    directory.getParentFile().getCanonicalPath() + File.separator)) {
                throw new IllegalStateException("Direktori NAS privat tidak aman.");
            }
        } catch (Exception error) {
            if (error instanceof IllegalStateException) throw (IllegalStateException) error;
            throw new IllegalStateException("Tidak dapat memverifikasi direktori NAS privat.", error);
        }
    }

    static boolean isSafeRelativePath(String path) {
        if (path == null || path.isEmpty() || path.startsWith("/") ||
                path.indexOf('\\') >= 0 || path.matches("^[A-Za-z]:.*")) return false;
        String[] parts = path.split("/", -1);
        for (String part : parts) {
            if (part.isEmpty() || ".".equals(part) || "..".equals(part)) return false;
        }
        return true;
    }

    static boolean isValidVersion(String version) {
        return version != null && version.matches("(0|[1-9]\\d*)\\.(0|[1-9]\\d*)\\.(0|[1-9]\\d*)(?:-[0-9A-Za-z.-]+)?(?:\\+[0-9A-Za-z.-]+)?");
    }

    private static String sha256(byte[] bytes) throws Exception {
        byte[] digest = MessageDigest.getInstance("SHA-256").digest(bytes);
        StringBuilder value = new StringBuilder(64);
        for (byte item : digest) value.append(String.format(Locale.ROOT, "%02x", item & 255));
        return value.toString();
    }

    private static Map<String, byte[]> readArchive(File file) throws Exception {
        if (!file.isFile() || file.length() < 4 || file.length() > MAX_PACKAGE_BYTES) {
            throw new IllegalArgumentException("Ukuran atau jenis arsip NAS tidak valid.");
        }
        Map<String, byte[]> entries = new HashMap<>();
        long total = 0;
        try (ZipInputStream zip = new ZipInputStream(new FileInputStream(file))) {
            ZipEntry entry;
            while ((entry = zip.getNextEntry()) != null) {
                String name = entry.getName();
                String checkedName = entry.isDirectory() && name.endsWith("/")
                    ? name.substring(0, name.length() - 1) : name;
                if (!isSafeRelativePath(checkedName)) {
                    throw new IllegalArgumentException("Jalur ZIP tidak aman: " + name);
                }
                if (entry.isDirectory()) {
                    zip.closeEntry();
                    continue;
                }
                if (entries.containsKey(name)) {
                    throw new IllegalArgumentException("Jalur ZIP duplikat: " + name);
                }
                if (entries.size() >= MAX_ENTRIES) throw new IllegalArgumentException("Jumlah entri ZIP melebihi batas.");
                ByteArrayOutputStream out = new ByteArrayOutputStream();
                byte[] buffer = new byte[8192];
                int count;
                while ((count = zip.read(buffer)) != -1) {
                    total += count;
                    if (total > MAX_UNPACKED_BYTES) throw new IllegalArgumentException("Ukuran hasil ekstraksi melebihi 256 MiB.");
                    out.write(buffer, 0, count);
                }
                entries.put(name, out.toByteArray());
                zip.closeEntry();
            }
        }
        return entries;
    }

    private JSONObject validatePackage(File file) throws Exception {
        Map<String, byte[]> entries = readArchive(file);
        byte[] manifestBytes = entries.get("manifest.nas.json");
        if (manifestBytes == null) throw new IllegalArgumentException("Manifest NAS tidak ditemukan.");
        JSONObject manifest = new JSONObject(new String(manifestBytes, java.nio.charset.StandardCharsets.UTF_8));
        if (!"NUSANTARA-APP".equals(manifest.optString("format")) ||
                manifest.optInt("versiFormat", -1) != 1) {
            throw new IllegalArgumentException("Format manifest NAS tidak didukung.");
        }
        String id = manifest.optString("id");
        String name = manifest.optString("nama");
        String version = manifest.optString("versi");
        String target = manifest.optString("target");
        if (!id.matches("[a-zA-Z0-9][a-zA-Z0-9._-]{0,119}") ||
                name.trim().isEmpty() || name.length() > 120 ||
                !version.matches("(0|[1-9]\\d*)\\.(0|[1-9]\\d*)\\.(0|[1-9]\\d*)(?:-[0-9A-Za-z.-]+)?(?:\\+[0-9A-Za-z.-]+)?") ||
                !java.util.Arrays.asList("pc-x86_64", "pc-arm64", "mobile-arm64", "lintas-platform", "sumber-nusantara").contains(target)) {
            throw new IllegalArgumentException("Identitas, versi, atau target manifest NAS tidak valid.");
        }
        JSONArray files = manifest.optJSONArray("berkas");
        JSONArray permissions = manifest.optJSONArray("izin");
        if (files == null || files.length() == 0 || permissions == null) {
            throw new IllegalArgumentException("Daftar berkas atau izin manifest tidak valid.");
        }
        Set<String> expected = new HashSet<>();
        expected.add("manifest.nas.json");
        for (int i = 0; i < files.length(); i++) {
            JSONObject item = files.optJSONObject(i);
            if (item == null) throw new IllegalArgumentException("Entri berkas manifest tidak valid.");
            String path = item.optString("jalur");
            long size = item.optLong("ukuran", -1);
            String hash = item.optString("sha256");
            if (!isSafeRelativePath(path) || "manifest.nas.json".equals(path) || "signature.nas.json".equals(path) || !expected.add(path) || size < 0 ||
                    !hash.matches("[a-fA-F0-9]{64}")) {
                throw new IllegalArgumentException("Jalur, ukuran, atau hash manifest tidak valid.");
            }
            byte[] content = entries.get(path);
            if (content == null || content.length != size || !sha256(content).equalsIgnoreCase(hash)) {
                throw new IllegalArgumentException("Integritas berkas gagal: " + path);
            }
        }
        for (String path : expected) {
            if ("manifest.nas.json".equals(path) || "signature.nas.json".equals(path)) continue;
            String[] parts = path.split("/");
            for (int i = 1; i < parts.length; i++) {
                String parent = joinPathPrefix(parts, i);
                if (expected.contains(parent)) throw new IllegalArgumentException("Konflik jalur berkas dan direktori dalam manifest: " + parent);
            }
        }
        String entry = manifest.optString("titikMasuk");
        if ("manifest.nas.json".equals(entry) || !expected.contains(entry)) throw new IllegalArgumentException("Titik masuk tidak tercantum dalam manifest.");
        boolean hasSignature = entries.containsKey("signature.nas.json");
        if (hasSignature) expected.add("signature.nas.json");
        if (entries.size() != expected.size() || !expected.containsAll(entries.keySet())) {
            throw new IllegalArgumentException("Isi arsip tidak cocok dengan manifest.");
        }
        manifest.put("_signaturePresent", hasSignature);
        manifest.put("_signatureValid", false);
        manifest.put("_signatureTrusted", false);
        if (hasSignature) {
            JSONObject signature = NativeNASPublisherSignature.verify(entries.get("signature.nas.json"), entries.get("manifest.nas.json"));
            boolean trusted = isTrustedPublisher(signature.optString("idPenerbit"),
                signature.optString("sidikJariKunci"), signature.optString("kunciPublikPEM"));
            manifest.put("_signatureValid", true);
            manifest.put("_signatureTrusted", trusted);
            manifest.put("_publisher", signature.optString("idPenerbit"));
            manifest.put("_fingerprint", signature.optString("sidikJariKunci"));
        }
        return manifest;
    }


    private JSONArray readTrustedPublishers() throws Exception {
        if (!trustedPublishersFile.exists()) return new JSONArray();
        if (!trustedPublishersFile.isFile() || isSymbolicLink(trustedPublishersFile) || trustedPublishersFile.length() > 256 * 1024) {
            throw new IllegalStateException("Daftar penerbit tepercaya tidak aman atau terlalu besar.");
        }
        byte[] bytes;
        try (InputStream input = new FileInputStream(trustedPublishersFile)) { bytes = readBounded(input, 256 * 1024); }
        JSONObject store = new JSONObject(new String(bytes, java.nio.charset.StandardCharsets.UTF_8));
        if (!"NUSANTARA-NAS-TRUST".equals(store.optString("format")) || store.optInt("versi", -1) != 1 ||
                store.optJSONArray("penerbit") == null) {
            throw new IllegalStateException("Format daftar penerbit tepercaya tidak valid.");
        }
        return store.getJSONArray("penerbit");
    }

    private boolean isTrustedPublisher(String publisher, String fingerprint, String pem) throws Exception {
        JSONArray trusted = readTrustedPublishers();
        for (int i = 0; i < trusted.length(); i++) {
            JSONObject item = trusted.optJSONObject(i);
            if (item != null && publisher.equals(item.optString("idPenerbit")) &&
                    fingerprint.equals(item.optString("sidikJariKunci")) &&
                    pem.equals(item.optString("kunciPublikPEM"))) return true;
        }
        return false;
    }

    public synchronized String trustPublisher(String publisher, String pem) {
        try {
            if (publisher == null || publisher.trim().isEmpty() || publisher.length() > 160) {
                throw new IllegalArgumentException("ID penerbit harus berisi 1–160 karakter.");
            }
            NativeNASPublisherSignature.decodePublicKey(pem);
            String fingerprint = NativeNASPublisherSignature.fingerprint(pem);
            JSONArray current = readTrustedPublishers();
            for (int i = 0; i < current.length(); i++) {
                JSONObject existing = current.getJSONObject(i);
                if (publisher.equals(existing.optString("idPenerbit"))) {
                    if (!fingerprint.equals(existing.optString("sidikJariKunci"))) {
                        throw new IllegalArgumentException("ID penerbit sudah terikat ke kunci lain. Rotasi kunci memerlukan proses khusus.");
                    }
                    JSONObject same = new JSONObject();
                    same.put("sukses", true);
                    same.put("sidikJariKunci", fingerprint);
                    same.put("pesan", "Penerbit ini sudah ada dalam daftar tepercaya.");
                    return same.toString();
                }
            }
            JSONObject entry = new JSONObject();
            entry.put("idPenerbit", publisher);
            entry.put("sidikJariKunci", fingerprint);
            entry.put("kunciPublikPEM", pem);
            entry.put("ditambahkanPada", System.currentTimeMillis());
            current.put(entry);
            JSONObject store = new JSONObject();
            store.put("format", "NUSANTARA-NAS-TRUST");
            store.put("versi", 1);
            store.put("penerbit", current);
            File temporary = new File(root, "trusted-publishers.json.tmp");
            File backup = new File(root, "trusted-publishers.json.bak");
            if (isSymbolicLink(temporary) || isSymbolicLink(backup) || isSymbolicLink(trustedPublishersFile)) throw new IllegalStateException("Jalur daftar penerbit tepercaya tidak aman.");
            try (FileOutputStream output = new FileOutputStream(temporary)) {
                output.write(store.toString(2).getBytes(java.nio.charset.StandardCharsets.UTF_8));
                output.getFD().sync();
            }
            boolean hadOld = trustedPublishersFile.exists();
            if (hadOld && !trustedPublishersFile.renameTo(backup)) throw new IllegalStateException("Tidak dapat mencadangkan daftar penerbit tepercaya.");
            if (!temporary.renameTo(trustedPublishersFile)) {
                if (hadOld && backup.exists()) backup.renameTo(trustedPublishersFile);
                throw new IllegalStateException("Tidak dapat mengaktifkan daftar penerbit tepercaya.");
            }
            if (backup.exists()) backup.delete();
            JSONObject result = new JSONObject();
            result.put("sukses", true);
            result.put("idPenerbit", publisher);
            result.put("sidikJariKunci", fingerprint);
            result.put("pesan", "Kunci penerbit ditambahkan ke daftar tepercaya pada perangkat ini.");
            return result.toString();
        } catch (Exception error) {
            return errorResult(error.getMessage()).toString();
        }
    }

    public synchronized String cabutPenerbitTepercaya(String publisher, String fingerprint) {
        try {
            if (publisher == null || publisher.trim().isEmpty() || publisher.length() > 160 ||
                    fingerprint == null || !fingerprint.matches("[a-fA-F0-9]{64}")) {
                throw new IllegalArgumentException("ID penerbit dan sidik jari SHA-256 wajib valid.");
            }
            JSONArray current = readTrustedPublishers();
            JSONArray remaining = new JSONArray();
            boolean removed = false;
            for (int i = 0; i < current.length(); i++) {
                JSONObject item = current.getJSONObject(i);
                boolean match = publisher.equals(item.optString("idPenerbit")) &&
                    fingerprint.equalsIgnoreCase(item.optString("sidikJariKunci"));
                if (match) removed = true;
                else remaining.put(item);
            }
            if (!removed) throw new IllegalArgumentException("Penerbit dan sidik jari tersebut tidak ditemukan; daftar tidak diubah.");
            JSONObject store = new JSONObject();
            store.put("format", "NUSANTARA-NAS-TRUST");
            store.put("versi", 1);
            store.put("penerbit", remaining);
            File temporary = new File(root, "trusted-publishers.json.tmp");
            File backup = new File(root, "trusted-publishers.json.bak");
            if (isSymbolicLink(temporary) || isSymbolicLink(backup) || isSymbolicLink(trustedPublishersFile)) {
                throw new IllegalStateException("Jalur daftar penerbit tepercaya tidak aman.");
            }
            if (temporary.exists() || backup.exists()) {
                throw new IllegalStateException("Ada berkas pemulihan trust store yang tertinggal; periksa perangkat sebelum mengubah daftar.");
            }
            try (FileOutputStream output = new FileOutputStream(temporary)) {
                output.write(store.toString(2).getBytes(java.nio.charset.StandardCharsets.UTF_8));
                output.getFD().sync();
            }
            if (!trustedPublishersFile.renameTo(backup)) {
                temporary.delete();
                throw new IllegalStateException("Tidak dapat mencadangkan daftar penerbit tepercaya.");
            }
            if (!temporary.renameTo(trustedPublishersFile)) {
                if (!backup.renameTo(trustedPublishersFile)) {
                    throw new IllegalStateException("Aktivasi trust store gagal dan cadangan perlu dipulihkan secara manual.");
                }
                throw new IllegalStateException("Tidak dapat mengaktifkan daftar penerbit tepercaya.");
            }
            if (backup.exists() && !backup.delete()) {
                throw new IllegalStateException("Penerbit sudah dicabut, tetapi berkas cadangan belum dapat dihapus.");
            }
            JSONObject result = new JSONObject();
            result.put("sukses", true);
            result.put("idPenerbit", publisher);
            result.put("sidikJariKunci", fingerprint.toLowerCase(java.util.Locale.ROOT));
            result.put("pesan", "Penerbit berhasil dicabut pada perangkat ini. Paketnya tidak lagi dipercaya untuk pemasangan baru.");
            return result.toString();
        } catch (Exception error) {
            return errorResult(error.getMessage()).toString();
        }
    }

    public synchronized String rotasiPenerbitTepercaya(String rotationStatementJson) {
        try {
            if (rotationStatementJson == null || rotationStatementJson.trim().isEmpty() ||
                    rotationStatementJson.length() > 32 * 1024) {
                throw new IllegalArgumentException("Pernyataan rotasi wajib diisi dan maksimal 32 KiB.");
            }
            JSONObject statement = new JSONObject(rotationStatementJson);
            String publisher = statement.optString("idPenerbit");
            String oldFingerprint = statement.optString("sidikJariKunciLama");
            JSONArray current = readTrustedPublishers();
            int oldIndex = -1;
            JSONObject oldEntry = null;
            for (int i = 0; i < current.length(); i++) {
                JSONObject item = current.getJSONObject(i);
                if (publisher.equals(item.optString("idPenerbit")) &&
                        oldFingerprint.equalsIgnoreCase(item.optString("sidikJariKunci"))) {
                    if (oldIndex >= 0) throw new IllegalStateException("Trust store memiliki entri penerbit ganda; rotasi dibatalkan.");
                    oldIndex = i;
                    oldEntry = item;
                }
            }
            if (oldEntry == null) throw new IllegalArgumentException("Kunci lama tidak ditemukan dalam daftar penerbit tepercaya.");
            JSONObject verified = NativeNASPublisherSignature.verifyRotation(
                rotationStatementJson.getBytes(java.nio.charset.StandardCharsets.UTF_8),
                oldEntry.optString("kunciPublikPEM"));
            String newPem = verified.optString("kunciPublikBaruPEM");
            String newFingerprint = verified.optString("sidikJariKunciBaru");
            if (newFingerprint.equalsIgnoreCase(oldFingerprint)) {
                throw new IllegalArgumentException("Kunci baru sama dengan kunci lama; rotasi tidak diperlukan.");
            }
            for (int i = 0; i < current.length(); i++) {
                if (i == oldIndex) continue;
                JSONObject item = current.getJSONObject(i);
                if (publisher.equals(item.optString("idPenerbit"))) {
                    throw new IllegalStateException("Ada kunci lain untuk ID penerbit ini; selesaikan konflik trust store secara manual.");
                }
                if (newFingerprint.equalsIgnoreCase(item.optString("sidikJariKunci"))) {
                    throw new IllegalStateException("Kunci baru sudah terdaftar pada entri penerbit lain.");
                }
            }
            JSONArray updated = new JSONArray();
            for (int i = 0; i < current.length(); i++) {
                if (i != oldIndex) updated.put(current.getJSONObject(i));
                else {
                    JSONObject replacement = new JSONObject();
                    replacement.put("idPenerbit", publisher);
                    replacement.put("sidikJariKunci", newFingerprint);
                    replacement.put("kunciPublikPEM", newPem);
                    replacement.put("ditambahkanPada", System.currentTimeMillis());
                    replacement.put("rotasiDari", oldFingerprint);
                    replacement.put("rotasiDisahkanOlehKunciLama", true);
                    updated.put(replacement);
                }
            }
            JSONObject store = new JSONObject();
            store.put("format", "NUSANTARA-NAS-TRUST");
            store.put("versi", 1);
            store.put("penerbit", updated);
            File temporary = new File(root, "trusted-publishers.json.tmp");
            File backup = new File(root, "trusted-publishers.json.bak");
            if (isSymbolicLink(temporary) || isSymbolicLink(backup) || isSymbolicLink(trustedPublishersFile)) {
                throw new IllegalStateException("Jalur daftar penerbit tepercaya tidak aman.");
            }
            if (temporary.exists() || backup.exists()) {
                throw new IllegalStateException("Ada berkas pemulihan trust store yang tertinggal; periksa perangkat sebelum rotasi.");
            }
            try (FileOutputStream output = new FileOutputStream(temporary)) {
                output.write(store.toString(2).getBytes(java.nio.charset.StandardCharsets.UTF_8));
                output.getFD().sync();
            }
            if (!trustedPublishersFile.renameTo(backup)) {
                temporary.delete();
                throw new IllegalStateException("Tidak dapat mencadangkan daftar penerbit tepercaya.");
            }
            if (!temporary.renameTo(trustedPublishersFile)) {
                if (!backup.renameTo(trustedPublishersFile)) {
                    throw new IllegalStateException("Aktivasi hasil rotasi gagal dan cadangan perlu dipulihkan secara manual.");
                }
                throw new IllegalStateException("Tidak dapat mengaktifkan kunci penerbit baru.");
            }
            if (backup.exists() && !backup.delete()) {
                throw new IllegalStateException("Kunci baru aktif, tetapi berkas cadangan belum dapat dihapus.");
            }
            JSONObject result = new JSONObject();
            result.put("sukses", true);
            result.put("idPenerbit", publisher);
            result.put("sidikJariKunciLama", oldFingerprint);
            result.put("sidikJariKunciBaru", newFingerprint);
            result.put("pesan", "Rotasi berhasil. Kunci baru disahkan oleh kunci lama dan kini dipercaya pada perangkat ini.");
            return result.toString();
        } catch (Exception error) {
            return errorResult(error.getMessage()).toString();
        }
    }

    public synchronized String daftarPenerbitTepercaya() {
        JSONObject result = new JSONObject();
        JSONArray publishers = new JSONArray();
        try {
            JSONArray stored = readTrustedPublishers();
            for (int i = 0; i < stored.length(); i++) {
                JSONObject item = stored.getJSONObject(i);
                JSONObject display = new JSONObject();
                display.put("idPenerbit", item.optString("idPenerbit"));
                display.put("sidikJariKunci", item.optString("sidikJariKunci"));
                publishers.put(display);
            }
            result.put("sukses", true);
            result.put("penerbit", publishers);
        } catch (Exception error) {
            return errorResult(error.getMessage()).toString();
        }
        return result.toString();
    }

    private static JSONArray stringArray(JSONArray source) {
        return source == null ? new JSONArray() : source;
    }

    private JSONObject errorResult(String message) {
        JSONObject result = new JSONObject();
        try {
            result.put("sukses", false);
            result.put("pesan", message);
        } catch (Exception ignored) { }
        return result;
    }

    /**
     * Read-only status endpoint for the NAS Security Center. This endpoint
     * never authorizes installation, publisher trust, or root-key rotation.
     */
    @JavascriptInterface
    public String bacaStatusKeamananPerangkat() {
        try {
            AndroidSecurityCapabilityService.Report report =
                AndroidSecurityCapabilityService.inspect(
                    applicationContext, new UnavailableRootGenerationCounter());
            return AndroidSecurityCapabilityService.toJson(report).toString();
        } catch (Exception error) {
            return errorResult("Status keamanan perangkat tidak dapat diverifikasi.").toString();
        }
    }


    /**
     * Read-only aggregate for the unified NAS Security Center.
     * Exposes counts and device capability status only; never package paths,
     * publisher public keys, trust mutations, or installation authorization.
     */
    @JavascriptInterface
    public String bacaRingkasanPusatKeamanan() {
        try {
            JSONObject catalogStatus = new JSONObject(bacaKatalog());
            JSONObject installedStatus = new JSONObject(bacaAplikasiTerpasang());
            JSONObject healthStatus = new JSONObject(periksaKesehatan());
            JSONObject trustedStatus = new JSONObject()
                .put("sukses", true)
                .put("penerbit", readTrustedPublishers());
            JSONObject summary = NativeNASSecuritySummary.summarize(
                catalogStatus, installedStatus, healthStatus, trustedStatus);
            if (!summary.optBoolean("sukses")) return summary.toString();

            JSONObject device = new JSONObject(bacaStatusKeamananPerangkat());
            if (!device.optBoolean("sukses")) {
                summary.put("sukses", false);
                summary.put("pesan", "Inventaris paket berhasil dibaca, tetapi status keamanan perangkat tidak dapat diverifikasi.");
                return summary.toString();
            }
            summary.put("perangkat", device);
            summary.put("mode", "READ_ONLY_INVENTORY");
            summary.put("pesan", "Ringkasan keamanan NAS berhasil dibaca. Tidak ada keputusan instalasi atau kepercayaan yang diubah.");
            return summary.toString();
        } catch (Exception error) {
            return errorResult("Ringkasan Pusat Keamanan tidak dapat diverifikasi.").toString();
        }
    }

    @JavascriptInterface
    public String platform() {
        String[] abis = android.os.Build.SUPPORTED_ABIS;
        if (abis != null && abis.length > 0) {
            if ("arm64-v8a".equals(abis[0])) return "mobile-arm64";
            if ("x86_64".equals(abis[0])) return "mobile-x86_64";
        }
        return "pengembangan";
    }

    @JavascriptInterface
    public String bacaKatalog() {
        JSONObject result = new JSONObject();
        JSONArray packages = new JSONArray();
        JSONArray findings = new JSONArray();
        try {
            File[] files = catalog.listFiles();
            if (files != null) {
                List<File> sorted = new ArrayList<>();
                Collections.addAll(sorted, files);
                Collections.sort(sorted, (a, b) -> a.getName().compareTo(b.getName()));
                Set<String> identities = new HashSet<>();
                for (File file : sorted) {
                    if (!file.getName().toLowerCase(Locale.ROOT).endsWith(".nas")) continue;
                    if (isSymbolicLink(file)) { findings.put(file.getName() + ": tautan simbolik tidak diizinkan."); continue; }
                    try {
                        JSONObject manifest = validatePackage(file);
                        String id = manifest.getString("id");
                        String version = manifest.getString("versi");
                        if (!identities.add(id + "@" + version)) {
                            findings.put("Paket duplikat: " + id + "@" + version);
                            continue;
                        }
                        JSONObject item = new JSONObject();
                        item.put("id", id);
                        item.put("nama", manifest.getString("nama"));
                        item.put("versi", version);
                        item.put("target", manifest.getString("target"));
                        item.put("abi", manifest.optString("abi", ""));
                        item.put("izin", stringArray(manifest.optJSONArray("izin")));
                        item.put("jalur", "[katalog privat]/" + file.getName());
                        item.put("ukuranByte", file.length());
                        // Signature presence is not equivalent to cryptographic trust.
                        item.put("ditandatangani", manifest.optBoolean("_signatureValid"));
                        item.put("penerbit", manifest.has("_publisher") ? manifest.optString("_publisher") : JSONObject.NULL);
                        item.put("sidikJariKunci", manifest.has("_fingerprint") ? manifest.optString("_fingerprint") : JSONObject.NULL);
                        item.put("tepercaya", manifest.optBoolean("_signatureTrusted"));
                        packages.put(item);
                        if (manifest.optBoolean("_signaturePresent") && !manifest.optBoolean("_signatureTrusted")) {
                            findings.put(file.getName() + ": tanda tangan Ed25519 valid, tetapi penerbit belum dipercaya pada perangkat ini.");
                        }
                    } catch (Exception invalid) {
                        findings.put(file.getName() + ": " + invalid.getMessage());
                    }
                }
            }
            result.put("sukses", true);
            result.put("direktori", "[penyimpanan privat NUSANTARA]");
            result.put("paket", packages);
            result.put("temuan", findings);
            result.put("pesan", "Katalog Android: " + packages.length() + " paket lolos validasi struktur dan SHA-256.");
        } catch (Exception error) {
            return errorResult(error.getMessage()).toString();
        }
        return result.toString();
    }

    private JSONArray scanInstalled() throws Exception {
        JSONArray applications = new JSONArray();
        File[] dirs = apps.listFiles();
        if (dirs == null) return applications;
        List<File> sorted = new ArrayList<>();
        for (File dir : dirs) if (dir.isDirectory() && !isSymbolicLink(dir)) sorted.add(dir);
        Collections.sort(sorted, (a, b) -> a.getName().compareTo(b.getName()));
        for (File dir : sorted) {
            File manifestFile = new File(dir, "manifest.nas.json");
            if (!manifestFile.isFile() || isSymbolicLink(manifestFile) || manifestFile.length() > 1024 * 1024) continue;
            byte[] bytes;
            try (InputStream in = new FileInputStream(manifestFile)) { bytes = readBounded(in, 1024 * 1024); }
            JSONObject manifest = new JSONObject(new String(bytes, java.nio.charset.StandardCharsets.UTF_8));
            if (!"NUSANTARA-APP".equals(manifest.optString("format")) || manifest.optInt("versiFormat", -1) != 1) continue;
            String id = manifest.optString("id");
            String version = manifest.optString("versi");
            if (!id.matches("[a-zA-Z0-9][a-zA-Z0-9._-]{0,119}") ||
                    !isValidVersion(version) || !java.util.Arrays.asList("pc-x86_64", "pc-arm64", "mobile-arm64", "lintas-platform", "sumber-nusantara").contains(manifest.optString("target"))) continue;
            JSONObject item = new JSONObject();
            item.put("id", id);
            item.put("nama", manifest.optString("nama"));
            item.put("versi", version);
            item.put("target", manifest.optString("target"));
            item.put("abi", manifest.optString("abi", ""));
            item.put("titikMasuk", manifest.optString("titikMasuk"));
            item.put("izin", stringArray(manifest.optJSONArray("izin")));
            item.put("direktori", "[aplikasi privat]/" + dir.getName());
            applications.put(item);
        }
        return applications;
    }

    private static byte[] readBounded(InputStream input, int max) throws Exception {
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        byte[] buffer = new byte[4096];
        int count;
        while ((count = input.read(buffer)) != -1) {
            if (output.size() + count > max) throw new IllegalArgumentException("Berkas melewati batas ukuran.");
            output.write(buffer, 0, count);
        }
        return output.toByteArray();
    }

    @JavascriptInterface
    public String bacaAplikasiTerpasang() {
        try {
            JSONObject result = new JSONObject();
            result.put("sukses", true);
            result.put("direktori", "[aplikasi privat NUSANTARA]");
            result.put("aplikasi", scanInstalled());
            result.put("temuan", new JSONArray());
            result.put("pesan", "Inventaris aplikasi Android berhasil dibaca.");
            return result.toString();
        } catch (Exception error) { return errorResult(error.getMessage()).toString(); }
    }

    private static String joinPathPrefix(String[] segments, int length) {
        StringBuilder value = new StringBuilder();
        for (int i = 0; i < length; i++) {
            if (i > 0) value.append('/');
            value.append(segments[i]);
        }
        return value.toString();
    }

    private JSONObject auditDirectory(File directory, JSONObject manifest) throws Exception {
        JSONArray declared = manifest.optJSONArray("berkas");
        JSONArray findings = new JSONArray();
        Set<String> expected = new HashSet<>();
        Set<String> expectedDirectories = new HashSet<>();
        expected.add("manifest.nas.json");
        int checked = 0;
        if (declared == null) throw new IllegalArgumentException("Daftar berkas manifest hilang.");
        for (int i = 0; i < declared.length(); i++) {
            JSONObject item = declared.optJSONObject(i);
            if (item == null) { findings.put("Entri manifest tidak valid."); continue; }
            String path = item.optString("jalur");
            if (!isSafeRelativePath(path) || !expected.add(path)) { findings.put("Jalur tidak aman atau duplikat: " + path); continue; }
            String[] segments = path.split("/");
            for (int segment = 1; segment < segments.length; segment++) {
                expectedDirectories.add(joinPathPrefix(segments, segment));
            }
            File target = new File(directory, path);
            String canonicalRoot = directory.getCanonicalPath() + File.separator;
            if (!target.getCanonicalPath().startsWith(canonicalRoot) || isSymbolicLink(target) || !target.isFile()) {
                findings.put("Berkas hilang atau jalur tidak aman: " + path); continue;
            }
            byte[] content;
            try (InputStream in = new FileInputStream(target)) { content = readBounded(in, (int)Math.min(MAX_UNPACKED_BYTES, Math.max(0, item.optLong("ukuran", -1)) + 1)); }
            if (content.length != item.optLong("ukuran", -1) ||
                    !sha256(content).equalsIgnoreCase(item.optString("sha256"))) {
                findings.put("Ukuran atau SHA-256 tidak cocok: " + path); continue;
            }
            checked++;
        }
        File signature = new File(directory, "signature.nas.json");
        if (signature.isFile()) expected.add("signature.nas.json");
        scanUnexpected(directory, directory, expected, expectedDirectories, findings);
        JSONObject result = new JSONObject();
        result.put("valid", findings.length() == 0 && checked == declared.length());
        result.put("jumlahBerkasDiperiksa", checked);
        result.put("temuan", findings);
        return result;
    }

    private static void scanUnexpected(File root, File current, Set<String> expected, Set<String> expectedDirectories, JSONArray findings) {
        File[] children = current.listFiles();
        if (children == null) return;
        for (File child : children) {
            String relative = root.toURI().relativize(child.toURI()).getPath();
            if (isSymbolicLink(child)) findings.put("Tautan simbolik tidak diizinkan: " + relative);
            else if (child.isDirectory()) {
                String directoryName = relative.endsWith("/") ? relative.substring(0, relative.length() - 1) : relative;
                if (!expectedDirectories.contains(directoryName)) findings.put("Direktori tambahan atau tidak tercantum: " + directoryName);
                scanUnexpected(root, child, expected, expectedDirectories, findings);
            }
            else if (!expected.contains(relative)) findings.put("Berkas tambahan atau tidak tercantum: " + relative);
        }
    }

    private JSONObject auditInstalledSignature(File directory, byte[] manifestBytes) throws Exception {
        JSONObject result = new JSONObject();
        File signatureFile = new File(directory, "signature.nas.json");
        if (!signatureFile.exists()) {
            result.put("statusTandaTangan", "tanpa-tanda-tangan");
            result.put("penerbitTepercaya", false);
            result.put("temuanKepercayaan", "Aplikasi terpasang tidak memiliki tanda tangan penerbit NAS.");
            return result;
        }
        if (!signatureFile.isFile() || isSymbolicLink(signatureFile) || signatureFile.length() > 32 * 1024) {
            result.put("statusTandaTangan", "tanda-tangan-tidak-valid");
            result.put("penerbitTepercaya", false);
            result.put("temuanKepercayaan", "Berkas tanda tangan aplikasi tidak aman atau melebihi batas ukuran.");
            return result;
        }
        try {
            byte[] signatureBytes;
            try (InputStream input = new FileInputStream(signatureFile)) {
                signatureBytes = readBounded(input, 32 * 1024);
            }
            JSONObject signature = NativeNASPublisherSignature.verify(signatureBytes, manifestBytes);
            String publisher = signature.optString("idPenerbit");
            String fingerprint = signature.optString("sidikJariKunci");
            result.put("penerbit", publisher);
            result.put("sidikJariKunci", fingerprint);
            boolean trusted;
            try {
                trusted = isTrustedPublisher(publisher, fingerprint, signature.optString("kunciPublikPEM"));
            } catch (Exception trustStoreError) {
                result.put("statusTandaTangan", "trust-store-tidak-tersedia");
                result.put("penerbitTepercaya", false);
                result.put("temuanKepercayaan", "Tanda tangan valid, tetapi trust store tidak dapat diperiksa: " + trustStoreError.getMessage());
                return result;
            }
            result.put("statusTandaTangan", trusted ? "valid-tepercaya" : "valid-tidak-tepercaya");
            result.put("penerbitTepercaya", trusted);
            result.put("temuanKepercayaan", trusted ? JSONObject.NULL
                : "Tanda tangan valid, tetapi penerbit/kunci tidak lagi dipercaya pada perangkat ini.");
        } catch (Exception invalid) {
            result.put("statusTandaTangan", "tanda-tangan-tidak-valid");
            result.put("penerbitTepercaya", false);
            result.put("temuanKepercayaan", "Verifikasi tanda tangan aplikasi gagal: " + invalid.getMessage());
        }
        return result;
    }

    @JavascriptInterface
    public String periksaKesehatan() {
        JSONObject result = new JSONObject();
        JSONArray rows = new JSONArray();
        JSONArray globalFindings = new JSONArray();
        try {
            JSONArray installed = scanInstalled();
            for (int i = 0; i < installed.length(); i++) {
                JSONObject app = installed.getJSONObject(i);
                String folderName = new File(app.getString("direktori")).getName();
                File directory = new File(apps, folderName);
                File manifestFile = new File(directory, "manifest.nas.json");
                byte[] manifestBytes;
                try (InputStream input = new FileInputStream(manifestFile)) { manifestBytes = readBounded(input, 1024 * 1024); }
                JSONObject manifest = new JSONObject(new String(manifestBytes, java.nio.charset.StandardCharsets.UTF_8));
                JSONObject audit = auditDirectory(directory, manifest);
                JSONObject signatureAudit = auditInstalledSignature(directory, manifestBytes);
                JSONObject row = new JSONObject();
                row.put("id", app.getString("id"));
                row.put("nama", app.getString("nama"));
                row.put("versi", app.getString("versi"));
                row.put("direktori", app.getString("direktori"));
                row.put("sehat", audit.getBoolean("valid"));
                row.put("jumlahBerkasDiperiksa", audit.getInt("jumlahBerkasDiperiksa"));
                row.put("temuan", audit.getJSONArray("temuan"));
                row.put("statusTandaTangan", signatureAudit.optString("statusTandaTangan"));
                row.put("penerbitTepercaya", signatureAudit.optBoolean("penerbitTepercaya"));
                if (signatureAudit.has("penerbit")) row.put("penerbit", signatureAudit.optString("penerbit"));
                if (signatureAudit.has("sidikJariKunci")) row.put("sidikJariKunci", signatureAudit.optString("sidikJariKunci"));
                if (!signatureAudit.isNull("temuanKepercayaan")) row.put("temuanKepercayaan", signatureAudit.optString("temuanKepercayaan"));
                row.put("versiCadangan", new JSONArray());
                row.put("tindakanDisarankan", audit.getBoolean("valid") ? "tidak-ada" : "periksa-snapshot");
                rows.put(row);
            }
            result.put("sukses", true);
            result.put("direktori", "[aplikasi privat NUSANTARA]");
            result.put("aplikasi", rows);
            result.put("temuan", globalFindings);
            result.put("pesan", "Audit kesehatan selesai untuk " + rows.length() + " aplikasi Android.");
        } catch (Exception error) { return errorResult(error.getMessage()).toString(); }
        return result.toString();
    }

    @JavascriptInterface
    public String bacaRiwayatVersi(String appId) {
        JSONObject result = new JSONObject();
        JSONArray rows = new JSONArray();
        try {
            if (appId == null || !appId.matches("[a-zA-Z0-9][a-zA-Z0-9._-]{0,119}")) {
                throw new IllegalArgumentException("ID aplikasi tidak valid.");
            }
            File folder = new File(history, appId);
            if (isSymbolicLink(folder) || (!folder.exists() ? false : !folder.isDirectory())) throw new IllegalArgumentException("Direktori riwayat NAS tidak aman.");
            File[] archives = folder.listFiles();
            if (archives != null) {
                for (File archive : archives) {
                    if (!archive.isFile() || isSymbolicLink(archive) || !archive.getName().toLowerCase(Locale.ROOT).endsWith(".nas")) continue;
                    try {
                        JSONObject manifest = validatePackage(archive);
                        if (!appId.equals(manifest.optString("id"))) continue;
                        JSONObject row = new JSONObject();
                        row.put("id", appId);
                        row.put("nama", manifest.optString("nama"));
                        row.put("versi", manifest.optString("versi"));
                        row.put("arsip", "[riwayat privat]/" + archive.getName());
                        row.put("ukuranByte", archive.length());
                        rows.put(row);
                    } catch (Exception ignored) { }
                }
            }
            JSONObject installed = new JSONObject();
            installed.put("sukses", true);
            installed.put("riwayat", rows);
            installed.put("pesan", "Ditemukan " + rows.length() + " snapshot NAS.");
            return installed.toString();
        } catch (Exception error) { return errorResult(error.getMessage()).toString(); }
    }


    private static void deleteTree(File file) {
        if (file == null || !file.exists() || isSymbolicLink(file)) return;
        File[] children = file.listFiles();
        if (children != null) for (File child : children) deleteTree(child);
        if (!file.delete() && file.exists()) throw new IllegalStateException("Tidak dapat membersihkan direktori sementara NAS.");
    }

    static int compareVersions(String left, String right) {
        if (!isValidVersion(left) || !isValidVersion(right)) throw new IllegalArgumentException("Versi NAS tidak valid.");
        String[] a = left.split("\\+", 2)[0].split("-", 2);
        String[] b = right.split("\\+", 2)[0].split("-", 2);
        String[] ac = a[0].split("\\.");
        String[] bc = b[0].split("\\.");
        for (int i = 0; i < 3; i++) {
            int compared = new BigInteger(ac[i]).compareTo(new BigInteger(bc[i]));
            if (compared != 0) return compared;
        }
        if (a.length == 1 || b.length == 1) return a.length == b.length ? 0 : (a.length == 1 ? 1 : -1);
        String[] ap = a[1].split("\\.");
        String[] bp = b[1].split("\\.");
        for (int i = 0; i < Math.max(ap.length, bp.length); i++) {
            if (i >= ap.length || i >= bp.length) return i >= ap.length ? -1 : 1;
            boolean an = ap[i].matches("\\d+"), bn = bp[i].matches("\\d+");
            int compared;
            if (an && bn) compared = new BigInteger(ap[i]).compareTo(new BigInteger(bp[i]));
            else if (an != bn) compared = an ? -1 : 1;
            else compared = ap[i].compareTo(bp[i]);
            if (compared != 0) return compared;
        }
        return 0;
    }

    private static void zipDirectory(File root, File current, ZipOutputStream zip) throws Exception {
        File[] children = current.listFiles();
        if (children == null) throw new IllegalStateException("Direktori aplikasi tidak dapat dibaca untuk snapshot.");
        List<File> sorted = new ArrayList<>();
        Collections.addAll(sorted, children);
        Collections.sort(sorted, (a, b) -> a.getName().compareTo(b.getName()));
        byte[] buffer = new byte[8192];
        for (File child : sorted) {
            if (isSymbolicLink(child)) throw new IllegalArgumentException("Snapshot menolak tautan simbolik.");
            if (child.isDirectory()) zipDirectory(root, child, zip);
            else if (child.isFile()) {
                String name = root.toURI().relativize(child.toURI()).getPath();
                if (!isSafeRelativePath(name)) throw new IllegalArgumentException("Jalur snapshot tidak aman.");
                zip.putNextEntry(new ZipEntry(name));
                try (InputStream input = new FileInputStream(child)) {
                    int count;
                    while ((count = input.read(buffer)) != -1) zip.write(buffer, 0, count);
                }
                zip.closeEntry();
            } else throw new IllegalArgumentException("Snapshot menemukan jenis entri yang tidak didukung.");
        }
    }

    private File createVerifiedSnapshot(File installed, JSONObject manifest) throws Exception {
        String id = manifest.getString("id");
        String version = manifest.getString("versi");
        File historyFolder = new File(history, id);
        ensurePrivateDirectory(historyFolder);
        File snapshot = new File(historyFolder, id + "-" + version + ".nas");
        if (snapshot.exists()) {
            JSONObject existing = validatePackage(snapshot);
            if (!id.equals(existing.optString("id")) || !version.equals(existing.optString("versi"))) {
                throw new IllegalStateException("Nama snapshot sudah dipakai oleh arsip yang tidak cocok.");
            }
            return snapshot;
        }
        File temporary = new File(historyFolder, ".snapshot-" + UUID.randomUUID() + ".tmp");
        try {
            try (ZipOutputStream zip = new ZipOutputStream(new FileOutputStream(temporary))) {
                zipDirectory(installed, installed, zip);
            }
            JSONObject checked = validatePackage(temporary);
            if (!id.equals(checked.optString("id")) || !version.equals(checked.optString("versi"))) {
                throw new IllegalStateException("Snapshot hasil pencadangan tidak cocok dengan aplikasi aktif.");
            }
            if (!temporary.renameTo(snapshot)) throw new IllegalStateException("Tidak dapat mengaktifkan snapshot versi NAS.");
            return snapshot;
        } finally {
            if (temporary.exists()) temporary.delete();
        }
    }

    private void extractValidatedPackage(Map<String, byte[]> entries, File staging) throws Exception {
        if (!staging.mkdirs()) throw new IllegalStateException("Tidak dapat membuat direktori staging NAS.");
        for (Map.Entry<String, byte[]> entry : entries.entrySet()) {
            String path = entry.getKey();
            if (!isSafeRelativePath(path)) throw new IllegalArgumentException("Jalur paket tidak aman.");
            File output = new File(staging, path);
            String canonicalRoot = staging.getCanonicalPath() + File.separator;
            if (!output.getCanonicalPath().startsWith(canonicalRoot)) throw new IllegalArgumentException("Jalur ekstraksi keluar dari staging.");
            File parent = output.getParentFile();
            if (!parent.exists() && !parent.mkdirs()) throw new IllegalStateException("Tidak dapat membuat direktori payload NAS.");
            if (!parent.isDirectory() || isSymbolicLink(parent) || output.exists()) throw new IllegalArgumentException("Konflik jalur saat ekstraksi NAS.");
            try (FileOutputStream stream = new FileOutputStream(output)) {
                stream.write(entry.getValue());
                stream.getFD().sync();
            }
        }
    }


    static boolean isValidTransactionChildName(String name) {
        return name != null && name.matches("(?:[a-zA-Z0-9][a-zA-Z0-9._-]{0,119}|\\.(?:staging|previous)-[0-9a-fA-F-]{36})");
    }

    private File safeTransactionChild(String name) throws Exception {
        if (!isValidTransactionChildName(name)) {
            throw new IllegalArgumentException("Nama jalur transaksi NAS tidak valid.");
        }
        File child = new File(apps, name);
        String parent = apps.getCanonicalPath() + File.separator;
        if (!child.getCanonicalPath().startsWith(parent) || isSymbolicLink(child)) {
            throw new IllegalArgumentException("Jalur transaksi NAS keluar dari penyimpanan privat.");
        }
        return child;
    }

    private void writeTransactionJournal(File journal, JSONObject record) throws Exception {
        File temporary = new File(transactions, journal.getName() + ".tmp");
        if (isSymbolicLink(temporary) || isSymbolicLink(journal)) throw new IllegalArgumentException("Jalur jurnal transaksi NAS tidak aman.");
        byte[] bytes = record.toString().getBytes(java.nio.charset.StandardCharsets.UTF_8);
        try (FileOutputStream output = new FileOutputStream(temporary)) {
            output.write(bytes);
            output.getFD().sync();
        }
        if (journal.exists()) throw new IllegalStateException("Jurnal transaksi NAS sudah ada.");
        if (!temporary.renameTo(journal)) throw new IllegalStateException("Tidak dapat menyimpan jurnal transaksi NAS.");
    }

    private JSONObject readInstallManifest(File directory) throws Exception {
        if (!directory.isDirectory() || isSymbolicLink(directory)) throw new IllegalArgumentException("Direktori instalasi transaksi tidak aman.");
        File file = new File(directory, "manifest.nas.json");
        if (!file.isFile() || isSymbolicLink(file) || file.length() > 1024 * 1024) {
            throw new IllegalArgumentException("Manifest transaksi tidak tersedia atau tidak aman.");
        }
        byte[] bytes;
        try (InputStream input = new FileInputStream(file)) { bytes = readBounded(input, 1024 * 1024); }
        JSONObject manifest = new JSONObject(new String(bytes, java.nio.charset.StandardCharsets.UTF_8));
        JSONObject audit = auditDirectory(directory, manifest);
        if (!audit.optBoolean("valid")) {
            throw new IllegalArgumentException("Audit instalasi transaksi gagal.");
        }
        return manifest;
    }

    static boolean shouldRestorePrevious(boolean updating, boolean destinationValid, boolean previousValid) {
        return updating && !destinationValid && previousValid;
    }

    private int pulihkanTransaksiTertunda() {
        File[] journals = transactions.listFiles((dir, name) -> name.endsWith(".json"));
        if (journals == null) return 0;
        int recovered = 0;
        for (File journal : journals) {
            try {
                if (!journal.isFile() || isSymbolicLink(journal) || journal.length() > 16 * 1024) continue;
                byte[] bytes;
                try (InputStream input = new FileInputStream(journal)) { bytes = readBounded(input, 16 * 1024); }
                JSONObject record = new JSONObject(new String(bytes, java.nio.charset.StandardCharsets.UTF_8));
                if (record.optInt("versiKontrak", -1) != 1 || !isValidVersion(record.optString("versiBaru"))) continue;
                String appId = record.getString("id");
                if (!appId.matches("[a-zA-Z0-9][a-zA-Z0-9._-]{0,119}")) continue;
                File destination = safeTransactionChild(appId);
                File staging = safeTransactionChild(record.getString("staging"));
                File previous = safeTransactionChild(record.getString("previous"));
                boolean updating = record.getBoolean("memperbarui");
                if (staging.equals(destination) || previous.equals(destination) || staging.equals(previous)) continue;

                boolean destinationValid = false;
                if (destination.exists()) {
                    try {
                        JSONObject active = readInstallManifest(destination);
                        destinationValid = appId.equals(active.optString("id"));
                    }
                    catch (Exception ignored) { destinationValid = false; }
                }
                boolean previousValid = false;
                if (previous.exists()) {
                    try {
                        JSONObject old = readInstallManifest(previous);
                        previousValid = appId.equals(old.optString("id"));
                    } catch (Exception ignored) { previousValid = false; }
                }

                if (destinationValid) {
                    if (previous.exists()) deleteTree(previous);
                    if (staging.exists()) deleteTree(staging);
                    if (!journal.delete()) continue;
                    recovered++;
                    continue;
                }

                if (shouldRestorePrevious(updating, destinationValid, previousValid)) {
                    File quarantine = safeTransactionChild(".previous-" + UUID.randomUUID());
                    if (destination.exists() && !destination.renameTo(quarantine)) continue;
                    if (!previous.renameTo(destination)) {
                        if (quarantine.exists() && !destination.exists()) quarantine.renameTo(destination);
                        continue;
                    }
                    if (quarantine.exists()) deleteTree(quarantine);
                    if (staging.exists()) deleteTree(staging);
                    if (!journal.delete()) continue;
                    recovered++;
                    continue;
                }

                if (!updating && !destination.exists()) {
                    if (staging.exists()) deleteTree(staging);
                    if (!journal.delete()) continue;
                    recovered++;
                }
                // For an invalid destination without a verified previous copy,
                // preserve every artifact and journal for manual diagnosis.
            } catch (Exception ignored) {
                // A malformed or incomplete journal is retained; never guess
                // which application tree is safe to delete.
            }
        }
        return recovered;
    }

    public synchronized String pulihkanTransaksi() {
        JSONObject result = new JSONObject();
        try {
            int recovered = pulihkanTransaksiTertunda();
            result.put("sukses", true);
            result.put("transaksiDipulihkan", recovered);
            result.put("jurnalTertunda", transactions.listFiles((dir, name) -> name.endsWith(".json")) == null
                ? 0 : transactions.listFiles((dir, name) -> name.endsWith(".json")).length);
            result.put("pesan", "Pemeriksaan jurnal transaksi NAS selesai.");
            return result.toString();
        } catch (Exception error) {
            return errorResult(error.getMessage()).toString();
        }
    }

    private JSONObject installPackage(String appId, String version, boolean allowUnsigned) throws Exception {
        if (appId == null || !appId.matches("[a-zA-Z0-9][a-zA-Z0-9._-]{0,119}") || !isValidVersion(version)) {
            throw new IllegalArgumentException("Identitas aplikasi atau versi NAS tidak valid.");
        }
        File selected = null;
        JSONObject selectedManifest = null;
        File[] candidates = catalog.listFiles();
        if (candidates != null) for (File candidate : candidates) {
            if (!candidate.getName().toLowerCase(Locale.ROOT).endsWith(".nas") || isSymbolicLink(candidate) || !candidate.isFile()) continue;
            try {
                JSONObject manifest = validatePackage(candidate);
                if (appId.equals(manifest.optString("id")) && version.equals(manifest.optString("versi"))) {
                    if (selected != null) throw new IllegalArgumentException("Ada lebih dari satu paket dengan ID dan versi yang sama.");
                    selected = candidate;
                    selectedManifest = manifest;
                }
            } catch (IllegalArgumentException duplicate) {
                if (duplicate.getMessage() != null && duplicate.getMessage().contains("lebih dari satu")) throw duplicate;
            }
        }
        if (selected == null || selectedManifest == null) throw new IllegalArgumentException("Paket tidak ditemukan atau tidak lolos validasi katalog.");
        boolean signedPackage = selectedManifest.optBoolean("_signaturePresent");
        if (signedPackage && (!selectedManifest.optBoolean("_signatureValid") || !selectedManifest.optBoolean("_signatureTrusted"))) {
            throw new IllegalArgumentException("Paket bertanda tangan ditolak: tanda tangan atau kepercayaan penerbit tidak valid.");
        }
        if (!signedPackage && !allowUnsigned) throw new IllegalArgumentException("Pemasangan paket tanpa tanda tangan memerlukan persetujuan pengguna.");
        String target = selectedManifest.optString("target");
        String hostPlatform = platform();
        if ("pc-x86_64".equals(target) || "pc-arm64".equals(target) ||
                ("mobile-arm64".equals(target) && !"mobile-arm64".equals(hostPlatform))) {
            throw new IllegalArgumentException("Target paket tidak cocok dengan arsitektur perangkat Android ini.");
        }
        String abi = selectedManifest.optString("abi", "");
        if (!abi.isEmpty()) {
            boolean match = false;
            String[] supported = android.os.Build.SUPPORTED_ABIS;
            if (supported != null) for (String item : supported) if (abi.equals(item)) match = true;
            if (!match) throw new IllegalArgumentException("ABI paket tidak didukung perangkat ini: " + abi);
        }
        JSONArray permissions = selectedManifest.optJSONArray("izin");
        Set<String> allowedPermissions = new HashSet<>();
        Collections.addAll(allowedPermissions, "berkas-baca", "berkas-tulis", "jaringan", "kamera", "mikrofon", "lokasi", "notifikasi");
        if (permissions == null) throw new IllegalArgumentException("Daftar izin paket tidak valid.");
        for (int i = 0; i < permissions.length(); i++) {
            if (!allowedPermissions.contains(permissions.optString(i))) throw new IllegalArgumentException("Paket meminta izin yang tidak dikenal.");
        }

        File destination = new File(apps, appId);
        if (isSymbolicLink(destination)) throw new IllegalArgumentException("Direktori tujuan aplikasi berupa tautan simbolik.");
        boolean updating = destination.exists();
        JSONObject previousManifest = null;
        if (updating) {
            if (!destination.isDirectory()) throw new IllegalArgumentException("Lokasi ID aplikasi sudah dipakai entri bukan direktori.");
            File oldManifestFile = new File(destination, "manifest.nas.json");
            if (!oldManifestFile.isFile() || isSymbolicLink(oldManifestFile) || oldManifestFile.length() > 1024 * 1024) {
                throw new IllegalArgumentException("Instalasi lama tidak memiliki manifest aman.");
            }
            byte[] oldBytes;
            try (InputStream input = new FileInputStream(oldManifestFile)) { oldBytes = readBounded(input, 1024 * 1024); }
            previousManifest = new JSONObject(new String(oldBytes, java.nio.charset.StandardCharsets.UTF_8));
            if (!appId.equals(previousManifest.optString("id"))) throw new IllegalArgumentException("ID instalasi lama tidak cocok dengan direktori.");
            JSONObject audit = auditDirectory(destination, previousManifest);
            if (!audit.optBoolean("valid")) throw new IllegalArgumentException("Instalasi lama tidak sehat; perbaiki atau pulihkan sebelum pembaruan.");
            int comparison = compareVersions(version, previousManifest.optString("versi"));
            if (comparison <= 0) throw new IllegalArgumentException(comparison == 0 ? "Versi tersebut sudah terpasang." : "Pemasangan versi lebih lama ditolak.");
        }

        File immutablePackage = new File(apps, ".package-" + UUID.randomUUID() + ".nas");
        Map<String, byte[]> entries;
        JSONObject checked;
        try {
            try (InputStream input = new FileInputStream(selected);
                 FileOutputStream output = new FileOutputStream(immutablePackage)) {
                byte[] buffer = new byte[8192];
                long total = 0;
                int count;
                while ((count = input.read(buffer)) != -1) {
                    total += count;
                    if (total > MAX_PACKAGE_BYTES) throw new IllegalArgumentException("Paket NAS melewati batas ukuran.");
                    output.write(buffer, 0, count);
                }
                output.getFD().sync();
            }
            checked = validatePackage(immutablePackage);
            entries = readArchive(immutablePackage);
        } finally {
            if (immutablePackage.exists()) immutablePackage.delete();
        }
        if (!appId.equals(checked.optString("id")) || !version.equals(checked.optString("versi")) ||
                (checked.optBoolean("_signaturePresent") && (!checked.optBoolean("_signatureValid") || !checked.optBoolean("_signatureTrusted")))) {
            throw new IllegalArgumentException("Paket berubah atau identitasnya tidak cocok saat pemasangan.");
        }
        File staging = new File(apps, ".staging-" + UUID.randomUUID());
        File previous = new File(apps, ".previous-" + UUID.randomUUID());
        boolean previousMoved = false;
        try {
            extractValidatedPackage(entries, staging);
            JSONObject stagedManifest = new JSONObject(new String(entries.get("manifest.nas.json"), java.nio.charset.StandardCharsets.UTF_8));
            JSONObject stagedAudit = auditDirectory(staging, stagedManifest);
            if (!stagedAudit.optBoolean("valid")) throw new IllegalArgumentException("Audit staging gagal: " + stagedAudit.optJSONArray("temuan"));
            if (updating) createVerifiedSnapshot(destination, previousManifest);
            File journal = new File(transactions, UUID.randomUUID().toString() + ".json");
            JSONObject journalRecord = new JSONObject();
            journalRecord.put("versiKontrak", 1);
            journalRecord.put("id", appId);
            journalRecord.put("staging", staging.getName());
            journalRecord.put("previous", previous.getName());
            journalRecord.put("memperbarui", updating);
            journalRecord.put("versiBaru", version);
            journalRecord.put("dibuatPada", System.currentTimeMillis());
            writeTransactionJournal(journal, journalRecord);
            if (updating) {
                if (!destination.renameTo(previous)) throw new IllegalStateException("Tidak dapat memindahkan versi lama ke lokasi pemulihan sementara.");
                previousMoved = true;
            }
            if (!staging.renameTo(destination)) {
                if (previousMoved) previous.renameTo(destination);
                previousMoved = false;
                throw new IllegalStateException("Tidak dapat mengaktifkan direktori aplikasi baru.");
            }
            if (previousMoved) {
                deleteTree(previous);
                previousMoved = false;
            }
            if (!journal.delete()) throw new IllegalStateException("Aplikasi aktif, tetapi jurnal transaksi belum dapat dibersihkan; pemeriksaan pemulihan akan dijalankan saat aplikasi dibuka kembali.");
            JSONObject result = new JSONObject();
            result.put("sukses", true);
            result.put("id", appId);
            result.put("nama", checked.optString("nama"));
            result.put("versi", version);
            result.put("diperbarui", updating);
            result.put("snapshotVersiLama", updating ? previousManifest.optString("versi") : JSONObject.NULL);
            result.put("pesan", updating ? "Aplikasi diperbarui. Snapshot versi sebelumnya tersimpan." : "Aplikasi berhasil dipasang ke penyimpanan privat Android.");
            return result;
        } catch (Exception error) {
            if (previousMoved && !destination.exists()) previous.renameTo(destination);
            throw error;
        } finally {
            deleteTree(staging);
            if (previous.exists() && destination.exists()) {
                try { readInstallManifest(destination); deleteTree(previous); } catch (Exception ignored) { }
            }
        }
    }

    // Intentionally not exposed through @JavascriptInterface: installation is invoked only by native UI after user confirmation.
    public synchronized String pasangPaket(String appId, String version, boolean izinkanTanpaTandaTangan) {
        try {
            return installPackage(appId, version, izinkanTanpaTandaTangan).toString();
        } catch (Exception error) {
            return errorResult(error.getMessage()).toString();
        }
    }

    public File getCatalogDirectory() { return catalog; }
}
