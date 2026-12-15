/* SPDX-License-Identifier: Apache-2.0 */
#include "irq-runtime-exception.h"

nusantara_arm64_exception_frame_t *
nusantara_arm64_irq_runtime_exception_dispatch(
    void *context, nusantara_arm64_exception_frame_t *frame)
{
    nusantara_arm64_irq_runtime_t *runtime =
        (nusantara_arm64_irq_runtime_t *)context;
    nusantara_arm64_irq_runtime_status_t status;

    if (runtime == 0 || frame == 0 ||
        (frame->vector != 5u && frame->vector != 9u))
        return 0;

    status = nusantara_arm64_irq_runtime_handle_one(runtime);
    if (status == NUSANTARA_ARM64_IRQ_RUNTIME_INVALID_ARGUMENT ||
        status == NUSANTARA_ARM64_IRQ_RUNTIME_NOT_INITIALIZED)
        return 0;

    /*
     * SPURIOUS is a valid no-EOI path; all acknowledged non-spurious
     * interrupts are EOI'd by handle_one before this frame is returned.
     * The adapter deliberately does not select a different task frame.
     */
    return frame;
}
