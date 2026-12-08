#include "hal_trace.h"
#include "bes_sniffer.h"
#include "bwifi_interface.h"

#define SET_CHANNAL_OFFSET 9
#define SET_FILTER_OFFSET  12

static sniffer_recv_handler sniffer_handler = NULL;

void bes_sniffer_rx_handler(const u8 *data, u32 length, int signal)
{
    if (sniffer_handler) {
        if (data[0] == 0xff) //ldpc
            (*sniffer_handler)(NULL, (u16)length, signal);
        else
            (*sniffer_handler)(data, (u16)length, signal);
    }
}

int bes_sniffer_start(sniffer_recv_handler handler)
{
    int ret;
    char cmd_buff[] = "snstart";
    char *rsp_buf = NULL;

    rsp_buf = (char *)malloc(20);
    if (rsp_buf == NULL)
        return -1;

    memset(rsp_buf, 0, 20);
    TRACE(0, "%s", __func__);
    ret = bwifi_str_cmd(0, cmd_buff, rsp_buf, 20);
    if (ret)
        TRACE(0, "start sniffer fail:%d", ret);
    else
        sniffer_handler = handler;
    free(rsp_buf);

    return ret;
}

int bes_sniffer_stop(void)
{
    int ret;
    char cmd_buff[] = "snstop";
    char *rsp_buf = NULL;

    rsp_buf = (char *)malloc(20);
    if (rsp_buf == NULL)
        return -1;

    TRACE(0, "%s", __func__);
    sniffer_handler = NULL;
    ret = bwifi_str_cmd(0, cmd_buff, rsp_buf, 20);
    if (ret)
        TRACE(0, "stop sniffer fail:%d", ret);
    free(rsp_buf);

    return ret;
}

int bes_sniffer_set_channel(u8 channel)
{
    int ret = 0;
    char cmd_buff[15] = "snchannel";
    char *rsp_buf = NULL;

    rsp_buf = (char *)malloc(20);
    if (rsp_buf == NULL)
        return -1;

    TRACE(0, "%s %d", __func__, channel);
    if (channel < 1 || channel > 13) {
        TRACE(0, "Invalid channel:%d", channel);
        return -1;
    }
    sprintf(cmd_buff + SET_CHANNAL_OFFSET, "%d", channel);
    ret = bwifi_str_cmd(0, cmd_buff, rsp_buf, 20);
    if (ret)
        TRACE(0, "set sniffer channel fail:%d", ret);
    free(rsp_buf);

    return ret;
}

int bes_sniffer_set_filter(u8 f_mgmt, u8 f_fromds, u8 f_tods, u8 f_error, u8 f_ack, u8 f_rts, u8 f_null)
{
    int ret;
    u32 sniffer_filter = 0;
    char cmd_buff[30] = "snset_filter";
    char *rsp_buf = NULL;

    rsp_buf = (char *)malloc(20);
    if (rsp_buf == NULL)
        return -1;

    if (f_mgmt) {
        sniffer_filter |= SNIFFER_STATE_MGMT;
        ///TODO: not support specify frame type, just receive all mgmt frames
        sniffer_filter |= SNIFFER_STATE_MGMT_MASK;
    }
    if (f_fromds)
        sniffer_filter |= SNIFFER_STATE_FROMDS;
    if (f_tods)
        sniffer_filter |= SNIFFER_STATE_TODS;
    if (f_error)
        sniffer_filter |= SNIFFER_STATE_40M;
    if (f_ack)
        sniffer_filter |= SNIFFER_STATE_ACK;
    if (f_rts)
        sniffer_filter |= SNIFFER_STATE_RTSCTX;
    if (f_null)
        sniffer_filter |= SNIFFER_STATE_NULL;

    sprintf(cmd_buff + SET_FILTER_OFFSET, "%d", sniffer_filter);
    TRACE(0, "%s 0x%04lx", __func__, (long unsigned int)sniffer_filter);
    ret = bwifi_str_cmd(0, cmd_buff, rsp_buf, 20);
    if (ret)
        TRACE(0, "set sniffer filter fail:%d", ret);
    free(rsp_buf);

    return ret;
}

int bes_sniffer_send_mgmt_frame(u8 channel, const u8 *data, size_t len)
{
    BWIFI_INTF_TYPE_T if_type;
    /*
     * Sniffer interface (if_id=2) can only receive but not send now,
     * use STA or AP interface to do this.
     */
    if (bwifi_get_current_status() >= BWIFI_STATUS_CONNECTED) {
        if_type = WIFI_IF_STATION;
#ifdef __AP_MODE__
    } else if (bwifi_softap_get_current_status() == BWIFI_SOFTAP_STATUS_ON) {
        if_type = WIFI_IF_SOFTAP;
#endif
    } else {
        TRACE(0, "No active interface to send mgmt frame!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    return bwifi_send_mgmt_frame(if_type, data, len, 0, channel);
}
