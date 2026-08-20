#include "bts_bt_if.h"
#include "bts_bt_api.h"
#include "a2dp_decoder.h"

#include "bthost_logger.h"

#include "bta_normal_internal.h"

bool bts_ui_role_is_slave(void)
{
    return false;
}

void bts_core_set_ui_role(uint8_t ui_role)
{

}

btif_connection_role_t bts_tws_if_get_tws_link_bt_role(void)
{
    return BTIF_BCR_UNKNOWN;
}

bool bts_tws_if_is_tws_link_connected(void)
{
    return false;
}

bool bts_tws_if_is_tws_addr(const uint8_t* pBdAddr)
{
    return false;
}

bool bts_ibrt_conn_is_profile_exchanged(const bt_bdaddr_t *addr)
{
    return false;
}

bool bts_ibrt_conn_is_ibrt_connected(const bt_bdaddr_t *addr)
{
    return false;
}

bool bts_ibrt_conn_is_ibrt_link_connected(const bt_bdaddr_t *p_dev_addr)
{
    return false;
}

bool app_ibrt_sync_a2dp_status_onprocess(const bt_bdaddr_t *p_mobile_addr)
{
    return false;
}

bt_ibrt_role_t bts_bt_sink_conn_get_ibrt_role(const bt_bdaddr_t *p_bd_addr)
{
    return BT_IBRT_UNKNOWN;
}

void app_ibrt_internal_link_disconnected(void)
{

}

void bts_bt_sink_conn_sniff_timeout_handler(evm_timer_t *timer, unsigned int *skipInternalHandler)
{

}

uint32_t bts_bt_if_get_audio_chnl_sel(void)
{
    return A2DP_AUDIO_CHANNEL_SELECT_STEREO;
}

void app_ibrt_internal_stack_is_ready(void)
{
    LOG_I("%s", __func__);
    report_bt_subsys_state_changed(BTA_SUBSYS_ENABLED);
}

bool bts_bt_if_is_dev_link_connected(const bt_bdaddr_t *p_mobile_addr)
{
    return bts_bt_is_connected(p_mobile_addr);
}
