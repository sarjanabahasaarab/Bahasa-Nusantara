/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_USERLAND_INIT_H
#define NUSANTARA_USERLAND_INIT_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_INIT_MAX_SERVICES 32u
#define NUS_INIT_NAME_MAX 31u
#define NUS_INIT_PATH_MAX 95u
#define NUS_INIT_MAX_RESTARTS 8u
typedef enum nus_init_restart_policy { NUS_INIT_RESTART_NEVER=0, NUS_INIT_RESTART_ON_FAILURE=1, NUS_INIT_RESTART_ALWAYS=2 } nus_init_restart_policy_t;
typedef enum nus_init_service_state { NUS_INIT_SERVICE_STOPPED=0, NUS_INIT_SERVICE_STARTING, NUS_INIT_SERVICE_RUNNING, NUS_INIT_SERVICE_BACKOFF, NUS_INIT_SERVICE_STOPPING, NUS_INIT_SERVICE_FAILED } nus_init_service_state_t;
typedef enum nus_init_status { NUS_INIT_OK=0, NUS_INIT_INVALID_ARGUMENT, NUS_INIT_FULL, NUS_INIT_DUPLICATE, NUS_INIT_DEPENDENCY_ERROR, NUS_INIT_CYCLE, NUS_INIT_SPAWN_FAILED, NUS_INIT_NOT_FOUND, NUS_INIT_INVALID_STATE, NUS_INIT_LIMIT_REACHED, NUS_INIT_PLATFORM_ERROR } nus_init_status_t;
typedef struct nus_init_service_spec { const char *name; const char *executable; const char *const *argv; size_t argc; uint32_t dependencies; uint8_t required; nus_init_restart_policy_t restart; uint8_t restart_limit; uint64_t restart_delay_ticks; } nus_init_service_spec_t;
typedef struct nus_init_platform { void *context; int (*spawn)(void *,const char *,const char *const *,size_t,uint64_t *); int (*poll)(void *,uint64_t,int *,int *); int (*terminate)(void *,uint64_t,uint64_t); void (*log)(void *,uint32_t,const char *,const char *); uint64_t (*now)(void *); } nus_init_platform_t;
typedef struct nus_init_service { char name[NUS_INIT_NAME_MAX+1u]; char executable[NUS_INIT_PATH_MAX+1u]; const char *const *argv; size_t argc; uint32_t dependencies; uint64_t pid; uint64_t restart_at; uint64_t restart_delay; uint32_t starts; uint32_t failures; uint8_t required; uint8_t restart_limit; uint8_t restart_policy; uint8_t state; } nus_init_service_t;
typedef struct nus_init_manager { nus_init_platform_t platform; nus_init_service_t services[NUS_INIT_MAX_SERVICES]; size_t count; uint32_t started_mask; uint32_t failed_mask; uint8_t shutting_down; uint8_t initialized; } nus_init_manager_t;
nus_init_status_t nus_init_manager_init(nus_init_manager_t *,const nus_init_platform_t *);
nus_init_status_t nus_init_register(nus_init_manager_t *,const nus_init_service_spec_t *,uint32_t *);
nus_init_status_t nus_init_start_all(nus_init_manager_t *);
nus_init_status_t nus_init_start_service(nus_init_manager_t *,uint32_t);
nus_init_status_t nus_init_poll(nus_init_manager_t *);
nus_init_status_t nus_init_shutdown(nus_init_manager_t *,uint64_t);
const nus_init_service_t *nus_init_find(const nus_init_manager_t *,const char *);
#ifdef __cplusplus
}
#endif
#endif
