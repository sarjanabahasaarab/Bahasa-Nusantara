/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/dma-sync.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct sync_record {
    uint64_t physical;
    uintptr_t virtual_address;
    uint32_t length;
    nus_dma_direction direction;
    unsigned int device_calls;
    unsigned int cpu_calls;
    int fail;
} sync_record;

static int record_device(void *context, uint64_t physical, uintptr_t virtual_address,
                         uint32_t length, nus_dma_direction direction) {
    sync_record *record = (sync_record *)context;
    record->physical = physical;
    record->virtual_address = virtual_address;
    record->length = length;
    record->direction = direction;
    record->device_calls++;
    return record->fail;
}

static int record_cpu(void *context, uint64_t physical, uintptr_t virtual_address,
                      uint32_t length, nus_dma_direction direction) {
    sync_record *record = (sync_record *)context;
    record->physical = physical;
    record->virtual_address = virtual_address;
    record->length = length;
    record->direction = direction;
    record->cpu_calls++;
    return record->fail;
}

int main(void) {
    _Alignas(64) static uint8_t memory[256];
    nus_dma_buffer buffer;
    nus_dma_sync_ops ops;
    sync_record record;

    memset(&buffer, 0, sizeof(buffer));
    memset(&record, 0, sizeof(record));
    buffer.physical_address = UINT64_C(0x200000);
    buffer.virtual_address = (uintptr_t)memory;
    buffer.length = sizeof(memory);
    ops.sync_for_device = record_device;
    ops.sync_for_cpu = record_cpu;

    assert(nus_dma_buffer_sync_for_device(&buffer, 16u, 64u,
           NUS_DMA_TO_DEVICE, &ops, &record) == 0);
    assert(record.device_calls == 1u);
    assert(record.physical == UINT64_C(0x200010));
    assert(record.virtual_address == (uintptr_t)(memory + 16u));
    assert(record.length == 64u);
    assert(record.direction == NUS_DMA_TO_DEVICE);

    assert(nus_dma_buffer_sync_for_cpu(&buffer, 32u, 32u,
           NUS_DMA_FROM_DEVICE, &ops, &record) == 0);
    assert(record.cpu_calls == 1u);
    assert(record.physical == UINT64_C(0x200020));
    assert(record.virtual_address == (uintptr_t)(memory + 32u));
    assert(record.length == 32u);
    assert(record.direction == NUS_DMA_FROM_DEVICE);

    assert(nus_dma_buffer_sync_for_device(&buffer, 0u, sizeof(memory),
           NUS_DMA_BIDIRECTIONAL, &ops, &record) == 0);

    /* Empty, out-of-range and invalid-direction requests never reach callbacks. */
    assert(nus_dma_buffer_sync_for_device(&buffer, 0u, 0u,
           NUS_DMA_TO_DEVICE, &ops, &record) == -1);
    assert(nus_dma_buffer_sync_for_device(&buffer, 250u, 7u,
           NUS_DMA_TO_DEVICE, &ops, &record) == -1);
    assert(nus_dma_buffer_sync_for_cpu(&buffer, 0u, 1u,
           (nus_dma_direction)99, &ops, &record) == -1);

    /* Missing platform operation and callback failure are reported. */
    ops.sync_for_device = NULL;
    assert(nus_dma_buffer_sync_for_device(&buffer, 0u, 1u,
           NUS_DMA_TO_DEVICE, &ops, &record) == -2);
    ops.sync_for_device = record_device;
    record.fail = 1;
    assert(nus_dma_buffer_sync_for_device(&buffer, 0u, 1u,
           NUS_DMA_TO_DEVICE, &ops, &record) == -3);

    /* Reject start-address overflow, end-address overflow and bad metadata. */
    record.fail = 0;
    buffer.physical_address = UINT64_MAX - 2u;
    assert(nus_dma_buffer_sync_for_device(&buffer, 4u, 1u,
           NUS_DMA_TO_DEVICE, &ops, &record) == -1);
    assert(nus_dma_buffer_sync_for_device(&buffer, 0u, 4u,
           NUS_DMA_TO_DEVICE, &ops, &record) == -1);
    buffer.physical_address = UINT64_C(0x200000);
    buffer.virtual_address = UINTPTR_MAX - 2u;
    assert(nus_dma_buffer_sync_for_cpu(&buffer, 4u, 1u,
           NUS_DMA_FROM_DEVICE, &ops, &record) == -1);
    assert(nus_dma_buffer_sync_for_cpu(&buffer, 0u, 4u,
           NUS_DMA_FROM_DEVICE, &ops, &record) == -1);
    buffer.virtual_address = (uintptr_t)memory;
    buffer.length = NUS_DMA_MAX_ALLOCATION_BYTES + 1u;
    assert(nus_dma_buffer_sync_for_cpu(&buffer, 0u, 1u,
           NUS_DMA_FROM_DEVICE, &ops, &record) == -1);

    puts("[LULUS] Phase 533 bounded DMA cache synchronization contract");
    return 0;
}
