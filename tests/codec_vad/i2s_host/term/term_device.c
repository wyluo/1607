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
#include <stdlib.h>
#include <string.h>
#include "hal_trace.h"
#include "term_device.h"

#define ASCII_SPACE 0x20
#define ASCII_TAB   0x09
#define ASCII_EOF   '\0'

#define CMD_RAW_SIZE 1024

static char cmd_raw_data[CMD_RAW_SIZE];
static volatile int cmd_raw_cnt = 0;
static volatile int recv_cmd_done = 0;
static volatile int term_quit = 0;

volatile int exec_cmd_err = 0;
volatile uint32_t exec_cmd_signal = 0;

static hc_exec_handler_t pre_cmd_handler = NULL;
static hc_exec_handler_t pre_sig_handler = NULL;

void hc_setup_pre_cmd_handler(hc_exec_handler_t h)
{
    TRACE(1,"%s: h=%x", __func__, (uint32_t)h);
    pre_cmd_handler = h;
}

void hc_setup_pre_sig_handler(hc_exec_handler_t h)
{
    TRACE(1,"%s: h=%x", __func__, (uint32_t)h);
    pre_sig_handler = h;
}

int hc_get_cmd_error(void)
{
    return exec_cmd_err;
}

void hc_clr_cmd_error(void)
{
    exec_cmd_err = 0;
}

void hc_set_signal(enum HC_SIGNAL_T sig)
{
    exec_cmd_signal |= sig;
}

void hc_clr_signal(enum HC_SIGNAL_T sig)
{
    exec_cmd_signal &= ~(sig);
}

bool hc_get_signal(enum HC_SIGNAL_T sig)
{
    return (((exec_cmd_signal & sig) == 0) ? false : true);
}

POSSIBLY_UNUSED static void hc_print_u8(char c)
{
    hal_trace_printf(1,"%x",c);
}

static void hc_putc(char c)
{
    hal_trace_printf(7<<15,"%c",c);
}

POSSIBLY_UNUSED static void hc_print_str(char *s)
{
    hal_trace_printf(1,"%s",s);
}

static void hc_clear_screen(void)
{
    hal_trace_printf(1,"\r\n");
}

static void hc_print_screen(void)
{
    hal_trace_printf(1<<15,"\r\nCMD>");
}

static int hc_parse_cmd(char *pd, int len, int *argc, char *argv[])
{
    int tmpc = len;
    int tmpi = 0;
    int argi = 0;

    while(1) {
        if ((tmpi >= tmpc) || (pd[tmpi] == ASCII_EOF)) {
            *argc = argi;
            break;
        }
        if ((pd[tmpi] == ASCII_SPACE) || (pd[tmpi] == ASCII_TAB)) {
            tmpi++;
            continue;
        }
        argv[argi++] = &pd[tmpi];
        while(1) {
            if (tmpi >= tmpc) {
                break;
            }
            if ((pd[tmpi] == ASCII_SPACE) || (pd[tmpi] == ASCII_TAB)) {
                pd[tmpi] = ASCII_EOF;
                tmpi++;
                break;
            }
            tmpi++;
        }
    }
#if 0
    int i;
    for(i = 0; i < argi; i++) {
        TRACE(1,"%s: argc=%d, argv[%d]=%s", __func__, *argc, i, argv[i]);
    }
#endif
    return 0;
}

static unsigned int hc_port_recv_handler(unsigned char *buf, unsigned int len)
{
    char *pd = cmd_raw_data;
    unsigned int i;
    unsigned char c;

#if 0
    TRACE(1, "[%s]: len=%d, buf=%s", __func__, len, buf);
#endif

    for (i = 0; i < len; i++) {
        c = buf[i];
        if (hc_get_signal(HC_SIGNAL_RUN)) {
            if (c) {
                hc_set_signal(HC_SIGNAL_INTERRUPT);
            }
        }
        if ((c == '\n') || (c == '\r')) {
            pd[cmd_raw_cnt++] = '\0';
            recv_cmd_done = 1;
            return 0;
        }
        if (cmd_raw_cnt >= CMD_RAW_SIZE) {
            cmd_raw_cnt = 0;
        }
        if (c == '\b' || c == 0x7F) {
            if (cmd_raw_cnt > 0) {
                hc_putc('\b');
                hc_putc(' ');
                hc_putc('\b');
                cmd_raw_cnt--;
            }
        } else {
            pd[cmd_raw_cnt++] = c;
            hc_putc(c);
        }
        //hc_print_u8(c);
    }
    return 0;
}

static void hc_clear_gbl_data(void)
{
    memset(cmd_raw_data, 0, sizeof(cmd_raw_data));
    recv_cmd_done = 0;
    cmd_raw_cnt = 0;
}

static void hc_signal_interrupt_process(void)
{
#if 0
    int err = exec_cmd_err;
    uint32_t sig = exec_cmd_signal;

    TRACE(1,"==============> INTERRUPT: err: %d, id: %d, sig=%x", err, id, sig);
    if (at_enable) {
        hc_disable_auto_test();
    }
#endif
}

static void hc_signal_error_process(void)
{
#if 0
    uint32_t sig = exec_cmd_signal;

    if (exec_cmd_err) {
        int err = exec_cmd_err;
        TRACE(1,"==============> TEST ERROR: err: %d, sig: %x", err, sig);
        if (at_enable) {
            hc_disable_auto_test();
        }
    }
#endif
}

static void hc_signal_quit_process(void)
{
    TRACE(1, "%s", __func__);
}

void term_priv_cmd_handler(int argc, const char *argv[])
{
    const char *cmd = NULL;

    //TRACE(1, "%s: argc=%d", __func__, argc);

    if (argc > 0) {
        cmd = argv[0];
        if (!strcmp(cmd, "test")) {
            TRACE(1, "TEST");
        }
        else if (!strcmp(cmd, "hello")) {
            TRACE(1, "HELLO");
        }
        else if (!strcmp(cmd, "whoami")) {
            TRACE(1, "Terminal V1.0");
        }
        else if (!strcmp(cmd, "quit")) {
            hc_set_signal(HC_SIGNAL_QUIT);
        }
    }
}

static void hc_signal_exec_process(int argc, const char *argv[])
{
    uint32_t i;
    term_device_t *dev = terminal_device_get(TERMINAL_ID_0);
    terminal_data_hdlr_t handler = NULL;

//    TRACE(1, "%s: argc=%d", __func__, argc);

    hc_clr_cmd_error();
    hc_clr_signal(HC_SIGNAL_ERROR);

    if (!dev->status.open || !dev->status.start) {
        return;
    }
    for (i = 0; i < TERMINAL_HDLR_QTY; i++) {
        handler = dev->hdlr[i];
        if (pre_cmd_handler) {
            pre_cmd_handler(argc, argv);
        }
        if (handler) {
//            TRACE(1, "exec cmd: i=%d, handler=%x", i, (int)handler);
            hc_set_signal(HC_SIGNAL_RUN);
            handler(argc, argv);
            hc_clr_signal(HC_SIGNAL_RUN);
        }
    }
}

int hc_signal_process(int argc, const char *argv[])
{
    int quit = 0;

    if (pre_sig_handler) {
        pre_sig_handler(argc, argv);
    }

    if (hc_get_signal(HC_SIGNAL_ERROR)) {
        hc_signal_error_process();
        hc_clr_signal(HC_SIGNAL_ERROR);
    }
    if (hc_get_signal(HC_SIGNAL_INTERRUPT)) {
        hc_signal_interrupt_process();
        hc_clr_signal(HC_SIGNAL_INTERRUPT);
    }
    if (hc_get_signal(HC_SIGNAL_CLR_EXEC)) {
        hc_clr_signal(HC_SIGNAL_EXEC);
    }
    if (hc_get_signal(HC_SIGNAL_EXEC)) {
        hc_signal_exec_process(argc, argv);
        hc_clr_signal(HC_SIGNAL_EXEC);
    }
    if (hc_get_signal(HC_SIGNAL_QUIT)) {
        hc_signal_quit_process();
        hc_clr_signal(HC_SIGNAL_QUIT);
        quit = 1;
    }
    return quit;
}

static int hc_rx_cmd_process(int *argc, char *argv[])
{
    int r = 0;

    if ((cmd_raw_cnt == 1) && (cmd_raw_data[0] == '\0')) {
        return 0;
    }

    r = hc_parse_cmd(cmd_raw_data, cmd_raw_cnt, argc, argv);
    if (r) {
        TRACE(1,"%s: parse error %d", __func__, r);
        return -2;
    }

    TRACE(1,"\r\n %s: cnt=%d, cmd: %s", __func__, cmd_raw_cnt, cmd_raw_data);
    hc_set_signal(HC_SIGNAL_EXEC);
    return 0;
}

//////////////////// Host Terminal Driver ////////////////////////
#define RX_RAW_BUF_SIZE 0x200
static term_device_t term_dev[TERMINAL_QTY];
static uint8_t rx_raw_buf[RX_RAW_BUF_SIZE];

term_device_t *terminal_device_get(enum TERMINAL_ID_T id)
{
    return &term_dev[id];
}

static int term_device_open(int mode, void *param)
{
    TRACE(1, "[%s]:", __func__);
    return 0;
}

static int term_device_start(void)
{    
    TRACE(1, "%s", __func__);

    hal_trace_rx_open(rx_raw_buf, sizeof(rx_raw_buf), hc_port_recv_handler);
    hc_clear_screen();
    hc_print_screen();
    hc_clear_gbl_data();
    return 0;
}

static int term_device_exec(void)
{
#define ARGV_BUF_SIZE 0x100
    static uint32_t exec_cnt = 0;
    static char *argv[ARGV_BUF_SIZE] = {0};

    if (term_quit) {
        return 0;
    }
    if (exec_cnt == 0) {
        hc_clear_gbl_data();
        memset(argv, 0, sizeof(argv));
        hc_print_screen();
    }
    exec_cnt++;

    if (recv_cmd_done) {
        int argc = 0, r = 0;
        r = hc_rx_cmd_process(&argc, argv);
        if (r) {
            TRACE(1,"%s: cmd process error %d", __func__, r);
        }
        term_quit = hc_signal_process(argc, (const char **)argv);
        exec_cnt = 0;
    }
    return 0;
}

static int term_device_stop(void)
{
    TRACE(1, "%s", __func__);
    hal_trace_rx_close();
    return 0;
}

static int term_device_close(void)
{
    TRACE(1, "%s", __func__);
    return 0;
}

int terminal_open(enum TERMINAL_ID_T id)
{
    term_device_t *dev = terminal_device_get(id);

    TRACE(1, "%s: id=%d", __func__, id);

    if (!dev->status.open) {
        // initialize device
        dev->id = id;
        dev->mode = 0;
        dev->priv = NULL;
        dev->status.start = 0;
        dev->ops.open  = term_device_open;
        dev->ops.start = term_device_start;
        dev->ops.stop  = term_device_stop;
        dev->ops.close = term_device_close;
        dev->ops.exec  = term_device_exec;
        memset((void *)dev->hdlr, 0, sizeof(terminal_data_hdlr_t)*TERMINAL_HDLR_QTY);
        dev->hdlr[TERMINAL_HDLR_QTY-1] = term_priv_cmd_handler;

        // open device
        dev->ops.open(0, NULL);
        dev->status.open = 1;
    }
    return 0;
}

int terminal_close(enum TERMINAL_ID_T id)
{
    term_device_t *dev = terminal_device_get(id);

    if (dev->status.open) {
        if (dev->ops.close) {
            dev->ops.close();
        }
        dev->status.open = 0;
    }
    return 0;
}

int terminal_start(enum TERMINAL_ID_T id)
{
    term_device_t *dev = terminal_device_get(id);

    ASSERT(dev->status.open != 0, "[%s]: not opened", __func__);

    if (!dev->status.start) {
        if (dev->ops.start) {
            dev->ops.start();
        }
        dev->status.start = 1;
    }
    return 0;
}

int terminal_stop(enum TERMINAL_ID_T id)
{
    term_device_t *dev = terminal_device_get(id);

    ASSERT(dev->status.open != 0, "[%s]: not opened", __func__);

    if (dev->status.start) {
        if (dev->ops.start) {
            dev->ops.stop();
        }
        dev->status.start = 0;
    }
    return 0;
}

int terminal_run(enum TERMINAL_ID_T id)
{
    term_device_t *dev = terminal_device_get(id);

    ASSERT(dev->status.open != 0, "[%s]: not opened", __func__);
    ASSERT(dev->status.start != 0, "[%s]: not opened", __func__);

    if (dev->ops.exec) {
        dev->ops.exec();
    }
    return 0;
}

void terminal_register_handler(enum TERMINAL_ID_T id,
    enum TERMINAL_HDLR_ID_T hid, terminal_data_hdlr_t handler)
{
    term_device_t *dev = terminal_device_get(id);

    TRACE(1,"%s: id=%d, hid=%d, handler=%x", __func__, id, hid, (uint32_t)handler);

    ASSERT(dev->status.open != 0, "[%s]: not opened", __func__);
    ASSERT(hid < TERMINAL_HDLR_QTY-1, "[%s]: Invalid hid %d", __func__, hid);
    dev->hdlr[hid] = handler;
}

void terminal_unuregister_handler(enum TERMINAL_ID_T id, enum TERMINAL_HDLR_ID_T hid)
{
    terminal_register_handler(id, hid, NULL);
}

