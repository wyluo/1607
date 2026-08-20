#ifndef __APP_DISCOVERY_H__
#define __APP_DISCOVERY_H__
#include <stdint.h>
#include <stdbool.h>
#include "adapter_common_type.h"

#ifdef __cplusplus
extern "C" {
#endif

bool mfi_fea_app_start_discovery_updates(iap2_link_info_t* link_info,
            uint8_t* categories_data,
            uint8_t categories_data_len,
            uint16_t list_max);

bool mfi_fea_app_stop_discovery_updates(iap2_link_info_t* link_info);

#ifdef __cplusplus
}
#endif
#endif // __APP_DISCOVERY_H__
