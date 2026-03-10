#ifndef JOKELAOS_NET_ICMP_H
#define JOKELAOS_NET_ICMP_H

#include <stdint.h>

typedef struct {
    uint8_t  type;
    uint8_t  code;
    uint16_t checksum;
    uint16_t id;
    uint16_t seq;
} __attribute__((packed)) icmp_header_t;

void icmp_handle_packet(uint32_t src_ip, const void *data, uint16_t len);
void ping_send(uint32_t dst_ip);

#endif
