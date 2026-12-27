#include "virtio-block-dma-resources.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    _Alignas(4096) uint8_t arena[65536];
    uint32_t used;
    uint64_t next_physical;
    unsigned allocations;
    unsigned releases;
    unsigned fail_at;
} fake_dma;
typedef struct {
    uint8_t registers[64];
    uint8_t corrupt_readback;
} fake_common;

static uint32_t align_up(uint32_t n, uint32_t a) {
    return (n + a - 1u) & ~(a - 1u);
}
static int fake_allocate(void *ctx, uint32_t length, uint32_t alignment,
                         uint64_t max, nus_dma_buffer *out) {
    fake_dma *d = ctx;
    uint32_t offset = align_up(d->used, alignment);
    uint64_t physical = (d->next_physical + alignment - 1u) &
                        ~((uint64_t)alignment - 1u);
    ++d->allocations;
    if (d->fail_at != 0u && d->allocations == d->fail_at) return -1;
    if (offset > sizeof(d->arena) || length > sizeof(d->arena) - offset ||
        physical > max || (uint64_t)(length - 1u) > max - physical)
        return -1;
    *out = (nus_dma_buffer){physical, (uintptr_t)(d->arena + offset),
                            length, d};
    d->used = offset + length;
    d->next_physical = physical + length + 32u;
    return 0;
}
static void fake_release(void *ctx, nus_dma_buffer *b) {
    fake_dma *d = ctx;
    assert(b != NULL && b->allocator_token == d);
    ++d->releases;
    b->physical_address = 0u;
    b->virtual_address = 0u;
    b->length = 0u;
    b->allocator_token = NULL;
}
static uint64_t load_le(const uint8_t *p, uint8_t width) {
    uint64_t v = 0u;
    for (uint8_t i = 0u; i < width; ++i) v |= (uint64_t)p[i] << (8u * i);
    return v;
}
static void store_le(uint8_t *p, uint8_t width, uint64_t v) {
    for (uint8_t i = 0u; i < width; ++i) p[i] = (uint8_t)(v >> (8u * i));
}
static int common_read(void *ctx, uint32_t offset, uint8_t width, uint64_t *v) {
    fake_common *c = ctx;
    if (!v || offset > sizeof(c->registers) ||
        width > sizeof(c->registers) - offset) return -1;
    *v = load_le(c->registers + offset, width);
    if (c->corrupt_readback && offset == 32u && width == 8u) *v ^= 16u;
    return 0;
}
static int common_write(void *ctx, uint32_t offset, uint8_t width, uint64_t v) {
    fake_common *c = ctx;
    if (offset > sizeof(c->registers) ||
        width > sizeof(c->registers) - offset) return -1;
    store_le(c->registers + offset, width, v);
    return 0;
}
static int barrier(void *ctx) { (void)ctx; return 0; }

static void setup(fake_dma *dma, fake_common *common,
                  nus_dma_allocate_fn *allocate, nus_dma_release_fn *release,
                  nus_virtio_queue_ops *ops, nus_virtio_pci_common_io *io) {
    memset(dma, 0, sizeof(*dma));
    dma->next_physical = UINT64_C(0x100000);
    memset(common, 0, sizeof(*common));
    store_le(common->registers + 24u, 2u, 8u); /* queue_size maximum */
    store_le(common->registers + 30u, 2u, 2u); /* notify offset */
    *allocate = fake_allocate;
    *release = fake_release;
    *ops = (nus_virtio_queue_ops){barrier, barrier};
    *io = (nus_virtio_pci_common_io){56u, common_read, common_write, common};
}
int main(void) {
    fake_dma dma;
    fake_common common;
    nus_dma_allocate_fn allocate;
    nus_dma_release_fn release;
    nus_virtio_queue_ops ops;
    nus_virtio_pci_common_io io;
    nus_virtio_blk_dma_resources resources = {0};
    uint16_t owners[8];

    setup(&dma, &common, &allocate, &release, &ops, &io);
    assert(nus_virtio_blk_dma_resources_provision(
        &resources, &io, allocate, release, &dma, UINT64_C(0xFFFFFFFF),
        0u, 8u, 4096u, &ops, &dma, owners, 8u) == 0);
    assert(nus_virtio_blk_dma_resources_validate(&resources) == 1);
    assert(resources.queue_config.descriptor_address ==
           resources.queue_memory.physical_address);
    assert(resources.queue_config.available_address ==
           resources.queue_memory.physical_address + 8u * 16u + 4u);
    assert(resources.queue_config.used_address >
           resources.queue_config.available_address);
    assert(load_le(common.registers + 28u, 2u) == 1u);
    assert(dma.allocations == 4u && dma.releases == 0u);
    assert(resources.state == NUS_VIRTIO_BLK_DMA_RESOURCES_READY);

    /* Allocation failure before touching device queue registers is rolled back. */
    memset(&resources, 0, sizeof(resources));
    setup(&dma, &common, &allocate, &release, &ops, &io);
    dma.fail_at = 3u;
    assert(nus_virtio_blk_dma_resources_provision(
        &resources, &io, allocate, release, &dma, UINT64_C(0xFFFFFFFF),
        0u, 8u, 4096u, &ops, &dma, owners, 8u) == -5);
    assert(resources.state == NUS_VIRTIO_BLK_DMA_RESOURCES_EMPTY);
    assert(dma.allocations == 3u && dma.releases == 2u);
    assert(load_le(common.registers + 28u, 2u) == 0u);

    /* A failed post-enable readback is uncertain device ownership: retain DMA. */
    memset(&resources, 0, sizeof(resources));
    setup(&dma, &common, &allocate, &release, &ops, &io);
    common.corrupt_readback = 1u;
    assert(nus_virtio_blk_dma_resources_provision(
        &resources, &io, allocate, release, &dma, UINT64_C(0xFFFFFFFF),
        0u, 8u, 4096u, &ops, &dma, owners, 8u) == -3);
    assert(resources.state == NUS_VIRTIO_BLK_DMA_RESOURCES_FAULTED);
    assert(resources.queue_memory.physical_address != 0u);
    assert(resources.header_memory.physical_address != 0u);
    assert(dma.releases == 0u);
    puts("[LULUS] Phase 682 DMA resource provisioning, split-ring offsets, rollback and fail-closed retention.");
    return 0;
}
