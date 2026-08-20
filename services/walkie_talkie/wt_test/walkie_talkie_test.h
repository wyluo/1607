/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __WALKIE_TALKIE_TEST_H__
#define __WALKIE_TALKIE_TEST_H__

#include <stdint.h>

typedef void (*wt_uart_test_func)(uint8_t cmd_len, uint8_t *cmd_param);

typedef struct
{
    const char* string;
    wt_uart_test_func function;
} walkie_talkie_uart_handle_t;

void wt_test_uart_cmd_init();
int wt_test_uart_cmd_handler(unsigned char *buf,unsigned int length,
         const walkie_talkie_uart_handle_t func_tbl[],uint32_t tbl_size);
void wt_test_start_talk(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_stop_talk(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_start_recv_data(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_stop_recv_data(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_volume_up(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_volume_down(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_confirm(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_build(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_recovery(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_enter(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_leave(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_quit(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_cancel(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_buildTwo(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_EA(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_PA(uint8_t cmdLen, uint8_t *cmdParam);
void wt_sub_test_quit(uint8_t cmdLen, uint8_t *cmdParam);
void wt_sub_test_leave(uint8_t cmdLen, uint8_t *cmdParam);
void wt_sub_test_enter(uint8_t cmdLen, uint8_t *cmdParam);
void wt_sub_test_config(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_auto(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_input(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_srv_exchane_per(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_srv_reinit_per(uint8_t cmdLen, uint8_t *cmdParam);
void wt_set_adv_params(uint8_t cmdLen, uint8_t *cmdParam);
void wt_set_restart(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_into_public(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_exit_public(uint8_t cmdLen, uint8_t *cmdParam);
void wt_test_set_tope(uint8_t cmd_len, uint8_t *cmd_param);
bool wt_test_net_tope(uint8_t short_addr);
#endif /* __WALKIE_TALKIE_TEST_H__ */

