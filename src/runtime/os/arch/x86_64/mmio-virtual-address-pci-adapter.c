/* SPDX-License-Identifier: Apache-2.0 */
#include "mmio-virtual-address-pci-adapter.h"

#include <stddef.h>

static void adapter_lock(nus_mmio_va_pci_adapter *adapter)
{
    while (atomic_flag_test_and_set_explicit(&adapter->lock,
                                              memory_order_acquire)) {
        /* Bounded manager capacity; a short spin is expected. */
    }
}

static void adapter_unlock(nus_mmio_va_pci_adapter *adapter)
{
    atomic_flag_clear_explicit(&adapter->lock, memory_order_release);
}

static int valid_adapter(const nus_mmio_va_pci_adapter *adapter)
{
    return adapter != NULL &&
           adapter->magic == NUS_MMIO_VA_PCI_ADAPTER_MAGIC &&
           adapter->manager != NULL && adapter->map != NULL &&
           adapter->unmap != NULL;
}

static int reserve_owned(void *context, uint64_t size, uint64_t alignment,
                         uint64_t *virtual_base, uint64_t *token)
{
    nus_mmio_va_pci_adapter *adapter =
        (nus_mmio_va_pci_adapter *)context;
    nus_mmio_va_handle handle;
    unsigned int slot;

    if (!valid_adapter(adapter) || virtual_base == NULL || token == NULL)
        return -1;
    *virtual_base = 0u;
    *token = 0u;

    if (nus_mmio_va_reserve(adapter->manager, size, alignment, &handle) !=
        NUS_MMIO_VA_OK)
        return -2;

    slot = handle.slot;
    if (slot >= NUS_MMIO_VA_MAX_RESERVATIONS) {
        (void)nus_mmio_va_release(adapter->manager, &handle);
        return -3;
    }

    adapter_lock(adapter);
    /*
     * A previous release may have completed in the manager immediately
     * before its adapter-table cleanup. Replacing a different generation is
     * safe; the old releaser clears only a matching generation.
     */
    if (adapter->active[slot] != 0u &&
        adapter->handles[slot].generation == handle.generation) {
        adapter_unlock(adapter);
        (void)nus_mmio_va_release(adapter->manager, &handle);
        return -3;
    }
    adapter->handles[slot] = handle;
    adapter->active[slot] = 1u;
    adapter_unlock(adapter);

    *virtual_base = handle.base;
    *token = handle.generation;
    return 0;
}

static int release_owned(void *context, uint64_t virtual_base,
                         uint64_t size, uint64_t token)
{
    nus_mmio_va_pci_adapter *adapter =
        (nus_mmio_va_pci_adapter *)context;
    nus_mmio_va_handle handle;
    unsigned int i;
    int found = 0;

    if (!valid_adapter(adapter) || virtual_base == 0u || size == 0u ||
        token == 0u)
        return -1;

    adapter_lock(adapter);
    for (i = 0u; i < NUS_MMIO_VA_MAX_RESERVATIONS; ++i) {
        const nus_mmio_va_handle *candidate = &adapter->handles[i];
        if (adapter->active[i] != 0u &&
            candidate->base == virtual_base && candidate->size == size &&
            candidate->generation == token && candidate->slot == i) {
            handle = *candidate;
            found = 1;
            break;
        }
    }
    adapter_unlock(adapter);
    if (found == 0) return -2;

    if (nus_mmio_va_release(adapter->manager, &handle) != NUS_MMIO_VA_OK)
        return -3;

    adapter_lock(adapter);
    if (adapter->active[handle.slot] != 0u &&
        adapter->handles[handle.slot].base == handle.base &&
        adapter->handles[handle.slot].size == handle.size &&
        adapter->handles[handle.slot].generation == handle.generation) {
        adapter->active[handle.slot] = 0u;
        adapter->handles[handle.slot].base = 0u;
        adapter->handles[handle.slot].size = 0u;
        adapter->handles[handle.slot].generation = 0u;
        adapter->handles[handle.slot].slot = 0u;
    }
    adapter_unlock(adapter);
    return 0;
}

static int map_owned(void *context, uint64_t virtual_base,
                     uint64_t physical_base, uint64_t size,
                     uint8_t cache_policy)
{
    nus_mmio_va_pci_adapter *adapter =
        (nus_mmio_va_pci_adapter *)context;
    if (!valid_adapter(adapter)) return -1;
    return adapter->map(adapter->page_table_context, virtual_base,
                        physical_base, size, cache_policy);
}

static int unmap_owned(void *context, uint64_t virtual_base, uint64_t size)
{
    nus_mmio_va_pci_adapter *adapter =
        (nus_mmio_va_pci_adapter *)context;
    if (!valid_adapter(adapter)) return -1;
    return adapter->unmap(adapter->page_table_context, virtual_base, size);
}

int nus_mmio_va_pci_adapter_init(
    nus_mmio_va_pci_adapter *adapter,
    nus_mmio_va_manager *manager,
    void *page_table_context,
    nus_mmio_va_pci_map_fn map,
    nus_mmio_va_pci_unmap_fn unmap)
{
    unsigned int i;
    if (adapter == NULL || manager == NULL || map == NULL || unmap == NULL ||
        manager->magic != NUS_MMIO_VA_STATE_MAGIC ||
        manager->lock == NULL || manager->unlock == NULL)
        return -1;
    if (adapter->magic == NUS_MMIO_VA_PCI_ADAPTER_MAGIC) return -2;

    adapter->manager = manager;
    adapter->page_table_context = page_table_context;
    adapter->map = map;
    adapter->unmap = unmap;
    atomic_flag_clear_explicit(&adapter->lock, memory_order_release);
    for (i = 0u; i < NUS_MMIO_VA_MAX_RESERVATIONS; ++i) {
        adapter->active[i] = 0u;
        adapter->handles[i].base = 0u;
        adapter->handles[i].size = 0u;
        adapter->handles[i].generation = 0u;
        adapter->handles[i].slot = 0u;
    }
    adapter->magic = NUS_MMIO_VA_PCI_ADAPTER_MAGIC;
    return 0;
}

int nus_mmio_va_pci_adapter_mapping_ops_init(
    nus_mmio_va_pci_adapter *adapter,
    nus_pci_mmio_mapping_ops *mapping_ops)
{
    if (!valid_adapter(adapter) || mapping_ops == NULL) return -1;

    mapping_ops->context = adapter;
    mapping_ops->reserve = NULL;
    mapping_ops->map = map_owned;
    mapping_ops->unmap = unmap_owned;
    mapping_ops->release = NULL;
    mapping_ops->reserve_owned = reserve_owned;
    mapping_ops->release_owned = release_owned;
    return 0;
}
