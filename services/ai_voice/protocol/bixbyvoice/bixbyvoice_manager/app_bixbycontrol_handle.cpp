#include <stdlib.h>
#include <string.h>
#include "hal_trace.h"
#include "hal_timer.h"
#include "cmsis_os.h"
#include "cqueue.h"
#include "ai_spp.h"
#include "app_bixbycontrol_handle.h"
#include "app_bixbyvoice_handle.h"
#ifdef __BIXBY_VOICE__
#include "app_bixby_thirdparty_if.h"
#endif
#include "app_ai_if.h"
#include "ai_thread.h"
#include "bta_tws_ux_api.h"

#define MODULE_TRACE_LIMIT  TR_LEVEL_INFO
#define LOG_V(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_VERBOSE) TR_VERBOSE(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_D(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_DEBUG) TR_DEBUG(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_I(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_INFO) TR_INFO(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_W(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_WARN) TR_WARN(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_E(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_ERROR) TR_ERROR(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)

#ifdef BIXBY_USE_BESTOOL
static bool bixby_control_channel_connected_status = false;

#define     BIXBY_CMD_DATA_BUF_SIZE    (BIXBY_COMMAND_PACKET_PAYLOAD_MAX_SIZE*2)
static uint8_t bixby_cmd_accumulated_data_buf[BIXBY_CMD_DATA_BUF_SIZE];
static uint16_t bixby_cmd_accumulated_data_size = 0;

static void bixby_command_data_handler(uint8_t* ptrbuf, uint16_t len, uint8_t device_id)
{
    BIXBY_COMMAND_PACKET_T* pMsg = (BIXBY_COMMAND_PACKET_T *)ptrbuf;
    LOG_I("bixby rfcomm receives msg cmd 0x%04x len %d",
                                pMsg->cmd_id, pMsg->param_len);
    switch(pMsg->cmd_id)
    {
        case BIXBY_CMD_ENABLE_SWITCH:
            if (0x01 == pMsg->param[0])
            {
                app_bixby_on(false);
            }
            else if (0x00 == pMsg->param[0])
            {
                app_bixby_off(false);
            }
            break;
        case BIXBY_CMD_TWS_ROLE_SWICH:
            if (0x01 == pMsg->param[0])
            {
                if (!bts_core_is_ui_slave())
                {
                    bta_tws_request_ui_role_switch(BT_IBRT_SLAVE)
                }
            }
            break;
        case BIXBY_CMD_STOP_UPSTREAM:
            if (0x01 == pMsg->param[0])
            {
                app_bixby_voice_stop_stream(device_id);
                uint8_t reason = BIXBY_UPSTREAM_USER_TERMINATE;
                app_bixby_control_notify_upstream_end_msg(reason, device_id);
            }
            break;
        default:
            break;
    }
}

bool app_bixby_control_connected_status_get()
{
    return bixby_control_channel_connected_status;
}

uint32_t app_bixby_control_connected(void *param1, uint32_t param2, uint8_t param3)
{
    LOG_I("[app_bixby_control_connected]:d(%d) tran_type:%d", param3, param2);
    bixby_control_channel_connected_status = true;
    bixby_cmd_accumulated_data_size = 0;
    memset(bixby_cmd_accumulated_data_buf, 0, sizeof(bixby_cmd_accumulated_data_buf));
    //only play ai start tone when connected bes bixby app.
    app_ai_set_local_start_tone(true, AI_SPEC_BIXBY);
    return 0;
}

uint32_t app_bixby_control_disconnected(void *param1, uint32_t param2, uint8_t param3)
{
    LOG_I("[app_bixby_control_disconnected]:d(%d) tran_type:%d", param3, param2);
    bt_bdaddr_t *btaddr = (bt_bdaddr_t *)param1;
    bixby_control_channel_connected_status = false;
    //only play ai start tone when connected bes bixby app.
    app_ai_set_local_start_tone(false, AI_SPEC_BIXBY);
    //if wearable spp disconnected, then terminal voice spp channel and turn off bixby 
    app_bixby_off(false);
    //force to terminate voice spp channel
    if (btaddr)
    {
        uint8_t connected_index = app_ai_get_connect_index_from_addr(btaddr->address, AI_SPEC_BIXBY);
        app_ai_spp_disconnlink(AI_SPEC_BIXBY, connected_index);
    }
    return 0;
}

void app_bixby_control_receive_data_handle(uint8_t *buff, uint32_t len, uint8_t device_id)
{
    ASSERT((bixby_cmd_accumulated_data_size + len) < sizeof(bixby_cmd_accumulated_data_buf),
                                    "bixby command accumulcate buffer is overflow!");

    memcpy(&bixby_cmd_accumulated_data_buf[bixby_cmd_accumulated_data_size], buff, len);
    bixby_cmd_accumulated_data_size += len;

    uint16_t cmdTotalLen;
    BIXBY_COMMAND_PACKET_T* cmdStream;
    while (bixby_cmd_accumulated_data_size >= BIXBY_COMMAND_PACKET_RESERVED_LEN)
    {
        cmdStream = (BIXBY_COMMAND_PACKET_T *)bixby_cmd_accumulated_data_buf;
        cmdTotalLen = cmdStream->param_len + BIXBY_COMMAND_PACKET_RESERVED_LEN;
        ASSERT(cmdTotalLen < sizeof(bixby_cmd_accumulated_data_buf),
                                    "Wrong bixby msg len %d received!", cmdTotalLen);
        if (bixby_cmd_accumulated_data_size >= cmdTotalLen)
        {
            bixby_command_data_handler(bixby_cmd_accumulated_data_buf, cmdTotalLen, device_id);
            bixby_cmd_accumulated_data_size -= cmdTotalLen;
            memmove(bixby_cmd_accumulated_data_buf, &bixby_cmd_accumulated_data_buf[cmdTotalLen], bixby_cmd_accumulated_data_size);
        }
        else
        {
            break;
        }
    }
}

void app_bixby_control_send_done_handle(uint8_t device_id)
{

}

static bool bixby_control_send_data(uint8_t *buff, uint32_t len, uint8_t device_id)
{
    bool ret = false;
    uint16_t valid_len = (len&0xFFFF);
    if (bixby_control_channel_connected_status)
    {
        bt_spp_channel_t *_ai_spp_dev = bixby_control_spp_find_device_from_id(device_id);
        if(_ai_spp_dev)
        {
            LOG_I("[bixby_control_send_data] d(%d)spp_dev:%p", device_id, _ai_spp_dev);
            DUMP8("%02x ", buff, (len>32)?32:len);
            ret = (bta_spp_write(_ai_spp_dev->rfcomm_handle, buff, valid_len)==BT_STS_FAILED)?FALSE:TRUE;
        }
    }
    return ret;
}

uint8_t app_bixby_control_notify_upstream_end_msg(uint8_t end_reason, uint8_t device_id)
{
    uint8_t buffer[BIXBY_COMMAND_PACKET_PAYLOAD_MAX_SIZE] = {0};
    BIXBY_COMMAND_PACKET_T* pMsg = (BIXBY_COMMAND_PACKET_T *)buffer;
    pMsg->cmd_id = BIXBY_CMD_UPSTREAM_END_NOTIFY;
    pMsg->param_len = 0x01;
    pMsg->param[0] = end_reason;
    bixby_control_send_data(buffer, (BIXBY_COMMAND_PACKET_RESERVED_LEN + pMsg->param_len), device_id);
    return 0;
}

uint8_t app_bixby_control_notify_wakeup_msg(uint8_t device_id)
{
    uint8_t buffer[BIXBY_COMMAND_PACKET_PAYLOAD_MAX_SIZE] = {0};
    BIXBY_COMMAND_PACKET_T* pMsg = (BIXBY_COMMAND_PACKET_T *)buffer;
    pMsg->cmd_id = BIXBY_CMD_WAKEUP_NOTIFY;
    pMsg->param_len = 2+sizeof(SBC_ENCODE_INFO_T);
    pMsg->param[0] = BIXBY_WAKEUP_TYPE_HOTWORD;
    pMsg->param[1] = BIXBY_ENCODE_TYPE_SBC;

    SBC_ENCODE_INFO_T sbc_encode_info;
    memset(&sbc_encode_info, 0, sizeof(sbc_encode_info));
    sbc_encode_info.frame_count = VOB_VOICE_CAPTURE_FRAME_CNT;
    sbc_encode_info.frame_size = VOB_VOICE_ENCODED_DATA_FRAME_SIZE;
    sbc_encode_info.pcm_consumed_size = VOICE_SBC_PCM_DATA_SIZE_PER_FRAME;
    sbc_encode_info.sbc_block_size = VOICE_SBC_BLOCK_SIZE;
    sbc_encode_info.channel_number = VOICE_SBC_CHANNEL_COUNT;
    sbc_encode_info.channel_mode = VOICE_SBC_CHANNEL_MODE;
    sbc_encode_info.sbc_bitpool = VOICE_SBC_BIT_POOL;
    sbc_encode_info.sbc_size_per_sample = VOICE_SBC_SIZE_PER_SAMPLE;
    sbc_encode_info.sample_rate = VOICE_SBC_SAMPLE_RATE;
    sbc_encode_info.sbc_number_blocks = VOICE_SBC_NUM_BLOCKS;
    sbc_encode_info.sbc_number_sub_bands = VOICE_SBC_NUM_SUB_BANDS;
    sbc_encode_info.msbc_flags = VOICE_SBC_MSBC_FLAG;
    sbc_encode_info.sbc_alloc_method = VOICE_SBC_ALLOC_METHOD;
    memcpy(&(pMsg->param[2]), &sbc_encode_info, sizeof(sbc_encode_info));
    bixby_control_send_data(buffer, (BIXBY_COMMAND_PACKET_RESERVED_LEN + pMsg->param_len), device_id);
    return 0;
}
#endif

