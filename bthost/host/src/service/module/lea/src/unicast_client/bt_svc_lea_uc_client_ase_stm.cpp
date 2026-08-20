/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
 ****************************************************************************/
#ifdef AOB_MOBILE_ENABLED
/*****************************header include********************************/
#include "bluetooth_bt_api.h"
#include "app_bt_func.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"
#include "list.h"
#include "hsm.h"

#include "ble_aob_common.h"
#include "bes_aob_api.h"
#include "app_bap_uc_cli_msg.h"

#include "aob_mgr_gaf_evt.h"
#include "app_gaf_custom_api.h"
#include "aob_media_api.h"

#include "bt_svc_lea_uc_client_api.h"
#include "bt_svc_lea_uc_client.h"
#include "bt_svc_lea_uc_client_ase_stm.h"

#include "bt_service.h"
#include "bt_service_thread.h"

/************************private macro defination***************************/
#define LEA_ASE_STM_NUM                     (APP_BAP_DFT_ASCC_TOTAL_NB_ASE_CFG)
#define LEA_ASE_STM_INVALID_LID             (0xFF)
#define LEA_ASE_STM_LAST_IN_USE             (1)
#define LEA_ASE_STM_TIMEOUT                 (5000)
#define LEA_ASE_STM_RETRY_MAX_CNT           (3)

#define LEA_ASE_STM_CIG_STATE_IDLE                0
#define LEA_ASE_STM_CIG_STATE_CREATED             0xFFFFFFFF
#define LEA_ASE_STM_CIG_STATE_RECFGING            0xFFFFFFFE

#define LEA_ASE_STM_TIMER_NAME              "bts_lea_uc_cli_timer"

/************************private type defination****************************/
typedef enum
{
    LEA_ASE_ELEMENT_CON_LID,
    LEA_ASE_ELEMENT_ASE_LID,
    LEA_ASE_ELEMENT_ASE_LID_W_EVT,
} LEA_ASE_STM_FIND_TYPE_E;

typedef enum
{
    LEA_ASE_STM_STATUS_READY,
    LEA_ASE_STM_STATUS_BUSY,
    LEA_ASE_STM_STATUS_DUPLICATE,

    LEA_ASE_STM_STATUS_UNKNOW,
} LEA_ASE_STM_STATUS_E;


/* LEA ASE control block */
typedef struct
{
    Hsm                               parent;

    State                               idle;
    State                    codec_configure;
    State                      qos_configure;
    State                           enabling;
    State                          streaming;
    State                          disabling;
    State                          releasing;

    osTimerId_t                     timer_id;
    LEA_ASE_STM_CFG_INFO_T           ase_cfg;

    uint8_t                          con_lid;
    uint8_t                          grp_lid;
    uint8_t                          ase_lid;
    uint8_t                           cis_id;
    uint8_t                        direction;
    uint8_t                          busy: 1;
    uint8_t                     retry_cnt: 3;
    uint8_t                 reconfiguring: 1;
    uint8_t                           rfu: 2;

    list_t*                      stm_msg_list;
} lea_ase_stm_t;

typedef struct
{
    lea_ase_stm_t       stm[LEA_ASE_STM_NUM];

    bool                auto_prepare;
    uint32_t            cig_state[BTS_LEA_UC_CLI_CIG_MAX];
} lea_ase_stm_env_t;

/************************private variable defination************************/
/**
 * @brief Internal use value declaration
 */
static lea_ase_stm_env_t lea_ase_stm_env = {0};

/**********************private function declaration*************************/
/**
 * @brief Func define
 */
POSSIBLY_UNUSED static const char *lea_ase_stm_event_to_string(int event)
{
#define CASES(s) case s:return "["#s"]";

    switch (event)
    {
            CASES(LEA_REQ_ASE_START)
            CASES(LEA_REQ_ASE_CODEC_CONFIGURE)
            CASES(LEA_REQ_ASE_QOS_CONFIGURE)
            CASES(LEA_REQ_ASE_ENABLE)
            CASES(LEA_REQ_ASE_DISABLE)
            CASES(LEA_REQ_ASE_RELEASE)
            CASES(LEA_EVT_ASE_CODEC_CONFIGURED)
            CASES(LEA_EVT_ASE_UC_GRP_CREATED)
            CASES(LEA_EVT_ASE_QOS_CONFIGURED)
            CASES(LEA_EVT_ASE_ENABLED)
            CASES(LEA_EVT_ASE_DISABLED)
            CASES(LEA_EVT_ASE_RELEASED)
            CASES(LEA_EVT_ASE_UC_GRP_REMOVED)
            CASES(LEA_EVT_ASE_IDLE)
            CASES(LEA_EVT_ASE_RECFG_UC_GRP)
            CASES(START_EVT)
            CASES(ENTRY_EVT)
            CASES(EXIT_EVT)
    }
    return "[UNDEFINE EVENT]";
}

/// internal API
LEA_ASE_STM_STATE_E bt_svc_lea_uc_client_ase_stm_get_cur_state(lea_ase_stm_t *p_stm)
{
    if (!p_stm)
    {
        LOG_E("%s, ASE STM null, lid:%d, ca:%p",  __func__, p_stm->ase_lid, __builtin_return_address(0));
        return LEA_ASE_STATE_UNKNOW;
    }

    LEA_ASE_STM_STATE_E state = LEA_ASE_STATE_UNKNOW;

    if (p_stm->parent.curr == &p_stm->idle)
    {
        state = LEA_ASE_STATE_IDLE;
    }
    else if (p_stm->parent.curr == &p_stm->codec_configure)
    {
        state = LEA_ASE_STATE_CODEC_CONFIGUED;
    }
    else if (p_stm->parent.curr == &p_stm->qos_configure)
    {
        state = LEA_ASE_STATE_QOS_CONFIGUED;
    }
    else if (p_stm->parent.curr == &p_stm->enabling)
    {
        state = LEA_ASE_STATE_ENABLING;
    }
    else if (p_stm->parent.curr == &p_stm->streaming)
    {
        state = LEA_ASE_STATE_STREAMING;
    }
    else if (p_stm->parent.curr == &p_stm->disabling)
    {
        state = LEA_ASE_STATE_DISABLING;
    }
    else if (p_stm->parent.curr == &p_stm->releasing)
    {
        state = LEA_ASE_STATE_RELEASING;
    }

    return state;
}

static void bt_svc_lea_uc_client_ase_stm_supervisor_timer_handler(void *ctx)
{
    lea_ase_stm_t *stm = (lea_ase_stm_t *)ctx;
    stm->retry_cnt++;
    LOG_I("(d%d)%s(%d), cnt:%d", stm->con_lid, __func__,
          stm->ase_lid, stm->retry_cnt);

    bt_svc_lea_uc_client_ase_stm_send_msg(stm->ase_lid, LEA_EVT_ASE_TIMEOUT, 0, 0);
}

POSSIBLY_UNUSED static uint8_t bt_svc_lea_uc_client_ase_stm_get_stm_cnt_in_qos_cfg(void)
{
    LEA_ASE_STM_STATE_E state = LEA_ASE_STATE_UNKNOW;
    uint8_t total_num = 0;
    for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
    {
        state = bt_svc_lea_uc_client_ase_stm_get_cur_state(&lea_ase_stm_env.stm[i]);
        if (LEA_ASE_STATE_QOS_CONFIGUED == state)
        {
            total_num++;
        }
    }

    return total_num;
}

__INLINE static void bt_svc_lea_uc_client_ase_stm_configure_codec(lea_ase_stm_t *stm)
{
    CHECK_SIZE_TYPE(app_gaf_bap_cfg_t, sizeof(AOB_BAP_CFG_T));

    app_gaf_bap_cfg_t codec_cfg = *(app_gaf_bap_cfg_t *)&stm->ase_cfg.codec_cfg;

    app_bap_uc_cli_configure_codec_with_cfg(stm->ase_lid, stm->grp_lid, stm->cis_id,
                                            (const app_gaf_codec_id_t *)&stm->ase_cfg.codec_id, &codec_cfg);
}

__INLINE static void bt_svc_lea_uc_client_ase_stm_save_ase_cfg_info(lea_ase_stm_t *stm, void *p_info)
{
    LEA_ASE_STM_CFG_INFO_T *p_cfg = (LEA_ASE_STM_CFG_INFO_T *)p_info;

    if (p_info != NULL)
    {
        memcpy(&stm->ase_cfg, p_cfg, sizeof(LEA_ASE_STM_CFG_INFO_T));
    }
    else
    {
        LOG_D("%s p_info is NULL!", __func__);
    }
}

/// Pending list operation
static bool bt_svc_lea_uc_client_ase_stm_list_refresh(lea_ase_stm_t *stm)
{
    bool ret = true;
    list_node_t *node = NULL;
    Msg *p_info = NULL;
    lea_ase_stm_t *p_stm = NULL;
    LOG_D("%s, stm:", __func__);
    stm->busy = false;

    if (!stm->stm_msg_list)
    {
        return ret;
    }

    /// Give priority to finding STM with the same link
    node = list_begin(stm->stm_msg_list);
    if (!node)
    {
        LOG_W("(d%d)LE-ASE(%d):%s no pending op", stm->con_lid,
              stm->ase_lid, __func__);
        ret = false;
        goto exit;
    }
    else
    {
        p_info = (Msg *)node->data;
    }
    p_stm = (lea_ase_stm_t *)p_info->param2;

    LOG_D("%s, stm:%p", __func__, p_stm);
    LOG_I("(d%d)LE-ASE(%d):%s, (d%d)Pending EVT(%d):%d", stm->con_lid,
          stm->ase_lid, __func__, p_stm->con_lid, p_stm->ase_lid, p_info->evt);

    if (p_info->evt == LEA_REQ_ASE_CODEC_CONFIGURE)
    {
        LEA_ASE_STM_STATE_E state = bt_svc_lea_uc_client_ase_stm_get_cur_state(p_stm);
        // Only state idle need Start
        if (state == LEA_ASE_STATE_IDLE)
        {
            p_info->evt = LEA_REQ_ASE_START;
        }
    }

    list_remove(stm->stm_msg_list, p_info);
    LOG_I("%s, stm:%p, %d", __func__, p_stm, p_info->evt);
    bt_svc_lea_uc_client_ase_stm_send_msg(p_stm->ase_lid, (LEA_ASE_STM_EVENT_E)p_info->evt, p_info->param0, 0);

exit:
    return ret;
}

static void bt_svc_lea_uc_client_ase_stm_list_free(void *data)
{
    bt_svc_base_buf_free(data);
}

static void bt_svc_lea_uc_client_ase_stm_list_clear(lea_ase_stm_t *stm)
{
    list_clear(stm->stm_msg_list);
}

static void bt_svc_lea_uc_client_ase_stm_add_pending_list(Msg* msg)
{
    uint8_t* pending_msg = NULL;
    lea_ase_stm_t *stm = (lea_ase_stm_t *)msg->param2;

    LOG_I("(d%d)%s(%d), stm:%p, evt:%d", stm->con_lid, __func__, stm->ase_lid, stm, msg->evt);


    pending_msg = bt_svc_base_buf_malloc(sizeof(Msg));
    if (!pending_msg)
    {
        LOG_E("(d%d)(%d): event=%d, pending fail!", stm->con_lid, stm->ase_lid, msg->evt);
        return;
    }

    memcpy(pending_msg, msg, sizeof(Msg));

    list_append(stm->stm_msg_list, (void *)pending_msg);
}

static bool bt_svc_lea_uc_client_ase_release_check(uint8_t con_lid, uint8_t ase_lid)
{
    lea_ase_stm_t* ase_stm = NULL;;
    LEA_ASE_STM_STATE_E ase_state;

    if ((con_lid == LEA_ASE_STM_INVALID_LID) ||
        (ase_lid == LEA_ASE_STM_INVALID_LID))
    {
        LOG_E( "[%s][%d]: %d, %d", __FUNCTION__, __LINE__, con_lid, ase_lid);
        return false;
    }

    for (int idx =0; idx < LEA_ASE_STM_NUM; ++idx)
    {
        ase_stm = &lea_ase_stm_env.stm[idx];
        ase_state = bt_svc_lea_uc_client_ase_stm_get_cur_state(ase_stm);
        if (ase_state == LEA_ASE_STATE_IDLE)
        {
            continue;
        }

        if (ase_stm->con_lid == con_lid)
        {
            if ((ase_stm->parent.curr == &ase_stm->enabling) ||
                (ase_stm->parent.curr == &ase_stm->streaming) ||
                (ase_stm->parent.curr == &ase_stm->disabling))
            {
                return false;
            }
        }
    }

    for (int idx =0; idx < LEA_ASE_STM_NUM; ++idx)
    {
        ase_stm = &lea_ase_stm_env.stm[idx];
        ase_state = bt_svc_lea_uc_client_ase_stm_get_cur_state(ase_stm);
        if (ase_state == LEA_ASE_STATE_IDLE)
        {
            continue;
        }

        if ((ase_stm->con_lid == con_lid) &&
            (ase_stm->ase_lid != ase_lid) &&
            (ase_stm->parent.curr == &ase_stm->qos_configure))
        {
            bt_svc_lea_uc_client_ase_stm_send_msg(ase_stm->ase_lid, LEA_REQ_ASE_RELEASE, (uint32_t)ase_stm->ase_lid, 0);
        }
    }

    return true;
}

static void bt_svc_lea_uc_client_ase_stm_event_handle(uint8_t*data, int len)
{
    Msg* message = (Msg*)data;
    lea_ase_stm_t *p_ase_stm = (lea_ase_stm_t *)message->param2;

    if (message->evt <= LEA_REQ_ASE_RELEASE)
    {
        if (p_ase_stm->busy)
        {
            bt_svc_lea_uc_client_ase_stm_add_pending_list(message);
            return;
        }

        p_ase_stm->busy = true;
    }

    HsmOnEvent((Hsm *)p_ase_stm, message);
}

static void bt_svc_lea_uc_client_ase_stm_handle_event(lea_ase_stm_t * stm_ptr, LEA_ASE_STM_EVENT_E evt,
                                                      uint32_t param0, uint32_t param1)
{
    Msg message;

    if (!stm_ptr)
    {
        LOG_W("[%s][%d]: %d", __FUNCTION__, __LINE__, evt);
        return;
    }

    message.evt = (Event)evt;
    message.param0 = param0;
    message.param1 = param1;
    message.param2 = (uint32_t)stm_ptr;

    bt_svc_base_thread_run_func(bt_svc_lea_uc_client_ase_stm_event_handle, (uint8_t *)&message, sizeof(message));
}

static void bt_svc_lea_uc_client_ase_stm_enable_stream(lea_ase_stm_t *me)
{
#if (DSA_LE_SUPPORT)
    app_gaf_bap_cfg_t codec_cfg = *(app_gaf_bap_cfg_t *)&me->ase_cfg.codec_cfg;

    app_bap_uc_cli_qos_cfg_t qos_cfg =
    {
        .phy = APP_BAP_DFT_ASCC_PRFE_PHY,
        .retx_nb = 10,
        .pres_delay_us = 40000,
    };

    qos_cfg.max_sdu_size = app_bap_get_audio_location_l_r_cnt(codec_cfg.param.location_bf) * codec_cfg.param.frame_octet;

    app_bap_uc_cli_fast_enable_stream(me->ase_lid, me->grp_lid, me->cis_id, APP_BAP_DFT_CIG_UPDATE_CFG_ID,
                                      (const app_gaf_codec_id_t *)&me->ase_cfg.codec_id, &codec_cfg,
                                      &qos_cfg, me->ase_cfg.context_type);
#else
    app_bap_uc_cli_enable_stream(me->ase_lid, me->ase_cfg.context_type);
#endif
}

/**************************** State machine handling *****************************/
Msg const *bt_svc_lea_uc_client_ase_stm_parent_state(lea_ase_stm_t *me, Msg *msg)
{
    LOG_I("(d%d)LE-ASE(%d), PARENT state on event:%s",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            STATE_START(me, &me->idle);
            return 0;
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
    }

    bt_svc_lea_uc_client_ase_stm_list_refresh(me);

    return msg;
}

lea_ase_stm_t *bt_svc_lea_uc_client_ase_stm_new(uint8_t con_lid, uint8_t ase_lid, uint8_t direction)
{
    lea_ase_stm_t *iter = NULL;
    LEA_ASE_STM_STATE_E find_ase_state;

    for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
    {
        iter = &lea_ase_stm_env.stm[i];
        find_ase_state = bt_svc_lea_uc_client_ase_stm_get_cur_state(iter);
        if((iter->con_lid == con_lid) && (iter->direction == direction))
        {
            LOG_W("(%d)LE-ASE(%d),%s has direction:%x", con_lid, ase_lid, __func__, iter->direction);
            return NULL;
        }
        if ((find_ase_state == LEA_ASE_STATE_IDLE) &&
            (iter->ase_lid == LEA_ASE_STM_INVALID_LID))
        {
            iter->con_lid   = con_lid;
            iter->cis_id    = LEA_ASE_STM_INVALID_LID;
            iter->ase_lid   = ase_lid;
            iter->direction = direction;
            return iter;
        }
    }
    LOG_W("(%d)LE-ASE(%d),%s STM fail", con_lid, ase_lid, __func__);
    return NULL;
}

void bt_svc_lea_uc_client_ase_stm_free(lea_ase_stm_t * ase_stm)
{
    if (!ase_stm)
    {
        return;
    }

    LOG_I("(%d)LE-ASE(%d),%s", ase_stm->con_lid, ase_stm->ase_lid, __func__);
    ase_stm->busy      = false;
    ase_stm->con_lid   = LEA_ASE_STM_INVALID_LID;
    ase_stm->ase_lid   = LEA_ASE_STM_INVALID_LID;
    ase_stm->grp_lid   = LEA_ASE_STM_INVALID_LID;
    ase_stm->cis_id    = LEA_ASE_STM_INVALID_LID;
    ase_stm->direction = APP_GAF_DIRECTION_MAX;
    bt_svc_lea_uc_client_ase_stm_list_clear(ase_stm);
}

Msg const *bt_svc_lea_uc_client_ase_stm_idle_state(lea_ase_stm_t *me, Msg *msg)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};
    LOG_I("(d%d)LE-ASE(%d), IDLE state on event:%s",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
        {
            if ((me->parent.source = &me->streaming) ||
                (me->parent.source && (!lea_ase_stm_env.auto_prepare)))
            {
                report_event.event_type = BTS_LEA_UC_CLI_EVENT_STREAM_STOP;
                report_event.param.stream_stop.con_idx = me->con_lid;
                report_event.param.stream_stop.direction = me->direction;
                report_event.param.stream_stop.status  = BT_SVC_ERROR_NO;
                bt_svc_lea_uc_cli_event_report(&report_event);
            }
        }
        return 0;
        case ENTRY_EVT:
        {
        } return 0;
        case LEA_EVT_ASE_INVALD:
        {
            bt_svc_lea_uc_client_ase_stm_free(me);
        } return 0;
        case LEA_REQ_ASE_START:
        case LEA_REQ_ASE_CODEC_CONFIGURE:
        {
            bt_svc_lea_uc_client_ase_stm_configure_codec(me);
            STATE_TRAN(me, &me->codec_configure);
        }
        return 0;
        case LEA_EVT_ASE_CODEC_CONFIGURED:
        {
            STATE_TRAN(me, &me->codec_configure);
        }
        return 0;
        case EXIT_EVT:
            return 0;
    }

    bt_svc_lea_uc_client_ase_stm_list_refresh(me);

    return msg;
}

Msg const *bt_svc_lea_uc_client_ase_stm_codec_configure_state(lea_ase_stm_t *me, Msg *msg)
{
    uint8_t audio_allocation_cnt;
    const bes_ble_bap_ascc_ase_t *p_ase_info = NULL;
    LOG_I("(d%d)LE-ASE(%d), CODEC CONFIGURE state on event:%s",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case LEA_REQ_ASE_CODEC_CONFIGURE:
            bt_svc_lea_uc_client_ase_stm_configure_codec(me);
            return 0;
        case LEA_REQ_ASE_START:
        case LEA_EVT_ASE_CODEC_CONFIGURED:
        {
            if (msg->param0)
            {
                STATE_TRAN(me, &me->idle);
                return 0;
            }

            if (lea_ase_stm_env.cig_state[me->grp_lid] == LEA_ASE_STM_CIG_STATE_IDLE)
            {
                lea_ase_stm_env.cig_state[me->grp_lid] = (uint32_t)me;
                // Create unicast group for stream allocation
                bes_ble_bap_ascc_link_create_group_req(me->grp_lid);
            }
            else if (lea_ase_stm_env.cig_state[me->grp_lid] == LEA_ASE_STM_CIG_STATE_CREATED)
            {
                if (me->reconfiguring)
                {
                    // This ASE came from qos/higher state; lower layer will remove CIG when all
                    // ASEs enter codec cfg, so wait for GRP_REMOVED before re-creating
                    me->reconfiguring = 0;
                    LOG_I("%d Start re cfg CIG %d", me->ase_lid, me->grp_lid);
                    lea_ase_stm_env.cig_state[me->grp_lid] = LEA_ASE_STM_CIG_STATE_RECFGING;
                }
                else
                {
                    // CIG already created by another ASE, go directly to qos cfg
                    app_bap_uc_cli_configure_qos(me->ase_lid, me->grp_lid, me->cis_id, 0);
                    STATE_TRAN(me, &me->qos_configure);
                }
            }
            else if (lea_ase_stm_env.cig_state[me->grp_lid] == LEA_ASE_STM_CIG_STATE_RECFGING)
            {
                // Another ASE already set the re cfg state, stay in codec cfg and wait
                me->reconfiguring = 0;
                LOG_I("%d Waiting for CIG %d re cfg", me->ase_lid, me->grp_lid);
            }
            else
            {
                // Another ASE is creating the group, go directly to qos cfg
                app_bap_uc_cli_configure_qos(me->ase_lid, me->grp_lid, me->cis_id, 0);
                STATE_TRAN(me, &me->qos_configure);
            }
        }
        return 0;
        case LEA_EVT_ASE_UC_GRP_CREATED:
        {
            if (msg->param1 == BT_STS_SUCCESS || msg->param1 == BT_STS_ALREADY_EXIST)
            {
                lea_ase_stm_env.cig_state[me->grp_lid] = LEA_ASE_STM_CIG_STATE_CREATED;
                p_ase_info = bes_ble_bap_ascc_get_ase_info(me->ase_lid);
                audio_allocation_cnt = app_bap_get_audio_location_l_r_cnt(p_ase_info->p_cfg->param.location_bf);
                app_bap_uc_cli_configure_qos(me->ase_lid, me->grp_lid, me->cis_id,
                                             p_ase_info->p_cfg->param.frame_octet*audio_allocation_cnt);
                STATE_TRAN(me, &me->qos_configure);
            }
            else
            {
                // TODO: ERROR HANDLING
                LOG_E("LE-ASE(%d), Create CIG fail:%d", me->ase_lid,
                      msg->param1);
            }
        }
        return 0;
        case LEA_REQ_ASE_RELEASE:
            STATE_TRAN(me, &me->releasing);
            return 0;
        case LEA_EVT_ASE_IDLE:
            STATE_TRAN(me, &me->idle);
            return 0;
        case LEA_EVT_ASE_RECFG_UC_GRP:
        {
            // Create unicast group for stream allocation
            bes_ble_bap_ascc_link_create_group_req(me->grp_lid);
        }
        return 0;
        case LEA_EVT_ASE_INVALD:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_free(me);
        return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const *bt_svc_lea_uc_client_ase_stm_qos_configure_state(lea_ase_stm_t *me, Msg *msg)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};

    LOG_I("(d%d)LE-ASE(%d), QOS CONFIGURE state on event:%s, state=%d",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt), msg->param0);
    switch (msg->evt)
    {
        case START_EVT:
        {
            if (lea_ase_stm_env.auto_prepare &&
                (me->parent.source != &me->codec_configure))
            {
                report_event.event_type = BTS_LEA_UC_CLI_EVENT_STREAM_STOP;
                report_event.param.stream_stop.con_idx   = me->con_lid;
                report_event.param.stream_stop.direction = me->direction;
                report_event.param.stream_stop.status    = BT_SVC_ERROR_NO;
                bt_svc_lea_uc_cli_event_report(&report_event);
            }
        }
        return 0;
        case ENTRY_EVT:
        {
        }
        return 0;
        case LEA_EVT_ASE_UC_GRP_CREATED:
        {
        }
        return 0;
        case LEA_REQ_ASE_CODEC_CONFIGURE:
        {
            // re codec cfg, may be codec info is changed
            me->reconfiguring = 1;
            bt_svc_lea_uc_client_ase_stm_configure_codec(me);
            STATE_TRAN(me, &me->codec_configure);
        }
        return 0;
        case LEA_EVT_ASE_QOS_CONFIGURED:
        {
            if (msg->param0)
            {
                LOG_W("LE-ASE(%d), QOS fail:%d", me->ase_lid, msg->param0);
                STATE_TRAN(me, &me->codec_configure);
            }
            else
            {
                bt_svc_lea_uc_client_ase_stm_list_refresh(me);
            }
        }
        return 0;
        case LEA_REQ_ASE_ENABLE:
        {
            STATE_TRAN(me, &me->enabling);
        }
        return 0;
        case LEA_REQ_ASE_RELEASE:
            if (bt_svc_lea_uc_client_ase_release_check(me->con_lid, me->ase_lid))
            {
                STATE_TRAN(me, &me->releasing);
            }
            else
            {
                bt_svc_lea_uc_client_ase_stm_list_refresh(me);
            }
        return 0;
        case LEA_EVT_ASE_IDLE:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        return 0;
        case LEA_EVT_ASE_INVALD:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_free(me);
        return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const *bt_svc_lea_uc_client_ase_stm_enabling_state(lea_ase_stm_t *me, Msg *msg)
{
    LOG_I("(d%d)LE-ASE(%d), ENABLING state on event:%s",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        // fall through
        case LEA_REQ_ASE_ENABLE:
        {
            bt_svc_lea_uc_client_ase_stm_enable_stream(me);
            me->retry_cnt = 0;
            osTimerStart(me->timer_id, LEA_ASE_STM_TIMEOUT);
        }
        return 0;
        case LEA_EVT_ASE_ENABLED:
        {
            if (!msg->param0)
            {
                osTimerStop(me->timer_id);
                STATE_TRAN(me, &me->streaming);
            }
            else
            {
                /// retry when the timer timeout
            }
        }
        return 0;
        case LEA_REQ_ASE_DISABLE:
        {
            osTimerStop(me->timer_id);
            aob_media_mobile_action_control(0, AOB_MGR_MC_OP_PAUSE);
            app_bap_uc_cli_stream_disable(me->ase_lid);
            STATE_TRAN(me, &me->disabling);
        }
        return 0;
        case LEA_REQ_ASE_RELEASE:
        {
            osTimerStop(me->timer_id);
            // TODO: Opcode does not match stack
            aob_media_mobile_action_control(0, AOB_MGR_MC_OP_FAST_FW);
            STATE_TRAN(me, &me->releasing);
        }
        return 0;
        // Remote send releasing ntf, we go into releasing state
        case LEA_EVT_ASE_RELEASED:
        {
            osTimerStop(me->timer_id);
            STATE_TRAN(me, &me->releasing);
        }
        return 0;
        case LEA_EVT_ASE_TIMEOUT:
        {
            if (me->retry_cnt <= LEA_ASE_STM_RETRY_MAX_CNT)
            {
                app_bap_uc_cli_stream_disable(me->ase_lid);
            }
            else
            {
                STATE_TRAN(me, &me->qos_configure);
                bt_svc_lea_uc_client_ase_stm_list_refresh(me);
            }
        }
        return 0;
        case LEA_EVT_ASE_DISABLED:
        {
            if (me->retry_cnt <= LEA_ASE_STM_RETRY_MAX_CNT)
            {
                bt_svc_lea_uc_client_ase_stm_send_msg(me->ase_lid, LEA_REQ_ASE_ENABLE, 0, 0);
            }
            else
            {
                STATE_TRAN(me, &me->qos_configure);
                bt_svc_lea_uc_client_ase_stm_list_refresh(me);
            }
        }
        return 0;
        case LEA_EVT_ASE_IDLE:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        return 0;
        case LEA_EVT_ASE_INVALD:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_free(me);
        return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const *bt_svc_lea_uc_client_ase_stm_streaming_state(lea_ase_stm_t *me, Msg *msg)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};

    LOG_I("(d%d)LE-ASE(%d), STREAMING state on event:%s",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
        {
            report_event.event_type = BTS_LEA_UC_CLI_EVENT_STREAM_START;
            report_event.param.stream_start.con_idx = me->con_lid;
            report_event.param.stream_start.direction = me->direction;
            report_event.param.stream_start.status  = BT_SVC_ERROR_NO;
            bt_svc_lea_uc_cli_event_report(&report_event);

            aob_media_mobile_action_control(0, AOB_MGR_MC_OP_PLAY);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        }
        return 0;
        case ENTRY_EVT:
            return 0;
        case LEA_REQ_ASE_DISABLE:
        {
            aob_media_mobile_action_control(0, AOB_MGR_MC_OP_PAUSE);
            app_bap_uc_cli_stream_disable(me->ase_lid);
            STATE_TRAN(me, &me->disabling);
        }
        return 0;
        case LEA_REQ_ASE_RELEASE:
        {
            // TODO: Opcode does not match stack
            aob_media_mobile_action_control(0, AOB_MGR_MC_OP_FAST_FW);
            // state to releasing
            STATE_TRAN(me, &me->releasing);
        }
        return 0;
        // Remote send releasing ntf, we go into releasing state
        case LEA_EVT_ASE_RELEASED:
        {
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        }
        return 0;
        case LEA_EVT_ASE_DISABLED:
        {
            STATE_TRAN(me, &me->qos_configure);
        }
        return 0;
        case LEA_EVT_ASE_IDLE:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        return 0;
        case LEA_EVT_ASE_INVALD:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_free(me);
        return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const *bt_svc_lea_uc_client_ase_stm_disabling_state(lea_ase_stm_t *me, Msg *msg)
{
    LOG_I("(d%d)LE-ASE(%d), DISABLING state on event:%s",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case LEA_EVT_ASE_DISABLED:
        {
            if (!msg->param0)
            {
                STATE_TRAN(me, &me->qos_configure);
                bt_svc_lea_uc_client_ase_stm_list_refresh(me);
            }
        }
        return 0;
        // Remote send releasing ntf, we go into releasing state
        case LEA_EVT_ASE_RELEASED:
        {
            STATE_TRAN(me, &me->releasing);
        }
        return 0;
        case LEA_EVT_ASE_IDLE:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        return 0;
        case LEA_EVT_ASE_INVALD:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_free(me);
        return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const *bt_svc_lea_uc_client_ase_stm_releasing_state(lea_ase_stm_t *me, Msg *msg)
{
    LOG_I("(d%d)LE-ASE(%d), RELEASING state on event:%s",
          me->con_lid, me->ase_lid, lea_ase_stm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            app_bap_uc_cli_stream_release(me->ase_lid);
        }
        return 0;
        // This event is triggered by local cmd
        case LEA_EVT_ASE_RELEASED:
        {
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        }
        return 0;
        case LEA_EVT_ASE_IDLE:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_list_refresh(me);
        return 0;
        case LEA_EVT_ASE_INVALD:
            STATE_TRAN(me, &me->idle);
            bt_svc_lea_uc_client_ase_stm_free(me);
        return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

/**************************** external API *****************************/
lea_ase_stm_t *bt_svc_lea_uc_client_ase_stm_find_by_ase_lid(uint8_t ase_lid)
{
    lea_ase_stm_t *iter = NULL;

    for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
    {
        iter = &lea_ase_stm_env.stm[i];
        if (iter->ase_lid == ase_lid)
        {
            return iter;
        }
    }
    LOG_W("LE-ASE(%d),%s STM not found", ase_lid, __func__);
    return NULL;
}

void bt_svc_lea_uc_client_ase_stm_send_msg(uint8_t ase_lid, LEA_ASE_STM_EVENT_E evt, uint32_t para0, uint32_t para1)
{
    lea_ase_stm_t *stm = NULL;

    LOG_I("%s ase_lid = %d, evt = %d, para0 = 0x%x, param1 = 0x%x", __func__, ase_lid, evt, para0, para1);
    if (evt >= LEA_ASE_EVENT_MAX)
    {
        LOG_W("%s: please check parameter, event = %d, ase_lid = %d", __func__, evt, ase_lid);
        return;
    }

    stm = bt_svc_lea_uc_client_ase_stm_find_by_ase_lid(ase_lid);
    if(!stm)
    {
        if (evt != LEA_EVT_ASE_IDLE)
        {
            LOG_W("%s,%d: ", __func__, __LINE__);
            return;
        }

        stm = bt_svc_lea_uc_client_ase_stm_new(para0, ase_lid, para1);
        if (!stm)
        {
            LOG_E("%s Err ase stm alloc occured!!!", __func__);
            return;
        }

        if (!lea_ase_stm_env.auto_prepare)
        {
            LOG_W("%s,%d: ", __func__, __LINE__);
            return;
        }

        bt_svc_lea_uc_cli_conn_report(para0, para1);

        for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
        {
            if ((lea_ase_stm_env.stm[i].con_lid == para0) &&
                (lea_ase_stm_env.stm[i].ase_lid != ase_lid) &&
                (lea_ase_stm_env.stm[i].direction == para1))
            {
                return;
            }
        }

        //bt_svc_lea_uc_client_ase_stm_handle_event(stm, LEA_REQ_ASE_CODEC_CONFIGURE, 0, 0);
        return;
    }

    if (LEA_REQ_ASE_CODEC_CONFIGURE == evt)
    {
        bt_svc_lea_uc_client_ase_stm_save_ase_cfg_info(stm, (void *)para0);
    }

    bt_svc_lea_uc_client_ase_stm_handle_event(stm, evt, para0, para1);
}

void bt_svc_lea_uc_client_ase_stm_startup(lea_ase_stm_t *stm)
{
    LOG_D("(d%d)LE-ASE(%d): %s", stm->con_lid, stm->ase_lid, __func__);

    HsmCtor((Hsm *)stm, "parent", (EvtHndlr)bt_svc_lea_uc_client_ase_stm_parent_state);
    AddState(&stm->idle, "idle",  &((Hsm *)stm)->top, (EvtHndlr)bt_svc_lea_uc_client_ase_stm_idle_state);
    AddState(&stm->codec_configure, "codec_configure", &((Hsm *)stm)->top,
             (EvtHndlr)bt_svc_lea_uc_client_ase_stm_codec_configure_state);
    AddState(&stm->qos_configure, "qos_configure", &((Hsm *)stm)->top,
             (EvtHndlr)bt_svc_lea_uc_client_ase_stm_qos_configure_state);
    AddState(&stm->enabling, "enabling", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_lea_uc_client_ase_stm_enabling_state);
    AddState(&stm->streaming, "streaming", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_lea_uc_client_ase_stm_streaming_state);
    AddState(&stm->disabling, "disabling", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_lea_uc_client_ase_stm_disabling_state);
    AddState(&stm->releasing, "releasing", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_lea_uc_client_ase_stm_releasing_state);

    HsmOnStart((Hsm *)stm);
}

void bt_svc_lea_uc_client_ase_stm_init(bool auto_prepare)
{
    lea_ase_stm_t *iter = NULL;
    osTimerAttr_t timer_attr = {0};

    LOG_I("LE-ASE: %s, %d", __func__, auto_prepare);

    for (int i=0; i <LEA_ASE_STM_NUM; i++)
    {
        iter = &lea_ase_stm_env.stm[i];
        iter->busy = false;
        iter->con_lid = LEA_ASE_STM_INVALID_LID;
        iter->ase_lid = LEA_ASE_STM_INVALID_LID;
        iter->grp_lid = LEA_ASE_STM_INVALID_LID;
        iter->cis_id  = LEA_ASE_STM_INVALID_LID;
        iter->direction = APP_GAF_DIRECTION_MAX;

        timer_attr.name = LEA_ASE_STM_TIMER_NAME;
        iter->timer_id = osTimerNew(bt_svc_lea_uc_client_ase_stm_supervisor_timer_handler,
            osTimerOnce, iter, &timer_attr);
        iter->stm_msg_list = list_new(bt_svc_lea_uc_client_ase_stm_list_free, NULL, NULL);

        bt_svc_lea_uc_client_ase_stm_startup(iter);
        LOG_I("LE-ASE(%d): %s", i, __func__);
    }
    lea_ase_stm_env.auto_prepare = auto_prepare;
}

void bt_svc_lea_uc_client_ase_stm_deinit(void)
{
    lea_ase_stm_t *iter;

    for (int i=0; i <LEA_ASE_STM_NUM; i++)
    {
        iter = &lea_ase_stm_env.stm[i];
        if (iter->timer_id)
        {
            osTimerDelete(iter->timer_id);
            iter->timer_id = NULL;
        }

        if (iter->stm_msg_list)
        {
            bt_svc_lea_uc_client_ase_stm_list_clear(iter);
            list_free(iter->stm_msg_list);
            iter->stm_msg_list = NULL;
        }
    }

    memset(&lea_ase_stm_env, 0, sizeof(lea_ase_stm_env));
}

lea_ase_stm_t *bt_svc_lea_uc_client_ase_stm_find_by_con_lid(uint8_t con_lid)
{
    lea_ase_stm_t *iter = NULL;

    for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
    {
        iter = &lea_ase_stm_env.stm[i];
        if (iter->con_lid == con_lid)
        {
            return iter;
        }
    }
    LOG_W("LE-ASE(%d),%s STM not found", con_lid, __func__);
    return NULL;
}

lea_ase_stm_t *bt_svc_lea_uc_client_ase_find_sm_by_grp_lid(uint8_t grp_lid)
{
    lea_ase_stm_t *iter = NULL;

    for (uint32_t index = 0; index < LEA_ASE_STM_NUM; index++)
    {
        iter = &lea_ase_stm_env.stm[index];
        if (iter->grp_lid == grp_lid)
        {
            return iter;
        }
    }

    LOG_E("LE-ASE: %s SM not found %d", __func__, grp_lid);

    return NULL;
}

static void bt_svc_lea_uc_client_send_cig_grp_state_impl(uint8_t *param, int len)
{
    uint32_t param_list = *(uint32_t *)param;
    uint8_t grp_lid = (uint8_t)((param_list & 0xFF000000) >> 24);
    bool created = (bool)((param_list & 0xFF0000) >> 16);
    uint16_t status = (uint16_t)(param_list & 0xFFFF);

    lea_ase_stm_t *p_ase_sm = NULL;

    if (grp_lid >= BTS_LEA_UC_CLI_CIG_MAX)
    {
        LOG_E("%s grp_lid=%d", __func__, grp_lid);
        return;
    }

    uint32_t cig_state = lea_ase_stm_env.cig_state[grp_lid];

    if (created == false)
    {
        if (cig_state == LEA_ASE_STM_CIG_STATE_RECFGING)
        {
            // CIG was removed after re-codec-cfg; re-trigger all codec cfg ASEs so the first
            // one re cfg the group and waiting cig created event
            for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
            {
                lea_ase_stm_t *iter = &lea_ase_stm_env.stm[i];

                if ((iter->grp_lid == grp_lid) &&
                        (bt_svc_lea_uc_client_ase_stm_get_cur_state(iter) == LEA_ASE_STATE_CODEC_CONFIGUED))
                {
                    LOG_I("Trigger codec cfged state ase stm %d to re cfgc CIG %d", iter->ase_lid, grp_lid);
                    bt_svc_lea_uc_client_ase_stm_handle_event(iter, LEA_EVT_ASE_RECFG_UC_GRP, 0, BT_STS_SUCCESS);
                    break;
                }
            }
        }
        else
        {
            lea_ase_stm_env.cig_state[grp_lid] = LEA_ASE_STM_CIG_STATE_IDLE;
        }
    }
    else if (cig_state == LEA_ASE_STM_CIG_STATE_RECFGING)
    {
        if (status != BT_STS_SUCCESS && status != BT_STS_ALREADY_EXIST)
        {
            LOG_E("CIG %d re cfg failed: status = %d", grp_lid, status);
            return;
        }

        lea_ase_stm_env.cig_state[grp_lid] = LEA_ASE_STM_CIG_STATE_CREATED;

        // CIG was removed after re-codec-cfg; re-trigger all codec cfg ASEs to run
        for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
        {
            lea_ase_stm_t *iter = &lea_ase_stm_env.stm[i];

            if ((iter->grp_lid == grp_lid) &&
                    (bt_svc_lea_uc_client_ase_stm_get_cur_state(iter) == LEA_ASE_STATE_CODEC_CONFIGUED))
            {
                LOG_I("Trigger codec cfged state ase stm %d to run %d", iter->ase_lid, grp_lid);
                iter->reconfiguring = 0;
                bt_svc_lea_uc_client_ase_stm_handle_event(iter, LEA_EVT_ASE_CODEC_CONFIGURED, 0, BT_STS_SUCCESS);
            }
        }
    }
    // Not idle or created state, means in first creating state
    else if ((cig_state != LEA_ASE_STM_CIG_STATE_IDLE) &&
                (cig_state != LEA_ASE_STM_CIG_STATE_CREATED))
    {
        p_ase_sm = (lea_ase_stm_t *)cig_state;

        bt_svc_lea_uc_client_ase_stm_handle_event(p_ase_sm, LEA_EVT_ASE_UC_GRP_CREATED,
                                                    0, status);
    }
    else
    {
#if (DSA_LE_SUPPORT)
        lea_ase_stm_env.cig_state[grp_lid] = LEA_ASE_STM_CIG_STATE_CREATED;
#else
        LOG_E("%s Err ase stm operating grp %d!!!", __func__, grp_lid);
#endif /* DSA_LE_SUPPORT */
    }
}

void bt_svc_lea_uc_client_send_cig_grp_state(uint8_t grp_lid, bool created, uint16_t status)
{
    uint32_t param_list = (grp_lid << 24) | (created << 16) | status;

    bt_svc_base_thread_run_func(bt_svc_lea_uc_client_send_cig_grp_state_impl,
                                (uint8_t *)&param_list, sizeof(param_list));
}

bool bt_svc_lea_uc_cli_stream_all_cmp(bool streaming)
{
    LEA_ASE_STM_STATE_E state = LEA_ASE_STATE_UNKNOW;

    for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
    {
        state = bt_svc_lea_uc_client_ase_stm_get_cur_state(&lea_ase_stm_env.stm[i]);

        if (lea_ase_stm_env.auto_prepare)
        {
            if ((state != LEA_ASE_STATE_STREAMING) &&
                (state != LEA_ASE_STATE_IDLE) &&
                (state != LEA_ASE_STATE_QOS_CONFIGUED) &&
                (state != LEA_ASE_STATE_UNKNOW))
            {
                return false;
            }
        }
        else
        {
            if (streaming)
            {
                if ((state != LEA_ASE_STATE_STREAMING) &&
                    (state != LEA_ASE_STATE_IDLE) &&
                    (state != LEA_ASE_STATE_UNKNOW))
                {
                    return false;
                }
            }
            else
            {
                if ((state != LEA_ASE_STATE_IDLE) &&
                    (state != LEA_ASE_STATE_UNKNOW))
                {
                    return false;
                }
            }
        }
    }

    return true;
}

void bt_svc_lea_uc_client_set_ase_info(uint8_t con_lid, LEA_ASE_STM_CFG_INFO_T* rx_info, LEA_ASE_STM_CFG_INFO_T* tx_info)
{
    lea_ase_stm_t* iter= NULL;

    for (uint32_t i = 0; i < LEA_ASE_STM_NUM; i++)
    {
        iter = &lea_ase_stm_env.stm[i];
        if (iter->con_lid != con_lid)
        {
            continue;
        }

        if (rx_info && (iter->direction == APP_GAF_DIRECTION_SRC))
        {
            iter->ase_cfg = *rx_info;
            iter->grp_lid = rx_info->cig_lid;
            iter->cis_id  = rx_info->cis_lid;
            bt_svc_lea_uc_client_ase_stm_send_msg(iter->ase_lid, LEA_REQ_ASE_CODEC_CONFIGURE, (uint32_t)&iter->ase_cfg, iter->direction);
        }

        if (tx_info && (iter->direction == APP_GAF_DIRECTION_SINK))
        {
            iter->ase_cfg = *tx_info;
            iter->grp_lid = tx_info->cig_lid;
            iter->cis_id  = tx_info->cis_lid;
            bt_svc_lea_uc_client_ase_stm_send_msg(iter->ase_lid, LEA_REQ_ASE_CODEC_CONFIGURE, (uint32_t)&iter->ase_cfg, iter->direction);
        }
    }
}

uint8_t bt_svc_lea_uc_client_ase_stream_start(uint8_t con_lid,
                                              uint8_t direction, LEA_ASE_STM_CFG_INFO_T *pInfo_local)
{
    uint32_t find_count;
    LEA_ASE_STM_STATE_E state = LEA_ASE_STATE_UNKNOW;
    lea_ase_stm_t *p_ase_sm = NULL;

    // Get ase stm by ase_lid
    for (find_count = 0; find_count < LEA_ASE_STM_NUM; find_count++)
    {
        p_ase_sm = &lea_ase_stm_env.stm[find_count];
        if ((p_ase_sm->con_lid == con_lid) &&
            (p_ase_sm->direction == direction))
        {
            break;
        }
    }
    // means ase is in idle state
    if (find_count == LEA_ASE_STM_NUM)
    {
        LOG_E("%s Err ase stm alloc occured!!!", __func__);
        return 0;
    }

    if (!pInfo_local)
    {
        pInfo_local = &p_ase_sm->ase_cfg;
    }

    // Get current ase stm state
    state = bt_svc_lea_uc_client_ase_stm_get_cur_state(p_ase_sm);
    // If ase stm is in idle or codec cfg or qos configured state and codec params is changed
    if ((state == LEA_ASE_STATE_IDLE) ||
         ((state <= LEA_ASE_STATE_QOS_CONFIGUED)
          && memcmp(&p_ase_sm->ase_cfg, pInfo_local, sizeof(LEA_ASE_STM_CFG_INFO_T))))
    {
        /// TODO: assume that every connection only have max 1 cis when two dev connected
        //bt_svc_lea_uc_client_ase_stm_send_msg(p_ase_sm->ase_lid, LEA_REQ_ASE_CODEC_CONFIGURE, (uint32_t)pInfo_local, 0);
        bt_svc_lea_uc_client_ase_stm_send_msg(p_ase_sm->ase_lid, LEA_REQ_ASE_ENABLE, (uint32_t)p_ase_sm->con_lid, 0);
    }
    else if ((state == LEA_ASE_STATE_QOS_CONFIGUED))
    {
        bt_svc_lea_uc_client_ase_stm_send_msg(p_ase_sm->ase_lid, LEA_REQ_ASE_ENABLE, (uint32_t)p_ase_sm->con_lid, 0);
    }
    else if ((state == LEA_ASE_STATE_CODEC_CONFIGUED))
    {
        bt_svc_lea_uc_client_ase_stm_send_msg(p_ase_sm->ase_lid, LEA_REQ_ASE_START, (uint32_t)p_ase_sm->con_lid, 0);
        bt_svc_lea_uc_client_ase_stm_send_msg(p_ase_sm->ase_lid, LEA_REQ_ASE_ENABLE, (uint32_t)p_ase_sm->con_lid, 0);
    }
    else /// means ase is in other state
    {
        LOG_E("%s ase is not in idle/codec/qos configured state: %d, won't continue!!!", __func__, state);
        return 0;
    }

    return 1;
}

#endif // AOB_MOBILE_ENABLED
