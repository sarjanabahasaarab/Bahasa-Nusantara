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
    uint32_t source_address;
    uint32_t destination_address;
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

typedef struct nus_tcp_segment {
    const uint8_t *payload;
    size_t payload_length;
    uint32_t sequence_number;
    uint32_t acknowledgment_number;
    uint16_t source_port;
    uint16_t destination_port;
    uint16_t window_size;
    uint16_t urgent_pointer;
    uint16_t flags; /* NS is bit 8; CWR..FIN occupy bits 7..0. */
    uint8_t header_length;
} nus_tcp_segment;

enum {
    NUS_TCP_FIN = 0x001u,
    NUS_TCP_SYN = 0x002u,
    NUS_TCP_RST = 0x004u,
    NUS_TCP_PSH = 0x008u,
    NUS_TCP_ACK = 0x010u,
    NUS_TCP_URG = 0x020u,
    NUS_TCP_ECE = 0x040u,
    NUS_TCP_CWR = 0x080u,
    NUS_TCP_NS  = 0x100u
};

nus_net_status nus_net_parse_ethernet(
    const uint8_t *frame, size_t frame_length, nus_eth_frame *result);
nus_net_status nus_net_parse_ipv4(
    const uint8_t *packet, size_t packet_length, nus_ipv4_packet *result);
nus_net_status nus_net_parse_udp(
    const nus_ipv4_packet *ipv4, nus_udp_datagram *result);
/* Parses an unfragmented TCP segment and verifies its IPv4 pseudo-header checksum. */
nus_net_status nus_net_parse_tcp(
    const nus_ipv4_packet *ipv4, nus_tcp_segment *result);
uint16_t nus_net_checksum(const uint8_t *bytes, size_t length);

#ifdef __cplusplus
}
#endif
#endif
