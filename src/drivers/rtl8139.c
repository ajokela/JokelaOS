#include "rtl8139.h"
#include "pci.h"
#include "kernel/io.h"
#include "kernel/serial.h"
#include "kernel/mem.h"
#include "kernel/idt.h"

/* RTL8139 register offsets */
#define REG_IDR0      0x00   /* MAC address bytes 0-5 */
#define REG_MAR0      0x08   /* Multicast filter */
#define REG_TSD0      0x10   /* TX status descriptor 0 */
#define REG_TSAD0     0x20   /* TX start address descriptor 0 */
#define REG_RBSTART   0x30   /* RX buffer start address */
#define REG_CR        0x37   /* Command register */
#define REG_CAPR      0x38   /* Current address of packet read */
#define REG_IMR       0x3C   /* Interrupt mask register */
#define REG_ISR       0x3E   /* Interrupt status register */
#define REG_TCR       0x40   /* TX configuration */
#define REG_RCR       0x44   /* RX configuration */
#define REG_CONFIG1   0x52   /* Configuration register 1 */

/* Command register bits */
#define CR_RST        0x10
#define CR_RE         0x08
#define CR_TE         0x04
#define CR_BUFE       0x01

/* Interrupt bits */
#define INT_ROK       0x0001
#define INT_TOK       0x0004

/* Buffer sizes */
#define RX_BUF_LEN    8192
#define RX_BUF_PAD    (16 + 1536)
#define RX_BUF_SIZE   (RX_BUF_LEN + RX_BUF_PAD)
#define TX_BUF_SIZE   1536
#define TX_DESC_COUNT 4

/* Driver state */
static uint16_t iobase;
static uint8_t  irq_line;
static uint8_t  mac[6];

static uint8_t *rx_buffer;
static uint16_t rx_offset;

static uint8_t *tx_buffers[TX_DESC_COUNT];
static uint8_t  tx_cur;

static rtl8139_rx_callback_t rx_callback;

static void rtl8139_handle_rx(void) {
    while (!(inb(iobase + REG_CR) & CR_BUFE)) {
        uint8_t *head = rx_buffer + rx_offset;
        uint16_t status = (uint16_t)(head[0] | (head[1] << 8));
        uint16_t length = (uint16_t)(head[2] | (head[3] << 8));

        if (!(status & 0x01))
            break;  /* Bad packet */

        /* length includes 4-byte CRC; packet data starts after 4-byte header */
        uint16_t pkt_len = length - 4;
        uint8_t *pkt = head + 4;

        if (rx_callback)
            rx_callback(pkt, pkt_len);

        /* Advance to next packet (4-byte header + length, dword-aligned) */
        rx_offset = (uint16_t)((rx_offset + length + 4 + 3) & ~3);
        rx_offset %= RX_BUF_LEN;

        /* Update CAPR (hardware expects offset - 16) */
        outw(iobase + REG_CAPR, rx_offset - 0x10);
    }
}

static void rtl8139_isr(void) {
    uint16_t status = inw(iobase + REG_ISR);

    if (status & INT_ROK)
        rtl8139_handle_rx();

    /* Acknowledge all handled interrupts */
    outw(iobase + REG_ISR, status);
}

static void print_mac(const uint8_t *m) {
    static const char hex[] = "0123456789abcdef";
    for (int i = 0; i < 6; i++) {
        if (i > 0)
            serial_putchar(':');
        serial_putchar(hex[m[i] >> 4]);
        serial_putchar(hex[m[i] & 0xF]);
    }
}

int rtl8139_init(void) {
    pci_device_t *dev = pci_find_device(0x10EC, 0x8139);
    if (!dev) {
        serial_puts("[rtl8139] Device not found!\n");
        return -1;
    }

    iobase   = (uint16_t)(dev->bar[0] & ~0x3);
    irq_line = dev->irq_line;

    /* Enable PCI bus mastering + I/O space */
    uint32_t pci_cmd = pci_config_read32(dev->bus, dev->slot, dev->func, 0x04);
    pci_cmd = (pci_cmd & 0xFFFF) | 0x05;
    pci_config_write32(dev->bus, dev->slot, dev->func, 0x04, pci_cmd);

    /* Power on */
    outb(iobase + REG_CONFIG1, 0x00);

    /* Software reset */
    outb(iobase + REG_CR, CR_RST);
    while (inb(iobase + REG_CR) & CR_RST)
        ;

    /* Read MAC address */
    for (int i = 0; i < 6; i++)
        mac[i] = inb(iobase + REG_IDR0 + i);

    /* Allocate RX buffer */
    rx_buffer = kmalloc_aligned(RX_BUF_SIZE, 4);
    memset(rx_buffer, 0, RX_BUF_SIZE);
    rx_offset = 0;

    /* Allocate TX buffers */
    for (int i = 0; i < TX_DESC_COUNT; i++) {
        tx_buffers[i] = kmalloc_aligned(TX_BUF_SIZE, 4);
        memset(tx_buffers[i], 0, TX_BUF_SIZE);
    }
    tx_cur = 0;

    /* Set RX buffer address */
    outl(iobase + REG_RBSTART, (uint32_t)rx_buffer);

    /* Enable ROK + TOK interrupts */
    outw(iobase + REG_IMR, INT_ROK | INT_TOK);

    /* RX config: accept physical match + multicast + broadcast + wrap */
    outl(iobase + REG_RCR, 0x0E | (1 << 7) | (7 << 8));

    /* TX config: standard interframe gap */
    outl(iobase + REG_TCR, 0x03 << 24);

    /* Pre-load TX descriptor addresses */
    for (int i = 0; i < TX_DESC_COUNT; i++)
        outl(iobase + REG_TSAD0 + i * 4, (uint32_t)tx_buffers[i]);

    /* Enable receiver and transmitter */
    outb(iobase + REG_CR, CR_RE | CR_TE);

    /* Register IRQ handler and unmask */
    irq_register(irq_line, rtl8139_isr);
    irq_unmask(irq_line);

    serial_puts("[rtl8139] MAC: ");
    print_mac(mac);
    serial_putchar('\n');
    serial_printf("[rtl8139] IO 0x%x  IRQ %u\n",
                  (unsigned)iobase, (unsigned)irq_line);
    serial_printf("[rtl8139] RX buffer at 0x%x (%u bytes)\n",
                  (unsigned)(uint32_t)rx_buffer, (unsigned)RX_BUF_SIZE);

    return 0;
}

int rtl8139_send(const void *data, uint16_t len) {
    if (len > TX_BUF_SIZE)
        return -1;

    /* Copy packet data to current TX buffer */
    memcpy(tx_buffers[tx_cur], data, len);

    /* Write size to TSD (clears OWN bit, starts DMA) */
    outl(iobase + REG_TSD0 + tx_cur * 4, (uint32_t)len);

    tx_cur = (tx_cur + 1) % TX_DESC_COUNT;
    return 0;
}

void rtl8139_get_mac(uint8_t *mac_out) {
    memcpy(mac_out, mac, 6);
}

void rtl8139_set_rx_callback(rtl8139_rx_callback_t cb) {
    rx_callback = cb;
}
