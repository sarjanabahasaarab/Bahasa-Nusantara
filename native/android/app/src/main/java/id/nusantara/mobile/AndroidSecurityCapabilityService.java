package id.nusantara.mobile;

import org.json.JSONObject;

/**
 * Read-only aggregation of Android security capability signals.
 *
 * This service does not authorize package installation, root-key rotation, or
 * trust decisions. A readable counter is not proof that its storage is
 * rollback-resistant; production anti-rollback readiness remains false until
 * a separately audited hardware provider and verification path exist.
 */
final class AndroidSecurityCapabilityService {
    private AndroidSecurityCapabilityService() { }

    static final class Report {
        final boolean strongBoxFeatureAdvertised;
        final boolean counterReadSuccessful;
        final long observedGeneration;
        final String counterStatus;
        final boolean antiRollbackReady;
        final String status;

        private Report(
                boolean strongBoxFeatureAdvertised,
                boolean counterReadSuccessful,
                long observedGeneration,
                String counterStatus) {
            this.strongBoxFeatureAdvertised = strongBoxFeatureAdvertised;
            this.counterReadSuccessful = counterReadSuccessful;
            this.observedGeneration = observedGeneration;
            this.counterStatus = counterStatus;
            // Never infer hardware anti-rollback from feature discovery or a read alone.
            this.antiRollbackReady = false;
            this.status = "INVENTORY_ONLY_ANTI_ROLLBACK_NOT_VERIFIED";
        }
    }

    static JSONObject toJson(Report report) throws Exception {
        if (report == null) throw new IllegalArgumentException("Laporan keamanan tidak tersedia.");
        JSONObject result = new JSONObject();
        result.put("sukses", true);
        result.put("strongBoxFeatureAdvertised", report.strongBoxFeatureAdvertised);
        result.put("counterReadSuccessful", report.counterReadSuccessful);
        result.put("observedGeneration", report.counterReadSuccessful
            ? report.observedGeneration : JSONObject.NULL);
        result.put("counterStatus", report.counterStatus);
        result.put("antiRollbackReady", false);
        result.put("status", report.status);
        return result;
    }

    static Report inspect(android.content.Context context, RootGenerationCounter counter) {
        return summarize(AndroidSecureHardwareCapabilities.inspect(context), counter);
    }

    static Report summarize(
            AndroidSecureHardwareCapabilities.Report hardware,
            RootGenerationCounter counter) {
        boolean strongBox = hardware != null && hardware.strongBoxFeatureAdvertised;
        if (counter == null) {
            return new Report(strongBox, false, -1L, RootGenerationCounter.Status.UNAVAILABLE.name());
        }

        try {
            RootGenerationCounter.ReadResult result = counter.read();
            if (result == null || result.status == null) {
                return new Report(strongBox, false, -1L, RootGenerationCounter.Status.IO_ERROR.name());
            }
            if (!result.isSuccess()) {
                return new Report(strongBox, false, -1L, result.status.name());
            }
            if (result.generation < 0) {
                return new Report(strongBox, false, -1L, RootGenerationCounter.Status.INVALID_GENERATION.name());
            }
            return new Report(strongBox, true, result.generation, result.status.name());
        } catch (RuntimeException error) {
            return new Report(strongBox, false, -1L, RootGenerationCounter.Status.IO_ERROR.name());
        }
    }
}
