/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 * @brief ULL Transport device eshell test commands.
 *
 ****************************************************************************/
#ifdef UTILS_ESHELL_EN
#ifdef ULL_TRANSPORT_DEVICE
#include "eshell.h"

#ifdef ULL_BIS_SUPPORT
#include "app_ull_bis.h"
#endif

#ifdef ULL_ACL_SUPPORT
#include "app_ull_acl.h"
#endif

#ifdef ULL_CIS_SUPPORT
#include "app_ull_cis.h"
#endif

#ifdef ULL_BIS_SUPPORT
static void ull_bis_source_open_cmd_handler(int argc, char *argv[])
{
    ull_trans_bis_cfg_t cfg = {0};

    if (argc >= 7) {
        uint32_t frame_us, mic_chn_num, irc, hb_en, rate, hdt_e;
        sscanf(argv[1], "%u", &frame_us);
        sscanf(argv[2], "%u", &mic_chn_num);
        sscanf(argv[3], "%u", &irc);
        sscanf(argv[4], "%u", &hb_en);
        sscanf(argv[5], "%u", &rate);
        sscanf(argv[6], "%u", &hdt_e);
        cfg.frame_us = frame_us;
        cfg.mic_chn_num = mic_chn_num;
        cfg.irc = irc;
        cfg.hb_en = hb_en;
        cfg.rate = rate;
        cfg.hdt_e = hdt_e;

        TRACE(6, "[ull_bis_source] cfg = {%d, %d, %d, %d, %d, %d}",
              cfg.frame_us, cfg.mic_chn_num, cfg.irc, cfg.hb_en, cfg.rate, cfg.hdt_e);
    } else if (argc > 1) {
        TRACE(1, "[ull_bis_source] partial params not supported (%d/6), "
                    "need all 6 or none (order: frame_us mic_chn_num irc hb_en rate hdte)",
                    argc - 1);
        return;
    } else {
        TRACE(0, "[ull_bis_source] no params, cfg all zeros (0 means defaults in ull_bis_open)");
    }

    ull_bis_open(ULL_BIS_SOURCE, &cfg);
}

static void ull_bis_sink_open_cmd_handler(int argc, char *argv[])
{
    ull_trans_bis_cfg_t cfg = {0};

    if (argc >= 7) {
        uint32_t frame_us, mic_chn_num, irc, hb_en, rate, hdt_e;
        sscanf(argv[1], "%u", &frame_us);
        sscanf(argv[2], "%u", &mic_chn_num);
        sscanf(argv[3], "%u", &irc);
        sscanf(argv[4], "%u", &hb_en);
        sscanf(argv[5], "%u", &rate);
        sscanf(argv[6], "%u", &hdt_e);
        cfg.frame_us = frame_us;
        cfg.mic_chn_num = mic_chn_num;
        cfg.irc = irc;
        cfg.hb_en = hb_en;
        cfg.rate = rate;
        cfg.hdt_e = hdt_e;

        TRACE(6, "[ull_bis_sink] cfg = {%d, %d, %d, %d, %d, %d}",
              cfg.frame_us, cfg.mic_chn_num, cfg.irc, cfg.hb_en, cfg.rate, cfg.hdt_e);
    } else if (argc > 1) {
        TRACE(1, "[ull_bis_sink] partial params not supported (%d/6), "
                    "need all 6 or none (order: frame_us mic_chn_num irc hb_en rate hdte)",
                    argc - 1);
        return;
    } else {
        TRACE(0, "[ull_bis_sink] no params, cfg all zeros (0 means defaults in ull_bis_open)");
    }

    ull_bis_open(ULL_BIS_SINK, &cfg);
}

static void ull_bis_metrics_cmd_handler(int argc, char* argv[])
{
    // Control the ULL BIS ISO quality report (metrics): over a window of
    // evt_cnt BIG events the controller reports the CRC-error count and the
    // actual lost-packet count. Sink side only; disabled by default.
    // Usage: ull_bis_metrics <enable> [evt_cnt]
    //   enable  : 1 = on, 0 = off
    //   evt_cnt : optional stats-window span in BIG events (e.g. 1000),
    //             omit or 0 to keep the current/default span.
    uint32_t enable = 0;
    uint32_t evt_cnt = 0;

    if (argc >= 2)
    {
        sscanf(argv[1], "%u", &enable);
        if (argc >= 3)
        {
            sscanf(argv[2], "%u", &evt_cnt);
        }
    }
    else
    {
        TRACE(0, "[ull_bis_metrics] usage: ull_bis_metrics <enable> [evt_cnt]");
        return;
    }

    ull_bis_set_iso_quality_report(enable != 0, (uint16_t)evt_cnt);
}

static void ull_bis_terminate_cmd_handler(int argc, char *argv[])
{
    ull_bis_terminate_big(HCI_ERR_CONN_TERM_USER_REQ);
}
#endif

#ifdef ULL_ACL_SUPPORT
static void ull_acl_central_open_cmd_handler(int argc, char *argv[])
{
    ull_acl_open(ULL_ACL_CENTRAL, NULL);
}

static void ull_acl_peripheral_open_cmd_handler(int argc, char *argv[])
{
    ull_acl_open(ULL_ACL_PERIPHERAL, NULL);
}

static void ull_acl_close_cmd_handler(int argc, char *argv[])
{
    ull_acl_close();
}
#endif

#ifdef ULL_CIS_SUPPORT
static void ull_cis_central_open_cmd_handler(int argc, char *argv[])
{
    ull_cis_open(ULL_CIS_CENTRAL, NULL);
}

static void ull_cis_peripheral_open_cmd_handler(int argc, char *argv[])
{
    ull_cis_open(ULL_CIS_PERIPHERAL, NULL);
}

static void ull_cis_close_cmd_handler(int argc, char *argv[])
{
    ull_cis_close();
}
#endif

#ifdef ULL_BIS_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_bis_source_open", "ULL BIS Source Open", ull_bis_source_open_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_bis_sink_open", "ULL BIS Sink Open", ull_bis_sink_open_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_bis_metrics", "ULL BIS Metrics", ull_bis_metrics_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_bis_terminate", "ULL BIS Terminate", ull_bis_terminate_cmd_handler);
#endif
#ifdef ULL_ACL_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_acl_central_open", "ULL ACL Central Open", ull_acl_central_open_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_acl_peripheral_open", "ULL ACL Peripheral Open", ull_acl_peripheral_open_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_acl_close", "ULL ACL Close", ull_acl_close_cmd_handler);
#endif
#ifdef ULL_CIS_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_cis_central_open", "ULL CIS Central Open", ull_cis_central_open_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_cis_peripheral_open", "ULL CIS Peripheral Open", ull_cis_peripheral_open_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_cis_close", "ULL CIS Close", ull_cis_close_cmd_handler);
#endif
#endif // ULL_TRANSPORT_DEVICE
#endif // UTILS_ESHELL_EN
