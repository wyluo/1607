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
#ifndef __TERM_DEVICE_H__
#define __TERM_DEVICE_H__

#ifdef __cplusplus
extern "C" {
#endif

#define WAKEUP_STATUS_REG (0x400000F0)

#define DEV_STR "codec"

typedef void (*hc_ack_msg_handler_t)(uint8_t owner, uint8_t *ack, uint32_t acklen);

typedef void (*hc_exec_handler_t)(int argc, const char *argv[]);
typedef void (*terminal_data_hdlr_t)(int argc, const char *argv[]);

///////////////////////////// TERMINAL DEVICE //////////////////////////////
enum HC_SIGNAL_T {
    HC_SIGNAL_QUIT      = (1<<0), //exit terminater
    HC_SIGNAL_INTERRUPT = (1<<1), //test is interrupted
    HC_SIGNAL_RUN       = (1<<2), //test starts
    HC_SIGNAL_ERROR     = (1<<3), //error occur
    HC_SIGNAL_EXEC      = (1<<4), //executive cmds
    HC_SIGNAL_CLR_EXEC  = (1<<5), //clear executive cmds
};

int  hc_get_cmd_error(void);
void hc_clr_cmd_error(void);
void hc_set_signal(enum HC_SIGNAL_T sig);
void hc_clr_signal(enum HC_SIGNAL_T sig);
bool hc_get_signal(enum HC_SIGNAL_T sig);
void hc_setup_pre_cmd_handler(hc_exec_handler_t h);
void hc_setup_pre_sig_handler(hc_exec_handler_t h);

enum TERMINAL_ID_T {
    TERMINAL_ID_0,

    TERMINAL_QTY
};

enum TERMINAL_HDLR_ID_T {
    TERMINAL_HDLR_ID_0,
    TERMINAL_HDLR_ID_1,
    TERMINAL_HDLR_ID_2,
    TERMINAL_HDLR_QTY,
};

typedef struct {
    uint32_t open     : 1;
    uint32_t start    : 1;
    uint32_t recv_cmd : 1;
    uint32_t rsvd     : 29;
} term_status_t;

typedef struct {
    int (*open)(int mode, void *param);
    int (*start)(void);
    int (*stop)(void);
    int (*close)(void);
    int (*exec)(void);
} term_ops_t;

typedef struct {
    int id;
    int mode;
    void *priv;
    term_status_t status;
    term_ops_t ops;
    terminal_data_hdlr_t hdlr[TERMINAL_HDLR_QTY];
} term_device_t;

int terminal_open(enum TERMINAL_ID_T id);

int terminal_close(enum TERMINAL_ID_T id);

int terminal_start(enum TERMINAL_ID_T id);

int terminal_stop(enum TERMINAL_ID_T id);

int terminal_run(enum TERMINAL_ID_T id);

void terminal_register_handler(enum TERMINAL_ID_T id,
    enum TERMINAL_HDLR_ID_T hid, terminal_data_hdlr_t handler);

void terminal_unregister_handler(enum TERMINAL_ID_T id,
    enum TERMINAL_HDLR_ID_T hid);

term_device_t *terminal_device_get(enum TERMINAL_ID_T id);

#ifdef __cplusplus
}
#endif

#endif /* __BES_HC_ITF_H__*/

