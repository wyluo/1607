/* SPP server of the factory port: SDP record, RFCOMM channel 30, byte stream in and out */
#ifndef __USPP_SPP_H__
#define __USPP_SPP_H__

#include <stdint.h>
#include <stdbool.h>
#include "bluetooth.h"

typedef struct {
    // All in app thread context
    void (*opened)(void);
    void (*closed)(void);
    void (*received)(const uint8_t *data, uint32_t len);
} uspp_spp_cb_t;

void uspp_spp_init(const uspp_spp_cb_t *cb);
bool uspp_spp_send(const uint8_t *data, uint16_t len);
bool uspp_spp_get_remote(bt_bdaddr_t *addr);

#endif
