#include "ipv4.h"
#include "net.h"
#include "icmp.h"
#include "arp.h"
#include "ethernet.h"
#include "kernel/serial.h"
#include "kernel/mem.h"

static uint16_t ip_id_counter;
static uint8_t  ip_pkt_buf[1500];

void ipv4_handle_packet(const void *data, uint16_t len) {
    if (len < sizeof(ipv4_header_t))
        return;

    const ipv4_header_t *ip = (const ipv4_header_t *)data;

    /* Basic validation */
    if ((ip->ver_ihl >> 4) != 4)
        return;

    uint32_t dst = ntohl(ip->dst_ip);
    if (dst != NET_IP && dst != 0xFFFFFFFF)
        return;  /* Not for us */

    uint8_t ihl = (ip->ver_ihl & 0x0F) * 4;
    const uint8_t *payload = (const uint8_t *)data + ihl;
    uint16_t payload_len = ntohs(ip->total_len) - ihl;

    uint32_t src = ntohl(ip->src_ip);

    switch (ip->protocol) {
    case IP_PROTO_ICMP:
        icmp_handle_packet(src, payload, payload_len);
        break;
    }
}

void ipv4_send(uint32_t dst_ip, uint8_t protocol,
               const void *payload, uint16_t payload_len) {
    uint16_t total = 20 + payload_len;
    if (total > sizeof(ip_pkt_buf))
        return;

    /* Determine next hop */
    uint32_t next_hop = dst_ip;
    if ((dst_ip & NET_MASK) != (NET_IP & NET_MASK))
        next_hop = NET_GATEWAY;

    /* ARP lookup */
    uint8_t dst_mac[6];
    if (arp_lookup(next_hop, dst_mac) < 0) {
        arp_request(next_hop);
        return;  /* Drop — ARP reply will come, retry later */
    }

    /* Build IPv4 header */
    ipv4_header_t *ip = (ipv4_header_t *)ip_pkt_buf;
    ip->ver_ihl    = 0x45;
    ip->tos        = 0;
    ip->total_len  = htons(total);
    ip->id         = htons(ip_id_counter++);
    ip->flags_frag = 0;
    ip->ttl        = 64;
    ip->protocol   = protocol;
    ip->checksum   = 0;
    ip->src_ip     = htonl(NET_IP);
    ip->dst_ip     = htonl(dst_ip);
    ip->checksum   = ip_checksum(ip, 20);

    memcpy(ip_pkt_buf + 20, payload, payload_len);

    ethernet_send_frame(dst_mac, ETH_TYPE_IPV4, ip_pkt_buf, total);
}
