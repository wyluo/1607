/***************************************************************************
*
*Copyright 2015-2020 BES.
*All rights reserved. All unpublished rights reserved.
*
*No part of this work may be used or reproduced in any form or by any
*means, or stored in a database or retrieval system, without prior written
*permission of BES.
*
*Use of this work is governed by a license granted by BES.
*This work contains confidential and proprietary information of
*BES. which is protected by copyright, trade secret,
*trademark and other intellectual property rights.
*
****************************************************************************/


/*****************************header include********************************/
#include "gsound_dbg.h"
#include "gsound_target_audio.h"
#include "gsound_custom.h"
#include "gsound_custom_bt.h"
#include "gsound_custom_audio.h"
#include "apps.h"
#include "gsound_custom_actions.h"

#ifdef BT_SVC_MODULE_BT_ENABLED
#include "bts_core_if.h"
#endif

#ifdef IBRT
#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_api.h"
#endif
#include "app_tws_ibrt.h"
#endif

/*********************external function declearation************************/

/************************private macro defination***************************/

/************************private type defination****************************/

/**********************private function declearation************************/

/************************private variable defination************************/

/****************************function defination****************************/
GSoundStatus GSoundTargetAudioOutStart(GSoundTargetAudioOutClip clip)
{
    GLOG_I("%s clip %d", __FUNCTION__, clip);

    gsound_custom_audio_out_event_handler(clip);

    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetAudioOutInit(void)
{
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetAudioPrepareForStreaming(const GSoundTargetAudioStreamingSettings *settings)
{
    bt_bdaddr_t bes_addr;
    gsound_convert_bdaddr_to_plateform(&(settings->connected_address), &bes_addr);

    if (memcmp(gsound_get_connected_bd_addr(), (uint8_t *)(&bes_addr), 6))
    {
        GLOG_I("connected addr:");
        DUMP8("%02x ", gsound_get_connected_bd_addr(), BT_ADDR_OUTPUT_PRINT_NUM);
        GLOG_I("received addr:");
        DUMP8("%02x ", (uint8_t *)(&bes_addr), BT_ADDR_OUTPUT_PRINT_NUM);

        /// check the gsound device is connected or not
        // ASSERT(0, "BD addr received from glib is not connected!");
    }

    GLOG_I("Voice detected! reason is %d", settings->reason);
    gsound_custom_audio_on_upstream_started();

    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetAudioUndoPrepareForStreaming(void)
{
    GLOG_I("%s ", __FUNCTION__);

    gsound_custom_audio_on_upstream_stopped();

    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetAudioInOpen(const GSoundTargetAudioInSettings *audio_in_settings)
{
    GLOG_I("[%s] raw_samples_required:%d, sbc_bitpool:%d, header_include:%d",
           __func__,
           audio_in_settings->raw_samples_required,
           audio_in_settings->sbc_bitpool,
           audio_in_settings->include_sbc_headers);

    gsound_custom_audio_store_audio_in_settings(audio_in_settings);

    gsound_custom_audio_set_libgsound_request_data_flag(true);
    gsound_custom_audio_open_mic(audio_in_settings->sbc_bitpool);
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetAudioInClose(void)
{
    GLOG_I("%s ", __FUNCTION__);
#ifdef GSOUND_HOTWORD_ENABLED
#else
    gsound_custom_audio_close_mic();
#endif
    gsound_custom_audio_set_libgsound_request_data_flag(false);
    gsound_custom_bt_allow_sniff();

    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetAudioInInit(const GSoundAudioInterface *handler)
{
    gsound_custom_audio_store_lib_interface(handler);

#ifdef AI_ALGORITHM_ENABLE
    app_ai_algorithm_init();
#endif

    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetSetSidetone(bool sidetone_enabled)
{
    return GSOUND_STATUS_OK;
}
