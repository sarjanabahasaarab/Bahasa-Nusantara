/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_COMPONENT_09_SYSTEM_SEED_CONTRACT_H
#define NUSANTARA_COMPONENT_09_SYSTEM_SEED_CONTRACT_H
typedef enum {
    NUS_SYSTEM_SEED_OK = 0,
    NUS_SYSTEM_SEED_INVALID = 1,
    NUS_SYSTEM_SEED_MISSING_DIRECTORY = 2,
    NUS_SYSTEM_SEED_MISSING_FILE = 3,
    NUS_SYSTEM_SEED_NOT_REGULAR = 4,
    NUS_SYSTEM_SEED_TOO_LARGE = 5,
    NUS_SYSTEM_SEED_CONTENT_INVALID = 6,
    NUS_SYSTEM_SEED_INIT_INVALID = 7
} nus_system_seed_result;
/* Validate release metadata and a bounded, static x86_64 ELF64 /init payload.
 * This validates the artifact only; it does not claim that the kernel launches it. */
nus_system_seed_result nus_system_seed_validate(void);
#endif
