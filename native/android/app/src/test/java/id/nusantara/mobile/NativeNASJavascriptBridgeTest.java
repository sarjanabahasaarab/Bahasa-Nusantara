package id.nusantara.mobile;

import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;
import android.webkit.JavascriptInterface;

public final class NativeNASJavascriptBridgeTest {
    @Test public void exposesOnlyReadOnlyDeviceSecurityStatusToWebView() throws Exception {
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("bacaStatusKeamananPerangkat")
            .getAnnotation(JavascriptInterface.class) != null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("pasangPaket", String.class, String.class, boolean.class)
            .getAnnotation(JavascriptInterface.class) == null);
    }

    @Test public void exposesUnifiedSecuritySummaryAsReadOnlyEndpoint() throws Exception {
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("bacaRingkasanPusatKeamanan")
            .getAnnotation(JavascriptInterface.class) != null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("trustPublisher", String.class, String.class)
            .getAnnotation(JavascriptInterface.class) == null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("pasangPaket", String.class, String.class, boolean.class)
            .getAnnotation(JavascriptInterface.class) == null);
    }

    @Test public void acceptsSafeRelativePackagePaths() {
        assertTrue(NativeNASJavascriptBridge.isSafeRelativePath("utama.nusantara"));
        assertTrue(NativeNASJavascriptBridge.isSafeRelativePath("aset/gambar/logo.png"));
    }

    @Test public void rejectsTraversalAndAbsolutePackagePaths() {
        assertFalse(NativeNASJavascriptBridge.isSafeRelativePath("../rahasia.txt"));
        assertFalse(NativeNASJavascriptBridge.isSafeRelativePath("aset/../../rahasia.txt"));
        assertFalse(NativeNASJavascriptBridge.isSafeRelativePath("/data/rahasia.txt"));
        assertFalse(NativeNASJavascriptBridge.isSafeRelativePath("C:\\data\\rahasia.txt"));
        assertFalse(NativeNASJavascriptBridge.isSafeRelativePath("aset//kosong.txt"));
    }

    @Test public void acceptsSemanticVersions() {
        assertTrue(NativeNASJavascriptBridge.isValidVersion("1.0.0"));
        assertTrue(NativeNASJavascriptBridge.isValidVersion("2.4.1-beta.2"));
        assertTrue(NativeNASJavascriptBridge.isValidVersion("1.2.3+build.7"));
    }

    @Test public void rejectsMalformedSemanticVersions() {
        assertFalse(NativeNASJavascriptBridge.isValidVersion("01.0.0"));
        assertFalse(NativeNASJavascriptBridge.isValidVersion("1.0"));
        assertFalse(NativeNASJavascriptBridge.isValidVersion("../1.0.0"));
        assertFalse(NativeNASJavascriptBridge.isValidVersion(null));
    }
    @Test public void comparesSemanticVersionsForInstallAndUpdate() {
        assertTrue(NativeNASJavascriptBridge.compareVersions("1.0.1", "1.0.0") > 0);
        assertTrue(NativeNASJavascriptBridge.compareVersions("2.0.0", "1.99.99") > 0);
        assertTrue(NativeNASJavascriptBridge.compareVersions("1.0.0", "1.0.0-rc.1") > 0);
        assertTrue(NativeNASJavascriptBridge.compareVersions("1.0.0-beta.2", "1.0.0-beta.1") > 0);
        assertTrue(NativeNASJavascriptBridge.compareVersions("1.0.0", "1.0.0") == 0);
        assertTrue(NativeNASJavascriptBridge.compareVersions("1.0.0-alpha", "1.0.0") < 0);
    }

    @Test public void installOperationIsNotExposedToWebViewJavascript() throws Exception {
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("pasangPaket", String.class, String.class, boolean.class)
            .getAnnotation(JavascriptInterface.class) == null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("pulihkanTransaksi")
            .getAnnotation(JavascriptInterface.class) == null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("trustPublisher", String.class, String.class)
            .getAnnotation(JavascriptInterface.class) == null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("daftarPenerbitTepercaya")
            .getAnnotation(JavascriptInterface.class) == null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("cabutPenerbitTepercaya", String.class, String.class)
            .getAnnotation(JavascriptInterface.class) == null);
        assertTrue(NativeNASJavascriptBridge.class
            .getMethod("rotasiPenerbitTepercaya", String.class)
            .getAnnotation(JavascriptInterface.class) == null);
    }

    @Test public void acceptsOnlyGeneratedTransactionDirectoryNames() {
        assertTrue(NativeNASJavascriptBridge.isValidTransactionChildName("com.nusantara.editor"));
        assertTrue(NativeNASJavascriptBridge.isValidTransactionChildName(".staging-123e4567-e89b-12d3-a456-426614174000"));
        assertTrue(NativeNASJavascriptBridge.isValidTransactionChildName(".previous-123e4567-e89b-12d3-a456-426614174000"));
        assertFalse(NativeNASJavascriptBridge.isValidTransactionChildName("../outside"));
        assertFalse(NativeNASJavascriptBridge.isValidTransactionChildName("/data/local"));
        assertFalse(NativeNASJavascriptBridge.isValidTransactionChildName(".package-123e4567-e89b-12d3-a456-426614174000.nas"));
        assertFalse(NativeNASJavascriptBridge.isValidTransactionChildName(null));
    }

    @Test public void restoresPreviousOnlyWhenActiveInstallIsNotValid() {
        assertTrue(NativeNASJavascriptBridge.shouldRestorePrevious(true, false, true));
        assertFalse(NativeNASJavascriptBridge.shouldRestorePrevious(true, true, true));
        assertFalse(NativeNASJavascriptBridge.shouldRestorePrevious(true, false, false));
        assertFalse(NativeNASJavascriptBridge.shouldRestorePrevious(false, false, true));
    }

}
