#ifndef NOSTD
#if defined (TX_IQ_CAL)
#include <math.h>
#include <stdio.h>

#include "hal_dma.h"
#include "hal_timer.h"
#include "hal_trace.h"

#include "string.h"
#include "besbt_string.h"
#include "bt_drv.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_btdump.h"
#include "iqcorrect.h"
#include "bt_drv_internal.h"
#include "bt_drv_1505_internal.h"
#include "bt_1505_reg_map.h"
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)

#define N_TXIQ 4
#define WBTXSRCLEN 1280
static int16_t iq_comp_val[2] = {0, 0};
static int16_t dc_comp_val[2] = {0, 0};
static float iq_cali_phi[2] = {0, 0};
#define BT_5G_CHAN_NUM                      15

static int16_t dc_comp_val_5g[BT_5G_CHAN_NUM][2] =
{
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
};

static int16_t iq_comp_val_5g[BT_5G_CHAN_NUM][2] =
{
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
};

// configure the bt iq calibration on system boot-up
#define MEM_1_BYBT_FOR_RXMEMDUMP   (EM_BASE_ADDR + 0x8000)
#define BESMDM_INT_TX_IQCOMP_2402   (BESMDM_INT_TX_IQCOMP_BASE + 0x8)

#define BAND_2G 0
#define BAND_5G 1

//DC IQ CALI DEBUG
// #define PWR_CALI_DEBUG 1
// #define CBANK_DEBUG 1
// #define DC_CALI_DEBUG 1
// #define IQ_CALI_DEBUG 1
// #define DC_IQ_CALI_DEBUG_FE 1
// #define DPD_CALI_DEBUG 1
// #define IQ_XCORR_DC_CALI

#define TX_IQCOMP_ADDR_2G                   0xD0311000
#define TX_IQCOMP_ADDR_5G                   0xD0311200
#define TX_DCCOMP_ADDR_2G                   0xD0350250
#define TX_DCCOMP_ADDR_5G                   0xD0350080
#define TX_DCCOMP_CHAN15_FALLBACK_OFFSET    0x40
#define TX_IQCOMP_CHAN15_FALLBACK_OFFSET    (BT_5G_CHAN_NUM * 4)
#define TX_GSG_GAIN                         0xD0350308
#define TX_IQ_COMP_EN_CTL                   0xD03506D0
#define TX_TONE_GEN_ADDR                    0xD0350028
#define TX_IF_BYPASS_CTL                    0xD03506C8
#define RF_TX_DCCOMP_TMIX_EN_2G             0x0010
#define RF_TX_DCCOMP_TMIX_EN_5G             0x105A
#define RF_TX_PHASE_SHIFT_2G_0              0xCD
#define RF_TX_PHASE_SHIFT_2G_dr             0xCF
#define RF_TX_PHASE_SHIFT_5G_0              0x105C
#define RF_TX_PHASE_SHIFT_5G_1              0x1070
#define RF_TX_PHASE_SHIFT_5G_2              0x106D

#define CFG_BT_TEST_TXRX_REG0               0xD0350470
#define CFG_BT_TEST_TXRX_REG1               0xD0350474
#define CFG_BT_TEST_TXRX_REG2               0xD0350478
#define CFG_BT_TEST_TXRX_REG3               0xD035047C
#define CFG_BT_TEST_TXRX_REG4               0xD0350480
#define CFG_BT_TEST_TXRX_REG5               0xD0350484
#define CFG_BT_TEST_TXRX_REG6               0xD0350488
#define CFG_BT_TEST_TXRX_REG7               0xD035048C
#define CFG_BT_TEST_TXRX_REG8               0xD0350490

#define CFG_BT_TEST_TX_START_ADDR           0xD03504A0
#define CFG_BT_TEST_TX_END_ADDR             0xD03504A4
#define CFG_BT_TEST_RX_START_ADDR           0xD03504A8
#define CFG_BT_TEST_RX_END_ADDR             0xD03504AC

#define BT_TEST_TXRX_STATUS0                0xD03504B8

#define STAT_ACC_I_TX_DC_ACCL               0xD03504CC
#define STAT_ACC_Q_TX_DC_ACCL               0xD03504D0
#define STAT_ACC_I_SQUARE_TX_DC_ACCL        0xD03504D4
#define STAT_ACC_Q_SQUARE_TX_DC_ACCL        0xD03504D8
#define STAT_ACC_CNT_TX_DC_ACC              0xD03504DC
#define TX_RX_TEST_MODE_CTL                 0xD0220C00
#define TX_5G_FREQ_WORD                     0xD0221534

#define REG_BIT_ADDR    0
#define REG_BIT_HIGH    1
#define REG_BIT_LOW     2
#define REG_BIT_VAL     3

#define DC_CALI_PWR     0
#define IQ_CALI_PHI     1
#define IQ_CALI_PWR     2

#define DC_CALI_RAD     1

static uint16_t dc_cali_rf_reg_back[][2] =
{
    {RF_TX_DCCOMP_TMIX_EN_2G,  0},
    {RF_TX_DCCOMP_TMIX_EN_5G,  0},
};

static uint32_t dc_cali_dig_reg_back[][2] =
{
    {TX_TONE_GEN_ADDR,   0},
    {TX_RX_TEST_MODE_CTL,   0},
};

static uint16_t iq_cali_step_rf_reg_back[][2] =
{
    {RF_TX_PHASE_SHIFT_2G_0,  0},
    {RF_TX_PHASE_SHIFT_2G_dr, 0},
    {RF_TX_PHASE_SHIFT_5G_0,  0},
    {RF_TX_PHASE_SHIFT_5G_1, 0},
    {RF_TX_PHASE_SHIFT_5G_2, 0},
};

static uint32_t iq_cali_step_dig_reg_back[][2] =
{
    {TX_DCCOMP_ADDR_2G, 0},
    {CFG_BT_TEST_TXRX_REG8, 0},
    {CFG_BT_TEST_TXRX_REG3, 0},
    {CFG_BT_TEST_TXRX_REG1, 0},
    {CFG_BT_TEST_TXRX_REG0, 0},
    {CFG_BT_TEST_TX_START_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {CFG_BT_TEST_RX_START_ADDR, 0},
    {CFG_BT_TEST_RX_END_ADDR, 0},
    {TX_RX_TEST_MODE_CTL, 0},
    {BT_TEST_TXRX_STATUS0, 0},
    {STAT_ACC_CNT_TX_DC_ACC, 0},
};

static uint16_t dc_rf_reg_tmx_off_2g[][4] =
{
    {RF_TX_DCCOMP_TMIX_EN_2G,  9,  8, 0x0001},
};

static uint16_t dc_rf_reg_tmx_on_2g[][4] =
{
    {RF_TX_DCCOMP_TMIX_EN_2G,  9,  8, 0x0000},
};

static uint16_t dc_rf_reg_tmx_off_5g[][4] =
{
    {RF_TX_DCCOMP_TMIX_EN_5G,  9,  8, 0x0002},
};

static uint16_t dc_rf_reg_tmx_on_5g[][4] =
{
    {RF_TX_DCCOMP_TMIX_EN_5G,  9,  8, 0x0000},
};


static uint16_t iq_rf_reg_phase_a[][4] =
{
    {RF_TX_PHASE_SHIFT_2G_0,  15,  12, 0x0000},
    {RF_TX_PHASE_SHIFT_2G_dr,  14,  14, 0x0001},
};

static uint16_t iq_rf_reg_phase_b[][4] =
{
    {RF_TX_PHASE_SHIFT_2G_0,  15,  12, 0x0007},
    {RF_TX_PHASE_SHIFT_2G_dr,  14,  14, 0x0001},
};

static uint16_t iq_rf_reg_phase_a_5g[][4] =
{
    {RF_TX_PHASE_SHIFT_5G_0,  1,  0, 0x0000},
    {RF_TX_PHASE_SHIFT_5G_1,  5,  0, 0x0024},
    {RF_TX_PHASE_SHIFT_5G_2,  5,  4, 0x0003},
};

static uint16_t iq_rf_reg_phase_b_5g[][4] =
{
    {RF_TX_PHASE_SHIFT_5G_0,  1,  0, 0x0002},
    {RF_TX_PHASE_SHIFT_5G_1,  5,  0, 0x0024},
    {RF_TX_PHASE_SHIFT_5G_2,  5,  4, 0x0003},
};

static uint32_t dpdloop_mem_dig_reg_back[][2] =
{
    {CFG_BT_TEST_TXRX_REG1, 0},
    {CFG_BT_TEST_TXRX_REG0, 0},
    {CFG_BT_TEST_TX_START_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {CFG_BT_TEST_RX_START_ADDR, 0},
    {CFG_BT_TEST_RX_END_ADDR, 0},
    {TX_RX_TEST_MODE_CTL, 0},
};

static uint32_t dpdloop_dc_dig_reg_back[][2] =
{
    {CFG_BT_TEST_TXRX_REG0, 0},
    {CFG_BT_TEST_TXRX_REG1, 0},
    {CFG_BT_TEST_TXRX_REG6, 0},
    {CFG_BT_TEST_TXRX_REG8, 0},
    {TX_RX_TEST_MODE_CTL,  0},
};

static uint16_t dpd_rf_reg_back[][2] =
{
    {0x100B,  0},
    {0x00BF,  0},
    {0x000F,  0},
    {0x0030,  0},
    {0x00A6,  0},
    {0x207F,  0},
    {0x0049,  0},
    {0x002C,  0},
    {0x0052,  0},
    {0x011D,  0},
    {0x0122,  0},
    {0x0052,  0},
    {0x0051,  0},
    {0x0024,  0},
    {0x0110,  0},
    {0x105c,  0},
};

static uint32_t dpd_dig_reg_back[][2] =
{
    {0xD0220C3C, 0},//i2v_bypass_dr
    {0xD0350648, 0},//dig_gain_dr
    {TX_IF_BYPASS_CTL, 0},//if_bypass
};

static uint16_t dpd_rf_reg_ini[][4] =
{
    {0x100B,  1,  0, 0x0001},//pa_short_en_dr_off
    {0x00BF,  5,  4, 0x0003},//bt_i2v_pu_dr
    {0x000F, 11, 10, 0x0003},//Bt_lna_pu_ldo_rx_dr
    {0x0030, 13, 12, 0x0003},//bt_lna_mixer_first_en
    {0x00A6, 13, 12, 0x0003},//bt_mixer_pu_dr
    {0x207F, 12, 12, 0x0000},//bt_rf_i2v_bypass_off
    {0x0049,  4,  3, 0x0003},//bt_lna_hg_en_tx[4:3]
    {0x002C, 13, 10, 0x0002},//bt_i2v_gain[13:10]
    {0x002C,  9,  9, 0x0001},//bt_i2v_gain_dr

    {0x0052, 11,  8, 0x0000},//bt_lna_hg[11:8]
    {0x0052,  7,  7, 0x0001},//bt_lna_hg_dr
    {0x011D,  3,  0, 0x000A},//bt_lna_lg_rin[3:0]
    {0x0122, 13, 13, 0x0001},//bt_lna_lg_rin_dr

    {0x0052,  6,  5, 0x0000},//bt_lna_hg_en[6:5]
    {0x0051, 15, 15, 0x0001},//bt_lna_hg_en_dr
    {0x0024,  3,  1, 0x0004},//rxgain[3:1]
    {0x0024,  0,  0, 0x0001},//rxgain_dr
    {0x0024,  7,  5, 0x0003},//txgain[3:1]
    {0x0024,  4,  4, 0x0001},//txgain_dr
    {0x0110,  4,  0, 0x0004},//pa_i_sel[4:0]
    {0x0110,  5,  5, 0x0001},//pa_i_sel_dr
};

static uint32_t dpd_dig_reg_ini[][4] =
{
    {0xD0220C3C, 30, 30, 0x00000001},//i2v_bypass_dr
    {0xD0220C3C, 31, 31, 0x00000000},
    {0xD0350648, 29, 20, 0x00000040},//dig_gain_dr
    {0xD0350648, 30, 30, 0x00000001},
    {TX_IF_BYPASS_CTL, 10, 9, 0x00000003},//if_bypass
};

static uint16_t dpd_rf_reg_back_5g[][2] =
{
    {0x001E, 0},//bt_rfpll_txlo_freq[11:0]
    {0x00DD, 0},//bt_rfpll_txlo_freq_hdt[11:0]
    {0x00DE, 0},//bt_rfpll_txlo_freq_other[11:0]
    {0x1194, 0},//bt_rfpll_vres_divn_tx5g[12:9]
    {0x00BF, 0},//bt_i2v_pu_dr
    {0x002A, 0},//bt_lna_5g_pu_ldo_rx_dr
    {0x002B, 0},//bt_lna_5g_pu_ldo_rx
    {0x104F, 0},//bt_mixer_5g_pu_dr
    {0x1282, 0},//bt_lna_5g_st1_hg_dr
    {0x1283, 0},//bt_lna_5g_st2_hg_dr
    {0x002C, 0},//bt_i2v_gain_dr
    {0x106D, 0},//pa_5g_short_en_dr
    {0x1070, 0},//bt_pa_5g_i_sel_dr
    {0x207F,  0},//bt_rf_i2v_bypass_off
    {0x01EC,  0},//bt_adc_sel_dac_ic_no_bypass_5g
    {0x0097,  0},//bt_adc_sel_op1_stb_i2v_no_bypass[7:0]
    {0x0093,  0},//bt_adc_sel_op1_stb_i2v_bypass[11:4]
    {0x1007,  0},//bt_adc_vin_sel_dr
    {0x00C1,  0},//bt_adc_sel_corner_dr
    {0x104b,  0},//reg_bt_adc_sel_dac_ic_dr
    {0x0024,  0},
    {0x1283,  0},
    {0x0028,  0},
    {0x106D,  0},
};

static uint32_t dpd_dig_reg_back_5g[][2] =
{
    {0xD0220C3C, 0},//i2v_bypass_dr
    {0xD0221534, 0},
    {0xD02215EC, 0},
    {0xD0350648, 0},//dig_gain_dr
    {TX_IF_BYPASS_CTL, 0},//if_bypass
};

static uint16_t dpd_rf_reg_ini_5g[][4] =
{
    {0x001E, 12,  0, 0x1000},//bt_rfpll_txlo_freq[11:0]
    {0x00DD, 11,  0, 0x0000},//bt_rfpll_txlo_freq_hdt[11:0]
    {0x00DE, 11,  0, 0x0000},//bt_rfpll_txlo_freq_other[11:0]
    {0x1194, 12,  9, 0x0006},//bt_rfpll_vres_divn_tx5g[12:9]

    {0x00BF,  5,  4, 0x0003},//bt_i2v_pu_dr
    {0x002A, 14, 14, 0x0001},//bt_lna_5g_pu_ldo_rx_dr
    {0x002B, 12, 12, 0x0001},//bt_lna_5g_pu_ldo_rx

    {0x104F,  7,  6, 0x0003},//bt_mixer_5g_pu_dr
    {0x1282,  4,  3, 0x0002},//bt_lna_5g_st1_hg_en_dr
    {0x1282,  3,  1, 0x0004},//bt_lna_5g_st1_dr
    {0x1283, 10,  9, 0x0002},//bt_lna_5g_st2_hg_en_dr
    {0x1283,  8,  7, 0x0002},//bt_lna_5g_st2_hg_dr
    {0x1283,  6,  5, 0x0003},//reg_bt_lna_5g_st1_mixer_first_en_dr
    {0x1283,  4,  0, 0x0014},//bt_lna_5g_st1_lg[3:0]
    {0x002C,  9,  9, 0x0001},//bt_i2v_gain_dr
    {0x002C, 13, 10, 0x0002},//bt_i2v_gain[13:10]

    {0x106D,  7,  6, 0x0001},//pa_5g_short_en_dr
    {0x1070,  4,  0, 0x0008},//bt_pa_5g_i_sel
    {0x1070,  5,  5, 0x0001},//bt_pa_5g_i_sel_dr

    {0x207F, 12, 12, 0x0000},//bt_rf_i2v_bypass_off
    {0x207F, 14, 14, 0x0000},//bt_rf_i2v_bypass_off

    {0x01EC,  9,  8, 0x0003},//bt_adc_sel_dac_ic_no_bypass_5g
    {0x0097,  7,  0, 0x0086},//bt_adc_sel_op1_stb_i2v_no_bypass[7:0]
    {0x0093, 11,  4, 0x0009},//bt_adc_sel_op1_stb_i2v_bypass[11:4]
    {0x1007,  1,  0, 0x0001},//bt_adc_vin_sel_dr
    {0x00C1, 15, 15, 0x0001},//bt_adc_sel_corner_dr
    {0x104b, 15,  0, 0x0018},//reg_bt_adc_sel_dac_ic_dr
    {0x0024,  3,  1, 0x0004},//rx_agc
    {0x0024,  0,  0, 0x0001},
    {0x0024,  7,  5, 0x0003},//txgain[3:1]
    {0x0024,  4,  4, 0x0001},//txgain_dr
    {0x0028, 15,  7, 0x01ff},//i2v_sel_conner
    {0x106D, 12,  8, 0x0009},//bt_lna_5g_ldo_vres[12:9]
};

static uint16_t hdt_5g_frq_table[][2] =
{
    { 0,   25},
    { 1,   75},
    { 2,  600},
    { 3,  650},
    { 4,  700},
    { 5,  750},
    { 6,  800},
    { 7,  850},
    { 8,  900},
    { 9,  950},
    {10, 1000},
    {11, 1050},
    {12, 1100},
    {13, 1150},
    {14, 1200},
    {15, 1250},
};

static uint32_t dpd_dig_reg_ini_5g[][4] =
{
    {0xD0220C3C, 30, 30, 0x00000001},//i2v_bypass_dr
    {0xD0220C3C, 31, 31, 0x00000000},
    {0xD0221534, 31, 28, 0x00000005},
    {0xD02215EC, 24, 23, 0x00000003},
    {0xD0350648, 29, 20, 0x00000020},//dig_gain_dr
    {0xD0350648, 30, 30, 0x00000001},
    {TX_IF_BYPASS_CTL, 10, 9, 0x00000003},//if_bypass
};

static uint16_t agc_i2v_nobypass_rf_reg_ini[][4] =
{
    // no i2v bypass
    // ===== gain0 =====
    {0x0041, 15,  0, 0x00A7},
    {0x005F, 15,  0, 0x00A7},
    {0x0039, 15,  0, 0xD9C6},
    {0x0067, 15,  0, 0xD9C6},
    {0x1242, 15,  0, 0x5082},
    {0x1222, 15,  0, 0x5041},
    {0x1232, 15,  0, 0x5082},
    {0x1212, 15,  0, 0x5021},

    // ===== gain1 =====
    {0x0042, 15,  0, 0x20A3},
    {0x0060, 15,  0, 0x20A3},
    {0x003A, 15,  0, 0xD946},
    {0x0068, 15,  0, 0xD946},
    {0x1243, 15,  0, 0x5082},
    {0x1223, 15,  0, 0x5041},
    {0x1233, 15,  0, 0x5082},
    {0x1213, 15,  0, 0x5021},

    // ===== gain2 =====
    {0x0043, 15,  0, 0x20A3},
    {0x0061, 15,  0, 0x20A3},
    {0x003B, 15,  0, 0x5946},
    {0x0069, 15,  0, 0x5946},
    {0x1244, 15,  0, 0x5082},
    {0x1224, 15,  0, 0x5041},
    {0x1234, 15,  0, 0x5082},
    {0x1214, 15,  0, 0x5021},

    // ===== gain3 =====
    {0x0044, 15,  0, 0x22A1},
    {0x0062, 15,  0, 0x22A1},
    {0x003C, 15,  0, 0x5846},
    {0x006A, 15,  0, 0x5846},
    {0x1245, 15,  0, 0x50B8},
    {0x1225, 15,  0, 0x505C},
    {0x1235, 15,  0, 0x50B8},
    {0x1215, 15,  0, 0x502E},

    // ===== gain4 =====
    {0x0045, 15,  0, 0x00A0},
    {0x0063, 15,  0, 0x00A0},
    {0x003D, 15,  0, 0x1847},
    {0x006B, 15,  0, 0x1847},
    {0x1246, 15,  0, 0x50B8},
    {0x1226, 15,  0, 0x505C},
    {0x1236, 15,  0, 0x50B8},
    {0x1216, 15,  0, 0x502E},

    // ===== gain5 =====
    {0x0046, 15,  0, 0x04A0},
    {0x0064, 15,  0, 0x04A0},
    {0x003E, 15,  0, 0x1747},
    {0x006C, 15,  0, 0x1747},
    {0x1247, 15,  0, 0x50FF},
    {0x1227, 15,  0, 0x5082},
    {0x1237, 15,  0, 0x50FF},
    {0x1217, 15,  0, 0x5041},

    // ===== gain6 =====
    {0x0047, 15,  0, 0x0AA0},
    {0x0065, 15,  0, 0x0AA0},
    {0x003F, 15,  0, 0x1647},
    {0x006D, 15,  0, 0x1647},
    {0x1248, 15,  0, 0x50FF},
    {0x1228, 15,  0, 0x50B8},
    {0x1238, 15,  0, 0x50FF},
    {0x1218, 15,  0, 0x505C},

    // ===== gain7 =====
    {0x0048, 15,  0, 0x10A0},
    {0x0066, 15,  0, 0x10A0},
    {0x0040, 15,  0, 0x1647},
    {0x006E, 15,  0, 0x1647},
    {0x1249, 15,  0, 0x50FF},
    {0x1229, 15,  0, 0x50B8},
    {0x1239, 15,  0, 0x50FF},
    {0x1219, 15,  0, 0x505C},

    {0x021D, 15,  0, 0x00A7},
    {0x021E, 15,  0, 0xD9C6},
    {0x0220, 15,  0, 0x00A3},
    {0x0221, 15,  0, 0xD946},
    {0x0223, 15,  0, 0x00A3},
    {0x0224, 15,  0, 0x5946},
    {0x0226, 15,  0, 0x02A1},
    {0x0227, 15,  0, 0x5846},
    {0x0229, 15,  0, 0x00A0},
    {0x022A, 15,  0, 0x1847},
    {0x022C, 15,  0, 0x04A0},
    {0x022D, 15,  0, 0x1747},
    {0x022F, 15,  0, 0x0AA0},
    {0x0230, 15,  0, 0x1647},
    {0x0232, 15,  0, 0x10A0},
    {0x0233, 15,  0, 0x1647},
};

static uint16_t agc_i2v_nobypass_rf_reg_back[][2] =
{
    {0x0041, 0},
    {0x005F, 0},
    {0x0039, 0},
    {0x0067, 0},
    {0x1242, 0},
    {0x1222, 0},
    {0x1232, 0},
    {0x1212, 0},
    {0x0042, 0},
    {0x0060, 0},
    {0x003A, 0},
    {0x0068, 0},
    {0x1243, 0},
    {0x1223, 0},
    {0x1233, 0},
    {0x1213, 0},
    {0x0043, 0},
    {0x0061, 0},
    {0x003B, 0},
    {0x0069, 0},
    {0x1244, 0},
    {0x1224, 0},
    {0x1234, 0},
    {0x1214, 0},
    {0x0044, 0},
    {0x0062, 0},
    {0x003C, 0},
    {0x006A, 0},
    {0x1245, 0},
    {0x1225, 0},
    {0x1235, 0},
    {0x1215, 0},
    {0x0045, 0},
    {0x0063, 0},
    {0x003D, 0},
    {0x006B, 0},
    {0x1246, 0},
    {0x1226, 0},
    {0x1236, 0},
    {0x1216, 0},
    {0x0046, 0},
    {0x0064, 0},
    {0x003E, 0},
    {0x006C, 0},
    {0x1247, 0},
    {0x1227, 0},
    {0x1237, 0},
    {0x1217, 0},
    {0x0047, 0},
    {0x0065, 0},
    {0x003F, 0},
    {0x006D, 0},
    {0x1248, 0},
    {0x1228, 0},
    {0x1238, 0},
    {0x1218, 0},
    {0x0048, 0},
    {0x0066, 0},
    {0x0040, 0},
    {0x006E, 0},
    {0x1249, 0},
    {0x1229, 0},
    {0x1239, 0},
    {0x1219, 0},
    {0x021D, 0},
    {0x021E, 0},
    {0x0220, 0},
    {0x0221, 0},
    {0x0223, 0},
    {0x0224, 0},
    {0x0226, 0},
    {0x0227, 0},
    {0x0229, 0},
    {0x022A, 0},
    {0x022C, 0},
    {0x022D, 0},
    {0x022F, 0},
    {0x0230, 0},
    {0x0232, 0},
    {0x0233, 0},
};

static const uint32_t tx2rand[WBTXSRCLEN] ={
    #include "lfm20m8x.txt"
};

static const uint32_t tx2rand_4ds_phase0[256] =
{
    #include "lfm20m2x.txt"
};

static void reg_restore_pre(uint32_t dig_reg_back[][2], uint16_t dig_length)
{
    uint16_t i;

    for (i = 0; i < dig_length; i++) {
        dig_reg_back[i][1] = BTDIGITAL_REG((uint32_t)dig_reg_back[i][0]);
    }
}

static void rf_reg_restore_pre(uint16_t rf_reg_back[][2], uint16_t rf_length)
{
    uint16_t i;
    for (i = 0; i < rf_length; i++) {
        btdrv_read_rf_reg((uint16_t)rf_reg_back[i][0], &rf_reg_back[i][1]);
    }
}

static void reg_restore_post(uint32_t dig_reg_back[][2], uint16_t dig_length)
{
    uint16_t i;

    for (i = 0; i < dig_length; i++) {
        BTDIGITAL_REG_WR((uint32_t)dig_reg_back[i][0], dig_reg_back[i][1]);
    }
}

static void rf_reg_restore_post(uint16_t rf_reg_back[][2], uint16_t rf_length)
{
    uint16_t i;

    for (i = 0; i < rf_length; i++) {
        btdrv_write_rf_reg((uint16_t)rf_reg_back[i][0], rf_reg_back[i][1]);
    }
}

static void reg_ini_by_table(uint32_t dig_reg_val_table[][4], uint16_t dig_length)
{
    uint16_t i;
    uint32_t val_u32;
    uint32_t mask_u32;

    for (i = 0; i < dig_length; i++) {
        mask_u32 = (1 << (dig_reg_val_table[i][REG_BIT_HIGH] - dig_reg_val_table[i][REG_BIT_LOW] + 1)) - 1;
        val_u32 = BTDIGITAL_REG(dig_reg_val_table[i][REG_BIT_ADDR]);
        val_u32 &= ~(mask_u32 << dig_reg_val_table[i][REG_BIT_LOW]);
        val_u32 |= (dig_reg_val_table[i][REG_BIT_VAL] << dig_reg_val_table[i][REG_BIT_LOW]);
        BTDIGITAL_REG_WR(dig_reg_val_table[i][REG_BIT_ADDR], val_u32);
    }
}

static void rf_reg_ini_by_table(uint16_t rf_reg_val_table[][4], uint16_t rf_length)
{
    uint16_t i;
    uint16_t val_u16;
    uint16_t mask_u16;

    for (i = 0; i < rf_length; i++) {
        mask_u16 = (1 << (rf_reg_val_table[i][REG_BIT_HIGH] - rf_reg_val_table[i][REG_BIT_LOW] + 1)) - 1;
        btdrv_read_rf_reg(rf_reg_val_table[i][REG_BIT_ADDR], &val_u16);
        val_u16 &= ~(mask_u16 << rf_reg_val_table[i][REG_BIT_LOW]);
        val_u16 |= (rf_reg_val_table[i][REG_BIT_VAL] << rf_reg_val_table[i][REG_BIT_LOW]);
        btdrv_write_rf_reg(rf_reg_val_table[i][REG_BIT_ADDR], val_u16);
    }
}

static void mat_mul(float *mat1_in, float *mat2_in, float *mat_out, int m, int n ,int k)
{
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < k; j++) {
            mat_out[i * k + j] = 0;
        }
    }
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < k; j++) {
            for (int t = 0; t < n; t++) {
                mat_out[i * k + j] += mat1_in[i * n +t ] * mat2_in[t * k + j];//m*k = m*n * n*k
            }
        }
    }
}

static void inv2(float *A, float *B) // Inverse of second order matrix
{
    float dDiv;
    dDiv = A[0] * A[3] - A[1] * A[2];
    if (!dDiv) {
        ASSERT(0, "%s, dDiv == 0", __func__);
        return;
    }
    B[0] =  A[3] / dDiv;
    B[3] =  A[0] / dDiv;
    B[1] = -A[1] / dDiv;
    B[2] = -A[2] / dDiv;
    return;
}

static int invN(float A[][N_TXIQ], float B[][N_TXIQ], int n) //Inverse of Nth order matrix
{
    int i, j, k;
    double max, temp;
    double t[N_TXIQ][N_TXIQ];                //temp matrix
    //put A[n][n] to t[n][n]
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            t[i][j] = A[i][j];
        }
    }
    //init B to identity matrix
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            B[i][j] = (i == j) ? (double)1 : 0;
        }
    }
    for (i = 0; i < n; i++) {//find the principal element
        max = t[i][i];
        k = i;
        for (j = i + 1; j < n; j++) {
            if (fabs(t[j][i]) > fabs(max)) {
                max = t[j][i];
                k = j;
            }
        }

        //if the row of the primary element is not the i-th row, exchange the rows
        if (k != i) {
            for (j = 0; j < n; j++) {
                temp = t[i][j];
                t[i][j] = t[k][j];
                t[k][j] = temp;
                //B Adjoint exchange
                temp = B[i][j];
                B[i][j] = B[k][j];
                B[k][j] = (float)temp;
            }
        }
        if (t[i][i] == 0) {
            //printf("There is no inverse A!");
            return 0;
        }
        temp = t[i][i];
        for (j = 0; j < n; j++) {
            t[i][j] = t[i][j] / temp;
            B[i][j] = B[i][j] / ((float)temp);
        }
        for (j = 0; j < n; j++) {//row 0->n
            if (j != i) {
                temp = t[j][i];
                for (k = 0; k < n; k++) {
                    t[j][k] = t[j][k] - t[i][k] * temp;
                    B[j][k] = B[j][k] - B[i][k] * ((float)temp);
                }
            }
        }
    }
    return 1;
}

static uint32_t *bt_mem0tx_dpdloop_mem1rxdump(const uint32_t *p_txmemsrc, uint32_t n_txmemlen, uint32_t n_rxdumplen,
                                              uint8_t b_ifprintdump, uint32_t n_printlen, uint8_t b_ifcalc_dc, uint16_t channel, uint8_t cali_flag)
{
    uint32_t val_u32;
    uint32_t* txdes = (uint32_t*)EM_BASE_ADDR;
    uint32_t* rxdes = (uint32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    uint16_t rx_timeout = 0;

    uint32_t len = n_txmemlen;
    uint32_t rxlen = n_rxdumplen;

    uint16_t dig_size = sizeof(dpdloop_mem_dig_reg_back) / sizeof(dpdloop_mem_dig_reg_back[0]);

    reg_restore_pre(dpdloop_mem_dig_reg_back, dig_size);

    memcpy(txdes, p_txmemsrc, 4 * len);
    memset(rxdes, 0, 4 * rxlen);

    //cfg_tx_mem_sel：mem0
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_mem_sel：mem1
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 20);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_tx_sel
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 11);
    val_u32 |=  (0x1 << 11);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //delete samples before dump
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    val_u32 &= ~(0x3fff << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, val_u32);

    // cfg_mem0_sel_mode is tx mode; mem0 bit[20:18]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0x7 << 18);
    val_u32 |=  (0x1 << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    // cfg_mem1_sel_mode is rx mode; mem1 bit[23:21]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0x7 << 21);
    val_u32 |=  (0x2 << 21);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    //tx_loop_num = 0
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0xffff << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    //mem0 start address
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TX_START_ADDR);
    val_u32 &= ~(0x3fff << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TX_START_ADDR, val_u32);

    //mem0 end address: 0-511
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TX_END_ADDR);
    val_u32 &= ~(0x3fff << 0);
    val_u32 |=  ((len - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TX_END_ADDR, val_u32);

    //cfg_rx_data_sel, dump rx_rc data
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 4);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_mode = 0, no need rx sync
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 1);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //down sample factor, 000 no down sample
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 7);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_dump_end_enable, dump to end addr then rx end
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 22);
    val_u32 |=  (0x1 << 22);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //mem1 start addr: cfg_rx_start_addr, dump data start addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_START_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  (0x2000 << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_START_ADDR, val_u32);

    //mem1 end addr: cfg_rx_end_addr, dump data end addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_END_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  ((0x2000 + rxlen - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_END_ADDR, val_u32);

    //txon = 1, rxon = 1
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000 + channel);

    btdrv_delay_us(100);

    //cfg_dump_mem_enable
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 16);
    val_u32 |=  (0x1 << 16);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_en
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    if (b_ifcalc_dc) {
        val_u32 &= ~(0x1 << 22); // dump_end_req_en
    }
    val_u32 |= (0x1 << 0);
    val_u32 |= (0x1 << 23);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    btdrv_delay_us(100);
    if (b_ifcalc_dc) {
        val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG3);
        val_u32 |= (0x1 << 0);  // dc calc start
        BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG3, val_u32);
        btdrv_delay(5);
        val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG3);
        val_u32 |= (0x1 << 3); // compensation dc enable
        BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG3, val_u32);
    }

    //wait rx finish
    val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
    while(((val_u32 >> 3) & 0x1) != 0x1) {
        val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
        rx_timeout++;
        if (rx_timeout > 10000) {
            ASSERT(0, "%s L%d error: rx timeout.", __FUNCTION__, __LINE__);
            break;
        }
    }
    // [debug] tx tone and test buf i2v
    //  tx/rx stop
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 0); // bit0 0x0 rx disable
    val_u32 &= ~(0x1 << 23);  //bit23 0x0 tx disable
    if (b_ifcalc_dc) {
        val_u32 |= (0x1 << 22); // dump_end_req_en, recover
    }

    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    reg_restore_post(dpdloop_mem_dig_reg_back, dig_size);
    if (1 == b_ifprintdump) {
        const uint32_t* rxdes0 = (const uint32_t*)rxdes;
        btdrv_delay(1);
        for (int m = 0; m < (n_printlen / 256); m++) {
            for (int i = 0; i < 16; i++) {
                DUMP32("%08x ", rxdes0, 16);
                rxdes0 += 16;
            }
            btdrv_delay(1);
        }
    }

    return rxdes;
}

static uint32_t* bt_txon_tx_dpdloop_mem1rxdump(uint32_t n_rxdumplen, uint8_t b_ifprintdump, uint32_t n_printlen, uint8_t b_ifcalc_dc, uint16_t channel, uint8_t cali_flag)
{
    uint32_t val_u32;
    uint32_t* rxdes = (uint32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    uint16_t rx_timeout = 0;

    uint32_t rxlen = n_rxdumplen;

    uint16_t dig_size = sizeof(dpdloop_mem_dig_reg_back) / sizeof(dpdloop_mem_dig_reg_back[0]);

    reg_restore_pre(dpdloop_mem_dig_reg_back, dig_size);

    memset(rxdes, 0, 4 * rxlen);

    //cfg_rx_mem_sel：mem1
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 20);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //delete samples before dump
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    val_u32 &= ~(0x3fff << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, val_u32);

    // cfg_mem1_sel_mode is rx mode; mem1 bit[23:21]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0x7 << 21);
    val_u32 |=  (0x2 << 21);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    //cfg_rx_data_sel, dump rx_rc data
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 4);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_mode = 0, no need rx sync
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 1);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //down sample factor, 000 no down sample
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 7);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_dump_end_enable, dump to end addr then rx end
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 22);
    val_u32 |=  (0x1 << 22);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //mem1 start addr: cfg_rx_start_addr, dump data start addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_START_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  (0x2000 << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_START_ADDR, val_u32);

    //mem1 end addr: cfg_rx_end_addr, dump data end addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_END_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  ((0x2000 + rxlen - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_END_ADDR, val_u32);

    //txon = 1, rxon = 1
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000 + channel);

    btdrv_delay_us(100);

    //cfg_dump_mem_enable
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 16);
    val_u32 |=  (0x1 << 16);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_en
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    if (b_ifcalc_dc) {
        val_u32 &= ~(0x1 << 22); // dump_end_req_en
    }
    val_u32 |= (0x1 << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    btdrv_delay_us(100);
    if (b_ifcalc_dc) {
        val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG3);
        val_u32 |= (0x1 << 0);  // dc calc start
        BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG3, val_u32);
        btdrv_delay(5);
        val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG3);
        val_u32 |= (0x1 << 3); // compensation dc enable
        BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG3, val_u32);
    }

    //wait rx finish
    val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
    while(((val_u32 >> 3) & 0x1) != 0x1) {
        val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
        rx_timeout++;
        if (rx_timeout > 10000) {
            ASSERT(0, "%s L%d error: rx timeout.", __FUNCTION__, __LINE__);
            break;
        }
    }
    // [debug] tx tone and test buf i2v
    //  tx/rx stop
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 0); // bit0 0x0 rx disable
    if (b_ifcalc_dc) {
        val_u32 |= (0x1 << 22); // dump_end_req_en, recover
    }
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    reg_restore_post(dpdloop_mem_dig_reg_back, dig_size);
    if (1 == b_ifprintdump) {
        const uint32_t* rxdes0 = (const uint32_t*)rxdes;
        btdrv_delay(1);
        for (int m = 0; m < (n_printlen / 256); m++) {
            for (int i = 0; i < 16; i++) {
                DUMP32("%08x ", rxdes0, 16);
                rxdes0 += 16;
            }
            btdrv_delay(1);
        }
    }

    return rxdes;
}

static void bt_rf_calc_dc(float* rx_dc_re, float* rx_dc_im, float* rx_re_sigma, float* rx_im_sigma, int dump_flag, uint16_t channel_sub)
{
    int sum_re, sum_im;
    uint32_t sum_re_sqr, sum_im_sqr;
    uint32_t val_u32;
    uint32_t rx_timeout = 0;
    int targetlen;
    int curlen;
    int sum_sqr_quant;

    uint16_t dig_size = sizeof(dpdloop_dc_dig_reg_back) / sizeof(dpdloop_dc_dig_reg_back[0]);

    reg_restore_pre(dpdloop_dc_dig_reg_back, dig_size);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 1); // rx direct dump mode
    val_u32 |=  (0x1 << 3); // rx softreset 1
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    val_u32 &= ~(0x3fff << 18);
    val_u32 |=  (0x400 << 18); // delete first 1024 samples before dump
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, val_u32);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0000); // dr tx on
    btdrv_delay_us(10);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800A0000  + channel_sub); // dr tx on

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG6);
    val_u32 |= (0x1 << 0);  // dc cal accelerator enable
    val_u32 &= ~(0x1fff << 1);
    val_u32 |= (0xfff << 1); // acc length fff-> 4096, reduce dump point for txcali duration
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG6, val_u32);//DC cali length
    targetlen = ((val_u32 >> 1) & 0x1fff);

    //cfg_rx_en
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 0);
    val_u32 |=  (0x1 << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    while (1) {
        curlen = BTDIGITAL_REG(STAT_ACC_CNT_TX_DC_ACC); // current length
        curlen = curlen & 0x1fff;
        if (curlen == targetlen) {
            break;
        }
        rx_timeout++;
        if (rx_timeout > 10000) {
            ASSERT(0, "%s L%d error: rx timeout.", __FUNCTION__, __LINE__);
            break;
        }
    }

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);// reduce temperature
    val_u32 &= ~(0x1 << 17);
    val_u32 &= ~(0x1 << 19); // dr tx off
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, val_u32);

    sum_re = BTDIGITAL_REG(STAT_ACC_I_TX_DC_ACCL);
    sum_im = BTDIGITAL_REG(STAT_ACC_Q_TX_DC_ACCL);
    sum_re_sqr = BTDIGITAL_REG(STAT_ACC_I_SQUARE_TX_DC_ACCL);
    sum_im_sqr = BTDIGITAL_REG(STAT_ACC_Q_SQUARE_TX_DC_ACCL);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG6);
    val_u32 &= ~(0x1 << 0); // dc_accl_disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG6, val_u32);

    *rx_dc_re = sum_re * 1.0 / curlen / 4096.0;  // ADC data Q1.12
    *rx_dc_im = sum_im * 1.0 / curlen / 4096.0;
    sum_sqr_quant = (val_u32 >> 14) & 0x3;
    float sf_sqr = 0.0;
    switch (sum_sqr_quant) {
        case 0:
            sf_sqr = 1.0 / (1 << 24);   // sqr Q8.24
            break;
        case 1:
            sf_sqr = 1.0 / (1 << 22);   // sqr Q10.22
            break;
        case 2:
            sf_sqr = 1.0 / (1 << 20);   // sqr Q12.20
            break;
        default:
            sf_sqr = 1.0 /(1 << 18);    // sqr Q14.18
            break;
    }

    float f_sum_re_sqr = sum_re_sqr * 1.0 / curlen * sf_sqr;
    float f_sum_im_sqr = sum_im_sqr * 1.0 / curlen * sf_sqr;

    *rx_re_sigma = f_sum_re_sqr - (*rx_dc_re) * (*rx_dc_re);
    *rx_im_sigma = f_sum_im_sqr - (*rx_dc_im) * (*rx_dc_im);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x01 << 0); // rx disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    reg_restore_post(dpdloop_dc_dig_reg_back, dig_size);

    return;
}

static float xcorr_acc(int16_t quad_phase) {
    uint32_t val_u32;
    uint32_t* txdes = (uint32_t*)EM_BASE_ADDR;
    int32_t golden_data_addr = EM_BASE_ADDR;
    int32_t dump_data_addr = MEM_1_BYBT_FOR_RXMEMDUMP + 0x40;
    int32_t acc_i = 0;
    int32_t acc_q = 0;
    int32_t golden_data, dump_data;
    int32_t golden_re, golden_im;
    uint32_t ugolden_re, ugolden_im;
    const uint32_t energy_thd =
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
            1e2;
#else
            1e2;
#endif

    int32_t dump_re, dump_im;
    uint32_t udump_re, udump_im;
    int32_t sum_re = 0;
    int32_t sum_im = 0;
    float ret_phi = 0;
    float cur_pwr;
    float max_pwr = 0.0;
    int xcorr_re, xcorr_im;
    int maxpos = -1;
    uint32_t *xcorr_result_des = (uint32_t*)bt_drv_malloc(128*sizeof(uint32_t));

    ASSERT(xcorr_result_des, "%s: xcorr_result_des alloc failed", __func__);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0x7 << 18); // handover mem0 ctrl to mcu
    val_u32 &= ~(0x7 << 21); // handover mem1 ctrl to mcu
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    memcpy(txdes, tx2rand_4ds_phase0, 4 * 256);

    for (int kk = 0; kk <= 255; kk++) {
        dump_data = BTDIGITAL_REG(dump_data_addr + kk * 4);
        udump_re = dump_data & 0xffff;
        dump_re = (udump_re > 32767) ? (int)(udump_re - 65536) : (int)udump_re;
        sum_re += dump_re;
        udump_im = (dump_data >> 16) & 0xffff;
        dump_im = (udump_im > 32767) ? (int)(udump_im - 65536) : (int)udump_im;
        sum_im += dump_im;
    }
    sum_re = sum_re/256;
    sum_im = sum_im/256;

    for (int cnt = 0; cnt <= 63; cnt++) {
        //xcorr
        acc_i = 0;
        acc_q = 0;
        for (int kk = 0; kk <= 255; kk++) {
            golden_data = BTDIGITAL_REG(golden_data_addr + kk * 4);
            ugolden_re = golden_data & 0xffff;
            golden_re = (ugolden_re > 4095) ? (int)(ugolden_re - 8192) : (int)ugolden_re;
            ugolden_im = (golden_data >> 16) & 0xffff;
            golden_im = (ugolden_im > 4095) ? (int)(ugolden_im - 8192) : (int)ugolden_im;
            dump_data = BTDIGITAL_REG(dump_data_addr + (kk + cnt) * 4);
            udump_re = dump_data & 0xffff;
            dump_re = (udump_re > 32767) ? (int)(udump_re - 65536) : (int)udump_re;
            udump_im = (dump_data >> 16) & 0xffff;
            dump_im = (udump_im > 32767) ? (int)(udump_im - 65536) : (int)udump_im;
            acc_i = acc_i + golden_re * (dump_re - sum_re) + golden_im * (dump_im - sum_im);
            acc_q = acc_q + golden_re * (dump_im - sum_im) - golden_im * (dump_re - sum_re);
        }
        acc_i = acc_i / 512;
        acc_q = acc_q / 512;
        xcorr_result_des[2 * cnt] = acc_i;
        xcorr_result_des[2 * cnt+1] = acc_q;
    }

    for (int ii = 0; ii < 63; ii++) {
        xcorr_re = xcorr_result_des[2 * ii];
        xcorr_im = xcorr_result_des[2 * ii+1];
        cur_pwr = 1.0 * xcorr_re*xcorr_re + 1.0 * xcorr_im * xcorr_im;
#if IQ_CALI_DEBUG
        btdrv_delay(1);
        BT_DRV_TRACE(1, "xcorr_re_im=%x %x", xcorr_re, xcorr_im);
#endif
        if (max_pwr < cur_pwr) {
            max_pwr = cur_pwr;
            maxpos = ii;
        }
    }
    if (sqrt(max_pwr) > ((double)energy_thd)) {
        xcorr_re = xcorr_result_des[maxpos * 2];
        xcorr_im = xcorr_result_des[maxpos * 2 + 1];
        ret_phi  = -((float)atan2(xcorr_im, xcorr_re));
    }
    #if DC_IQ_CALI_DEBUG_FE
    // BT_DRV_TRACE(1, "quad_phase=%d, maxpos = %d, %d + j * %d, phi = %d", quad_phase, maxpos, (int)(xcorr_re), (int)(xcorr_im), (int)(ret_phi * 100.0));
    #endif
    bt_drv_free(xcorr_result_des);
    return ret_phi;
}

static float bt_rf_process_rand_hwacc(uint8_t ifprint, uint8_t cali_flag, uint16_t channel_sub)
{
    uint32_t val_u32;
    uint32_t len = WBTXSRCLEN;
    float ret_phi;

    bt_mem0tx_dpdloop_mem1rxdump(
        tx2rand, // *p_txmemsrc,
        len,       // n_txmemlen,
        len,      // n_rxdumplen,
        ifprint,         // b_ifprintdump,
        1280,       // n_printlen
        0,
        channel_sub,
        cali_flag);

    btdrv_delay_us(1);

    //  tx/rx stop
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 23);  //bit23 0x0 tx disable
    val_u32 &= ~(0x1 << 0);  //bit23 0x0 rx disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 22);  //bit23 0x0 tx disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    ret_phi = xcorr_acc(0);
    return ret_phi;
}

static void bt_rf_process_tone_hwacc_txmem(float Z[], uint8_t cali_flag, uint16_t channel_sub)
{
    //int16_t* rxdes = (int16_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    bt_txon_tx_dpdloop_mem1rxdump(
        8192,      // n_rxdumplen,
        0,         // b_ifprintdump,
        2048,       // n_printlen
        0,
        channel_sub,
        cali_flag);

    int16_t* ptr0 = (int16_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    int32_t* ptr_sum = (int32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    ptr0 += 1500;
    ptr_sum += (7800-150); // block acc sum at end of MEM1
    memset(ptr_sum, 0, 150 * 4);
    int16_t* ptr;
    //
    // blockacc by sw, bc hw don't support at bt side
    //
    for (int ii=0; ii<40; ii++) {
        ptr = ptr0 + 150*ii;
        for (int jj=0; jj<75; jj++) {
            ptr_sum[2 * jj] += ptr[2 * jj];
            ptr_sum[2 * jj+1] += ptr[2 * jj+1];
        }
    }
        int32_t re, im;
    float re_c, im_c;
    float z0 = 0.0;
    float z1 = 0.0;
    float z2 = 0.0;
    float sum_re = 0.0;
    float sum_im = 0.0;

    int nPtsPerCycle = 75;
    int32_t *p_BlkAccResult = ptr_sum;

    for (int ii = 0; ii < nPtsPerCycle; ii++) {
        re = p_BlkAccResult[2 * ii];
        im = p_BlkAccResult[2 * ii+1];
        sum_re += 1.0 * re;
        sum_im += 1.0 * im;
    }
    sum_re = sum_re * 1.0/nPtsPerCycle;  // calc residual dc
    sum_im = sum_im * 1.0/nPtsPerCycle;

    for (int ii = 0; ii < nPtsPerCycle; ii++) {
        re = p_BlkAccResult[2 * ii];
        im = p_BlkAccResult[2 * ii+1];
        re_c = 1.0*re - sum_re;
        im_c = 1.0*im - sum_im;
        z0 += re_c * re_c;
        z1 += re_c * im_c;
        z2 += im_c * im_c;
        #if IQ_CALI_DEBUG
        BT_DRV_TRACE(1, "**blockaccre:%x", re);
        BT_DRV_TRACE(1, "**blockaccim:%x", im);
        btdrv_delay(1);
        #endif
    }
    float sf = 1.0 / 1024 / 1024;
    Z[0] = z0 * sf;
    Z[1] = -z1 * sf;
    Z[2] = Z[1];
    Z[3] = z2 * sf;
#if DC_IQ_CALI_DEBUG_FE
    BT_DRV_TRACE(1, "Z: <%d, %d, %d>", (int)round(Z[0]), (int)round(Z[1]), (int)round(Z[3]));
#endif
}

static void set_tx_iq4_polar(uint16_t amp_compen, uint16_t phase_compen, uint8_t band, uint16_t channel)
{
    uint32_t val_u32;

    val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
    val_u32 |= (0x1 << 28);
    val_u32 &= ~(0x1 << 29);
    BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);

    if (band == BAND_2G) {
        BTDIGITAL_REG_WR((TX_IQCOMP_ADDR_2G + 0x8 + 4 * channel), amp_compen+(phase_compen<<16));
    }
    else if (band == BAND_5G) {
        BTDIGITAL_REG_WR((TX_IQCOMP_ADDR_5G + 4 * channel), amp_compen+(phase_compen<<16));
    }
    else {
        BTDIGITAL_REG_WR((TX_IQCOMP_ADDR_2G + 0x8 + 4 * channel), amp_compen+(phase_compen<<16));
    }

    val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
    val_u32 |= (0x1 << 28);
    val_u32 |= (0x1 << 29);
    BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    val_u32 &= ~(0xf << 16);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, val_u32);

    btdrv_delay_us(50);

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    val_u32 |= (0xa << 16);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, val_u32);
}

static void iq_cali_by_phaseshift(float Z_1[], float Z_2[], float phi1, float phi2, uint8_t level_sel, uint8_t band, uint16_t channel)
{
    uint32_t IQ_cali_pre;
    if (band == BAND_2G) {
        IQ_cali_pre = BTDIGITAL_REG(TX_IQCOMP_ADDR_2G + 0x8 + 4*channel);
    }
    else if (band == BAND_5G) {
        IQ_cali_pre = BTDIGITAL_REG(TX_IQCOMP_ADDR_5G + 4 * channel);
    }

    uint16_t ugain_pre = IQ_cali_pre & 0x3fff;
    uint16_t uphase_pre = (IQ_cali_pre >> 16) & 0x3fff;
    int comp_gain_pre = (int)ugain_pre;
    int comp_phase_pre = (int)uphase_pre;
    comp_gain_pre = (comp_gain_pre < 8192) ? comp_gain_pre : comp_gain_pre - 16384;
    comp_phase_pre = (comp_phase_pre < 8192) ? comp_phase_pre : comp_phase_pre - 16384;
    float c_eq1, c_eq2, c_eq3, c_eq4;
    float v_eps[4] = {0, 0, 0, 0};
    float epsilon_t, theta_t;
    // float epsilon_r, theta_r;
    float iq_comp[4] = {0, 0, 0, 0};
    // uint16_t comp;
    int16_t comp_gain ,comp_phase;
    int total_comp_gain, total_comp_phase;
    c_eq1 = (Z_1[0] - Z_1[3]) / (Z_1[0] + Z_1[3]);
    c_eq2 = (2 * Z_1[1]) / (Z_1[0] + Z_1[3]);
    c_eq3 = (Z_2[0] - Z_2[3]) / (Z_2[0] + Z_2[3]);
    c_eq4 = (2 * Z_2[1]) / (Z_2[0] + Z_2[3]);
    float Mat[][4] = {{(float)cos(2 * phi1), 1,  (float)sin(2  * phi1) ,  0},
                      {(float)sin(2 * phi1), 0, -((float)cos(2 * phi1)), -1},
                      {(float)cos(2 * phi2), 1,  (float)sin(2  * phi2) ,  0},
                      {(float)sin(2 * phi2), 0, -((float)cos(2 * phi2)), -1}};
    float r[4] = {c_eq1, c_eq2, c_eq3, c_eq4};
    invN(Mat,Mat,N_TXIQ);

    for (int i = 0; i < N_TXIQ; i++) {  //N_TXIQ is the matrix order
        v_eps[i] = 0.0;
        for (int j = 0; j < N_TXIQ; j++) {
            v_eps[i] += Mat[i][j] * r[j];
        }
    }
    epsilon_t = v_eps[0];
    theta_t = v_eps[2];
    float numQ_tx[4] = { (1 + epsilon_t / 2)*((float)cos(theta_t / 2)), -((float)sin(theta_t/2)),
                        -((float)sin(theta_t/2)), (1-epsilon_t/2)*((float)cos(theta_t/2)) };
    //inv2_txiq(numQ_tx,iq_comp);
    inv2(numQ_tx, iq_comp);
    comp_gain = (int16_t)round((iq_comp[0] - 1) * 2048 * 4);
    comp_phase = -((int16_t)round((iq_comp[1]) * 2048 * 4));
    iq_comp_val[0] = comp_gain + comp_gain_pre;
    iq_comp_val[1] = comp_phase + comp_phase_pre;

    if (band == BAND_5G)
    {
        iq_comp_val_5g[channel][0] = iq_comp_val[0];
        iq_comp_val_5g[channel][1] = iq_comp_val[1];
    }

    int tmp_comp_gain = comp_gain;
    int tmp_comp_phase = comp_phase;

    total_comp_gain = tmp_comp_gain + comp_gain_pre;
    total_comp_phase = tmp_comp_phase + comp_phase_pre;
#if DC_IQ_CALI_DEBUG_FE
    BT_DRV_TRACE(1, "[TxIQ] comp_gain = %d, comp_ph=%d", tmp_comp_gain, tmp_comp_phase);
    BT_DRV_TRACE(1, "[TxIQ] tota_gain = %d, tota_ph=%d", total_comp_gain, total_comp_phase);
#endif
    total_comp_gain = (total_comp_gain < 0) ? (total_comp_gain + 16384) : total_comp_gain;
    total_comp_phase = (total_comp_phase < 0) ? (total_comp_phase + 16384) : total_comp_phase;

    uint16_t uphase = (uint16_t)total_comp_phase;
    uint16_t ugain = (uint16_t)total_comp_gain;
    set_tx_iq4_polar(ugain, uphase, band, channel);
}

static void bt_dc_cali(uint8_t band, uint16_t channel)
{
    float rx_dc_re = 0, rx_dc_im = 0, sigma_re_dc = 0, sigma_im_dc = 0;
    float rx_dc_re_delta = 0, rx_dc_im_delta = 0;
    float rx_dc_re_default = 0, rx_dc_im_default = 0;
    short reg_dc_re = 0, reg_dc_im = 0;
    unsigned short u_reg_dc_re = 0, u_reg_dc_im = 0;
    short rad_sf = 4;
    int radius = 140*rad_sf;

    float diag_v0 = 0.002321995464853*1; //R=140*4, this value need /65536 further
    float diag_v1 = 7.281777777778422e+02; //R=140*4, this value need /65536 further

    float vec_y[6] = {0, 0, 0, 0, 0, 0};

    int opt_txdc_i = 0;
    int opt_txdc_q = 0;
    int temp_opt_txdc_i = 0;
    int temp_opt_txdc_q = 0;
    uint32_t val_u32 = 0;
    uint32_t DC_COMP_ADDR;
    uint16_t channel_sub = 0;
    // store regs to local array

    val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
    val_u32 |= (0x1 << 28);
    val_u32 &= ~(0x1 << 29);
    BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);

    uint16_t rf_size = sizeof(dc_cali_rf_reg_back) / sizeof(dc_cali_rf_reg_back[0]);
    uint16_t dig_size = sizeof(dc_cali_dig_reg_back) / sizeof(dc_cali_dig_reg_back[0]);
    reg_restore_pre(dc_cali_dig_reg_back, dig_size);
    rf_reg_restore_pre(dc_cali_rf_reg_back, rf_size);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000);

    if (band == BAND_2G) {
        DC_COMP_ADDR = TX_DCCOMP_ADDR_2G;
        rf_reg_ini_by_table(dc_rf_reg_tmx_off_2g, 1);
        channel_sub = channel;
    }
    else if (band == BAND_5G) {
        DC_COMP_ADDR = TX_DCCOMP_ADDR_5G + channel * 4;
        channel_sub =  hdt_5g_frq_table[channel][1] % 128;
        rf_reg_ini_by_table(dc_rf_reg_tmx_off_5g, 1);
    } else {
        ASSERT(0, "%s, invalid band=%d", __func__, band);
    }

#if DC_CALI_DEBUG
    BT_DRV_TRACE(1, "%s L%d Close txmixer", __FUNCTION__, __LINE__);
#endif
    rx_dc_re_default = 0.0;
    rx_dc_im_default = 0.0;

    val_u32 = BTDIGITAL_REG(TX_TONE_GEN_ADDR); // tx tone 1 en, tone gain 0
    val_u32 &= ~(0x3f << 0);
    val_u32 |=  (0x11 << 0);
    val_u32 &= ~(0x3ff << 16);
    val_u32 |=  (0x0 << 16);
    BTDIGITAL_REG_WR(TX_TONE_GEN_ADDR, val_u32);

    val_u32 = BTDIGITAL_REG(DC_COMP_ADDR);
    val_u32 &= ~(0xfffffff << 0);
    BTDIGITAL_REG_WR(DC_COMP_ADDR, val_u32);


    for (int ii = 0; ii < 16; ii ++) {
        bt_rf_calc_dc(&rx_dc_re, &rx_dc_im, &sigma_re_dc, &sigma_im_dc, 0, channel_sub);
        btdrv_delay_us(10);
#if DC_CALI_DEBUG
        BT_DRV_TRACE(1, "txdc_info  %d %d %d %d", (int)round(rx_dc_re * 1000000), (int)round(rx_dc_im * 1000000), (int)round(sigma_re_dc * 1000000), (int)round(sigma_im_dc * 1000000));
#endif
        rx_dc_re_default += rx_dc_re;
        rx_dc_im_default += rx_dc_im;
    }
    rx_dc_re_default /= 16.0;
    rx_dc_im_default /= 16.0;

    if (band == BAND_2G) {
        rf_reg_ini_by_table(dc_rf_reg_tmx_on_2g, 1);
    } else {
        rf_reg_ini_by_table(dc_rf_reg_tmx_on_5g, 1);
    }

    btdrv_delay_us(100);

    for (int t0 = 0; t0 < 360; t0 += 4) {
        reg_dc_re = (short)floor(radius * cos(t0 * 3.1415926 / 180.0) + (double)0.5);//128.0
        reg_dc_im = (short)floor(radius * sin(t0 * 3.1415926 / 180.0) + (double)0.5);
        u_reg_dc_re = (reg_dc_re >= 0) ? reg_dc_re : (reg_dc_re + 16384);
        u_reg_dc_im = (reg_dc_im >= 0) ? reg_dc_im : (reg_dc_im + 16384);

        val_u32 = BTDIGITAL_REG(DC_COMP_ADDR);
        val_u32 &= ~(0xfffffff << 0);
        val_u32 |= (u_reg_dc_re + u_reg_dc_im * 16384);
        BTDIGITAL_REG_WR(DC_COMP_ADDR, val_u32);

        btdrv_delay_us(10);
        bt_rf_calc_dc(&rx_dc_re, &rx_dc_im, &sigma_re_dc, &sigma_im_dc, 0, channel_sub);

        rx_dc_re_delta = rx_dc_re - rx_dc_re_default;
        rx_dc_im_delta = rx_dc_im - rx_dc_im_default;
#if DC_CALI_DEBUG
        float pwr;
        pwr = rx_dc_re_delta*rx_dc_re_delta + rx_dc_im_delta*rx_dc_im_delta;
        BT_DRV_TRACE(1, "pwr_vs_theta: %d %d %d %d %d %d", t0 / 4, (int)pwr, (int)round(rx_dc_re * 1000000), (int)round(rx_dc_im * 1000000), reg_dc_re, reg_dc_im);
        btdrv_delay(1);
#endif
        vec_y[0] += (float)reg_dc_re*rx_dc_re_delta + (float)reg_dc_im*rx_dc_im_delta;
        vec_y[1] += -(float)reg_dc_im*rx_dc_re_delta + (float)reg_dc_re*rx_dc_im_delta;
        vec_y[2] += (float)reg_dc_re*rx_dc_re_delta - (float)reg_dc_im*rx_dc_im_delta;
        vec_y[3] += (float)reg_dc_im*rx_dc_re_delta + (float)reg_dc_re*rx_dc_im_delta;
        vec_y[4] += (rx_dc_re_delta);
        vec_y[5] += (rx_dc_im_delta);
    }

    vec_y[0] = vec_y[0]*diag_v0/65536;
    vec_y[1] = vec_y[1]*diag_v0/65536;
    vec_y[2] = vec_y[2]*diag_v0/65536;
    vec_y[3] = vec_y[3]*diag_v0/65536;
    vec_y[4] = vec_y[4]*diag_v1/65536;
    vec_y[5] = vec_y[5]*diag_v1/65536;

    float mat_B[4] = { 0 };  // 2x2
    float inv_mat_B[4] = { 0 };  // 2x2
    float opt_txdc[2];
    float vec_k[2] = { -vec_y[4], -vec_y[5] };
    mat_B[0] = vec_y[0] + vec_y[2];
    mat_B[1] = vec_y[3] - vec_y[1];
    mat_B[2] = vec_y[3] + vec_y[1];
    mat_B[3] = vec_y[0] - vec_y[2];

    inv2(mat_B, inv_mat_B);
    mat_mul(inv_mat_B, vec_k, opt_txdc, 2, 2, 1);

    temp_opt_txdc_i += (int)floor(opt_txdc[0] + 0.5);
    temp_opt_txdc_q += (int)floor(opt_txdc[1] + 0.5);
    opt_txdc_i = temp_opt_txdc_i;
    opt_txdc_q = temp_opt_txdc_q;

    opt_txdc_i = (opt_txdc_i < 0) ? (opt_txdc_i + 16384) : opt_txdc_i;
    opt_txdc_q = (opt_txdc_q < 0) ? (opt_txdc_q + 16384) : opt_txdc_q;

    uint16_t val_opt_i = (uint16_t)opt_txdc_i;
    uint16_t val_opt_q = (uint16_t)opt_txdc_q;
    BT_DRV_TRACE(1, "opt_txdc_i: %d opt_txdc_q: %d ", (int)temp_opt_txdc_i, (int)temp_opt_txdc_q);
    dc_comp_val[0] = val_opt_i;
    dc_comp_val[1] = val_opt_q;

    if (band == BAND_2G) {
        dc_comp_val[0] = val_opt_i;
        dc_comp_val[1] = val_opt_q;
    }
    else if (band == BAND_5G) {
        dc_comp_val_5g[channel][0] = val_opt_i;
        dc_comp_val_5g[channel][1] = val_opt_q;
    } else {
        dc_comp_val[0] = val_opt_i;
        dc_comp_val[1] = val_opt_q;
    }

   reg_restore_post(dc_cali_dig_reg_back, dig_size);
   rf_reg_restore_post(dc_cali_rf_reg_back, rf_size);

    val_u32 = BTDIGITAL_REG(DC_COMP_ADDR);
    val_u32 &= ~(0xfffffff << 0);
    val_u32 |= ((val_opt_i & 0x3fff) << 0);
    val_u32 |= ((val_opt_q & 0x3fff) << 14);
    BTDIGITAL_REG_WR(DC_COMP_ADDR, val_u32);
}

static void bt_iq_cali(int iqcomp_rst, uint8_t band, uint16_t channel)
{
    uint32_t val_u32;
    uint32_t IQ_COMP_ADDR = 0;
    uint16_t channel_sub = 0;
    float Z0[4];
    float Z1[4];
    float phi0;
    float phi1;
    phi0 = iq_cali_phi[0];
    phi1 = iq_cali_phi[1];
    uint8_t cali_flag = 0;
    if (band == BAND_2G) {
        IQ_COMP_ADDR = TX_IQCOMP_ADDR_2G + 0x8 + channel * 4;
        channel_sub = channel;
    } else if (band == BAND_5G) {
        IQ_COMP_ADDR = TX_IQCOMP_ADDR_5G + channel * 4;
        channel_sub = hdt_5g_frq_table[channel][1] % 128;
    } else {
        ASSERT(0, "%s, invalid band=%d", __func__, band);
    }

    if (iqcomp_rst == 1) {
        val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
        val_u32 |= (0x1 << 28);
        val_u32 &= ~(0x1 << 29);
        BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);
        BTDIGITAL_REG_WR(IQ_COMP_ADDR, 0x0);
        val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
        val_u32 |= (0x1 << 28);
        val_u32 &= ~(0x1 << 29);
        BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);
    }

    uint16_t rf_size = sizeof(iq_cali_step_rf_reg_back) / sizeof(iq_cali_step_rf_reg_back[0]);
    uint16_t dig_size = sizeof(iq_cali_step_dig_reg_back) / sizeof(iq_cali_step_dig_reg_back[0]);
    reg_restore_pre(iq_cali_step_dig_reg_back, dig_size);
    rf_reg_restore_pre(iq_cali_step_rf_reg_back, rf_size);

    if (band == BAND_2G) {
        rf_reg_ini_by_table(iq_rf_reg_phase_a, 2);
    } else if (band == BAND_5G) {
        rf_reg_ini_by_table(iq_rf_reg_phase_a_5g, 3);
    }

    if (iqcomp_rst == 1) {
        phi0 = bt_rf_process_rand_hwacc(0, cali_flag, channel_sub);//only execute at 1st time
        iq_cali_phi[0] = phi0;
    }

    bt_rf_process_tone_hwacc_txmem(Z0, cali_flag, channel_sub);

    if (band == BAND_2G) {
        rf_reg_ini_by_table(iq_rf_reg_phase_b, 2);
    } else if (band == BAND_5G) {
        rf_reg_ini_by_table(iq_rf_reg_phase_b_5g, 3);
    }

    if (iqcomp_rst == 1) {
        phi1 = bt_rf_process_rand_hwacc(0, cali_flag, channel_sub);
        iq_cali_phi[1] = phi1;
    }
    bt_rf_process_tone_hwacc_txmem(Z1, cali_flag, channel_sub);
    iq_cali_by_phaseshift(Z0, Z1, phi0, phi1, /*level_sel*/0, band, channel);

    reg_restore_post(iq_cali_step_dig_reg_back, dig_size);
    rf_reg_restore_post(iq_cali_step_rf_reg_back, rf_size);
}

void dc_iq_calib_1505_2g(uint16_t channel)
{
    uint32_t time_start = hal_sys_timer_get();

    BT_DRV_TRACE(1,"################dc_iq_calib_1505 start");
    uint16_t rf_size = sizeof(dpd_rf_reg_back) / sizeof(dpd_rf_reg_back[0]);
    uint16_t dig_size = sizeof(dpd_dig_reg_back) / sizeof(dpd_dig_reg_back[0]);
    reg_restore_pre(dpd_dig_reg_back, dig_size);
    rf_reg_restore_pre(dpd_rf_reg_back,rf_size);
    uint16_t rf_size_agc_back = sizeof(agc_i2v_nobypass_rf_reg_back) / sizeof(agc_i2v_nobypass_rf_reg_back[0]);
    rf_reg_restore_pre(agc_i2v_nobypass_rf_reg_back, rf_size_agc_back);
    uint16_t rf_size_b = sizeof(dpd_rf_reg_ini) / sizeof(dpd_rf_reg_ini[0]);
    uint16_t dig_size_b = sizeof(dpd_dig_reg_ini) / sizeof(dpd_dig_reg_ini[0]);
    reg_ini_by_table(dpd_dig_reg_ini, dig_size_b);
    rf_reg_ini_by_table(dpd_rf_reg_ini, rf_size_b);
    uint16_t rf_size_agc_ini = sizeof(agc_i2v_nobypass_rf_reg_ini) / sizeof(agc_i2v_nobypass_rf_reg_ini[0]);
    rf_reg_ini_by_table(agc_i2v_nobypass_rf_reg_ini, rf_size_agc_ini);

    bt_dc_cali(BAND_2G, channel);
    // BT_DRV_TRACE(1,"store dc cali comp value = %d, %d", dc_comp_val[0], dc_comp_val[1]);


    bt_iq_cali(1, BAND_2G, channel);
    bt_iq_cali(0, BAND_2G, channel);
    bt_iq_cali(0, BAND_2G, channel);
    // BT_DRV_TRACE(1,"store iq cali comp value = %d, %d", iq_comp_val[0], iq_comp_val[1]);

    BT_DRV_TRACE(1,"-------------------dc_iq_calib_1505 end");
    rf_reg_restore_post(agc_i2v_nobypass_rf_reg_back, rf_size_agc_back);
    reg_restore_post(dpd_dig_reg_back, dig_size);
    rf_reg_restore_post(dpd_rf_reg_back,rf_size);
    BT_DRV_TRACE(1,"use time: %d ms", __TICKS_TO_MS(hal_sys_timer_get()-time_start));
}

void dc_iq_reg_fullband_2g(void)
{
    uint32_t val_u32;
    uint32_t addr_comp_iq = TX_IQCOMP_ADDR_2G;
    uint32_t comp_iq_u32 = 0;

    val_u32 = BTDIGITAL_REG(TX_DCCOMP_ADDR_2G);
    val_u32 &= ~(0xfffffff << 0);
    val_u32 |=  (dc_comp_val[0] | (dc_comp_val[1] << 14));
    BTDIGITAL_REG_WR(TX_DCCOMP_ADDR_2G, val_u32);

    // set iq calib val
    val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
    val_u32 &= ~(0x1 << 29);
    val_u32 |=  (0x1 << 28);
    BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);

    comp_iq_u32 = BTDIGITAL_REG((TX_IQCOMP_ADDR_2G + 0x8));

    for (int i = 0; i < 128; i++) {
        BTDIGITAL_REG_WR(addr_comp_iq + 4 * i, comp_iq_u32);
    }

    val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
    val_u32 &= ~(0x1 << 29);
    val_u32 |=  (0x1 << 30);
    val_u32 &= ~(0x1 << 28);
    BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);
}

void bt_5g_channel_set(uint16_t channel)
{
    ASSERT(channel < ARRAY_SIZE(hdt_5g_frq_table), "%s: invalid channel=%d", __func__, channel);

    uint16_t channel_main = hdt_5g_frq_table[channel][1] / 128;
    uint32_t val_u32;
    val_u32 = BTDIGITAL_REG(TX_5G_FREQ_WORD);
    val_u32 &= ~(0xF << 28);
    val_u32 |=  ((channel_main & 0xF) << 28);
    BTDIGITAL_REG_WR(TX_5G_FREQ_WORD, val_u32);
}

void dc_iq_calib_1505_5g_by_channel(uint16_t channel)
{
    uint16_t rf_size = sizeof(dpd_rf_reg_back_5g) / sizeof(dpd_rf_reg_back_5g[0]);
    uint16_t dig_size = sizeof(dpd_dig_reg_back_5g) / sizeof(dpd_dig_reg_back_5g[0]);
    reg_restore_pre(dpd_dig_reg_back_5g, dig_size);
    rf_reg_restore_pre(dpd_rf_reg_back_5g, rf_size);

    uint16_t rf_size_b = sizeof(dpd_rf_reg_ini_5g) / sizeof(dpd_rf_reg_ini_5g[0]);
    uint16_t dig_size_b = sizeof(dpd_dig_reg_ini_5g) / sizeof(dpd_dig_reg_ini_5g[0]);
    reg_ini_by_table(dpd_dig_reg_ini_5g, dig_size_b);
    rf_reg_ini_by_table(dpd_rf_reg_ini_5g, rf_size_b);

    bt_5g_channel_set(channel);

    bt_dc_cali(BAND_5G, channel);
    // BT_DRV_TRACE(1,"store dc cali comp value = %d, %d", dc_comp_val[0], dc_comp_val[1]);

    bt_iq_cali(1, BAND_5G, channel);
    bt_iq_cali(0, BAND_5G, channel);
    bt_iq_cali(0, BAND_5G, channel);
    // BT_DRV_TRACE(1,"store iq cali comp value = %d, %d", iq_comp_val[0], iq_comp_val[1]);

    reg_restore_post(dpd_dig_reg_back_5g, dig_size);
    rf_reg_restore_post(dpd_rf_reg_back_5g, rf_size);
}

void dc_iq_calib_1505_5g(void)
{
    uint32_t time_start = hal_sys_timer_get();

    BT_DRV_TRACE(1,"################dc_iq_calib_1505 5g full band start");
    for (int8_t channel = 0; channel < 15; channel++) {
        dc_iq_calib_1505_5g_by_channel(channel);
    }
    BT_DRV_TRACE(1,"-------------------dc_iq_calib_1505 5g full band end");

    BT_DRV_TRACE(1,"use time: %d ms", __TICKS_TO_MS(hal_sys_timer_get()-time_start));
}

void dc_iq_reg_fullband_5g(void)
{
    uint32_t val_u32;

    for (int idx = 0; idx < BT_5G_CHAN_NUM; idx++) {
        val_u32 = BTDIGITAL_REG(TX_DCCOMP_ADDR_5G + idx * 4);
        val_u32 &= ~(0xfffffff << 0);
        val_u32 |= dc_comp_val_5g[idx][0] & 0x3FFF;
        val_u32 |= (dc_comp_val_5g[idx][1] & 0x3FFF) << 14;
        BTDIGITAL_REG_WR(TX_DCCOMP_ADDR_5G + idx * 4, val_u32);
        if (idx == (BT_5G_CHAN_NUM - 1)) {
            val_u32 = BTDIGITAL_REG(TX_DCCOMP_ADDR_5G + TX_DCCOMP_CHAN15_FALLBACK_OFFSET);
            val_u32 &= ~(0xfffffff << 4);
            val_u32 |= (dc_comp_val_5g[idx][0] & 0x3FFF) << 4;
            val_u32 |= (dc_comp_val_5g[idx][1] & 0x3FFF) << 18;
            BTDIGITAL_REG_WR(TX_DCCOMP_ADDR_5G + TX_DCCOMP_CHAN15_FALLBACK_OFFSET, val_u32);
        }
    }

    // set iq calib val
    val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
    val_u32 &= ~(0x1 << 30);
    val_u32 &= ~(0x1 << 29);
    val_u32 |=  (0x1 << 28);
    BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);

    for (int idx = 0; idx < BT_5G_CHAN_NUM; idx++) {
        val_u32 = BTDIGITAL_REG(TX_IQCOMP_ADDR_5G + idx * 4);
        val_u32 = (iq_comp_val_5g[idx][0] & 0xFFFF) | ((iq_comp_val_5g[idx][1] & 0xFFFF) << 16);
        // BT_DRV_TRACE(1,"store iq cali comp value = %d, %d", iq_comp_val_5g[idx][0], iq_comp_val_5g[idx][1]);
        BTDIGITAL_REG_WR(TX_IQCOMP_ADDR_5G + idx * 4, val_u32);
        if (idx == (BT_5G_CHAN_NUM - 1)) {
            BTDIGITAL_REG_WR(TX_IQCOMP_ADDR_5G + TX_IQCOMP_CHAN15_FALLBACK_OFFSET, val_u32);
        }
    }


    val_u32 = BTDIGITAL_REG(TX_IQ_COMP_EN_CTL);
    val_u32 &= ~(0x1 << 29);
    val_u32 |=  (0x1 << 30);
    val_u32 &= ~(0x1 << 28);
    BTDIGITAL_REG_WR(TX_IQ_COMP_EN_CTL, val_u32);
}

#endif
#endif

