/* SPDX-License-Identifier: Apache-2.0 */
#include "desktop-window-manager-v1.h"
#include <limits.h>
#include <stddef.h>
#include <string.h>

static nusantara_arm64_window_v1_t *cari_jendela(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    size_t i;
    if (manager == 0 || id == 0u) return 0;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i) {
        if (manager->windows[i].id == id) return &manager->windows[i];
    }
    return 0;
}

static const nusantara_arm64_window_v1_t *cari_jendela_konstan(
    const nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    size_t i;
    if (manager == 0 || id == 0u) return 0;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i) {
        if (manager->windows[i].id == id) return &manager->windows[i];
    }
    return 0;
}

static nusantara_arm64_window_v1_t *slot_kosong(
    nusantara_arm64_window_manager_v1_t *manager)
{
    size_t i;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i) {
        if (manager->windows[i].id == 0u) return &manager->windows[i];
    }
    return 0;
}

static void batasi_posisi(
    const nusantara_arm64_window_manager_v1_t *manager,
    nusantara_arm64_window_v1_t *window)
{
    uint32_t terlihat_x = window->width < NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_VISIBLE
        ? window->width : NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_VISIBLE;
    uint32_t terlihat_y = window->height < NUSANTARA_ARM64_DESKTOP_WINDOW_HEADER_VISIBLE
        ? window->height : NUSANTARA_ARM64_DESKTOP_WINDOW_HEADER_VISIBLE;
    int32_t max_x = (int32_t)(manager->screen_width - terlihat_x);
    int32_t max_y = (int32_t)(manager->screen_height - terlihat_y);
    if (window->x < 0) window->x = 0;
    if (window->y < 0) window->y = 0;
    if (window->x > max_x) window->x = max_x;
    if (window->y > max_y) window->y = max_y;
}

static void rapikan_urutan_z(nusantara_arm64_window_manager_v1_t *manager)
{
    size_t i, j;
    uint32_t hasil[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i) {
        uint32_t rank = 1u;
        if (manager->windows[i].id == 0u) {
            hasil[i] = 0u;
            continue;
        }
        for (j = 0u; j < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++j) {
            if (manager->windows[j].id != 0u &&
                manager->windows[j].z_order < manager->windows[i].z_order)
                ++rank;
        }
        hasil[i] = rank;
    }
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i)
        if (manager->windows[i].id != 0u) manager->windows[i].z_order = hasil[i];
    manager->next_z_order = NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY + 1u;
}

static void naikkan_z(
    nusantara_arm64_window_manager_v1_t *manager,
    nusantara_arm64_window_v1_t *window)
{
    if (manager->next_z_order == UINT32_MAX) rapikan_urutan_z(manager);
    window->z_order = manager->next_z_order++;
}

static int di_atas(
    const nusantara_arm64_window_v1_t *a,
    const nusantara_arm64_window_v1_t *b)
{
    int a_top = (a->flags & NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP) != 0u;
    int b_top = (b->flags & NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP) != 0u;
    if (a_top != b_top) return a_top > b_top;
    return a->z_order > b->z_order;
}

static void pilih_fokus_teratas(nusantara_arm64_window_manager_v1_t *manager)
{
    size_t i;
    nusantara_arm64_window_v1_t *teratas = 0;
    manager->active_id = 0u;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i) {
        nusantara_arm64_window_v1_t *w = &manager->windows[i];
        if (w->id == 0u || w->state == NUSANTARA_ARM64_WINDOW_MINIMIZED)
            continue;
        if (teratas == 0 || di_atas(w, teratas)) teratas = w;
    }
    if (teratas != 0) manager->active_id = teratas->id;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_manager_init_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    uint32_t screen_width, uint32_t screen_height)
{
    if (manager == 0 || screen_width == 0u || screen_height == 0u ||
        screen_width > (uint32_t)INT32_MAX ||
        screen_height > (uint32_t)INT32_MAX)
        return NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT;
    memset(manager, 0, sizeof(*manager));
    manager->screen_width = screen_width;
    manager->screen_height = screen_height;
    manager->next_id = 1u;
    manager->next_z_order = 1u;
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_create_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    const nusantara_arm64_window_config_v1_t *config,
    uint32_t *out_id)
{
    nusantara_arm64_window_v1_t *slot;
    uint32_t min_width, min_height, max_width, max_height;
    uint32_t width, height, candidate;
    uint64_t attempts;
    if (manager == 0 || config == 0 || out_id == 0 ||
        manager->screen_width == 0u || manager->screen_height == 0u ||
        config->width == 0u || config->height == 0u)
        return NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT;
    min_width = config->min_width == 0u ? 1u : config->min_width;
    min_height = config->min_height == 0u ? 1u : config->min_height;
    max_width = config->max_width == 0u ? manager->screen_width : config->max_width;
    max_height = config->max_height == 0u ? manager->screen_height : config->max_height;
    if (min_width > max_width || min_height > max_height ||
        min_width > manager->screen_width || min_height > manager->screen_height)
        return NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT;
    slot = slot_kosong(manager);
    if (slot == 0) return NUSANTARA_ARM64_WINDOW_TABLE_FULL;

    candidate = manager->next_id;
    for (attempts = 0u; attempts < UINT32_MAX; ++attempts) {
        if (candidate == 0u) candidate = 1u;
        if (cari_jendela(manager, candidate) == 0) break;
        ++candidate;
    }
    if (attempts == UINT32_MAX) return NUSANTARA_ARM64_WINDOW_TABLE_FULL;

    width = config->width;
    height = config->height;
    if (width < min_width) width = min_width;
    if (width > max_width) width = max_width;
    if (width > manager->screen_width) width = manager->screen_width;
    if (height < min_height) height = min_height;
    if (height > max_height) height = max_height;
    if (height > manager->screen_height) height = manager->screen_height;

    memset(slot, 0, sizeof(*slot));
    slot->id = candidate;
    slot->x = config->x;
    slot->y = config->y;
    slot->width = width;
    slot->height = height;
    slot->min_width = min_width;
    slot->min_height = min_height;
    slot->max_width = max_width < manager->screen_width ? max_width : manager->screen_width;
    slot->max_height = max_height < manager->screen_height ? max_height : manager->screen_height;
    slot->workspace = config->workspace;
    slot->flags = config->flags;
    slot->state = NUSANTARA_ARM64_WINDOW_NORMAL;
    batasi_posisi(manager, slot);
    naikkan_z(manager, slot);
    manager->next_id = candidate + 1u;
    if (manager->next_id == 0u) manager->next_id = 1u;
    manager->active_id = candidate;
    *out_id = candidate;
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_focus_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    if (w->state == NUSANTARA_ARM64_WINDOW_MINIMIZED)
        return NUSANTARA_ARM64_WINDOW_INVALID_STATE;
    naikkan_z(manager, w);
    manager->active_id = id;
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_move_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    uint32_t id, int32_t x, int32_t y)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    if (w->state != NUSANTARA_ARM64_WINDOW_NORMAL)
        return NUSANTARA_ARM64_WINDOW_INVALID_STATE;
    w->x = x;
    w->y = y;
    batasi_posisi(manager, w);
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_resize_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    uint32_t id, uint32_t width, uint32_t height)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    if (w->state != NUSANTARA_ARM64_WINDOW_NORMAL)
        return NUSANTARA_ARM64_WINDOW_INVALID_STATE;
    if ((w->flags & NUSANTARA_ARM64_WINDOW_RESIZABLE) == 0u)
        return NUSANTARA_ARM64_WINDOW_NOT_RESIZABLE;
    if (width == 0u || height == 0u)
        return NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT;
    if (width < w->min_width) width = w->min_width;
    if (width > w->max_width) width = w->max_width;
    if (height < w->min_height) height = w->min_height;
    if (height > w->max_height) height = w->max_height;
    w->width = width;
    w->height = height;
    batasi_posisi(manager, w);
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_minimize_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    if (w->state == NUSANTARA_ARM64_WINDOW_MINIMIZED)
        return NUSANTARA_ARM64_WINDOW_INVALID_STATE;
    w->state = NUSANTARA_ARM64_WINDOW_MINIMIZED;
    if (manager->active_id == id) pilih_fokus_teratas(manager);
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_maximize_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    if (w->state == NUSANTARA_ARM64_WINDOW_MINIMIZED)
        return NUSANTARA_ARM64_WINDOW_INVALID_STATE;
    if (w->state == NUSANTARA_ARM64_WINDOW_MAXIMIZED)
        return NUSANTARA_ARM64_WINDOW_OK;
    w->restore_x = w->x;
    w->restore_y = w->y;
    w->restore_width = w->width;
    w->restore_height = w->height;
    w->x = 0;
    w->y = 0;
    w->width = manager->screen_width;
    w->height = manager->screen_height;
    w->state = NUSANTARA_ARM64_WINDOW_MAXIMIZED;
    naikkan_z(manager, w);
    manager->active_id = id;
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_restore_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    if (w->state == NUSANTARA_ARM64_WINDOW_MAXIMIZED) {
        w->x = w->restore_x;
        w->y = w->restore_y;
        w->width = w->restore_width;
        w->height = w->restore_height;
        batasi_posisi(manager, w);
    }
    w->state = NUSANTARA_ARM64_WINDOW_NORMAL;
    naikkan_z(manager, w);
    manager->active_id = id;
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_close_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    memset(w, 0, sizeof(*w));
    if (manager->active_id == id) pilih_fokus_teratas(manager);
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_hit_test_v1(
    const nusantara_arm64_window_manager_v1_t *manager,
    int32_t x, int32_t y, uint32_t workspace, uint32_t *out_id)
{
    size_t i;
    const nusantara_arm64_window_v1_t *teratas = 0;
    if (manager == 0 || out_id == 0) return NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT;
    *out_id = 0u;
    if (x < 0 || y < 0) return NUSANTARA_ARM64_WINDOW_OK;
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i) {
        const nusantara_arm64_window_v1_t *w = &manager->windows[i];
        int64_t right, bottom;
        if (w->id == 0u || w->workspace != workspace ||
            w->state == NUSANTARA_ARM64_WINDOW_MINIMIZED) continue;
        right = (int64_t)w->x + (int64_t)w->width;
        bottom = (int64_t)w->y + (int64_t)w->height;
        if ((int64_t)x < w->x || (int64_t)y < w->y ||
            (int64_t)x >= right || (int64_t)y >= bottom) continue;
        if (teratas == 0 || di_atas(w, teratas)) teratas = w;
    }
    if (teratas != 0) *out_id = teratas->id;
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_set_title_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id, const char *title)
{
    nusantara_arm64_window_v1_t *w = cari_jendela(manager, id);
    size_t length = 0u, i;
    int changed = 0;
    if (manager == 0 || title == 0)
        return NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT;
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    while (length <= NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_MAX_CHARS &&
           title[length] != '\0') {
        const unsigned char ch = (unsigned char)title[length];
        if (ch < 0x20u || ch > 0x7eu)
            return NUSANTARA_ARM64_WINDOW_INVALID_TITLE;
        ++length;
    }
    if (length > NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_MAX_CHARS)
        return NUSANTARA_ARM64_WINDOW_TITLE_TOO_LONG;
    for (i = 0u; i < length; ++i)
        if (w->title[i] != title[i]) changed = 1;
    if (w->title[length] != '\0') changed = 1;
    if (!changed) return NUSANTARA_ARM64_WINDOW_OK;
    for (i = 0u; i <= length; ++i) w->title[i] = title[i];
    ++w->title_revision;
    if (w->title_revision == 0u) w->title_revision = 1u;
    return NUSANTARA_ARM64_WINDOW_OK;
}

nusantara_arm64_window_status_t
nusantara_arm64_window_get_title_revision_v1(
    const nusantara_arm64_window_manager_v1_t *manager,
    uint32_t id, uint32_t *out_revision)
{
    const nusantara_arm64_window_v1_t *w;
    if (manager == 0 || out_revision == 0)
        return NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT;
    w = cari_jendela_konstan(manager, id);
    if (w == 0) return NUSANTARA_ARM64_WINDOW_NOT_FOUND;
    *out_revision = w->title_revision;
    return NUSANTARA_ARM64_WINDOW_OK;
}

const nusantara_arm64_window_v1_t *
nusantara_arm64_window_get_v1(
    const nusantara_arm64_window_manager_v1_t *manager, uint32_t id)
{
    return cari_jendela_konstan(manager, id);
}
