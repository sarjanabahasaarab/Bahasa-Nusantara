package id.nusantara.mobile;

import org.junit.Test;
import static org.junit.Assert.*;

public final class AndroidWebSocketOutboxStoreTest {
    private AndroidWebSocketOutboxStore.Record record(String user, String id, int attempts) {
        return new AndroidWebSocketOutboxStore.Record(
            user, id, "pesan_baru", "ruang-utama", "{\"teks\":\"halo\"}", 1800000000000L, attempts);
    }

    @Test public void acceptsValidRecord() {
        AndroidWebSocketOutboxStore.validasi(record("akun-a", "msg-1", 0));
    }

    @Test public void rejectsEmptyIdentity() {
        try {
            AndroidWebSocketOutboxStore.validasi(record(" ", "msg-1", 0));
            fail("Identitas kosong harus ditolak");
        } catch (IllegalArgumentException expected) {
            assertTrue(expected.getMessage().contains("Identitas"));
        }
    }

    @Test public void rejectsNegativeAttempts() {
        try {
            AndroidWebSocketOutboxStore.validasi(record("akun-a", "msg-1", -1));
            fail("Percobaan negatif harus ditolak");
        } catch (IllegalArgumentException expected) {
            assertTrue(expected.getMessage().contains("Waktu"));
        }
    }

    @Test public void rejectsInvalidJsonPayload() {
        try {
            AndroidWebSocketOutboxStore.validasi(new AndroidWebSocketOutboxStore.Record(
                "akun-a", "msg-1", "pesan_baru", "ruang-utama", "{rusak", 1L, 0));
            fail("JSON rusak harus ditolak");
        } catch (IllegalArgumentException expected) {
            assertTrue(expected.getMessage().contains("JSON"));
        }
    }

    @Test public void rejectsPayloadAboveOneMiB() {
        StringBuilder payload = new StringBuilder("\"");
        for (int i = 0; i < 1024 * 1024; i++) payload.append('a');
        payload.append("\"");
        try {
            AndroidWebSocketOutboxStore.validasi(new AndroidWebSocketOutboxStore.Record(
                "akun-a", "msg-1", "pesan_baru", "ruang-utama", payload.toString(), 1L, 0));
            fail("Payload terlalu besar harus ditolak");
        } catch (IllegalArgumentException expected) {
            assertTrue(expected.getMessage().contains("Payload"));
        }
    }

    @Test public void acceptsRetryWithSameImmutableContent() {
        AndroidWebSocketOutboxStore.Record original = record("akun-a", "msg-1", 0);
        assertTrue(AndroidWebSocketOutboxStore.kontenSama(
            original, "pesan_baru", "ruang-utama", "{\"teks\":\"halo\"}", 1800000000000L));
    }

    @Test public void ignoresAttemptCounterWhenComparingRetryContent() {
        AndroidWebSocketOutboxStore.Record retry = record("akun-a", "msg-1", 3);
        assertTrue(AndroidWebSocketOutboxStore.kontenSama(
            retry, "pesan_baru", "ruang-utama", "{\"teks\":\"halo\"}", 1800000000000L));
    }

    @Test public void rejectsReusedMessageIdWithDifferentPayload() {
        assertFalse(AndroidWebSocketOutboxStore.kontenSama(
            record("akun-a", "msg-1", 0), "pesan_baru", "ruang-utama",
            "{\"teks\":\"berubah\"}", 1800000000000L));
    }

    @Test public void rejectsReusedMessageIdWithDifferentEventOrTimestamp() {
        AndroidWebSocketOutboxStore.Record original = record("akun-a", "msg-1", 0);
        assertFalse(AndroidWebSocketOutboxStore.kontenSama(
            original, "pesan_dihapus", "ruang-utama", "{\"teks\":\"halo\"}", 1800000000000L));
        assertFalse(AndroidWebSocketOutboxStore.kontenSama(
            original, "pesan_baru", "ruang-utama", "{\"teks\":\"halo\"}", 1800000000001L));
    }


    @Test public void retryAttemptCountNeverMovesBackward() {
        assertEquals(5, AndroidWebSocketOutboxStore.attemptsMonoton(5, 2));
        assertEquals(5, AndroidWebSocketOutboxStore.attemptsMonoton(2, 5));
        assertEquals(5, AndroidWebSocketOutboxStore.attemptsMonoton(5, 5));
    }

    @Test public void firstAttemptCountIsPreserved() {
        assertEquals(0, AndroidWebSocketOutboxStore.attemptsMonoton(0, 0));
        assertEquals(1, AndroidWebSocketOutboxStore.attemptsMonoton(1, 0));
    }
}
