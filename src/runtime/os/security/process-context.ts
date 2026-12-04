/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Adapter identitas proses aktif untuk scheduler runtime TypeScript.
 * Untuk kernel native, provider harus diganti dengan accessor CPU-local tepercaya.
 */
import type { ProcessID } from '../process/types.js';
import type { KernelScheduler } from '../scheduler/kernel-scheduler.js';

export function buatPenyediaPidAktifDariScheduler(
  scheduler: KernelScheduler,
): () => ProcessID | null {
  return () => {
    const thread = scheduler.getCurrentThread();
    if (!thread || thread.state !== 'RUNNING') return null;
    return thread.pid;
  };
}
