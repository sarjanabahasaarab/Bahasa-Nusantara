package id.nusantara.mobile.security;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.fail;

import java.net.InetAddress;
import java.net.UnknownHostException;
import java.util.Collections;
import java.util.Base64;
import java.util.concurrent.atomic.AtomicInteger;
import okhttp3.Dns;
import okhttp3.OkHttpClient;
import org.junit.Test;

public final class NativeNetworkSecurityTest {
    private static String validPin() {
        return "sha256/" + Base64.getEncoder().encodeToString(new byte[32]);
    }

    @Test public void createsClientForExactHostnameAndValidSpkiPin() {
        OkHttpClient client = NativeNetworkSecurity.createPinnedClient(
            "api.example.com", Collections.singletonList(validPin()));
        assertNotNull(client.certificatePinner());
        assertNotNull(client.dns());
    }

    @Test public void rejectsEmptyPinList() {
        try {
            NativeNetworkSecurity.createPinnedClient("api.example.com", Collections.<String>emptyList());
            fail("Empty pins must be rejected.");
        } catch (IllegalArgumentException expected) { }
    }

    @Test public void rejectsMalformedPin() {
        try {
            NativeNetworkSecurity.createPinnedClient("api.example.com", Collections.singletonList("sha256/not-a-pin"));
            fail("Malformed pins must be rejected.");
        } catch (IllegalArgumentException expected) { }
    }

    @Test public void rejectsWildcardAndPortInHostname() {
        for (String host : new String[] {"*.example.com", "api.example.com:443"}) {
            try {
                NativeNetworkSecurity.createPinnedClient(host, Collections.singletonList(validPin()));
                fail("Non-exact host must be rejected: " + host);
            } catch (IllegalArgumentException expected) { }
        }
    }

    @Test public void dnsResolverOnlyResolvesConfiguredExactHostname() throws Exception {
        AtomicInteger calls = new AtomicInteger();
        Dns resolver = hostname -> {
            calls.incrementAndGet();
            assertEquals("api.example.com", hostname);
            return Collections.singletonList(InetAddress.getByAddress(new byte[] {127, 0, 0, 1}));
        };
        OkHttpClient client = NativeNetworkSecurity.createPinnedClient(
            "API.EXAMPLE.COM", Collections.singletonList(validPin()), resolver);

        assertEquals(1, client.dns().lookup("api.example.com").size());
        assertEquals(1, calls.get());
        try {
            client.dns().lookup("other.example.com");
            fail("A different hostname must be rejected before DNS resolution.");
        } catch (UnknownHostException expected) { }
        assertEquals("The delegate must not receive the rejected hostname.", 1, calls.get());
    }

    @Test public void dnsResolverRejectsEmptyAddressResults() {
        OkHttpClient client = NativeNetworkSecurity.createPinnedClient(
            "api.example.com", Collections.singletonList(validPin()), hostname -> Collections.emptyList());
        try {
            client.dns().lookup("api.example.com");
            fail("Empty DNS results must fail closed.");
        } catch (UnknownHostException expected) { }
    }

    @Test public void rejectsMissingResolver() {
        try {
            NativeNetworkSecurity.createPinnedClient(
                "api.example.com", Collections.singletonList(validPin()), null);
            fail("A null resolver must be rejected.");
        } catch (IllegalArgumentException expected) { }
    }
}
