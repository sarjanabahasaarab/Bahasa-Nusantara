package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

/** Confirms discovery never upgrades StrongBox presence into counter readiness. */
public final class AndroidSecureHardwareCapabilitiesTest {
    @Test public void advertisedStrongBoxDoesNotClaimMonotonicCounter() {
        AndroidSecureHardwareCapabilities.Report report =
            AndroidSecureHardwareCapabilities.fromStrongBoxFeature(true);

        assertTrue(report.strongBoxFeatureAdvertised);
        assertFalse(report.monotonicCounterAvailable);
        assertFalse(report.antiRollbackReady);
        assertEquals("STRONGBOX_FEATURE_ADVERTISED_COUNTER_UNAVAILABLE", report.status);
    }

    @Test public void missingStrongBoxFailsClosed() {
        AndroidSecureHardwareCapabilities.Report report =
            AndroidSecureHardwareCapabilities.fromStrongBoxFeature(false);

        assertFalse(report.strongBoxFeatureAdvertised);
        assertFalse(report.monotonicCounterAvailable);
        assertFalse(report.antiRollbackReady);
        assertEquals("STRONGBOX_FEATURE_NOT_ADVERTISED_COUNTER_UNAVAILABLE", report.status);
    }
}
