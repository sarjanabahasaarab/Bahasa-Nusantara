/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-window-manager-v1.h"

int main(void)
{
    nusantara_arm64_window_manager_v1_t manager;
    nusantara_arm64_window_config_v1_t a = {
        900, -20, 400u, 300u, 100u, 80u, 600u, 500u, 0u,
        NUSANTARA_ARM64_WINDOW_RESIZABLE
    };
    nusantara_arm64_window_config_v1_t b = {
        10, 10, 200u, 100u, 1u, 1u, 0u, 0u, 0u,
        NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP
    };
    nusantara_arm64_window_config_v1_t invalid = {
        0, 0, 0u, 10u, 1u, 1u, 0u, 0u, 0u, 0u
    };
    uint32_t id_a = 0u, id_b = 0u, hit = 99u;
    const nusantara_arm64_window_v1_t *w;
    size_t i;

    assert(nusantara_arm64_window_manager_init_v1(&manager, 800u, 600u) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(nusantara_arm64_window_manager_init_v1(0, 800u, 600u) ==
           NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT);
    assert(nusantara_arm64_window_manager_init_v1(&manager, 0u, 600u) ==
           NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT);
    assert(nusantara_arm64_window_manager_init_v1(&manager, 800u, 600u) ==
           NUSANTARA_ARM64_WINDOW_OK);

    assert(nusantara_arm64_window_create_v1(&manager, &invalid, &id_a) ==
           NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT);
    assert(nusantara_arm64_window_create_v1(&manager, &a, &id_a) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(id_a != 0u && manager.active_id == id_a);
    w = nusantara_arm64_window_get_v1(&manager, id_a);
    assert(w != 0 && w->x == 752 && w->y == 0);
    assert(w->width == 400u && w->height == 300u);

    assert(nusantara_arm64_window_create_v1(&manager, &b, &id_b) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(id_b != id_a && manager.active_id == id_b);
    assert(nusantara_arm64_window_hit_test_v1(&manager, 20, 20, 0u, &hit) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(hit == id_b); /* Always-on-top wins over a newer normal window. */
    assert(nusantara_arm64_window_hit_test_v1(&manager, 700, 550, 0u, &hit) ==
           NUSANTARA_ARM64_WINDOW_OK && hit == 0u);
    assert(nusantara_arm64_window_hit_test_v1(&manager, 20, 20, 1u, &hit) ==
           NUSANTARA_ARM64_WINDOW_OK && hit == 0u);

    assert(nusantara_arm64_window_focus_v1(&manager, id_a) == NUSANTARA_ARM64_WINDOW_OK);
    assert(manager.active_id == id_a);
    assert(nusantara_arm64_window_move_v1(&manager, id_a, 100, 120) ==
           NUSANTARA_ARM64_WINDOW_OK);
    w = nusantara_arm64_window_get_v1(&manager, id_a);
    assert(w->x == 100 && w->y == 120);
    assert(nusantara_arm64_window_resize_v1(&manager, id_a, 700u, 550u) ==
           NUSANTARA_ARM64_WINDOW_OK);
    w = nusantara_arm64_window_get_v1(&manager, id_a);
    assert(w->width == 600u && w->height == 500u);
    assert(nusantara_arm64_window_resize_v1(&manager, id_b, 100u, 80u) ==
           NUSANTARA_ARM64_WINDOW_NOT_RESIZABLE);
    assert(nusantara_arm64_window_resize_v1(&manager, id_a, 0u, 80u) ==
           NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT);
    assert(nusantara_arm64_window_resize_v1(&manager, id_a, 1u, 1u) ==
           NUSANTARA_ARM64_WINDOW_OK);
    w = nusantara_arm64_window_get_v1(&manager, id_a);
    assert(w->width == 100u && w->height == 80u);
    assert(nusantara_arm64_window_resize_v1(&manager, id_a, 700u, 550u) ==
           NUSANTARA_ARM64_WINDOW_OK);

    assert(nusantara_arm64_window_maximize_v1(&manager, id_a) ==
           NUSANTARA_ARM64_WINDOW_OK);
    w = nusantara_arm64_window_get_v1(&manager, id_a);
    assert(w->state == NUSANTARA_ARM64_WINDOW_MAXIMIZED);
    assert(w->width == 800u && w->height == 600u && w->x == 0 && w->y == 0);
    assert(nusantara_arm64_window_move_v1(&manager, id_a, 1, 1) ==
           NUSANTARA_ARM64_WINDOW_INVALID_STATE);
    assert(nusantara_arm64_window_restore_v1(&manager, id_a) ==
           NUSANTARA_ARM64_WINDOW_OK);
    w = nusantara_arm64_window_get_v1(&manager, id_a);
    assert(w->x == 100 && w->y == 120 && w->width == 600u && w->height == 500u);

    assert(nusantara_arm64_window_minimize_v1(&manager, id_a) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(manager.active_id == id_b);
    assert(nusantara_arm64_window_focus_v1(&manager, id_a) ==
           NUSANTARA_ARM64_WINDOW_INVALID_STATE);
    assert(nusantara_arm64_window_hit_test_v1(&manager, 110, 130, 0u, &hit) ==
           NUSANTARA_ARM64_WINDOW_OK && hit == 0u);
    assert(nusantara_arm64_window_restore_v1(&manager, id_a) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(manager.active_id == id_a);

    assert(nusantara_arm64_window_close_v1(&manager, id_a) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(nusantara_arm64_window_get_v1(&manager, id_a) == 0);
    assert(manager.active_id == id_b);
    assert(nusantara_arm64_window_close_v1(&manager, id_a) ==
           NUSANTARA_ARM64_WINDOW_NOT_FOUND);
    assert(nusantara_arm64_window_close_v1(&manager, id_b) ==
           NUSANTARA_ARM64_WINDOW_OK);
    assert(manager.active_id == 0u);

    /* Fixed capacity is explicit and does not allocate dynamically. */
    for (i = 0u; i < NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY; ++i) {
        uint32_t id = 0u;
        assert(nusantara_arm64_window_create_v1(&manager, &b, &id) ==
               NUSANTARA_ARM64_WINDOW_OK);
    }
    assert(nusantara_arm64_window_create_v1(&manager, &b, &id_a) ==
           NUSANTARA_ARM64_WINDOW_TABLE_FULL);
    return 0;
}
