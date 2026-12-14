import SwiftUI
import UIKit
import WebKit

@main
struct NusantaraMobileApp: App {
    @UIApplicationDelegateAdaptor(NusantaraAppDelegate.self) private var appDelegate
    var body: some Scene {
        WindowGroup { ContentView() }
    }
}

struct ContentView: View {
    var body: some View {
        VStack(spacing: 12) {
            HStack(spacing: 10) {
                Image("NusantaraOSMark").resizable().scaledToFit().frame(width: 36, height: 36)
                Text("NUSANTARA Mobile").font(.headline)
            }.padding(.top, 8)
            NusantaraPushWebView().ignoresSafeArea(edges: .bottom)
        }
        .padding(.horizontal, 12)
        .accessibilityIdentifier("nusantara-native-host")
    }
}

private struct NusantaraPushWebView: UIViewRepresentable {
    func makeCoordinator() -> Coordinator { Coordinator() }
    func makeUIView(context: Context) -> WKWebView {
        let controller = WKUserContentController()
        controller.add(context.coordinator, name: "nusantaraPush")
        let script = """
        window.NusantaraPushBridge = {
          daftarkan: function(id) { window.webkit.messageHandlers.nusantaraPush.postMessage({operation:'daftarkan', callbackId:id}); },
          hapusPendaftaran: function(id) { window.webkit.messageHandlers.nusantaraPush.postMessage({operation:'hapusPendaftaran', callbackId:id}); }
        };
        """
        controller.addUserScript(WKUserScript(source: script, injectionTime: .atDocumentStart, forMainFrameOnly: true))
        let webView = WKWebView(frame: .zero, configuration: WKWebViewConfiguration())
        webView.configuration.userContentController.add(context.coordinator, name: "nusantaraPush")
        webView.configuration.userContentController.addUserScript(WKUserScript(source: script, injectionTime: .atDocumentStart, forMainFrameOnly: true))
        webView.isInspectable = false
        webView.loadHTMLString(Self.shellHTML, baseURL: nil)
        return webView
    }
    func updateUIView(_ uiView: WKWebView, context: Context) {}

    private static let shellHTML = """
    <!doctype html><html lang="id"><meta name="viewport" content="width=device-width, initial-scale=1">
    <meta charset="utf-8"><title>NUSANTARA Mobile</title>
    <style>body{font:16px -apple-system;padding:24px;color:#182230}button{padding:14px 18px;border:0;border-radius:12px;background:#155eef;color:white;font-weight:600}#status{margin-top:16px;overflow-wrap:anywhere}</style>
    <h2>Notifikasi NUSANTARA</h2><p>Uji pendaftaran notifikasi native Apple Push Notification service.</p>
    <button onclick="daftar()">Aktifkan notifikasi</button><p id="status">Menunggu tindakan pengguna.</p>
    <script>
    window.__nusantaraNativePushResult = function(id, result) { document.getElementById('status').textContent = result.sukses ? ('Berhasil: '+(result.provider||'')+' '+(result.token||'')) : ('Gagal: '+(result.pesan||result.kodeGalat||'Tidak diketahui')); };
    function daftar(){ window.NusantaraPushBridge.daftarkan('ios_shell_register_1'); }
    </script></html>
    """

    final class Coordinator: NSObject, WKScriptMessageHandler {
        func userContentController(_ userContentController: WKUserContentController, didReceive message: WKScriptMessage) {
            guard message.name == "nusantaraPush", message.frameInfo.isMainFrame,
                  let body = message.body as? [String: String],
                  let operation = body["operation"], let callbackId = body["callbackId"],
                  callbackId.range(of: "^[A-Za-z0-9_-]{1,128}$", options: .regularExpression) != nil,
                  let webView = message.webView else { return }
            if operation == "daftarkan" {
                NativePushManager.shared.register { result in
                    switch result {
                    case .success(let token): self.reply(webView, id: callbackId, result: ["sukses": true, "provider": "apns", "token": token])
                    case .failure(let error): self.reply(webView, id: callbackId, result: ["sukses": false, "kodeGalat": "OPERASI_GAGAL", "pesan": error.localizedDescription])
                    }
                }
            } else if operation == "hapusPendaftaran" {
                self.reply(webView, id: callbackId, result: ["sukses": false, "kodeGalat": "APNS_SERVER_REVOCATION_REQUIRED", "pesan": "Token APNs harus dinonaktifkan melalui server; iOS tidak menyediakan pencabutan token provider dari aplikasi."])
            }
        }
        private func reply(_ webView: WKWebView, id: String, result: [String: Any]) {
            guard let data = try? JSONSerialization.data(withJSONObject: result), let json = String(data: data, encoding: .utf8),
                  let idData = try? JSONSerialization.data(withJSONObject: id), let idJSON = String(data: idData, encoding: .utf8) else { return }
            DispatchQueue.main.async { webView.evaluateJavaScript("window.__nusantaraNativePushResult?.(\(idJSON), \(json));") }
        }
    }
}
