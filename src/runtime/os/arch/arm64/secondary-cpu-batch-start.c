/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-batch-start.h"

nusantara_arm64_secondary_batch_start_status_t
nusantara_arm64_secondary_cpu_batch_start(
    const nusantara_arm64_secondary_cpu_start_request_t *requests,
    size_t count, nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    uint32_t poll_limit, size_t *accepted_count, size_t *online_count,
    size_t *failed_index)
{
    if (accepted_count != 0)
        *accepted_count = 0u;
    if (online_count != 0)
        *online_count = 0u;
    if (failed_index != 0)
        *failed_index = SIZE_MAX;

    if (requests == 0 || count == 0u || transport == 0 ||
        poll_limit == 0u || accepted_count == 0 || online_count == 0 ||
        failed_index == 0 ||
        (conduit != NUSANTARA_ARM64_PSCI_CONDUIT_HVC &&
         conduit != NUSANTARA_ARM64_PSCI_CONDUIT_SMC))
        return NUSANTARA_ARM64_SECONDARY_BATCH_START_INVALID_ARGUMENT;

    /* Whole-batch preflight: no firmware call is made until every item passes. */
    for (size_t i = 0u; i < count; ++i) {
        const nusantara_arm64_secondary_cpu_start_request_t *r = &requests[i];
        if (r->boot == 0 || r->descriptor_phys == 0u ||
            r->entry_phys == 0u || (r->descriptor_phys & 63u) != 0u ||
            (r->entry_phys & 3u) != 0u || r->publish == 0 ||
            nusantara_arm64_secondary_get_state(r->boot) !=
                NUSANTARA_ARM64_SECONDARY_PREPARED ||
            r->boot->target_mpidr == UINT64_MAX)
            return NUSANTARA_ARM64_SECONDARY_BATCH_START_INVALID_REQUEST;

        for (size_t j = 0u; j < i; ++j) {
            if (r->boot->target_mpidr ==
                    requests[j].boot->target_mpidr ||
                r->descriptor_phys == requests[j].descriptor_phys ||
                r->boot == requests[j].boot ||
                r->boot->percpu == requests[j].boot->percpu)
                return NUSANTARA_ARM64_SECONDARY_BATCH_START_DUPLICATE_RESOURCE;
        }
    }

    for (size_t i = 0u; i < count; ++i) {
        const nusantara_arm64_secondary_cpu_start_request_t *r = &requests[i];
        int64_t psci_result = INT64_MIN;
        const nusantara_arm64_secondary_start_wait_status_t result =
            nusantara_arm64_secondary_start_and_wait_with_transport(
                r->boot, r->descriptor_phys, r->entry_phys, conduit,
                transport, transport_context, r->publish, r->publish_context,
                &psci_result, poll_limit);

        if (psci_result == 0 &&
            (result == NUSANTARA_ARM64_SECONDARY_START_WAIT_ONLINE ||
             result == NUSANTARA_ARM64_SECONDARY_START_WAIT_TIMEOUT ||
             result == NUSANTARA_ARM64_SECONDARY_START_WAIT_BOOTSTRAP_FAILED))
            ++*accepted_count;

        if (result == NUSANTARA_ARM64_SECONDARY_START_WAIT_ONLINE) {
            ++*online_count;
            continue;
        }

        *failed_index = i;
        if (result == NUSANTARA_ARM64_SECONDARY_START_WAIT_TIMEOUT)
            return NUSANTARA_ARM64_SECONDARY_BATCH_START_CPU_TIMEOUT;
        if (result == NUSANTARA_ARM64_SECONDARY_START_WAIT_BOOTSTRAP_FAILED)
            return NUSANTARA_ARM64_SECONDARY_BATCH_START_BOOTSTRAP_FAILED;
        return NUSANTARA_ARM64_SECONDARY_BATCH_START_CPU_FAILED;
    }

    return NUSANTARA_ARM64_SECONDARY_BATCH_START_OK;
}
