#ifndef JOKELAOS_NET_ARP_H
#define JOKELAOS_NET_ARP_H

#include <stdint.h>

typedef struct {
    uint16_t htype;
    uint16_t ptype;
    uint8_t  hlen;
    uint8_t  plen;
    uint16_t oper;
    uint8_t  sha[6];
    uint8_t  spa[4];
    uint8_t  tha[6];
    uint8_t  tpa[4];
} __attribute__((packed)) arp_packet_t;

void arp_handle_packet(const void *data, uint16_t len);
void arp_request(uint32_t target_ip);
int  arp_lookup(uint32_t ip, uint8_t *mac_out);

#endif
