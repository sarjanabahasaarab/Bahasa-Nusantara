package id.nusantara.mobile;

import android.graphics.Bitmap;
import android.util.Base64;
import android.webkit.JavascriptInterface;
import org.json.JSONObject;
import java.nio.ByteBuffer;

/** Bounded WebView bridge for the bundled local NUSANTARA runtime. */
public final class NativeCompositorJavascriptBridge {
    private static final int MAX_WIDTH = 4096, MAX_HEIGHT = 4096;
    private static final long MAX_PIXEL_BYTES = 16L * 1024L * 1024L;
    // Bound the extra int[] and Bitmap allocations, not only the direct pixel buffer.
    private static final long MAX_BITMAP_PIXELS = 4L * 1024L * 1024L;
    private static final int MAX_WIRE_BYTES = NativeDesktopCompositor.MAX_COMMANDS * 24;
    private final MainActivity activity;

    NativeCompositorJavascriptBridge(MainActivity activity) { this.activity = activity; }

    static boolean isBitmapPixelCountWithinLimit(int width, int height) {
        if (width <= 0 || height <= 0) return false;
        long pixels = (long) width * (long) height;
        return pixels <= MAX_BITMAP_PIXELS;
    }

    @JavascriptInterface
    public boolean isAvailable() { return NativeDesktopCompositor.isAvailable(); }

    @JavascriptInterface
    public String executeWireBatch(String wireBase64, int width, int height,
            int strideBytes, int pixelFormat) {
        JSONObject response = new JSONObject();
        try {
            if (wireBase64 == null || wireBase64.length() > ((MAX_WIRE_BYTES + 2L) / 3L) * 4L + 8L)
                throw new IllegalArgumentException("Ukuran wire melebihi batas.");
            if (width <= 0 || width > MAX_WIDTH || height <= 0 || height > MAX_HEIGHT)
                throw new IllegalArgumentException("Dimensi layar di luar batas.");
            if (strideBytes < width * 4L || strideBytes > width * 4L + 4096L)
                throw new IllegalArgumentException("Stride tidak valid.");
            if (!isBitmapPixelCountWithinLimit(width, height))
                throw new IllegalArgumentException("Jumlah piksel melebihi batas aman 4 megapiksel.");
            long pixelBytes = (long) strideBytes * height;
            if (pixelBytes <= 0 || pixelBytes > MAX_PIXEL_BYTES)
                throw new IllegalArgumentException("Buffer piksel melebihi batas 16 MiB.");
            byte[] wireBytes = Base64.decode(wireBase64, Base64.DEFAULT);
            if (wireBytes.length > MAX_WIRE_BYTES || wireBytes.length % 24 != 0)
                throw new IllegalArgumentException("Panjang wire harus kelipatan 24 byte dan maksimal 4096 perintah.");

            ByteBuffer pixels = ByteBuffer.allocateDirect((int) pixelBytes);
            ByteBuffer wire = ByteBuffer.allocateDirect(wireBytes.length);
            wire.put(wireBytes).flip();
            NativeDesktopCompositor.Result result = NativeDesktopCompositor.execute(
                    pixels, width, height, strideBytes, pixelFormat, wire, wireBytes.length / 24);
            if (!result.isSuccess())
                throw new IllegalStateException("JNI menolak batch dengan status " + result.status);

            int[] argb = new int[width * height];
            boolean bgr = pixelFormat == NativeDesktopCompositor.PIXEL_FORMAT_A8R8G8B8 ||
                    pixelFormat == NativeDesktopCompositor.PIXEL_FORMAT_X8R8G8B8;
            boolean opaque = pixelFormat == NativeDesktopCompositor.PIXEL_FORMAT_X8R8G8B8 ||
                    pixelFormat == NativeDesktopCompositor.PIXEL_FORMAT_X8B8G8R8;
            for (int y = 0; y < height; y++) {
                int row = y * strideBytes;
                for (int x = 0; x < width; x++) {
                    int offset = row + x * 4;
                    int c0 = pixels.get(offset) & 255;
                    int green = pixels.get(offset + 1) & 255;
                    int c2 = pixels.get(offset + 2) & 255;
                    int alpha = opaque ? 255 : pixels.get(offset + 3) & 255;
                    int red = bgr ? c2 : c0;
                    int blue = bgr ? c0 : c2;
                    argb[y * width + x] = (alpha << 24) | (red << 16) | (green << 8) | blue;
                }
            }
            Bitmap bitmap = Bitmap.createBitmap(argb, width, height, Bitmap.Config.ARGB_8888);
            activity.presentNativeCompositorFrame(bitmap);
            response.put("berhasil", true);
            response.put("status", result.status);
            response.put("perintahDiproses", result.commandsProcessed);
            response.put("pikselDitulis", result.pixelsWritten);
            response.put("lebar", width);
            response.put("tinggi", height);
        } catch (Exception error) {
            try {
                response.put("berhasil", false);
                response.put("galat", error.getMessage() == null ? "Kesalahan native compositor." : error.getMessage());
            } catch (Exception ignored) { }
        }
        return response.toString();
    }
}
