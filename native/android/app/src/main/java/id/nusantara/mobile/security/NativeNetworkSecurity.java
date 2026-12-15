package id.nusantara.mobile.security;

import java.net.IDN;
import java.net.InetAddress;
import java.net.UnknownHostException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.TimeUnit;
import okhttp3.CertificatePinner;
import okhttp3.Dns;
import okio.ByteString;
import okhttp3.OkHttpClient;

/**
 * Applies exact-host DNS resolution and SHA-256 SPKI pins to an explicitly
 * configured OkHttp client. This is an app-scoped policy, not Android Private DNS.
 */
public final class NativeNetworkSecurity {
    private NativeNetworkSecurity() {}

    public static OkHttpClient createPinnedClient(String hostname, List<String> sha256Pins) {
        return createPinnedClient(hostname, sha256Pins, Dns.SYSTEM);
    }

    /**
     * Creates a client whose DNS resolver may resolve only the pinned hostname.
     * A custom resolver is useful for a trusted host-provided DNS implementation
     * and deterministic tests; it does not change device-wide DNS settings.
     */
    public static OkHttpClient createPinnedClient(
            String hostname, List<String> sha256Pins, Dns resolver) {
        if (hostname == null || hostname.trim().isEmpty()
                || sha256Pins == null || sha256Pins.isEmpty() || resolver == null) {
            throw new IllegalArgumentException("A hostname, resolver and at least one SPKI pin are required.");
        }
        final String host = canonicalHostname(hostname);
        CertificatePinner.Builder pins = new CertificatePinner.Builder();
        for (String pin : sha256Pins) {
            if (pin == null || !pin.matches("^sha256/[A-Za-z0-9+/]{43}=$")) {
                throw new IllegalArgumentException("SPKI pin must use sha256/<base64-32-byte-digest> format.");
            }
            byte[] digest;
            try {
                ByteString decoded = ByteString.decodeBase64(pin.substring("sha256/".length()));
                if (decoded == null) throw new IllegalArgumentException("SPKI pin is not valid Base64.");
                digest = decoded.toByteArray();
            } catch (IllegalArgumentException ex) {
                throw new IllegalArgumentException("SPKI pin is not valid Base64.", ex);
            }
            if (digest.length != 32) throw new IllegalArgumentException("SPKI SHA-256 digest must be exactly 32 bytes.");
            pins.add(host, pin);
        }

        Dns exactHostResolver = queriedHost -> {
            final String requested;
            try {
                requested = canonicalHostname(queriedHost);
            } catch (IllegalArgumentException ex) {
                UnknownHostException failure = new UnknownHostException("Invalid DNS hostname.");
                failure.initCause(ex);
                throw failure;
            }
            if (!host.equals(requested)) {
                throw new UnknownHostException("DNS lookup is outside the configured exact-host policy.");
            }
            List<InetAddress> addresses = resolver.lookup(host);
            if (addresses == null || addresses.isEmpty()) {
                throw new UnknownHostException("The configured DNS resolver returned no addresses.");
            }
            return Collections.unmodifiableList(new ArrayList<>(addresses));
        };

        return new OkHttpClient.Builder()
            .dns(exactHostResolver)
            .certificatePinner(pins.build())
            .connectTimeout(15, TimeUnit.SECONDS)
            .readTimeout(30, TimeUnit.SECONDS)
            .writeTimeout(30, TimeUnit.SECONDS)
            .build();
    }

    private static String canonicalHostname(String hostname) {
        if (hostname == null || hostname.trim().isEmpty()) {
            throw new IllegalArgumentException("A non-empty DNS hostname is required.");
        }
        final String host;
        try {
            host = IDN.toASCII(hostname.trim(), IDN.USE_STD3_ASCII_RULES)
                .toLowerCase(java.util.Locale.ROOT);
        } catch (IllegalArgumentException ex) {
            throw new IllegalArgumentException("Invalid DNS hostname.", ex);
        }
        if (host.endsWith(".") || host.contains("/") || host.contains(":")
                || host.contains("*") || host.length() > 253) {
            throw new IllegalArgumentException("Only exact DNS hostnames are accepted.");
        }
        return host;
    }
}
