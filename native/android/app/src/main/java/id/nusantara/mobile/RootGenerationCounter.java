package id.nusantara.mobile;

/**
 * Contract for a platform-backed, rollback-resistant root generation counter.
 *
 * Implementations used for production trust decisions MUST store state outside
 * ordinary app-controlled files and provide an atomic compare-and-advance.
 * This interface alone does not provide hardware anti-rollback protection.
 */
interface RootGenerationCounter {
    enum Status {
        OK,
        UNAVAILABLE,
        IO_ERROR,
        INVALID_GENERATION,
        CONFLICT
    }

    final class ReadResult {
        final Status status;
        final long generation;

        private ReadResult(Status status, long generation) {
            this.status = status;
            this.generation = generation;
        }

        static ReadResult success(long generation) {
            if (generation < 0) throw new IllegalArgumentException("Generasi tidak boleh negatif.");
            return new ReadResult(Status.OK, generation);
        }

        static ReadResult failure(Status status) {
            if (status == null || status == Status.OK) {
                throw new IllegalArgumentException("Status kegagalan tidak valid.");
            }
            return new ReadResult(status, -1L);
        }

        boolean isSuccess() { return status == Status.OK; }
    }

    final class AdvanceResult {
        final Status status;
        final long generation;

        private AdvanceResult(Status status, long generation) {
            this.status = status;
            this.generation = generation;
        }

        static AdvanceResult success(long generation) {
            if (generation < 0) throw new IllegalArgumentException("Generasi tidak boleh negatif.");
            return new AdvanceResult(Status.OK, generation);
        }

        static AdvanceResult failure(Status status) {
            if (status == null || status == Status.OK) {
                throw new IllegalArgumentException("Status kegagalan tidak valid.");
            }
            return new AdvanceResult(status, -1L);
        }

        boolean isSuccess() { return status == Status.OK; }
    }

    /** Read the authoritative generation; never substitute a file-based value. */
    ReadResult read();

    /**
     * Atomically advance from expectedGeneration to nextGeneration.
     * A stale expected value must return CONFLICT without changing state.
     */
    AdvanceResult compareAndAdvance(long expectedGeneration, long nextGeneration);
}
