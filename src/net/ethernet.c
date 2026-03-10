#include "ethernet.h"
#include "net.h"
#include "arp.h"
#include "ipv4.h"
#include "kernel/serial.h"
#include "kernel/mem.h"
#include "drivers/rtl8139.h"

static uint8_t frame_buf[1536];

void ethernet_handle_frame(const void *data, uint16_t len) {
    if (len < sizeof(eth_header_t))
        return;

    const eth_header_t *hdr = (const eth_header_t *)data;
    const uint8_t *payload = (const uint8_t *)data + sizeof(eth_header_t);
    uint16_t payload_len = len - sizeof(eth_header_t);

    switch (ntohs(hdr->ethertype)) {
    case ETH_TYPE_ARP:
        arp_handle_packet(payload, payload_len);
        break;
    case ETH_TYPE_IPV4:
        ipv4_handle_packet(payload, payload_len);
        break;
    }
}

void ethernet_send_frame(const uint8_t *dest, uint16_t ethertype,
                          const void *payload, uint16_t payload_len) {
    if (sizeof(eth_header_t) + payload_len > sizeof(frame_buf))
        return;

    eth_header_t *hdr = (eth_header_t *)frame_buf;
    memcpy(hdr->dest, dest, 6);
    rtl8139_get_mac(hdr->src);
    hdr->ethertype = htons(ethertype);
    memcpy(frame_buf + sizeof(eth_header_t), payload, payload_len);

    rtl8139_send(frame_buf, sizeof(eth_header_t) + payload_len);
}
