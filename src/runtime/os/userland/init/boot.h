/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_USERLAND_INIT_BOOT_H
#define NUSANTARA_USERLAND_INIT_BOOT_H
#include "init.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Constructs and starts the versioned default userland service graph. */
nus_init_status_t nus_init_boot(nus_init_manager_t *,const nus_init_platform_t *);
#ifdef __cplusplus
}
#endif
#endif
