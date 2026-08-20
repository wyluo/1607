#include "cmsis.h"
#include "cmsis_os.h"
#include "bluetooth.h"
#include "app_bt.h"
#include "btapp.h"
#include "spp_api.h"
#include "hfp_api.h"
#include "gsound_dbg.h"
#include "gsound_custom.h"
#include "gsound_custom_bt.h"
#include "app_bt_func.h"
#ifdef IBRT
#include "app_tws_ibrt.h"
#endif

extern "C" bt_bdaddr_t *app_bt_get_remote_device_address(uint8_t device_id);

uint8_t GSoundTargetBtNumDevicesConnected(void)
{
    return app_bt_count_connected_device();
}

GSoundStatus GSoundTargetBtMultipointStatus(
    GSoundMultipointSupport *multipoint_support_out,
    int *num_connected_devices_out)
{
    *multipoint_support_out = GSOUND_MULTIPOINT_ENABLED;
    *num_connected_devices_out = app_bt_count_connected_device();
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetBtGetActiveAudioSource(
    GSoundActiveAudioSource *audio_source_out)
{
    *audio_source_out = GSOUND_ACTIVE_AUDIO_SOURCE_UNSET;
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetBtTransmit(GSoundChannelType channel,
                                    const uint8_t *ptrData,
                                    uint32_t length,
                                    uint32_t *bytes_consumed)
{
    GLOG_I("GSound BT Transmit Callback: channel=%s, len=%d",
           gsound_chnl2str(channel),
           length);

    *bytes_consumed = 0;

    ASSERT(GSoundTargetOsMqActive(), "mq not active");

    return gsound_bt_transmit_handler(channel, ptrData, length, bytes_consumed);
}

GSoundStatus GSoundTargetBtInit(const GSoundBtInterface *handler)
{
    gsound_bt_register_target_handle(handler);
    return GSOUND_STATUS_OK;
}

uint16_t GSoundTargetBtGetMtu(void)
{
    // TODO(jkessinger): Should this default to the real minimum value until we have
    // negotiated MTU, or does the RFCOMM guarantee negotiation???
    // Subtract the RFCOMM and L2CAP headers bytes.
    return gsound_bt_get_mtu();
}

GSoundStatus GSoundTargetBtHfpDial(const GSoundTargetBtHfpNumber *msg,
                                   const GSoundBTAddr *gsound_addr)
{
    btif_hf_channel_t *hf_chan = app_bt_get_device(BT_DEVICE_ID_1)->hf_channel;
    static uint8_t number[GSOUND_TARGET_BT_HFP_NUMBER_MAX];
    memcpy(number, msg->number, msg->size > sizeof(number) ? sizeof(number) : msg->size);
    btif_hf_dial_number(hf_chan, number, msg->size);
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetBtMapSendSms(const GSoundTargetBtMapSmsNumber *number,
                                      const GSoundTargetBtMapSmsMessage *message,
                                      const GSoundBTAddr *gsound_addr)
{
#ifdef BT_MAP_SUPPORT
    if (true == app_btmap_check_is_connected(BT_DEVICE_ID_1))
    {
        GLOG_I("map client send sms");
        app_btmap_sms_send(BT_DEVICE_ID_1, (char *)number, (char *)message);
    }
    else
    {
        GLOG_I("map client send conn request");
        app_btmap_sms_open(BT_DEVICE_ID_1, app_bt_get_remote_device_address(BT_DEVICE_ID_1));
        app_btmap_sms_save(BT_DEVICE_ID_1, (char *)number, (char *)message);
    }
#endif
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetBtPauseSecondary(const GSoundBTAddr *gsound_addr)
{
    /*
   * If more than one device connected and
   * if we are streaming on secondary device (i.e. multipoint use-case)
   * We need to pause A2DP on that device and flag it to resume
   * when query completes.
   */
    if (GSoundTargetBtNumDevicesConnected() > 1)
    {
        uint8_t bisto_addr[BTIF_BD_ADDR_SIZE];
        gsound_convert_bdaddr_to_plateform(gsound_addr, bisto_addr);
        GLOG_I("GSound: Multi-point detected: %d", GSoundTargetBtNumDevicesConnected());

        // This call will pause inactive device if streaming
        gsound_bt_a2dp_streaming_handler_pre_voice_query(bisto_addr);
    }
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetBtResumeSecondary(const GSoundBTAddr *gsound_addr)
{
    gsound_bt_a2dp_streaming_handler_post_voice_query();
    return GSOUND_STATUS_OK;
}

void GSoundTargetBtA2dpPause(void)
{
}

void GSoundTargetBtA2dpPlay(GSoundBTAddr *addr)
{
}

bool GSoundTargetBtA2dpIsStreaming(GSoundBTAddr *gsound_addr)
{
    return false;
}

bool GSoundTargetBtHfpIsActive(void)
{
    bool ret = gsound_bt_is_hfp_active();
    return ret;
}

bool GSoundTargetBtIsConnected(GSoundBTAddr const *gsound_addr)
{
    uint8_t connectedBtAddr[BTIF_BD_ADDR_SIZE];
    uint8_t convertedBtAddr[BTIF_BD_ADDR_SIZE];
    gsound_convert_bdaddr_to_plateform(gsound_addr, convertedBtAddr);

    GLOG_I("converted add:");
    DUMP8("%02x ", convertedBtAddr, BT_ADDR_OUTPUT_PRINT_NUM);
    for (uint8_t devIndex = 0; devIndex < BT_DEVICE_NUM; devIndex++)
    {
        if (app_bt_get_device_bdaddr(devIndex, connectedBtAddr))
        {
            DUMP8("%02x ", connectedBtAddr, BT_ADDR_OUTPUT_PRINT_NUM);
            if (!memcmp(connectedBtAddr, convertedBtAddr, BTIF_BD_ADDR_SIZE))
            {
                return true;
            }
        }
    }
    return false;
}

void GSoundTargetBtRxComplete(GSoundChannelType type,
                              const uint8_t *buffer,
                              uint32_t len)
{
    gsound_bt_rx_complete_handler(type, buffer, len);
}
