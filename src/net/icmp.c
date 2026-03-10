#include "icmp.h"
#include "net.h"
#include "ipv4.h"
#include "kernel/serial.h"
#include "kernel/mem.h"
#include "kernel/timer.h"

#define PING_DATA_SIZE 56
#define PING_ID        0x4A4F   /* "JO" */

static uint8_t  icmp_buf[1500];
static uint16_t ping_seq;

void icmp_handle_packet(uint32_t src_ip, const void *data, uint16_t len) {
    if (len < sizeof(icmp_header_t))
        return;

    const icmp_header_t *hdr = (const icmp_header_t *)data;

    if (hdr->type == 8 && hdr->code == 0) {
        /* Echo request — send reply */
        if (len > sizeof(icmp_buf))
            return;

        memcpy(icmp_buf, data, len);
        icmp_header_t *reply = (icmp_header_t *)icmp_buf;
        reply->type     = 0;
        reply->code     = 0;
        reply->checksum = 0;
        reply->checksum = ip_checksum(icmp_buf, len);

        ipv4_send(src_ip, IP_PROTO_ICMP, icmp_buf, len);

    } else if (hdr->type == 0 && hdr->code == 0) {
        /* Echo reply — compute RTT */
        if (ntohs(hdr->id) != PING_ID)
            return;

        uint32_t rtt = 0;
        if (len >= sizeof(icmp_header_t) + sizeof(uint32_t)) {
            uint32_t send_ts;
            memcpy(&send_ts, (const uint8_t *)data + sizeof(icmp_header_t),
                   sizeof(send_ts));
            rtt = timer_ticks() - send_ts;
        }

        serial_puts("[ping] Reply from ");
        net_print_ip(src_ip);
        serial_printf(": seq=%u time=%ums\n",
                      (unsigned)ntohs(hdr->seq), (unsigned)rtt);
    }
}

void ping_send(uint32_t dst_ip) {
    uint8_t buf[sizeof(icmp_header_t) + PING_DATA_SIZE];
    uint16_t total = sizeof(buf);

    icmp_header_t *pkt = (icmp_header_t *)buf;
    pkt->type     = 8;
    pkt->code     = 0;
    pkt->checksum = 0;
    pkt->id       = htons(PING_ID);
    pkt->seq      = htons(ping_seq++);

    /* Timestamp in first 4 bytes of payload, rest zero */
    memset(buf + sizeof(icmp_header_t), 0, PING_DATA_SIZE);
    uint32_t ts = timer_ticks();
    memcpy(buf + sizeof(icmp_header_t), &ts, sizeof(ts));

    pkt->checksum = ip_checksum(buf, total);

    ipv4_send(dst_ip, IP_PROTO_ICMP, buf, total);
}
