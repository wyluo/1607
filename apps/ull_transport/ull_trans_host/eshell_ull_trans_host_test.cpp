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
 * @brief ULL Transport host eshell test commands.
 *
 ****************************************************************************/
#ifdef UTILS_ESHELL_EN
#ifdef ULL_TRANSPORT_HOST
#include "eshell.h"
#include "app_ull_trans_host.h"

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

        TRACE(6, "[ull_bis_source] cfg = {%u, %u, %u, %u, %u, %u}",
              cfg.frame_us, cfg.mic_chn_num, cfg.irc, cfg.hb_en, cfg.rate, cfg.hdt_e);
    } else {
        TRACE(1, "[ull_bis_source] not enough params (%d/6), all fields use defaults "
                    "(order: frame_us mic_chn_num irc hb_en rate hdte)", argc - 1);
    }

    ull_trans_host_open(ULL_TRANS_TYPE_BIS, 0 /*SOURCE*/, (const void *)&cfg);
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

        TRACE(6, "[ull_bis_sink] cfg = {%u, %u, %u, %u, %u, %u}",
              cfg.frame_us, cfg.mic_chn_num, cfg.irc, cfg.hb_en, cfg.rate, cfg.hdt_e);
    } else {
        TRACE(1, "[ull_bis_sink] not enough params (%d/6), all fields use defaults "
                    "(order: frame_us mic_chn_num irc hb_en rate hdte)", argc - 1);
    }

    ull_trans_host_open(ULL_TRANS_TYPE_BIS, 1 /*SINK*/, (const void *)&cfg);
}

static void ull_bis_terminate_cmd_handler(int argc, char *argv[])
{
    ull_trans_host_close(ULL_TRANS_TYPE_BIS);
}
#endif

#ifdef ULL_ACL_SUPPORT
static void ull_acl_central_open_cmd_handler(int argc, char *argv[])
{
    ull_trans_acl_cfg_t cfg = {0};
    ull_trans_host_open(ULL_TRANS_TYPE_ACL, 0 /*CENTRAL*/, (const void *)&cfg);
}

static void ull_acl_peripheral_open_cmd_handler(int argc, char *argv[])
{
    ull_trans_acl_cfg_t cfg = {0};
    ull_trans_host_open(ULL_TRANS_TYPE_ACL, 1 /*PERIPHERAL*/, (const void *)&cfg);
}

static void ull_acl_close_cmd_handler(int argc, char *argv[])
{
    ull_trans_host_close(ULL_TRANS_TYPE_ACL);
}
#endif

#ifdef ULL_CIS_SUPPORT
static void ull_cis_central_open_cmd_handler(int argc, char *argv[])
{
    ull_trans_cis_cfg_t cfg = {0};
    ull_trans_host_open(ULL_TRANS_TYPE_CIS, 0 /*CENTRAL*/, (const void *)&cfg);
}

static void ull_cis_peripheral_open_cmd_handler(int argc, char *argv[])
{
    ull_trans_cis_cfg_t cfg = {0};
    ull_trans_host_open(ULL_TRANS_TYPE_CIS, 1 /*PERIPHERAL*/, (const void *)&cfg);
}

static void ull_cis_close_cmd_handler(int argc, char *argv[])
{
    ull_trans_host_close(ULL_TRANS_TYPE_CIS);
}
#endif

#ifdef ULL_BIS_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_bis_source_open", "ULL BIS Source Open", ull_bis_source_open_cmd_handler);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_ULL_TRANS, "ull_bis_sink_open", "ULL BIS Sink Open", ull_bis_sink_open_cmd_handler);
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
#endif // ULL_TRANSPORT_HOST
#endif // UTILS_ESHELL_EN
