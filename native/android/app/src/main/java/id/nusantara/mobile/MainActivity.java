package id.nusantara.mobile;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.app.AlertDialog;
import android.graphics.Color;
import android.graphics.Bitmap;
import android.graphics.Typeface;
import android.os.Bundle;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ImageView;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import androidx.core.splashscreen.SplashScreen;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.util.UUID;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/**
 * Native NUSANTARA Mobile IDE shell.
 *
 * Native Android IDE shell with the official NUSANTARA interpreter bundled
 * as a local, sandboxed JavaScript runtime hosted by Android WebView.
 * The runtime has bounded source/output sizes, loop iterations and execution time.
 */
public final class MainActivity extends Activity {
    private static final int BG = Color.rgb(11, 18, 32);
    private static final int PANEL = Color.rgb(22, 32, 51);
    private static final int ACCENT = Color.rgb(37, 99, 235);
    private static final int TEXT = Color.rgb(235, 241, 250);
    private static final int MUTED = Color.rgb(151, 164, 184);

    private LinearLayout root;
    private LinearLayout content;
    private EditText editor;
    private TextView terminalOutput;
    private EditText terminalInput;
    private WebView runtimeWebView;
    private ImageView nativeCompositorPreview;
    private Bitmap lastNativeCompositorFrame;
    private boolean runtimeReady;
    private NativeNASJavascriptBridge nativeNASBridge;
    private static final int REQUEST_IMPORT_NAS = 701;
    private static final long MAX_NAS_IMPORT_BYTES = 257L * 1024L * 1024L;
    private String activeFile = "program.nusantara";
    private final List<String> terminalLines = new ArrayList<>();

    @Override public void onCreate(Bundle state) {
        SplashScreen.installSplashScreen(this);
        super.onCreate(state);
        if (state != null) {
            activeFile = state.getString("activeFile", activeFile);
        }
        initializeRuntimeEngine();
        showShell(state == null ? "Beranda" : state.getString("activePage", "Beranda"));
    }

    @Override protected void onSaveInstanceState(Bundle outState) {
        persistEditorDraft();
        outState.putString("activeFile", activeFile);
        outState.putString("activePage", currentPage);
        super.onSaveInstanceState(outState);
    }

    @Override protected void onPause() {
        persistEditorDraft();
        super.onPause();
    }

    private String currentPage = "Beranda";

    private void initializeRuntimeEngine() {
        runtimeWebView = new WebView(this);
        WebSettings settings = runtimeWebView.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(false);
        settings.setDatabaseEnabled(false);
        settings.setAllowFileAccess(true);
        settings.setAllowContentAccess(false);
        settings.setAllowFileAccessFromFileURLs(false);
        settings.setAllowUniversalAccessFromFileURLs(false);
        runtimeWebView.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView view, String url) {
                return url == null || !url.startsWith("file:///android_asset/");
            }
            @Override public void onPageFinished(WebView view, String url) {
                runtimeWebView.evaluateJavascript(
                    "!!(window.NusantaraMobileRuntime && window.NusantaraMobileRuntime.siap)",
                    value -> runtimeReady = "true".equals(value)
                );
            }
        });
        runtimeWebView.addJavascriptInterface(
            new NativeCompositorJavascriptBridge(this), "NusantaraNativeCompositor");
        nativeNASBridge = new NativeNASJavascriptBridge(this);
        runtimeWebView.addJavascriptInterface(nativeNASBridge, "NusantaraNASBridge");
        runtimeWebView.addJavascriptInterface(
            new NativePushJavascriptBridge(this, runtimeWebView), "NusantaraPushBridge");
        runtimeWebView.loadUrl("file:///android_asset/runtime-host.html");
    }

    private int dp(float value) {
        return (int) (value * getResources().getDisplayMetrics().density + 0.5f);
    }

    private TextView text(String value, float size, int color, boolean bold) {
        TextView view = new TextView(this);
        view.setText(value);
        view.setTextSize(size);
        view.setTextColor(color);
        if (bold) view.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        return view;
    }

    private LinearLayout column() {
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        return layout;
    }

    private LinearLayout row() {
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.HORIZONTAL);
        layout.setGravity(Gravity.CENTER_VERTICAL);
        return layout;
    }

    private LinearLayout.LayoutParams lp(int width, int height) {
        return new LinearLayout.LayoutParams(width < 0 ? width : dp(width), height < 0 ? height : dp(height));
    }

    private void showShell(String page) {
        persistEditorDraft();
        currentPage = page;
        root = column();
        root.setBackgroundColor(BG);
        if (runtimeWebView != null) {
            ViewParent parent = runtimeWebView.getParent();
            if (parent instanceof ViewGroup) ((ViewGroup) parent).removeView(runtimeWebView);
            runtimeWebView.setVisibility(View.INVISIBLE);
            root.addView(runtimeWebView, lp(1, 1));
        }
        setContentView(root);

        LinearLayout header = column();
        header.setPadding(dp(18), dp(18), dp(18), dp(12));
        header.setBackgroundColor(PANEL);
        header.addView(text("NUSANTARA", 23, TEXT, true));
        TextView subtitle = text("Mobile IDE  •  Android", 12, MUTED, false);
        header.addView(subtitle);
        root.addView(header, lp(-1, -2));

        content = column();
        content.setPadding(dp(16), dp(16), dp(16), dp(12));
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.addView(content);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));

        LinearLayout nav = row();
        nav.setPadding(dp(6), dp(8), dp(6), dp(8));
        nav.setBackgroundColor(PANEL);
        addNav(nav, "Beranda", page);
        addNav(nav, "Editor", page);
        addNav(nav, "Terminal", page);
        addNav(nav, "Berkas", page);
        addNav(nav, "Aplikasi", page);
        addNav(nav, "Keamanan", page);
        addNav(nav, "Izin", page);
        addNav(nav, "Info", page);
        root.addView(nav, lp(-1, 62));

        switch (page) {
            case "Editor": renderEditor(); break;
            case "Terminal": renderTerminal(); break;
            case "Berkas": renderFiles(); break;
            case "Aplikasi": renderNASApps(); break;
            case "Keamanan": renderNASSecurityCenter(); break;
            case "Izin": renderNASPermissionCenter(); break;
            case "Info": renderInfo(); break;
            default: renderHome();
        }
    }

    private void addNav(LinearLayout nav, String label, String active) {
        Button button = new Button(this);
        button.setText(label);
        button.setTextSize(10);
        button.setAllCaps(false);
        button.setTextColor(label.equals(active) ? Color.WHITE : MUTED);
        button.setBackgroundTintList(android.content.res.ColorStateList.valueOf(label.equals(active) ? ACCENT : PANEL));
        nav.addView(button, new LinearLayout.LayoutParams(0, dp(46), 1));
        button.setOnClickListener(v -> showShell(label));
    }

    private void section(String title, String description) {
        content.addView(text(title, 21, TEXT, true), lp(-1, -2));
        TextView desc = text(description, 13, MUTED, false);
        desc.setPadding(0, dp(6), 0, dp(14));
        content.addView(desc, lp(-1, -2));
    }

    private Button action(String label, Runnable task) {
        Button button = new Button(this);
        button.setText(label);
        button.setAllCaps(false);
        button.setOnClickListener(v -> task.run());
        return button;
    }

    private void card(View view) {
        LinearLayout wrapper = column();
        wrapper.setPadding(dp(14), dp(12), dp(14), dp(12));
        wrapper.setBackgroundColor(PANEL);
        wrapper.addView(view);
        LinearLayout.LayoutParams params = lp(-1, -2);
        params.bottomMargin = dp(12);
        content.addView(wrapper, params);
    }

    private void renderHome() {
        section("Selamat datang!", "Lingkungan kerja NUSANTARA di perangkat Android.");
        content.addView(text("Pratinjau kompositor native", 16, TEXT, true), lp(-1, -2));
        nativeCompositorPreview = new ImageView(this);
        nativeCompositorPreview.setBackgroundColor(PANEL);
        nativeCompositorPreview.setScaleType(ImageView.ScaleType.FIT_CENTER);
        nativeCompositorPreview.setContentDescription("Pratinjau hasil compositor native NUSANTARA");
        if (lastNativeCompositorFrame != null) nativeCompositorPreview.setImageBitmap(lastNativeCompositorFrame);
        content.addView(nativeCompositorPreview, lp(-1, 220));
        TextView previewNote = text("Perintah gambar dari runtime WebView diproses melalui JNI dan ditampilkan di area ini.", 12, MUTED, false);
        previewNote.setPadding(0, dp(6), 0, dp(12));
        content.addView(previewNote, lp(-1, -2));
        TextView hero = text("Tulis. Simpan. Jelajahi.", 24, TEXT, true);
        card(hero);
        card(text("Editor kode\nTulis dan simpan berkas .nusantara di penyimpanan privat aplikasi.", 15, TEXT, false));
        card(text("Terminal\nGunakan perintah bantuan, info perangkat, dan pengelolaan sesi terminal.", 15, TEXT, false));
        card(text("Status runtime\nInterpreter resmi NUSANTARA tertanam secara lokal. Eksekusi kode berjalan di WebView tanpa akses jaringan dan dengan batas waktu serta ukuran keluaran.", 14, MUTED, false));
        content.addView(action("Uji Kompositor Native", this::testNativeCompositor), lp(-1, -2));
        content.addView(action("Buka Editor", () -> showShell("Editor")), lp(-1, -2));
        content.addView(action("Buka Terminal", () -> showShell("Terminal")), lp(-1, -2));
    }

    private void testNativeCompositor() {
        if (!runtimeReady || runtimeWebView == null) {
            Toast.makeText(this, "Runtime NUSANTARA belum siap.", Toast.LENGTH_SHORT).show();
            return;
        }
        String script = "(function(){const r=window.NusantaraMobileRuntime.gambarNative([" +
            "{kind:\"fill-rect\",x:0,y:0,width:320,height:180,red:12,green:20,blue:36,alpha:255}," +
            "{kind:\"fill-rect\",x:20,y:20,width:280,height:140,red:25,green:70,blue:120,alpha:255}," +
            "{kind:\"fill-rect\",x:42,y:42,width:90,height:96,red:40,green:180,blue:150,alpha:255}," +
            "{kind:\"fill-rect\",x:150,y:42,width:128,height:16,red:240,green:190,blue:70,alpha:255}" +
            "],320,180,1280,1);return !!r.berhasil;})()";
        runtimeWebView.evaluateJavascript(script, value ->
            Toast.makeText(this, "Kompositor native berhasil: " + value, Toast.LENGTH_SHORT).show());
    }

    public void presentNativeCompositorFrame(Bitmap bitmap) {
        if (bitmap == null) return;
        runOnUiThread(() -> {
            lastNativeCompositorFrame = bitmap;
            if (nativeCompositorPreview != null) nativeCompositorPreview.setImageBitmap(bitmap);
        });
    }

    private void renderEditor() {
        section("Editor NUSANTARA", "Berkas: " + activeFile + "  •  Format .nusantara");
        LinearLayout toolbar = row();
        toolbar.addView(action("Simpan", this::saveCurrentFile), new LinearLayout.LayoutParams(0, dp(48), 1));
        toolbar.addView(action("Jalankan", this::requestRun), new LinearLayout.LayoutParams(0, dp(48), 1));
        content.addView(toolbar, lp(-1, -2));

        editor = new EditText(this);
        editor.setGravity(Gravity.TOP | Gravity.START);
        editor.setTextColor(Color.rgb(220, 232, 248));
        editor.setHintTextColor(MUTED);
        editor.setHint("Tulis kode NUSANTARA di sini...");
        editor.setTextSize(13);
        editor.setTypeface(Typeface.MONOSPACE);
        editor.setPadding(dp(12), dp(12), dp(12), dp(12));
        editor.setMinLines(15);
        editor.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
        editor.setBackgroundColor(PANEL);
        String saved = readFile(activeFile);
        editor.setText(saved.isEmpty() ? sampleProgram() : saved);
        LinearLayout.LayoutParams editorParams = lp(-1, -2);
        editorParams.topMargin = dp(12);
        content.addView(editor, editorParams);

        TextView note = text("Runtime interpreter resmi NUSANTARA berjalan secara lokal. Program dibatasi 3 detik, 10.000 iterasi, sumber 256 KiB, dan keluaran 256 KiB.", 12, MUTED, false);
        note.setPadding(0, dp(12), 0, 0);
        content.addView(note, lp(-1, -2));
    }

    private String sampleProgram() {
        return "program HaloNusantara\nmulai\n  tampilkan(\"Halo dari NUSANTARA!\")\nselesai\n";
    }

    private void requestRun() {
        if (editor == null) return;
        saveCurrentFile();
        if (!runtimeReady || runtimeWebView == null) {
            new AlertDialog.Builder(this)
                .setTitle("Runtime sedang disiapkan")
                .setMessage("Mesin interpreter masih dimuat. Tunggu beberapa detik lalu tekan Jalankan kembali.")
                .setPositiveButton("Mengerti", null)
                .show();
            return;
        }
        final String source = editor.getText().toString();
        final String fileName = activeFile;
        String script = "window.NusantaraMobileRuntime.jalankan(" + JSONObject.quote(source) + ")";
        runtimeWebView.evaluateJavascript(script, value -> {
            try {
                if (value == null || "null".equals(value)) {
                    throw new IllegalStateException("Runtime tidak mengembalikan hasil.");
                }
                JSONObject result = new JSONObject(value);
                boolean success = result.optBoolean("berhasil", false);
                terminalLines.add("$ jalankan " + fileName);
                JSONArray output = result.optJSONArray("keluaran");
                if (success) {
                    if (output != null) {
                        for (int i = 0; i < output.length(); i++) {
                            terminalLines.add(output.optString(i, ""));
                        }
                    }
                    terminalLines.add("[Selesai] Eksekusi berhasil dalam " + result.optLong("durasiMs") + " ms.");
                } else {
                    terminalLines.add("[Galat Runtime] " + result.optString("galat", "Kesalahan tidak diketahui."));
                }
                while (terminalLines.size() > 100) terminalLines.remove(0);
                showShell("Terminal");
            } catch (Exception error) {
                terminalLines.add("[Galat Host Android] " + error.getMessage());
                showShell("Terminal");
            }
        });
    }

    private boolean isValidProjectFileName(String name) {
        return name != null
            && !name.isEmpty()
            && !name.equals(".nusantara")
            && !name.contains("/")
            && !name.contains("\\")
            && !name.contains("..")
            && name.length() <= 120;
    }

    private void persistEditorDraft() {
        if (editor == null) return;
        String name = activeFile.endsWith(".nusantara") ? activeFile : activeFile + ".nusantara";
        if (!isValidProjectFileName(name)) return;
        writeProjectFile(name, editor.getText().toString());
        activeFile = name;
    }

    private void saveCurrentFile() {
        if (editor == null) return;
        String name = activeFile.trim();
        if (!name.endsWith(".nusantara")) name += ".nusantara";
        if (!isValidProjectFileName(name)) {
            Toast.makeText(this, "Nama berkas tidak valid.", Toast.LENGTH_SHORT).show();
            return;
        }
        if (writeProjectFile(name, editor.getText().toString())) {
            activeFile = name;
            Toast.makeText(this, "Berkas tersimpan: " + name, Toast.LENGTH_SHORT).show();
        } else {
            Toast.makeText(this, "Gagal menyimpan berkas.", Toast.LENGTH_LONG).show();
        }
    }

    private boolean writeProjectFile(String name, String contents) {
        try (FileOutputStream output = openFileOutput(name, MODE_PRIVATE)) {
            output.write(contents.getBytes(StandardCharsets.UTF_8));
            output.flush();
            return true;
        } catch (Exception error) {
            android.util.Log.e("NusantaraMobile", "Tidak dapat menyimpan " + name, error);
            return false;
        }
    }

    private String readFile(String name) {
        try (FileInputStream input = openFileInput(name)) {
            java.io.ByteArrayOutputStream output = new java.io.ByteArrayOutputStream();
            byte[] buffer = new byte[4096];
            int count;
            while ((count = input.read(buffer)) != -1) {
                output.write(buffer, 0, count);
            }
            return new String(output.toByteArray(), StandardCharsets.UTF_8);
        } catch (Exception ignored) {
            return "";
        }
    }

    private void renderTerminal() {
        section("Terminal", "Terminal aplikasi dengan perintah lokal terbatas.");
        terminalOutput = text(terminalLines.isEmpty()
            ? "Terminal NUSANTARA Mobile\nKetik 'help' untuk melihat perintah.\n"
            : joinLines(), 12, Color.rgb(151, 245, 176), false);
        terminalOutput.setTypeface(Typeface.MONOSPACE);
        terminalOutput.setPadding(dp(12), dp(12), dp(12), dp(12));
        terminalOutput.setBackgroundColor(Color.rgb(3, 8, 15));
        content.addView(terminalOutput, lp(-1, 280));

        LinearLayout inputRow = row();
        terminalInput = new EditText(this);
        terminalInput.setSingleLine(true);
        terminalInput.setTextColor(TEXT);
        terminalInput.setHintTextColor(MUTED);
        terminalInput.setHint("Perintah...");
        terminalInput.setTextSize(13);
        terminalInput.setTypeface(Typeface.MONOSPACE);
        inputRow.addView(terminalInput, new LinearLayout.LayoutParams(0, dp(52), 1));
        inputRow.addView(action("Kirim", this::submitTerminalCommand), lp(92, 52));
        content.addView(inputRow, lp(-1, -2));
    }

    private String joinLines() {
        StringBuilder value = new StringBuilder();
        for (String line : terminalLines) value.append(line).append('\n');
        return value.toString();
    }

    private void submitTerminalCommand() {
        if (terminalInput == null || terminalOutput == null) return;
        String command = terminalInput.getText().toString();
        TerminalCommandProcessor.Result result = TerminalCommandProcessor.execute(command);
        if (result.clear) terminalLines.clear();
        else {
            terminalLines.add("$ " + command);
            if (!result.output.isEmpty()) terminalLines.addAll(result.output);
            while (terminalLines.size() > 100) terminalLines.remove(0);
        }
        terminalOutput.setText(terminalLines.isEmpty() ? "Terminal dibersihkan." : joinLines());
        terminalInput.setText("");
    }

    private void renderFiles() {
        section("Berkas proyek", "Berkas disimpan di ruang privat aplikasi dan tidak memerlukan izin penyimpanan umum.");
        File directory = getFilesDir();
        File[] files = directory.listFiles((dir, name) -> name.endsWith(".nusantara"));
        if (files == null || files.length == 0) {
            card(text("Belum ada berkas. Buka Editor lalu tekan Simpan.", 14, MUTED, false));
        } else {
            for (File file : files) {
                Button item = action(file.getName() + "  •  " + file.length() + " byte", () -> {
                    activeFile = file.getName();
                    showShell("Editor");
                });
                content.addView(item, lp(-1, -2));
            }
        }
        content.addView(action("Buat berkas baru", () -> {
            activeFile = "program-" + System.currentTimeMillis() + ".nusantara";
            showShell("Editor");
        }), lp(-1, -2));
    }

    private void renderNASSecurityCenter() {
        section("Pusat Keamanan NAS", "Ringkasan pemeriksaan lokal. Data dibaca dari katalog privat, inventaris aplikasi, dan trust store perangkat.");
        try {
            JSONObject catalog = new JSONObject(nativeNASBridge.bacaKatalog());
            JSONObject installed = new JSONObject(nativeNASBridge.bacaAplikasiTerpasang());
            JSONObject health = new JSONObject(nativeNASBridge.periksaKesehatan());
            JSONObject trusted = new JSONObject(nativeNASBridge.daftarPenerbitTepercaya());
            JSONObject summary = NativeNASSecuritySummary.summarize(catalog, installed, health, trusted);
            if (!summary.optBoolean("sukses")) throw new IllegalStateException(summary.optString("pesan"));
            card(text("Ringkasan keamanan", 16, TEXT, true));
            card(text("Paket katalog: " + summary.optInt("jumlahPaket")
                + "\nTanda tangan valid + penerbit tepercaya: " + summary.optInt("ditandatanganiTepercaya")
                + "\nTanda tangan valid, penerbit belum dipercaya: " + summary.optInt("ditandatanganiBelumTepercaya")
                + "\nPaket tanpa tanda tangan: " + summary.optInt("tanpaTandaTangan")
                + "\nTemuan katalog: " + summary.optInt("temuanKatalog")
                + "\nPenerbit tepercaya lokal: " + summary.optInt("jumlahPenerbit")
                + "\nAplikasi terpasang: " + summary.optInt("jumlahTerpasang")
                + "\nIntegritas instalasi sehat: " + summary.optInt("instalasiSehat")
                + "\nInstalasi perlu perhatian: " + summary.optInt("instalasiBermasalah")
                + "\nAplikasi terpasang: tanda tangan valid & tepercaya: " + summary.optInt("instalasiDitandatanganiTepercaya")
                + "\nAplikasi terpasang: penerbit tidak lagi tepercaya: " + summary.optInt("instalasiDitandatanganiBelumTepercaya")
                + "\nAplikasi terpasang: tanpa tanda tangan: " + summary.optInt("instalasiTanpaTandaTangan")
                + "\nAplikasi terpasang: tanda tangan tidak valid: " + summary.optInt("instalasiTandaTanganTidakValid")
                + "\nAplikasi terpasang: trust store tidak tersedia: " + summary.optInt("instalasiTrustStoreTidakTersedia"), 13, TEXT, false));
            card(text("Status penerbit tepercaya", 15, TEXT, true));
            JSONArray publishers = trusted.optJSONArray("penerbit");
            if (publishers != null && publishers.length() > 0) {
                for (int i = 0; i < publishers.length(); i++) {
                    JSONObject publisher = publishers.getJSONObject(i);
                    card(text(publisher.optString("idPenerbit")
                        + "\nSHA-256: " + publisher.optString("sidikJariKunci"), 12, MUTED, false));
                }
            } else {
                card(text("Belum ada penerbit tepercaya pada perangkat ini.", 12, MUTED, false));
            }
            card(text("Pemeriksaan paket katalog", 15, TEXT, true));
            JSONArray packages = catalog.optJSONArray("paket");
            if (packages != null) for (int i = 0; i < packages.length(); i++) {
                JSONObject item = packages.getJSONObject(i);
                boolean signed = item.optBoolean("ditandatangani");
                boolean trustedKey = item.optBoolean("tepercaya");
                String status = signed ? (trustedKey ? "TANDA TANGAN VALID • PENERBIT TEPERCAYA"
                    : "TANDA TANGAN VALID • PENERBIT BELUM DIPERCAYA") : "TANPA TANDA TANGAN";
                StringBuilder detail = new StringBuilder(item.optString("nama"))
                    .append(" (").append(item.optString("id")).append(")\nVersi: ")
                    .append(item.optString("versi")).append("\n").append(status);
                if (item.has("penerbit") && !item.isNull("penerbit")) {
                    detail.append("\nPenerbit: ").append(item.optString("penerbit"));
                }
                if (item.has("sidikJariKunci") && !item.isNull("sidikJariKunci")) {
                    detail.append("\nSHA-256: ").append(item.optString("sidikJariKunci"));
                }
                JSONArray permissions = item.optJSONArray("izin");
                if (permissions != null && permissions.length() > 0) {
                    detail.append("\nDeklarasi izin NAS: ");
                    for (int j = 0; j < permissions.length(); j++) {
                        if (j > 0) detail.append(", ");
                        detail.append(permissions.optString(j));
                    }
                } else detail.append("\nDeklarasi izin NAS: tidak ada");
                card(text(detail.toString(), 12, TEXT, false));
            }
            JSONArray catalogFindings = catalog.optJSONArray("temuan");
            if (catalogFindings != null) for (int i = 0; i < catalogFindings.length(); i++) {
                card(text("Temuan katalog: " + catalogFindings.optString(i), 12, Color.rgb(245, 190, 100), false));
            }
            card(text("Integritas aplikasi terpasang", 15, TEXT, true));
            JSONArray rows = health.optJSONArray("aplikasi");
            if (rows != null && rows.length() > 0) for (int i = 0; i < rows.length(); i++) {
                JSONObject row = rows.getJSONObject(i);
                boolean healthy = row.optBoolean("sehat");
                String signatureState = row.optString("statusTandaTangan", "tidak-diketahui");
                String signatureLabel;
                if ("valid-tepercaya".equals(signatureState)) signatureLabel = "TANDA TANGAN VALID • PENERBIT TEPERCAYA";
                else if ("valid-tidak-tepercaya".equals(signatureState)) signatureLabel = "TANDA TANGAN VALID • PENERBIT TIDAK LAGI DIPERCAYA";
                else if ("tanpa-tanda-tangan".equals(signatureState)) signatureLabel = "TANPA TANDA TANGAN";
                else if ("tanda-tangan-tidak-valid".equals(signatureState)) signatureLabel = "TANDA TANGAN TIDAK VALID";
                else if ("trust-store-tidak-tersedia".equals(signatureState)) signatureLabel = "TRUST STORE TIDAK DAPAT DIPERIKSA";
                else signatureLabel = "STATUS TANDA TANGAN TIDAK DIKETAHUI";
                String detail = row.optString("nama") + " • " + row.optString("versi")
                    + "\n" + (healthy ? "INTEGRITAS BERKAS SEHAT" : "PERLU PERHATIAN")
                    + "\nBerkas diperiksa: " + row.optInt("jumlahBerkasDiperiksa")
                    + "\n" + signatureLabel;
                if (row.has("penerbit")) detail += "\nPenerbit: " + row.optString("penerbit");
                if (row.has("sidikJariKunci")) detail += "\nSHA-256: " + row.optString("sidikJariKunci");
                if (row.has("temuanKepercayaan")) detail += "\nTemuan kepercayaan: " + row.optString("temuanKepercayaan");
                JSONArray issues = row.optJSONArray("temuan");
                if (issues != null) for (int j = 0; j < issues.length(); j++) detail += "\n- " + issues.optString(j);
                boolean trustProblem = !"valid-tepercaya".equals(signatureState);
                card(text(detail, 12, healthy && !trustProblem ? TEXT : Color.rgb(245, 150, 150), false));
            } else {
                card(text("Belum ada aplikasi terpasang untuk diaudit.", 12, MUTED, false));
            }
            card(text("Batas pemeriksaan: audit ini memeriksa struktur paket, tanda tangan katalog, trust store lokal, dan integritas berkas instalasi. Ini bukan pemindai malware, bukan pemantauan izin Android yang sedang aktif, dan bukan sandbox kernel. Rotasi/pencabutan kunci tidak otomatis menonaktifkan aplikasi yang sudah terpasang.", 12, MUTED, false));
            content.addView(action("Perbarui pemeriksaan", () -> showShell("Keamanan")), lp(-1, -2));
        } catch (Exception error) {
            card(text("Pusat Keamanan gagal membaca data: " + error.getMessage(), 13, Color.rgb(245, 150, 150), false));
        }
    }

    private void renderNASPermissionCenter() {
        section("Pusat Izin Aplikasi NAS",
            "Tinjau kemampuan yang diminta setiap paket sebelum penggunaan. Risiko adalah klasifikasi deklarasi manifest, bukan bukti akses aktif.");
        try {
            JSONObject catalog = new JSONObject(nativeNASBridge.bacaKatalog());
            JSONObject installed = new JSONObject(nativeNASBridge.bacaAplikasiTerpasang());
            if (!catalog.optBoolean("sukses") || !installed.optBoolean("sukses")) {
                throw new IllegalStateException("Katalog atau inventaris aplikasi tidak dapat dibaca.");
            }
            JSONArray packages = catalog.optJSONArray("paket");
            JSONArray applications = installed.optJSONArray("aplikasi");
            JSONObject catalogSummary = NativeNASPermissionCenter.summarize(packages);
            JSONObject installedSummary = NativeNASPermissionCenter.summarize(applications);
            card(text("Ringkasan deklarasi izin", 16, TEXT, true));
            card(text("Paket di katalog: " + catalogSummary.optInt("jumlahAplikasi")
                + "\nDeklarasi izin katalog: " + catalogSummary.optInt("jumlahIzin")
                + "\nIzin berisiko tinggi: " + catalogSummary.optInt("risikoTinggi")
                + "\nIzin berisiko sedang: " + catalogSummary.optInt("risikoSedang")
                + "\nIzin berisiko rendah: " + catalogSummary.optInt("risikoRendah")
                + "\nIzin tidak dikenal: " + catalogSummary.optInt("izinTidakDikenal")
                + "\n\nAplikasi terpasang: " + installedSummary.optInt("jumlahAplikasi")
                + "\nDeklarasi izin terpasang: " + installedSummary.optInt("jumlahIzin"), 13, TEXT, false));
            renderNASPermissionRows("Izin yang diminta paket katalog", catalogSummary.optJSONArray("aplikasi"));
            renderNASPermissionRows("Izin yang dideklarasikan aplikasi terpasang", installedSummary.optJSONArray("aplikasi"));
            card(text("Penting: tahap ini hanya membaca manifest dan menampilkan peringatan. Persetujuan yang tampil di sini belum disimpan sebagai keputusan pengguna dan belum memblokir pemanggilan kamera, mikrofon, lokasi, jaringan, atau berkas. NAS Android saat ini belum menjalankan aplikasi NAS dengan capability broker atau sandbox yang menegakkan izin.", 12, Color.rgb(245, 190, 100), false));
            content.addView(action("Perbarui daftar izin", () -> showShell("Izin")), lp(-1, -2));
        } catch (Exception error) {
            card(text("Pusat Izin NAS gagal membaca data: " + error.getMessage(), 13, Color.rgb(245, 150, 150), false));
        }
    }

    private void renderNASPermissionRows(String heading, JSONArray applications) throws Exception {
        card(text(heading, 15, TEXT, true));
        if (applications == null || applications.length() == 0) {
            card(text("Tidak ada aplikasi untuk ditampilkan.", 12, MUTED, false));
            return;
        }
        for (int i = 0; i < applications.length(); i++) {
            JSONObject app = applications.getJSONObject(i);
            StringBuilder detail = new StringBuilder(app.optString("nama"))
                .append(" (").append(app.optString("id")).append(")");
            JSONArray permissions = app.optJSONArray("izin");
            if (permissions == null || permissions.length() == 0) {
                detail.append("\nTidak meminta izin NAS.");
            } else {
                for (int j = 0; j < permissions.length(); j++) {
                    JSONObject permission = permissions.getJSONObject(j);
                    detail.append("\n\n").append(permission.optString("izin"))
                        .append(" • Risiko ").append(permission.optString("risiko").toUpperCase(java.util.Locale.ROOT))
                        .append("\nKelompok: ").append(permission.optString("kelompok"))
                        .append("\n").append(permission.optString("keterangan"));
                }
            }
            card(text(detail.toString(), 12, TEXT, false));
        }
    }

    private void renderNASApps() {
        section("Pusat Aplikasi NAS", "Katalog paket .NAS dan inventaris aplikasi pada penyimpanan privat Android.");
        content.addView(action("Impor paket .NAS", this::pilihPaketNAS), lp(-1, -2));
        content.addView(action("Buka Pusat Keamanan NAS", () -> showShell("Keamanan")), lp(-1, -2));
        content.addView(action("Segarkan katalog", () -> showShell("Aplikasi")), lp(-1, -2));
        content.addView(action("Tambahkan penerbit tepercaya", this::dialogTambahPenerbitTepercaya), lp(-1, -2));
        content.addView(action("Lihat penerbit tepercaya", this::lihatPenerbitTepercaya), lp(-1, -2));
        content.addView(action("Cabut kepercayaan penerbit", this::dialogCabutPenerbitTepercaya), lp(-1, -2));
        content.addView(action("Rotasi kunci penerbit (bukti Ed25519)", this::dialogRotasiPenerbitTepercaya), lp(-1, -2));
        content.addView(action("Pulihkan transaksi NAS tertunda", () -> {
            new Thread(() -> {
                String raw = nativeNASBridge.pulihkanTransaksi();
                runOnUiThread(() -> {
                    try {
                        JSONObject result = new JSONObject(raw);
                        new AlertDialog.Builder(this)
                            .setTitle(result.optBoolean("sukses") ? "Pemeriksaan transaksi selesai" : "Pemulihan perlu perhatian")
                            .setMessage(result.optString("pesan") + "\nTransaksi dipulihkan: " + result.optInt("transaksiDipulihkan")
                                + "\nJurnal yang masih tertunda: " + result.optInt("jurnalTertunda"))
                            .setPositiveButton("Tutup", (d, w) -> showShell("Aplikasi"))
                            .show();
                    } catch (Exception error) {
                        Toast.makeText(this, "Pemulihan NAS gagal: " + error.getMessage(), Toast.LENGTH_LONG).show();
                    }
                });
            }, "nusantara-nas-recovery").start();
        }), lp(-1, -2));
        try {
            JSONObject catalogResult = new JSONObject(nativeNASBridge.bacaKatalog());
            JSONArray packages = catalogResult.optJSONArray("paket");
            int packageCount = packages == null ? 0 : packages.length();
            card(text("Katalog: " + packageCount + " paket lolos validasi", 15, TEXT, true));
            if (packages != null) {
                for (int i = 0; i < packages.length(); i++) {
                    JSONObject item = packages.getJSONObject(i);
                    boolean signed = item.optBoolean("ditandatangani");
                    boolean trusted = item.optBoolean("tepercaya");
                    String signatureStatus = signed ? (trusted ? "Ed25519 valid • penerbit tepercaya: " + item.optString("penerbit") : "Ed25519 valid • penerbit belum dipercaya") : "Belum ditandatangani";
                    String detail = item.optString("id") + "  •  versi " + item.optString("versi")
                        + "\nTarget: " + item.optString("target") + "  •  " + item.optLong("ukuranByte") + " byte"
                        + "\nTanda tangan: " + signatureStatus
                        + (item.has("sidikJariKunci") && !item.isNull("sidikJariKunci") ? "\nSidik jari: " + item.optString("sidikJariKunci") : "");
                    card(text(item.optString("nama") + "\n" + detail, 13, TEXT, false));
                    final String packageId = item.optString("id");
                    final String packageVersion = item.optString("versi");
                    content.addView(action("Pasang " + packageId, () -> konfirmasiPasangNAS(packageId, packageVersion)), lp(-1, -2));
                }
            }
            JSONArray findings = catalogResult.optJSONArray("temuan");
            if (findings != null) for (int i = 0; i < findings.length(); i++) {
                card(text("Temuan: " + findings.optString(i), 12, Color.rgb(245, 190, 100), false));
            }
            JSONObject installedResult = new JSONObject(nativeNASBridge.bacaAplikasiTerpasang());
            JSONArray installed = installedResult.optJSONArray("aplikasi");
            card(text("Aplikasi terpasang: " + (installed == null ? 0 : installed.length()), 15, TEXT, true));
            if (installed != null) for (int i = 0; i < installed.length(); i++) {
                JSONObject item = installed.getJSONObject(i);
                card(text(item.optString("nama") + "  •  " + item.optString("versi")
                    + "\n" + item.optString("id") + "  •  " + item.optString("target"), 13, TEXT, false));
            }
            content.addView(action("Periksa kesehatan aplikasi", () -> {
                try {
                    JSONObject health = new JSONObject(nativeNASBridge.periksaKesehatan());
                    JSONArray rows = health.optJSONArray("aplikasi");
                    StringBuilder report = new StringBuilder(health.optString("pesan"));
                    if (rows != null) for (int i = 0; i < rows.length(); i++) {
                        JSONObject row = rows.getJSONObject(i);
                        report.append("\n\n").append(row.optString("nama")).append(": ")
                            .append(row.optBoolean("sehat") ? "SEHAT" : "PERLU PERHATIAN");
                        JSONArray issues = row.optJSONArray("temuan");
                        if (issues != null) for (int j = 0; j < issues.length(); j++) report.append("\n- ").append(issues.optString(j));
                    }
                    new AlertDialog.Builder(this).setTitle("Hasil pemeriksaan NAS")
                        .setMessage(report.toString()).setPositiveButton("Tutup", null).show();
                } catch (Exception error) {
                    Toast.makeText(this, "Audit gagal: " + error.getMessage(), Toast.LENGTH_LONG).show();
                }
            }), lp(-1, -2));
            card(text("Keamanan: paket bertanda tangan hanya dapat dipasang jika Ed25519 valid dan kuncinya sudah dipercaya secara eksplisit pada perangkat ini. Paket tanpa tanda tangan tetap memerlukan konfirmasi risiko. Pemasangan belum menjalankan aplikasi NAS.", 12, MUTED, false));
        } catch (Exception error) {
            card(text("Layanan NAS Android belum dapat dibaca: " + error.getMessage(), 13, Color.rgb(245, 150, 150), false));
        }
    }


    private void dialogTambahPenerbitTepercaya() {
        EditText input = new EditText(this);
        input.setMinLines(5);
        input.setGravity(android.view.Gravity.TOP | android.view.Gravity.START);
        input.setHint("ID penerbit, lalu baris baru, lalu kunci publik PEM dari kanal resmi");
        new AlertDialog.Builder(this)
            .setTitle("Tambahkan kunci penerbit tepercaya")
            .setMessage("Masukkan ID penerbit dan kunci publik Ed25519 yang diperoleh melalui kanal terpisah dan tepercaya. Jangan mempercayai kunci hanya karena disertakan di dalam paket NAS.")
            .setView(input)
            .setNegativeButton("Batal", null)
            .setPositiveButton("Percayai kunci ini", (dialog, which) -> {
                String value = input.getText().toString().trim();
                int newline = value.indexOf('\n');
                if (newline <= 0) {
                    Toast.makeText(this, "Format harus berisi ID penerbit pada baris pertama dan PEM setelahnya.", Toast.LENGTH_LONG).show();
                    return;
                }
                String publisher = value.substring(0, newline).trim();
                String pem = value.substring(newline + 1).trim() + "\n";
                String raw = nativeNASBridge.trustPublisher(publisher, pem);
                try {
                    JSONObject result = new JSONObject(raw);
                    new AlertDialog.Builder(this)
                        .setTitle(result.optBoolean("sukses") ? "Penerbit tepercaya ditambahkan" : "Kunci ditolak")
                        .setMessage(result.optString("pesan") + (result.has("sidikJariKunci") ? "\nSidik jari SHA-256: " + result.optString("sidikJariKunci") : ""))
                        .setPositiveButton("Tutup", (d, w) -> showShell("Aplikasi"))
                        .show();
                } catch (Exception error) {
                    Toast.makeText(this, "Respons trust store tidak valid: " + error.getMessage(), Toast.LENGTH_LONG).show();
                }
            }).show();
    }

    private void lihatPenerbitTepercaya() {
        try {
            JSONObject result = new JSONObject(nativeNASBridge.daftarPenerbitTepercaya());
            JSONArray publishers = result.optJSONArray("penerbit");
            StringBuilder text = new StringBuilder("Daftar penerbit yang dipercaya pada perangkat ini:");
            if (publishers != null) for (int i = 0; i < publishers.length(); i++) {
                JSONObject item = publishers.getJSONObject(i);
                text.append("\n\n").append(item.optString("idPenerbit"))
                    .append("\nSHA-256: ").append(item.optString("sidikJariKunci"));
            }
            if (publishers == null || publishers.length() == 0) text.append("\n\nBelum ada penerbit tepercaya.");
            new AlertDialog.Builder(this).setTitle("Penerbit tepercaya")
                .setMessage(text.toString()).setPositiveButton("Tutup", null).show();
        } catch (Exception error) {
            Toast.makeText(this, "Trust store gagal dibaca: " + error.getMessage(), Toast.LENGTH_LONG).show();
        }
    }

    private void dialogCabutPenerbitTepercaya() {
        EditText input = new EditText(this);
        input.setMinLines(3);
        input.setGravity(android.view.Gravity.TOP | android.view.Gravity.START);
        input.setHint("ID penerbit\nSidik jari SHA-256 (64 karakter)");
        new AlertDialog.Builder(this)
            .setTitle("Cabut penerbit tepercaya")
            .setMessage("Salin ID penerbit dan sidik jari SHA-256 dari daftar penerbit tepercaya. Pencabutan hanya berlaku pada perangkat ini dan akan menolak paket bertanda tangan dari kunci tersebut untuk pemasangan baru.")
            .setView(input)
            .setNegativeButton("Batal", null)
            .setPositiveButton("Cabut kepercayaan", (dialog, which) -> {
                String[] values = input.getText().toString().trim().split("\\r?\n", 2);
                if (values.length != 2) {
                    Toast.makeText(this, "Masukkan ID penerbit dan sidik jari pada dua baris.", Toast.LENGTH_LONG).show();
                    return;
                }
                String raw = nativeNASBridge.cabutPenerbitTepercaya(values[0].trim(), values[1].trim());
                try {
                    JSONObject result = new JSONObject(raw);
                    new AlertDialog.Builder(this)
                        .setTitle(result.optBoolean("sukses") ? "Kepercayaan dicabut" : "Pencabutan gagal")
                        .setMessage(result.optString("pesan"))
                        .setPositiveButton("Tutup", (d, w) -> showShell("Aplikasi"))
                        .show();
                } catch (Exception error) {
                    Toast.makeText(this, "Respons pencabutan tidak valid: " + error.getMessage(), Toast.LENGTH_LONG).show();
                }
            }).show();
    }

    private void dialogRotasiPenerbitTepercaya() {
        EditText input = new EditText(this);
        input.setMinLines(7);
        input.setGravity(android.view.Gravity.TOP | android.view.Gravity.START);
        input.setHint("Tempel JSON pernyataan rotasi yang ditandatangani kunci lama");
        new AlertDialog.Builder(this)
            .setTitle("Rotasi kunci penerbit")
            .setMessage("Pernyataan harus memuat ID penerbit, sidik jari kunci lama, PEM kunci baru, sidik jari kunci baru, dan tanda tangan Ed25519 kunci lama. Jangan menerima berkas rotasi dari sumber yang tidak tepercaya.")
            .setView(input)
            .setNegativeButton("Batal", null)
            .setPositiveButton("Verifikasi dan rotasi", (dialog, which) -> {
                String statement = input.getText().toString().trim();
                String raw = nativeNASBridge.rotasiPenerbitTepercaya(statement);
                try {
                    JSONObject result = new JSONObject(raw);
                    String detail = result.optString("pesan");
                    if (result.optBoolean("sukses")) {
                        detail += "\nSidik jari lama: " + result.optString("sidikJariKunciLama") +
                            "\nSidik jari baru: " + result.optString("sidikJariKunciBaru");
                    }
                    new AlertDialog.Builder(this)
                        .setTitle(result.optBoolean("sukses") ? "Rotasi kunci berhasil" : "Rotasi kunci ditolak")
                        .setMessage(detail)
                        .setPositiveButton("Tutup", (d, w) -> showShell("Aplikasi"))
                        .show();
                } catch (Exception error) {
                    Toast.makeText(this, "Pernyataan rotasi tidak valid: " + error.getMessage(), Toast.LENGTH_LONG).show();
                }
            }).show();
    }

    private void konfirmasiPasangNAS(String appId, String version) {
        JSONObject selected = null;
        try {
            JSONArray packages = new JSONObject(nativeNASBridge.bacaKatalog()).optJSONArray("paket");
            if (packages != null) for (int i = 0; i < packages.length(); i++) {
                JSONObject candidate = packages.getJSONObject(i);
                if (appId.equals(candidate.optString("id")) && version.equals(candidate.optString("versi"))) selected = candidate;
            }
        } catch (Exception ignored) { }
        final boolean trustedSigned = selected != null && selected.optBoolean("ditandatangani") && selected.optBoolean("tepercaya");
        final boolean unsigned = selected == null || !selected.optBoolean("ditandatangani");
        String warning = trustedSigned
            ? "Tanda tangan Ed25519 valid dan penerbit dipercaya pada perangkat ini."
            : "Paket ini tidak memiliki tanda tangan penerbit yang dipercaya. Instalasi akan ditolak jika tanda tangan ada tetapi tidak valid atau belum dipercaya.";
        new AlertDialog.Builder(this)
            .setTitle("Konfirmasi pemasangan NAS")
            .setMessage("Paket " + appId + " versi " + version + "\n\n" + warning + "\n\nPemasangan hanya menyalin dan memvalidasi berkas ke penyimpanan privat. Aplikasi TIDAK akan dijalankan. Lanjutkan?")
            .setNegativeButton("Batal", null)
            .setPositiveButton("Pasang", (dialog, which) -> {
                Toast.makeText(this, "Memasang paket NAS…", Toast.LENGTH_SHORT).show();
                new Thread(() -> {
                    String raw = nativeNASBridge.pasangPaket(appId, version, unsigned);
                    runOnUiThread(() -> {
                        try {
                            JSONObject result = new JSONObject(raw);
                            new AlertDialog.Builder(this)
                                .setTitle(result.optBoolean("sukses") ? "Pemasangan selesai" : "Pemasangan ditolak")
                                .setMessage(result.optString("pesan", "Tidak ada keterangan dari host NAS."))
                                .setPositiveButton("Tutup", (d, w) -> showShell("Aplikasi"))
                                .show();
                        } catch (Exception error) {
                            new AlertDialog.Builder(this).setTitle("Respons host tidak valid")
                                .setMessage(error.getMessage()).setPositiveButton("Tutup", null).show();
                        }
                    });
                }, "nusantara-nas-install").start();
            })
            .show();
    }

    private void pilihPaketNAS() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[] {
            "application/zip", "application/x-zip-compressed", "application/octet-stream"
        });
        startActivityForResult(intent, REQUEST_IMPORT_NAS);
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQUEST_IMPORT_NAS || resultCode != RESULT_OK || data == null) return;
        Uri uri = data.getData();
        if (uri == null) return;
        File destination = new File(nativeNASBridge.getCatalogDirectory(), "impor-" + UUID.randomUUID() + ".nas");
        try (InputStream input = getContentResolver().openInputStream(uri);
             FileOutputStream output = new FileOutputStream(destination)) {
            if (input == null) throw new IllegalStateException("Berkas sumber tidak dapat dibuka.");
            byte[] buffer = new byte[8192];
            long total = 0;
            int count;
            while ((count = input.read(buffer)) != -1) {
                total += count;
                if (total > MAX_NAS_IMPORT_BYTES) throw new IllegalArgumentException("Paket melebihi batas 257 MiB.");
                output.write(buffer, 0, count);
            }
            output.flush();
            Toast.makeText(this, "Paket disalin ke katalog. Buka kembali halaman untuk memvalidasi.", Toast.LENGTH_LONG).show();
            showShell("Aplikasi");
        } catch (Exception error) {
            destination.delete();
            Toast.makeText(this, "Impor paket gagal: " + error.getMessage(), Toast.LENGTH_LONG).show();
        }
    }

    private void renderInfo() {
        section("Tentang NUSANTARA Mobile", "Informasi build dan kemampuan aplikasi.");
        card(text("Versi aplikasi: 0.50.0\nPackage: id.nusantara.aplikasi\nAndroid minimum: API 24\nPenyimpanan: privat aplikasi", 14, TEXT, false));
        card(text("Tersedia: navigasi native, editor, simpan/buka .nusantara, terminal, dan interpreter resmi untuk eksekusi kode lokal terbatas.\nBelum tersedia: debugger interaktif dan integrasi API perangkat penuh.", 14, MUTED, false));
    }

    @Override protected void onDestroy() {
        if (runtimeWebView != null) {
            runtimeWebView.stopLoading();
            runtimeWebView.loadUrl("about:blank");
            runtimeWebView.destroy();
            runtimeWebView = null;
        }
        super.onDestroy();
    }

    @Override public void onBackPressed() {
        showShell("Beranda");
    }
}
