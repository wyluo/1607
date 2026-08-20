/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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

#include "plat_types.h"
#include "cmsis.h"
#include "hal_analogif.h"
#include "hal_location.h"
#include "hal_spi.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "cmsis_os.h"
#include "hal_psc.h"
#include "hal_timer.h"
#include "capsensor_spi_best1600.h"
#include "reg_capsensor_best1600.h"
#include "capsensor_driver.h"

#ifdef SENS_SPI_ARBITRATOR_ENABLE
// Min padding OSC cycles needed: BT=0 MCU=6
// When OSC=26M and SPI=6.5M, min padding SPI cycles is BT=0 MCU=2
#define PADDING_CYCLES                  2
#else
#define PADDING_CYCLES                  0
#endif

#define CAPSENSE_READ_CMD(r)                 (((1 << 24) | (((r) & 0xFF) << 16)) << PADDING_CYCLES)
#define CAPSENSE_WRITE_CMD(r, v)             (((((r) & 0xFF) << 16) | ((v) & 0xFFFF)) << PADDING_CYCLES)
#define CAPSENSE_READ_VAL(v)                 (((v) >> PADDING_CYCLES) & 0xFFFF)
#define CAPSENSE_REG_CHIP_ID                 ITNPMU_REG(0x0A)

#define SENS_PAGE_QTY                    5

#define SENS_SPI_REG_CS(r)                  ((r) >> 12)
#define SENS_SPI_REG_PAGE(r)                (((r) >> 8) & 0xF)
#define SENS_SPI_REG_OFFSET(r)              ((r) & 0xFF)

typedef int (*CAPSENSOR_CALLBACK_HAL_RX)(const void *cmd, void *data, uint32_t len);
typedef int (*CAPSENSOR_CALLBACK_HAL_TX)(const void *data, uint32_t len);
typedef void (*CAPSENSOR_TRANS_FUNC)(void);

struct CAPSENSOR_TRANS_FUNC {
    CAPSENSOR_CALLBACK_HAL_RX hal_rx_handler;
    CAPSENSOR_CALLBACK_HAL_TX hal_tx_handler;
};

static struct CAPSENSOR_TRANS_FUNC g_capsensor_trans_cfg;

static uint8_t BOOT_BSS_LOC sens_cs;
static const struct HAL_SPI_CFG_T spi_cfg = {
    .clk_delay_half = false,
    .clk_polarity = false,
    .slave = false,
    .dma_rx = false,
    .dma_tx = false,
    .rx_sep_line = true,
    .cs = 0,
    .rate = 12000000,
    .tx_bits = 25 + PADDING_CYCLES,
    .rx_bits = 25 + PADDING_CYCLES,
    .rx_frame_bits = 0,
};

static int capsensorif_rawread(unsigned short reg, unsigned short *val)
{
    int ret;
    unsigned int data;
    unsigned int cmd;

    data = 0;
    cmd = CAPSENSE_READ_CMD(reg);
    ret = g_capsensor_trans_cfg.hal_rx_handler(&cmd, &data, 4);

    if (ret) {
        return ret;
    }

    *val = CAPSENSE_READ_VAL(data);
    return 0;
}

static int capsensorif_rawwrite(unsigned short reg, unsigned short val)
{
    int ret;
    unsigned int cmd;

    cmd = CAPSENSE_WRITE_CMD(reg, val);
    ret = g_capsensor_trans_cfg.hal_tx_handler(&cmd, 4);
    if (ret) {
        return ret;
    }
    return 0;
}

int capsensorif_reg_read(unsigned short reg, unsigned short *val)
{
    int ret;
    uint32_t lock;
    uint8_t page;

    page = SENS_SPI_REG_PAGE(reg);
    reg = SENS_SPI_REG_OFFSET(reg);

    if (page >= SENS_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();

    ret = capsensorif_rawread(reg, val);

    int_unlock(lock);

    return ret;
}

int capsensorif_reg_write(unsigned short reg, unsigned short val)
{
    int ret;
    uint32_t lock;
    uint8_t page;

    page = SENS_SPI_REG_PAGE(reg);
    reg = SENS_SPI_REG_OFFSET(reg);

    if (page >= SENS_PAGE_QTY) {
        return -1;
    }

    lock = int_lock();

    ret = capsensorif_rawwrite(reg, val);

    int_unlock(lock);

    return ret;
}

int BOOT_TEXT_FLASH_LOC capsensorif_spi_open(void)
{
    int ret;

#ifndef CHIP_SUBSYS_SENS
    hal_psc_sens_enable();
    hal_cmu_sens_clock_enable();
    hal_cmu_sens_reset_clear();
    hal_sys_timer_delay(MS_TO_TICKS(50));
#endif

#ifdef CHIP_SUBSYS_SENS
    ret = hal_spi_open(&spi_cfg);
#else
    ret = hal_spilcd_open(&spi_cfg);
#endif

    if (ret) {
        return ret;
    }

    sens_cs = 0;
#ifdef CHIP_SUBSYS_SENS
    hal_spi_activate_cs(sens_cs);
#else
    hal_spilcd_activate_cs(sens_cs);
#endif

    return 0;
}

int BOOT_TEXT_FLASH_LOC capsenseif_spi_close(void)
{
    int ret;

    sens_cs = 0;
#ifdef CHIP_SUBSYS_SENS
    ret = hal_spi_close(sens_cs);
#else
    ret = hal_spilcd_close(sens_cs);
#endif

    if (ret) {
        return ret;
    }

#ifdef CHIP_SUBSYS_SENS
    hal_spi_busy();
#else
    hal_spilcd_busy();
#endif

    return 0;
}

static struct GPIO_CAPSPI_CONFIG_T gpio_spi_cfg = {
    .clk = HAL_IOMUX_PIN_P1_0,
    .cs = HAL_IOMUX_PIN_P1_1,
    .tx = HAL_IOMUX_PIN_P1_3,
    .rx = HAL_IOMUX_PIN_P1_2,
    .speed = 0,
    .isOpen = 0,
};

__STATIC_FORCEINLINE void GPIO_InitIO(uint8_t port, uint8_t direction, uint8_t val_for_out)
{
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)port, (enum HAL_GPIO_DIR_T)direction, val_for_out);
}

__STATIC_FORCEINLINE void GPIO_WriteIO(uint8_t port, uint8_t data)
{
    if(data){
        hal_gpio_pin_set((enum HAL_GPIO_PIN_T)port);
    }else{
        hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)port);
    }
}
__STATIC_FORCEINLINE uint8_t GPIO_ReadIO(uint8_t port)
{
    uint8_t level = 0;
    level = hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)port);
    return level;
}

int capsensor_gpio_capspi_initialize(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP hal_gpio_capspi_iomux_cfg =
    {HAL_IOMUX_PIN_NUM, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE};

    struct GPIO_CAPSPI_CONFIG_T *cfg = &gpio_spi_cfg;

    // Set the GPIO pin to output status
    hal_gpio_capspi_iomux_cfg.pin = cfg->clk;
    hal_iomux_init(&hal_gpio_capspi_iomux_cfg, 1);
    GPIO_InitIO(cfg->clk, 1, 0);

    hal_gpio_capspi_iomux_cfg.pin = cfg->tx;
    hal_iomux_init(&hal_gpio_capspi_iomux_cfg, 1);
    GPIO_InitIO(cfg->tx, 1, 1);

    hal_gpio_capspi_iomux_cfg.pin = cfg->cs;
    hal_iomux_init(&hal_gpio_capspi_iomux_cfg, 1);
    GPIO_InitIO(cfg->cs, 1, 1);

    hal_gpio_capspi_iomux_cfg.pin = cfg->rx;
    hal_iomux_init(&hal_gpio_capspi_iomux_cfg, 1);
    GPIO_InitIO(cfg->rx, 0, 1);

    return 0;
}

int capsensor_gpio_capspi_send(const void *data, uint32_t len) /* return 0 --> ack */
{
    uint32_t i;
    struct GPIO_CAPSPI_CONFIG_T *cfg = &gpio_spi_cfg;
    uint32_t * data1 = (uint32_t *)data;

    //add cs L
    GPIO_WriteIO(cfg->cs,0);

    HAL_GPIO_I2C_DELAY(DURATION_LOW);
    for(i=24; (i>=0)&&(i<=24); i--)
    {
        GPIO_WriteIO(cfg->clk,0); /* low */
        HAL_GPIO_I2C_DELAY(DURATION_LOW);
        GPIO_WriteIO(cfg->tx,((*data1>>i)&0x01));
        HAL_GPIO_I2C_DELAY(DURATION_LOW/2);
        GPIO_WriteIO(cfg->clk, 1); /* high */
        HAL_GPIO_I2C_DELAY(DURATION_HIGH);
    }
    GPIO_WriteIO(cfg->clk,0); /* low */
    HAL_GPIO_I2C_DELAY(DURATION_LOW);

    //add cs H
    GPIO_WriteIO(cfg->cs,1);
    return 0;
}

int capsensor_gpio_capspi_recv(const void *cmd, void *data, uint32_t len) /* return 0 --> ack */
{
    uint32_t i;
    struct GPIO_CAPSPI_CONFIG_T *cfg = &gpio_spi_cfg;
    uint32_t dataCache = 0;
    uint32_t * cmd1 = (uint32_t *)cmd;
    uint32_t * data1 = (uint32_t *)data;

    //add cs L
    GPIO_WriteIO(cfg->cs,0);

    HAL_GPIO_I2C_DELAY(DURATION_LOW);
    for(i=24; (i>=16)&&(i<=24); i--)
    {
        GPIO_WriteIO(cfg->clk,0); /* low */
        HAL_GPIO_I2C_DELAY(DURATION_LOW);
        GPIO_WriteIO(cfg->tx,((*cmd1>>i)&0x01));
        HAL_GPIO_I2C_DELAY(DURATION_LOW/2);
        GPIO_WriteIO(cfg->clk, 1); /* high */
        HAL_GPIO_I2C_DELAY(DURATION_HIGH);
    }

    for(i=15; (i>=0)&&(i<=15); i--)
    {
        GPIO_WriteIO(cfg->clk,0); /* low */
        HAL_GPIO_I2C_DELAY(DURATION_LOW);
        GPIO_WriteIO(cfg->tx,((*cmd1>>i)&0x01));
        HAL_GPIO_I2C_DELAY(DURATION_LOW/2);
        GPIO_WriteIO(cfg->clk, 1); /* high */
        HAL_GPIO_I2C_DELAY(DURATION_HIGH/2);
        dataCache |= (GPIO_ReadIO(cfg->rx )<<i);
        HAL_GPIO_I2C_DELAY(DURATION_HIGH/2);
    }
    GPIO_WriteIO(cfg->clk,0); /* low */
    HAL_GPIO_I2C_DELAY(DURATION_LOW);

    //add cs H
    GPIO_WriteIO(cfg->cs,1);
    *data1 = dataCache;
    return 0;
}

int BOOT_TEXT_FLASH_LOC capsensor_spi_init(void)
{
#if defined(CAPSENSOR_HAL_SPI)
    hal_iomux_set_sens_spi();
    capsensorif_spi_open();
#ifdef CHIP_SUBSYS_SENS
    g_capsensor_trans_cfg.hal_rx_handler = hal_spi_recv;
    g_capsensor_trans_cfg.hal_tx_handler = hal_spi_send;
#else
    g_capsensor_trans_cfg.hal_rx_handler = hal_spilcd_recv;
    g_capsensor_trans_cfg.hal_tx_handler = hal_spilcd_send;
#endif
#elif defined(CAPSENSOR_GPIO_SPI)
    capsensor_gpio_capspi_initialize();
    g_capsensor_trans_cfg.hal_rx_handler = capsensor_gpio_capspi_recv;
    g_capsensor_trans_cfg.hal_tx_handler = capsensor_gpio_capspi_send;
#endif
    return 0;
}

static uint16_t capsense_sar[7] = {0};
static uint16_t ptr_reg_value = 0;
static uint16_t addr_0x80_value = 0;

void capsensor_hw_sar_switch_sw_sar_control(uint8_t chnum)
{
    uint16_t value = 0;
    for(int i = 0; i < chnum; i++) {
        capsensorif_reg_read(CAP_REG_2C + i, &value);
        capsensorif_reg_write(CAP_REG_24 + i, value);
        capsense_sar[i] = value;
    }
    capsensorif_reg_read(CAP_REG_03, &value);
    value |= CDC_SAR_P_BIT_IN_DR;
    capsensorif_reg_write(CAP_REG_03, value);
}

static float formula_convert_sar_vtoc(uint32_t sar_val)
{
    float sar_value = 0;

    sar_value += ((sar_val>>9&0x1)*39/10.0);
    sar_value += ((sar_val>>8&0x1)*39/10.0/2);
    sar_value += ((sar_val>>7&0x1)*39/10.0/4);
    sar_value += ((sar_val>>6&0x1)*39/10.0/4);
    sar_value += ((sar_val>>5&0x1)*39/10.0/8);
    sar_value += ((sar_val>>4&0x1)*39/10.0/16);
    sar_value += ((sar_val>>3&0x1)*39/10.0/32);
    sar_value += ((sar_val>>2&0x1)*39/10.0/32);
    sar_value += ((sar_val>>1&0x1)*39/10.0/64);
    sar_value += ((sar_val>>0&0x1)*39/10.0/128);
    return sar_value;
}

static uint32_t formula_convert_baseline(uint32_t baseline_val)
{
    uint32_t baseline_value = 0;
    baseline_value += ((baseline_val>>9&0x1)*64);
    baseline_value += ((baseline_val>>8&0x1)*32);
    baseline_value += ((baseline_val>>7&0x1)*16);
    baseline_value += ((baseline_val>>5&0x1)*8);
    baseline_value += ((baseline_val>>4&0x1)*4);
    baseline_value += ((baseline_val>>3&0x1)*2);
    baseline_value += ((baseline_val>>1&0x1)*1);
    return baseline_value;
}

static uint32_t convert_recovery_baseline(uint32_t baseline_reg, uint32_t baseline_val)
{
    uint32_t baseline_value = 0;
    baseline_value += ((baseline_val>>6&0x1)*512);
    baseline_value += ((baseline_val>>5&0x1)*256);
    baseline_value += ((baseline_val>>4&0x1)*128);
    baseline_value += ((baseline_reg>>6&0x1)*64);
    baseline_value += ((baseline_val>>3&0x1)*32);
    baseline_value += ((baseline_val>>2&0x1)*16);
    baseline_value += ((baseline_val>>1&0x1)*8);
    baseline_value += ((baseline_reg>>2&0x1)*4);
    baseline_value += ((baseline_val>>0&0x1)*2);
    baseline_value += ((baseline_reg>>0&0x1)*1);
    return baseline_value;
}

void capsensor_sw_sar_ctrl_baseline_calibrate(uint8_t chnum)
{
    uint16_t value = 0;
    uint16_t baseline_reg_value = 0;
    float sar_value = 0;
    uint32_t baseline_value_before = 0;
    uint32_t baseline_value_after = 0;
    for (int k = 0; k < chnum; k++) {
        value = capsense_sar[k];
        sar_value = formula_convert_sar_vtoc(value);
        capsensorif_reg_read(CAP_REG_14 + k, &baseline_reg_value);
        if (sar_value > 7 ) {
            baseline_value_before = formula_convert_baseline(baseline_reg_value);
            baseline_value_before += 1;
            baseline_value_after = convert_recovery_baseline(baseline_reg_value, baseline_value_before);
            capsensorif_reg_write(CAP_REG_0C + k, baseline_value_after);
        }
        else if (sar_value < 1 ) {
            baseline_value_before = formula_convert_baseline(baseline_reg_value);
            baseline_value_before -= 1;
            baseline_value_after = convert_recovery_baseline(baseline_reg_value, baseline_value_before);
            capsensorif_reg_write(CAP_REG_0C + k, baseline_value_after);
        }
        else {
            capsensorif_reg_write(CAP_REG_0C + k, baseline_reg_value);
            baseline_value_after = baseline_reg_value;
        }
        sar_value = 0;
    }
    capsensorif_reg_read(CAP_REG_03, &value);
    value |= CDC_BASELINE_P_BIT_IN_DR;
    capsensorif_reg_write(CAP_REG_03, value);
}

void capsensor_setup_cfg(struct CAPSENSOR_CFG_T * cap_cfg)
{
    uint16_t value = 0;
    capsensor_spi_init();

    capsensorif_reg_write(CAP_REG_3D,0x0084);
    capsensorif_reg_write(CAP_REG_55,0x0002); //ch_select
    capsensorif_reg_write(CAP_REG_56,0x0004);
    capsensorif_reg_write(CAP_REG_57,0x0001);
    capsensorif_reg_write(CAP_REG_58,0x0006);
    capsensorif_reg_write(CAP_REG_59,0x0003);
    capsensorif_reg_write(CAP_REG_5A,0x0007);
    capsensorif_reg_write(CAP_REG_5B,0x0007);
    capsensorif_reg_write(CAP_REG_5C,0x0007);

    capsensorif_reg_read(CAP_REG_02, &value); //0xff40
    value |= CDC_RSTB | POWER_MODE_REG | POWER_MODE_DR;
    value = SET_BITFIELD(value, OPERATION_MODE, 0x2);
    value = SET_BITFIELD(value, CDC_DLATCH_IBSEL, 0xf);
    value = SET_BITFIELD(value, ACTIVE_CH_NUM, cap_cfg->ch_num); //ch_num-1
    capsensorif_reg_write(CAP_REG_02, value); //ch number [6~4]    0:1ch  ~ 7:8ch   bit7~8:operation mode(c300) (00:sar-per sdm-per(c200),10:sar-once sdm-per(c300))

    capsensorif_reg_write(CAP_REG_45,0x02c0);
    capsensorif_reg_write(CAP_REG_46,0xfd26);
    capsensorif_reg_write(CAP_REG_47,0x036c);
    capsensorif_reg_write(CAP_REG_48,0x22d1);
    capsensorif_reg_write(CAP_REG_49,0x3939);
    capsensorif_reg_write(CAP_REG_4A,0x22d1);
    capsensorif_reg_write(CAP_REG_4B,0x036c);
    capsensorif_reg_write(CAP_REG_4C,0xfd26);
    capsensorif_reg_write(CAP_REG_4F,0x2ad7); //dither_byp, reserve<3:2>=3/2/1/0

    capsensorif_reg_read(CAP_REG_3E, &value); //0x1205
    value = SET_BITFIELD(value, CHIP_ADDR_I2C, 0x12);
    value = SET_BITFIELD(value, FIFO_DATA_NUM_TH, (cap_cfg->ch_num+1) * cap_cfg->conversion_num); //fifo_num:ch_num * repnum
    capsensorif_reg_write(CAP_REG_3E, value);

    capsensorif_reg_write(CAP_REG_80,0x0001); //fifo target en --ch message
    capsensorif_reg_write(CAP_REG_7F,0x0007); //  11bits-[1] low power(average)(0102) ,[0] original put  (0902)
    capsensorif_reg_write(CAP_REG_04,0x0808); //  sdm sample_timer   //8~15bit:ch0   0-7bit:ch1
    capsensorif_reg_write(CAP_REG_05,0x0808); //  sdm sample_timer   //8~15bit:ch2   0-7bit:ch3
    capsensorif_reg_write(CAP_REG_06,0x0808); //  sdm sample_timer   //8~15bit:ch4   0-7bit:ch5
    capsensorif_reg_write(CAP_REG_07,0x0808); //  sdm sample_timer   //8~15bit:ch6   0-7bit:ch7

    capsensorif_reg_write(CAP_REG_01,0xf000);
    hal_sys_timer_delay(MS_TO_TICKS(50));
    capsensorif_reg_read(CAP_REG_01, &value); //0xf001
    value |= FSM_EN;
    capsensorif_reg_write(CAP_REG_01, value);

    osDelay((cap_cfg->ch_num+1)*3); //one channel 3ms
}

static int get_sample(struct capsensor_sample_data *sample, int i, int queue)
{
    uint32_t sdm_low;
    uint32_t sdm_high;
    uint16_t value = 0;
    uint16_t mem_addr_reg = 0;

    mem_addr_reg = ((ptr_reg_value&0x7f)-(i+1))&0x7f;
    mem_addr_reg = mem_addr_reg << 6;
    value = addr_0x80_value | mem_addr_reg;
    capsensorif_reg_write(CAP_REG_80, value);

    capsensorif_reg_read(CAP_REG_63, &value);
    sample->value = queue;

    capsensorif_reg_read(CAP_REG_43, &value);
    sdm_high = value&(~0xfff0);         //sdm_hifh
    capsensorif_reg_read(CAP_REG_44, &value);
    sdm_low = (value >> 3) & 0x1fff;        //sdm_low
    sample->sdm = (sdm_high<<13) | sdm_low; //sdm(high,low)
    sample->ch = value&(~0xfff8);           //channel

    return 0;
}

static int stop_hw_wr_start_sw_rd(void)
{
    capsensorif_reg_write(CAP_REG_54,0x0010);
    capsensorif_reg_write(CAP_REG_80,0x0021);

    capsensorif_reg_read(CAP_REG_82, &ptr_reg_value);
    addr_0x80_value = 0x0021;
    return 0;
}

static int stop_sw_rd_start_hw_wr(void)
{
    capsensorif_reg_write(CAP_REG_54,0x0000);
    capsensorif_reg_write(CAP_REG_80,0x0001);
    return 0;
}

void select_sort_sample_data(struct capsensor_sample_data *sample, int chnum)
{
    uint32_t swap;
    for (int i = 0; i < chnum; i++)
    {
        for(int j = i+1 ; j < chnum; j++)
        {
                if(sample[j].ch < sample[i].ch)
                {
                    swap = sample[i].ch;
                    sample[i].ch = sample[j].ch;
                    sample[j].ch = swap;

                    swap = sample[i].value;
                    sample[i].value = sample[j].value;
                    sample[j].value = swap;

                    swap = sample[i].sdm;
                    sample[i].sdm = sample[j].sdm;
                    sample[j].sdm = swap;
                }
        }
        sample[i].sar = capsense_sar[sample[i].ch];
    }
}

void count_sar_value(struct capsensor_sample_data *sample_value)
{
    float sar_value = 0;

    sar_value = formula_convert_sar_vtoc(sample_value->sar);
    sample_value->sar_int = (int)sar_value;
    sample_value->sar_float = (int)((sar_value-(float)(sample_value->sar_int))*1000000);
}

void count_sdm_value(struct capsensor_sample_data *sample_value)
{
    float sdm_value = 0;

    sdm_value += ((sample_value->sdm)/131071.0*2);  //131072
    sample_value->sdm_int = (int)sdm_value;
    sample_value->sdm_float = (int)((sdm_value-(float)(sample_value->sdm_int))*1000000);
}

void count_sar_sdm_value(struct capsensor_sample_data *sample_value)
{
    float sar_value = 0;
    float sdm_value = 0;

    sar_value = formula_convert_sar_vtoc(sample_value->sar);
    sdm_value += ((sample_value->sdm)/131071.0*2);  //131072
    sample_value->sar_sdm_int = (int)(sar_value + sdm_value);
    sample_value->sar_sdm_float = (int)((sar_value + sdm_value-(float)(sample_value->sar_sdm_int))*1000000);
}

void calculate_sample_data(struct capsensor_sample_data *sample, uint8_t cap_num) //calculate V->C
{
    for(int data = 0; data < cap_num; data++)
    {
        count_sar_value(&sample[data]);
        count_sdm_value(&sample[data]);
        count_sar_sdm_value(&sample[data]);
    }
}

void capsensor_get_raw_data(struct capsensor_sample_data *sample, int num)
{
    stop_hw_wr_start_sw_rd();
    for(int i= 0; i < num; i++){
        get_sample(&sample[i], num-i-1, i);
    }
    stop_sw_rd_start_hw_wr();

    select_sort_sample_data(sample, num);
#if 0
    calculate_sample_data(sample, num);
    for (int k = 0; k < num; k++)
    {
        TRACE(0 ,"cap_data:%d\t%x\t%d.%06d\t%x\t%d.%06d\t%d.%06d", sample[k].ch, sample[k].sar,
            sample[k].sar_int, sample[k].sar_float,
            sample[k].sdm, sample[k].sdm_int, sample[k].sdm_float,
            sample[k].sar_sdm_int, sample[k].sar_sdm_float);
    }
#endif
}

