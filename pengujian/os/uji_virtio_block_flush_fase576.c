#include "../../src/runtime/os/arch/x86_64/virtio-block.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t load_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t load_le64(const uint8_t *p) {
    return (uint64_t)load_le32(p) | ((uint64_t)load_le32(p + 4u) << 32);
}

int main(void) {
    nus_virtio_blk_request request;
    uint8_t status = 0u;
    const uint64_t header_dma = UINT64_C(0x1000);
    const uint64_t status_dma = UINT64_C(0x2000);

    memset(&request, 0xA5, sizeof(request));
    assert(nus_virtio_blk_prepare_flush(
        1u, header_dma, status_dma, &status, &request) == 0);
    assert(load_le32((const uint8_t *)&request.header) ==
           NUS_VIRTIO_BLK_T_FLUSH);
    assert(load_le32((const uint8_t *)&request.header + 4u) == 0u);
    assert(load_le64((const uint8_t *)&request.header + 8u) == 0u);
    assert(status == NUS_VIRTIO_BLK_STATUS_PENDING);
    assert(request.operation == NUS_VIRTIO_BLK_T_FLUSH);
    assert(request.data_length == 0u);
    assert(request.segment_count == 2u);
    assert(request.segments[0].address == header_dma);
    assert(request.segments[0].length == 16u);
    assert(request.segments[0].flags == 0u);
    assert(request.segments[1].address == status_dma);
    assert(request.segments[1].length == 1u);
    assert(request.segments[1].flags == NUS_VIRTIO_DESC_F_WRITE);

    assert(nus_virtio_blk_prepare_flush(
        0u, header_dma, status_dma, &status, &request) == -2);
    assert(request.segment_count == 0u);
    assert(nus_virtio_blk_prepare_flush(
        1u, 0u, status_dma, &status, &request) == -3);
    assert(nus_virtio_blk_prepare_flush(
        1u, header_dma, header_dma + 8u, &status, &request) == -5);
    assert(nus_virtio_blk_prepare_flush(
        1u, header_dma, UINT64_MAX, &status, &request) == -4);
    assert(request.segment_count == 0u);

    puts("Phase 576 VirtIO Block FLUSH preparation: PASS");
    return 0;
}
