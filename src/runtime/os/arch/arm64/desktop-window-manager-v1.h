/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_WINDOW_MANAGER_V1_H
#define NUSANTARA_ARM64_DESKTOP_WINDOW_MANAGER_V1_H

#include <stdint.h>

#define NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY 16u
#define NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_MAX_CHARS 16u
#define NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_VISIBLE 48u
#define NUSANTARA_ARM64_DESKTOP_WINDOW_HEADER_VISIBLE 32u

typedef enum nusantara_arm64_window_status {
    NUSANTARA_ARM64_WINDOW_OK = 0,
    NUSANTARA_ARM64_WINDOW_INVALID_ARGUMENT,
    NUSANTARA_ARM64_WINDOW_TABLE_FULL,
    NUSANTARA_ARM64_WINDOW_NOT_FOUND,
    NUSANTARA_ARM64_WINDOW_INVALID_STATE,
    NUSANTARA_ARM64_WINDOW_NOT_RESIZABLE,
    NUSANTARA_ARM64_WINDOW_TITLE_TOO_LONG,
    NUSANTARA_ARM64_WINDOW_INVALID_TITLE
} nusantara_arm64_window_status_t;

typedef enum nusantara_arm64_window_state {
    NUSANTARA_ARM64_WINDOW_NORMAL = 0,
    NUSANTARA_ARM64_WINDOW_MINIMIZED = 1,
    NUSANTARA_ARM64_WINDOW_MAXIMIZED = 2
} nusantara_arm64_window_state_t;

enum {
    NUSANTARA_ARM64_WINDOW_RESIZABLE = 1u << 0,
    NUSANTARA_ARM64_WINDOW_ALWAYS_ON_TOP = 1u << 1,
    NUSANTARA_ARM64_WINDOW_MODAL = 1u << 2
};

typedef enum nusantara_arm64_desktop_app_id_v1 {
 NUSANTARA_ARM64_APP_UNKNOWN=0,
 NUSANTARA_ARM64_APP_FILES=1,
 NUSANTARA_ARM64_APP_BROWSER,
 NUSANTARA_ARM64_APP_EDITOR,
 NUSANTARA_ARM64_APP_TERMINAL,
 NUSANTARA_ARM64_APP_SETTINGS
} nusantara_arm64_desktop_app_id_v1_t;

typedef struct nusantara_arm64_window_config_v1 {
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
    uint32_t min_width;
    uint32_t min_height;
    /* Zero means the desktop boundary. */
    uint32_t max_width;
    uint32_t max_height;
    uint32_t workspace;
    uint32_t flags;
} nusantara_arm64_window_config_v1_t;

typedef struct nusantara_arm64_window_v1 {
    uint32_t id;
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
    uint32_t min_width;
    uint32_t min_height;
    uint32_t max_width;
    uint32_t max_height;
    uint32_t workspace;
    uint32_t flags;
    uint32_t state;
    uint32_t z_order;
    int32_t restore_x;
    int32_t restore_y;
    uint32_t restore_width;
    uint32_t restore_height;
    /* Stable built-in application identity; UNKNOWN for generic windows. */
    uint32_t app_id;
    /* Monotonic nonzero token changed whenever the custom title changes. */
    uint32_t title_revision;
    /* UTF-8 is not yet supported here: printable ASCII, at most 16 bytes. */
    char title[NUSANTARA_ARM64_DESKTOP_WINDOW_TITLE_MAX_CHARS + 1u];
} nusantara_arm64_window_v1_t;

typedef struct nusantara_arm64_window_manager_v1 {
    uint32_t screen_width;
    uint32_t screen_height;
    uint32_t next_id;
    uint32_t next_z_order;
    uint32_t active_id;
    nusantara_arm64_window_v1_t windows[NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY];
} nusantara_arm64_window_manager_v1_t;

/* Fixed-capacity, allocator-free manager. The caller serializes all calls. */
nusantara_arm64_window_status_t
nusantara_arm64_window_manager_init_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    uint32_t screen_width,
    uint32_t screen_height);

nusantara_arm64_window_status_t
nusantara_arm64_window_create_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    const nusantara_arm64_window_config_v1_t *config,
    uint32_t *out_id);

nusantara_arm64_window_status_t
nusantara_arm64_window_focus_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id);

nusantara_arm64_window_status_t
nusantara_arm64_window_move_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    uint32_t id, int32_t x, int32_t y);

nusantara_arm64_window_status_t
nusantara_arm64_window_resize_v1(
    nusantara_arm64_window_manager_v1_t *manager,
    uint32_t id, uint32_t width, uint32_t height);

nusantara_arm64_window_status_t
nusantara_arm64_window_minimize_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id);

nusantara_arm64_window_status_t
nusantara_arm64_window_maximize_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id);

nusantara_arm64_window_status_t
nusantara_arm64_window_restore_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id);

nusantara_arm64_window_status_t
nusantara_arm64_window_close_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id);

/* Returns the topmost visible window at the point, or id 0 when none. */
nusantara_arm64_window_status_t
nusantara_arm64_window_hit_test_v1(
    const nusantara_arm64_window_manager_v1_t *manager,
    int32_t x, int32_t y, uint32_t workspace, uint32_t *out_id);

nusantara_arm64_window_status_t
nusantara_arm64_window_set_title_v1(
    nusantara_arm64_window_manager_v1_t *manager, uint32_t id, const char *title);


/* Returns the current title revision for cache invalidation. */
nusantara_arm64_window_status_t
nusantara_arm64_window_get_title_revision_v1(
    const nusantara_arm64_window_manager_v1_t *manager,
    uint32_t id, uint32_t *out_revision);

const nusantara_arm64_window_v1_t *
nusantara_arm64_window_get_v1(
    const nusantara_arm64_window_manager_v1_t *manager, uint32_t id);

#endif
