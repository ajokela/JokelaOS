#ifndef JOKELAOS_NET_IPV4_H
#define JOKELAOS_NET_IPV4_H

#include <stdint.h>

typedef struct {
    uint8_t  ver_ihl;
    uint8_t  tos;
    uint16_t total_len;
    uint16_t id;
    uint16_t flags_frag;
    uint8_t  ttl;
    uint8_t  protocol;
    uint16_t checksum;
    uint32_t src_ip;
    uint32_t dst_ip;
} __attribute__((packed)) ipv4_header_t;

void ipv4_handle_packet(const void *data, uint16_t len);
void ipv4_send(uint32_t dst_ip, uint8_t protocol,
               const void *payload, uint16_t payload_len);

#endif
