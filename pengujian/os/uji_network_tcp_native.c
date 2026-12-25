#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/network/ipv4.h"

static void put_be16(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void put_be32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static void make_tcp_segment(uint8_t tcp[24]) {
    uint8_t checksum_input[36] = {0};
    memset(tcp, 0, 24u);
    put_be16(tcp, 12345u);
    put_be16(tcp + 2u, 443u);
    put_be32(tcp + 4u, 0x10203040u);
    put_be32(tcp + 8u, 0x50607080u);
    tcp[12u] = 0x50u; /* 5 x 32-bit words, no reserved bits. */
    tcp[13u] = (uint8_t)(NUS_TCP_SYN | NUS_TCP_ACK);
    put_be16(tcp + 14u, 4096u);
    tcp[20u] = 't';
    tcp[21u] = 'e';
    tcp[22u] = 's';
    tcp[23u] = 't';

    put_be32(checksum_input, 0x0A000001u);
    put_be32(checksum_input + 4u, 0x0A000002u);
    checksum_input[9u] = 6u;
    put_be16(checksum_input + 10u, 24u);
    memcpy(checksum_input + 12u, tcp, 24u);
    put_be16(tcp + 16u, nus_net_checksum(checksum_input, sizeof checksum_input));
}

int main(void) {
    uint8_t tcp[24];
    nus_ipv4_packet ipv4 = {0};
    nus_tcp_segment parsed;

    make_tcp_segment(tcp);
    ipv4.payload = tcp;
    ipv4.payload_length = sizeof tcp;
    ipv4.source_address = 0x0A000001u;
    ipv4.destination_address = 0x0A000002u;
    ipv4.protocol = 6u;

    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_OK);
    assert(parsed.source_port == 12345u && parsed.destination_port == 443u);
    assert(parsed.sequence_number == 0x10203040u);
    assert(parsed.acknowledgment_number == 0x50607080u);
    assert(parsed.header_length == 20u && parsed.payload_length == 4u);
    assert(memcmp(parsed.payload, "test", 4u) == 0);
    assert((parsed.flags & (NUS_TCP_SYN | NUS_TCP_ACK)) ==
           (NUS_TCP_SYN | NUS_TCP_ACK));
    assert(parsed.window_size == 4096u);

    assert(nus_net_parse_tcp(NULL, &parsed) == NUS_NET_INVALID_ARGUMENT);
    assert(nus_net_parse_tcp(&ipv4, NULL) == NUS_NET_INVALID_ARGUMENT);

    ipv4.protocol = 17u;
    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_UNSUPPORTED);
    ipv4.protocol = 6u;
    ipv4.fragment_offset = 1u;
    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_UNSUPPORTED);
    ipv4.fragment_offset = 0u;
    ipv4.more_fragments = 1u;
    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_UNSUPPORTED);
    ipv4.more_fragments = 0u;

    ipv4.payload_length = 19u;
    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_TRUNCATED);
    ipv4.payload_length = sizeof tcp;

    tcp[12u] = 0x40u; /* Invalid data offset. */
    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_MALFORMED);
    tcp[12u] = 0x50u;
    tcp[12u] |= 0x02u; /* Reserved bit must be zero. */
    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_MALFORMED);
    tcp[12u] = 0x50u;

    tcp[23u] ^= 0x01u;
    assert(nus_net_parse_tcp(&ipv4, &parsed) == NUS_NET_BAD_CHECKSUM);
    return 0;
}
