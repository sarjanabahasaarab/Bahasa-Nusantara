#ifndef NUSANTARA_OS_IPV4_H
#define NUSANTARA_OS_IPV4_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nus_net_status {
    NUS_NET_OK = 0,
    NUS_NET_INVALID_ARGUMENT = -1,
    NUS_NET_TRUNCATED = -2,
    NUS_NET_UNSUPPORTED = -3,
    NUS_NET_MALFORMED = -4,
    NUS_NET_BAD_CHECKSUM = -5
} nus_net_status;

typedef struct nus_eth_frame {
    const uint8_t *payload;
    size_t payload_length;
    uint16_t ether_type;
    uint8_t destination[6];
    uint8_t source[6];
    uint8_t vlan_present;
    uint16_t vlan_id;
} nus_eth_frame;

typedef struct nus_ipv4_packet {
    const uint8_t *payload;
    size_t payload_length;
    uint32_t source_address;      /* Network byte order as an integer. */
    uint32_t destination_address; /* Network byte order as an integer. */
    uint16_t total_length;
    uint16_t identification;
    uint16_t fragment_offset;
    uint8_t header_length;
    uint8_t ttl;
    uint8_t protocol;
    uint8_t more_fragments;
} nus_ipv4_packet;

typedef struct nus_udp_datagram {
    const uint8_t *payload;
    size_t payload_length;
    uint16_t source_port;
    uint16_t destination_port;
    uint16_t length;
} nus_udp_datagram;

/* Parse Ethernet II and at most one 802.1Q VLAN tag. No memory is allocated. */
nus_net_status nus_net_parse_ethernet(
    const uint8_t *frame, size_t frame_length, nus_eth_frame *result);

/* Parse and checksum-validate an IPv4 packet; options are length-checked. */
nus_net_status nus_net_parse_ipv4(
    const uint8_t *packet, size_t packet_length, nus_ipv4_packet *result);

/* Parse UDP within an IPv4 payload. A nonzero UDP checksum is verified. */
nus_net_status nus_net_parse_udp(
    const nus_ipv4_packet *ipv4, nus_udp_datagram *result);

/* Internet checksum (RFC 1071); returns the host-order 16-bit result. */
uint16_t nus_net_checksum(const uint8_t *bytes, size_t length);

#ifdef __cplusplus
}
#endif
#endif
