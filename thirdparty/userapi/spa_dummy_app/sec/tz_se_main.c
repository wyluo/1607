/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include <stdbool.h>
#include <assert.h>
#include "hal_codec.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "crc32_c.h"
#include "cmsis.h"
#include "pmu.h"
#include "hal_location.h"

#include "norflash_api.h"
#include "app_flash_api.h"

#include "parser.h"
#include "sec_mem.h"

#ifdef MBEDTLS_TEST
#include "hwtest.h"
#endif

#if defined(SE_OTP_DEMO_TEST)
#include "tz_otp_handler_demo.h"
#endif

#ifdef ARM_CMSE

extern void rsa_test(void);

int tz_se_main_init_pre(void)
{
#ifdef CMSE_RAM_RAMX_LEND_NSE
    return false;
#else
    return true;
#endif
}

int tz_se_main_init_post(void)
{
#ifdef CMSE_RAM_RAMX_LEND_NSE
    hal_sec_init();

    ret = mpc_init();
    ASSERT(ret==0, "mpc init fail. ret:%d", ret);

    TZ_SAU_Setup();
    __ISB();
#endif

    return 0;
}

int tz_se_main(void)
{
#ifdef SE_OTP_DEMO_TEST
    se_otp_demo_test();
#endif

#ifdef MBEDTLS_TEST
    mbedtls_test();
#endif

#ifdef CMSE_RAM_RAMX_LEND_NSE
    TRACE(0,"CMSE_RAM_RAMX_LEND_NSE start");

    cmse_flash_load_into_sram_if((unsigned int )__cmse_ramx_lend_text_section_start_flash__,(unsigned int )__cmse_ramx_lend_text_section_end_flash__,
                                (unsigned int )__cmse_ramx_lend_text_section_ram_start__,(unsigned int )__cmse_ramx_lend_text_section_ram_end__);
    cmse_flash_load_into_sram_if((unsigned int )__cmse_ram_lend_data_section_start_flash__,(unsigned int )__cmse_ram_ramx_data_text_end_flash__,
                                (unsigned int )__cmse_ram_lend_data_section_exec_start__,(unsigned int )__cmse_ram_lend_data_section_exec_end__);

    TRACE(0,"CMSE_RAM_RAMX_LEND_NSE finished");
//    DUMP8("%02x ",__cmse_ramx_lend_text_section_ram_start__,16);
//    DUMP8("%02x ",__cmse_ram_lend_data_section_exec_start__,16);
#endif

#ifdef CMSE_CRYPT_TEST_DEMO
    tz_customer_load_ram_ramx_section_info_t info = {0};
    info.flash_addr = (unsigned int )inc_enc_bin_sec_start;
    info.dst_text_sramx_addr_start = (unsigned int )__customer_load_sram_text_start__;
    info.dst_text_sramx_addr_end = (unsigned int )__customer_load_sram_text_end__;
    info.dst_data_sram_addr_start = (unsigned int )__customer_load_ram_data_start__;
    info.dst_data_sram_addr_end = (unsigned int )__customer_load_ram_data_end__;
    if(sec_decrypted_section_load_init((void *)&info) == 0){
        rsa_test();
    }
#endif
    return 0;
}

#elif defined(ARM_CMNS)
#include "tz_trace_ns.h"
#include "tz_interface.h"
#include "cmsis_os.h"

static int tz_flash_read(void)
{
    enum HAL_NORFLASH_RET_T ret;
    uint32_t magic_num;
    ret = hal_norflash_read(HAL_FLASH_ID_0, FLASH_BASE, (uint8_t *)(&magic_num), sizeof(magic_num));
    if (ret != HAL_NORFLASH_OK) {
        TRACE(0, "FLASH read error:%d", ret);
        return -1;
    }

    TRACE(0, "FLASH read success. magic_num:0x%x", magic_num);
    return 0;
}


static void boot_secure_nse_boot_init(void)
{
    int ret;
    char str[30];

    cmns_trace_init();

    TRACE(0, "%s, cmns_trace_init done", __func__);

    // Let idle task run
    osDelay(10);

    memset(str, 0, sizeof(str));

    ret = get_demo_string(str, sizeof(str));
    TRACE(0, "cmse demo string(ret:%d):%s", ret, str);

    tz_flash_read();

}

int tz_nse_main(void)
{
//    demo_bin_aes_crypt_main();
#ifdef SPA_AUDIO_SEC
    tz_customer_load_ram_ramx_section_info_t info = {0};
    TRACE(0,"start to jump to trust zone");
    boot_secure_nse_boot_init();

    info.flash_addr = (unsigned int )inc_enc_bin_sec_start;
    info.dst_text_sramx_addr_start = (unsigned int )__customer_load_sram_text_start__;
    info.dst_text_sramx_addr_end = (unsigned int )__customer_load_sram_text_end__;
    info.dst_data_sram_addr_start = (unsigned int )__customer_load_ram_data_start__;
    info.dst_data_sram_addr_end = (unsigned int )__customer_load_ram_data_end__;

    uint32_t lock = int_lock();
    sec_decrypted_section_load_init((void*)&info);
    int_unlock(lock);
#endif

    return 0;
}
#endif

