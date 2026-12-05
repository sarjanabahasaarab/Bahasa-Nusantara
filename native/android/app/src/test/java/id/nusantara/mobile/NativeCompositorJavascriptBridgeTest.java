package id.nusantara.mobile;

import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

public final class NativeCompositorJavascriptBridgeTest {
    @Test public void acceptsPixelCountAtFourMegapixelLimit() {
        assertTrue(NativeCompositorJavascriptBridge.isBitmapPixelCountWithinLimit(2048, 2048));
        assertTrue(NativeCompositorJavascriptBridge.isBitmapPixelCountWithinLimit(4096, 1024));
    }

    @Test public void rejectsPixelCountAboveFourMegapixels() {
        assertFalse(NativeCompositorJavascriptBridge.isBitmapPixelCountWithinLimit(4096, 1025));
        assertFalse(NativeCompositorJavascriptBridge.isBitmapPixelCountWithinLimit(4096, 4096));
    }

    @Test public void rejectsNonPositiveAndOverflowDimensions() {
        assertFalse(NativeCompositorJavascriptBridge.isBitmapPixelCountWithinLimit(0, 10));
        assertFalse(NativeCompositorJavascriptBridge.isBitmapPixelCountWithinLimit(-1, 10));
        assertFalse(NativeCompositorJavascriptBridge.isBitmapPixelCountWithinLimit(Integer.MAX_VALUE, Integer.MAX_VALUE));
    }
}
