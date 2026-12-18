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
    const uint64_t capacity = 4096u;
    const uint64_t header_dma = UINT64_C(0x1000);
    const uint64_t data_dma = UINT64_C(0x2000);
    const uint64_t status_dma = UINT64_C(0x3000);

    memset(&request, 0xA5, sizeof(request));
    assert(nus_virtio_blk_prepare_rw(
        NUS_VIRTIO_BLK_T_IN, 8u, 1024u, capacity,
        header_dma, data_dma, status_dma, &status, &request) == 0);
    assert(load_le32((const uint8_t *)&request.header) == NUS_VIRTIO_BLK_T_IN);
    assert(load_le32((const uint8_t *)&request.header + 4u) == 0u);
    assert(load_le64((const uint8_t *)&request.header + 8u) == 8u);
    assert(status == NUS_VIRTIO_BLK_STATUS_PENDING);
    assert(request.segment_count == 3u);
    assert(request.segments[0].address == header_dma);
    assert(request.segments[0].length == 16u);
    assert(request.segments[0].flags == 0u);
    assert(request.segments[1].address == data_dma);
    assert(request.segments[1].length == 1024u);
    assert(request.segments[1].flags == NUS_VIRTIO_DESC_F_WRITE);
    assert(request.segments[2].address == status_dma);
    assert(request.segments[2].length == 1u);
    assert(request.segments[2].flags == NUS_VIRTIO_DESC_F_WRITE);

    assert(nus_virtio_blk_prepare_rw(
        NUS_VIRTIO_BLK_T_OUT, 16u, 512u, capacity,
        header_dma, data_dma, status_dma, &status, &request) == 0);
    assert(request.segments[1].flags == 0u);
    assert(request.segments[2].flags == NUS_VIRTIO_DESC_F_WRITE);

    assert(nus_virtio_blk_prepare_rw(
        2u, 0u, 512u, capacity, header_dma, data_dma, status_dma,
        &status, &request) == -2);
    assert(nus_virtio_blk_prepare_rw(
        NUS_VIRTIO_BLK_T_IN, 0u, 513u, capacity,
        header_dma, data_dma, status_dma, &status, &request) == -3);
    assert(nus_virtio_blk_prepare_rw(
        NUS_VIRTIO_BLK_T_IN, capacity, 512u, capacity,
        header_dma, data_dma, status_dma, &status, &request) == -7);
    assert(nus_virtio_blk_prepare_rw(
        NUS_VIRTIO_BLK_T_IN, UINT64_MAX, 1024u, UINT64_MAX,
        header_dma, data_dma, status_dma, &status, &request) == -6);
    assert(nus_virtio_blk_prepare_rw(
        NUS_VIRTIO_BLK_T_IN, 0u, 512u, capacity,
        0u, data_dma, status_dma, &status, &request) == -4);
    assert(nus_virtio_blk_prepare_rw(
        NUS_VIRTIO_BLK_T_IN, 0u, 512u, capacity,
        header_dma, header_dma + 8u, status_dma, &status, &request) == -8);
    assert(request.segment_count == 0u);

    puts("Phase 545 VirtIO Block request contract: PASS");
    return 0;
}
