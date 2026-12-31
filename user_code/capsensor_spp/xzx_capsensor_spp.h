// Cap sensor debug protocol over SPP, connects xzx_capsensor_spp_core.c with the BES code
#ifndef __XZX_CAPSENSOR_SPP_H__
#define __XZX_CAPSENSOR_SPP_H__

#include <stdbool.h>
#include <stdint.h>
#include "capsensor_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

void xzx_capsensor_spp_init(void);

// BT thread
void xzx_capsensor_spp_on_connection(void);
void xzx_capsensor_spp_on_receive(const uint8_t *data, uint16_t length);

// Cap sensor thread, before and after the wear detection of each sample
void xzx_capsensor_spp_before_sample(void);
void xzx_capsensor_spp_after_sample(const struct capsensor_sample_data *data);
bool xzx_capsensor_spp_is_v1_on(void);

#ifdef __cplusplus
}
#endif

#endif
