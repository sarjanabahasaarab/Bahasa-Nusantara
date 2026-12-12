/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_FILE_MANAGER_EVENTS_V1_H
#define NUSANTARA_ARM64_DESKTOP_FILE_MANAGER_EVENTS_V1_H
#include "desktop-input-router-v1.h"
#include "file-manager-event-bridge-v1.h"
typedef enum nusantara_arm64_desktop_fm_route_status {
 NUSANTARA_ARM64_DESKTOP_FM_ROUTE_OK=0,
 NUSANTARA_ARM64_DESKTOP_FM_ROUTE_INVALID_ARGUMENT,
 NUSANTARA_ARM64_DESKTOP_FM_ROUTE_DESKTOP_ERROR,
 NUSANTARA_ARM64_DESKTOP_FM_ROUTE_FILE_MANAGER_ERROR
} nusantara_arm64_desktop_fm_route_status_t;
typedef struct nusantara_arm64_desktop_fm_route_result {
 int delivered_to_file_manager;
 nusantara_arm64_fm_bridge_result_t file_manager_result;
} nusantara_arm64_desktop_fm_route_result_t;
/* Enqueues/processes one normalized desktop event, then forwards supported
 * events to File Manager only when its application window is active. */
nusantara_arm64_desktop_fm_route_status_t
nusantara_arm64_desktop_file_manager_route_event_v1(
 nusantara_arm64_desktop_input_router_v1_t *router,
 nusantara_arm64_window_manager_v1_t *windows,
 nusantara_arm64_fm_event_bridge_t *file_manager,
 const nusantara_arm64_desktop_input_event_v1_t *event,
 nusantara_arm64_desktop_fm_route_result_t *result);
#endif
