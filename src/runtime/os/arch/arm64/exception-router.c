/* SPDX-License-Identifier: Apache-2.0 */
#include "exception-router.h"
#include "percpu.h"

int nusantara_arm64_exception_router_prepare(
    nusantara_arm64_exception_router_t *router,
    nusantara_arm64_exception_handler_fn irq_handler, void *irq_context,
    nusantara_arm64_exception_handler_fn syscall_handler, void *syscall_context)
{
    if (router == 0 || router->initialized != 0u ||
        irq_handler == 0 || syscall_handler == 0)
        return 0;
    router->irq_handler = irq_handler;
    router->irq_context = irq_context;
    router->syscall_handler = syscall_handler;
    router->syscall_context = syscall_context;
    router->exception_return = 0;
    router->exception_return_context = 0;
    router->initialized = 1u;
    return 1;
}

static nusantara_arm64_exception_frame_t *percpu_exception_dispatch(
    void *unused, nusantara_arm64_exception_frame_t *frame)
{
    nusantara_arm64_percpu_t *cpu;
    nusantara_arm64_exception_router_t *router;
    (void)unused;
    if (frame == 0)
        return 0;
    cpu = nusantara_arm64_percpu_current();
    if (cpu == 0 || cpu->exception_router == 0)
        return 0;
    router = (nusantara_arm64_exception_router_t *)cpu->exception_router;
    if (router->initialized != 1u ||
        router->irq_context != cpu->irq_scheduler ||
        router->syscall_context != cpu->syscall_service)
        return 0;
    return nusantara_arm64_exception_router_dispatch(router, frame);
}

int nusantara_arm64_exception_router_bind_return_hook(
    nusantara_arm64_exception_router_t *router,
    nusantara_arm64_exception_return_fn hook, void *hook_context)
{
    if (router == 0 || router->initialized != 1u || hook == 0 ||
        hook_context == 0 || router->exception_return != 0 ||
        router->exception_return_context != 0)
        return 0;
    /* Boot-time only: callers must finish binding before CPU READY/dispatch. */
    router->exception_return_context = hook_context;
    router->exception_return = hook;
    return 1;
}

int nusantara_arm64_exception_router_enable_percpu_dispatch(void)
{
    return nusantara_arm64_exception_set_handler(percpu_exception_dispatch, 0);
}

int nusantara_arm64_exception_router_init(
    nusantara_arm64_exception_router_t *router,
    nusantara_arm64_exception_handler_fn irq_handler, void *irq_context,
    nusantara_arm64_exception_handler_fn syscall_handler, void *syscall_context)
{
    if (!nusantara_arm64_exception_router_prepare(
            router, irq_handler, irq_context, syscall_handler, syscall_context))
        return 0;
    return nusantara_arm64_exception_set_handler(
        nusantara_arm64_exception_router_dispatch, router);
}

nusantara_arm64_exception_frame_t *nusantara_arm64_exception_router_dispatch(
    void *context, nusantara_arm64_exception_frame_t *frame)
{
    nusantara_arm64_exception_router_t *router =
        (nusantara_arm64_exception_router_t *)context;
    if (router == 0 || router->initialized != 1u || frame == 0)
        return 0;
    nusantara_arm64_exception_frame_t *selected;
    if (frame->vector == 5u || frame->vector == 9u)
        selected = router->irq_handler(router->irq_context, frame);
    else if (frame->vector == 8u)
        selected = router->syscall_handler(router->syscall_context, frame);
    else
        return 0;

    if (selected == 0)
        return 0;
    /*
     * This is the final C-level policy point before exception_dispatch returns
     * the frame to the assembly restore path. Hooks only select a frame; ERET
     * remains exclusively in exception-vectors.S.
     */
    if (router->exception_return != 0)
        selected = router->exception_return(
            router->exception_return_context, selected);
    return selected;
}
