#ifndef JOKELAOS_NET_NET_H
#define JOKELAOS_NET_NET_H

#include <stdint.h>

/* Network configuration (host byte order) */
#define IP_ADDR(a,b,c,d) ((uint32_t)(a)<<24|(uint32_t)(b)<<16|(uint32_t)(c)<<8|(d))
#define NET_IP      IP_ADDR(10, 0, 2, 15)
#define NET_MASK    IP_ADDR(255, 255, 255, 0)
#define NET_GATEWAY IP_ADDR(10, 0, 2, 2)

/* Ethertypes */
#define ETH_TYPE_IPV4 0x0800
#define ETH_TYPE_ARP  0x0806

/* IP protocols */
#define IP_PROTO_ICMP 1

/* Byte-order conversion (x86 little-endian ↔ network big-endian) */
static inline uint16_t htons(uint16_t x) { return (x >> 8) | (x << 8); }
static inline uint32_t htonl(uint32_t x) {
    return ((x >> 24) & 0xFF) | ((x >> 8) & 0xFF00)
         | ((x << 8) & 0xFF0000) | ((x << 24) & 0xFF000000u);
}
#define ntohs(x) htons(x)
#define ntohl(x) htonl(x)

/* Read/write IP from byte arrays (network byte order in buffer → host order) */
static inline uint32_t read_ip(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16
         | (uint32_t)p[2] << 8 | p[3];
}
static inline void write_ip(uint8_t *p, uint32_t ip) {
    p[0] = (ip >> 24) & 0xFF;
    p[1] = (ip >> 16) & 0xFF;
    p[2] = (ip >> 8)  & 0xFF;
    p[3] = ip & 0xFF;
}

/* Internet checksum (used by IPv4 and ICMP) */
static inline uint16_t ip_checksum(const void *data, uint16_t len) {
    const uint16_t *p = data;
    uint32_t sum = 0;
    while (len > 1) { sum += *p++; len -= 2; }
    if (len) sum += *(const uint8_t *)p;
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)~sum;
}

void net_init(void);
void net_print_ip(uint32_t ip);

#endif
