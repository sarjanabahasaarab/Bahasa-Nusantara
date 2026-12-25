#include "ipv4.h"

#define NUS_ETH_HEADER_SIZE 14u
#define NUS_VLAN_HEADER_SIZE 4u
#define NUS_ETHERTYPE_IPV4 0x0800u
#define NUS_ETHERTYPE_VLAN 0x8100u
#define NUS_ETHERTYPE_QINQ 0x88A8u
#define NUS_IPV4_MIN_HEADER 20u
#define NUS_IPV4_MAX_HEADER 60u
#define NUS_IPPROTO_UDP 17u
#define NUS_UDP_HEADER_SIZE 8u

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint32_t checksum_accumulate(uint32_t sum, const uint8_t *bytes,
                                    size_t length)
{
    while (length >= 2u) {
        sum += read_be16(bytes);
        bytes += 2;
        length -= 2u;
    }
    if (length != 0u) {
        sum += (uint16_t)((uint16_t)bytes[0] << 8);
    }
    while ((sum >> 16) != 0u) {
        sum = (sum & 0xFFFFu) + (sum >> 16);
    }
    return sum;
}

uint16_t nus_net_checksum(const uint8_t *bytes, size_t length)
{
    uint32_t sum;
    if (bytes == NULL && length != 0u) {
        return 0u;
    }
    sum = checksum_accumulate(0u, bytes, length);
    return (uint16_t)(~sum & 0xFFFFu);
}

nus_net_status nus_net_parse_ethernet(const uint8_t *frame,
                                      size_t frame_length,
                                      nus_eth_frame *result)
{
    size_t offset = NUS_ETH_HEADER_SIZE;
    uint16_t ether_type;
    uint16_t tci;

    if (frame == NULL || result == NULL) {
        return NUS_NET_INVALID_ARGUMENT;
    }
    if (frame_length < NUS_ETH_HEADER_SIZE) {
        return NUS_NET_TRUNCATED;
    }

    for (size_t i = 0u; i < 6u; ++i) {
        result->destination[i] = frame[i];
        result->source[i] = frame[6u + i];
    }
    ether_type = read_be16(frame + 12u);
    result->vlan_present = 0u;
    result->vlan_id = 0u;

    if (ether_type == NUS_ETHERTYPE_VLAN || ether_type == NUS_ETHERTYPE_QINQ) {
        if (frame_length < NUS_ETH_HEADER_SIZE + NUS_VLAN_HEADER_SIZE) {
            return NUS_NET_TRUNCATED;
        }
        tci = read_be16(frame + 14u);
        result->vlan_present = 1u;
        result->vlan_id = (uint16_t)(tci & 0x0FFFu);
        ether_type = read_be16(frame + 16u);
        offset += NUS_VLAN_HEADER_SIZE;
        if (ether_type == NUS_ETHERTYPE_VLAN || ether_type == NUS_ETHERTYPE_QINQ) {
            return NUS_NET_UNSUPPORTED; /* Stacked VLAN is not implemented. */
        }
    }

    result->ether_type = ether_type;
    result->payload = frame + offset;
    result->payload_length = frame_length - offset;
    return NUS_NET_OK;
}

nus_net_status nus_net_parse_ipv4(const uint8_t *packet,
                                  size_t packet_length,
                                  nus_ipv4_packet *result)
{
    uint8_t version;
    uint8_t ihl;
    size_t header_length;
    uint16_t total_length;
    uint16_t fragment;

    if (packet == NULL || result == NULL) {
        return NUS_NET_INVALID_ARGUMENT;
    }
    if (packet_length < NUS_IPV4_MIN_HEADER) {
        return NUS_NET_TRUNCATED;
    }

    version = (uint8_t)(packet[0] >> 4);
    ihl = (uint8_t)(packet[0] & 0x0Fu);
    if (version != 4u || ihl < 5u) {
        return NUS_NET_MALFORMED;
    }
    header_length = (size_t)ihl * 4u;
    if (header_length > NUS_IPV4_MAX_HEADER) {
        return NUS_NET_MALFORMED;
    }
    if (packet_length < header_length) {
        return NUS_NET_TRUNCATED;
    }

    total_length = read_be16(packet + 2u);
    if ((size_t)total_length < header_length) {
        return NUS_NET_MALFORMED;
    }
    if ((size_t)total_length > packet_length) {
        return NUS_NET_TRUNCATED;
    }
    if (nus_net_checksum(packet, header_length) != 0u) {
        return NUS_NET_BAD_CHECKSUM;
    }

    fragment = read_be16(packet + 6u);
    result->payload = packet + header_length;
    result->payload_length = (size_t)total_length - header_length;
    result->source_address = read_be32(packet + 12u);
    result->destination_address = read_be32(packet + 16u);
    result->total_length = total_length;
    result->identification = read_be16(packet + 4u);
    result->fragment_offset = (uint16_t)(fragment & 0x1FFFu);
    result->more_fragments = (uint8_t)((fragment & 0x2000u) != 0u);
    result->header_length = (uint8_t)header_length;
    result->ttl = packet[8u];
    result->protocol = packet[9u];
    return NUS_NET_OK;
}

nus_net_status nus_net_parse_udp(const nus_ipv4_packet *ipv4,
                                 nus_udp_datagram *result)
{
    const uint8_t *udp;
    uint16_t udp_length;
    uint16_t supplied_checksum;
    uint32_t sum;

    if (ipv4 == NULL || result == NULL || ipv4->payload == NULL) {
        return NUS_NET_INVALID_ARGUMENT;
    }
    if (ipv4->protocol != NUS_IPPROTO_UDP) {
        return NUS_NET_UNSUPPORTED;
    }
    /* Fragment reassembly belongs to a separate layer; never parse a fragment. */
    if (ipv4->fragment_offset != 0u || ipv4->more_fragments != 0u) {
        return NUS_NET_UNSUPPORTED;
    }
    if (ipv4->payload_length < NUS_UDP_HEADER_SIZE) {
        return NUS_NET_TRUNCATED;
    }

    udp = ipv4->payload;
    udp_length = read_be16(udp + 4u);
    if (udp_length < NUS_UDP_HEADER_SIZE) {
        return NUS_NET_MALFORMED;
    }
    if ((size_t)udp_length > ipv4->payload_length) {
        return NUS_NET_TRUNCATED;
    }

    supplied_checksum = read_be16(udp + 6u);
    if (supplied_checksum != 0u) {
        sum = 0u;
        sum += (ipv4->source_address >> 16) & 0xFFFFu;
        sum += ipv4->source_address & 0xFFFFu;
        sum += (ipv4->destination_address >> 16) & 0xFFFFu;
        sum += ipv4->destination_address & 0xFFFFu;
        sum += NUS_IPPROTO_UDP;
        sum += udp_length;
        sum = checksum_accumulate(sum, udp, udp_length);
        if (sum != 0xFFFFu) {
            return NUS_NET_BAD_CHECKSUM;
        }
    }

    result->source_port = read_be16(udp);
    result->destination_port = read_be16(udp + 2u);
    result->length = udp_length;
    result->payload = udp + NUS_UDP_HEADER_SIZE;
    result->payload_length = (size_t)udp_length - NUS_UDP_HEADER_SIZE;
    return NUS_NET_OK;
}

#define NUS_IPPROTO_TCP 6u
#define NUS_TCP_MIN_HEADER_SIZE 20u
#define NUS_TCP_MAX_HEADER_SIZE 60u

nus_net_status nus_net_parse_tcp(const nus_ipv4_packet *ipv4,
                                 nus_tcp_segment *result)
{
    const uint8_t *tcp;
    uint8_t data_offset;
    size_t header_length;
    uint32_t sum;

    if (ipv4 == NULL || result == NULL || ipv4->payload == NULL)
        return NUS_NET_INVALID_ARGUMENT;
    if (ipv4->protocol != NUS_IPPROTO_TCP)
        return NUS_NET_UNSUPPORTED;
    /* Reassembly is deliberately outside this bounded parser. */
    if (ipv4->fragment_offset != 0u || ipv4->more_fragments != 0u)
        return NUS_NET_UNSUPPORTED;
    if (ipv4->payload_length < NUS_TCP_MIN_HEADER_SIZE)
        return NUS_NET_TRUNCATED;
    if (ipv4->payload_length > UINT16_MAX)
        return NUS_NET_MALFORMED;

    tcp = ipv4->payload;
    data_offset = (uint8_t)(tcp[12u] >> 4);
    if (data_offset < 5u)
        return NUS_NET_MALFORMED;
    header_length = (size_t)data_offset * 4u;
    if (header_length > NUS_TCP_MAX_HEADER_SIZE)
        return NUS_NET_MALFORMED;
    if (header_length > ipv4->payload_length)
        return NUS_NET_TRUNCATED;
    /* The three reserved bits must be zero; NS is retained as a flag. */
    if ((tcp[12u] & 0x0Eu) != 0u)
        return NUS_NET_MALFORMED;

    /* TCP checksum is mandatory and covers the complete IPv4 payload. */
    sum = 0u;
    sum += (ipv4->source_address >> 16) & 0xFFFFu;
    sum += ipv4->source_address & 0xFFFFu;
    sum += (ipv4->destination_address >> 16) & 0xFFFFu;
    sum += ipv4->destination_address & 0xFFFFu;
    sum += NUS_IPPROTO_TCP;
    sum += (uint32_t)ipv4->payload_length;
    sum = checksum_accumulate(sum, tcp, ipv4->payload_length);
    if (sum != 0xFFFFu)
        return NUS_NET_BAD_CHECKSUM;

    result->source_port = read_be16(tcp);
    result->destination_port = read_be16(tcp + 2u);
    result->sequence_number = read_be32(tcp + 4u);
    result->acknowledgment_number = read_be32(tcp + 8u);
    result->header_length = (uint8_t)header_length;
    result->flags = (uint16_t)(((uint16_t)(tcp[12u] & 0x01u) << 8) |
                               (uint16_t)tcp[13u]);
    result->window_size = read_be16(tcp + 14u);
    result->urgent_pointer = read_be16(tcp + 18u);
    result->payload = tcp + header_length;
    result->payload_length = ipv4->payload_length - header_length;
    return NUS_NET_OK;
}
