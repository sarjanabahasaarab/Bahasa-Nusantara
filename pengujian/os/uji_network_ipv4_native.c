#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../src/runtime/os/network/ipv4.h"

static void test_ethernet(void)
{
    const uint8_t frame[] = {
        0,1,2,3,4,5, 6,7,8,9,10,11, 0x08,0x00, 0x45,0,0,0
    };
    nus_eth_frame parsed;
    assert(nus_net_parse_ethernet(frame, sizeof(frame), &parsed) == NUS_NET_OK);
    assert(parsed.ether_type == 0x0800u);
    assert(parsed.payload_length == 4u);
    assert(parsed.source[0] == 6u);

    assert(nus_net_parse_ethernet(frame, 13u, &parsed) == NUS_NET_TRUNCATED);
    assert(nus_net_parse_ethernet(NULL, sizeof(frame), &parsed) == NUS_NET_INVALID_ARGUMENT);
}

static void test_vlan(void)
{
    const uint8_t frame[] = {
        0,1,2,3,4,5, 6,7,8,9,10,11, 0x81,0x00,
        0x00,0x2A, 0x08,0x00, 0x45
    };
    nus_eth_frame parsed;
    assert(nus_net_parse_ethernet(frame, sizeof(frame), &parsed) == NUS_NET_OK);
    assert(parsed.vlan_present == 1u);
    assert(parsed.vlan_id == 42u);
    assert(parsed.ether_type == 0x0800u);
    assert(parsed.payload_length == 1u);
}

static void test_ipv4(void)
{
    /* IPv4 header for 10.0.0.1 -> 10.0.0.2, protocol UDP, no payload. */
    uint8_t packet[20] = {
        0x45,0x00, 0x00,0x14, 0x12,0x34, 0x00,0x00,
        64,17, 0,0, 10,0,0,1, 10,0,0,2
    };
    nus_ipv4_packet parsed;
    uint16_t checksum = nus_net_checksum(packet, sizeof(packet));
    packet[10] = (uint8_t)(checksum >> 8);
    packet[11] = (uint8_t)checksum;

    assert(nus_net_parse_ipv4(packet, sizeof(packet), &parsed) == NUS_NET_OK);
    assert(parsed.protocol == 17u);
    assert(parsed.header_length == 20u);
    assert(parsed.payload_length == 0u);
    assert(parsed.ttl == 64u);

    packet[0] = 0x65;
    assert(nus_net_parse_ipv4(packet, sizeof(packet), &parsed) == NUS_NET_MALFORMED);
    packet[0] = 0x45;
    packet[10] ^= 1u;
    assert(nus_net_parse_ipv4(packet, sizeof(packet), &parsed) == NUS_NET_BAD_CHECKSUM);
    assert(nus_net_parse_ipv4(packet, 19u, &parsed) == NUS_NET_TRUNCATED);
}

static void test_udp(void)
{
    uint8_t udp_bytes[8] = {0x1F,0x90, 0x00,0x35, 0x00,0x08, 0,0};
    nus_ipv4_packet ip;
    nus_udp_datagram udp;
    memset(&ip, 0, sizeof(ip));
    ip.protocol = 17u;
    ip.payload = udp_bytes;
    ip.payload_length = sizeof(udp_bytes);

    assert(nus_net_parse_udp(&ip, &udp) == NUS_NET_OK);
    assert(udp.source_port == 8080u);
    assert(udp.destination_port == 53u);
    assert(udp.payload_length == 0u);

    udp_bytes[5] = 7u;
    assert(nus_net_parse_udp(&ip, &udp) == NUS_NET_MALFORMED);
    udp_bytes[5] = 8u;
    ip.fragment_offset = 1u;
    assert(nus_net_parse_udp(&ip, &udp) == NUS_NET_UNSUPPORTED);
}

int main(void)
{
    test_ethernet();
    test_vlan();
    test_ipv4();
    test_udp();
    puts("[LULUS] Parser Ethernet/VLAN/IPv4/UDP native.");
    return 0;
}
