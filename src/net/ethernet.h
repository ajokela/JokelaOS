#ifndef JOKELAOS_NET_ETHERNET_H
#define JOKELAOS_NET_ETHERNET_H

#include <stdint.h>

typedef struct {
    uint8_t  dest[6];
    uint8_t  src[6];
    uint16_t ethertype;
} __attribute__((packed)) eth_header_t;

void ethernet_handle_frame(const void *data, uint16_t len);
void ethernet_send_frame(const uint8_t *dest, uint16_t ethertype,
                          const void *payload, uint16_t payload_len);

#endif
