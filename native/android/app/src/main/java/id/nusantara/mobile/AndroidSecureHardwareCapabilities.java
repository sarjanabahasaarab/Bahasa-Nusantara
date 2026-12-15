package id.nusantara.mobile;

import android.content.Context;
import android.content.pm.PackageManager;
import android.os.Build;

/**
 * Reports advertised Android secure-hardware capabilities without treating
 * hardware-backed key storage as a monotonic counter.
 *
 * StrongBox feature discovery is informational only. Android does not expose
 * a general-purpose monotonic counter through this probe, so anti-rollback
 * readiness always remains false until a separately verified backend exists.
 */
final class AndroidSecureHardwareCapabilities {
    private AndroidSecureHardwareCapabilities() { }

    static final class Report {
        final boolean strongBoxFeatureAdvertised;
        final boolean monotonicCounterAvailable;
        final boolean antiRollbackReady;
        final String status;

        private Report(boolean strongBoxFeatureAdvertised, String status) {
            this.strongBoxFeatureAdvertised = strongBoxFeatureAdvertised;
            this.monotonicCounterAvailable = false;
            this.antiRollbackReady = false;
            this.status = status;
        }
    }

    static Report inspect(Context context) {
        if (context == null) {
            return unavailable("CONTEXT_UNAVAILABLE");
        }
        if (Build.VERSION.SDK_INT < 28) {
            return unavailable("STRONGBOX_DISCOVERY_UNSUPPORTED_BELOW_API_28");
        }
        try {
            boolean advertised = context.getPackageManager()
                .hasSystemFeature(PackageManager.FEATURE_STRONGBOX_KEYSTORE);
            return fromStrongBoxFeature(advertised);
        } catch (RuntimeException error) {
            return unavailable("CAPABILITY_QUERY_FAILED");
        }
    }

    static Report fromStrongBoxFeature(boolean advertised) {
        return new Report(advertised,
            advertised ? "STRONGBOX_FEATURE_ADVERTISED_COUNTER_UNAVAILABLE"
                       : "STRONGBOX_FEATURE_NOT_ADVERTISED_COUNTER_UNAVAILABLE");
    }

    private static Report unavailable(String status) {
        return new Report(false, status);
    }
}
