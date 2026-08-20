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
#include <string.h>
#include "hal_trace.h"
#include "hal_timer.h"
#include "bes3003c_dld.h"
#include "bes3003c_cmd.h"
#include "i2s_device.h"
#include "host_transport.h"
#ifdef HOST_CMD
#include "host_cmd.h"
#endif
#ifdef HOST_AUDIO
#include "i2s_audio_stream.h"
#endif

#define I2S_DEVICE_ID_0_NAME "3003c"

#define AUD_DEV_TRANSPORT_USER HOST_TRANSPORT_USER_0
#ifdef AUD_DEVICE_USE_I2C_TRANSPORT
#define AUD_DEV_TRANSPORT_TYPE HOST_TRANSPORT_I2C
#else
#define AUD_DEV_TRANSPORT_TYPE HOST_TRANSPORT_SPI
#endif

#define CODEC_DEV_NAME "codec"
#define ACK_TRG_ADDR   0x20001004
#define ACK_CMD_ADDR   0x20000308
#define ACK_OWNER_ADDR 0x2000030C
#define CLR_ACK_MARK   0x0000BEEF
#define ACK_TM_PERIOD  800

static enum I2S_DEVICE_ID_T act_id = I2S_DEVICE_ID_0;
static i2s_device_ops_t i2s_dev_ops[I2S_DEVICE_QTY];
static i2s_device_t i2s_dev[I2S_DEVICE_QTY];
static i2s_device_msg_t dev_msg;

static int host_timeout_ctrl(int phase, uint32_t param)
{
    static uint32_t tm_init = 0;
    static uint32_t tm_period = 0;

    uint32_t curtime = TICKS_TO_MS(hal_sys_timer_get());

    switch (phase) {
    case 0:
        tm_init = curtime;
        tm_period = param;
        break;
    case 1:
        if (curtime >= (tm_init + tm_period)) {
            return 1;
        }
        break;
    default:
        break;
    }
    return 0;
}

#define host_init_timeout() host_timeout_ctrl(0,ACK_TM_PERIOD)
#define host_wait_timeout() host_timeout_ctrl(1,0)

static int i2s_device_open(int mode, i2s_device_cfg_t *cfg)
{
    int r = 0;
    i2s_device_t *dev = &i2s_dev[act_id];

    TRACE(1, "%s", __func__);

    if (dev->state.open) {
        return 0;
    }

    r = dld_start(mode, AUD_DEV_TRANSPORT_TYPE);
    if (r) {
        ASSERT(0, "%s: dld device FW failed %d", __func__, r);
    } else {
        dev->state.open = 1;
        if (cfg) {
            dev->cfg = *cfg;
        }
    }
    return r;
}

static int i2s_device_close(void)
{
    i2s_device_t *dev = &i2s_dev[act_id];

    TRACE(1, "%s", __func__);
    if (dev->state.open) {
        dev->state.open = 0;
    }
    return 0;
}

static bool audio_host_wait_device_ack(ack_msg_t *ack, uint32_t wait_ms)
{
    uint32_t i, status = 0, owner = ack->owner;
    int errval = 0;

    TRACE(1, "----WAIT ACK START(%x)----", owner);

    // wait ack trigger
    host_init_timeout();
    do {
        mst_trans_read32(ACK_TRG_ADDR, &status);
        if (host_wait_timeout()) {
            errval = -1;
            goto _fail;
        }
    } while (status != 0x5A5A);

    // wait ack cmd
    host_init_timeout();
    do {
        mst_trans_read32(ACK_CMD_ADDR, &status);
        if (host_wait_timeout()) {
            errval = -2;
            goto _fail;
        }
    } while (status != HC_CMD_ACK);

    // wait ack owner
    host_init_timeout();
    do {
        mst_trans_read32(ACK_OWNER_ADDR, &status);
        if (host_wait_timeout()) {
            errval = -3;
            goto _fail;
        }
    } while (status != owner);

    // read ack param
    mst_trans_read32(ACK_OWNER_ADDR+0, &(ack->owner));
    mst_trans_read32(ACK_OWNER_ADDR+4, &(ack->ack));
    for (i = 0; i < ACK_MSG_MAX_PARAM_NUM; i++) {
        mst_trans_read32(ACK_OWNER_ADDR+8+(i*4), &(ack->param[i]));
    }
    ack->pnum = ACK_MSG_MAX_PARAM_NUM;

    // clear ack trigger
    mst_trans_write32(ACK_TRG_ADDR, CLR_ACK_MARK);
    TRACE(1, "----WAIT ACK DONE----");
    return true;

_fail:
    TRACE(1, "----WAIT ACK ERROR:%d, STATUS=0x%x----", errval, status);
    return false;
}

static int audio_host_handle_device_ack(ack_msg_t *ack)
{
    int r = 0;

    TRACE(1, "%s: owner=%x, ack=%d, %d/%d/%d", __func__,
        ack->owner,ack->ack,ack->param[0],ack->param[1],ack->param[2]);

#ifdef HOST_CMD
    host_cmd_t *cmd = host_cmd_get_cmd_by_name(CODEC_DEV_NAME);
    if (cmd != NULL) {
        if (cmd->ack_handler) {
            uint8_t *ack_buf = (uint8_t *)ack->param;
            uint32_t ack_len = ack->pnum * 4;//word to bytes
            r = cmd->ack_handler(ack->owner, ack->ack, ack_buf, ack_len);
        }
    }
#endif
    return r;
}

int audio_host_send_device_cmd(uint32_t cmd, uint32_t pn,
    uint32_t p0, uint32_t p1, uint32_t p2, bool wait_ack)
{
    static uint8_t tx_cmd_seq = 0;

    i2s_device_t *dev = &i2s_dev[act_id];
    i2s_device_msg_t *msg = &dev_msg;
    uint32_t cmd_addr = CMD_REG_ADDR;
    uint32_t trg_addr = TRG_REG_ADDR;
    uint32_t cmd_head;
    bool success = false;
    int ret = 0;

    TRACE(1, "send cmd: 0x%x, pn:%d, param:%d/%d/%d, wait:%d",cmd,pn,p0,p1,p2,wait_ack);

    cmd_head = (cmd & 0xFF) | (tx_cmd_seq<<8) | ((pn*4)<<16);
    msg->ctrl.cmd = cmd_head;
    msg->ctrl.raw_cmd = cmd;
    msg->ctrl.param[0] = p0;
    msg->ctrl.param[1] = p1;
    msg->ctrl.param[2] = p2;
    msg->ctrl.pnum = pn;

    tx_cmd_seq++;

    switch (pn) {
    case 3:
        dev->trans_ops->write32(cmd_addr+0xC, msg->ctrl.param[2]);
        dev->trans_ops->write32(cmd_addr+0x8, msg->ctrl.param[1]);
        dev->trans_ops->write32(cmd_addr+0x4, msg->ctrl.param[0]);
        break;
    case 2:
        dev->trans_ops->write32(cmd_addr+0x8, msg->ctrl.param[1]);
        dev->trans_ops->write32(cmd_addr+0x4, msg->ctrl.param[0]);
        break;
    case 1:
        dev->trans_ops->write32(cmd_addr+0x4, msg->ctrl.param[0]);
        break;
    default:
        break;
    }
    dev->trans_ops->write32(cmd_addr+0x0, msg->ctrl.cmd);
    dev->trans_ops->write32(trg_addr, TRG_CMD_MASK);

    if (wait_ack) {
        msg->ack.owner = cmd;
        msg->ack.ack = 0;
        msg->ack.pnum = 0;
        memset((void *)&msg->ack.param, 0, sizeof(msg->ack.param));

        TRACE(1, "waiting ACK ...");
        success = audio_host_wait_device_ack(&msg->ack, 800);
        if (success) {
            ret = audio_host_handle_device_ack(&msg->ack);
            if (ret) {
                TRACE(1, "%s: handle cmd ack error: %d", __func__, ret);
            }
        } else {
            TRACE(1, "%s; wait ack timeout, cmd:%x", __func__, cmd);
            ret = -1;
        }
    }
    return ret;
}

static int i2s_device_play(bool on)
{
    int ret = 0;

    TRACE(1, "%s: on=%d", __func__, on);
    if (on) {
        ret = audio_host_send_device_cmd(HC_CMD_START_PLAY,0,0,0,0,true);
    } else {
        ret = audio_host_send_device_cmd(HC_CMD_STOP_PLAY,0,0,0,0,true);
    }
    return ret;
}

static int i2s_device_call(bool on)
{
    int ret = 0;

    TRACE(1, "%s: on=%d", __func__, on);
    if (on) {
        ret = audio_host_send_device_cmd(HC_CMD_START_CALL,1,0,0,0,true);
    } else {
        ret = audio_host_send_device_cmd(HC_CMD_STOP_CALL,0,0,0,0,true);
    }
    return ret;
}

static int i2s_device_record(bool on)
{
    int ret = 0;

    TRACE(1, "%s: on=%d", __func__, on);
    if (on) {
        ret = audio_host_send_device_cmd(HC_CMD_START_REC,0,0,0,0,true);
    } else {
        ret = audio_host_send_device_cmd(HC_CMD_STOP_REC,0,0,0,0,true);
    }
    return ret;
}

static int i2s_device_config(bool set, i2s_device_cfg_t *cfg)
{
    TRACE(1, "%s: set=%d", __func__, set);
    return 0;
}

static int i2s_device_play_volume(bool set, uint8_t chan, uint8_t volume)
{
    TRACE(1, "%s: set=%d, chan=%d, volume=%d", __func__, set, chan, volume);
    return 0;
}

static int i2s_device_record_volume(bool set, uint8_t chan, uint8_t volume)
{
    TRACE(1, "%s: set=%d, chan=%d, volume=%d", __func__, set, chan, volume);
    return 0;
}

static int i2s_device_anc_ctrl(uint8_t cmd, void *param)
{
    TRACE(1, "%s: cmd=%d", __func__, cmd);
    return 0;
}

static int i2s_device_ctrl(uint8_t cmd, void *param)
{
    TRACE(1, "%s: cmd=%d", __func__, cmd);
    return 0;
}

static int i2s_device_ping(void)
{
    TRACE(1, "%s", __func__);
    return mst_trans_check_interface();
}

static i2s_device_ops_t *i2s_device_get_ops(enum I2S_DEVICE_ID_T id)
{
    return &i2s_dev_ops[id];
}

void i2s_device_init(enum I2S_DEVICE_ID_T id, host_trans_ops_t *trans_ops)
{
    i2s_device_t *dev = &i2s_dev[id];
    bool inited = dev->inited;

    TRACE(1, "%s: id=%d, ops=%x", __func__, id, (int)trans_ops);

    if (!inited) {
        memset((void *)dev, 0, sizeof(*dev));

        host_transport_open(AUD_DEV_TRANSPORT_TYPE, AUD_DEV_TRANSPORT_USER);
        dev->ops = i2s_device_get_ops(id);

        dev->name = I2S_DEVICE_ID_0_NAME;
        dev->id   = id;
        dev->ops->open          = i2s_device_open;
        dev->ops->close         = i2s_device_close;
        dev->ops->ping          = i2s_device_ping;
        dev->ops->play          = i2s_device_play;
        dev->ops->call          = i2s_device_call;
        dev->ops->record        = i2s_device_record;
        dev->ops->config        = i2s_device_config;
        dev->ops->play_volume   = i2s_device_play_volume;
        dev->ops->record_volume = i2s_device_record_volume;
        dev->ops->anc_ctrl      = i2s_device_anc_ctrl;
        dev->ops->ctrl          = i2s_device_ctrl;

        dev->inited = true;
        dev->trans_ops = trans_ops;

        act_id = id;
    } else {
        host_transport_close(AUD_DEV_TRANSPORT_TYPE, AUD_DEV_TRANSPORT_USER);
    }
}

i2s_device_t *i2s_device_get(void)
{
    return &i2s_dev[act_id];
}

#ifdef HOST_CMD
static cmd_desc_t cmd_desc[] = {
    {"play", "on", HC_CMD_START_PLAY,   "codec device start play stream"},
    {"play", "off", HC_CMD_STOP_PLAY,   "codec device stop play stream"},
    {"call", "on", HC_CMD_START_CALL,   "codec device start call stream"},
    {"call", "off", HC_CMD_STOP_CALL,   "codec device stop call stream"},
    {"record", "on", HC_CMD_START_REC,  "codec device start record stream"},
    {"record", "off", HC_CMD_STOP_REC,  "codec device stop record stream"},
    {"anc", "on", HC_CMD_ANC_ON,        "codec device start ANC"},
    {"anc", "off", HC_CMD_ANC_OFF,      "codec device stop ANC"},
    {"anc", "ctrl", HC_CMD_ANC_CTRL,    "codec device ctrl ANC"},
};

static int codec_device_cmd_handler(int argc, const char *argv[])
{
    int r = 0;
    i2s_device_t *dev = i2s_device_get();
    const char *key = NULL;
    const char *state = NULL;
    const char *p1 = NULL;
    const char *p2 = NULL;
    uint8_t cmd = 0;
    uint32_t i;

    p1=p2=p1;
    if (argc > 0) {
        key = argv[0];
    }
    if (argc > 1) {
        state = argv[1];
    }
    if (argc > 2) {
        p1 = argv[2];
    }
    if (argc > 3) {
        p2 = argv[3];
    }
    if (key != NULL && state != NULL) {
        for (i = 0; i < ARRAY_SIZE(cmd_desc); i++) {
            if ((!strcmp(key, cmd_desc[i].key)) && (!strcmp(state, cmd_desc[i].state))) {
                cmd = cmd_desc[i].id;
                break;
            }
        }
    }
    switch (cmd) {
    case HC_CMD_START_PLAY:
        dev->ops->play(true);
        break;
    case HC_CMD_STOP_PLAY:
        dev->ops->play(false);
        break;
    case HC_CMD_START_CALL:
        dev->ops->call(true);
        break;
    case HC_CMD_STOP_CALL:
        dev->ops->call(false);
        break;
    case HC_CMD_START_REC:
        dev->ops->record(true);
        break;
    case HC_CMD_STOP_REC:
        dev->ops->record(false);
        break;
    case HC_CMD_ANC_ON:
        break;
    case HC_CMD_ANC_OFF:
        break;
    case HC_CMD_ANC_CTRL:
        break;
    default:
        break;
    }
    return r;
}

static int codec_device_cmd_ack_handler(uint8_t owner, uint32_t ack, uint8_t *param, uint32_t param_len)
{
    int r = 0;
    uint32_t *pd = (uint32_t *)param;
    //i2s_device_t *dev = i2s_device_get();
#ifdef HOST_AUDIO
    i2s_device_msg_t *msg = &dev_msg;
#endif

    TRACE(1, "%s: owner=%x, ack=%x, param32:%x/%x/%x, param_len=%d", __func__,
        owner, ack, pd[0],pd[1],pd[2],param_len);

    if (ack == 0) {
        TRACE(1, "====> ACK is OKAY");
#ifdef HOST_AUDIO
        i2s_audio_stream_cmd_handler(msg->ctrl.raw_cmd, NULL);
#endif
    }
    return r;
}

static void codec_device_help(void);

static host_cmd_t codec_cmd = {
    .id = 0,
    .name = CODEC_DEV_NAME,
    .desc = "codec device cmd: codec [subcmd] [p0] [p1] [p2]",
    .cmd_handler = codec_device_cmd_handler,
    .ack_handler = codec_device_cmd_ack_handler,
    .help = codec_device_help,
    .priv = NULL,
};

static void codec_device_help(void)
{
    uint32_t i;

    TRACE(1, " ");
    TRACE(1, "%s", codec_cmd.desc);
    TRACE(1, "usage:");
    for(i = 0; i < ARRAY_SIZE(cmd_desc); i++) {
        TRACE(1, "%s %s %s - %s", CODEC_DEV_NAME, cmd_desc[i].key, cmd_desc[i].state, cmd_desc[i].desc);
    }
    TRACE(1, " ");
}

#endif

int i2s_device_boot(i2s_device_t *dev)
{
    TRACE(1, "%s: device name:%s", __func__, dev->name);

#ifdef HOST_CMD
    host_cmd_add(&codec_cmd);
#endif

    return dev->ops->open(0, NULL);
}


