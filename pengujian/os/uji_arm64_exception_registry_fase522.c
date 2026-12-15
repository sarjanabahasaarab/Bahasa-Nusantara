/* SPDX-License-Identifier: Apache-2.0 */
#include "exception.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
typedef struct registration_attempt { uint64_t marker; int result; } registration_attempt_t;
static atomic_uint start_gate = ATOMIC_VAR_INIT(0u);
static nusantara_arm64_exception_frame_t *test_handler(void *context, nusantara_arm64_exception_frame_t *frame)
{
    frame->x[0] = *(const uint64_t *)context;
    return frame;
}
static void *register_handler(void *opaque)
{
    registration_attempt_t *attempt = (registration_attempt_t *)opaque;
    while (atomic_load_explicit(&start_gate, memory_order_acquire) == 0u) { }
    attempt->result = nusantara_arm64_exception_set_handler(test_handler, &attempt->marker);
    return 0;
}
int main(void)
{
    _Alignas(16) nusantara_arm64_exception_frame_t frame = {0};
    registration_attempt_t attempts[2] = {
        { UINT64_C(0x1122334455667788), 0 },
        { UINT64_C(0x8877665544332211), 0 }
    };
    pthread_t threads[2];
    int successes;
    uint64_t observed;
    if (nusantara_arm64_exception_set_handler(0, 0) != 0) return 1;
    if (nusantara_arm64_exception_dispatch(&frame) != 0) return 2;
    if (pthread_create(&threads[0], 0, register_handler, &attempts[0]) != 0) return 3;
    if (pthread_create(&threads[1], 0, register_handler, &attempts[1]) != 0) return 4;
    atomic_store_explicit(&start_gate, 1u, memory_order_release);
    (void)pthread_join(threads[0], 0);
    (void)pthread_join(threads[1], 0);
    successes = attempts[0].result + attempts[1].result;
    if (successes != 1) return 5;
    if (nusantara_arm64_exception_set_handler(test_handler, &attempts[0].marker) != 0) return 6;
    if (nusantara_arm64_exception_dispatch(0) != 0) return 7;
    if (nusantara_arm64_exception_dispatch(&frame) != &frame) return 8;
    observed = frame.x[0];
    if (observed != attempts[0].marker && observed != attempts[1].marker) return 9;
    puts("PASS: one-shot immutable exception registry and concurrent registration");
    return 0;
}
