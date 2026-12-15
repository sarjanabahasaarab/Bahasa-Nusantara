/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_IRQ_RUNTIME_EXCEPTION_H
#define NUSANTARA_ARM64_IRQ_RUNTIME_EXCEPTION_H

#include "exception.h"
#include "irq-runtime.h"

/*
 * Adapter for exception_router's per-CPU IRQ callback. The context must be
 * the current PE's initialized IRQ runtime and must match percpu.irq_scheduler.
 */
nusantara_arm64_exception_frame_t *
nusantara_arm64_irq_runtime_exception_dispatch(
    void *context, nusantara_arm64_exception_frame_t *frame);

#endif
