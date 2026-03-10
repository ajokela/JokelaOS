#include "net.h"
#include "ethernet.h"
#include "arp.h"
#include "kernel/serial.h"
#include "drivers/rtl8139.h"

void net_print_ip(uint32_t ip) {
    serial_printf("%u.%u.%u.%u",
        (unsigned)((ip >> 24) & 0xFF),
        (unsigned)((ip >> 16) & 0xFF),
        (unsigned)((ip >> 8)  & 0xFF),
        (unsigned)(ip & 0xFF));
}

void net_init(void) {
    rtl8139_set_rx_callback(ethernet_handle_frame);

    serial_puts("[net] IP: ");
    net_print_ip(NET_IP);
    serial_puts("  GW: ");
    net_print_ip(NET_GATEWAY);
    serial_putchar('\n');

    /* ARP for gateway to populate table and prove TX/RX works */
    arp_request(NET_GATEWAY);
    serial_puts("[net] ARP request sent for gateway\n");
}
