#include "pci.h"
#include "kernel/io.h"
#include "kernel/serial.h"

#define PCI_CONFIG_ADDR 0xCF8
#define PCI_CONFIG_DATA 0xCFC
#define PCI_MAX_DEVICES 32

static pci_device_t devices[PCI_MAX_DEVICES];
static int device_count;

static uint32_t pci_address(uint8_t bus, uint8_t slot, uint8_t func,
                             uint8_t offset) {
    return (1u << 31)
         | ((uint32_t)bus  << 16)
         | ((uint32_t)(slot & 0x1F) << 11)
         | ((uint32_t)(func & 0x07) << 8)
         | (offset & 0xFC);
}

uint32_t pci_config_read32(uint8_t bus, uint8_t slot, uint8_t func,
                            uint8_t offset) {
    outl(PCI_CONFIG_ADDR, pci_address(bus, slot, func, offset));
    return inl(PCI_CONFIG_DATA);
}

uint16_t pci_config_read16(uint8_t bus, uint8_t slot, uint8_t func,
                            uint8_t offset) {
    uint32_t val = pci_config_read32(bus, slot, func, offset);
    return (val >> ((offset & 2) * 8)) & 0xFFFF;
}

void pci_config_write32(uint8_t bus, uint8_t slot, uint8_t func,
                         uint8_t offset, uint32_t val) {
    outl(PCI_CONFIG_ADDR, pci_address(bus, slot, func, offset));
    outl(PCI_CONFIG_DATA, val);
}

static const char *pci_class_name(uint8_t class_code) {
    switch (class_code) {
    case 0x00: return "Unclassified";
    case 0x01: return "Mass Storage";
    case 0x02: return "Network";
    case 0x03: return "Display";
    case 0x04: return "Multimedia";
    case 0x05: return "Memory";
    case 0x06: return "Bridge";
    case 0x07: return "Communication";
    case 0x08: return "System Peripheral";
    case 0x09: return "Input Device";
    case 0x0C: return "Serial Bus";
    case 0x0D: return "Wireless";
    default:   return "Other";
    }
}

static void pci_check_function(uint8_t bus, uint8_t slot, uint8_t func) {
    uint32_t id   = pci_config_read32(bus, slot, func, 0x00);
    uint16_t vendor = id & 0xFFFF;
    uint16_t device = (id >> 16) & 0xFFFF;

    if (vendor == 0xFFFF)
        return;

    uint32_t class_reg = pci_config_read32(bus, slot, func, 0x08);
    uint32_t hdr_reg   = pci_config_read32(bus, slot, func, 0x0C);
    uint8_t  irq       = pci_config_read32(bus, slot, func, 0x3C) & 0xFF;

    if (device_count < PCI_MAX_DEVICES) {
        pci_device_t *d = &devices[device_count++];
        d->bus         = bus;
        d->slot        = slot;
        d->func        = func;
        d->vendor_id   = vendor;
        d->device_id   = device;
        d->class_code  = (class_reg >> 24) & 0xFF;
        d->subclass    = (class_reg >> 16) & 0xFF;
        d->prog_if     = (class_reg >> 8)  & 0xFF;
        d->header_type = (hdr_reg >> 16)   & 0xFF;
        d->irq_line    = irq;

        /* Read BARs for standard devices (header type 0) */
        if ((d->header_type & 0x7F) == 0) {
            for (int i = 0; i < 6; i++)
                d->bar[i] = pci_config_read32(bus, slot, func,
                                               0x10 + i * 4);
        }

        serial_printf("  %x:%x.%x %s [%x:%x] IRQ %u\n",
                       (unsigned)bus, (unsigned)slot, (unsigned)func,
                       pci_class_name(d->class_code),
                       (unsigned)vendor, (unsigned)device, (unsigned)irq);
    }
}

static void pci_check_device(uint8_t bus, uint8_t slot) {
    uint32_t id = pci_config_read32(bus, slot, 0, 0x00);
    if ((id & 0xFFFF) == 0xFFFF)
        return;

    pci_check_function(bus, slot, 0);

    /* Multi-function? Check remaining functions */
    uint32_t hdr = pci_config_read32(bus, slot, 0, 0x0C);
    if ((hdr >> 16) & 0x80) {
        for (uint8_t func = 1; func < 8; func++)
            pci_check_function(bus, slot, func);
    }
}

void pci_enumerate(void) {
    device_count = 0;

    serial_puts("[pci] Scanning buses...\n");
    for (int bus = 0; bus < 256; bus++)
        for (int slot = 0; slot < 32; slot++)
            pci_check_device((uint8_t)bus, (uint8_t)slot);

    serial_printf("[pci] Found %u device%s\n",
                  (unsigned)device_count,
                  device_count == 1 ? "" : "s");
}

pci_device_t *pci_find_device(uint16_t vendor_id, uint16_t device_id) {
    for (int i = 0; i < device_count; i++) {
        if (devices[i].vendor_id == vendor_id &&
            devices[i].device_id == device_id)
            return &devices[i];
    }
    return 0;
}
