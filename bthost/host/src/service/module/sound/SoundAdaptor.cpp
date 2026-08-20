/***************************************************************************
 *
 * @copyright 2015-2023 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 * @author wangzhuli
 * @date 2023.02.20         v1.0
 *
 ****************************************************************************/
#include "SoundAdaptor.h"
#include "SoundApiInternal.h"
#include "bthost_logger.h"
#include "app_audio_active_device_manager.h"
#include "app_bt_audio.h"
#include "app_tws_ibrt.h"
#include "app_ibrt_tws_ext_cmd.h"
#include "app_bt.h"
#include "app_ui_api.h"
#include "a2dp_decoder.h"
#include "bts_tws_channel.h"
#include "bt_drv_interface.h"
#include "bth_ef.h"
#include "nvrecord_env.h"
#include "nvrecord_extension.h"
#include "factory_section.h"
#include "bt_if.h"
#include "audio_policy.h"
#include <stdlib.h>
#include "bts_module_if.h"
#include "bts_ibrt_conn.h"
#include "bts_bt_conn.h"
#include "bts_core_conn.h"
#include "app_ui_devices_mgr.h"
#include "bta_tws_ux_api.h"
#include "bta_bt_api.h"

typedef struct
{
    int bt_access_mode;
} sa_context_t;

static sa_context_t s_ctx = {0, };
int sound_fill_trace_debug_info(char* buf, unsigned int buf_len)
{
    int count = 0;
    if (bts_tws_if_get_nv_role() == RoleUnknow) {
        buf[count++] = 'F';
        buf[count++] = 'F';
        buf[count++] = '-';
    } else {
        SoundTWSSide side = (SoundTWSSide)nv_record_get_tws_side();
        if (side == SideLeft) {
            buf[count++] = 'L';
        } else if (side == SideRight) {
            buf[count++] = 'R';
        }
        buf[count++] = '-';
        bt_ui_role_t currentUIRole = bts_core_get_ui_role();
        if (bts_tws_channel_is_connected()) {
            if (BT_IBRT_MASTER == currentUIRole) {
                buf[count++] = 'M';
            } else if (BT_IBRT_SLAVE == currentUIRole) {
                buf[count++] = 'S';
            }
        } else {
            buf[count++] = 'U';
        }
        buf[count++] = '-';
    }

    int access = s_ctx.bt_access_mode;
    int mob_count = bts_bt_if_get_dev_acl_connected_count();
    int snp_count = bts_ibrt_if_get_dev_ibrt_connected_count();

    buf[count++] = '0' + access;
    buf[count++] = '0' + mob_count;
    buf[count++] = '0' + snp_count;
    buf[count++] = '/';
    return count;
}

void saBtA2dpCallback(const bt_bdaddr_t* addr, ibrt_conn_a2dp_state_change* state)
{
    switch (state->a2dp_state) {
        case IBRT_CONN_A2DP_IDLE:
            break;
        case IBRT_CONN_A2DP_OPEN:
            break;
        case IBRT_CONN_A2DP_CODEC_CONFIGURED:
            break;
        case IBRT_CONN_A2DP_STREAMING:
            break;
        case IBRT_CONN_A2DP_SUSPENED:
            break;
        case IBRT_CONN_A2DP_CLOSED:
            break;
        default:
            break;
    }
}

bool saBtLoaclStreamCallback(const bt_bdaddr_t *addr, uint8_t state)
{
    LOG_I("Local stream: state=%d", state);
    uint8_t device_id = 0xff;

    switch(state)
    {
        case BTA_A2DP_LOCAL_STOP:
            device_id = app_bt_get_device_id_byaddr(addr);
            app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_LOCAL_STOP,BT_STREAM_MUSIC,device_id,0);
            soundEventEntry(SoundEvStaA2dpClosed);
            break;
        case BTA_A2DP_LOCAL_PLAY:
            soundEventEntry(SoundEvStaA2dpStream);
            break;
        case BTA_A2DP_LOCAL_STOP_BY_AUDIO:
            soundEventEntry(SoundEvStaA2dpClosedAudio);
        default:
            break;
    }

    if(soundIsBisMode())
    {
        LOG_I("SOUND: LET SOUND CONTROL PLAY");
        return false;
    }
    else
    {
        LOG_I("SOUND:NOT IN BIS MODE");
        return true;
    }
}

void saBtTwsAclCallback(ibrt_conn_tws_conn_state_event *state, uint8_t reason_code)
{
#if defined(A2DP_AUDIO_STEREO_MIX_CTRL)
    if (state->state.acl_state == IBRT_CONN_ACL_CONNECTED) {
        a2dp_audio_stereo_set_mix(false);
    } else if (state->state.acl_state == IBRT_CONN_ACL_DISCONNECTED) {
        a2dp_audio_stereo_set_mix(true);
    }
#endif

    switch (state->state.acl_state) {
        case IBRT_CONN_ACL_CONNECTED:
            break;
        case IBRT_CONN_ACL_PROFILES_CONNECTED:
            soundTwsLeftRightSideConfirm();
            break;
        case IBRT_CONN_ACL_DISCONNECTED:
            break;
        case IBRT_CONN_ACL_CONNECTING_CANCELED:
            break;
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
            soundTwsConnectingFailedHandle(reason_code);
            break;
        default:
            break;
    }
}

void saBtAccessModeCallback(btif_accessible_mode_t mode)
{
    switch (mode) {
        case BTIF_BAM_NOT_ACCESSIBLE:
        case BTIF_BAM_DISCOVERABLE_ONLY:
        case BTIF_BAM_CONNECTABLE_ONLY:
        case BTIF_BAM_GENERAL_ACCESSIBLE:
            s_ctx.bt_access_mode = mode;
            break;
        default:
            break;
    }
}

void saUxSvcEvtRunComplete(app_ui_evt_t evt)
{
    LOG_D("Earbud:evt=[%s] complete", app_ui_event_to_string(evt));

    switch (evt) {
        case APP_UI_EV_CASE_OPEN:
            soundSubComplete(SoundEvBtEnable);
            break;
        case APP_UI_EV_CASE_CLOSE:
            soundSubComplete(SoundEvBtDisable);
            break;
        case APP_UI_EV_TWS_PAIRING:
            soundSubComplete(SoundEvBtPairing);
            break;
        case APP_UI_EV_ALL_DISCONNECT_SIG:
            soundSubComplete(SoundEvBtDiscAll);
            break;
        case APP_UI_EV_KEEP_ONLY_MOB_LINK:
            soundSubComplete(SoundEvBtKeepOnlyMob);
        default:
            break;
    }
}

void saBtPairingModeEntry()
{
    soundEventEntry(SoundEvStaPairingEnter);
}

void saBtPairingModeExit()
{
    soundEventEntry(SoundEvStaPairingExit);
}

static ibrt_link_status_changed_cb_t linkStatusCbs = {
    .ibrt_a2dp_state_changed            = saBtA2dpCallback,
    .ibrt_tws_acl_state_changed         = saBtTwsAclCallback,
    .ibrt_access_mode_changed           = saBtAccessModeCallback,
};

static ibrt_mgr_status_changed_cb_t uxSvcStatusCbs = {
    .ibrt_mgr_event_run_comp_hook       = saUxSvcEvtRunComplete,
    .ibrt_mgr_pairing_mode_entry_hook   = saBtPairingModeEntry,
    .ibrt_mgr_pairing_mode_exit_hook    = saBtPairingModeExit,
};

void saRegisterCallbacks()
{
    app_ui_register_link_status_callback(&linkStatusCbs);
    app_ui_register_mgr_status_callback(&uxSvcStatusCbs);
    app_ui_register_local_stream_callback(saBtLoaclStreamCallback);
}

void saBtEnable()
{
    app_dev_mgr_event_entry(APP_UI_EV_CASE_OPEN);
}

void saBtPairing()
{
    if (app_ui_in_pairing_mode()) {
        app_ui_exit_pairing_mode(true);
    }
    app_dev_mgr_event_entry(APP_UI_EV_TWS_PAIRING);
}

void saBtExitPairing()
{
    if (app_ui_in_pairing_mode()) {
        app_ui_exit_pairing_mode(true);
    }
}

void saBtKeepOnlyMobileLink()
{
    app_ui_keep_only_mobile_link();
}

void saBtDisable()
{
    app_dev_mgr_event_entry(APP_UI_EV_CASE_CLOSE);
}

void saBtCancelPage(bt_bdaddr_t *addr)
{
    app_ui_cancel_page(addr);
}

bool saBtStashAccessMode()
{
    if (scanMgrModeStash()) {
        scanMgrReset();
        return true;
    }
    return false;
}

void saBtPopAccessMode()
{
    scanMgrModeRecover();
}

bool saAudioIsStreaming()
{
    return app_audio_adm_is_any_device_is_streaming();
}

bool saBtGetRemoteName(const bt_bdaddr_t *remote_addr, char *nameStr, uint8_t *nameLen)
{
    return app_ui_get_remote_name(remote_addr, nameStr, nameLen);
}

bool saBtSupportMultipoint()
{
    return app_ui_support_multipoint();
}

bool saBtEnableMultipoint()
{
    return false;
}

bool saBtDisableMultipoint()
{
    return false;
}

bool saBtGetPairedDeviceList(bt_bdaddr_t d_list[], uint8_t size, uint8_t* count)
{
    if (count == nullptr || d_list == nullptr) {
        LOG_D("Input invalid param");
        return false;
    }

    nvrec_btdevicerecord* pNvRecord;
    int record_num = nv_record_get_paired_dev_list(&pNvRecord);
    uint8_t pairedMobileNum = 0;
    *count = 0;

    if (record_num > 0) {
        for (uint8_t i = 0; i < record_num; i++) {
            ibrt_link_type_e link_type = app_tws_ibrt_get_link_type_by_addr(&pNvRecord[i].record.bdAddr);
            if ((link_type == MOBILE_LINK) && (pairedMobileNum < size)) {
                memcpy(&d_list[pairedMobileNum], &pNvRecord[i].record.bdAddr, BTIF_BD_ADDR_SIZE);
                pairedMobileNum++;
            }
        }
        *count = pairedMobileNum;
    }

    return true;
}

bool saBtCleanPairedDeviceList()
{
    nv_record_ddbrec_clear_all_bt_paired_list();

    return true;
}

bool saBtCleanPairedDeviceRecord(const bt_bdaddr_t *device_addr)
{
    if (app_ui_destroy_device(device_addr, true)) {
        return true;
    }

    bth_ef_nv_delete_record(device_addr);

    return false;
}

bool saBtDisconnectDevice(const bt_bdaddr_t* device_addr)
{
    if (bts_bt_conn_dev_acl_link_connected(device_addr) || bts_ibrt_conn_is_ibrt_connected(device_addr))
    {
        app_ui_destroy_device(device_addr,false);
        return true;
    }
    LOG_D("No connection...");
    return false;
}

bool saBtConnectDevice(const bt_bdaddr_t *device_addr)
{
    if (app_ui_max_mobile_device_connected()) {
        LOG_D("No resource...");
        return false;
    }
    bta_tws_connect_bt_device(device_addr, 0);
    return true;
}

bool saBtConnectTws()
{
    best_btmgr_send_msg(APP_UI_EV_TWS_CONNECT_SIG);
    return true;
}

bool saBtAutoConnect()
{
    best_btmgr_send_msg(APP_UI_EV_AUTO_CONNECT_SIG);
    return true;
}

bool saBtDisconnectAll()
{
   best_btmgr_send_msg(APP_UI_EV_ALL_DISCONNECT_SIG);
    return true;
}

void saBtShutdown()
{
    app_ui_shutdown();
}

void saBtLoadDeviceFromRecord()
{
    app_ui_load_device_from_record_when_no_instance();
}

uint32_t saBtTwsTicks()
{
    return bt_syn_get_curr_ticks(bts_tws_if_get_tws_acl_handle());
}

bool saBtIsTwsAddress(const bt_bdaddr_t* btAddr)
{
    uint8_t *bt_local_addr = bts_tws_if_get_local_addr();
    uint8_t *bt_peer_addr = bts_tws_if_get_peer_addr();

    if (!nv_record_tws_is_enabled()) {
        return false;
    }

    if (!memcmp(btAddr, bt_local_addr, BTIF_BD_ADDR_SIZE) ||
        !memcmp(btAddr, bt_peer_addr, BTIF_BD_ADDR_SIZE)) {
        return true;
    } else {
        return false;
    }
}

void saBtCancelALLConnectingDevices()
{
    return app_ui_cancel_all_connecting_bt_device(false);
}

bt_bdaddr_t* saBtGetPeerTwsDeviceAddress()
{
    uint8_t *bt_peer_addr = bts_tws_if_get_peer_addr();

    return (bt_bdaddr_t *)bt_peer_addr;
}

bool saTwsEnabledInRecord()
{
    return nv_record_tws_is_enabled();
}

bool saTwsIsConnected()
{
    return bts_tws_channel_is_connected();
}

bool saTwsIsNvMaster()
{
    if (!nv_record_tws_is_enabled()) {
        return false;
    }

    SoundTWSRole role = (SoundTWSRole)nv_record_get_ibrt_mode();
    if (role == RoleMaster) {
        return true;
    }

    return false;
}

bool saTwsIsNvSlave()
{
    if (!nv_record_tws_is_enabled()) {
        return false;
    }

    SoundTWSRole role = (SoundTWSRole)nv_record_get_ibrt_mode();
    if (role == RoleSlave) {
        return true;
    }

    return false;
}

bool saTwsIsMaster()
{
    if (bts_core_get_ui_role() == BT_IBRT_MASTER) {
        return true;
    }
    return false;
}

bool saTwsIsSlave()
{
    if (bts_core_get_ui_role() == BT_IBRT_SLAVE) {
        return true;
    }
    return false;
}

bool saTwsRoleSwitch()
{
    if (!bts_tws_channel_is_connected()) {
        LOG_D("Start tws role switch failed for no tws conenction");
        return false;
    }

    bool rs2m = true;

    if (bts_core_get_ui_role() == BT_IBRT_MASTER) {
        rs2m = false;
    }

    return app_ui_user_role_switch(rs2m);
}

bool saBtGetFactoryName(char* nameStr, uint8_t* nameLen)
{
    if (nameStr == nullptr || nameLen == nullptr) {
        LOG_D("Warning: input null pointer in %s", __func__);
        return false;
    }

    uint8_t* fBtName = factory_section_get_bt_name();
    uint8_t len = strlen((const char*)fBtName);

    if (len == 0) {
        LOG_D("Warning: factory name null in %s", __func__);
        return false;
    }

    memcpy((char*)nameStr, (char*)fBtName, len);
    nameStr[len] = '\0';
    *nameLen = len;

    return true;
}

bool saBtGetTwsName(char* nameStr, uint8_t* nameLen)
{
    if (nameStr == nullptr || nameLen == nullptr) {
        LOG_D("Warning: input null pointer in %s", __func__);
        return false;
    }

    if (nv_record_tws_name_is_valid() && nv_record_get_tws_name((uint8_t*)nameStr, nameLen) == 0) {
        return true;
    }

    return false;
}

bool saBtGetLocalName(char* nameStr, uint8_t* nameLen)
{
    if (nameStr == nullptr || nameLen == nullptr) {
        LOG_D("Warning: input null pointer in %s", __func__);
        return false;
    }

    if (nv_record_tws_is_enabled()) {
        return saBtGetTwsName(nameStr, nameLen);
    } else {
        return saBtGetFactoryName(nameStr, nameLen);
    }
}

uint32_t saAudioChannelGet()
{
    return bts_bt_if_get_audio_chnl_sel();
}

void saTwsAudioChnlSwitch()
{
    uint32_t audio_chnl_sel = bts_bt_if_get_audio_chnl_sel();

    LOG_I("L&R audio channel switch, cur_chnl=%d", audio_chnl_sel);
    if (audio_chnl_sel == BT_AUDIO_CHANNEL_SELECT_LCHNL) {
        app_tws_ibrt_reconfig_audio_chnl(BT_AUDIO_CHANNEL_SELECT_RCHNL);
        nv_record_update_tws_side(SideRight);
    } else if (audio_chnl_sel == BT_AUDIO_CHANNEL_SELECT_RCHNL) {
        app_tws_ibrt_reconfig_audio_chnl(BT_AUDIO_CHANNEL_SELECT_LCHNL);
        nv_record_update_tws_side(SideLeft);
    }
}

SoundTWSSide saTwsCurrSide()
{
    return (SoundTWSSide)nv_record_get_tws_side();
}

void saTwsSideConfig(SoundTWSSide side)
{
    if (side == SideRight) {
        app_tws_ibrt_reconfig_audio_chnl(BT_AUDIO_CHANNEL_SELECT_RCHNL);
        nv_record_update_tws_side(SideRight);
    } else if (side == SideLeft) {
        app_tws_ibrt_reconfig_audio_chnl(BT_AUDIO_CHANNEL_SELECT_LCHNL);
        nv_record_update_tws_side(SideLeft);
    }
}

void saRegisterTwsRecvDataCallback(void (*fn)(uint8_t *, uint16_t))
{
    best_btmgr_tws_chnl_register(TWS_CHNL_USER_SOUND, fn);
}

bool saTwsSendData(uint8_t *data_buf, uint16_t data_len)
{
    return best_btmgr_tws_chnl_send_data(TWS_CHNL_USER_SOUND, data_buf, data_len);
}

void saBtInit()
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    if (!bt_host_cfg->bt_sink_enable) {
        RUNTIME_ASSERT(0, "BT Sink not enabled!");
    }

    app_tws_ibrt_init();
    saBtSettingLoad();
    app_ibrt_tws_ext_cmd_init();
    app_ibrt_conn_init();
    app_ui_init();
    saRegisterCallbacks();
}

void saBtSettingLoad()
{
    uint32_t audio_chnl_sel = bts_bt_if_get_audio_chnl_sel();
    uint8_t *bt_local_addr = bts_tws_if_get_local_addr();
    uint8_t nv_role = bts_tws_if_get_nv_role();
    uint8_t* fBtAddr = factory_section_get_bt_address();
    SoundTWSRole role = RoleUnknow;
    SoundTWSSide side = SideUnknown;
    uint8_t nameStr[BT_NAME_MAX_LEN];
    uint8_t nameLen;

    memcpy(bt_local_addr, fBtAddr, BD_ADDR_LEN);

    if (nv_record_tws_is_enabled()) {
        role = (SoundTWSRole)nv_record_get_ibrt_mode();
        side = (SoundTWSSide)nv_record_get_tws_side();
        uint8_t* pAddr = nv_record_get_ibrt_peer_addr();
        fBtAddr = factory_section_get_bt_address();

        bool isRightMaster = false;

        if ((role == BT_IBRT_MASTER && side == SideRight) ||
            (role == BT_IBRT_SLAVE && side == SideLeft)) {
            isRightMaster = true;
        }

        if (role == RoleMaster) {
            app_tws_ibrt_reconfig_role(role, fBtAddr, pAddr, isRightMaster);
        } else if (role == RoleSlave) {
            app_tws_ibrt_reconfig_role(role, pAddr, fBtAddr, isRightMaster);
        }

        app_tws_ibrt_use_the_same_bd_addr();

        if (saBtGetTwsName((char *)nameStr, &nameLen)) {
            btif_set_local_name((unsigned char *)nameStr, nameLen + 1);
        } else {
            LOG_D("Warning:why tws name invalid");
        }
    } else {
        btif_me_set_bt_address(fBtAddr);

        nv_role = RoleUnknow;
        bts_tws_if_update_nv_role(RoleUnknow);
        bts_bt_if_update_audio_chnl_sel(A2DP_AUDIO_CHANNEL_SELECT_STEREO);
        audio_chnl_sel = A2DP_AUDIO_CHANNEL_SELECT_STEREO;
        bts_core_set_ui_role(RoleUnknow);

        if (saBtGetFactoryName((char *)nameStr, &nameLen)) {
            btif_set_local_name((unsigned char *)nameStr, nameLen + 1);
        } else {
            LOG_D("Warning:why factory name invalid");
        }
    }

    hal_trace_global_tag_register(sound_fill_trace_debug_info);

    LOG_I("Setting:Load from record");
    if (nv_role == RoleUnknow) {
        uint8_t* pa = bt_local_addr;
        uint8_t* pf = fBtAddr;
        LOG_I("Setting:Freeman Mode");
        LOG_I("Setting:Name: %s", (char*)nameStr);
        LOG_I("Setting:Origin  Addr:%02x:%02x:%02x:%02x:%02x:%02x", pf[0], pf[1], pf[2], pf[3], pf[4], pf[5]);
        LOG_I("Setting:Local   Addr:%02x:%02x:%02x:%02x:%02x:%02x", pa[0], pa[1], pa[2], pa[3], pa[4], pa[5]);
        LOG_I("Setting:AudioChnlSel:%d", audio_chnl_sel);
    } else {
        uint8_t* pa = bt_local_addr;
        uint8_t* pf = fBtAddr;
        LOG_I("Setting:TWS Mode, nvRole=%s, side=%s", soundRole2str(role), soundSide2str(side));
        LOG_I("Setting:Name: %s", (char*)nameStr);
        LOG_I("Setting:Origin  Addr:%02x:%02x:%02x:%02x:%02x:%02x", pf[0], pf[1], pf[2], pf[3], pf[4], pf[5]);
        LOG_I("Setting:Local   Addr:%02x:%02x:%02x:%02x:%02x:%02x", pa[0], pa[1], pa[2], pa[3], pa[4], pa[5]);
        LOG_I("Setting:AudioChnlSel:%d", audio_chnl_sel);
    }
}

bool saBtUpdateTwsInfo(bt_bdaddr_t* peerAddr, SoundTWSRole role, SoundTWSSide side, uint8_t* nameStr, uint8_t nameLen)
{
    uint8_t *bt_local_addr = bts_tws_if_get_local_addr();
    const uint8_t* pAddr = (const uint8_t*)peerAddr;

    if (!nv_record_tws_is_enabled()) {
        nv_record_set_tws_enable();
    }

    if (nv_record_set_tws_name(nameStr, nameLen) != 0) {
        LOG_D("Warning:Set nv tws name failed, please check");
        return false;
    }

    uint8_t* fBtAddr = factory_section_get_bt_address();
    memcpy(bt_local_addr, fBtAddr, BD_ADDR_LEN);

    bool isRightMaster = false;

    if ((role == BT_IBRT_MASTER && side == SideRight) ||
        (role == BT_IBRT_SLAVE && side == SideLeft)) {
        isRightMaster = true;
    }

    nv_record_update_tws_side(side);

    if (BT_IBRT_MASTER == role) {
        app_tws_ibrt_reconfig_role(role, fBtAddr, pAddr, isRightMaster);
    } else if (BT_IBRT_SLAVE == role) {
        app_tws_ibrt_reconfig_role(role, pAddr, fBtAddr, isRightMaster);
    }

    a2dp_audio_set_channel_select((A2DP_AUDIO_CHANNEL_SELECT_E)saAudioChannelGet());

    app_tws_ibrt_use_the_same_bd_addr();
    btif_set_local_name(nameStr, nameLen + 1);

    app_ibrt_conn_clear_freeman_enable();

    return true;
}

bool saBtResetOrigin()
{
    uint8_t *bt_local_addr = bts_tws_if_get_local_addr();
    uint8_t *bt_peer_addr = bts_tws_if_get_peer_addr();
    uint8_t nameStr[BT_NAME_MAX_LEN];
    uint8_t nameLen;

    if (nv_record_tws_is_enabled()) {
        nv_record_clean_tws_enable();
    }

    if (nv_record_tws_name_is_valid()) {
        nv_record_clean_tws_name();
    }

    app_ibrt_conn_set_freeman_enable();

    uint8_t* fBtAddr = factory_section_get_bt_address();

    memcpy(bt_local_addr, fBtAddr, BD_ADDR_LEN);
    memset(bt_peer_addr, 0, BD_ADDR_LEN);

    btif_me_set_bt_address(fBtAddr);

    if (saBtGetFactoryName((char*)nameStr, &nameLen)) {
        btif_set_local_name(nameStr, nameLen + 1);
    } else {
        LOG_D("Warning: why factory name invalid");
    }
    bts_tws_if_update_nv_role(RoleUnknow);
    bts_bt_if_update_audio_chnl_sel(A2DP_AUDIO_CHANNEL_SELECT_STEREO);
    a2dp_audio_set_channel_select(A2DP_AUDIO_CHANNEL_SELECT_STEREO);
    bts_core_set_ui_role(RoleUnknow);

    return true;
}

void saStashRecord()
{
    nv_record_stash_original_bt_record();
}

void saPopRecord()
{
    nv_record_pop_original_bt_record();
}

/**
 * @brief TWS address is the local address from bt ctrl ctx.
 * Delete the nv record of the address.
 */
void saDeleteTwsConnRecord()
{
    nv_record_ddbrec_delete((const bt_bdaddr_t *)bts_tws_if_get_local_addr());
}

/**
 * @brief Custom config will set Freeman mask when custom
 * config called after ui init complete. However, in
 * sound application, Freeman mask shall load from
 * record.
 */
void saUpdateFreemanMaskFromRecord()
{
    if (nv_record_tws_is_enabled()) {
        app_ibrt_conn_clear_freeman_enable();
    } else {
        app_ibrt_conn_set_freeman_enable();
    }
}

uint8_t saGetA2dpPlayPauseState(uint8_t device_id)
{
    bt_avrcp_state_t avrcp_state = bes_bt_avrcp_get_state(device_id);
    return avrcp_state.avrcp_play_pause_flag;
}

void saGetA2dpState(bt_bdaddr_t remote_addr)
{
   const static char* a2dp_state_strings[] = {
    "IDLE",
    "CODEC_CONFIGURED",
    "OPEN",
    "STREAMING",
    "CLOSED",
    "ABORTING"
   };
   bta_a2dp_state_t a2dp_state;
   bta_profile_status_t  status = bta_get_a2dp_state(&remote_addr, &a2dp_state);
   if(BTA_PROFILE_STATUS_SUCCESS == status)
   {
       LOG_I("ibrt_test:a2dp_state=%s",a2dp_state_strings[a2dp_state]);
   }
   else
   {
       LOG_I("ibrt_test:get a2dp state error");
   }
}

void saGetAvrcpState(bt_bdaddr_t remote_addr)
{
    const static char* avrcp_state_strings[] = {
        "DISCONNECTED",
        "CONNECTED",
        "PLAYING",
        "PAUSED",
        "VOLUME_UPDATED"
    };
    bta_avrcp_state_t avrcp_state;
    bta_profile_status_t status = bta_get_avrcp_state(&remote_addr, &avrcp_state);
    if(BTA_PROFILE_STATUS_SUCCESS == status)
    {
        LOG_I("ibrt_test:avrcp_state=%s",avrcp_state_strings[avrcp_state]);
    }
    else
    {
        LOG_I("ibrt_test:get avrcp state error");
    }
}

void saGetHfpState(bt_bdaddr_t remote_addr)
{
    const static char* hfp_state_strings[] = {
        "SLC_DISCONNECTED",
        "CLOSED",
        "SCO_CLOSED",
        "PENDING",
        "SLC_OPEN",
        "NEGOTIATE",
        "CODEC_CONFIGURED",
        "SCO_OPEN",
        "INCOMING_CALL",
        "OUTGOING_CALL",
        "RING_INDICATION"
    };
    bta_hfp_state_t hfp_state;
    bta_profile_status_t status = bta_hf_get_hfp_state(&remote_addr, &hfp_state);
    if(BTA_PROFILE_STATUS_SUCCESS == status)
    {
        LOG_I("ibrt_test:hfp_state=%s",hfp_state_strings[hfp_state]);
    }
    else
    {
        LOG_I("ibrt_test:get hfp state error");
    }
}

void saGetCallState(bt_bdaddr_t remote_addr)
{
    const static char* call_status_strings[] = {
        "NO_CALL",
        "CALL_ACTIVE",
        "HOLD",
        "INCOMMING",
        "OUTGOING",
        "ALERT"
    };
    bta_call_status_t call_status;
    bta_profile_status_t status = bta_hf_get_hfp_call_status(&remote_addr, &call_status);
    if(BTA_PROFILE_STATUS_SUCCESS == status)
    {
        LOG_I("ibrt_test:call_status=%s",call_status_strings[call_status]);
    }
    else
    {
        LOG_I("ibrt_test:get call status error");
    }
}

void saBtCloseAccessMode(bool disable)
{
    if (disable)
    {
        app_bt_set_access_mode(BTIF_BAM_NOT_ACCESSIBLE);
    }
    else
    {
        app_bt_set_access_mode(BTIF_BAM_CONNECTABLE_ONLY);
    }
}
