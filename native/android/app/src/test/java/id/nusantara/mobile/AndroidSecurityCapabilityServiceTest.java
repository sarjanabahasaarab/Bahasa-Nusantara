package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

/** Tests that the read-only service never converts observations into trust. */
public final class AndroidSecurityCapabilityServiceTest {
    private static final class Counter implements RootGenerationCounter {
        private final ReadResult result;
        Counter(ReadResult result) { this.result = result; }
        @Override public ReadResult read() { return result; }
        @Override public AdvanceResult compareAndAdvance(long expected, long next) {
            return AdvanceResult.failure(Status.UNAVAILABLE);
        }
    }

    @Test public void missingCounterIsReportedUnavailable() {
        AndroidSecurityCapabilityService.Report report =
            AndroidSecurityCapabilityService.summarize(
                AndroidSecureHardwareCapabilities.fromStrongBoxFeature(true), null);

        assertTrue(report.strongBoxFeatureAdvertised);
        assertFalse(report.counterReadSuccessful);
        assertEquals(-1L, report.observedGeneration);
        assertEquals("UNAVAILABLE", report.counterStatus);
        assertFalse(report.antiRollbackReady);
    }

    @Test public void successfulReadDoesNotProveAntiRollback() {
        AndroidSecurityCapabilityService.Report report =
            AndroidSecurityCapabilityService.summarize(
                AndroidSecureHardwareCapabilities.fromStrongBoxFeature(true),
                new Counter(RootGenerationCounter.ReadResult.success(7L)));

        assertTrue(report.counterReadSuccessful);
        assertEquals(7L, report.observedGeneration);
        assertEquals("OK", report.counterStatus);
        assertFalse(report.antiRollbackReady);
    }

    @Test public void failedReadDoesNotExposeGeneration() {
        AndroidSecurityCapabilityService.Report report =
            AndroidSecurityCapabilityService.summarize(
                AndroidSecureHardwareCapabilities.fromStrongBoxFeature(false),
                new Counter(RootGenerationCounter.ReadResult.failure(
                    RootGenerationCounter.Status.IO_ERROR)));

        assertFalse(report.strongBoxFeatureAdvertised);
        assertFalse(report.counterReadSuccessful);
        assertEquals(-1L, report.observedGeneration);
        assertEquals("IO_ERROR", report.counterStatus);
        assertFalse(report.antiRollbackReady);
    }

    @Test public void providerExceptionFailsClosed() {
        RootGenerationCounter broken = new Counter(null) {
            @Override public ReadResult read() { throw new IllegalStateException("provider failure"); }
        };
        AndroidSecurityCapabilityService.Report report =
            AndroidSecurityCapabilityService.summarize(
                AndroidSecureHardwareCapabilities.fromStrongBoxFeature(true), broken);

        assertFalse(report.counterReadSuccessful);
        assertEquals("IO_ERROR", report.counterStatus);
        assertFalse(report.antiRollbackReady);
    }
}
