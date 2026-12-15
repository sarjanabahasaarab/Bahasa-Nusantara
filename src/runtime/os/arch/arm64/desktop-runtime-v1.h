/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_RUNTIME_V1_H
#define NUSANTARA_ARM64_DESKTOP_RUNTIME_V1_H
#include <stddef.h>
#include <stdint.h>
#include "desktop-input-router-v1.h"
typedef struct nusantara_arm64_desktop_runtime_v1 {
 nusantara_arm64_window_manager_v1_t windows;
 nusantara_arm64_desktop_input_router_v1_t input;
 uint64_t pump_count,consumed_events;
 uint32_t redraw_pending;
} nusantara_arm64_desktop_runtime_v1_t;
typedef enum nusantara_arm64_desktop_runtime_status {
 NUSANTARA_ARM64_DESKTOP_RUNTIME_OK = 0,
 NUSANTARA_ARM64_DESKTOP_RUNTIME_INVALID_ARGUMENT,
 NUSANTARA_ARM64_DESKTOP_RUNTIME_WINDOW_ERROR,
 NUSANTARA_ARM64_DESKTOP_RUNTIME_INPUT_ERROR,
 NUSANTARA_ARM64_DESKTOP_RUNTIME_RENDER_ERROR
} nusantara_arm64_desktop_runtime_status_t;
typedef int (*nusantara_arm64_desktop_runtime_redraw_fn_v1)(void *,const nusantara_arm64_window_manager_v1_t *,uint32_t);
typedef struct nusantara_arm64_desktop_runtime_step_result_v1 {
 size_t events_processed;
 uint32_t render_attempted;
 uint32_t render_succeeded;
 nusantara_arm64_desktop_runtime_status_t input_status;
 nusantara_arm64_desktop_runtime_status_t render_status;
} nusantara_arm64_desktop_runtime_step_result_v1_t;
/* Fixed-capacity coordinator. The caller serializes every API call. */
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_init_v1(nusantara_arm64_desktop_runtime_v1_t *,uint32_t,uint32_t,uint32_t);
/* Updates a custom title and schedules one desktop redraw only when it changes. */
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_set_window_title_v1(nusantara_arm64_desktop_runtime_v1_t *,uint32_t,const char *);
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_enqueue_v1(nusantara_arm64_desktop_runtime_v1_t *,const nusantara_arm64_desktop_input_event_v1_t *);
/* Bounded pump. Hardware acquisition remains the responsibility of drivers. */
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_pump_v1(nusantara_arm64_desktop_runtime_v1_t *,size_t,size_t *);
/* Calls the renderer only when redraw is pending. Failed renders retain the request. */
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_render_pending_v1(nusantara_arm64_desktop_runtime_v1_t *,nusantara_arm64_desktop_runtime_redraw_fn_v1,void *);
/* One serialized frame: process at most event_budget queued inputs, then render
 * any resulting or previously pending redraw. Hardware polling is supplied by
 * the caller before this function. A failed render keeps redraw_pending set. */
nusantara_arm64_desktop_runtime_status_t nusantara_arm64_desktop_runtime_step_v1(nusantara_arm64_desktop_runtime_v1_t *,size_t,nusantara_arm64_desktop_runtime_redraw_fn_v1,void *,nusantara_arm64_desktop_runtime_step_result_v1_t *);
/* Legacy consume-only API; prefer render_pending or step when a renderer is available. */
int nusantara_arm64_desktop_runtime_take_redraw_v1(nusantara_arm64_desktop_runtime_v1_t *);
#endif
