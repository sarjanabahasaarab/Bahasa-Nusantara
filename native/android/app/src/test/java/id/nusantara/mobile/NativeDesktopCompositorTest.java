package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;

import java.nio.ByteBuffer;
import org.junit.Test;

public final class NativeDesktopCompositorTest {
    @Test public void rejectsHeapBuffersBeforeNativeCall() {
        try {
            NativeDesktopCompositor.execute(ByteBuffer.allocate(16), 2, 2, 8,
                    NativeDesktopCompositor.PIXEL_FORMAT_A8R8G8B8,
                    ByteBuffer.allocateDirect(0), 0);
            throw new AssertionError("heap buffer harus ditolak");
        } catch (IllegalArgumentException expected) {
            assertFalse(expected.getMessage().isEmpty());
        }
    }

    @Test public void rejectsWireLengthMismatch() {
        try {
            NativeDesktopCompositor.execute(ByteBuffer.allocateDirect(16), 2, 2, 8,
                    NativeDesktopCompositor.PIXEL_FORMAT_A8R8G8B8,
                    ByteBuffer.allocateDirect(1), 0);
            throw new AssertionError("ukuran wire harus ditolak");
        } catch (IllegalArgumentException expected) {
            assertFalse(expected.getMessage().isEmpty());
        }
    }

    @Test public void executesEmptyDirectBatchWhenNativeLibraryIsPresent() {
        if (!NativeDesktopCompositor.isAvailable()) return;
        NativeDesktopCompositor.Result result = NativeDesktopCompositor.execute(
                ByteBuffer.allocateDirect(16), 2, 2, 8,
                NativeDesktopCompositor.PIXEL_FORMAT_A8R8G8B8,
                ByteBuffer.allocateDirect(0), 0);
        assertEquals(0, result.status);
        assertEquals(0, result.commandsProcessed);
        assertEquals(0, result.pixelsWritten);
    }
}
