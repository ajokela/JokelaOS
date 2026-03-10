#include "arp.h"
#include "net.h"
#include "ethernet.h"
#include "kernel/serial.h"
#include "kernel/mem.h"
#include "drivers/rtl8139.h"

#define ARP_TABLE_SIZE 16

typedef struct {
    uint32_t ip;
    uint8_t  mac[6];
    uint8_t  valid;
} arp_entry_t;

static arp_entry_t arp_table[ARP_TABLE_SIZE];

static void arp_table_update(uint32_t ip, const uint8_t *mac) {
    /* Update existing entry */
    for (int i = 0; i < ARP_TABLE_SIZE; i++) {
        if (arp_table[i].valid && arp_table[i].ip == ip) {
            memcpy(arp_table[i].mac, mac, 6);
            return;
        }
    }
    /* Add new entry */
    for (int i = 0; i < ARP_TABLE_SIZE; i++) {
        if (!arp_table[i].valid) {
            arp_table[i].ip = ip;
            memcpy(arp_table[i].mac, mac, 6);
            arp_table[i].valid = 1;
            return;
        }
    }
}

static void print_mac(const uint8_t *m) {
    static const char hex[] = "0123456789abcdef";
    for (int i = 0; i < 6; i++) {
        if (i > 0) serial_putchar(':');
        serial_putchar(hex[m[i] >> 4]);
        serial_putchar(hex[m[i] & 0xF]);
    }
}

void arp_handle_packet(const void *data, uint16_t len) {
    if (len < sizeof(arp_packet_t))
        return;

    const arp_packet_t *pkt = (const arp_packet_t *)data;

    if (ntohs(pkt->htype) != 1 || ntohs(pkt->ptype) != ETH_TYPE_IPV4)
        return;

    uint32_t sender_ip = read_ip(pkt->spa);
    uint32_t target_ip = read_ip(pkt->tpa);

    /* Learn sender's MAC */
    arp_table_update(sender_ip, pkt->sha);

    uint16_t oper = ntohs(pkt->oper);

    if (oper == 1 && target_ip == NET_IP) {
        /* ARP request for us — send reply */
        serial_puts("[arp] Request from ");
        net_print_ip(sender_ip);
        serial_puts(" — replying\n");

        arp_packet_t reply;
        reply.htype = htons(1);
        reply.ptype = htons(ETH_TYPE_IPV4);
        reply.hlen  = 6;
        reply.plen  = 4;
        reply.oper  = htons(2);
        rtl8139_get_mac(reply.sha);
        write_ip(reply.spa, NET_IP);
        memcpy(reply.tha, pkt->sha, 6);
        write_ip(reply.tpa, sender_ip);

        ethernet_send_frame(pkt->sha, ETH_TYPE_ARP, &reply, sizeof(reply));
    } else if (oper == 2) {
        /* ARP reply — already learned above */
        serial_puts("[arp] ");
        net_print_ip(sender_ip);
        serial_puts(" is at ");
        print_mac(pkt->sha);
        serial_putchar('\n');
    }
}

void arp_request(uint32_t target_ip) {
    arp_packet_t pkt;
    pkt.htype = htons(1);
    pkt.ptype = htons(ETH_TYPE_IPV4);
    pkt.hlen  = 6;
    pkt.plen  = 4;
    pkt.oper  = htons(1);
    rtl8139_get_mac(pkt.sha);
    write_ip(pkt.spa, NET_IP);
    memset(pkt.tha, 0x00, 6);
    write_ip(pkt.tpa, target_ip);

    uint8_t broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    ethernet_send_frame(broadcast, ETH_TYPE_ARP, &pkt, sizeof(pkt));
}

int arp_lookup(uint32_t ip, uint8_t *mac_out) {
    for (int i = 0; i < ARP_TABLE_SIZE; i++) {
        if (arp_table[i].valid && arp_table[i].ip == ip) {
            memcpy(mac_out, arp_table[i].mac, 6);
            return 0;
        }
    }
    return -1;
}
