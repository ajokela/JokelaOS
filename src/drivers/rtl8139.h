#ifndef JOKELAOS_DRIVERS_RTL8139_H
#define JOKELAOS_DRIVERS_RTL8139_H

#include <stdint.h>

typedef void (*rtl8139_rx_callback_t)(const void *data, uint16_t len);

int  rtl8139_init(void);
int  rtl8139_send(const void *data, uint16_t len);
void rtl8139_get_mac(uint8_t *mac_out);
void rtl8139_set_rx_callback(rtl8139_rx_callback_t cb);

#endif
