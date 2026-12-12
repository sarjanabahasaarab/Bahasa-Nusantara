/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_V1_H
#define NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-input-router-v1.h"
typedef enum nusantara_arm64_desktop_event_pump_status {
 NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_OK = 0,
 NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_INVALID_ARGUMENT,
 NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_INPUT_ERROR,
 NUSANTARA_ARM64_DESKTOP_EVENT_PUMP_RENDER_ERROR
} nusantara_arm64_desktop_event_pump_status_t;
typedef int (*nusantara_arm64_desktop_redraw_fn_v1)(
 void *context,const nusantara_arm64_window_manager_v1_t *manager,
 uint32_t workspace);
typedef struct nusantara_arm64_desktop_event_pump_result_v1 {
 size_t events_processed;
 uint32_t redraw_pending;
 uint32_t render_attempted;
 uint32_t render_succeeded;
 nusantara_arm64_desktop_input_status_t input_status;
} nusantara_arm64_desktop_event_pump_result_v1_t;
/* One bounded, non-blocking iteration. The caller owns scheduling, hardware
 * event collection, and serialization of router/window-manager access.
 * A null redraw callback leaves redraw_pending set for a later frame owner. */
nusantara_arm64_desktop_event_pump_status_t
nusantara_arm64_desktop_event_pump_run_once_v1(
 nusantara_arm64_desktop_input_router_v1_t *router,
 nusantara_arm64_window_manager_v1_t *manager,
 size_t event_budget,
 nusantara_arm64_desktop_redraw_fn_v1 redraw,
 void *redraw_context,
 nusantara_arm64_desktop_event_pump_result_v1_t *result);
#endif
