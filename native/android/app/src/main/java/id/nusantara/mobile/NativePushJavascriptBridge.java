package id.nusantara.mobile;

import android.content.Context;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;

import com.google.firebase.FirebaseApp;
import com.google.firebase.messaging.FirebaseMessaging;

import org.json.JSONObject;

import java.lang.ref.WeakReference;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * Phase 39 Android FCM bridge.
 *
 * Never fabricates a token. Firebase must be initialized by the host application
 * (normally with its deployment-specific google-services.json) before this bridge
 * can register or revoke a device token.
 */
public final class NativePushJavascriptBridge {
    private final Context appContext;
    private final WeakReference<WebView> webViewRef;
    private final AtomicBoolean operationInFlight = new AtomicBoolean(false);

    public NativePushJavascriptBridge(Context context, WebView webView) {
        this.appContext = context.getApplicationContext();
        this.webViewRef = new WeakReference<>(webView);
    }

    @JavascriptInterface
    public void daftarkan(String callbackId) {
        if (!validCallbackId(callbackId)) return;
        if (!operationInFlight.compareAndSet(false, true)) {
            send(callbackId, failure("OPERASI_SIBUK", "Pendaftaran push sedang berjalan."));
            return;
        }
        if (FirebaseApp.getApps(appContext).isEmpty()) {
            operationInFlight.set(false);
            send(callbackId, failure("FIREBASE_BELUM_DIKONFIGURASI",
                "Firebase belum dikonfigurasi. Pasang konfigurasi Firebase Android untuk aplikasi ini."));
            return;
        }
        FirebaseMessaging.getInstance().getToken().addOnCompleteListener(task -> {
            operationInFlight.set(false);
            if (!task.isSuccessful() || task.getResult() == null || task.getResult().trim().isEmpty()) {
                send(callbackId, failure("FCM_TOKEN_GAGAL", "Firebase Cloud Messaging tidak berhasil menerbitkan token."));
                return;
            }
            try {
                JSONObject result = new JSONObject();
                result.put("sukses", true);
                result.put("provider", "fcm");
                result.put("token", task.getResult());
                send(callbackId, result);
            } catch (Exception ignored) {
                send(callbackId, failure("HASIL_TIDAK_VALID", "Hasil pendaftaran FCM tidak dapat dibentuk."));
            }
        });
    }

    @JavascriptInterface
    public void hapusPendaftaran(String callbackId) {
        if (!validCallbackId(callbackId)) return;
        if (!operationInFlight.compareAndSet(false, true)) {
            send(callbackId, failure("OPERASI_SIBUK", "Pencabutan push sedang berjalan."));
            return;
        }
        if (FirebaseApp.getApps(appContext).isEmpty()) {
            operationInFlight.set(false);
            send(callbackId, failure("FIREBASE_BELUM_DIKONFIGURASI",
                "Firebase belum dikonfigurasi; token tidak dihapus secara lokal."));
            return;
        }
        FirebaseMessaging.getInstance().deleteToken().addOnCompleteListener(task -> {
            operationInFlight.set(false);
            if (!task.isSuccessful()) {
                send(callbackId, failure("FCM_UNREGISTER_GAGAL", "Firebase Cloud Messaging gagal mencabut token."));
                return;
            }
            JSONObject result = new JSONObject();
            try {
                result.put("sukses", true);
                result.put("provider", "fcm");
            } catch (Exception ignored) { }
            send(callbackId, result);
        });
    }

    private boolean validCallbackId(String callbackId) {
        return callbackId != null && callbackId.matches("[A-Za-z0-9_-]{1,80}");
    }

    private JSONObject failure(String code, String message) {
        JSONObject result = new JSONObject();
        try {
            result.put("sukses", false);
            result.put("kodeGalat", code);
            result.put("pesan", message);
        } catch (Exception ignored) { }
        return result;
    }

    private void send(String callbackId, JSONObject payload) {
        WebView webView = webViewRef.get();
        if (webView == null || payload == null) return;
        String script = "window.__nusantaraNativePushResult&&window.__nusantaraNativePushResult("
            + JSONObject.quote(callbackId) + "," + payload.toString() + ");";
        webView.post(() -> webView.evaluateJavascript(script, null));
    }
}
