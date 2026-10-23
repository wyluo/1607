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

#include "hal_psc.h"
#include "hal_timer.h"
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(capsensor_spi)
#include CHIP_SPECIFIC_HDR(reg_capsensor)
#include "capsensor_driver.h"
#include "pmu.h"
#include <stdlib.h>
#include <string.h>

#define BASELINE_PF_ADJUST                  1.5f
#define SDM_2PF                             2.0f
#define SDM_5PF                             5.0f
#define SDM_ADD                             3.0f
#define SDM_PF_ADD_BASELINE_TH              6.5f
#define SDM_PF_REDUCE_BASELINE_TH           1.5f
#define SDM_PF_FULL_SCALE                   8.0f
#define SDM_PF_MIN                          0.0f
#define SDM_VAL_FULL_SCALE                  1048575.0f
#define BASELINE_WEIGHT_MIN_VAL             0.375f

struct SDM_THRESHOLD_T
{
    float sdm_c_dac_down;
    float sdm_c_dac_up;
};

static const struct SDM_THRESHOLD_T sdm_threshold_table[] =
{
    {SDM_PF_ADD_BASELINE_TH + SDM_ADD, SDM_PF_FULL_SCALE + SDM_ADD},
    {SDM_PF_MIN + SDM_ADD, SDM_PF_REDUCE_BASELINE_TH + SDM_ADD},
};

enum CAPSENSOR_STATE_T
{
    CAPSENSOR_STATE_NO_ADJUST = 0,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE,
    CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE,
};

static uint8_t baseline_add_flag[8] =
{
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
};

static uint8_t baseline_reduce_flag[8] =
{
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
    CAPSENSOR_STATE_ADJUST_BASELINE,
};

enum CAPSENSOR_CALIB_BASELINE_T
{
    CAPSENSOR_STATE_NO_CALIB = 0,
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_REDUCE_BASELINE,
    CAPSENSOR_STATE_CALIB_ADD_BASELINE_DONE,
    CAPSENSOR_STATE_CALIB_REDUCE_BASELINE_DONE,
};

static struct BASELINE_CALIB_POSITION_T baseline_calib_position_table[8 * 3] = {0};

static uint8_t baseline_calib_flag[8] =
{
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_ADD_BASELINE,
    CAPSENSOR_STATE_ADD_BASELINE,
};

static bool baseline_position_calibration_enabled = false;
static int frame_count[8] = {0};
static bool baseline_dr_flag = false;
static uint16_t cap_read_count = 0;

static CAPSENSOR_RAW_DATA_PROCESS_CALLBACK raw_data_process_callback = NULL;

static CAPSENSOR_BASELINE_ADJUST_CALLBACK baseline_adjust_callback = NULL;

void capsensor_register_raw_data_process_callback(CAPSENSOR_RAW_DATA_PROCESS_CALLBACK callback)
{
    raw_data_process_callback = callback;
}

void capsensor_set_baseline_adjust_callback(CAPSENSOR_BASELINE_ADJUST_CALLBACK cb)
{
    baseline_adjust_callback = cb;
}

void capsensor_set_baseline_dr_flag(bool m_baseline_dr_flag)
{
    baseline_dr_flag = m_baseline_dr_flag;
    cap_read_count = 0;
}

void capsensor_set_baseline_position_calibration_enabled(bool m_baseline_position_calibration_enabled)
{
    baseline_position_calibration_enabled = m_baseline_position_calibration_enabled;
}

void capsensor_get_baseline_calib_table_info(uint32_t *table_bytes, uint32_t *entry_count)
{
    if (table_bytes) {
        *table_bytes = sizeof(baseline_calib_position_table);
    }

    if (entry_count) {
        *entry_count = sizeof(baseline_calib_position_table) /
                       sizeof(baseline_calib_position_table[0]);
    }
}

void capsensor_get_baseline_calib_table(struct BASELINE_CALIB_POSITION_T *table, uint32_t table_bytes)
{
    uint32_t lock;

    ASSERT(table != NULL, "table is NULL");
    ASSERT(table_bytes >= sizeof(baseline_calib_position_table),
           "table_bytes (%u) < required (%u)",
           table_bytes, (uint32_t)sizeof(baseline_calib_position_table));

    lock = int_lock();
    memcpy(table, baseline_calib_position_table, sizeof(baseline_calib_position_table));
    int_unlock(lock);
}

/* Returns a pointer to the internal baseline calibration table.
 * The caller must hold the appropriate lock while accessing the table.
 */
struct BASELINE_CALIB_POSITION_T *capsensor_get_baseline_calib_table_ptr(void)
{
    return baseline_calib_position_table;
}

void capsensor_set_baseline_calib_table(const struct BASELINE_CALIB_POSITION_T *table, uint32_t table_bytes)
{
    uint32_t lock;

    ASSERT(table != NULL, "table is NULL");
    ASSERT(table_bytes >= sizeof(baseline_calib_position_table),
           "table_bytes (%u) < required (%u)",
           table_bytes, (uint32_t)sizeof(baseline_calib_position_table));

    lock = int_lock();
    memcpy(baseline_calib_position_table, table, sizeof(baseline_calib_position_table));
    int_unlock(lock);
}

void capsensor_clear_baseline_calib_table(void)
{
    uint32_t lock;

    lock = int_lock();
    memset(baseline_calib_position_table, 0, sizeof(baseline_calib_position_table));
    int_unlock(lock);
}

static float formula_convert_baseline_vtoc(unsigned int baseline_reg)
{
    const float baseline_weight[] = {0.375, 0.75, 1.5, 3, 3, 6, 12, 24, 48, 66};
    int i = 0;
    float val = 0.0f;

    for (i = 0; i < ARRAY_SIZE(baseline_weight); i++) {
        if (baseline_reg & (1 << i)) {
            val += baseline_weight[i];
        }
    }

    return val;
}

static unsigned int formula_convert_baseline_ctov(float baseline_cap_val)
{
    const float baseline_weight[] = {0.375, 0.75, 1.5, 3, 3, 6, 12, 24, 48, 66};
    int i = 0;
    unsigned int reg_val = 0;

    for (i = ARRAY_SIZE(baseline_weight) - 1; i >= 0; i--) {
        if (baseline_cap_val >= baseline_weight[i]) {
            baseline_cap_val = baseline_cap_val - baseline_weight[i];
            reg_val |= (1 << i);
        }
    }

    return reg_val;
}

static float formula_convert_sdm_vtoc(uint32_t sdm_val)
{
    float sdm_value = 0;

    sdm_value = sdm_val / SDM_VAL_FULL_SCALE * SDM_PF_FULL_SCALE;

    return sdm_value;
}

#ifdef SENS_SPI_ARBITRATOR_ENABLE
// Min padding OSC cycles needed: BT=0 MCU=4
// When OSC=24M and SPI=6M, min padding SPI cycles is BT=0 MCU=1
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

static enum PMU_CHIP_TYPE_T BOOT_BSS_LOC pmu_type;
static uint8_t BOOT_BSS_LOC sens_cs;
static const struct HAL_SPI_CFG_T spi_cfg = {
    .clk_delay_half = false,
    .clk_polarity = false,
    .slave = false,
    .dma_rx = false,
    .dma_tx = false,
    .rx_sep_line = true,
    .cs = 0,
    .rate = 6000000,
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

int BOOT_TEXT_FLASH_LOC capsensorif_open(void)
{
    int ret;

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

int BOOT_TEXT_FLASH_LOC capsenseif_close(void)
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
    .clk = HAL_IOMUX_PIN_P5_2,
    .cs = HAL_IOMUX_PIN_P5_3,
    .tx = HAL_IOMUX_PIN_P5_7,
    .rx = HAL_IOMUX_PIN_P5_6,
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

int gpio_capspi_send(const void *data, uint32_t len) /* return 0 --> ack */
{
    int32_t i;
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

int gpio_capspi_recv(const void *cmd, void *data, uint32_t len) /* return 0 --> ack */
{
    int32_t i;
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
#ifdef CHIP_SUBSYS_SENS
    hal_iomux_set_sens_spi();
    g_capsensor_trans_cfg.hal_rx_handler = hal_spi_recv;
    g_capsensor_trans_cfg.hal_tx_handler = hal_spi_send;
#else
    hal_iomux_set_bth_spi_capsensor();
    g_capsensor_trans_cfg.hal_rx_handler = hal_spilcd_recv;
    g_capsensor_trans_cfg.hal_tx_handler = hal_spilcd_send;
#endif
    capsensorif_open();
#elif defined(CAPSENSOR_GPIO_SPI)
    capsensor_gpio_capspi_initialize();
    g_capsensor_trans_cfg.hal_rx_handler = gpio_capspi_recv;
    g_capsensor_trans_cfg.hal_tx_handler = gpio_capspi_send;
#endif
    return 0;
}

static void capsensor_sw_control_baseline_en(void)
{
    uint16_t value;
    for (int i = 0; i < 8; i++)
    {
        capsensorif_reg_read(CAP_REG_0C + i, &value);
        value |= CDC_BASELINE_P_BIT_IN_CH0_DR;
        capsensorif_reg_write(CAP_REG_0C + i, value);
    }

    capsensorif_reg_read(CAP_REG_3D, &value);
    value |= CDC_BASELINE_N_BIT_IN_CH0_DR | CDC_BASELINE_N_BIT_IN_CH1_DR | CDC_BASELINE_N_BIT_IN_CH2_DR | CDC_BASELINE_N_BIT_IN_CH3_DR
        | CDC_BASELINE_N_BIT_IN_CH4_DR | CDC_BASELINE_N_BIT_IN_CH5_DR | CDC_BASELINE_N_BIT_IN_CH6_DR | CDC_BASELINE_N_BIT_IN_CH7_DR;
    capsensorif_reg_write(CAP_REG_3D, value);
}

void capsensor_baseline_reg_read(uint32_t* baseline_value_p, uint32_t* baseline_value_n)
{
    uint16_t baseline_val[8] = {0};

    for (int i = 0; i < 8; i++)
    {
        capsensorif_reg_read(CAP_REG_14 + i, &baseline_val[i]);
        // TRACE(0, "baseline[%d]:%x", i, baseline_val[i]);

        baseline_value_p[i] = baseline_val[i];
    }

    baseline_value_n[0] = baseline_val[1] << 8 | baseline_val[0];
    baseline_value_n[1] = baseline_val[3] << 8 | baseline_val[2];
    baseline_value_n[2] = baseline_val[5] << 8 | baseline_val[4];
    baseline_value_n[3] = baseline_val[7] << 8 | baseline_val[6];
}

void capsensor_baseline_dr(uint32_t* baseline_value_p, uint32_t* baseline_value_n)
{
    for (int i = 0; i < 8; i++)
    {
        capsensorif_reg_write(CAP_REG_0C + i, baseline_value_p[i]);
    }

    capsensorif_reg_write(CAP_REG_1C, baseline_value_n[0]);
    capsensorif_reg_write(CAP_REG_1D, baseline_value_n[1]);
    capsensorif_reg_write(CAP_REG_1E, baseline_value_n[2]);
    capsensorif_reg_write(CAP_REG_1F, baseline_value_n[3]);

    capsensor_sw_control_baseline_en();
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

void capsensor_fp_mode_int(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_88, &value);
    value &= ~(FP_MODE_RD_INT_MASK);//fp_mode_rd_int_mask
    capsensorif_reg_write(CAP_REG_88, value);

    capsensorif_reg_read(CAP_REG_87, &value);
    value |= FP_MODE_RD_INT_RAW_EN_REG;//fp_mode_rd_int_raw_en_reg
    capsensorif_reg_write(CAP_REG_87, value);
}

void capsensor_press_int(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_88, &value);
    value &= ~(PRESS_INT_MASK);//press_int_mask
    capsensorif_reg_write(CAP_REG_88, value);

    capsensorif_reg_read(CAP_REG_87, &value);
    value |= PRESS_INT_EN_REG;//press_int_en_reg
    capsensorif_reg_write(CAP_REG_87, value);

    capsensorif_reg_read(CAP_REG_02, &value);
    value |= POWER_MODE_REG; //power_mode_reg
    capsensorif_reg_write(CAP_REG_02, value);

    capsensorif_reg_write(CAP_REG_93, 0xFFFF); //threshold_value_ch0
    capsensorif_reg_write(CAP_REG_94, 0xFFFF); //threshold_value_ch1
    capsensorif_reg_write(CAP_REG_95, 0xFFFF); //threshold_value_ch2
    capsensorif_reg_write(CAP_REG_96, 0xFFFF); //threshold_value_ch3
    capsensorif_reg_write(CAP_REG_97, 0xFFFF); //threshold_value_ch4
}

static void capsensor_fifo_num_and_capture_config(uint8_t cap_ch_num, uint8_t cap_conversion_num, uint16_t cap_samp_fs)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_80, &value);
    value |= FIFO_DATA_SDM_ONLY; //fifo_data_sdm_only
    value &= ~(FIFO_TAG_EN); //fifo_tag_en
    capsensorif_reg_write(CAP_REG_80, value);

    capsensorif_reg_read(CAP_REG_02, &value);
    if(pmu_type == PMU_CHIP_TYPE_1813) {
        value |= CDC_RSTB;
    }
    value = SET_BITFIELD(value, ACTIVE_CH_NUM, cap_ch_num); //active_ch_num
    capsensorif_reg_write(CAP_REG_02, value);

    capsensorif_reg_read(CAP_REG_3E, &value);
    value = SET_BITFIELD(value, FIFO_DATA_NUM_TH, (cap_ch_num+1)*cap_conversion_num); //fifo_data_num_th
    capsensorif_reg_write(CAP_REG_3E, value);

    capsensorif_reg_read(CAP_REG_3C, &value);
    value = SET_BITFIELD(value, LP_SLEEP_TIME, (cap_samp_fs*33)); //sleep time 10ms 0x14D  , 20ms 0x29A, 50ms 0x681
    capsensorif_reg_write(CAP_REG_3C, value);
}

static void capsensor_ch_map_config(uint8_t chan_num, uint8_t cap_ch_map)
{
    uint16_t value = 0;
    uint8_t ch_map[8]={0};

    for(uint8_t i=0,j=0; i<8; i++) {
        if(cap_ch_map & (1<<i)) {
            ch_map[j++] = i;
            if(j >= (chan_num+1))
                break;
        }
    }

    capsensorif_reg_read(CAP_REG_55, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_0, ch_map[0]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_1, ch_map[1]);
    capsensorif_reg_write(CAP_REG_55, value);
    capsensorif_reg_read(CAP_REG_56, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_2, ch_map[2]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_3, ch_map[3]);
    capsensorif_reg_write(CAP_REG_56, value);
    capsensorif_reg_read(CAP_REG_57, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_4, ch_map[4]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_5, ch_map[5]);
    capsensorif_reg_write(CAP_REG_57, value);
    capsensorif_reg_read(CAP_REG_58, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_6, ch_map[6]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_7, ch_map[7]);
    capsensorif_reg_write(CAP_REG_58, value);
}

static void capsensor_down_sel_and_cin_config(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_60, &value);
    value = SET_BITFIELD(value, DOWN_SEL_CH0, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH1, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH2, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH3, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH4, 0x0);
    capsensorif_reg_write(CAP_REG_60, value);
    capsensorif_reg_read(CAP_REG_61, &value);
    value = SET_BITFIELD(value, DOWN_SEL_CH5, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH6, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH7, 0x0);
    capsensorif_reg_write(CAP_REG_61, value);

    capsensorif_reg_read(CAP_REG_66, &value);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH0_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH1_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH2_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH3_REG, 0x1);
    capsensorif_reg_write(CAP_REG_66, value);

    capsensorif_reg_read(CAP_REG_67, &value);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH4_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH5_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH6_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH7_REG, 0x1);
    capsensorif_reg_write(CAP_REG_67, value);
}

static void capsensor_fir_filter_and_smaple_point_config(void)
{
    uint16_t value = 0;

    value = (ADC_HBF1_BYPASS_CH0 |
             ADC_HBF1_BYPASS_CH1 |
             ADC_HBF1_BYPASS_CH2 |
             ADC_HBF1_BYPASS_CH3 |
             ADC_HBF1_BYPASS_CH4 |
             ADC_HBF1_BYPASS_CH5 |
             ADC_HBF1_BYPASS_CH6 |
             ADC_HBF1_BYPASS_CH7);
    capsensorif_reg_write(CAP_REG_5F, value);

    capsensorif_reg_read(CAP_REG_04, &value);
    value = SET_BITFIELD(value, CH_IDX_0_SAMPLE_POINT, 0xa);
    value = SET_BITFIELD(value, CH_IDX_1_SAMPLE_POINT, 0xa);
    capsensorif_reg_write(CAP_REG_04, value);
    capsensorif_reg_read(CAP_REG_05, &value);
    value = SET_BITFIELD(value, CH_IDX_2_SAMPLE_POINT, 0xa);
    value = SET_BITFIELD(value, CH_IDX_3_SAMPLE_POINT, 0xa);
    capsensorif_reg_write(CAP_REG_05, value);
    capsensorif_reg_read(CAP_REG_06, &value);
    value = SET_BITFIELD(value, CH_IDX_4_SAMPLE_POINT, 0xa);
    value = SET_BITFIELD(value, CH_IDX_5_SAMPLE_POINT, 0xa);
    capsensorif_reg_write(CAP_REG_06, value);
    capsensorif_reg_read(CAP_REG_07, &value);
    value = SET_BITFIELD(value, CH_IDX_6_SAMPLE_POINT, 0xa);
    value = SET_BITFIELD(value, CH_IDX_7_SAMPLE_POINT, 0xa);
    capsensorif_reg_write(CAP_REG_07, value);

    capsensorif_reg_read(CAP_REG_7F, &value);
    value = SET_BITFIELD(value, CH_SAMPLE_START, 0x9);
    capsensorif_reg_write(CAP_REG_7F, value);
}

static const uint16_t capsensor_cin_value_table[][3] =
{
    {0,  51,  0},   //0PF   < x <= 10PF,  10.125PF => 51
    {51, 320, 1},   //10PF  < x <= 60PF,  60PF => 320
    {320,691, 3},   //60PF  < x <= 100PF, 100.125PF => 691
    {691,800, 5},   //100PF < x <= 120PF, 120PF => 800
    {800,1023,7},   //120PF < x <= 160PF, 164.625PF =>1023
};

static void capsensor_cap_ch_cin_write(void)
{
    uint16_t value = 0;
    uint16_t baseline_val[8] = {0};

    for (int i = 0; i < 8; i++)
    {
        capsensorif_reg_read(CAP_REG_0C + i, &value);
        if (value & (1<<10)) { //cdc_baseline_p_bit_in_ch0_dr
            baseline_val[i] = value&0x3FF;
        } else {
            capsensorif_reg_read(CAP_REG_14 + i, &baseline_val[i]);
        }

        // TRACE(0, "baseline[%d]:%x ", i, baseline_val[i]);
    }

    const uint16_t (*capsensor_cin_value_table_p)[3] = NULL;
    uint32_t tbl_size = 0;
    capsensor_cin_value_table_p = &capsensor_cin_value_table[0];
    tbl_size = sizeof(capsensor_cin_value_table)/sizeof(capsensor_cin_value_table[0]);

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[0] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH0_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[1] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH1_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[2] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH2_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[3] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH3_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[4] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH4_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_67, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[5] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH5_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_67, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[6] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH6_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_67, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if(baseline_val[7] <= capsensor_cin_value_table_p[j][1]) {
            capsensorif_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH7_REG, capsensor_cin_value_table_p[j][2]);
            capsensorif_reg_write(CAP_REG_67, value);
            break;
        }
    }
}

void capsensor_setup_cfg(struct CAPSENSOR_CFG_T * cap_cfg)
{
    uint16_t value = 0;

    pmu_type = pmu_get_chip_type();

    capsensor_spi_init();

    capsensorif_reg_read(CAP_REG_84, &value);
    value &= ~(PU_OSC_CAP_SENSOR_DR);//pu_osc_cap_sensor_dr
    capsensorif_reg_write(CAP_REG_84, value);

#ifdef CAPSENSOR_FP_MODE
    capsensor_fp_mode_int();
#elif CAPSENSOR_PRESS_INT
    capsensor_press_int();
#endif

    capsensor_fifo_num_and_capture_config(cap_cfg->ch_num, cap_cfg->conversion_num, cap_cfg->samp_fs);
    capsensor_ch_map_config(cap_cfg->ch_num, cap_cfg->ch_map);
    capsensor_down_sel_and_cin_config();
    capsensor_fir_filter_and_smaple_point_config();

    capsensorif_reg_read(CAP_REG_8B, &value);
    value = SET_BITFIELD(value, CDC_PD_IDLE_CHAN, cap_cfg->ch_map);
    capsensorif_reg_write(CAP_REG_8B, value);

    if(pmu_type == PMU_CHIP_TYPE_1813) {
        capsensorif_reg_read(CAP_REG_92, &value);
        value |= CDC_PU_LDO2;
        capsensorif_reg_write(CAP_REG_92, value);
    }

    capsensorif_reg_read(CAP_REG_01, &value);
    value |= CDC_PU_VREF0P7 | CDC_PU_LDO | CDC_PU_CDC_REG;
    capsensorif_reg_write(CAP_REG_01, value);
    hal_sys_timer_delay(MS_TO_TICKS(50));
    value |= FSM_EN;
    value |= CDC_SAR_P_MODE_DR;
    value &= ~CDC_SAR_P_MODE_REG;
    capsensorif_reg_write(CAP_REG_01, value);

    hal_sys_timer_delay(US_TO_TICKS(17*(cap_cfg->ch_num+1))); // one ch:1/591K * 10 = 16.9us
    capsensor_cap_ch_cin_write();
    capsensorif_reg_read(CAP_REG_01, &value);
    value &= ~CDC_SAR_P_MODE_DR;
    capsensorif_reg_write(CAP_REG_01, value);
}

int get_sample(struct capsensor_sample_data *sample, int i)
{
    uint32_t sdm_low;
    uint32_t sdm_high;
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_63, &value);
    capsensorif_reg_read(CAP_REG_43, &value);
    sample[i].ch = value & (~0xfff8); //0x43 [2:0]  ch_count
    sdm_low = (value>>4)&0x0F; //0x43 [7:4]  sdm[3:0]
    capsensorif_reg_read(CAP_REG_44, &value);
    sdm_high = value; //0x44 [15:0] sdm[19:4]
    sample[i].sdm = (sdm_high<<4) | sdm_low; //sdm(high,low)

    return 0;
}

int stop_hw_wr_start_sw_rd(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_54, &value);
    value |= FIFO_CLK_DR | FIFO_RD_DIRECTION_REG; //fifo_clk_dr
    value &= ~FIFO_RD_CLK_DR; //fifo_rd_clk_dr , fifo_rd_direction_reg:0 add,1 reduce
    capsensorif_reg_write(CAP_REG_54, value);

    return 0;
}

int stop_sw_rd_start_hw_wr(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_54, &value);
    value &= ~(FIFO_CLK_DR| FIFO_RD_START_REG);
    capsensorif_reg_write(CAP_REG_54, value);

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

                    swap = sample[i].sdm;
                    sample[i].sdm = sample[j].sdm;
                    sample[j].sdm = swap;
                }
        }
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

    sdm_value += ((sample_value->sdm)/1048575.0*8.0);  //20bit sdm/1048575.0 = (0-1)pf
    sample_value->sdm_int = (int)sdm_value;
    sample_value->sdm_float = (int)((sdm_value-(float)(sample_value->sdm_int))*1000000);
}

void count_sar_sdm_value(struct capsensor_sample_data *sample_value)
{
    float sar_value = 0;
    float sdm_value = 0;

    sar_value = formula_convert_sar_vtoc(sample_value->sar);
    sdm_value += ((sample_value->sdm)/1048575.0*8.0);  //20bit sdm/1048575.0 = (0-1)pf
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


static unsigned int baseline_calib_conv_reg2val(unsigned int baseline_reg)
{
    const unsigned int baseline_weight[] = {1, 2, 4, 8, 8, 16, 32, 64, 128, 256};
    int i = 0;
    unsigned int val = 0;

    for (i = 0; i < ARRAY_SIZE(baseline_weight); i++) {
        if (baseline_reg & (1 << i)) {
            val += baseline_weight[i];
        }
    }
    return val;
}

static unsigned int baseline_calib_conv_val2reg(unsigned int baseline_val)
{
    const unsigned int baseline_weight[] = {1, 2, 4, 8, 8, 16, 32, 64, 128, 256};
    int i = 0;
    unsigned int reg_val = 0;

    for (i = ARRAY_SIZE(baseline_weight) - 1; i >= 0; i--) {
        if (baseline_val >= baseline_weight[i]) {
            baseline_val = baseline_val - baseline_weight[i];
            reg_val |= (1 << i);
        }
    }
    return reg_val;
}

static void capsensor_sdm_calculate_compensate(struct capsensor_sample_data *sample, uint8_t cap_ch, enum CAPSENSOR_CALIB_BASELINE_T state)
{
    uint16_t value = 0;
    uint16_t baseline_val = 0;
    uint16_t table_index = 0;
    float sdm_compensate_val = 0.0f;

    cap_reg_read(CAP_REG_0C + cap_ch, &value);
    baseline_val = value & 0x3FF;

    if (state == CAPSENSOR_STATE_CALIB_ADD_BASELINE_DONE) {
        table_index = cap_ch * 3;
    } else if (state == CAPSENSOR_STATE_CALIB_REDUCE_BASELINE_DONE) {
        table_index = cap_ch * 3 + 2;
    }

    baseline_calib_position_table[table_index].baseline_c_dac = formula_convert_baseline_vtoc(baseline_val);
    baseline_calib_position_table[table_index].sdm_c_dac = formula_convert_sdm_vtoc(sample[cap_ch].sdm);
    sdm_compensate_val = (baseline_calib_position_table[cap_ch * 3 + 1].baseline_c_dac + baseline_calib_position_table[cap_ch * 3 + 1].sdm_c_dac) - (baseline_calib_position_table[table_index].baseline_c_dac + baseline_calib_position_table[table_index].sdm_c_dac);

    baseline_calib_position_table[table_index].sdm_compensate_value += (int32_t)(sdm_compensate_val * SDM_VAL_FULL_SCALE / SDM_PF_FULL_SCALE);
    if (frame_count[cap_ch] >= 10) {
        baseline_calib_position_table[table_index].sdm_compensate_value = (int32_t)(baseline_calib_position_table[table_index].sdm_compensate_value / frame_count[cap_ch]);
    }
}

static void capsensor_sdm_compensate(struct capsensor_sample_data *sample, uint8_t cap_ch, enum CAPSENSOR_STATE_T state)
{
    uint16_t table_index = 0;

    if (state == CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE) {
        table_index = cap_ch * 3;
        sample[cap_ch].sdm += (uint32_t)(BASELINE_PF_ADJUST * SDM_VAL_FULL_SCALE / SDM_PF_FULL_SCALE);
    } else if (state == CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE) {
        table_index = cap_ch * 3 + 2;
        if (sample[cap_ch].sdm >= (uint32_t)(BASELINE_PF_ADJUST * SDM_VAL_FULL_SCALE / SDM_PF_FULL_SCALE)) {
            sample[cap_ch].sdm -= (uint32_t)(BASELINE_PF_ADJUST * SDM_VAL_FULL_SCALE / SDM_PF_FULL_SCALE);
        } else {
            sample[cap_ch].sdm = 0;
        }
    }

    if (baseline_calib_position_table[table_index].sdm_compensate_value & (1U << 31)) {
        if (abs(sample[cap_ch].sdm) >= abs(baseline_calib_position_table[table_index].sdm_compensate_value)) {
            sample[cap_ch].sdm -= 0 - baseline_calib_position_table[table_index].sdm_compensate_value;
        } else {
            sample[cap_ch].sdm = 0;
        }
    } else {
        sample[cap_ch].sdm += baseline_calib_position_table[table_index].sdm_compensate_value;
    }
}

static void capsensor_add_sdm(uint32_t sdm_val, uint8_t cap_ch)
{
    uint16_t value = 0;
    uint16_t baseline_val = 0;
    uint16_t baseline_step = 0;
    uint16_t baseline_value_before = 0;
    uint16_t baseline_value_after = 0;
    bool baseline_highest_bit = false;
    enum CAPSENSOR_BASELINE_GEAR_T gear = CAPSENSOR_BASELINE_GEAR_MID;

    cap_reg_read(CAP_REG_0C + cap_ch, &value);
    if (value & CDC_BASELINE_P_BIT_IN_CH0_DR) {
        baseline_val = value & 0x3FF;
    } else {
        cap_reg_read(CAP_REG_14 + cap_ch, &baseline_val);
    }

    if (baseline_val & (1 << 9)) {
        baseline_highest_bit = true;
    }

    baseline_value_before = baseline_calib_conv_reg2val(baseline_val);
    baseline_step = BASELINE_PF_ADJUST / BASELINE_WEIGHT_MIN_VAL;
    if (baseline_value_before > baseline_step) {
        baseline_value_before -= baseline_step;
    } else {
        baseline_value_before = 1;
        TRACE(0, "Baseline too small, empty range!!!");
    }

    if (baseline_val == baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
        if (baseline_calib_position_table[cap_ch * 3 + 2].baseline_val == 0) {
            baseline_value_after = baseline_calib_conv_val2reg(baseline_value_before);
            if (baseline_highest_bit) {
                if ((baseline_value_after & (1 << 9)) == 0) {
                    float baseline_cap_val = formula_convert_baseline_vtoc(baseline_val);
                    baseline_cap_val -= BASELINE_PF_ADJUST;
                    baseline_value_after = formula_convert_baseline_ctov(baseline_cap_val);
                }
            }
            baseline_calib_position_table[cap_ch * 3 + 2].baseline_val = baseline_value_after;
        } else if (baseline_calib_position_table[cap_ch * 3 + 2].baseline_val < baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
            baseline_value_after = baseline_calib_position_table[cap_ch * 3 + 2].baseline_val;
        }
    } else if (baseline_val > baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
        baseline_value_after = baseline_calib_position_table[cap_ch * 3 + 1].baseline_val;
    }
    TRACE(0, "[%d] baseline_value_after:%x", cap_ch, baseline_value_after);
    float baseline_c_val = formula_convert_baseline_vtoc(baseline_value_after);
    int baseline1 = (int)baseline_c_val;
    int baseline2 = (int)((baseline_c_val - (float)(baseline1)) * 1000000);
    TRACE(0, "baseline_calib[%d] after C value:%d.%06dPF\n", cap_ch, baseline1, baseline2);

    cap_reg_write(CAP_REG_0C + cap_ch, baseline_value_after | CDC_BASELINE_P_BIT_IN_CH0_DR);
    if (baseline_adjust_callback) {
        if (baseline_value_after > baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
            gear = CAPSENSOR_BASELINE_GEAR_HIGH;
        } else if (baseline_value_after < baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
            gear = CAPSENSOR_BASELINE_GEAR_LOW;
        }
        baseline_adjust_callback(cap_ch, CAPSENSOR_BASELINE_DOWN, gear, baseline_value_after);
    }

    baseline_value_before = 0;
    baseline_value_after = 0;
}

static void capsensor_reduce_sdm(uint32_t sdm_val, uint8_t cap_ch)
{
    uint16_t value = 0;
    uint16_t baseline_val = 0;
    uint16_t baseline_step = 0;
    uint16_t baseline_value_before = 0;
    uint16_t baseline_value_after = 0;
    bool baseline_highest_bit = false;
    enum CAPSENSOR_BASELINE_GEAR_T gear = CAPSENSOR_BASELINE_GEAR_MID;

    cap_reg_read(CAP_REG_0C + cap_ch, &value);
    if (value & (1 << 10)) {
        baseline_val = value & 0x3FF;
    } else {
        cap_reg_read(CAP_REG_14 + cap_ch, &baseline_val);
    }
    if ((baseline_val & (1 << 9)) == 0) {
        baseline_highest_bit = true;
    }

    baseline_value_before = baseline_calib_conv_reg2val(baseline_val);
    baseline_step = BASELINE_PF_ADJUST / BASELINE_WEIGHT_MIN_VAL;
    if (baseline_value_before > 508) {
        baseline_value_before = 519;
        TRACE(0, "Baseline too big, full range!!!");
    } else {
        baseline_value_before += baseline_step;
    }

    if (baseline_val == baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
        if (baseline_calib_position_table[cap_ch * 3].baseline_val == 0) {
            baseline_value_after = baseline_calib_conv_val2reg(baseline_value_before);
            if (baseline_highest_bit) {
                if ((baseline_value_after & (1 << 9))) {
                    float baseline_cap_val = formula_convert_baseline_vtoc(baseline_val);
                    baseline_cap_val += BASELINE_PF_ADJUST;
                    baseline_value_after = formula_convert_baseline_ctov(baseline_cap_val);
                }
            }
            baseline_calib_position_table[cap_ch * 3].baseline_val = baseline_value_after;
        } else if (baseline_calib_position_table[cap_ch * 3].baseline_val > baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
            baseline_value_after = baseline_calib_position_table[cap_ch * 3].baseline_val;
        }
    } else if (baseline_val < baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
        baseline_value_after = baseline_calib_position_table[cap_ch * 3 + 1].baseline_val;
    }
    TRACE(0, "[%d] baseline_value_after:%x", cap_ch, baseline_value_after);
    float baseline_c_val = formula_convert_baseline_vtoc(baseline_value_after);
    int baseline1 = (int)baseline_c_val;
    int baseline2 = (int)((baseline_c_val - (float)(baseline1)) * 1000000);
    TRACE(0, "baseline_calib[%d] after C value:%d.%06dPF\n", cap_ch, baseline1, baseline2);

    cap_reg_write(CAP_REG_0C + cap_ch, baseline_value_after | CDC_BASELINE_P_BIT_IN_CH0_DR);
    if (baseline_adjust_callback) {
        if (baseline_value_after > baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
            gear = CAPSENSOR_BASELINE_GEAR_HIGH;
        } else if (baseline_value_after < baseline_calib_position_table[cap_ch * 3 + 1].baseline_val) {
            gear = CAPSENSOR_BASELINE_GEAR_LOW;
        }
        baseline_adjust_callback(cap_ch, CAPSENSOR_BASELINE_UP, gear, baseline_value_after);
    }

    baseline_value_before = 0;
    baseline_value_after = 0;
}

static void capsensor_sdm_adjust(struct capsensor_sample_data *capsensor_sample_buff, uint8_t cap_num)
{
    float sdm_c_dac[8] = {0.0f};

    for (int i = 0; i < cap_num; i++) {
        sdm_c_dac[i] = formula_convert_sdm_vtoc(capsensor_sample_buff[i].sdm);
    }

    for (int k = 0; k < 3; k++) {
        if (baseline_reduce_flag[k] == CAPSENSOR_STATE_NO_ADJUST) {
            capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
            sdm_c_dac[k] = formula_convert_sdm_vtoc(capsensor_sample_buff[k].sdm);
            if (sdm_c_dac[k] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[0].sdm_c_dac_up) {
                capsensor_reduce_sdm(capsensor_sample_buff[k].sdm, k);
                baseline_reduce_flag[k] = CAPSENSOR_STATE_ADJUST_BASELINE;
            }
        } else if (baseline_add_flag[k] == CAPSENSOR_STATE_NO_ADJUST) {
            capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
            sdm_c_dac[k] = formula_convert_sdm_vtoc(capsensor_sample_buff[k].sdm);
            if (sdm_c_dac[k] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[1].sdm_c_dac_up) {
                capsensor_add_sdm(capsensor_sample_buff[k].sdm, k);
                baseline_add_flag[k] = CAPSENSOR_STATE_ADJUST_BASELINE;
            }
        } else if (baseline_reduce_flag[k] == CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE) {
            capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
            baseline_reduce_flag[k] = CAPSENSOR_STATE_NO_ADJUST;
        } else if (baseline_add_flag[k] == CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE) {
            capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
            baseline_add_flag[k] = CAPSENSOR_STATE_NO_ADJUST;
        } else {
            if (sdm_c_dac[k] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[1].sdm_c_dac_up) {
                if (baseline_reduce_flag[k] == CAPSENSOR_STATE_ADJUST_BASELINE) {
                    capsensor_add_sdm(capsensor_sample_buff[k].sdm, k);
                    baseline_reduce_flag[k] = CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE;
                }
            } else if (sdm_c_dac[k] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[0].sdm_c_dac_up) {
                if (baseline_add_flag[k] == CAPSENSOR_STATE_ADJUST_BASELINE) {
                    capsensor_reduce_sdm(capsensor_sample_buff[k].sdm, k);
                    baseline_add_flag[k] = CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE;
                }
            }
        }
    }

    for (int k = 3; k < 5; k++) {
        if (k == 3) {
            if (baseline_reduce_flag[k] == CAPSENSOR_STATE_NO_ADJUST && baseline_reduce_flag[k + 3] == CAPSENSOR_STATE_NO_ADJUST) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 3, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                sdm_c_dac[k] = formula_convert_sdm_vtoc(capsensor_sample_buff[k].sdm);
                sdm_c_dac[k + 3] = formula_convert_sdm_vtoc(capsensor_sample_buff[k + 3].sdm);
                if ((sdm_c_dac[k] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[0].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 3] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k + 3] < sdm_threshold_table[0].sdm_c_dac_up)) {
                    capsensor_reduce_sdm(capsensor_sample_buff[k].sdm, k);
                    capsensor_reduce_sdm(capsensor_sample_buff[k + 3].sdm, k + 3);
                    baseline_reduce_flag[k] = CAPSENSOR_STATE_ADJUST_BASELINE;
                    baseline_reduce_flag[k + 3] = CAPSENSOR_STATE_ADJUST_BASELINE;
                }
            } else if (baseline_add_flag[k] == CAPSENSOR_STATE_NO_ADJUST && baseline_add_flag[k + 3] == CAPSENSOR_STATE_NO_ADJUST) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 3, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                sdm_c_dac[k] = formula_convert_sdm_vtoc(capsensor_sample_buff[k].sdm);
                sdm_c_dac[k + 3] = formula_convert_sdm_vtoc(capsensor_sample_buff[k + 3].sdm);
                if ((sdm_c_dac[k] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[1].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 3] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k + 3] < sdm_threshold_table[1].sdm_c_dac_up)) {
                    capsensor_add_sdm(capsensor_sample_buff[k].sdm, k);
                    capsensor_add_sdm(capsensor_sample_buff[k + 3].sdm, k + 3);
                    baseline_add_flag[k] = CAPSENSOR_STATE_ADJUST_BASELINE;
                    baseline_add_flag[k + 3] = CAPSENSOR_STATE_ADJUST_BASELINE;
                }
            } else if (baseline_reduce_flag[k] == CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE &&
                baseline_reduce_flag[k + 3] == CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 3, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                baseline_reduce_flag[k] = CAPSENSOR_STATE_NO_ADJUST;
                baseline_reduce_flag[k + 3] = CAPSENSOR_STATE_NO_ADJUST;
            } else if (baseline_add_flag[k] == CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE &&
                baseline_add_flag[k + 3] == CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 3, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                baseline_add_flag[k] = CAPSENSOR_STATE_NO_ADJUST;
                baseline_add_flag[k + 3] = CAPSENSOR_STATE_NO_ADJUST;
            } else {
                if ((sdm_c_dac[k] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[1].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 3] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k + 3] < sdm_threshold_table[1].sdm_c_dac_up)) {
                    if (baseline_reduce_flag[k] == CAPSENSOR_STATE_ADJUST_BASELINE && baseline_reduce_flag[k + 3] == CAPSENSOR_STATE_ADJUST_BASELINE) {
                        capsensor_add_sdm(capsensor_sample_buff[k].sdm, k);
                        capsensor_add_sdm(capsensor_sample_buff[k + 3].sdm, k + 3);
                        baseline_reduce_flag[k] = CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE;
                        baseline_reduce_flag[k+3] = CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE;
                    }
                } else if ((sdm_c_dac[k] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[0].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 3] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k + 3] < sdm_threshold_table[0].sdm_c_dac_up)) {
                    if (baseline_add_flag[k] == CAPSENSOR_STATE_ADJUST_BASELINE && baseline_add_flag[k + 3] == CAPSENSOR_STATE_ADJUST_BASELINE) {
                        capsensor_reduce_sdm(capsensor_sample_buff[k].sdm, k);
                        capsensor_reduce_sdm(capsensor_sample_buff[k + 3].sdm, k + 3);
                        baseline_add_flag[k] = CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE;
                        baseline_add_flag[k + 3] = CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE;
                    }
                }
            }
        }

        if (k == 4) {
            if (baseline_reduce_flag[k] == CAPSENSOR_STATE_NO_ADJUST && baseline_reduce_flag[k + 1] == CAPSENSOR_STATE_NO_ADJUST) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 1, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                sdm_c_dac[k] = formula_convert_sdm_vtoc(capsensor_sample_buff[k].sdm);
                sdm_c_dac[k + 1] = formula_convert_sdm_vtoc(capsensor_sample_buff[k + 1].sdm);
                if ((sdm_c_dac[k] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[0].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 1] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k + 1] < sdm_threshold_table[0].sdm_c_dac_up)) {
                    capsensor_reduce_sdm(capsensor_sample_buff[k].sdm, k);
                    capsensor_reduce_sdm(capsensor_sample_buff[k + 1].sdm, k + 1);
                    baseline_reduce_flag[k] = CAPSENSOR_STATE_ADJUST_BASELINE;
                    baseline_reduce_flag[k + 1] = CAPSENSOR_STATE_ADJUST_BASELINE;
                }
            } else if (baseline_add_flag[k] == CAPSENSOR_STATE_NO_ADJUST && baseline_add_flag[k + 1] == CAPSENSOR_STATE_NO_ADJUST) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 1, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                sdm_c_dac[k] = formula_convert_sdm_vtoc(capsensor_sample_buff[k].sdm);
                sdm_c_dac[k + 1] = formula_convert_sdm_vtoc(capsensor_sample_buff[k + 1].sdm);
                if ((sdm_c_dac[k] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[1].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 1] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k + 1] < sdm_threshold_table[1].sdm_c_dac_up)) {
                    capsensor_add_sdm(capsensor_sample_buff[k].sdm, k);
                    capsensor_add_sdm(capsensor_sample_buff[k + 1].sdm, k + 1);
                    baseline_add_flag[k] = CAPSENSOR_STATE_ADJUST_BASELINE;
                    baseline_add_flag[k + 1] = CAPSENSOR_STATE_ADJUST_BASELINE;
                }
            } else if (baseline_reduce_flag[k] == CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE &&
                baseline_reduce_flag[k + 1] == CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 1, CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE);
                baseline_reduce_flag[k] = CAPSENSOR_STATE_NO_ADJUST;
                baseline_reduce_flag[k + 1] = CAPSENSOR_STATE_NO_ADJUST;
            } else if (baseline_add_flag[k] == CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE &&
                baseline_add_flag[k + 1] == CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE) {
                capsensor_sdm_compensate(capsensor_sample_buff, k, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                capsensor_sdm_compensate(capsensor_sample_buff, k + 1, CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE);
                baseline_add_flag[k] = CAPSENSOR_STATE_NO_ADJUST;
                baseline_add_flag[k + 1] = CAPSENSOR_STATE_NO_ADJUST;
            } else {
                if ((sdm_c_dac[k] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[1].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 1] > sdm_threshold_table[1].sdm_c_dac_down && sdm_c_dac[k + 1] < sdm_threshold_table[1].sdm_c_dac_up)) {
                    if (baseline_reduce_flag[k] == CAPSENSOR_STATE_ADJUST_BASELINE && baseline_reduce_flag[k + 1] == CAPSENSOR_STATE_ADJUST_BASELINE) {
                        capsensor_add_sdm(capsensor_sample_buff[k].sdm, k);
                        capsensor_add_sdm(capsensor_sample_buff[k + 1].sdm, k + 1);
                        baseline_reduce_flag[k] = CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE;
                        baseline_reduce_flag[k + 1] = CAPSENSOR_STATE_ADJUST_REDUCE_BASELINE_DONE;
                    }
                } else if ((sdm_c_dac[k] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k] < sdm_threshold_table[0].sdm_c_dac_up) ||
                    (sdm_c_dac[k + 1] > sdm_threshold_table[0].sdm_c_dac_down && sdm_c_dac[k + 1] < sdm_threshold_table[0].sdm_c_dac_up)) {
                    if (baseline_add_flag[k] == CAPSENSOR_STATE_ADJUST_BASELINE && baseline_add_flag[k + 1] == CAPSENSOR_STATE_ADJUST_BASELINE) {
                        capsensor_reduce_sdm(capsensor_sample_buff[k].sdm, k);
                        capsensor_reduce_sdm(capsensor_sample_buff[k + 1].sdm, k + 1);
                        baseline_add_flag[k] = CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE;
                        baseline_add_flag[k + 1] = CAPSENSOR_STATE_ADJUST_ADD_BASELINE_DONE;
                    }
                }
            }
        }
    }
}

static void capsensor_save_baseline_sdm_initial_value(float sdm_c_dac_val, uint8_t cap_ch)
{
    baseline_calib_position_table[cap_ch * 3 + 1].baseline_c_dac = formula_convert_baseline_vtoc(baseline_calib_position_table[cap_ch * 3 + 1].baseline_val);
    baseline_calib_position_table[cap_ch * 3 + 1].sdm_c_dac = sdm_c_dac_val;
    baseline_calib_position_table[cap_ch * 3 + 1].sdm_compensate_value = 0;
}

static void capsensor_calib_baseline_position(struct capsensor_sample_data *sample, uint8_t cap_num)
{
    float sdm_c_dac = 0.0f;

    for (int k = 0; k < cap_num; k++) {
        if (baseline_calib_flag[k] == CAPSENSOR_STATE_NO_CALIB) {
            baseline_position_calibration_enabled = false;
            TRACE(0, "%s DONE !!!!!!", __func__);
        } else if (baseline_calib_flag[k] == CAPSENSOR_STATE_ADD_BASELINE) {
            sdm_c_dac = formula_convert_sdm_vtoc(sample[k].sdm);
            if (sdm_c_dac > (SDM_2PF + SDM_ADD) && sdm_c_dac < (SDM_5PF + SDM_ADD)) {
                capsensor_save_baseline_sdm_initial_value(sdm_c_dac, k);
                capsensor_reduce_sdm(sample[k].sdm, k);
                frame_count[k] = 0;
                baseline_calib_flag[k] = CAPSENSOR_STATE_CALIB_ADD_BASELINE_DONE;
            } else {
                ASSERT(0, "sdm initial val:%d too small or too big, exit calib_baseline_position !!!", sample[k].sdm);
                baseline_position_calibration_enabled = false;
                baseline_calib_flag[k] = CAPSENSOR_STATE_NO_CALIB;
            }
        } else if (baseline_calib_flag[k] == CAPSENSOR_STATE_CALIB_ADD_BASELINE_DONE) {
            frame_count[k]++;
            capsensor_sdm_calculate_compensate(sample, k, CAPSENSOR_STATE_CALIB_ADD_BASELINE_DONE);
            if (frame_count[k] >= 10) {
                frame_count[k] = 0;
                capsensor_add_sdm(sample[k].sdm, k);
                baseline_calib_flag[k] = CAPSENSOR_STATE_REDUCE_BASELINE;
            }
        } else if (baseline_calib_flag[k] == CAPSENSOR_STATE_REDUCE_BASELINE) {
            sdm_c_dac = formula_convert_sdm_vtoc(sample[k].sdm);
            if (sdm_c_dac > (SDM_2PF + SDM_ADD) && sdm_c_dac < (SDM_5PF + SDM_ADD)) {
                capsensor_save_baseline_sdm_initial_value(sdm_c_dac, k);
                capsensor_add_sdm(sample[k].sdm, k);
                baseline_calib_flag[k] = CAPSENSOR_STATE_CALIB_REDUCE_BASELINE_DONE;
            } else {
                ASSERT(0, "sdm initial val:%d too small or too big, exit calib_baseline_position !!!", sample[k].sdm);
                baseline_position_calibration_enabled = false;
                baseline_calib_flag[k] = CAPSENSOR_STATE_NO_CALIB;
            }
        } else if (baseline_calib_flag[k] == CAPSENSOR_STATE_CALIB_REDUCE_BASELINE_DONE) {
            frame_count[k]++;
            capsensor_sdm_calculate_compensate(sample, k, CAPSENSOR_STATE_CALIB_REDUCE_BASELINE_DONE);
            if (frame_count[k] >= 10) {
                frame_count[k] = 0;
                capsensor_reduce_sdm(sample[k].sdm, k);
                baseline_calib_flag[k] = CAPSENSOR_STATE_NO_CALIB;
            }
        }
    }
}

static void capsensor_sdm_range_extension_process(struct capsensor_sample_data *sample, uint8_t cap_num)
{
    for (int i = 0; i < cap_num; i++) {
        sample[i].sdm += (uint32_t)(SDM_ADD * SDM_VAL_FULL_SCALE / SDM_PF_FULL_SCALE);
    }

    if (baseline_position_calibration_enabled && cap_read_count++ > 5) {
        capsensor_calib_baseline_position(sample, cap_num);
    } else if (!baseline_position_calibration_enabled) {
        capsensor_sdm_adjust(sample, cap_num);
    }
}

void capsensor_sdm_range_extension_process_register(void)
{
    capsensor_register_raw_data_process_callback(capsensor_sdm_range_extension_process);
}

int capsensor_irq_type_judge(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_88, &value);
    if((value & (1<<12)) == (1<<12)) { //FP_MODE_RD
        value |= 1<<15; //fp_mode_rd_int_clr_reg
        capsensorif_reg_write(CAP_REG_88, value);
        return FP_MODE_RD_INT;
    } else if((value & (1<<8)) == (1<<8)) { //press mode
        return PRESS_INT;
    }else {
        return -1;
    }
}

void capsensor_fifo_reset(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_91, &value);
    value &= ~RESETN_FIFO_REG;
    capsensorif_reg_write(CAP_REG_91, value);
    value |= RESETN_FIFO_REG;
    capsensorif_reg_write(CAP_REG_91, value);
}

void capsensor_baseline_read(uint8_t num)
{
    uint16_t value = 0;
    uint16_t baseline_val[8] = {0};

    for (int i = 0; i < num; i++)
    {
        capsensorif_reg_read(CAP_REG_0C + i, &value);
        if (value & (1<<10)) { //cdc_baseline_p_bit_in_ch0_dr
            baseline_val[i] = value&0x3FF;
        } else {
            capsensorif_reg_read(CAP_REG_14 + i, &baseline_val[i]);
            baseline_val[i] |= CDC_BASELINE_P_BIT_IN_CH0_DR;
            capsensorif_reg_write(CAP_REG_0C + i, baseline_val[i]); //0x0c-0x13
        }
        baseline_calib_position_table[i * 3 + 1].baseline_val = baseline_val[i] & 0x3FF;
        TRACE(0, "baseline[%d]:%x ", i, baseline_val[i]&0x3FF);
    }
}

int capsensor_get_raw_data(struct capsensor_sample_data *sample, int num)
{
    int cap_irq_mode = 0;

    cap_irq_mode = capsensor_irq_type_judge();

    switch(cap_irq_mode) {
        case FP_MODE_RD_INT:
            stop_hw_wr_start_sw_rd();
            for(int i=0; i<num; i++) {
                get_sample(sample, i);
            }
            capsensor_fifo_reset();
            stop_sw_rd_start_hw_wr();

            select_sort_sample_data(sample, num);

            if(baseline_dr_flag == 0) {
                capsensor_baseline_read(num);
                baseline_dr_flag = 1;
            }

            if (raw_data_process_callback) {
                raw_data_process_callback(sample, num);
            }

#if 0
            calculate_sample_data(sample, num);

            for (int k = 0; k < num; k++) {
                TRACE_IMM(0 ,"cap_data:%d\t%x\t%d.%06d\t%x\t%d.%06d\t%d.%06d", sample[k].ch, sample[k].sar,
                    sample[k].sar_int, sample[k].sar_float,
                    sample[k].sdm, sample[k].sdm_int, sample[k].sdm_float,
                    sample[k].sar_sdm_int, sample[k].sar_sdm_float);
            }
            TRACE(0, "\n");
#endif
            break;

        case PRESS_INT:
            break;

        default:
            break;
    }

    return 0;
}

void capsensor_fp_mode_set_mask(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_88, &value); //fp_mode_rd_int_mask
    value |= FP_MODE_RD_INT_MASK;
    capsensorif_reg_write(CAP_REG_88, value);
}

void capsensor_fp_mode_clr_mask(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_88, &value); //fp_mode_rd_int_mask
    value &= ~FP_MODE_RD_INT_MASK;
    capsensorif_reg_write(CAP_REG_88, value);
}

void capsensor_fp_mode_clear_irq(void)
{
    uint16_t value = 0;

    capsensorif_reg_read(CAP_REG_88, &value); //fp_mode_rd_int_clr_reg
    value |= FP_MODE_RD_INT_CLR_REG;
    capsensorif_reg_write(CAP_REG_88, value);
}
