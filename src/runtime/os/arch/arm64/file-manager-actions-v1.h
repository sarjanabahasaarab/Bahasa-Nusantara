/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_ACTIONS_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_ACTIONS_V1_H
#include "file-manager-operations-v1.h"
#define NUSANTARA_ARM64_FM_VIEW_MAX NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX
typedef enum nusantara_arm64_fm_action {
 NUSANTARA_ARM64_FM_ACTION_COPY=1,
 NUSANTARA_ARM64_FM_ACTION_MOVE,
 NUSANTARA_ARM64_FM_ACTION_RENAME,
 NUSANTARA_ARM64_FM_ACTION_DELETE
} nusantara_arm64_fm_action_t;
typedef struct nusantara_arm64_fm_view_item {
 char name[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 char path[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 nusantara_arm64_fm_kind_t kind;
 uint64_t size_bytes;
} nusantara_arm64_fm_view_item_t;
/* UI-facing controller: list/select/dispatch. It mutates only the RAM metadata store. */
typedef struct nusantara_arm64_fm_controller {
 nusantara_arm64_fm_store_t *store;
 char current_directory[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 nusantara_arm64_fm_view_item_t items[NUSANTARA_ARM64_FM_VIEW_MAX];
 size_t item_count;
 size_t selected_index;
 int has_selection;
 nusantara_arm64_fm_status_t last_status;
} nusantara_arm64_fm_controller_t;
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_init_v1(
 nusantara_arm64_fm_controller_t *controller,nusantara_arm64_fm_store_t *store,
 const char *directory);
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_refresh_v1(
 nusantara_arm64_fm_controller_t *controller);
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_select_v1(
 nusantara_arm64_fm_controller_t *controller,size_t item_index);
/* destination_directory is used by COPY/MOVE; new_name by RENAME; DELETE ignores both. */
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_dispatch_v1(
 nusantara_arm64_fm_controller_t *controller,nusantara_arm64_fm_action_t action,
 const char *destination_directory,const char *new_name);
#endif
