#ifndef __APP_LAUNCH__
#define __APP_LAUNCH__
#include <stdint.h>
#include "adapter_common_type.h"

#ifdef __cplusplus
extern "C" {
#endif

bool mfi_fea_app_launch(iap2_link_info_t* link_info, uint8_t* app_bundle_id, uint8_t app_bundle_id_len, uint8_t AppLaunchMethod);

#ifdef __cplusplus
}
#endif
#endif // __APP_LAUNCH__