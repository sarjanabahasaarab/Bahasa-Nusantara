/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "gicv3.h"

typedef struct sgi_mock { uint64_t value; uint32_t writes; uint32_t isbs; } sgi_mock_t;
static void write_sgi(void *context, uint64_t value) {
    sgi_mock_t *mock = context; mock->value = value; mock->writes++;
}
static void isb(void *context) { ((sgi_mock_t *)context)->isbs++; }

int main(void) {
    sgi_mock_t mock = {0};
    const nusantara_gicv3_sgi_transport_t transport = { &mock, write_sgi, isb };
    assert(nusantara_gicv3_send_sgi(&transport,
        UINT64_C(0x0000000100020304), 5u) == NUSANTARA_GICV3_OK);
    assert(mock.value == ((UINT64_C(1) << 48u) | (UINT64_C(2) << 32u) |
        (UINT64_C(5) << 24u) | (UINT64_C(3) << 16u) | (UINT64_C(1) << 4u)));
    assert(mock.writes == 1u && mock.isbs == 1u);
    assert(nusantara_gicv3_send_sgi(&transport, UINT64_C(0x25), 15u) ==
        NUSANTARA_GICV3_OK);
    assert(mock.value == ((UINT64_C(2) << 44u) |
        (UINT64_C(15) << 24u) | (UINT64_C(1) << 5u)));
    assert(mock.writes == 2u && mock.isbs == 2u);
    assert(nusantara_gicv3_send_sgi(&transport, 0u, 16u) ==
        NUSANTARA_GICV3_INVALID_IRQ);
    assert(nusantara_gicv3_send_sgi(&transport, UINT64_C(1) << 40u, 1u) ==
        NUSANTARA_GICV3_INVALID_AFFINITY);
    assert(nusantara_gicv3_send_sgi(0, 0u, 1u) ==
        NUSANTARA_GICV3_INVALID_ARGUMENT);
    assert(mock.writes == 2u);
#if !defined(__aarch64__)
    assert(nusantara_gicv3_send_sgi_native(0u, 1u) ==
        NUSANTARA_GICV3_UNSUPPORTED_HOST);
#endif
    puts("Phase 179: GICv3 SGI1R encoding and validation tests passed.");
    return 0;
}
