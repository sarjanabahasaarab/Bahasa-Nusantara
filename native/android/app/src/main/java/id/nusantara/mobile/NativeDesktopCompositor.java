package id.nusantara.mobile;

import java.nio.ByteBuffer;

/** Optional ARM64 JNI adapter for the native desktop compositor. */
public final class NativeDesktopCompositor {
    public static final int ABI_VERSION = 1;
    public static final int PIXEL_FORMAT_A8R8G8B8 = 1;
    public static final int PIXEL_FORMAT_X8R8G8B8 = 2;
    public static final int PIXEL_FORMAT_A8B8G8R8 = 3;
    public static final int PIXEL_FORMAT_X8B8G8R8 = 4;
    public static final int MAX_COMMANDS = 4096;

    private static final boolean AVAILABLE;
    static {
        boolean loaded;
        try {
            System.loadLibrary("nusantara_desktop_jni");
            loaded = nativeAbiVersion() == ABI_VERSION;
        } catch (LinkageError error) {
            loaded = false;
        }
        AVAILABLE = loaded;
    }

    private NativeDesktopCompositor() { }
    public static boolean isAvailable() { return AVAILABLE; }

    /**
     * Executes little-endian 24-byte wire records against a direct pixel buffer.
     * Buffers are borrowed synchronously and never retained by native code.
     */
    public static Result execute(ByteBuffer pixels, int width, int height,
            int strideBytes, int pixelFormat, ByteBuffer wire, int commandCount) {
        if (pixels == null || wire == null || !pixels.isDirect() || !wire.isDirect())
            throw new IllegalArgumentException("Buffer piksel dan wire harus DirectByteBuffer");
        if (pixels.isReadOnly()) throw new IllegalArgumentException("Buffer piksel harus dapat ditulis");
        if (width <= 0 || height <= 0 || strideBytes <= 0)
            throw new IllegalArgumentException("Dimensi dan stride harus positif");
        if (pixelFormat < PIXEL_FORMAT_A8R8G8B8 || pixelFormat > PIXEL_FORMAT_X8B8G8R8)
            throw new IllegalArgumentException("Format piksel tidak didukung");
        if (commandCount < 0 || commandCount > MAX_COMMANDS)
            throw new IllegalArgumentException("Jumlah perintah di luar batas");
        long expected = (long) commandCount * 24L;
        if (wire.remaining() != expected)
            throw new IllegalArgumentException("Panjang wire harus tepat 24 byte per perintah");
        if (!AVAILABLE) throw new UnsupportedOperationException("Native compositor JNI tidak tersedia untuk ABI perangkat ini");
        int[] values = nativeExecute(pixels.slice(), width, height, strideBytes,
                pixelFormat, wire.slice(), commandCount);
        if (values == null || values.length != 3)
            throw new IllegalStateException("Respons JNI tidak valid");
        return new Result(values[0], values[1], values[2]);
    }

    private static native int nativeAbiVersion();
    private static native int[] nativeExecute(ByteBuffer pixels, int width,
            int height, int strideBytes, int pixelFormat, ByteBuffer wire,
            int commandCount);

    public static final class Result {
        public final int status;
        public final int commandsProcessed;
        public final int pixelsWritten;
        Result(int status, int commandsProcessed, int pixelsWritten) {
            this.status = status;
            this.commandsProcessed = commandsProcessed;
            this.pixelsWritten = pixelsWritten;
        }
        public boolean isSuccess() { return status == 0; }
    }
}
