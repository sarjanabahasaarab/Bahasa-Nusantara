package id.nusantara.mobile;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

/** Contract tests use an in-memory fake; they do not certify hardware anti-rollback. */
public final class RootGenerationCounterTest {
    private static final class InMemoryCounter implements RootGenerationCounter {
        private long generation;

        InMemoryCounter(long initialGeneration) {
            generation = initialGeneration;
        }

        @Override public synchronized ReadResult read() {
            return ReadResult.success(generation);
        }

        @Override public synchronized AdvanceResult compareAndAdvance(long expected, long next) {
            if (expected < 0 || next <= expected) {
                return AdvanceResult.failure(Status.INVALID_GENERATION);
            }
            if (generation != expected) {
                return AdvanceResult.failure(Status.CONFLICT);
            }
            generation = next;
            return AdvanceResult.success(generation);
        }
    }

    @Test public void unavailableProviderFailsClosed() {
        RootGenerationCounter counter = new UnavailableRootGenerationCounter();
        assertEquals(RootGenerationCounter.Status.UNAVAILABLE, counter.read().status);
        assertFalse(counter.read().isSuccess());
        assertEquals(RootGenerationCounter.Status.UNAVAILABLE,
            counter.compareAndAdvance(4L, 5L).status);
    }

    @Test public void rejectsInvalidGenerationWithoutChangingState() {
        InMemoryCounter counter = new InMemoryCounter(7L);
        assertEquals(RootGenerationCounter.Status.INVALID_GENERATION,
            counter.compareAndAdvance(7L, 7L).status);
        assertEquals(RootGenerationCounter.Status.INVALID_GENERATION,
            counter.compareAndAdvance(-1L, 8L).status);
        assertEquals(7L, counter.read().generation);
    }

    @Test public void compareAndAdvanceRejectsStaleExpectedGeneration() {
        InMemoryCounter counter = new InMemoryCounter(9L);
        assertEquals(RootGenerationCounter.Status.CONFLICT,
            counter.compareAndAdvance(8L, 10L).status);
        assertEquals(9L, counter.read().generation);
    }

    @Test public void successfulAdvanceIsStrictlyMonotonic() {
        InMemoryCounter counter = new InMemoryCounter(2L);
        RootGenerationCounter.AdvanceResult result = counter.compareAndAdvance(2L, 5L);
        assertTrue(result.isSuccess());
        assertEquals(5L, result.generation);
        assertEquals(5L, counter.read().generation);
    }

    @Test public void onlyOneConcurrentAdvanceCanWinFromSameGeneration() throws Exception {
        final InMemoryCounter counter = new InMemoryCounter(11L);
        final RootGenerationCounter.AdvanceResult[] results =
            new RootGenerationCounter.AdvanceResult[2];
        Thread first = new Thread(() -> results[0] = counter.compareAndAdvance(11L, 12L));
        Thread second = new Thread(() -> results[1] = counter.compareAndAdvance(11L, 13L));
        first.start();
        second.start();
        first.join();
        second.join();

        int successes = (results[0].isSuccess() ? 1 : 0) + (results[1].isSuccess() ? 1 : 0);
        int conflicts = (results[0].status == RootGenerationCounter.Status.CONFLICT ? 1 : 0)
            + (results[1].status == RootGenerationCounter.Status.CONFLICT ? 1 : 0);
        assertEquals(1, successes);
        assertEquals(1, conflicts);
        assertTrue(counter.read().generation > 11L);
    }
}
