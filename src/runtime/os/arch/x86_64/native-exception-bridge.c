/* SPDX-License-Identifier: Apache-2.0 */
#include "native-exception-bridge.h"

/*
 * BSP boot-time publication only. The BSP serializes preflight/install before
 * enabling exceptions or starting APs; runtime replacement is forbidden.
 */
static const nus_x86_64_exception_bridge_ops *bridge_ops;

int nus_x86_64_exception_bridge_can_install(
    const nus_x86_64_exception_bridge_ops *ops) {
    nus_x86_64_exception_dispatcher *dispatcher;
    if (ops == 0 || ops->resolve_current == 0 || ops->fatal == 0 ||
        bridge_ops != 0) return -1;
    dispatcher = ops->resolve_current(ops->context);
    if (dispatcher == 0 || dispatcher->initialized != 1u ||
        dispatcher->ops == 0) return -1;
    return 0;
}

int nus_x86_64_exception_bridge_install(
    const nus_x86_64_exception_bridge_ops *ops) {
    if (nus_x86_64_exception_bridge_can_install(ops) != 0) return -1;
    bridge_ops = ops;
    return 0;
}

void nus_x86_64_exception_dispatch(nus_x86_64_exception_frame *frame) {
    nus_x86_64_exception_dispatcher *dispatcher;
    nus_x86_64_exception_disposition disposition;
    if (bridge_ops == 0) {
        for (;;) { /* Fail closed: exception entry is unusable before install. */ }
    }
    dispatcher = bridge_ops->resolve_current(bridge_ops->context);
    if (dispatcher == 0) {
        bridge_ops->fatal(bridge_ops->context, frame,
                          NUS_X86_64_EXCEPTION_INVALID_FRAME);
        for (;;) { }
    }
    disposition = nus_x86_64_exception_dispatch_frame(dispatcher, frame);
    if (disposition != NUS_X86_64_EXCEPTION_HANDLED) {
        bridge_ops->fatal(bridge_ops->context, frame, disposition);
        for (;;) { }
    }
}
