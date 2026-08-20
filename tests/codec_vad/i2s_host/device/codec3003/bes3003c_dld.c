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
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_i2c.h"
#include "hal_aud.h"
#include "crc_c.h"
#include "host_transport.h"
#include "bes3003c_dld.h"
#include "audioflinger.h"
#include "board_config.h"

/*
 * I2C Downloading
 ********************************************************************
 */

#define FAST_TRANS_MODE

#define CPU_CMD_GO 0x53
#define DEV_MARK_ADDR 0x20000000
#define DEV_MARK_VAL  0x12345678

#define SRAM_VMA_BASE (0x20000000)
#define SRAM_VMA_OFFS (0x25AC)
#define SRAM_VMA_ADDR (SRAM_VMA_BASE + SRAM_VMA_OFFS)

#define CPU_LOC_OFFS  (0x41C)
#define CODE_LOC_OFFS (0x42C)
struct boot_arg_t {
    unsigned int *code_start;
    unsigned int code_size;
    unsigned int slave_code_lma;
    unsigned int slave_boot_entry;
};

extern unsigned int __bes_code_start[];
extern unsigned int __bes_code_end[];
extern unsigned int __exec_struct_start[];

static int trans_mode = 0;
static int trans_type = HOST_TRANSPORT_SPI;


/*
 * BES's firmware structure
 *
      ---------------------------------------> BES firmware end address (__bes_code_end)
      | BES code LMA         |
      |----------------------|----------------> last word store BES code's Load Memory Address
      |                      |
      |                      |
      |                      |
      |                      |
      |                      |
      |                      |
      |                      |
      |                      |
      |----------------------|----------------> third word store boot arguments 1
      | BES's boot arg 1     |
      |----------------------|----------------> sencond word store boot arguments 0
      | BES's boot arg 0     |
      |----------------------|----------------> first word store is BES's cpu boot entry
      | BES's cpu boot entry |
      ----------------------------------------> BES's code start address
      |                      |
      |                      |
      |                      |
      |                      |
      |                      |
      | boot_struct_t        |---------------> boot struct, size is 0x41C
      |                      |
      |                      |
      |                      |
      ---------------------------------------> bes's firmware start addr( __bes_code_start )
*/

void read_bin_info(struct boot_arg_t *b)
{
    TRACE(1,"bes_code_start[0] = %x", __bes_code_start[0]);
    TRACE(1,"bes_code_end[0]   = %x", __bes_code_end[0]);
    TRACE(1,"bes_code_start    = %x", (int)&__bes_code_start[0]);
    TRACE(1,"bes_code_end      = %x", (int)&__bes_code_end[0]);

    unsigned int code_start    = (unsigned int )&__bes_code_start[0]+CPU_LOC_OFFS;
    unsigned int code_end      = (unsigned int )&__bes_code_end[0];
    unsigned int code_size     = code_end - code_start;
    unsigned int slave_code_lma      = *(unsigned int *)(code_end - 4);
    unsigned int slave_boot_entry       = *(unsigned int *)(code_start + (0) + 0);
    unsigned int slave_boot_param     = *(unsigned int *)(code_start + (0) + 4);
    unsigned int slave_cpu_sp        = *(unsigned int *)(code_start + (0) + 8);

    TRACE(1,"code_start = %x", code_start);
    TRACE(1,"code_end   = %x", code_end);
    TRACE(1,"code_size  = %d", code_size);
    TRACE(1,"slave_code_lma   = %x", slave_code_lma);
    TRACE(1,"cpu_param  = %x", slave_boot_param);
    TRACE(1,"cpu_sp     = %x", slave_cpu_sp);

    b->code_start = (unsigned int *)code_start;
    b->code_size  = code_size;
    b->slave_code_lma   = slave_code_lma;
    b->slave_boot_entry  = slave_boot_entry;
}

#if defined(BES_MTEST)
void read_mtest_bin_info(struct boot_arg_t *b)
{
    uint32_t code_start = (uint32_t)((uint32_t)__bes_code_start+CODE_LOC_OFFS);
    uint32_t code_end   = (uint32_t)((uint32_t)__bes_code_end);
    uint32_t code_size  = (uint32_t)code_end - (uint32_t)code_start;
    uint32_t code_loc   = SRAM_VMA_ADDR;
    //uint32_t run_addr   = ((*(uint32_t *)((uint32_t)__bes_code_start+CPU_LOC_OFFS)) & 0xFFFF) | 0x20000000;
    uint32_t run_addr   = (*(uint32_t *)((uint32_t)__bes_code_start+CPU_LOC_OFFS));

    b->code_start = (unsigned int *)code_start;
    b->code_size  = code_size;
    b->slave_code_lma   = code_loc;
    b->slave_boot_entry  = run_addr;

    TRACE(1,"BES_MTEST_INFO:");
    TRACE(1,"code_start = %x", code_start);
    TRACE(1,"code_end   = %x", code_end);
    TRACE(1,"code_size  = %d", code_size);
    TRACE(1,"code_loc   = %x", code_loc);
    TRACE(1,"run_addr   = %x", run_addr);
}
#endif

int mst_trans_write32(uint32_t addr, uint32_t val)
{
    if (trans_type == HOST_TRANSPORT_I2C) {
        return mst_i2c_write32(addr, val);
    } else {
        return mst_spi_write32(addr, val);
    }
}

int mst_trans_read32(uint32_t addr, uint32_t *val)
{
    if (trans_type == HOST_TRANSPORT_I2C) {
        return mst_i2c_read32(addr, val);
    } else {
        return mst_spi_read32(addr, val);
    }
}

int mst_trans_write32_array(uint32_t addr, const uint32_t *pbuf, uint32_t word_size)
{
    if (trans_type == HOST_TRANSPORT_I2C) {
        return mst_i2c_write32_array(addr, pbuf, word_size);
    } else {
        return mst_spi_write32_array(addr, pbuf, word_size);
    }
}

void test_mst_trans_interface(int read, uint32_t times)
{
    uint32_t orgval;

    if (read) {
        for (uint32_t i = 0; i < times; i++) {
            mst_trans_read32(DEV_MARK_ADDR, &orgval);
            hal_sys_timer_delay(MS_TO_TICKS(100));
        }
    } else {
        for (uint32_t i = 0; i < times; i++) {
            mst_trans_write32(DEV_MARK_ADDR, DEV_MARK_VAL);
            hal_sys_timer_delay(MS_TO_TICKS(100));
        }

    }
}

int mst_trans_check_interface(void)
{
    uint32_t val = 0, orgval = 0;

#if 0
#define XTEST_ADDR 0x20080014
    orgval = 0x00205551;
    while (1) {
        mst_trans_write32(XTEST_ADDR, orgval);
        //hal_sys_timer_delay(MS_TO_TICKS(1));
        mst_trans_read32(XTEST_ADDR, &val);
        if (val != orgval ) {
            TRACE(1, "MST_READ: addr=%x, orgval=%x, val=%x ---", XTEST_ADDR, orgval, val);
        } else {
            TRACE(1, "MST_READ: addr=%x, orgval=%x, val=%x +++", XTEST_ADDR, orgval, val);
        }
        orgval++;
        hal_sys_timer_delay(MS_TO_TICKS(1000));
    }
#endif

    mst_trans_read32(DEV_MARK_ADDR, &orgval);
    mst_trans_write32(DEV_MARK_ADDR, DEV_MARK_VAL);
    mst_trans_read32(DEV_MARK_ADDR, &val);
    mst_trans_write32(DEV_MARK_ADDR, orgval);

    TRACE(1,"addr=0x%x,org=0x%x,mark=0x%x,right_mark=0x%x", DEV_MARK_ADDR, orgval, val, DEV_MARK_VAL);
    if (val != DEV_MARK_VAL) {
        return -1;
    }
    return 0;
}

/* #define PROG_START_ADDR 0x200025DC */
static void boot_from_sram(struct boot_arg_t *b, bool crc_en, uint32_t crc)
{
    uint32_t val;

    TRACE(1,"boot cpu from %x", b->slave_boot_entry);

    mst_trans_write32(0x20080014, b->slave_boot_entry); //start addr
    TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x20080014, b->slave_boot_entry);

    if (crc_en) {
        mst_trans_write32(0x20080018, b->slave_code_lma); //don't need
        TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x20080018, b->slave_code_lma);
        mst_trans_write32(0x2008001C, b->code_size); //code size, don't need
        TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x2008001C, b->code_size);
        mst_trans_write32(0x20080020, crc); //set crc
        TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x20080020, crc);
    } else {
        mst_trans_write32(0x20080018, 0); //don't need
        TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x20080018, 0);
        mst_trans_write32(0x2008001C, 0); //code size, don't need
        TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x2008001C, 0);
        mst_trans_write32(0x20080020, 0); //set crc
        TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x20080020, 0);
    }

    mst_trans_write32(0x20080010, CPU_CMD_GO); //cmd=53
    TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x20080010, CPU_CMD_GO);

    mst_trans_read32(0x40080038, &val);
    val = (val & (~(0xF))) | 0x4000;
    mst_trans_write32(0x40080038, val); //sw bootmode[14]=1
    TRACE(1,"====> BOOT_REG[%08X] = %08X", 0x40080038, val);
}

void dump_boot_reg(void)
{
    uint32_t i, val;
    uint32_t addr[] = {
        0x20080014,
        0x20080018,
        0x2008001C,
        0x20080020,
        0x20080010,
        0x40080038,
        0x20080024,
    };

    hal_trace_flush_output();
    TRACE(1, "============== DUMP BOOT REG =============");
    for (i = 0; i < ARRAY_SIZE(addr); i++) {
        val = 0;
        mst_trans_read32(addr[i], &val);
        TRACE(1, "DUMP BOOT REG[%X] = 0x%X", addr[i], val);
    }
    TRACE(1, "============== DUMP REG END =============");
}

#define _delay_ms(ms) hal_sys_timer_delay(MS_TO_TICKS(ms))

static int burn_codec_firmware(void)
{
    int r;
    struct boot_arg_t mboot;

//    test_mst_trans_interface(1, 0x1000000);
//    test_mst_trans_interface(0, 0x1000000);

    r = mst_trans_check_interface();
    ASSERT(r == 0, "[%s]: check trans interface error, r=%d", __func__, r);

#if !defined(BES_MTEST)
    read_bin_info(&mboot);
#else
    read_mtest_bin_info(&mboot);
#endif

    uint32_t addr = mboot.slave_code_lma;
    uint32_t *pd32= (uint32_t *)(mboot.code_start);
    uint32_t size = mboot.code_size;
    uint32_t cur_time;

    uint32_t crc = crc32_c(0, (const unsigned char *)pd32, size);

    TRACE(1,"Download data: [%8x - %8x], size= %d Bytes ...", addr, addr+size, size);
    TRACE(1,"crc %x ", crc);

    cur_time = hal_sys_timer_get();
    //NOTE: must be round up to 4;
    size = (size + 0x3) & ~0x3; //round up to 4;

#ifdef FAST_TRANS_MODE
    r = mst_trans_write32_array(addr, pd32, size / 4);
    if (r < 0) {
        return r;
    }
#else
    uint32_t i;
    TRACE(1, "BURN START ...");
    for (i = 0; i < size / 4; i++) {
        mst_trans_write32(addr, pd32[i]);
        addr += 4;
        if ((i % 8) == 0) {
            hal_trace_flush_output();
        }
    }
    TRACE(1, "BURN DONE");
#endif
    cur_time = hal_sys_timer_get() - cur_time;
    TRACE(1,"Download done cost: %d ms...", TICKS_TO_MS(cur_time));

    dump_boot_reg();
    boot_from_sram(&mboot, 1, crc);
    dump_boot_reg();

#if !defined(BES_MTEST)
#define CHIP_STATUS_REG 0x20001008
    uint32_t status = 0;
    uint32_t start_time;

    TRACE(1,"Check CHIP_STATUS_REG[%x]", CHIP_STATUS_REG);
    start_time = TICKS_TO_MS(hal_sys_timer_get());

    do {
        mst_trans_read32(CHIP_STATUS_REG, &status);
        if (status == 0xFFFF000C) {
            TRACE(1,"CHIP_STATUS_REG[%x] = %x", CHIP_STATUS_REG, status);
            break;
        }
        cur_time = TICKS_TO_MS(hal_sys_timer_get());
        if (cur_time >= start_time + 2000) {
            TRACE(1,"Check status timeout, status=%x", status);
            break;
        }
        _delay_ms(5);
    } while (1);

    cur_time = TICKS_TO_MS(hal_sys_timer_get());
    TRACE(1,"Check status cost: %d ms...", cur_time - start_time);

    if (status == 0xFFFF000C) {
        TRACE(1,"Boot success !!!");
        return 0;
    } else {
        uint32_t badcrc = 0;
        TRACE(1,"Boot failed ###");
        mst_trans_read32(CHIP_STATUS_REG, &status);
        mst_trans_read32(20080024, &badcrc);
        TRACE(1,"CHIP_STATUS_REG[%x] = %x", CHIP_STATUS_REG, status);
        TRACE(1,"CRC_TAG_REG[%x] = %x", 0x20080024, badcrc);
        dump_boot_reg();
        return -1;
    }
#else
    TRACE(1,"%s: Download memory tests done", __func__);
#endif
    return 0;
}

#ifdef HOST_MCLK_ENABLE
static uint8_t xbuf[48*2*2*8];
static bool tdm_mclk_status = false;

static uint32_t tdm_data_capture_handler(uint8_t *buf, uint32_t len)
{
//    TRACE(1, "%s len=%d", __func__, len);
    return 0;
}

void host_mclk_open(void)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    int ret;
    uint8_t mclk_pin = DEV_MCLK_PIN;

    TRACE(1, "[%s]: mclk_pin=%d", __func__, mclk_pin);

    memset(&stream_cfg, 0, sizeof(stream_cfg));
    stream_cfg.slot_cycles     = AUD_BITS_16;
    stream_cfg.fs_cycles       = 1;
    stream_cfg.bits            = AUD_BITS_16;
    stream_cfg.channel_num     = AUD_CHANNEL_NUM_2;
    stream_cfg.channel_map     = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.sample_rate     = AUD_SAMPRATE_48000;
    stream_cfg.device          = AUD_STREAM_USE_TDM1_MASTER;
    stream_cfg.handler         = tdm_data_capture_handler;
    stream_cfg.io_path         = AUD_IO_PATH_NULL;
    stream_cfg.data_ptr        = xbuf;
    stream_cfg.data_size       = sizeof(xbuf);

    ret = af_stream_open(AUD_STREAM_ID_ACC, AUD_STREAM_CAPTURE, &stream_cfg);
    ASSERT(ret == 0, "open cap stream err:%d", ret);
    TRACE(1, "[%s]: done", __func__);
}

void host_mclk_close(void)
{
    af_stream_close(AUD_STREAM_ID_ACC, AUD_STREAM_CAPTURE);
    TRACE(1, "[%s]: done", __func__);
}

void host_mclk_enable(void)
{
    int ret = 0;

    if (!tdm_mclk_status) {
        af_stream_start(AUD_STREAM_ID_ACC, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "tdm mclk: start stream err:%d", ret);
        tdm_mclk_status = true;
    }
    TRACE(1, "[%s]: done", __func__);
}

void host_mclk_disable(void)
{
    int ret = 0;

    if (tdm_mclk_status) {
        ret = af_stream_stop(AUD_STREAM_ID_ACC, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "tdm mclk: stop stream err:%d", ret);
        tdm_mclk_status = false;
    }
    TRACE(1, "[%s]: done", __func__);
}
#endif

#ifdef DEVICE_PWRON_ENABLE
void device_power_on(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP iomux_pin[] = {
        {DEV_PWRON_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
        {DEV_RESET_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(iomux_pin, ARRAY_SIZE(iomux_pin));
    hal_gpio_pin_set_dir(DEV_PWRON_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set_dir(DEV_RESET_PIN, HAL_GPIO_DIR_OUT, 0);

    // RESET
    hal_gpio_pin_set(DEV_RESET_PIN);
    hal_sys_timer_delay(MS_TO_TICKS(20));
    hal_gpio_pin_clr(DEV_RESET_PIN);
    hal_sys_timer_delay(MS_TO_TICKS(20));

    // POWER ON
    hal_gpio_pin_set(DEV_PWRON_PIN);
    hal_sys_timer_delay(MS_TO_TICKS(20));
    hal_gpio_pin_clr(DEV_PWRON_PIN);
    hal_sys_timer_delay(MS_TO_TICKS(20));
}
#endif

int dld_start(int mode, int type)
{
    TRACE(1, "[%s]: mode = %d, type=%d", __func__, mode, type);
    trans_mode = mode;
    trans_type = type;

#ifdef HOST_MCLK_ENABLE
    host_mclk_open();
    host_mclk_enable();
    hal_sys_timer_delay(MS_TO_TICKS(10));
#endif

#ifdef DEVICE_PWRON_ENABLE
    device_power_on();
#endif

    return burn_codec_firmware();
}
