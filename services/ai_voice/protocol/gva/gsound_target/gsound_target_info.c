#include <stdbool.h>
#include <stdint.h>
#include "stdio.h"

#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "gsound_dbg.h"
#include "customparam_section.h"
#include "gsound_custom_service.h"
#include "gsound_target.h"
#include "gsound_custom_actions.h"

extern void system_get_info(uint8_t *fw_rev_0,
                            uint8_t *fw_rev_1,
                            uint8_t *fw_rev_2,
                            uint8_t *fw_rev_3);

GSoundStatus GSoundTargetInfoGetAppVersion(char *version, uint32_t max_len)
{
    ASSERT(version, "%s null pointer received", __func__);
    GLOG_D("max_len of app version:%d", max_len);

    gsound_custom_get_fw_version(version, max_len);
    GLOG_D("%s, APP VER: %s", __FUNCTION__, version);

    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetInfoGetDeviceId(uint32_t *device_id)
{
    *device_id = gsound_custom_get_model_id();
    if (*device_id == 0) {
        *device_id = 0x00003E;
    }
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetInfoGetPortVersion(uint8_t *version, uint32_t max_len)
{
    strncpy(( char * )version, GSOUND_BUILD_ID, max_len);
    GLOG_D("%s, PORT VER: %s", __FUNCTION__, version);

    return GSOUND_STATUS_OK;
}
