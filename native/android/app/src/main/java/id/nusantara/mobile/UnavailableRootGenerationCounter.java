package id.nusantara.mobile;

/**
 * Safe default until a verified hardware/firmware counter provider is wired in.
 * It deliberately never persists a generation in ordinary application files.
 */
final class UnavailableRootGenerationCounter implements RootGenerationCounter {
    @Override
    public ReadResult read() {
        return ReadResult.failure(Status.UNAVAILABLE);
    }

    @Override
    public AdvanceResult compareAndAdvance(long expectedGeneration, long nextGeneration) {
        if (expectedGeneration < 0 || nextGeneration <= expectedGeneration) {
            return AdvanceResult.failure(Status.INVALID_GENERATION);
        }
        return AdvanceResult.failure(Status.UNAVAILABLE);
    }
}
