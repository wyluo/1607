/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "ddr.h"
#include "plat_addr_map.h"

#include "plat_types.h"
#include "hal_trace.h"
#include "hal_timer.h"

#if (DDRPLL_MHZ >= 400)
#define DDR_TRAINING
#endif

#ifndef DDR_OFF_CHIP
#if (DDRPLL_MHZ >= 1200)
#define ODT_DISABLE
#endif
#else
#define ODT_DISABLE
#endif

#define PSRAMIP_WITH_ANAPHY

/// lower power entry config
#define LP_WHEN_IDLE            0
#define LP_IDLE_PHY_LP_MODE     0
#define LP_WHEN_PD              0
#define LP_PD_PHY_LP_MODE       0
#define LP_WHEN_SREF            1
#define LP_SREF_PHY_LP_MODE     3
#define LP_WHEN_DPD             0
#define LP_DPD_PHY_LP_MODE      0
#define LP_WHEN_SREF_PD         0
#define LP_PD_PHY_LP_MODE       0

#define DDR_RUN_FREQ_MHZ   DDRPLL_MHZ

// mr0

// mr1
#define MR1_DLL_ENABLE              (1 << 0)
#define MR1_OUTPUT_DRV_SHIFT        (1)
#define MR1_OUTPUT_DRV_MASK         (0x3 << MR1_OUTPUT_DRV_SHIFT)
#define MR1_OUTPUT_DRV(n)           BITFIELD_VAL(MR1_OUTPUT_DRV, (n))
#define MR1_AL_SHIFT                (3)
#define MR1_AL_MASK                 (0x3 << MR1_AL_SHIFT)
#define MR1_AL(n)                   BITFIELD_VAL(MR1_AL, (n))
#define MR1_WRITE_LEVELING_ENABLE   (1 << 5)
#define MR1_RTT_NOM_SHIFT           (6)
#define MR1_RTT_NOM_MASK            (0x7 << MR1_RTT_NOM_SHIFT)
#define MR1_RTT_NOM(n)              BITFIELD_VAL(MR1_RTT_NOM, (n))
#define MR1_TDQS_ENABLE             (1 << 9)
#define MR1_QOFF_ENABLE             (1 << 10)
#define MR1_RX_CTLE_SHIFT           (11)
#define MR1_RX_CTLE_MASK            (0x7 << MR1_RX_CTLE_SHIFT)
#define MR1_RX_CTLE(n)              BITFIELD_VAL(MR1_RX_CTLE, (n))

// mr2
#define MR2_CWL_SHIFT               (0)
#define MR2_CWL_MASK                (0x7 << MR2_CWL_SHIFT)
#define MR2_CWL(n)                  BITFIELD_VAL(MR2_CWL, (n))
#define MR2_LP_ASR_SHIFT            (3)
#define MR2_LP_ASR_MASK             (0x3 << MR2_LP_ASR_SHIFT)
#define MR2_LP_ASR(n)               BITFIELD_VAL(MR2_LP_ASR, (n))
#define MR2_RTT_WR_SHIFT            (5)
#define MR2_RTT_WR_MASK             (0x7 << MR2_RTT_WR_SHIFT)
#define MR2_RTT_WR(n)               BITFIELD_VAL(MR2_RTT_WR, (n))
#define MR2_WRITE_CRC               (1 << 8)

#define MR2_CWL_9                   (0)
#define MR2_CWL_10                  (1)
#define MR2_CWL_11                  (2)
#define MR2_CWL_12                  (3)
#define MR2_CWL_14                  (4)
#define MR2_CWL_16                  (5)
#define MR2_CWL_18                  (6)
#define MR2_CWL_20                  (7)
#define MR2_LP_ASR_MANUAL_NORMAL    (0)
#define MR2_LP_ASR_MANUAL_REDUCED   (1)
#define MR2_LP_ASR_MANUAL_EXTENDED  (2)
#define MR2_LP_ASR_SASR_MODE        (3)
#define MR2_RTT_WR_DYN_ODT_OFF      (0)
#define MR2_RTT_WR_RZQ_DIV_2        (1)
#define MR2_RTT_WR_RZQ_DIV_1        (2)
#define MR2_RTT_WR_HIZ              (3)
#define MR2_RTT_WR_RZQ_DIV_3        (4)
#define MR2_RTT_WR_RES              (5)
#define MR2_WRITE_CRC_DISABLE       (0)
#define MR2_WRITE_CRC_ENABLE        (1)

// mr3
#define MR3_MPR_PAGE_SHIFT              (0)
#define MR3_MPR_PAGE_MASK               (0x3 << MR3_MPR_PAGE_SHIFT)
#define MR3_MPR_PAGE(n)                 BITFIELD_VAL(MR3_MPR_PAGE, (n))
#define MR3_MPR_OP                      (1 << 2)
#define MR3_MPR_GEARDOWN_MODE           (1 << 3)
#define MR3_MPR_PRE_DRAM_ADDR           (1 << 4)
#define MR3_MPR_TEMP_READ_ENABLE        (1 << 5)
#define MR3_MPR_FINE_REFRESH_SHIFT      (6)
#define MR3_MPR_FINE_REFRESH_MASK       (0x7 << MR3_MPR_FINE_REFRESH_SHIFT)
#define MR3_MPR_FINE_REFRESH(n)         BITFIELD_VAL(MR3_MPR_FINE_REFRESH, (n))
#define MR3_WRITE_CMD_LAT_CRC_DM_SHIFT  (9)
#define MR3_WRITE_CMD_LAT_CRC_DM_MASK   (0x3 << MR3_WRITE_CMD_LAT_CRC_DM_SHIFT)
#define MR3_WRITE_CMD_LAT_CRC_DM(n)     BITFIELD_VAL(MR3_WRITE_CMD_LAT_CRC_DM, (n))
#define MR3_MPR_READ_FORMAT_SHIFT       (11)
#define MR3_MPR_READ_FORMAT_MASK        (0x3 << MR3_MPR_READ_FORMAT_SHIFT)
#define MR3_MPR_READ_FORMAT(n)          BITFIELD_VAL(MR3_MPR_READ_FORMAT, (n))


// mr4
#define MR4_RFU                         1 << 0
#define MR4_PD_MODE                     1 << 1
#define MR4_TEMP_CTRL_RF_RANGE          1 << 2
#define MR4_TRMP_CTRL_RF_MODE           1 << 3
#define MR4_VREF_MONITOR                1 << 4
#define MR4_SPPR                        1 << 5
#define MR4_CAL_SHIFT                   6
#define MR4_CAL_MASK                    (0x7 << MR4_CAL_SHIFT)
#define MR4_CAL(n)                      BITFIELD_VAL(MR4_CAL, (n))
#define MR4_SF_ABORT                    1 << 9
#define MR4_READ_PRE_TR                 1 << 10
#define MR4_READ_PRE                    1 << 11
#define MR4_WRITE_PRE                   1 << 12
#define MR4_HPPR                        1 << 13

enum {
        DDR4_PAD_CS_N = 0,
        DDR4_PAD_CKE_N,
        DDR4_PAD_CLK_N,
        DDR4_PAD_ACT_N,
        DDR4_PAD_CKE1_N,
        DDR4_PAD_ODT1_N, //5
        DDR4_PAD_BA0,
        DDR4_PAD_BA1,
        DDR4_PAD_BG0,
        DDR4_PAD_CA0,
        DDR4_PAD_CA1, //10
        DDR4_PAD_CA2,
        DDR4_PAD_CA3,
        DDR4_PAD_CA4,
        DDR4_PAD_CA5,
        DDR4_PAD_CA6, //15
        DDR4_PAD_CA7,
        DDR4_PAD_CA8,
        DDR4_PAD_CA9,
        DDR4_PAD_CA10,
        DDR4_PAD_CA11, //20
        DDR4_PAD_CA12,
        DDR4_PAD_CA13,
        DDR4_PAD_CA14,
        DDR4_PAD_WE_N = DDR4_PAD_CA14,
        DDR4_PAD_CA15,
        DDR4_PAD_CAS_N = DDR4_PAD_CA15,
        DDR4_PAD_CA16, //25
        DDR4_PAD_RAS_N = DDR4_PAD_CA16,
        DDR4_PAD_CS1_N,
        DDR4_PAD_ODT_N, //27
        DDR4_PAD_NC,
    };

enum {
        DDR4_DLY_CS = 0,
        DDR4_DLY_CKE,
        DDR4_DLY_CLK,
        DDR4_DLY_CA0,
        DDR4_DLY_CA1,
        DDR4_DLY_CA2, //5
        DDR4_DLY_CA3,
        DDR4_DLY_CA4,
        DDR4_DLY_CA5,
        DDR4_DLY_CA6,
        DDR4_DLY_CA7, //10
        DDR4_DLY_CA8,
        DDR4_DLY_CA9,
        DDR4_DLY_ODT,
        DDR4_DLY_CS1,
        DDR4_DLY_CLK1, //15
        DDR4_DLY_CKE1,
        DDR4_DLY_CA10,
        DDR4_DLY_CA11,
        DDR4_DLY_CA12,
        DDR4_DLY_CA13, //20
        DDR4_DLY_CA14,
        DDR4_DLY_CA15,
        DDR4_DLY_CA16,
        DDR4_DLY_BG0,
        DDR4_DLY_BA0, //25
        DDR4_DLY_BA1,
        DDR4_DLY_ODT1, //27
    };


uint32_t ddr4_dq_covert_on_chip(uint32_t dq);
uint32_t ddr4_dq_covert_off_chip(uint32_t dq);
void ddr4_mpr_test(void);
void ddr_pin_mux_read_fifo(void);
void ddr_pin_mux_on_chip(void);
void ddr_ca_dly_set(int c, uint32_t dly);
void ddr_rx_dq_dly_set(uint32_t dly);

#if defined(DDR_OFF_CHIP) && !defined(SIMU)
#define DQ_CONVERT ddr4_dq_covert_off_chip
#else
#define DQ_CONVERT ddr4_dq_covert_on_chip
#endif

struct DDRC_T     *ddr_mc         = (struct DDRC_T *)DSP_DDRCFG_BASE;
struct DDRC_ADD_T *ddr_mc_add     = (struct DDRC_ADD_T *)(DSP_DDRCFG_BASE | (1 << 12));
struct DDR_PHY_T  *ddr_phy        = (struct DDR_PHY_T *)(DSP_DDRCFG_BASE | (2 << 12));
struct DDR_ANA_T  *ddr_anaphy     = (struct DDR_ANA_T *)(DSP_DDRCFG_BASE | (3 << 12));
struct DDR_ANA_T  *ddr_anaphy_ch1 = (struct DDR_ANA_T *)(DSP_DDRCFG_BASE | (3 << 12) | (1 << 11));

uint32_t  ddr_cfg_clk = DDR_RUN_FREQ_MHZ *1000000;
uint32_t  ddr_run_clk = DDR_RUN_FREQ_MHZ * 1000000;

static struct DDR_TIMING_T ddr4_timing;
static struct DDR_CONFIG_TIMING_T ddr4_config_timing;
static struct DDR_RUN_TIMING_T ddr_run_timing[1] = {};

static uint32_t g_range = 3;

POSSIBLY_UNUSED static uint32_t g_odt_en_offset = 3;

static struct DDR_DEVICE_DETAILS_T ddr_device_w66b = {
    .io_width    = 16,  //MACRO
    .column_bits = 10,
    .row_bits    = 14,
    .bank_num    = 8,
    .channel_num = 1,
    .manufacturer = "NT",
};

void ddr_register(struct DDR_TIMING_T *ddr4,
                struct DDR_DEVICE_DETAILS_T  *d,
                struct DDR_CONFIG_TIMING_T *c,
                struct DDR_RUN_TIMING_T *r)
{
    ddr4->ddr_device_detail = d;
    ddr4->config_timing = c;
    ddr4->run_timing = r;
}

void ddr_config_timing_init(uint32_t clk, struct DDR_CONFIG_TIMING_T *c)
{
    c->t_pu1_nck = T_NS_TO_CYCLE_NUM(clk, T_LP_PU1);
    c->t_pu2_nck = T_NS_TO_CYCLE_NUM(clk, T_LP_PU2);
    c->t_pu3_nck = T_NS_TO_CYCLE_NUM(clk, T_LP_PU3);
    c->t_precharge_nck = T_NS_TO_CYCLE_NUM(clk, T_LP_PRECHARGE);
    c->t_wait_nck = 40;
    c->t_pad_nck =T_NS_TO_CYCLE_NUM(clk, T_LP_PAD);
    c->t_dll_lock_nck = T_NS_TO_CYCLE_NUM(clk, T_DLL_LOCK);
    c->t_cali_lock_nck = T_NS_TO_CYCLE_NUM(clk, T_CALI_LOCK);
    c->t_lp_pu_vddq_nck = T_MS_TO_CYCLE_NUM(clk, T_LP_PU_VDDQ / (1000 * 1000));

    DDR_PW_TIMING_DDR4(c, t_reset_l) = T_NS_TO_CYCLE_NUM(clk, 200000);
    DDR_PW_TIMING_DDR4(c, t_reset_h_min) = T_NS_TO_CYCLE_NUM(clk, 500000);
    DDR_PW_TIMING_DDR4(c, t_cksrx) = MAX(5, T_NS_TO_CYCLE_NUM(clk,10));
    DDR_PW_TIMING_DDR4(c, t_xpr) =  MAX(5, T_NS_TO_CYCLE_NUM(clk, 260 + 10));
    DDR_PW_TIMING_DDR4(c, t_mrd) = 8;
    DDR_PW_TIMING_DDR4(c, t_mod) = MAX(24, T_NS_TO_CYCLE_NUM(clk,22.512));
    DDR_PW_TIMING_DDR4(c, t_dllk) = clk <= 933000000 ? 597 : clk <= 1200000000 ? 768 : 1024;
    DDR_PW_TIMING_DDR4(c, t_zqinit) = 1024;

#ifndef ODT_DISABLE
    DDR_PW_TIMING_DDR4(c, init_mr0)  = clk <= 660000000 ? 0x110 : clk <= 800000000 ? 0x310 : clk <= 1066000000 ?0x730 :
        clk <= 1200000000 ? 0xB64 : clk <= 1333000000 ? 0xD70: clk <= 1466000000 ? 0xF74 : 0x2150;
    DDR_PW_TIMING_DDR4(c, init_mr1)  = 0x203;
    DDR_PW_TIMING_DDR4(c, init_mr2)  = clk <= 1066000000 ? 0xD0 : clk <= 1200000000 ? 0xE0 : clk <= 1333000000 ? 0xE8 :
        clk <= 1466000000 ? 0xF0 : 0xF0;
    DDR_PW_TIMING_DDR4(c, init_mr3)  = 0x220;
    DDR_PW_TIMING_DDR4(c, init_mr4)  = clk <= 1066000000 ? 0x8 : 0x1808;
    DDR_PW_TIMING_DDR4(c, init_mr5)  = 0x460;
    DDR_PW_TIMING_DDR4(c, init_mr6)  = clk <= 933000000 ? 0x400 : clk <= 1200000000 ? 0x800 : clk <= 1333000000 ? 0xc00 :
        0x1000;
#else
    // ODt disable
    DDR_PW_TIMING_DDR4(c, init_mr0)  = clk <= 660000000 ? 0x110 : clk <= 800000000 ? 0x310 : clk <= 1066000000 ? 0x730 :
        clk <= 1200000000 ? 0xB64 : clk <= 1333000000 ? 0xD70: clk <= 1466000000 ? 0xF74 : 0x2150;
    DDR_PW_TIMING_DDR4(c, init_mr1)  = 0x1;
    DDR_PW_TIMING_DDR4(c, init_mr2)  = clk <= 1066000000 ? 0xD0 : clk <= 1200000000 ? 0xE0 : clk <= 1333000000 ? 0xE8 :
        clk <= 1466000000 ? 0xF0 : 0xF0;
    DDR_PW_TIMING_DDR4(c, init_mr3)  = 0x220;
    DDR_PW_TIMING_DDR4(c, init_mr4)  = clk <= 1066000000 ? 0x8 : 0x1808; //1808
    DDR_PW_TIMING_DDR4(c, init_mr5)  = 0x5E0;   //0x420 disable  0x520 240 Ω  0x5E0 34Ω
    DDR_PW_TIMING_DDR4(c, init_mr6)  = clk <= 933000000 ? 0x400 : clk <= 1200000000 ? 0x800 : clk <= 1333000000 ? 0xc00 :
        0x1000;
#endif
}

void ddr_run_timing_init(uint32_t clk, struct DDR_RUN_TIMING_T *r)
{

    uint32_t t_wpre_pp;

    r[0].clk_freq = clk;
    r[0].t_wturn_nhalfck = 3;
    r[0].is_wpre_static = 1;
    r[0].t_wpre_nhalfck = clk <= 1066000000 ? 2 : 4;
    r[0].t_wpst_nhalfck = 3;
    t_wpre_pp = r[0].t_wturn_nhalfck + r[0].t_wpre_nhalfck;
    r[0].t_rpst_nhalfck = 1;
    r[0].t_dqsck0_nhalfck = 0 + (g_odt_en_offset * 2);
    r[0].t_rdgt_ext0_nhalfck = 1; ///
    r[0].t_dqsck1_nhalfck = 0 + (g_odt_en_offset * 2);
    r[0].t_rdgt_ext1_nhalfck = 1;

    r[0].t_bl_nck = 4;
    r[0].t_wl_nck = clk <= 933000000 ? 11 : clk <= 1066000000 ? 11 : clk <= 1200000000 ? 14 :
        clk <= 1333000000 ? 16 : clk <= 1466000000 ? 18 : 18;
    r[0].t_rl_nck = clk <= 933000000 ? 11 : clk <= 1066000000 ? 15 : clk <= 1200000000 ? 17 :
        clk <= 1333000000 ? 19 : clk <= 1466000000 ? 21 : 22;
    r[0].t_rl_nck = r[0].t_rl_nck + (clk <= 1066000000 ? 0 : 2);
    r[0].t_phywrdata_nck = DDR_DIV_CEIL(t_wpre_pp, 2);
    r[0].t_phywrlat_nck =  r[0].t_wl_nck - r[0].t_phywrdata_nck;

    r[0].t_rtp_nck = clk <= 660000000 ? 5 : clk <= 800000000 ? 6 : clk <= 1066000000 ? 8 :
        clk <= 1200000000 ? 10 : clk <= 1333000000 ? 11 : clk <= 1466000000 ? 12 : 13;
    r[0].t_ras_nck = T_NS_TO_CYCLE_NUM(clk, 32);
    r[0].t_rrd_nck = MAX(T_NS_TO_CYCLE_NUM(clk, 6), 4);
    r[0].t_rrd_l_nck = MAX(T_NS_TO_CYCLE_NUM(clk, 7.5), 4);
    r[0].t_rcd_nck = T_NS_TO_CYCLE_NUM(clk, 13.75);
    r[0].t_rppb_nck = T_NS_TO_CYCLE_NUM(clk, 13.75);
    r[0].t_rpab_nck = T_NS_TO_CYCLE_NUM(clk, 13.75);

    r[0].t_run_wr_nck = clk <= 660000000 ? 10 : clk <= 800000000 ? 12 : clk <= 1066000000 ? 16 :
        clk <= 1200000000 ? 20 : clk <= 1333000000 ? 22 : clk <= 1466000000 ? 24 : 26;
    r[0].t_run_wr_nck = r[0].t_wl_nck + r[0].t_bl_nck + r[0].t_run_wr_nck + 1;
    r[0].t_mod_nck = MAX(T_NS_TO_CYCLE_NUM(clk, 15), 24); // max(24nCK,1 5ns)
    r[0].t_mrd_nck = r[0].t_mod_nck;
    r[0].t_mrw_nck = r[0].t_mrd_nck;
    r[0].t_mrr_nck = clk <= 933000000 ? 5 : clk <= 1200000000 ? 6 : clk <= 1333000000 ? 7 : 8; //set to tCCD
    r[0].t_wtr_nck = MAX(T_NS_TO_CYCLE_NUM(clk, 7.5), 4);
    r[0].t_run_wtr_nck = r[0].t_wl_nck + r[0].t_bl_nck + r[0].t_wtr_nck + 1 + (clk <= 1066000000 ? 0 : 1);
    r[0].t_ccd_l_nck = clk <= 933000000 ? 5 : clk <= 1200000000 ? 6 : clk <= 1333000000 ? 7 : 8;
    r[0].t_rtw_nck = r[0].t_rl_nck + r[0].t_bl_nck + t_wpre_pp + 1 - r[0].t_wl_nck;
    r[0].t_rfcpb_nck = T_NS_TO_CYCLE_NUM(clk, 260);
    r[0].t_rfcab_nck =  r[0].t_rfcpb_nck;
    r[0].t_refi_nck = T_NS_TO_CYCLE_NUM(DDRPLL_MHZ * 1000000, 3900 / 8);
    r[0].t_faw_nck = T_NS_TO_CYCLE_NUM(clk, 30);
    r[0].t_faw_nck = MAX(28, r[0].t_faw_nck);
    r[0].t_ep_nck =  T_NS_TO_CYCLE_NUM(clk, 5);
    r[0].t_ep_nck = MAX(3, r[0].t_ep_nck);
    r[0].t_xp_nck = T_NS_TO_CYCLE_NUM(clk, 6);
    r[0].t_xp_nck = MAX(4, r[0].t_xp_nck);
    r[0].t_xpdll_nck = T_NS_TO_CYCLE_NUM(clk, 24);
    r[0].t_esr_nck = MAX(3,T_NS_TO_CYCLE_NUM(clk, 5)) + 1;
    r[0].t_xsr_nck = T_NS_TO_CYCLE_NUM(clk, 160 + 10);
    r[0].t_xsrdll_nck = clk <= 933000000 ? 597 : clk <= 1200000000 ? 768 : 1024;
    r[0].t_eckd_nck = T_NS_TO_CYCLE_NUM(clk, 5) + 1;
    r[0].t_xckd_nck = MAX(T_NS_TO_CYCLE_NUM(clk, 10), 5);
    r[0].t_srckd_nck = MAX(T_NS_TO_CYCLE_NUM(clk, 10), 5);
    r[0].t_cksrd_nck = MAX(T_NS_TO_CYCLE_NUM(clk, 10), 5);
    r[0].t_zqc_nck = 512;
    r[0].t_zqcl_nck = 512;
    r[0].t_zqcs_nck = 128;

    r[0].t_odtlon_nck = r[0].t_wl_nck - (clk <= 1066000000 ? 2 : 3);
    r[0].t_odtloff_nck = r[0].t_wl_nck - (clk <= 1066000000 ? 2 : 3);
    r[0].t_wrlvl_en_nck = DDR4_T_WLMRD_C;
    r[0].t_wrlvl_ww_nck = 4 + T_NS_TO_CYCLE_NUM(clk, DDR4_T_WLO_MAX) + 8;
    r[0].t_tr_wrlvl_wldqsen_nck =MAX(T_NS_TO_CYCLE_NUM(clk, DDR4_T_WLDQSEN), (MAX(24, T_NS_TO_CYCLE_NUM(clk, 15))
        + r[0].t_odtlon_nck + 1));
    r[0].t_tr_wrlvl_wlo_nck = T_NS_TO_CYCLE_NUM(clk, DDR4_T_WLO_MAX);

    r[0].t_rdlvl_rr_nck = 40;
    r[0].t_rdlvl_en_nck =  T_NS_TO_CYCLE_NUM(clk, 7);
}

static void ddr_mc_fsm_state_set(enum DDR_MC_FSM_CMD cmd)
{
    ddr_mc->REG_008 = DDRC_MEMC_CMD(cmd);
}

enum DDR_MC_FSM_STATE_T ddr_mc_fsm_state_get(void)
{
    uint8_t val = 0;

    val = GET_BITFIELD(ddr_mc->REG_000, DDRC_MEMC_STATUS);
    return (enum DDR_MC_FSM_STATE_T)val;
}

void ddr_wait_mc_fsm_ready()
{
    /// TODO: Assert When Time Out
    while (DDR_MC_FSM_STATE_READY != ddr_mc_fsm_state_get()) {}
}

void ddr_mc_fsm_turu_to_config_state(void)
{
    if (ddr_mc_fsm_state_get() == DDR_MC_FSM_STATE_CONFIG) {
        return;
    }
    ddr_mc->REG_008 = DDRC_MEMC_CMD(DDR_MC_FSM_CONFIG);
    while (ddr_mc_fsm_state_get() != DDR_MC_FSM_STATE_CONFIG) {}
}

void ddr_mc_fsm_turu_to_ready_state(void)
{
    if (ddr_mc_fsm_state_get() == DDR_MC_FSM_STATE_READY) {
        return;
    }
    ddr_mc_fsm_state_set(DDR_MC_FSM_GO);
    while (ddr_mc_fsm_state_get() != DDR_MC_FSM_STATE_READY) {}
}

void ddr_mc_fsm_turu_to_lp_state(void)
{
    if (ddr_mc_fsm_state_get() == DDR_MC_FSM_STATE_LP) {
        return;
    }
    ddr_mc->REG_008 = DDRC_MEMC_CMD(DDR_MC_FSM_SLEEP);
    while (ddr_mc_fsm_state_get() != DDR_MC_FSM_STATE_LP) {}
}

void ddr_mc_wb_invalidate(void)
{
    ddr_mc_fsm_state_set(DDR_MC_FSM_INVALIDATE);
}

enum DDR_MEM_STATE_T ddr_mem_state_get(void)
{
    uint8_t val = 0;

    val = GET_BITFIELD(ddr_mc->REG_100, DDRC_M0_STATE);
    return (enum DDR_MEM_STATE_T)val;
}

void ddr_wait_mem_idle(void)
{
    /// TODO: Assert when Timeout
    while (DDR_MEM_STATE_IDLE != ddr_mem_state_get()) {}
}

void ddr_wait_tr_state_idle(void)
{
    /// TODO: Assert when Timeout
    uint32_t val;

    do {
        val = GET_BITFIELD(ddr_phy->REG_030, DDR_PHY_PHY0_TR_FSM);
    }while (val != 0);

    do {
        val = GET_BITFIELD(ddr_mc_add->REG_90, DDRC_ADD_TR_STATE_STS_0);
    }while (val != 0);
}

void ddr_phy_wait_pwrup_init_complete(void)
{
    uint32_t val = 0;

    /// TODO: Assert when timeout
    do {
        val = ddr_phy->REG_028 & DDR_PHY_PWRUP_INIT_COMPLETE_STS_CH0;
    }while (!val );
}

uint8_t ddr_mc_get_tr_state(void)
{
    return 0;
}
uint8_t ddr_phy_get_tr_state(void)
{
    return 0;
}

static void ddr_ip_set_cmd(enum DDR_DIRECT_CMD_T cmd)
{
    ddr_mc->REG_108 = DDRC_DIRECT_ADDR(0) | DDRC_DIRECT_BA(1) |
        DDRC_DIRECT_CMD(cmd);

    ddr_wait_mem_idle();
}

void ddr_refresh_enable(void)
{
    ddr_mc_add->REG_50 |= DDRC_ADD_REFRESH_EN;
}

void ddr_mr_write_raw(uint16_t mr, uint32_t mr_val)
{
    enum DDR_MC_FSM_STATE_T state;

    state =  ddr_mc_fsm_state_get();
    ddr_mc_fsm_turu_to_config_state();

    ddr_mc->REG_108 |= (DDRC_DIRECT_ADDR(mr_val) |
        DDRC_DIRECT_BA(mr) |
        DDRC_DIRECT_CMD(DIRECT_CMD_MRS) |
        DDR_BIT_CONFIG(DDRC_CHIP_ADDR, 0) |
        DDR_BIT_CONFIG(DDRC_CHANNEL_ADDR, 0));

    ddr_wait_mem_idle();
    ddr_mc_fsm_state_set((enum DDR_MC_FSM_CMD)state);
}

void ddr_mr_write(uint16_t mr, uint32_t mr_val)
{
    uint32_t val, temp;
    enum DDR_MC_FSM_STATE_T state;

    val = 0;
    temp = 0;
    state =  ddr_mc_fsm_state_get();
    ddr_mc_fsm_turu_to_config_state();

    if (mr == 0) {

    } else if (mr == 1) {
        val |= ((mr_val & MR1_DLL_ENABLE) ? 1 << 0 : 0);
        val |= GET_BITFIELD(mr_val, MR1_OUTPUT_DRV) << 1;
        val |= GET_BITFIELD(mr_val, MR1_AL) << 3;
        val |= ((mr_val & MR1_WRITE_LEVELING_ENABLE) ? 1 << 7 : 0);
        val |= GET_BITFIELD(mr_val, MR1_RTT_NOM) << 8;
        val |= ((mr_val & MR1_TDQS_ENABLE) ? 1 << 11 : 0);
        val |= ((mr_val & MR1_QOFF_ENABLE) ? 1 << 12 : 0);
        temp = GET_BITFIELD(mr_val, MR1_RX_CTLE);
        val |= ( (temp & 0x3) << 5) | ((temp & (1 << 2)) ? 1 << 13 : 0);
    } else if (mr == 2) {
        val |= GET_BITFIELD(mr_val, MR2_CWL) << 3;
        val |= GET_BITFIELD(mr_val, MR2_LP_ASR) << 6;
        val |= GET_BITFIELD(mr_val, MR2_RTT_WR) << 9;
        val |= ((mr_val & MR2_WRITE_CRC) ? 1 << 12 : 0);
    } else if (mr == 3) {
        val = mr_val;
    } else if (mr == 4) {
        val = mr_val;
    } else if (mr == 5) {
        val = mr_val;
    } else if (mr == 6) {
         val = mr_val;
    } else {
        return ;
    }

    val &= 0xffff;
    ddr_mc->REG_108 |= (DDRC_DIRECT_ADDR(val) |
        DDRC_DIRECT_BA(mr) |
        DDRC_DIRECT_CMD(DIRECT_CMD_MRS) |
        DDR_BIT_CONFIG(DDRC_CHIP_ADDR, 0) |
        DDR_BIT_CONFIG(DDRC_CHANNEL_ADDR, 0));

    ddr_wait_mem_idle();

    ddr_mc_fsm_state_set((enum DDR_MC_FSM_CMD)state);
}

static void ddr_anaphy_init(struct DDR_TIMING_T *ddr4)
{
    uint32_t val = 0;

    ddr_anaphy->REG_38 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PUEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PUEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PUEN, 0);
    ddr_anaphy->REG_A8 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PDEN, 0);

    ddr_anaphy_ch1->REG_38 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PUEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PUEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PUEN, 0);
    ddr_anaphy_ch1->REG_A8 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PDEN, 0);

    // tpu_vddq 10ms
    ddr_anaphy_ch1->REG_A0 = ddr_anaphy->REG_A0 =
        DDR_ANA_T_LP_PU_VDDQ(ddr4->config_timing->t_lp_pu_vddq_nck);
    // tPU1 > 200ns
    // tPU2 > 300ns
    ddr_anaphy_ch1->REG_84 = ddr_anaphy->REG_84 =
        DDR_ANA_T_LP_PU1(ddr4->config_timing->t_pu1_nck) |
        DDR_ANA_T_LP_PU2(ddr4->config_timing->t_pu2_nck);
    // tPU3 > 500ns
    // tPRECHARGE > 5us
     ddr_anaphy_ch1->REG_88 = ddr_anaphy->REG_88 =
        DDR_ANA_T_LP_PU3(ddr4->config_timing->t_pu3_nck) |
        DDR_ANA_T_LP_PRECHARGE(ddr4->config_timing->t_precharge_nck);
    // tWAIT > 4ns
    // tPAD > 10ns
    ddr_anaphy_ch1->REG_8C = ddr_anaphy->REG_8C =
        DDR_ANA_T_LP_WAIT(ddr4->config_timing->t_wait_nck) |
        DDR_ANA_T_LP_PAD(ddr4->config_timing->t_pad_nck);
    // tDLL_LOCK >
    // tCALI_LOCK >
    ddr_anaphy_ch1->REG_90 = ddr_anaphy->REG_90 =
        DDR_ANA_T_DLL_LOCK(ddr4->config_timing->t_dll_lock_nck) |
        DDR_ANA_T_CALI_LOCK(ddr4->config_timing->t_cali_lock_nck);

    ddr_anaphy_ch1->REG_98 =
    ddr_anaphy->REG_98 = DDR_ANA_REG_DDR_TX_RSTB_DR;

    ddr_anaphy->REG_94 = DDR_BIT_CONFIG(DDR_ANA_ANAPHY_PWRUP_REQ, 1) |
        DDR_BIT_CONFIG(DDR_ANA_ANAPHY_PWRPD_REQ, 0) |
        DDR_BIT_CONFIG(DDR_ANA_INI_PWR_CTRL_DR_EN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_LP_STAND_ALONE, 0) |
        DDR_BIT_CONFIG(DDR_ANA_PWRUP_STAND_ALONE, 0);

    ddr_anaphy_ch1->REG_94 = DDR_BIT_CONFIG(DDR_ANA_ANAPHY_PWRUP_REQ, 0) |
        DDR_BIT_CONFIG(DDR_ANA_ANAPHY_PWRPD_REQ, 0) |
        DDR_BIT_CONFIG(DDR_ANA_INI_PWR_CTRL_DR_EN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_LP_STAND_ALONE, 0) |
        DDR_BIT_CONFIG(DDR_ANA_PWRUP_STAND_ALONE, 0);

    /// TODO:  Assert when Timerout
    while (0 == (ddr_anaphy->REG_94 & DDR_ANA_ANAPHY_INI_DONE)){ }

    ddr_anaphy_ch1->REG_98 =
    ddr_anaphy->REG_98 = DDR_ANA_REG_DDR_TX_RSTB_DR |
        DDR_ANA_REG_DDR_TX_RSTB;

    val = ddr_phy->REG_008;
    val = SET_BITFIELD(val, DDR_PHY_REG_MAN_PUSH_EN, 3);
    ddr_phy->REG_008 = val;
    __DSB();
    hal_sys_timer_delay_us(1);

    ddr_anaphy_ch1->REG_3C = ddr_anaphy->REG_3C =
        DDR_ANA_REG_DDR_CKE_PAD_EN |
        DDR_ANA_REG_DDR_CS_PAD_EN;

    ddr_anaphy_ch1->REG_A4 = ddr_anaphy->REG_A4 =
        DDR_ANA_REG_DDR_CA6_PAD_EN |
        DDR_ANA_REG_DDR_CA7_PAD_EN |
        DDR_ANA_REG_DDR_ODT_PAD_EN;

    val = ddr_phy->REG_008;
    val = SET_BITFIELD(val, DDR_PHY_REG_MAN_PUSH_EN, 0);
    ddr_phy->REG_008 = val;

    ddr_anaphy->REG_14 |= DDR_ANA_REG_DDR_VDDHL_LPEN;
    ddr_anaphy_ch1->REG_14 |= DDR_ANA_REG_DDR_VDDHL_LPEN;
    ddr_anaphy->REG_34 |= DDR_ANA_REG_DDR_VDDHL_MODE;
    ddr_anaphy_ch1->REG_34 |= DDR_ANA_REG_DDR_VDDHL_MODE;

#if (!defined(SIMU) && (DDRPLL_MHZ >= 800))
    ddr_anaphy->REG_34 = DDR_ANA_REG_DDR_VDDHL_MODE |
        DDR_ANA_REG_DDR_ODT_MODE_SEL(1) |
        DDR_ANA_REG_DDR_ODT_SEL(1) |
        DDR_ANA_REG_DDR_ODT_MODE_SEL(1) |
        DDR_ANA_REG_DDR_RES_TUNE(7) |
#ifdef DDR_OFF_CHIP
        DDR_ANA_REG_DDR_RX_BIAS(0) |
#else
        DDR_ANA_REG_DDR_RX_BIAS(1) |
#endif
        DDR_ANA_REG_DDR_TX_CKE_DRV(6) |
        DDR_ANA_REG_DDR_TX_DRV(6);

    val = ddr_anaphy->REG_18;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_CAP_TUNE, 7);
    ddr_anaphy->REG_18 = val;
    // ddr_anaphy_ch1->REG_18 = val;

    val = ddr_anaphy->REG_20;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_LPDDR4_ITUNE_HV, 3);
    ddr_anaphy->REG_20 = val;
    // ddr_anaphy_ch1->REG_20 = val;

    val = ddr_anaphy->REG_28;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_LPDDR4_ITUNE_HV, 3);
    ddr_anaphy->REG_28 = val;
    // ddr_anaphy_ch1->REG_28 = val;

    // note: vref must be train
    val = ddr_anaphy->REG_20;
    val |= DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_MODE;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES, 0x3E);
    ddr_anaphy->REG_20 = val;

    val = ddr_anaphy->REG_28;
    val |= DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_MODE;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES, 0x36);
    ddr_anaphy->REG_28 = val;
#endif
}

static void ddr4_powerup_seq_init(struct DDR_TIMING_T *ddr4)
{
    POSSIBLY_UNUSED uint32_t val = 0;
    POSSIBLY_UNUSED uint32_t temp = 0;

    ///TOD:
    ddr_phy->REG_200 = DDR_PHY_T_DDR_PW_RESET_L(DDR_PW_TIMING_DDR4(ddr4->config_timing, t_reset_l));
    ddr_phy->REG_204 = DDR_PHY_T_DDR_PW_RESET_H_MIN(ddr4->config_timing->device_pw_timing.ddr4.t_reset_h_min);
    ddr_phy->REG_208 = DDR_PHY_T_DDR_PW_DLLK(ddr4->config_timing->device_pw_timing.ddr4.t_dllk) |
        DDR_PHY_T_DDR_PW_MOD(ddr4->config_timing->device_pw_timing.ddr4.t_mod) |
        DDR_PHY_T_DDR_PW_MRD(ddr4->config_timing->device_pw_timing.ddr4.t_mrd) |
        // DDR_PHY_T_DDR_PW_XPR(ddr4->config_timing->device_pw_timing.ddr4.t_xpr) |
         DDR_PHY_T_DDR_PW_XPR(255) |
        DDR_PHY_T_DDR_PW_CKSRX(ddr4->config_timing->device_pw_timing.ddr4.t_cksrx);
    ddr_phy->REG_20C = DDR_PHY_T_DDR_PW_ZQINIT(ddr4->config_timing->device_pw_timing.ddr4.t_zqinit);

    ddr_phy->REG_210 = DDR_PHY_INIT_DDR_MR0(ddr4->config_timing->device_pw_timing.ddr4.init_mr0) |
        DDR_PHY_INIT_DDR_MR1(ddr4->config_timing->device_pw_timing.ddr4.init_mr1);

    ddr_phy->REG_214 = DDR_PHY_INIT_DDR_MR2(ddr4->config_timing->device_pw_timing.ddr4.init_mr2) |
        DDR_PHY_INIT_DDR_MR3(ddr4->config_timing->device_pw_timing.ddr4.init_mr3);

    ddr_phy->REG_218 = DDR_PHY_INIT_DDR_MR4(ddr4->config_timing->device_pw_timing.ddr4.init_mr4) |
        DDR_PHY_INIT_DDR_MR5(ddr4->config_timing->device_pw_timing.ddr4.init_mr5);

    ddr_phy->REG_21C = DDR_PHY_INIT_DDR_MR6(ddr4->config_timing->device_pw_timing.ddr4.init_mr6);

    ddr_phy->REG_028 = DDR_PHY_PWRUP_INIT_START_CH0 |
        DDR_PHY_PWRUP_INIT_CHIP_CH0(1) ; /*| DDR_PHY_PWRUP_SW_INIT_INT_CH0*/

    // ddr_phy->REG_814 |= DDR_PHY_PWRUP_SW_INIT_INT_CH1;

    ddr_phy_wait_pwrup_init_complete();
    hal_sys_timer_delay_us(1);
    ddr_ip_set_cmd(DIRECT_CMD_DES);
    ddr_wait_mem_idle();

    ddr_mr_write_raw(3, ddr4->config_timing->device_pw_timing.ddr4.init_mr3);
    ddr_mr_write_raw(6, ddr4->config_timing->device_pw_timing.ddr4.init_mr6);
    ddr_mr_write_raw(5, ddr4->config_timing->device_pw_timing.ddr4.init_mr5);
    ddr_mr_write_raw(4, ddr4->config_timing->device_pw_timing.ddr4.init_mr4);
    ddr_mr_write_raw(2, ddr4->config_timing->device_pw_timing.ddr4.init_mr2);
    ddr_mr_write_raw(1, ddr4->config_timing->device_pw_timing.ddr4.init_mr1);
    ddr_mr_write_raw(0, ddr4->config_timing->device_pw_timing.ddr4.init_mr0);

    ddr_mc_fsm_turu_to_config_state();
    // ZQCL
    ddr_mc->REG_108 = DDRC_DIRECT_ADDR(1 << 10) | DDRC_DIRECT_BA(0) | DDRC_DIRECT_CMD(DIRECT_CMD_ZQC);
    hal_sys_timer_delay_us(6);

    ddr_mc_fsm_turu_to_ready_state();
}

void ddr_phy_init(struct DDR_TIMING_T *ddr4)
{
    uint32_t val = 0;

    ddr_phy->REG_000 = DDR_PHY_CTRL_DLY_CH0(0) |
        DDR_BIT_CONFIG(DDR_PHY_WPRE_STATIC_CH0, ddr4->run_timing->is_wpre_static) |  // 0?
        DDR_PHY_T_WPRE_CH0(ddr4->run_timing->t_wpre_nhalfck) |
        DDR_PHY_T_WPST_CH0(ddr4->run_timing->t_wpst_nhalfck) |
        DDR_PHY_T_DQSCK0_CH0(ddr4->run_timing->t_dqsck0_nhalfck) |
        DDR_PHY_T_RDGT_EXT0_CH0(ddr4->run_timing->t_rdgt_ext0_nhalfck) |
        DDR_PHY_T_DQSCK1_CH0(ddr4->run_timing->t_dqsck1_nhalfck) |
        DDR_PHY_T_RDGT_EXT1_CH0(ddr4->run_timing->t_rdgt_ext1_nhalfck) |
        DDR_PHY_T_PSRAM_LZ_CH0(0);

    val = ddr_phy->REG_018;
    val = SET_BITFIELD(val, DDR_PHY_T_WTURN, ddr4->run_timing->t_wturn_nhalfck);
    val = SET_BITFIELD(val, DDR_PHY_T_WTURN1, ddr4->run_timing->t_wturn_nhalfck);
    ddr_phy->REG_018 = val;

#ifdef PSRAMIP_WITH_ANAPHY
    ddr_phy->REG_020 = DDR_PHY_T_PHY_RXLAT_CH0(6);
#else
    ddr_phy->REG_020 = DDR_PHY_T_PHY_RXLAT_CH0(4);
#endif

    ddr_phy->REG_800 = DDR_PHY_CTRL_DLY_CH0(0) |
        DDR_BIT_CONFIG(DDR_PHY_WPRE_STATIC_CH1, ddr4->run_timing->is_wpre_static) |
        DDR_PHY_T_WPRE_CH1(ddr4->run_timing->t_wpre_nhalfck) |
        DDR_PHY_T_WPST_CH1(ddr4->run_timing->t_wpst_nhalfck) |
        DDR_PHY_T_DQSCK0_CH1(ddr4->run_timing->t_dqsck0_nhalfck) |
        DDR_PHY_T_RDGT_EXT0_CH1(ddr4->run_timing->t_rdgt_ext0_nhalfck) |
        DDR_PHY_T_DQSCK1_CH1(ddr4->run_timing->t_dqsck1_nhalfck) |
        DDR_PHY_T_RDGT_EXT1_CH1(ddr4->run_timing->t_rdgt_ext1_nhalfck) |
        DDR_PHY_T_PSRAM_LZ_CH1(0);
#ifdef PSRAMIP_WITH_ANAPHY
    ddr_phy->REG_810 = DDR_PHY_T_PHY_RXLAT_CH1(5);
#else
    ddr_phy->REG_810 = DDR_PHY_T_PHY_RXLAT_CH1(4);
#endif

    ddr_phy->REG_010 = DDR_PHY_T_RD_ODT0_CH0(8) | DDR_PHY_T_RD_ODT1_CH0(8);
    ddr_phy->REG_808 = DDR_PHY_T_RD_ODT0_CH1(8) | DDR_PHY_T_RD_ODT1_CH1(8);

    ddr_phy->REG_008 = DDR_PHY_T_DDR_CA_LAT(1) | DDR_PHY_T_DDR_DQ_LAT(1) |
        DDR_PHY_REG_PUSH_EN |
        DDR_BIT_CONFIG(DDR_PHY_REG_DDR_DM_POL, 0)|
        DDR_PHY_REG_MAN_PUSH_EN(0);

    //can fixed this value after test
    ddr_phy->REG_124 = DDR_BIT_CONFIG(DDR_PHY_PHY0_RX_POS_NEG_SEL, 0) |
        DDR_BIT_CONFIG(DDR_PHY_PHY1_RX_POS_NEG_SEL, 0);
}


void ddr_mc_init(struct DDR_TIMING_T *ddr4)
{
#ifdef DRR_32BITS
    ddr_phy->REG_01C = DDR_PHY_DDRC_MODE;
#endif

    ddr_mc_add->REG_00 = DDRC_ADD_DDR4 |
#ifdef LPDDR_BL_ON_THE_FLY_ENABLE
        DDRC_ADD_BL_ON_THE_FLY |
#endif
        0;

    ddr_mc->REG_018 =
#ifdef DRR_32BITS
        DDRC_MEMORY_WIDTH(DDR_MEMORY_WIDTH_BITS_256) | // 128 bit
#else
        DDRC_MEMORY_WIDTH(DDR_MEMORY_WIDTH_BITS_128) | // 128 bit
#endif
        DDRC_MEMORY_BURST(DDR_MEMORY_BURST_LEN_1) |    // burst length = 16
        DDRC_ACCESS_GRANULARITY(DDR_MEMORY_BURST_LEN_1) |
        DDRC_ALIGN_BOUNDARY(DDR_MEMORY_BOUNDARY_N1);

    /// TODO: param
    ddr_mc->REG_010 = DDRC_COLUMN_BITS(DDR_MEMORY_COLUMN_BITS_10) |
        DDRC_ROW_BITS(DDR_MEMORY_ROW_BITS_15) |
        DDRC_BANK_BITS(DDR_MEMORY_BANK_BITS_3) |
        DDRC_CHIP_BITS(DDR_MEMORY_CHIPS_1) |
        DDRC_CHANNEL_BITS(DDR_MEMORY_CHANNEL_1);

    // ddr_mc->REG_014 = DDRC_ADDRESS_DECODE(DDR_MEMORY_ADDRESS_DECODE_IRB) |
    //     DDRC_STRIPE_DECODE(DDR_MEMORY_STRIPE_DECODE_BYTES_64) |
    //     DDR_BIT_CONFIG(DDRC_BANK_DECODE, 1);

    ddr_mc->REG_014 = DDRC_ADDRESS_DECODE(DDR_MEMORY_ADDRESS_DECODE_BRI) |
        DDRC_STRIPE_DECODE(DDR_MEMORY_STRIPE_DECODE_BYTES_2K) |
        DDR_BIT_CONFIG(DDRC_BANK_DECODE, 0);

    ddr_mc->REG_014 = DDRC_ADDRESS_DECODE(DDR_MEMORY_ADDRESS_DECODE_IRB) |
        DDRC_STRIPE_DECODE(DDR_MEMORY_STRIPE_DECODE_BYTES_64) |
        DDR_BIT_CONFIG(DDRC_BANK_DECODE, 1);

    ddr_mc->REG_240 = DDRC_WRITE_LATENCY(ddr4->run_timing->t_wl_nck);

    ddr_mc->REG_304 = DDRC_T_PHYWRDATA(ddr4->run_timing->t_phywrdata_nck - 1) |
        DDRC_T_PHYWRLAT(ddr4->run_timing->t_phywrlat_nck);

    ddr_mc->REG_230 = DDRC_READ_LATENCY(ddr4->run_timing->t_rl_nck - g_odt_en_offset);

    ddr_mc->REG_300 = DDRC_T_RDDATA_EN(ddr4->run_timing->t_rl_nck - g_odt_en_offset) |
        DDRC_T_RDDATA_EN1(ddr4->run_timing->t_rl_nck - g_odt_en_offset); // =RL
    /// TODO: param (refresh per bank or all banks)   use MRCO
    ddr_mc->REG_120 &= ~DDRC_PER_BANK_REFRESH;

    ddr_mc_add->REG_50 = DDR_BIT_CONFIG(DDRC_ADD_REFRESH_EN, 0) |
        DDR_BIT_CONFIG(DDRC_ADD_SREFX_CMD_EN, 0) |
        DDR_BIT_CONFIG(DDRC_ADD_ENTER_SREF_CLEAR_CNTR, 0);

    ddr_mc_add->REG_A8 |= DDRC_ADD_REG_NOP_AS_DES;

    ddr_mc_add->REG_E8 =  DDRC_ADD_T_ODT_WRLAT(1) |
        DDR_BIT_CONFIG(DDRC_ADD_WR_ODT_EN, 1) |
        DDRC_ADD_T_ODTH(6);

    ddr_mc_add->REG_AC &= ~DDRC_ADD_REG_RDDATA_FIFO_BYPASS_EN;

    ddr_mc->REG_020 = DDRC_STOP_MEM_CLOCK_SREF;
}

//-------set mc timing--------------//
void ddr_mc_set_timing (struct DDR_TIMING_T *ddr4)
{
    // tRTP > max(7.5nS, 8nCK)
    ddr_mc->REG_23C = DDRC_T_RTP(ddr4->run_timing->t_rtp_nck);
    // tRAS > max(42nS, 3nCK)
    ddr_mc->REG_21C = DDRC_T_RAS(ddr4->run_timing->t_ras_nck);
    // tRRD > max(10nS, 4nCK)
    ddr_mc->REG_228 = DDRC_T_RRD(ddr4->run_timing->t_rrd_nck) |
        DDRC_T_RRD_L(ddr4->run_timing->t_rrd_l_nck);
    // tRCD > max(18nS, 4nCK)
    ddr_mc->REG_218 = DDRC_T_RCD(ddr4->run_timing->t_rcd_nck);
    // tRP > max(18nS, 4nCK)
    ddr_mc->REG_220 = DDRC_T_RP(ddr4->run_timing->t_rppb_nck);
    // tRPALL > max(21nS, 4nCK)
    ddr_mc->REG_224 = DDRC_T_RPALL(ddr4->run_timing->t_rpab_nck);
    // tWR > max(18nS, 6nCK)
    ddr_mc->REG_244 = DDRC_T_WR(ddr4->run_timing->t_run_wr_nck);

    /// TODO: Choose the appropriate value based on the clk freq
    ddr_mc_add->REG_68 = DDR_BIT_CONFIG(DDRC_ADD_WDQS_CTRL_EN, 0);

    // t_mrw > Max(10nS, 10nCK)  == f_run_t_mrd （t_mrd_nck）
    ddr_mc->REG_20C = DDRC_T_MRW(ddr4->run_timing->t_mrw_nck);
    // t_mrr > 8 nCK
    ddr_mc->REG_208 = DDRC_T_MRR(ddr4->run_timing->t_mrr_nck);
    // tWTR > max(10nS, 8nCK)
    // tWTR_CS = tWTR
    ddr_mc->REG_248 = DDRC_T_WTR(ddr4->run_timing->t_run_wtr_nck) |
        DDRC_T_WTR_CS(ddr4->run_timing->t_run_wtr_nck);

    ddr_mc->REG_24C = DDRC_T_WTW(ddr4->run_timing->t_ccd_l_nck);

    ddr_mc->REG_234 = DDRC_T_RTR(ddr4->run_timing->t_ccd_l_nck) |
        DDRC_T_RTR_CS(ddr4->run_timing->t_ccd_l_nck);

    // tRTW > RL+RU(tDQSCK(max)/ tCK) +BL/2- WL+tWPRE+RD(tRPST) when DQ ODT Disable
    ddr_mc->REG_238 = DDRC_T_RTW(ddr4->run_timing->t_rtw_nck);
    // tRFC > 60ns
    // tRFCAB > 130ns
    ddr_mc->REG_204 = DDRC_T_RFC(ddr4->run_timing->t_rfcpb_nck) |
        DDRC_T_RFCAB(ddr4->run_timing->t_rfcab_nck);
    // tREFI > 488ns
    ddr_mc->REG_200 = DDRC_T_REFI(ddr4->run_timing->t_refi_nck);
    // tFAW > 40ns
    ddr_mc->REG_22C = DDRC_T_FAW(ddr4->run_timing->t_faw_nck);
    // tEP = tCKE > Max(7.5nS, 4nCK)
    ddr_mc->REG_258 = DDRC_T_EP(ddr4->run_timing->t_ep_nck);
    // tXP max(7.5nS, 5nCK)
    // tXPDLL = tXP ;
    ddr_mc->REG_25C = DDRC_T_XP(ddr4->run_timing->t_xp_nck) |
        DDRC_T_XPDLL(ddr4->run_timing->t_xpdll_nck);
    // tESR = tCKE_min > Max(7.5nS, 4nCK)
    ddr_mc->REG_260 = DDRC_T_ESR(ddr4->run_timing->t_esr_nck);
    // tXSR > max(tRFCab + 7.5nS, 2nCK)
    // tXSRDLL = tXSP
    ddr_mc->REG_264 = DDRC_T_XSR(ddr4->run_timing->t_xsr_nck) |
        DDRC_T_XSRDLL(ddr4->run_timing->t_xsr_nck);

    ddr_mc->REG_250 = DDRC_T_ECKD(ddr4->run_timing->t_eckd_nck);

    ddr_mc->REG_254 = DDRC_T_XCKD(ddr4->run_timing->t_xckd_nck) |
        DDRC_T_CKD(ddr4->run_timing->t_ckd_nck); //useless

    ddr_mc->REG_268 = DDRC_T_SRCKD(ddr4->run_timing->t_srckd_nck);

    ddr_mc->REG_26C = DDRC_T_CKSRD(ddr4->run_timing->t_cksrd_nck);

    ddr_mc_add->REG_54 = DDRC_ADD_T_ZQC(ddr4->run_timing->t_zqc_nck) |
        DDRC_ADD_T_ZQCL(ddr4->run_timing->t_zqcl_nck) |
        DDRC_ADD_T_ZQCS(ddr4->run_timing->t_zqcs_nck);
}

void ddr_mc_priority_config()
{
    uint32_t val = 0;

    ddr_mc_fsm_turu_to_config_state();

    ddr_mc_add->REG_B0 = DDRC_ADD_VAWQOS_VN_0_DR_EN |
        DDRC_ADD_VAWQOS_VN0_0_DR(2) |
        DDRC_ADD_VAWQOS_VN_0_HACK_EN |
        DDRC_ADD_VAWQOS_VN_0_HACK(4);

    ddr_mc_add->REG_B4 = DDRC_ADD_VARQOS_VN_0_DR_EN |
        DDRC_ADD_VARQOS_VN0_0_DR(2) |
        DDRC_ADD_VARQOS_VN_0_HACK_EN |
        DDRC_ADD_VARQOS_VN_0_HACK(4);

    ddr_mc_add->REG_B8 = DDRC_ADD_VAWQOS_VN_1_DR_EN |
        DDRC_ADD_VAWQOS_VN0_1_DR(0) |
        DDRC_ADD_VAWQOS_VN_1_DR_EN |
        DDRC_ADD_VAWQOS_VN_1_HACK(0);

    ddr_mc_add->REG_BC = DDRC_ADD_VARQOS_VN_1_DR_EN |
        DDRC_ADD_VARQOS_VN0_1_DR(0) |
        DDRC_ADD_VARQOS_VN_1_HACK_EN |
        DDRC_ADD_VARQOS_VN_1_HACK(0);

    ddr_mc_add->REG_C0 = DDRC_ADD_VAWQOS_VN_2_DR_EN |
        DDRC_ADD_VAWQOS_VN0_2_DR(0) |
        DDRC_ADD_VAWQOS_VN_2_DR_EN |
        DDRC_ADD_VAWQOS_VN_2_HACK(14);

    ddr_mc_add->REG_C4 = DDRC_ADD_VARQOS_VN_2_DR_EN |
        DDRC_ADD_VARQOS_VN0_2_DR(0) |
        DDRC_ADD_VARQOS_VN_2_HACK_EN |
        DDRC_ADD_VARQOS_VN_2_HACK(14);

    ddr_mc_add->REG_C8 = DDRC_ADD_VAWQOS_VN_3_DR_EN |
        DDRC_ADD_VAWQOS_VN0_3_DR(0) |
        DDRC_ADD_VAWQOS_VN_3_DR_EN |
        DDRC_ADD_VAWQOS_VN_3_HACK(14);

    ddr_mc_add->REG_CC = DDRC_ADD_VARQOS_VN_3_DR_EN |
        DDRC_ADD_VARQOS_VN0_3_DR(0) |
        DDRC_ADD_VARQOS_VN_3_HACK_EN |
        DDRC_ADD_VARQOS_VN_3_HACK(14);

    ddr_mc->REG_030 = DDRC_TURNAROUND_PRIORITY(8) |
        DDRC_TURNAROUND_LIMIT(8);
    ddr_mc->REG_034 = DDRC_HIT_PRIORITY(8) |
        DDRC_HIT_LIMIT(8);

    val = ddr_mc->REG_038;
    val = SET_BITFIELD(val, DDRC_QOS0_PRIORITY, 0);
    val = SET_BITFIELD(val, DDRC_QOS0_TIMEOUT, 15);
    ddr_mc->REG_038 = val;
    val = ddr_mc->REG_03C;
    val = SET_BITFIELD(val, DDRC_QOS1_PRIORITY, 1);
    val = SET_BITFIELD(val, DDRC_QOS1_TIMEOUT, 14);
    ddr_mc->REG_03C = val;
    val = ddr_mc->REG_040;
    val = SET_BITFIELD(val, DDRC_QOS2_PRIORITY, 2);
    val = SET_BITFIELD(val, DDRC_QOS2_TIMEOUT, 13);
    ddr_mc->REG_040 = val;
    val = ddr_mc->REG_044;
    val = SET_BITFIELD(val, DDRC_QOS3_PRIORITY, 3);
    val = SET_BITFIELD(val, DDRC_QOS3_TIMEOUT, 12);
    ddr_mc->REG_044 = val;
    val = ddr_mc->REG_048;
    val = SET_BITFIELD(val, DDRC_QOS4_PRIORITY, 4);
    val = SET_BITFIELD(val, DDRC_QOS4_TIMEOUT, 11);
    ddr_mc->REG_048 = val;
    val = ddr_mc->REG_04C;
    val = SET_BITFIELD(val, DDRC_QOS5_PRIORITY, 5);
    val = SET_BITFIELD(val, DDRC_QOS5_TIMEOUT, 10);
    ddr_mc->REG_04C = val;
    val = ddr_mc->REG_050;
    val = SET_BITFIELD(val, DDRC_QOS6_PRIORITY, 6);
    val = SET_BITFIELD(val, DDRC_QOS6_TIMEOUT, 9);
    ddr_mc->REG_050 = val;
    val = ddr_mc->REG_054;
    val = SET_BITFIELD(val, DDRC_QOS7_PRIORITY, 7);
    val = SET_BITFIELD(val, DDRC_QOS7_TIMEOUT, 8);
    ddr_mc->REG_054 = val;
    val = ddr_mc->REG_058;
    val = SET_BITFIELD(val, DDRC_QOS8_PRIORITY, 8);
    val = SET_BITFIELD(val, DDRC_QOS8_TIMEOUT, 7);
    ddr_mc->REG_058 = val;
    val = ddr_mc->REG_05C;
    val = SET_BITFIELD(val, DDRC_QOS9_PRIORITY, 9);
    val = SET_BITFIELD(val, DDRC_QOS9_TIMEOUT, 6);
    ddr_mc->REG_05C = val;
    val = ddr_mc->REG_060;
    val = SET_BITFIELD(val, DDRC_QOS10_PRIORITY, 10);
    val = SET_BITFIELD(val, DDRC_QOS10_TIMEOUT, 5);
    ddr_mc->REG_060 = val;
    val = ddr_mc->REG_064;
    val = SET_BITFIELD(val, DDRC_QOS11_PRIORITY, 11);
    val = SET_BITFIELD(val, DDRC_QOS11_TIMEOUT, 4);
    ddr_mc->REG_064 = val;
    val = ddr_mc->REG_068;
    val = SET_BITFIELD(val, DDRC_QOS12_PRIORITY, 12);
    val = SET_BITFIELD(val, DDRC_QOS12_TIMEOUT, 3);
    ddr_mc->REG_068 = val;
    val = ddr_mc->REG_070;
    val = SET_BITFIELD(val, DDRC_QOS13_PRIORITY, 13);
    val = SET_BITFIELD(val, DDRC_QOS13_TIMEOUT, 2);
    ddr_mc->REG_070 = val;
    val = ddr_mc->REG_074;
    val = SET_BITFIELD(val, DDRC_QOS14_PRIORITY, 14);
    val = SET_BITFIELD(val, DDRC_QOS14_TIMEOUT, 1);
    ddr_mc->REG_074 = val;
    val = ddr_mc->REG_078;
    val = SET_BITFIELD(val, DDRC_QOS15_PRIORITY, 15);
    val = SET_BITFIELD(val, DDRC_QOS15_TIMEOUT, 0);
    ddr_mc->REG_078 = val;

    ddr_mc->REG_080 = DDRC_S0_RESERVE(4) |
        DDRC_S1_RESERVE(4) |
        DDRC_S2_RESERVE(4) |
        DDRC_S3_RESERVE(4);

    ddr_mc->REG_088 = DDRC_WRITE_THRESHOLD_ENABLE |
        DDRC_WRITE_FILL_PRIORITY_1_16THS(1) |
        DDRC_WRITE_FILL_PRIORITY_1_16THS(2) |
        DDRC_WRITE_FILL_PRIORITY_2_16THS(3) |
        DDRC_WRITE_FILL_PRIORITY_4_16THS(4) |
        DDRC_WRITE_FILL_PRIORITY_5_16THS(5) |
        DDRC_WRITE_FILL_PRIORITY_6_16THS(6) |
        DDRC_WRITE_FILL_PRIORITY_7_16THS(7);
    ddr_mc->REG_08C =
        DDRC_WRITE_FILL_PRIORITY_8_16THS(8) |
        DDRC_WRITE_FILL_PRIORITY_9_16THS(9) |
        DDRC_WRITE_FILL_PRIORITY_10_16THS(10) |
        DDRC_WRITE_FILL_PRIORITY_11_16THS(11) |
        DDRC_WRITE_FILL_PRIORITY_12_16THS(12) |
        DDRC_WRITE_FILL_PRIORITY_13_16THS(13) |
        DDRC_WRITE_FILL_PRIORITY_14_16THS(14) |
        DDRC_WRITE_FILL_PRIORITY_15_16THS(15);

    ddr_mc->REG_090 = DDRC_READ_ESCALATION |
        DDRC_READ_IN_BURST_PRIORITISATION |
        DDRC_READ_FILL_PRIORITY_1_16THS(1) |
        DDRC_READ_FILL_PRIORITY_2_16THS(2) |
        DDRC_READ_FILL_PRIORITY_3_16THS(3) |
        DDRC_READ_FILL_PRIORITY_4_16THS(4) |
        DDRC_READ_FILL_PRIORITY_5_16THS(5) |
        DDRC_READ_FILL_PRIORITY_6_16THS(6) |
        DDRC_READ_FILL_PRIORITY_7_16THS(7);

    ddr_mc->REG_094 = DDRC_READ_FILL_PRIORITY_8_16THS(8) |
        DDRC_READ_FILL_PRIORITY_9_16THS(9) |
        DDRC_READ_FILL_PRIORITY_10_16THS(10) |
        DDRC_READ_FILL_PRIORITY_11_16THS(11) |
        DDRC_READ_FILL_PRIORITY_12_16THS(12) |
        DDRC_READ_FILL_PRIORITY_13_16THS(13) |
        DDRC_READ_FILL_PRIORITY_14_16THS(14) |
        DDRC_READ_FILL_PRIORITY_15_16THS(15);

    ddr_mc_add->REG_D0 = DDRC_ADD_S0_QVN_TIMEOUT_PRESCALAR(2) |
        DDRC_ADD_S1_QVN_TIMEOUT_PRESCALAR(2) |
        DDRC_ADD_S2_QVN_TIMEOUT_PRESCALAR(1) |
        DDRC_ADD_S3_QVN_TIMEOUT_PRESCALAR(1);


    ddr_mc_add->REG_F4 |= (DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S0 | DDRC_ADD_RIB_DIS_INTERLEAVE_S0);
    // ddr_mc_add->REG_F4 |= DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S1;
    // ddr_mc_add->REG_F4 |= DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S2;
    // ddr_mc_add->REG_F4 |= DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S3;

    ddr_mc_fsm_turu_to_ready_state();
}

void ddr_low_power_config(void)
{
    uint32_t val;

    ddr_mc_fsm_turu_to_config_state();

    ddr_mc->REG_020 = DDRC_STOP_MEM_CLOCK_SREF |
        DDRC_ASR_PERIOD(15) |
        DDR_BIT_CONFIG(DDRC_AUTO_SELF_REFRESH, 1);

    // ch == 1
    ddr_anaphy_ch1->REG_78 =
    ddr_anaphy->REG_78 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_CKE_PAD_EN_CTRL_DR, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_CS_PAD_EN_CTRL_DR, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_RSTN_PAD_EN_CTRL_DR, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_CA6_PAD_EN_CTRL_DR, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_CA7_PAD_EN_CTRL_DR, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_ODT_PAD_EN_CTRL_DR, 0);

    val = ddr_anaphy->REG_74;
    val |= (DDR_ANA_REG_DDR_WK_CKE_PDEN_LP | DDR_ANA_REG_DDR_WK_CS_PUEN_LP);
    val &= ~(DDR_ANA_REG_DDR_WK_CKE_PUEN_LP | DDR_ANA_REG_DDR_WK_CS_PDEN_LP |
        DDR_ANA_REG_DDR_WK_CA6_PUEN_LP | DDR_ANA_REG_DDR_WK_CA6_PDEN_LP | DDR_ANA_REG_DDR_WK_CA7_PUEN_LP |
        DDR_ANA_REG_DDR_WK_CA7_PDEN_LP | DDR_ANA_REG_DDR_WK_ODT_PUEN_LP | DDR_ANA_REG_DDR_WK_ODT_PDEN_LP);
    ddr_anaphy->REG_74 = val;

    val = ddr_anaphy_ch1->REG_74;
    val |= (DDR_ANA_REG_DDR_WK_CKE_PDEN_LP | DDR_ANA_REG_DDR_WK_CS_PUEN_LP);
    val &= ~(DDR_ANA_REG_DDR_WK_CKE_PUEN_LP | DDR_ANA_REG_DDR_WK_CS_PDEN_LP |
        DDR_ANA_REG_DDR_WK_CA6_PUEN_LP | DDR_ANA_REG_DDR_WK_CA6_PDEN_LP | DDR_ANA_REG_DDR_WK_CA7_PUEN_LP |
        DDR_ANA_REG_DDR_WK_CA7_PDEN_LP | DDR_ANA_REG_DDR_WK_ODT_PUEN_LP | DDR_ANA_REG_DDR_WK_ODT_PDEN_LP);
    ddr_anaphy_ch1->REG_74 = val;

    ddr_anaphy->REG_70 |= (LP_SREF_PHY_LP_MODE == 3 ? DDR_ANA_REG_DDR_RSTN_PAD_EN_LP : 0); // lp_mode =3 must set this bit
    ddr_anaphy_ch1->REG_70 = ddr_anaphy->REG_70;

    ddr_anaphy->REG_80 = 0;

    ddr_anaphy->REG_9C = DDR_ANA_REG_LP_WAIT_FOR_DLL_LOCK;

    ddr_mc->REG_348 =
        (LP_WHEN_IDLE ? DDRC_LP_IDLE_EN : 0) |
        (LP_WHEN_PD ? DDRC_LP_PD_EN : 0) |
        (LP_WHEN_SREF ? DDRC_LP_SREF_EN : 0) |
        (LP_WHEN_SREF_PD ? DDRC_LP_SREF_PD_EN : 0) |
        (LP_WHEN_DPD ? DDRC_LP_DPD_EN : 0);

    ddr_mc_add->REG_98 = DDRC_ADD_LP_IDLE_MODE(0) |
        DDRC_ADD_LP_SREF_MODE(LP_SREF_PHY_LP_MODE) |
        DDRC_ADD_LP_SREF_PD_MODE(0) |
        DDRC_ADD_LP_DPD_MODE(0) |
        DDRC_ADD_LP_PD_MODE(0) |
        DDRC_ADD_LP1_IDLE_MODE(0) |
        DDRC_ADD_LP1_SREF_MODE(LP_SREF_PHY_LP_MODE) |
        DDRC_ADD_LP1_SREF_PD_MODE(0) |
        DDRC_ADD_LP1_DPD_MODE(0) |
        DDRC_ADD_LP1_PD_MODE(0);

    ddr_mc_fsm_turu_to_ready_state();
}

void ddr_dll_init_config(void)
{
    ddr_anaphy->REG_40 = DDR_ANA_REG_DDR_TX_CS_DLY(0) |
        DDR_ANA_REG_DDR_TX_CKE_DLY(0) |
        DDR_ANA_REG_DDR_TX_CLK_DLY(0) |
        DDR_ANA_REG_DDR_TX_ODT_DLY(0);

    ddr_anaphy->REG_44 = DDR_ANA_REG_DDR_DQL_RDGT_DLY(0) |
        DDR_ANA_REG_DDR_DQU_RDGT_DLY(0);

    ddr_anaphy->REG_48 = DDR_ANA_REG_DDR_RX_DQL_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_4(0);

    ddr_anaphy->REG_4C = DDR_ANA_REG_DDR_RX_DQL_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DML_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSL_DLY(0x17); // for simu

    ddr_anaphy->REG_50 = DDR_ANA_REG_DDR_RX_DQU_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_4(0);

    ddr_anaphy->REG_54 = DDR_ANA_REG_DDR_RX_DQU_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DMU_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSU_DLY(0x17); // for simu

    ddr_anaphy->REG_58 = DDR_ANA_REG_DDR_TX_DQL_DLY_0(0x3f) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_1(0x3f) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_2(0x3f) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_3(0x3f) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_4(0x3f);

    ddr_anaphy->REG_5C = DDR_ANA_REG_DDR_TX_DQL_DLY_5(0x3f) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_6(0x3f) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_7(0x3f) |
        DDR_ANA_REG_DDR_TX_DML_DLY(0x3f) |
        DDR_ANA_REG_DDR_TX_DQSL_DLY(0); //

    ddr_anaphy->REG_60 = DDR_ANA_REG_DDR_TX_DQU_DLY_0(0x3f) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_1(0x3f) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_2(0x3f) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_3(0x3f) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_4(0x3f);

    ddr_anaphy->REG_64 = DDR_ANA_REG_DDR_TX_DQU_DLY_5(0x3f) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_6(0x3f) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_7(0x3f) |
        DDR_ANA_REG_DDR_TX_DMU_DLY(0x3f) |
        DDR_ANA_REG_DDR_TX_DQSU_DLY(0); // 20

    ddr_anaphy->REG_68 = DDR_ANA_REG_DDR_TX_CA_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_4(0);

    ddr_anaphy->REG_6C = DDR_ANA_REG_DDR_TX_CA_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_8(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_9(0);
}

void ddr_dll_init_config_simu(void)
{
    ddr_anaphy ->REG_40 = DDR_ANA_REG_DDR_TX_CS_DLY(0) |
        DDR_ANA_REG_DDR_TX_CKE_DLY(0) |
        DDR_ANA_REG_DDR_TX_CLK_DLY(0) |
        DDR_ANA_REG_DDR_TX_ODT_DLY(0);

    ddr_anaphy ->REG_44 = DDR_ANA_REG_DDR_DQL_RDGT_DLY(0) |
        DDR_ANA_REG_DDR_DQU_RDGT_DLY(0);

    ddr_anaphy ->REG_48 = DDR_ANA_REG_DDR_RX_DQL_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_4(0);

    ddr_anaphy ->REG_4C = DDR_ANA_REG_DDR_RX_DQL_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DML_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSL_DLY(0x17); // for simu

    ddr_anaphy ->REG_50 = DDR_ANA_REG_DDR_RX_DQU_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_4(0);

    ddr_anaphy ->REG_54 = DDR_ANA_REG_DDR_RX_DQU_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DMU_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSU_DLY(0x17); // for simu

    ddr_anaphy ->REG_58 = DDR_ANA_REG_DDR_TX_DQL_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_4(0);

    ddr_anaphy ->REG_5C = DDR_ANA_REG_DDR_TX_DQL_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_DML_DLY(0) |
        DDR_ANA_REG_DDR_TX_DQSL_DLY(0x17); //

    ddr_anaphy ->REG_60 = DDR_ANA_REG_DDR_TX_DQU_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_4(0);

    ddr_anaphy ->REG_64 = DDR_ANA_REG_DDR_TX_DQU_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_DMU_DLY(0) |
        DDR_ANA_REG_DDR_TX_DQSU_DLY(0x17); // 20

    ddr_anaphy ->REG_68 = DDR_ANA_REG_DDR_TX_CA_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_4(0);

    ddr_anaphy ->REG_6C = DDR_ANA_REG_DDR_TX_CA_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_8(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_9(0);

    // ddr_mc_fsm_turu_to_ready_state();
}

uint32_t ddr_anaphy_dll_get_dly_in(void)
{
    return GET_BITFIELD(ddr_anaphy->REG_00, DDR_ANA_STS_DDR_DLL_DLY_IN);
}

int ddr_anaphy_dll_wait_lock(void)
{
    while ((ddr_anaphy->REG_00 & DDR_ANA_STS_DDR_DLL_LOCK) == 0) {}
#ifndef SIMU
    DDR_TRACE(0, "range = %d", g_range);
    DDR_TRACE(0, "DDR_ANA_STS_DDR_ALL_ONE = %d", ddr_anaphy->REG_00 & DDR_ANA_STS_DDR_ALL_ONE);
    DDR_TRACE(0, "DDR_ANA_STS_DDR_ALL_ZERO = %d", ddr_anaphy->REG_00 & DDR_ANA_STS_DDR_ALL_ZERO);
    DDR_TRACE(0, "DDR_ANA_STS_DDR_DLL_DLY_IN = 0x%x", GET_BITFIELD(ddr_anaphy->REG_00, DDR_ANA_STS_DDR_DLL_DLY_IN));
#endif

    return 0;
}

int ddr_anaphy_set_range(uint8_t range)
{
    uint32_t val;
    uint32_t reg_save;

    reg_save = ddr_anaphy->REG_94;
    ddr_anaphy->REG_94 |= DDR_ANA_INI_PWR_CTRL_DR_EN;
    ddr_anaphy_ch1->REG_94 = ddr_anaphy->REG_94;

    val = ddr_anaphy->REG_14;
    val &= ~(DDR_ANA_REG_DDR_DLL_RESETB | DDR_ANA_REG_DDR_DLL_CK_RDY);
    ddr_anaphy_ch1->REG_14 = ddr_anaphy->REG_14 = val;

    ddr_anaphy->REG_08 = SET_BITFIELD(ddr_anaphy->REG_08, DDR_ANA_REG_DDR_DLL_RANGE, range);
    ddr_anaphy_ch1->REG_18 =
    ddr_anaphy->REG_18 = SET_BITFIELD(ddr_anaphy->REG_18, DDR_ANA_REG_DDR_RANGE, range);

    hal_sys_timer_delay_us(50);
    val |= DDR_ANA_REG_DDR_DLL_CK_RDY;
    ddr_anaphy_ch1->REG_14 = ddr_anaphy->REG_14 = val;
    hal_sys_timer_delay_us(1);
    val |= DDR_ANA_REG_DDR_DLL_RESETB;
    ddr_anaphy_ch1->REG_14 = ddr_anaphy->REG_14 = val;;

    ddr_anaphy_ch1->REG_94 =
    ddr_anaphy->REG_94 = reg_save;
    /// TODO: wait lock

    return 0;
}

void ddr_clk_turn_hightspeed(void)
{
    hal_cmu_ddr_set_freq(DDRPLL_MHZ * 1000000);
    ddr_anaphy->REG_08 |= (1 << 12);
}

int ddr_phy_wait_tr_done(void)
{
    uint32_t val;

    do {
        val = ddr_phy->REG_030;
        val = GET_BITFIELD(val, DDR_PHY_PHY0_TR_FSM);
    }while (val != 0);

    do {
        val = ddr_phy->REG_818;
        val = GET_BITFIELD(val, DDR_PHY_PHY1_TR_FSM);
    }while (val != 0);

    return 0;
}

int ddr_mc_wait_tr_done(void)
{
    uint32_t val;

    do {
        val = ddr_mc_add->REG_90;
        val = GET_BITFIELD(val, DDRC_ADD_TR_STATE_STS_0);
    }while (val != 0);

    return 0;
}

int ddr_wait_tr_done(void)
{
    ddr_phy_wait_tr_done();
    ddr_mc_wait_tr_done();

    return 0;
}

int ddr_ip_tr_write_leveling(struct DDR_TIMING_T *ddr4)
{
    uint32_t val;
    uint32_t start, end, step, count;
    uint32_t dqs0, dqs1, ca;

#ifndef SIMU
    start = 0;
    end = 0x1f;
    step = 1;
#else
    start = 0;
    end = 0x3c;
    step = 10;
#endif
    count = (end - start) / step + 1;
    end = (count - 1) * step + start;

    ddr_mc_fsm_turu_to_config_state();

    ddr_mc->REG_328 = DDRC_WRLVL_MODE(2) | DDRC_WRLVL_REFRESH(1);

    ddr_mc_add->REG_E8 =  DDRC_ADD_T_ODT_WRLAT(1) |
        DDR_BIT_CONFIG(DDRC_ADD_WR_ODT_EN, 1) |
        DDRC_ADD_T_ODTH(6) |
        DDR_BIT_CONFIG(DDRC_ADD_WRLVL_ODT_EN, 1) |
        DDRC_ADD_T_WRLVL_EXIT(ddr4->run_timing->t_wl_nck - ddr4->run_timing->t_odtloff_nck);

    ddr_mc->REG_32C = DDRC_WRLVL_MRS(0x80 |  ddr4->config_timing->device_pw_timing.ddr4.init_mr1); //mr1 val
    ddr_mc->REG_338 = DDRC_T_WRLVL_EN(ddr4->run_timing->t_wrlvl_en_nck);
    ddr_mc->REG_33C = DDRC_T_WRLVL_WW(ddr4->run_timing->t_wrlvl_ww_nck);

    ddr_phy->REG_044 =
        DDR_PHY_TR_WRLVL_WLDQSEN_CH0(ddr4->run_timing->t_tr_wrlvl_wldqsen_nck) |
        DDR_PHY_TR_WRLVL_WLO_CH0(ddr4->run_timing->t_tr_wrlvl_wlo_nck);
    // ddr_phy->REG_82C = ddr_phy->REG_044;

    ddr_phy->REG_048 = DDR_PHY_TR_WRLVL_DQS0_DLYMIN_CH0(start) |
        DDR_PHY_TR_WRLVL_DQS0_DLYSTEP_CH0(step) |
        DDR_PHY_TR_WRLVL_DQS0_DLYMAX_CH0(end);
    // ddr_phy->REG_830 = ddr_phy->REG_048;
    ddr_phy->REG_04C = DDR_PHY_TR_WRLVL_DQS1_DLYMIN_CH0(start) |
        DDR_PHY_TR_WRLVL_DQS1_DLYSTEP_CH0(step) |
        DDR_PHY_TR_WRLVL_DQS1_DLYMAX_CH0(end);

    ddr_mc_fsm_turu_to_ready_state();

    ca = 0;
    ddr_ca_dly_set(3, ca);
    do {
        DDR_ASSERT(ca <= 0x3f, "CA dly touch the max val");
        ddr_ca_dly_set(3, ca);

#ifdef DRR_32BITS
        ddr_anaphy_ch1->REG_18 |= DDR_ANA_REG_DDR_CATRAIN_EN;
#endif
        ddr_anaphy->REG_18 |= DDR_ANA_REG_DDR_CATRAIN_EN;

        ddr_phy->REG_030 = DDR_PHY_PHY0_WRLVL_TR_REQ;
        ddr_wait_tr_done();

        ddr_anaphy_ch1->REG_18 &= ~DDR_ANA_REG_DDR_CATRAIN_EN;
        ddr_anaphy->REG_18 &= ~DDR_ANA_REG_DDR_CATRAIN_EN;

        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_WRLVL_DQS0_VAL = 0x%08x", ddr_phy->REG_050);
        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_WRLVL_DQS1_VAL = 0x%08x", ddr_phy->REG_054);

        dqs0 = count - func_find_boundary_l(ddr_phy->REG_050);
        dqs0 *= step;
        dqs1 = count - func_find_boundary_l(ddr_phy->REG_054);
        dqs1 *= step;
        DDR_TRACE(0, "DQS0 = %d, DQS1 = %d",dqs0, dqs1);

        if ((dqs0 <= step) || (dqs1 <= step)) {
            ca++;
            DDR_TRACE(0, "extend CA dly an statrt tranning again (ca = 0x%x)\n", ca);
            continue;
        }

        break;
    } while(1);

    val = ddr_anaphy->REG_5C;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_TX_DQSL_DLY, dqs0);
    ddr_anaphy->REG_5C = val;

    val = ddr_anaphy->REG_64;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_TX_DQSU_DLY, dqs1);
    ddr_anaphy->REG_64 = val;

#ifndef ODT_DISABLE
    val = MR2_CWL((ddr4->config_timing ->device_pw_timing.ddr4.init_mr2 >> 3 & 0x7)) |
        MR2_LP_ASR(3) |
        MR2_RTT_WR(1);  //dynamic odt(RTT_WR)
    ddr_mr_write(2, val);
#endif

    return 0;
}

void ddr_ip_tr_read_data_eye(struct DDR_TIMING_T *ddr4)
{
    uint32_t val;
    int l_r, l, r;
    uint32_t start, end, step, count;
    uint32_t rx_dq_off_set, dll_dly_in;

#ifndef SIMU
    start = 0;
    end = 0x3e;
    step = 2;
#else
    start = 0;
    end = 0x3c;
    step = 10;
#endif
    count = (end - start) / step + 1;
    end = (count - 1) * step + start;

    ddr_mc_fsm_turu_to_config_state();

    ddr_phy->REG_0BC = DDR_PHY_TR_RDLVL_DQ_PATTERN00(0xff00ff00);
    ddr_phy->REG_0C0 = DDR_PHY_TR_RDLVL_DQ_PATTERN01(0xff00ff00);
    ddr_phy->REG_0C4 = DDR_PHY_TR_RDLVL_DQ_PATTERN10(0xff00ff00);
    ddr_phy->REG_0C8 = DDR_PHY_TR_RDLVL_DQ_PATTERN11(0xff00ff00);

    val = MR3_MPR_PAGE(0) |
        MR3_MPR_OP | //read preample training must enable MPR access
        MR3_MPR_TEMP_READ_ENABLE |
        MR3_MPR_FINE_REFRESH(0) |
        MR3_WRITE_CMD_LAT_CRC_DM(1) |
        MR3_MPR_READ_FORMAT(0);
    ddr_mr_write(3, val);

    ddr_mc->REG_308 = DDRC_RDLVL_MODE(2) |
        DDR_BIT_CONFIG(DDRC_RDLVL_SETUP, 0) |
        DDRC_RDLVL_COMMAND(2) |
        DDRC_RDLVL_REFRESH(1) |
        DDR_BIT_CONFIG(DDRC_RDLVL_REG_SELECT, 0);

    ddr_mc->REG_30C = DDRC_RDLVL_MRS(0x400 | ddr4->config_timing->device_pw_timing.ddr4.init_mr4); // mr4 val

    ddr_mc->REG_31C = DDRC_T_RDLVL_RR(ddr4->run_timing->t_rdlvl_rr_nck);
    ddr_mc->REG_318 = DDRC_T_RDLVL_EN(ddr4->run_timing->t_rdlvl_en_nck);

    ddr_phy->REG_0AC = DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH0(start) |
        DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH0(step) |
        DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH0(end);
    ddr_phy->REG_0B0 = DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH0(start) |
        DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH0(step) |
        DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH0(end);

    ddr_mc_fsm_turu_to_ready_state();

    rx_dq_off_set = 8;
    dll_dly_in = ddr_anaphy_dll_get_dly_in();
    do {
        ddr_rx_dq_dly_set(rx_dq_off_set);
        rx_dq_off_set += 4;

        ddr_phy->REG_030 = DDR_PHY_PHY0_RDLVL_EYE_TR_REQ | DDR_PHY_PHY0_RD_PREAMPLE_TR_EN;
        ddr_wait_tr_done();

        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_RX_DQS0_VAL = 0x%08x", ddr_phy->REG_0B4);
        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_RX_DQS1_VAL = 0x%08x", ddr_phy->REG_0B8);

        l_r =  func_find_boundary_r_l(ddr_phy->REG_0B4);
        r = (count - ((l_r & 0xff00) >> 8)) * step;
        l = (count - (l_r & 0xff)) * step;
        DDR_TRACE(0, "l = 0x%x :: r = 0x%x", l, r);
        if ((r <= step) && (l < r + dll_dly_in / 10 * 6)) {
            DDR_TRACE_WARNING(0,
                "Can not find the right boundary of rx dqs0, extend rx dq dly and do tr read eye again");
            continue;
        }

        DDR_ASSERT(l > r + dll_dly_in / 2, "Available rx dqs0 dly is too small");
        val = ddr_anaphy->REG_4C;
        val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSL_DLY, ((l + r) / 2 - 1));
        ddr_anaphy->REG_4C = val;

        l_r =  func_find_boundary_r_l(ddr_phy->REG_0B8);
        r = (count - ((l_r & 0xff00) >> 8)) * step;
        l = (count - (l_r & 0xff)) * step;
        DDR_TRACE(0, "l = 0x%x :: r = 0x%x", l, r);
        if ((r <= step) && (l < r + dll_dly_in / 10 * 6)) {
            DDR_TRACE_WARNING(0,
                "Can not find the right boundary of rx dqs1, extend rx dq dly and do tr read eye again");
            continue;
        }

        DDR_ASSERT(l > r + (dll_dly_in / 2), "Available rx dqs1 dly is too small");
        val = ddr_anaphy->REG_54;
        val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSU_DLY, ((l + r) / 2 - 1));
        ddr_anaphy->REG_54 = val;

        break;
    } while (1);

    ddr_mr_write(4, ddr4->config_timing->device_pw_timing.ddr4.init_mr4);
    hal_sys_timer_delay_us(100);
    ddr_mr_write(3, ddr4->config_timing->device_pw_timing.ddr4.init_mr3);
    hal_sys_timer_delay_us(100);
}

void ddr_ip_tr_read_data_eye_vref(struct DDR_TIMING_T *ddr4)
{
    POSSIBLY_UNUSED uint32_t val;
    POSSIBLY_UNUSED int l_r, l, r;
    POSSIBLY_UNUSED uint32_t start, end, step, count;
    uint32_t dll_dly_in, vref0_code, vref1_code;

#ifndef SIMU
    start = 0;
    end = 0x3e;
    step = 2;
#else
    start = 0;
    end = 0x3e;
    step = 10;
#endif
    count = (end - start) / step + 1;
    end = (count - 1) * step + start;

    ddr_mc_fsm_turu_to_config_state();

    ddr_phy->REG_0BC = DDR_PHY_TR_RDLVL_DQ_PATTERN00(0xff00ff00);
    ddr_phy->REG_0C0 = DDR_PHY_TR_RDLVL_DQ_PATTERN01(0xff00ff00);
    ddr_phy->REG_0C4 = DDR_PHY_TR_RDLVL_DQ_PATTERN10(0xff00ff00);
    ddr_phy->REG_0C8 = DDR_PHY_TR_RDLVL_DQ_PATTERN11(0xff00ff00);

    val = MR3_MPR_PAGE(0) |
        MR3_MPR_OP | //read preample training must enable MPR access
        MR3_MPR_TEMP_READ_ENABLE |
        MR3_MPR_FINE_REFRESH(0) |
        MR3_WRITE_CMD_LAT_CRC_DM(1) |
        MR3_MPR_READ_FORMAT(0);
    ddr_mr_write(3, val);

    ddr_mc->REG_308 = DDRC_RDLVL_MODE(2) |
        DDR_BIT_CONFIG(DDRC_RDLVL_SETUP, 0) |
        DDRC_RDLVL_COMMAND(2) |
        DDRC_RDLVL_REFRESH(1) |
        DDR_BIT_CONFIG(DDRC_RDLVL_REG_SELECT, 0);

    // mr4 value in read gate training--read from MPR
    ddr_mc->REG_30C = DDRC_RDLVL_MRS(0x400 | ddr4->config_timing->device_pw_timing.ddr4.init_mr4);

    ddr_mc->REG_31C = DDRC_T_RDLVL_RR(ddr4->run_timing->t_rdlvl_rr_nck);
    ddr_mc->REG_318 = DDRC_T_RDLVL_EN(ddr4->run_timing->t_rdlvl_en_nck);

    ddr_phy->REG_0AC = DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH0(start) |
        DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH0(step) |
        DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH0(end);
    ddr_phy->REG_0B0 = DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH0(start) |
        DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH0(step) |
        DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH0(end);

    ddr_mc_fsm_turu_to_ready_state();

    dll_dly_in = ddr_anaphy_dll_get_dly_in();

    // ddr_rx_dq_dly_set(8);

    vref0_code = 0x0;
    vref1_code = 0x0;
    for (int vref = 0; vref < 0x80; vref += 2) {
        val = ddr_anaphy->REG_20;
        val |= DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_MODE;
        val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES, vref);
        ddr_anaphy->REG_20 = val;

        val = ddr_anaphy->REG_28;
        val |= DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_MODE;
        val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES, vref);
        ddr_anaphy->REG_28 = val;
        DDR_TRACE(0, " vref = %02d", vref);

        ddr_phy->REG_030 = DDR_PHY_PHY0_RDLVL_EYE_TR_REQ | DDR_PHY_PHY0_RD_PREAMPLE_TR_EN;
        ddr_wait_tr_done();

        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_RX_DQS0_VAL = 0x%08x", ddr_phy->REG_0B4);
        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_RX_DQS1_VAL = 0x%08x", ddr_phy->REG_0B8);

        l_r =  func_find_boundary_r_l(ddr_phy->REG_0B4);
        r = (count - ((l_r & 0xff00) >> 8)) * step;
        l = (count - (l_r & 0xff)) * step;
        DDR_TRACE(0, "l = 0x%x :: r = 0x%x", l, r);
        if ((l > r) && (l - r > (vref0_code & 0xff) + 1)) {
            vref0_code = (vref << 24 ) | l << 16 | r << 8 | (l - r);
        }
        
        l_r =  func_find_boundary_r_l(ddr_phy->REG_0B8);
        r = (count - ((l_r & 0xff00) >> 8)) * step;
        l = (count - (l_r & 0xff)) * step;
        DDR_TRACE(0, "l = 0x%x :: r = 0x%x", l, r);
        if ((l > r) && (l - r > (vref1_code & 0xff) + 1)) {
            vref1_code = (vref << 24 ) | l << 16 | r << 8 | (l - r);
        }
    }
    DDR_TRACE(0, "----  vref0_code = 0x%08x, vref1_code = 0x%08x  ----", vref0_code, vref1_code);

    r = (vref0_code >> 8) & 0xff;
    l = (vref0_code >> 16) & 0xff;
    DDR_TRACE(0, "l = 0x%x :: r = 0x%x :: vref = %d", l, r, (vref0_code >> 24) & 0xff);
    DDR_ASSERT(l > r + dll_dly_in / 2, "Available rx dqs0 dly is too small");

    val = ddr_anaphy->REG_20;
    val |= DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_MODE;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES, (vref0_code >> 24) & 0xff);
    ddr_anaphy->REG_20 = val;
    val = ddr_anaphy->REG_4C;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSL_DLY, ((l + r) / 2 - 1));
    ddr_anaphy->REG_4C = val;

    r = (vref1_code >> 8) & 0xff;
    l = (vref1_code >> 16) & 0xff;
    DDR_TRACE(0, "l = 0x%x :: r = 0x%x :: vref = %d", l, r, (vref1_code >> 24) & 0xff);
    DDR_ASSERT(l > r + ((ddr_anaphy_dll_get_dly_in() / 2)), "Available rx dqs1 dly is too small");

    val = ddr_anaphy->REG_28;
    val |= DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_MODE;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES,(vref1_code >> 24) & 0xff);
    ddr_anaphy->REG_28 = val;
    val = ddr_anaphy->REG_54;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSU_DLY, ((l + r) / 2 - 1));
    ddr_anaphy->REG_54 = val;

    ddr_mr_write(4, ddr4->config_timing->device_pw_timing.ddr4.init_mr4);
    hal_sys_timer_delay_us(100);
    ddr_mr_write(3, ddr4->config_timing->device_pw_timing.ddr4.init_mr3);
    hal_sys_timer_delay_us(100);
}

void ddr_ip_tr_read_gate(struct DDR_TIMING_T *ddr4)
{
    uint32_t val, temp, dly_in, r;
    uint32_t rx_dqs0, rx_dqs1, dqsck0, dqsck1, rdgt_dly, rdgt_ext, dqsck;
    int dqsck_off_set;
    uint32_t start, end, step, count;

#ifndef SIMU
    start = 0;
    end = 0x3e;
    step = 2;
#else
    start = 0;
    end = 0x3c;
    step = 10;
#endif
    count = (end - start) / step + 1;
    end = (count - 1) * step + start;

#if (DDRPLL_MHZ <400)
    dqsck_off_set = 2;
#elif (DDRPLL_MHZ <= 600)
    dqsck_off_set = 4;
#else
    dqsck_off_set = 5;
#endif

    ddr_mc_fsm_turu_to_config_state();

    ddr_mr_write(4, 0x400 | ddr4->config_timing->device_pw_timing.ddr4.init_mr4);
    hal_sys_timer_delay_us(100);

#ifdef DRR_32BITS
    ddr_anaphy_ch1->REG_18 |= DDR_ANA_REG_DDR_CATRAIN_EN;
#endif
    ddr_anaphy->REG_18 |= DDR_ANA_REG_DDR_CATRAIN_EN;

    ddr_mc->REG_308 = DDRC_RDLVL_MODE(2) |
        DDR_BIT_CONFIG(DDRC_RDLVL_SETUP, 0) |
        DDRC_RDLVL_COMMAND(3) |
        DDRC_RDLVL_REFRESH(1) |
        DDR_BIT_CONFIG(DDRC_RDLVL_REG_SELECT, 0);

    ddr_mc->REG_30C = DDRC_RDLVL_MRS(0x4); //mr3 val

    // tRDLVL_RR = 4+`f_400_rl+8+8 //cmd+rl+bl/8+8--sync
    ddr_mc->REG_31C = DDRC_T_RDLVL_RR(ddr4->run_timing->t_rdlvl_rr_nck);
    // tPDLVL_EN  f_run_t_mrd
    ddr_mc->REG_318 = DDRC_T_RDLVL_EN(ddr4->run_timing->t_rdlvl_en_nck);

    ddr_phy->REG_034 = DDR_PHY_TR_RDLVL_GT0_DLYMIN_CH0(start) |
        DDR_PHY_TR_RDLVL_GT0_DLYSTEP_CH0(step) |
        DDR_PHY_TR_RDLVL_GT0_DLYMAX_CH0(end);
    ddr_phy->REG_038 = DDR_PHY_TR_RDLVL_GT1_DLYMIN_CH0(start) |
        DDR_PHY_TR_RDLVL_GT1_DLYSTEP_CH0(step) |
        DDR_PHY_TR_RDLVL_GT1_DLYMAX_CH0(end);

    val = ddr_anaphy->REG_20;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_RDGT_RANGE, g_range);
    ddr_anaphy->REG_20 = val;
    val = ddr_anaphy->REG_28;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_RDGT_RANGE, g_range);
    ddr_anaphy->REG_28 = val;

    val = ddr_anaphy->REG_4C;
    rx_dqs0 = GET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSL_DLY);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSL_DLY, 0);
    ddr_anaphy->REG_4C = val;

    val = ddr_anaphy->REG_54;
    rx_dqs1 = GET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSU_DLY);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSU_DLY, 0);
    ddr_anaphy->REG_54 = val;

    dqsck0 = dqsck1 = 0;
    dly_in = ddr_anaphy_dll_get_dly_in();

    val = ddr_phy->REG_000;
    rdgt_ext = GET_BITFIELD(ddr_phy->REG_000, DDR_PHY_T_RDGT_EXT0_CH0);
    // dqsck = GET_BITFIELD(ddr_phy->REG_000, DDR_PHY_T_DQSCK0_CH0);
    dqsck = ddr4->run_timing->t_dqsck0_nhalfck;
    val = SET_BITFIELD(val, DDR_PHY_T_RDGT_EXT0_CH0, 8);
    val = SET_BITFIELD(val, DDR_PHY_T_RDGT_EXT1_CH0, 8);
    ddr_phy->REG_000 = val;

    for (dqsck_off_set = 0; dqsck + dqsck_off_set <= 16; dqsck_off_set++) {
        val = ddr_phy->REG_000;
        val = SET_BITFIELD(val, DDR_PHY_T_DQSCK0_CH0, dqsck + dqsck_off_set);
        val = SET_BITFIELD(val, DDR_PHY_T_DQSCK1_CH0, dqsck + dqsck_off_set);
        ddr_phy->REG_000 = val;

        ddr_mc_fsm_turu_to_ready_state();

        ddr_phy->REG_030 = DDR_PHY_PHY0_RDLVL_GT_TR_REQ;

        ddr_wait_tr_done();

        ddr_anaphy_ch1->REG_18 &= ~DDR_ANA_REG_DDR_CATRAIN_EN;
        ddr_anaphy->REG_18 &= ~DDR_ANA_REG_DDR_CATRAIN_EN;

        DDR_TRACE(0, "## dqsck = %d ##", dqsck + dqsck_off_set);
        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_GT_DQS0_VAL = 0x%08x", ddr_phy->REG_03C);
        DDR_TRACE(0, "RESULT: DDR_PHY_PHY0_TR_GT_DQS1_VAL = 0x%08x", ddr_phy->REG_040);

        val = ddr_phy->REG_03C;
        if(!(dqsck0 & 0x80000000)) {
            if (val) {
                temp = func_find_boundary_l_r(val);
                val = (temp & 0xff) != 0 ? 1 : (((temp & 0xff00) >> 8) - (temp & 0xff) >= dly_in / step) ? 1 : 0;
                dqsck0 = (dqsck + dqsck_off_set) | (val ? 0x80000000 : 0);
                dqsck0 |= (((count - (temp & 0xff)) * step) << 8);
                dqsck0 |= 0x40000000;
            } else if (dqsck0 & 0x40000000) {
                dqsck0 |= 0x80000000;
                dqsck0 = (dqsck0 & ~(0xff << 8)) | (count * step) << 8;
            }
        }

        val = ddr_phy->REG_040;
        if(!(dqsck1 & 0x80000000)) {
            if (val) {
                temp = func_find_boundary_l_r(val);
                val = (temp & 0xff) != 0 ? 1 : (((temp & 0xff00) >> 8) - (temp & 0xff) >= dly_in / step) ? 1 : 0;
                dqsck1 = (dqsck + dqsck_off_set) | (val ? 0x80000000 : 0);
                dqsck1 |= (((count - (temp & 0xff)) * step) << 8);
                dqsck1 |= 0x40000000;
            } else if (dqsck1 & 0x40000000) {
                dqsck1 |= 0x80000000;
                dqsck1 = (dqsck1 & ~(0xff << 8)) | (count * step) << 8;
            }
        }

        if((dqsck0 & 0x80000000) && (dqsck1 & 0x80000000)) {
            break;
        }
    }

    DDR_ASSERT(dqsck0 & 0x80000000, "Can not find available dqsck0 and rdgt0");
    DDR_ASSERT(dqsck1 & 0x80000000, "Can not find available dqsck1 and rdgt1");

    dly_in += 8;
    // dly_in += (dly_in / 5);

    r = (dqsck0 >> 8) & 0xff;
    dqsck0 &= 0xff;
    DDR_TRACE(0, "rdgt0 boundary is %d, dqsck0 = %d, rx_dqs0 = %d", r, dqsck0, rx_dqs0);

    // temp = r + rx_dqs0;
    // val = dly_in * 8 / 5;
    temp = r + rx_dqs0 + (rx_dqs0 * 3 + 2) / 10;
    val = dly_in * 3 / 2;
    if (temp > val) {
        dqsck = dqsck0;
        rdgt_dly = temp - val;
    } else {
        dqsck = dqsck0 - 1;
        rdgt_dly = dly_in - (val - temp);
    }
    DDR_TRACE(0, "dqsck0 = %d", dqsck);
    DDR_TRACE(0, "rdgt0 = %d", rdgt_dly);

    val = ddr_phy->REG_000;
    val = SET_BITFIELD(val, DDR_PHY_T_DQSCK0_CH0, dqsck);
    ddr_phy->REG_000 = val;
    val = ddr_anaphy->REG_44;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_RDGT_DLY, rdgt_dly);
    ddr_anaphy->REG_44 = val;

    r = (dqsck1 >> 8) & 0xff;
    dqsck1 &= 0xff;
    DDR_TRACE(0, "rdgt1 boundary is %d, dqsck1 = %d, rx_dqs1 = %d", r, dqsck1, rx_dqs1);

    // temp = r + rx_dqs1;
    // val = dly_in * 8 / 5;
    temp = r + rx_dqs1 + (rx_dqs1 * 1 + 2) / 10;
    val = dly_in * 3 / 2;
    if (temp > val) {
        dqsck = dqsck1;
        rdgt_dly = temp - val;
    } else {
        dqsck = dqsck1 - 1;
        rdgt_dly = dly_in - (val - temp);
    }
    DDR_TRACE(0, "dqsck1 = %d", dqsck);
    DDR_TRACE(0, "rdgt_dly1 = %d", rdgt_dly);

    val = ddr_phy->REG_000;
    val = SET_BITFIELD(val, DDR_PHY_T_DQSCK1_CH0, dqsck);
    ddr_phy->REG_000 = val;
    val = ddr_anaphy->REG_44;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_RDGT_DLY, rdgt_dly);
    ddr_anaphy->REG_44 = val;

    val = ddr_phy->REG_000;
    val = SET_BITFIELD(val, DDR_PHY_T_RDGT_EXT0_CH0, rdgt_ext);
    val = SET_BITFIELD(val, DDR_PHY_T_RDGT_EXT1_CH0, rdgt_ext);
    ddr_phy->REG_000 = val;

    val = ddr_anaphy->REG_4C;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSL_DLY, rx_dqs0);
    ddr_anaphy->REG_4C = val;

    val = ddr_anaphy->REG_54;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQSU_DLY, rx_dqs1);
    ddr_anaphy->REG_54 = val;

    ddr_mr_write(4, ddr4->config_timing->device_pw_timing.ddr4.init_mr4);
    hal_sys_timer_delay_us(100);
}

void ddr_tx_dq_dly_set(int channel, uint32_t dq)
{
    uint32_t val;

    if (channel & (1 << 0)) {
        ddr_anaphy->REG_58 = DDR_ANA_REG_DDR_TX_DQL_DLY_0(dq) |
            DDR_ANA_REG_DDR_TX_DQL_DLY_1(dq) |
            DDR_ANA_REG_DDR_TX_DQL_DLY_2(dq) |
            DDR_ANA_REG_DDR_TX_DQL_DLY_3(dq) |
            DDR_ANA_REG_DDR_TX_DQL_DLY_4(dq);

        val = ddr_anaphy->REG_5C;
        val &= ~(DDR_ANA_REG_DDR_TX_DQL_DLY_5_MASK | DDR_ANA_REG_DDR_TX_DQL_DLY_6_MASK |
            DDR_ANA_REG_DDR_TX_DQL_DLY_7_MASK | DDR_ANA_REG_DDR_TX_DML_DLY_MASK);
        val |= DDR_ANA_REG_DDR_TX_DQL_DLY_5(dq) |
            DDR_ANA_REG_DDR_TX_DQL_DLY_6(dq) |
            DDR_ANA_REG_DDR_TX_DQL_DLY_7(dq) |
            DDR_ANA_REG_DDR_TX_DML_DLY(dq);
        ddr_anaphy->REG_5C = val;
    }

    if (channel & (1 << 1)) {
        ddr_anaphy->REG_60 = DDR_ANA_REG_DDR_TX_DQU_DLY_0(dq) |
            DDR_ANA_REG_DDR_TX_DQU_DLY_1(dq) |
            DDR_ANA_REG_DDR_TX_DQU_DLY_2(dq) |
            DDR_ANA_REG_DDR_TX_DQU_DLY_3(dq) |
            DDR_ANA_REG_DDR_TX_DQU_DLY_4(dq);

        val = ddr_anaphy->REG_64;
        val &= ~(DDR_ANA_REG_DDR_TX_DQU_DLY_5_MASK | DDR_ANA_REG_DDR_TX_DQU_DLY_6_MASK |
            DDR_ANA_REG_DDR_TX_DQU_DLY_7_MASK | DDR_ANA_REG_DDR_TX_DMU_DLY_MASK);
        val |= DDR_ANA_REG_DDR_TX_DQU_DLY_5(dq) |
            DDR_ANA_REG_DDR_TX_DQU_DLY_6(dq) |
            DDR_ANA_REG_DDR_TX_DQU_DLY_7(dq) |
            DDR_ANA_REG_DDR_TX_DMU_DLY(dq);
        ddr_anaphy->REG_64 = val;
    }
}

int ddr_ip_tr_write_dq(struct DDR_TIMING_T *ddr4)
{
    volatile uint32_t *p_wr;
    uint32_t dly_in, val, temp1;
    uint32_t dq_ret[16] = {0};
    uint32_t dqu, dql, r, l, dqu_code = 0, dql_code = 0;
    uint32_t start, end, step, count;
    const uint32_t pattern[8] = {0xaaaa5555, /*0xcccc3333,*/ 0xf0f00f0f, 0xff0000ff, 0x0000ffff,  0xffffffff, 0x0, 0x31341D67};
    static uint32_t s_cnt = 0;

#ifndef SIMU
    start = 0;
    end = 0x3f;
    step = 2;
#else
    start = 0;
    end = 0x3f;
    step = 5;
#endif
    count = (end - start) / step + 1;

    ddr_mc_fsm_turu_to_ready_state();
    dly_in = ddr_anaphy_dll_get_dly_in();

    do {
        for (uint32_t dq_dly = start; dq_dly <= end; dq_dly += step) {
            ddr_tx_dq_dly_set(3, dq_dly);
            // DDR_TRACE(0, " DQ_DLY = %02d", dq_dly);
            p_wr = (volatile uint32_t *)0x400000;
            for (int i = 0; i < 4; i++) {
                *p_wr++ = pattern[i];
            }

            hal_sys_timer_delay_us(10);
            p_wr = (volatile uint32_t *)0x400000;
            temp1 = 0;
            for (int i = 0; i < 4; i++) {
                val = *p_wr++;
                temp1 |= (val ^ pattern[i]);
                // DDR_TRACE(0, "val%d = 0x%08x (exp: 0x%08x)--- %s",
                //     i, val, pattern[i], (val == pattern[i] ?"OK" : "NG"));
            }
            for(int i = 0; i < 16; i++) {
                // DDR_TRACE(0, "## DQ%d = %d", i, ((temp1 & (1 << i)) | (temp1 & (1 << (i + 16)))) ? 0 : 1);
                dq_ret[i] = (dq_ret[i] << 1) | (((temp1 & (1 << i)) | (temp1 & (1 << (i + 16)))) ? 0 : 1);
            }
        }

        DDR_TRACE(0, "---------------------------");
        DDR_TRACE(0, "---------------------------");
        dql = dqu = 0xffffffff;
        for (int i= 0; i < 16; i++) {
            DDR_TRACE(0, "DQ%02d = 0x%08x", i, dq_ret[i]);
            if (i < 8) {
                dql &= dq_ret[i];
            } else {
                dqu &= dq_ret[i];
            }
        }
        DDR_TRACE(0, "## DQL = 0x%08x, DQU = 0x%08x", dql, dqu);

        r = l = 0;
        if (!(dql_code & 0x80000000)) {
            r = (count - func_find_boundary_l(dql)) * step;
            l = (count - func_find_boundary_r(dql)) * step;
            DDR_TRACE(0, "dql : r = %d, l = %d", r, l);
            if (dql_code & 0x40000000) {
                r = ((count -1) * step) + r;
                dql_code |= 0x80000000;
                dql_code = (dql_code & ~(0xff << 8)) | ((l + (count - 1) * step - (count * step - step - dly_in)) << 8);
            } else if (dql) {
                dql_code |= 0x40000000;
                dql_code = (dql_code & ~(0xff)) | r;
                if (l < count * step /*|| (l - r > dly_in / 10 * 8)*/) {
                    dql_code |= 0x80000000;
                    dql_code = (dql_code & ~(0xff << 8)) | (l << 8);
                }
            }
        }

        if (!(dqu_code & 0x80000000)) {
            r = (count - func_find_boundary_l(dqu)) * step;
            l = (count - func_find_boundary_r(dqu)) * step;
            DDR_TRACE(0, "dqu : r = %d, l = %d", r, l);
            if (dqu_code & 0x40000000) {
                r = ((count -1) * step) + r;
                dqu_code |= 0x80000000;
                dqu_code = (dqu_code & ~(0xff << 8)) | ((l + (count - 1) * step - (count * step - step - dly_in)) << 8);
            } else if (dqu) {
                dqu_code |= 0x40000000;
                dqu_code = (dqu_code & ~(0xff)) | r;
                if (l < count * step /*|| (l - r > dly_in / 10 * 8)*/) {
                    dqu_code |= 0x80000000;
                    dqu_code = (dqu_code & ~(0xff << 8)) | (l << 8);
                }
            }
        }

        DDR_TRACE(0, "dql = 0x%08x, dqu =0x%08x (cnt = %d)", dql_code, dqu_code, s_cnt);

        if ((!(dql_code & 0x80000000) || !(dqu_code & 0x80000000)) && ++s_cnt < 2) {
            val = ddr_phy->REG_008;
            val = SET_BITFIELD(val, DDR_PHY_T_DDR_DQ_LAT, 2);
            ddr_phy->REG_008 = val;
            continue;
        }

        s_cnt = 0;
        break;
    } while (1);

    val = ddr_phy->REG_008;
    val = SET_BITFIELD(val, DDR_PHY_T_DDR_DQ_LAT, 1);
    ddr_phy->REG_008 = val;

    r = (dql_code & 0xff00) >> 8;
    l = dql_code & 0xff;
    DDR_ASSERT(r > (dly_in) * 6 / 10 + l, "DQL dly is too less (%d)", r - l);
    val = (r + l) >> 1;
    DDR_TRACE(0, "dql : r = %d, l = %d", r, l);
    ddr_tx_dq_dly_set(1 << 0, val > 0x3f ? 0x3f : val);

    r = (dqu_code & 0xff00) >> 8;
    l = dqu_code & 0xff;
    DDR_ASSERT(r > (dly_in) * 6 / 10 + l, "DQU dly is too less (%d)", r - l);
    val = (r + l) >> 1;
    DDR_TRACE(0, "dqu : r = %d, l = %d", r, l);
    ddr_tx_dq_dly_set(1 << 1, val > 0x3f ? 0x3f : val);

    return 0;
}

int ddr_ip_tr_write_dq_vref(struct DDR_TIMING_T *ddr4)
{
    volatile uint32_t *p_wr;
    POSSIBLY_UNUSED uint32_t dly_in, val, temp;
    uint32_t dql_vref[65] , dqu_vref[65];

    uint32_t dq_ret[16] = {0};
    uint32_t dqu, dql, r, l, dqu_code = 0, dql_code = 0;
    uint32_t start, end, step, count;
    const uint32_t pattern[8] = {0xaaaa5555, /*0xcccc3333,*/ 0xf0f00f0f, 0xff0000ff, 0x0000ffff,  0xffffffff, 0x0, 0x31341D67};
    static uint32_t s_cnt = 0;

#ifndef SIMU
    start = 0;
    end = 0x3f;
    step = 2;
#else
    start = 0;
    end = 0x3f;
    step = 5;
#endif
    count = (end - start) / step + 1;

    ddr_mc_fsm_turu_to_ready_state();
    dly_in = ddr_anaphy_dll_get_dly_in() + 5 + 2;

    dql_vref[64] = dqu_vref[64] = 0;
    for (int vref = 0; vref < 0x80; vref += 2) {
        val = ddr_anaphy->REG_20;
        val |= DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_MODE;
        val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES, vref);
        ddr_anaphy->REG_20 = val;

        val = ddr_anaphy->REG_28;
        val |= DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_MODE;
        val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES, vref);
        ddr_anaphy->REG_28 = val;
        DDR_TRACE(0, " vref = %02d", vref);

        dql_code = dqu_code = 0;
        do {
            for (uint32_t dq_dly = start; dq_dly <= end; dq_dly+= step) {
                ddr_tx_dq_dly_set(3, dq_dly);
                // DDR_TRACE(0, " DQ_DLY = %02d", dq_dly);
                p_wr = (volatile uint32_t *)0x400000;
                for (int i = 0; i < 4; i++) {
                    *p_wr++ = pattern[i];
                }

                hal_sys_timer_delay_us(10);
                p_wr = (volatile uint32_t *)0x400000;
                temp = 0;
                for (int i = 0; i < 4; i++) {
                    val = *p_wr++;
                    temp |= (val ^ pattern[i]);
                    // DDR_TRACE(0, "val%d = 0x%08x (exp: 0x%08x)--- %s",
                    //     i, val, pattern[i], (val == pattern[i] ? "OK" : "NG"));
                }
                for(int i = 0; i < 16; i++) {
                    // DDR_TRACE(0, "## DQ%d = %d", i, ((temp & (1 << i)) | (temp & (1 << (i + 16)))) ? 0 : 1);
                    dq_ret[i] = (dq_ret[i] << 1) | (((temp & (1 << i)) | (temp & (1 << (i + 16)))) ? 0 : 1);
                }
            }

            DDR_TRACE(0, "---------------------------");
            DDR_TRACE(0, "---------------------------");
            dql = dqu = 0xffffffff;
            for (int i= 0; i < 16; i++) {
                DDR_TRACE(0, "DQ%02d = 0x%08x", i, dq_ret[i]);
                if (i < 8) {
                    dql &= dq_ret[i];
                } else {
                    dqu &= dq_ret[i];
                }
            }
            DDR_TRACE(0, "## DQL = 0x%08x, DQL = 0x%08x", dql, dqu);

            if (func_find_bubble(dql) == 1) {
                DDR_TRACE_WARNING(0, "dql: BUBBLE");
                dql_code = 0x80000000;
            }
            if (func_find_bubble(dqu) == 1) {
                dqu_code = 0x80000000;
                DDR_TRACE_WARNING(0, "dqu: BUBBLE");
            }

            r = l = 0;
            if (!(dql_code & 0x80000000)) {
                r = (count - func_find_boundary_l(dql)) * step;
                l = (count - func_find_boundary_r(dql)) * step;
                DDR_TRACE(0, "dql : r = %d, l = %d", r, l);
                if (dql_code & 0x40000000) {
                    r = ((count -1) * step) + r;
                    dql_code |= 0x80000000;
                    dql_code = (dql_code & ~(0xff << 8)) | ((l + (count - 1) * step - (count * step - step - dly_in)) << 8);
                } else if (dql) {
                    dql_code |= 0x40000000;
                    dql_code = (dql_code & ~(0xff)) | r;
                    if (l < count * step /*|| (l - r > dly_in / 10 * 8)*/) {
                        dql_code |= 0x80000000;
                        dql_code = (dql_code & ~(0xff << 8)) | (l << 8);
                    }
                }
            }

            if (!(dqu_code & 0x80000000)) {
                r = (count - func_find_boundary_l(dqu)) * step;
                l = (count - func_find_boundary_r(dqu)) * step;
                DDR_TRACE(0, "dqu : r = %d, l = %d", r, l);
                if (dqu_code & 0x40000000) {
                    r = ((count -1) * step) + r;
                    dqu_code |= 0x80000000;
                    dqu_code = (dqu_code & ~(0xff << 8)) | ((l + (count - 1) * step - (count * step - step - dly_in)) << 8);
                } else if (dqu) {
                    dqu_code |= 0x40000000;
                    dqu_code = (dqu_code & ~(0xff)) | r;
                    if (l < count * step /*|| (l - r > dly_in / 10 * 8)*/) {
                        dqu_code |= 0x80000000;
                        dqu_code = (dqu_code & ~(0xff << 8)) | (l << 8);
                    }
                }
            }

            DDR_TRACE(0, "dql = 0x%08x, dqu =0x%08x", dql_code, dqu_code);

            if ((!(dql_code & 0x80000000) || !(dqu_code & 0x80000000)) && s_cnt++ < 2) {
                val = ddr_phy->REG_008;
                val = SET_BITFIELD(val, DDR_PHY_T_DDR_DQ_LAT, 2);
                ddr_phy->REG_008 = val;
                continue;
            }

            s_cnt = 0;
            break;
        } while (1);

        val = ddr_phy->REG_008;
        val = SET_BITFIELD(val, DDR_PHY_T_DDR_DQ_LAT, 1);
        ddr_phy->REG_008 = val;

        dql_vref[vref / 2] = (((dql_code & 0xff00) >> 8) - (dql_code & 0xff)) | dql_code << 8;
        dqu_vref[vref / 2] = (((dqu_code & 0xff00) >> 8) - (dqu_code & 0xff)) | dqu_code << 8;
    }

    dql_vref[64] = 0;
    dqu_vref[64] = 0;
    for(int i = 0; i < 64; i++) {
        DDR_TRACE(0, "VREF = 0x%02x: dql_len = %d, dqu_len = %d", 2 * i, dql_vref[i] & 0xff , dqu_vref[i] & 0xff);
        if (!(dql_vref[64] & 0x80000000)) {
            if (dql_vref[i] & 0xff) {
                if (!(dql_vref[64] & 0x40000000)) {
                    dql_vref[64] |= 0x40000000;
                    dql_vref[64] = (dql_vref[64] & ~(0xff)) | (i * 2);
                } else {
                    dql_vref[64] = (dql_vref[64] & ~(0xff << 8)) | ((i * 2) << 8);
                }
            } else {
                if (dql_vref[64] & 0x40000000) {
                    if (2 * i - (dql_vref[64] & (0xff)) < 10) {
                        dql_vref[64] = 0;
                    } else {
                        dql_vref[64] |= 0x80000000;
                    }
                }
            }
        }

        if (!(dqu_vref[64] & 0x80000000)) {
            if (dqu_vref[i] & 0xff) {
                if (!(dqu_vref[64] & 0x40000000)) {
                    dqu_vref[64] |= 0x40000000;
                    dqu_vref[64] = (dqu_vref[64] & ~(0xff)) | (i * 2);
                } else {
                    dqu_vref[64] = (dqu_vref[64] & ~(0xff << 8)) | ((i * 2) << 8);
                }
            } else {
                if (dqu_vref[64] & 0x40000000) {
                    if (2 * i - (dqu_vref[64] & (0xff)) < 10) {
                        dqu_vref[64] = 0;
                    } else {
                        dqu_vref[64] |= 0x80000000;
                    }
                }
            }
        }
    }

    DDR_TRACE(0, "dql_vref[64] = 0x%08x", dql_vref[64]);
    DDR_TRACE(0, "dqu_vref[64] = 0x%08x", dqu_vref[64]);

    val = ddr_phy->REG_008;
    val = SET_BITFIELD(val, DDR_PHY_T_DDR_DQ_LAT, 1);
    ddr_phy->REG_008 = val;

    temp =  (((dql_vref[64] & 0xff00) >> 8) + (dql_vref[64] & 0xff)) >> 1;
    dql_code = dql_vref[temp >> 1] >> 8;
    val = ddr_anaphy->REG_20;
    val |= DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_MODE;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQL_LPDDR4_VREF_RX_RES, temp);
    ddr_anaphy->REG_20 = val;

    temp =  (((dqu_vref[64] & 0xff00) >> 8) + (dqu_vref[64] & 0xff)) >> 1;
    dqu_code = dqu_vref[temp >> 1] >> 8;
    val = ddr_anaphy->REG_28;
    val |= DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_MODE;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_DQU_LPDDR4_VREF_RX_RES, temp);
    ddr_anaphy->REG_28 = val;

    dql_code = dql_vref[(((dql_vref[64] & 0xff00) >> 8) + (dql_vref[64] & 0xff)) >> 2] >> 8;
    dqu_code = dqu_vref[(((dqu_vref[64] & 0xff00) >> 8) + (dqu_vref[64] & 0xff)) >> 2] >> 8;
    DDR_TRACE(0, "dql_code = 0x%08x", dql_code);
    DDR_TRACE(0, "dqu_code = 0x%08x", dqu_code);

    r = (dql_code & 0xff00) >> 8;
    l = dql_code & 0xff;
    val = (r + l) >> 1;
    DDR_ASSERT(r - l > (dly_in) / 10 * 6, "DQL dly is too less");
    DDR_TRACE(0, "dql : r = %d, l = %d", r, l);
    ddr_tx_dq_dly_set(1 << 0, val > 0x3f ? 0x3f : val);

    r = (dqu_code & 0xff00) >> 8;
    l = dqu_code & 0xff;
    val = (r + l) >> 1;
    DDR_ASSERT(r - l > (dly_in) / 10 * 6, "DQU dly is too less");
    DDR_TRACE(0, "dqu : r = %d, l = %d", r, l);
    ddr_tx_dq_dly_set(1 << 1, val > 0x3f ? 0x3f : val);

    return 0;
}

uint32_t ddr4_dq_covert_on_chip(uint32_t dq)
{
    uint32_t temp, valh, vall;
    vall = 0;
    valh = 0;

    temp = dq & 0xffff;
    vall |= ((!!(temp & (1 << 0))) << 6  );
    vall |= ((!!(temp & (1 << 1))) << 7  );
    vall |= ((!!(temp & (1 << 10))) << 10);
    vall |= ((!!(temp & (1 << 11))) << 11);
    vall |= ((!!(temp & (1 << 12))) << 12);
    vall |= ((!!(temp & (1 << 13))) << 13);
    vall |= ((!!(temp & (1 << 14))) << 14);
    vall |= ((!!(temp & (1 << 15))) << 15);
    vall |= ((!!(temp & (1 << 2))) << 5);
    vall |= ((!!(temp & (1 << 3))) << 4);
    vall |= ((!!(temp & (1 << 4))) << 2);
    vall |= ((!!(temp & (1 << 5))) << 3);
    vall |= ((!!(temp & (1 << 6))) << 0);
    vall |= ((!!(temp & (1 << 7))) << 1);
    vall |= ((!!(temp & (1 << 8))) << 8);
    vall |= ((!!(temp & (1 << 9)))  << 9);

    temp = (dq & 0xffff0000) >> 16;
    valh |= ((!!(temp & (1 << 0))) << 6  );
    valh |= ((!!(temp & (1 << 1))) << 7  );
    valh |= ((!!(temp & (1 << 10))) << 10);
    valh |= ((!!(temp & (1 << 11))) << 11);
    valh |= ((!!(temp & (1 << 12))) << 12);
    valh |= ((!!(temp & (1 << 13))) << 13);
    valh |= ((!!(temp & (1 << 14))) << 14);
    valh |= ((!!(temp & (1 << 15))) << 15);
    valh |= ((!!(temp & (1 << 2))) << 5);
    valh |= ((!!(temp & (1 << 3))) << 4);
    valh |= ((!!(temp & (1 << 4))) << 2);
    valh |= ((!!(temp & (1 << 5))) << 3);
    valh |= ((!!(temp & (1 << 6))) << 0);
    valh |= ((!!(temp & (1 << 7))) << 1);
    valh |= ((!!(temp & (1 << 8))) << 8);
    valh |= ((!!(temp & (1 << 9)))  << 9);

    return ((valh << 16) | vall);
}

uint32_t ddr4_dq_covert_off_chip(uint32_t dq)
{
    return dq;
}

void ddr4_mpr_test(void)
{
    uint32_t val = 0;

    ddr_mc_fsm_turu_to_config_state();

    val = MR3_MPR_PAGE(0) |
        MR3_MPR_OP | //read preample training must enable MPR access
        MR3_MPR_TEMP_READ_ENABLE |
        MR3_MPR_FINE_REFRESH(0) |
        MR3_WRITE_CMD_LAT_CRC_DM(1) |
        MR3_MPR_READ_FORMAT(1);  // 0 serial
    ddr_mr_write(3, val);
    hal_sys_timer_delay_us(100);

    val = MR4_TRMP_CTRL_RF_MODE;
    ddr_mr_write(4, val | ddr4_timing.config_timing->device_pw_timing.ddr4.init_mr4);

    ddr_mc_add->REG_40 |= DDRC_ADD_RXFIFO_CLR | DDRC_ADD_TXFIFO_CLR;

    ddr_mc->REG_108 = DDRC_DIRECT_ADDR(0) | DDRC_DIRECT_BA(0) |
        DDRC_DIRECT_CMD(DIRECT_CMD_MPC_RDDQC);

    do {
        val = !!(ddr_mc_add->REG_60 & DDRC_ADD_MGR_RXFIFO_EMPTY);
    } while (val == 1);
    hal_sys_timer_delay_us(1000);

    DDR_TRACE(0,"1-Read FIFO --- 0x%08x", DQ_CONVERT(ddr_mc_add->REG_5C));
    DDR_TRACE(0,"2-Read FIFO --- 0x%08x", DQ_CONVERT(ddr_mc_add->REG_5C));
    DDR_TRACE(0,"3-Read FIFO --- 0x%08x", DQ_CONVERT(ddr_mc_add->REG_5C));
    DDR_TRACE(0,"4-Read FIFO --- 0x%08x", DQ_CONVERT(ddr_mc_add->REG_5C));

    ddr_mr_write(4, ddr4_timing.config_timing->device_pw_timing.ddr4.init_mr4);
    hal_sys_timer_delay_us(100);
    ddr_mr_write(3, ddr4_timing.config_timing->device_pw_timing.ddr4.init_mr3);
    hal_sys_timer_delay_us(100);

    ddr_mc_fsm_turu_to_ready_state();
}

void ddr_dq_mux(void)
{
    enum {
        DDR_DQ0 = 0,
        DDR_DQ1,
        DDR_DQ2,
        DDR_DQ3,
        DDR_DQ4,
        DDR_DQ5,
        DDR_DQ6,
        DDR_DQ7,
        DDR_DQ8,
        DDR_DQ9,
        DDR_DQ10,
        DDR_DQ11,
        DDR_DQ12,
        DDR_DQ13,
        DDR_DQ14,
        DDR_DQ15,
        DDR_DQ_QUITY = 0x10,
    };

    POSSIBLY_UNUSED uint8_t rx_buffer_map[16];
    POSSIBLY_UNUSED uint8_t tx_buffer_map[16] = {
        DDR_DQ6, DDR_DQ7, DDR_DQ5,  DDR_DQ4,  DDR_DQ2,  DDR_DQ3,  DDR_DQ0,  DDR_DQ1,
        DDR_DQ8, DDR_DQ9, DDR_DQ10, DDR_DQ11, DDR_DQ12, DDR_DQ13, DDR_DQ14, DDR_DQ15};

    for (int i = 0; i < 16; i++) {
        rx_buffer_map[tx_buffer_map[i]] = i;
    }

    //TX dq mux reg config

    //RX dq mux reg config
}

void ddr_pin_mux_read_fifo(void)
{
    // CTRL pad mux
    ddr_phy->REG_300 =
        DDR_PHY_PIN_MUX_CS_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CKE_IDX(DDR4_PAD_CKE_N) |
        DDR_PHY_PIN_MUX_CLK_IDX(DDR4_PAD_CLK_N) | //clk & clkn
        DDR_PHY_PIN_MUX_ODT_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA0_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA1_IDX(DDR4_PAD_CS1_N);
    ddr_phy->REG_304 =
        DDR_PHY_PIN_MUX_CA2_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA3_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA4_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA5_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA6_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA7_IDX(DDR4_PAD_CS1_N);
    ddr_phy->REG_308 =
        DDR_PHY_PIN_MUX_CA8_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN_MUX_CA9_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CS_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CKE_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CLK_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_ODT_IDX(DDR4_PAD_CS1_N);

    ddr_phy->REG_30C =
        DDR_PHY_PIN1_MUX_CA0_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA1_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA2_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA3_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA4_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA5_IDX(DDR4_PAD_CS1_N);

    ddr_phy->REG_310 =
        DDR_PHY_PIN1_MUX_CA6_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA7_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA8_IDX(DDR4_PAD_CS1_N) |
        DDR_PHY_PIN1_MUX_CA9_IDX(DDR4_PAD_CS1_N);
}

void ddr_pin_mux_on_chip(void)
{
    // CTRL pad mux
    ddr_phy->REG_300 =
        DDR_PHY_PIN_MUX_CS_IDX(DDR4_PAD_CS_N) |
        DDR_PHY_PIN_MUX_CKE_IDX(DDR4_PAD_CKE_N) |
        DDR_PHY_PIN_MUX_CLK_IDX(DDR4_PAD_CLK_N) | //clk & clkn
        DDR_PHY_PIN_MUX_ODT_IDX(DDR4_PAD_ODT_N) |
        DDR_PHY_PIN_MUX_CA0_IDX(DDR4_PAD_ACT_N) |
        DDR_PHY_PIN_MUX_CA1_IDX(DDR4_PAD_WE_N);
    ddr_phy->REG_304 =
        DDR_PHY_PIN_MUX_CA2_IDX(DDR4_PAD_CA4) |
        DDR_PHY_PIN_MUX_CA3_IDX(DDR4_PAD_BG0) |
        DDR_PHY_PIN_MUX_CA4_IDX(DDR4_PAD_BA0) |
        DDR_PHY_PIN_MUX_CA5_IDX(DDR4_PAD_BA1) |
        DDR_PHY_PIN_MUX_CA6_IDX(DDR4_PAD_CA12) |
        DDR_PHY_PIN_MUX_CA7_IDX(DDR4_PAD_CA10);
    ddr_phy->REG_308 =
        DDR_PHY_PIN_MUX_CA8_IDX(DDR4_PAD_CAS_N) |
        DDR_PHY_PIN_MUX_CA9_IDX(DDR4_PAD_RAS_N) |
        DDR_PHY_PIN1_MUX_CS_IDX(DDR4_PAD_CA8) |
        DDR_PHY_PIN1_MUX_CKE_IDX(DDR4_PAD_NC) |
        DDR_PHY_PIN1_MUX_CLK_IDX(DDR4_PAD_NC) |
        DDR_PHY_PIN1_MUX_ODT_IDX(DDR4_PAD_NC);

    ddr_phy->REG_30C =
        DDR_PHY_PIN1_MUX_CA0_IDX(DDR4_PAD_CA6) |
        DDR_PHY_PIN1_MUX_CA1_IDX(DDR4_PAD_CA0) |
        DDR_PHY_PIN1_MUX_CA2_IDX(DDR4_PAD_CA13) |
        DDR_PHY_PIN1_MUX_CA3_IDX(DDR4_PAD_CA7) |
        DDR_PHY_PIN1_MUX_CA4_IDX(DDR4_PAD_CA5) |
        DDR_PHY_PIN1_MUX_CA5_IDX(DDR4_PAD_CA3);

    ddr_phy->REG_310 =
        DDR_PHY_PIN1_MUX_CA6_IDX(DDR4_PAD_CA1) |
        DDR_PHY_PIN1_MUX_CA7_IDX(DDR4_PAD_CA9) |
        DDR_PHY_PIN1_MUX_CA8_IDX(DDR4_PAD_CA11) |
        DDR_PHY_PIN1_MUX_CA9_IDX(DDR4_PAD_CA2);

    /// DQ pad MUX
}

void ddr_delay_mux_on_chip(void)
{
    uint32_t val;

    val = ddr_phy->REG_414;
    val = SET_BITFIELD(val, DDR_PHY_DLY_MUX_TX_CA0_IDX, DDR4_DLY_CS1);
    val = SET_BITFIELD(val, DDR_PHY_DLY_MUX_TX_CA1_IDX, DDR4_DLY_CA14);
    ddr_phy->REG_414 = val;

    ddr_phy->REG_418 =
        DDR_PHY_DLY_MUX_TX_CA2_IDX(DDR4_DLY_CA4) |
        DDR_PHY_DLY_MUX_TX_CA3_IDX(DDR4_DLY_BG0) |
        DDR_PHY_DLY_MUX_TX_CA4_IDX(DDR4_DLY_BA0) |
        DDR_PHY_DLY_MUX_TX_CA5_IDX(DDR4_DLY_BA1);

    ddr_phy->REG_41C =
        DDR_PHY_DLY_MUX_TX_CA6_IDX(DDR4_DLY_CA12) |
        DDR_PHY_DLY_MUX_TX_CA7_IDX(DDR4_DLY_CA10) |
        DDR_PHY_DLY_MUX_TX_CA8_IDX(DDR4_DLY_CA15) |
        DDR_PHY_DLY_MUX_TX_CA9_IDX(DDR4_DLY_CA16);

    ddr_phy->REG_420 =
        DDR_PHY_DLY_MUX_TX_CKE_IDX(DDR4_DLY_CKE) |
        DDR_PHY_DLY_MUX_TX_CLK_IDX(DDR4_DLY_CLK) |
        DDR_PHY_DLY_MUX_TX_CS_IDX(DDR4_DLY_CS) |
        DDR_PHY_DLY_MUX_TX_ODT_IDX(DDR4_DLY_ODT);

    val = ddr_phy->REG_44C;
    val = SET_BITFIELD(val, DDR_PHY_DLY1_MUX_TX_CA0_IDX, DDR4_DLY_CA6);
    val = SET_BITFIELD(val, DDR_PHY_DLY1_MUX_TX_CA1_IDX, DDR4_DLY_CA0);
    ddr_phy->REG_44C = val;

    ddr_phy->REG_450 =
        DDR_PHY_DLY1_MUX_TX_CA2_IDX(DDR4_DLY_CA13) |
        DDR_PHY_DLY1_MUX_TX_CA3_IDX(DDR4_DLY_CA7) |
        DDR_PHY_DLY1_MUX_TX_CA4_IDX(DDR4_DLY_CA5) |
        DDR_PHY_DLY1_MUX_TX_CA5_IDX(DDR4_DLY_CA3);

    ddr_phy->REG_454 =
        DDR_PHY_DLY1_MUX_TX_CA6_IDX(DDR4_DLY_CA1) |
        DDR_PHY_DLY1_MUX_TX_CA7_IDX(DDR4_DLY_CA9) |
        DDR_PHY_DLY1_MUX_TX_CA8_IDX(DDR4_DLY_CA11) |
        DDR_PHY_DLY1_MUX_TX_CA9_IDX(DDR4_DLY_CA2);

    ddr_phy->REG_458 =
        DDR_PHY_DLY1_MUX_TX_CKE_IDX(DDR4_DLY_CKE1) |
        DDR_PHY_DLY1_MUX_TX_CLK_IDX(DDR4_DLY_CLK1) |
        DDR_PHY_DLY1_MUX_TX_CS_IDX(DDR4_DLY_CA8) |      //act
        DDR_PHY_DLY1_MUX_TX_ODT_IDX(DDR4_DLY_ODT1);
}

void ddr_pin_mux_off_chip(void)
{
    // CTRL pad mux
    ddr_phy->REG_300 =
        DDR_PHY_PIN_MUX_CS_IDX(DDR4_PAD_CS_N) |
        DDR_PHY_PIN_MUX_CKE_IDX(DDR4_PAD_CKE_N) |
        DDR_PHY_PIN_MUX_CLK_IDX(DDR4_PAD_CLK_N) | //clk & clkn
        DDR_PHY_PIN_MUX_ODT_IDX(DDR4_PAD_ODT_N) |
        DDR_PHY_PIN_MUX_CA0_IDX(DDR4_PAD_CA0) |
        DDR_PHY_PIN_MUX_CA1_IDX(DDR4_PAD_CA1);
    ddr_phy->REG_304 =
        DDR_PHY_PIN_MUX_CA2_IDX(DDR4_PAD_CA2) |
        DDR_PHY_PIN_MUX_CA3_IDX(DDR4_PAD_CA3) |
        DDR_PHY_PIN_MUX_CA4_IDX(DDR4_PAD_CA4) |
        DDR_PHY_PIN_MUX_CA5_IDX(DDR4_PAD_CA5) |
        DDR_PHY_PIN_MUX_CA6_IDX(DDR4_PAD_CA6) |
        DDR_PHY_PIN_MUX_CA7_IDX(DDR4_PAD_CA7);
    ddr_phy->REG_308 =
        DDR_PHY_PIN_MUX_CA8_IDX(DDR4_PAD_CA8) |
        DDR_PHY_PIN_MUX_CA9_IDX(DDR4_PAD_CA9) |
        DDR_PHY_PIN1_MUX_CS_IDX(DDR4_PAD_ACT_N) |
        DDR_PHY_PIN1_MUX_CKE_IDX(DDR4_PAD_NC) |
        DDR_PHY_PIN1_MUX_CLK_IDX(DDR4_PAD_NC) |
        DDR_PHY_PIN1_MUX_ODT_IDX(DDR4_PAD_NC);

    ddr_phy->REG_30C =
        DDR_PHY_PIN1_MUX_CA0_IDX(DDR4_PAD_CA10) |
        DDR_PHY_PIN1_MUX_CA1_IDX(DDR4_PAD_CA11) |
        DDR_PHY_PIN1_MUX_CA2_IDX(DDR4_PAD_CA12) |
        DDR_PHY_PIN1_MUX_CA3_IDX(DDR4_PAD_CA13) |
        DDR_PHY_PIN1_MUX_CA4_IDX(DDR4_PAD_CA14) |
        DDR_PHY_PIN1_MUX_CA5_IDX(DDR4_PAD_CA15);

    ddr_phy->REG_310 =
        DDR_PHY_PIN1_MUX_CA6_IDX(DDR4_PAD_CA16) |
        DDR_PHY_PIN1_MUX_CA7_IDX(DDR4_PAD_BG0) |
        DDR_PHY_PIN1_MUX_CA8_IDX(DDR4_PAD_BA0) |
        DDR_PHY_PIN1_MUX_CA9_IDX(DDR4_PAD_BA1);

    /// DQ pad MUX
}

void ddr_delay_mux_off_chip(void)
{
    uint32_t val;

    val = ddr_phy->REG_414;
    val = SET_BITFIELD(val, DDR_PHY_DLY_MUX_TX_CA0_IDX, DDR4_DLY_CA0);
    val = SET_BITFIELD(val, DDR_PHY_DLY_MUX_TX_CA1_IDX, DDR4_DLY_CA1);
    ddr_phy->REG_414 = val;

    ddr_phy->REG_418 =
        DDR_PHY_DLY_MUX_TX_CA2_IDX(DDR4_DLY_CA2) |
        DDR_PHY_DLY_MUX_TX_CA3_IDX(DDR4_DLY_CA3) |
        DDR_PHY_DLY_MUX_TX_CA4_IDX(DDR4_DLY_CA4) |
        DDR_PHY_DLY_MUX_TX_CA5_IDX(DDR4_DLY_CA5);

    ddr_phy->REG_41C =
        DDR_PHY_DLY_MUX_TX_CA6_IDX(DDR4_DLY_CA6) |
        DDR_PHY_DLY_MUX_TX_CA7_IDX(DDR4_DLY_CA7) |
        DDR_PHY_DLY_MUX_TX_CA8_IDX(DDR4_DLY_CA8) |
        DDR_PHY_DLY_MUX_TX_CA9_IDX(DDR4_DLY_CA9);

    ddr_phy->REG_420 =
        DDR_PHY_DLY_MUX_TX_CKE_IDX(DDR4_DLY_CKE) |
        DDR_PHY_DLY_MUX_TX_CLK_IDX(DDR4_DLY_CLK) |
        DDR_PHY_DLY_MUX_TX_CS_IDX(DDR4_DLY_CS) |
        DDR_PHY_DLY_MUX_TX_ODT_IDX(DDR4_DLY_ODT);

    val = ddr_phy->REG_44C;
    val = SET_BITFIELD(val, DDR_PHY_DLY1_MUX_TX_CA0_IDX, DDR4_DLY_CA10);
    val = SET_BITFIELD(val, DDR_PHY_DLY1_MUX_TX_CA1_IDX, DDR4_DLY_CA11);
    ddr_phy->REG_44C = val;

    ddr_phy->REG_450 =
        DDR_PHY_DLY1_MUX_TX_CA2_IDX(DDR4_DLY_CA12) |
        DDR_PHY_DLY1_MUX_TX_CA3_IDX(DDR4_DLY_CA13) |
        DDR_PHY_DLY1_MUX_TX_CA4_IDX(DDR4_DLY_CA14) |
        DDR_PHY_DLY1_MUX_TX_CA5_IDX(DDR4_DLY_CA15);

    ddr_phy->REG_454 =
        DDR_PHY_DLY1_MUX_TX_CA6_IDX(DDR4_DLY_CA16) |
        DDR_PHY_DLY1_MUX_TX_CA7_IDX(DDR4_DLY_BG0) |
        DDR_PHY_DLY1_MUX_TX_CA8_IDX(DDR4_DLY_BA0) |
        DDR_PHY_DLY1_MUX_TX_CA9_IDX(DDR4_DLY_BA1);

    ddr_phy->REG_458 =
        DDR_PHY_DLY1_MUX_TX_CKE_IDX(DDR4_DLY_CKE1) |
        DDR_PHY_DLY1_MUX_TX_CLK_IDX(DDR4_DLY_CLK1) |
        DDR_PHY_DLY1_MUX_TX_CS_IDX(DDR4_DLY_CS1) |      //act
        DDR_PHY_DLY1_MUX_TX_ODT_IDX(DDR4_DLY_ODT1);
}

void ddr_ca_dly_set(int c, uint32_t dly)
{
    if (c & 1) {
        ddr_anaphy->REG_40 = DDR_ANA_REG_DDR_TX_CS_DLY(dly) |
            DDR_ANA_REG_DDR_TX_CKE_DLY(dly) |
            DDR_ANA_REG_DDR_TX_CLK_DLY(dly) |
            DDR_ANA_REG_DDR_TX_ODT_DLY(dly);

        ddr_anaphy->REG_68 = DDR_ANA_REG_DDR_TX_CA_DLY_0(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_1(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_2(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_3(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_4(dly);

        ddr_anaphy->REG_6C = DDR_ANA_REG_DDR_TX_CA_DLY_5(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_6(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_7(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_8(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_9(dly);
    }

    if (c & 2) {
        ddr_anaphy->REG_40 = DDR_ANA_REG_DDR_TX_CS_DLY(dly) |
            DDR_ANA_REG_DDR_TX_CKE_DLY(dly) |
            DDR_ANA_REG_DDR_TX_CLK_DLY(dly) |
            DDR_ANA_REG_DDR_TX_ODT_DLY(dly);

        ddr_anaphy->REG_68 = DDR_ANA_REG_DDR_TX_CA_DLY_0(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_1(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_2(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_3(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_4(dly);

        ddr_anaphy->REG_6C = DDR_ANA_REG_DDR_TX_CA_DLY_5(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_6(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_7(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_8(dly) |
            DDR_ANA_REG_DDR_TX_CA_DLY_9(dly);
    }
}

void ddr_rx_dq_dly_set(uint32_t dly)
{
    uint32_t val;

    ddr_anaphy->REG_48 = DDR_ANA_REG_DDR_RX_DQL_DLY_0(dly) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_1(dly) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_2(dly) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_3(dly) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_4(dly);

    val = ddr_anaphy->REG_4C;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQL_DLY_5, dly);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQL_DLY_6, dly);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQL_DLY_7, dly);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DML_DLY, dly);
    ddr_anaphy->REG_4C = val;

    ddr_anaphy->REG_50 = DDR_ANA_REG_DDR_RX_DQU_DLY_0(dly) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_1(dly) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_2(dly) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_3(dly) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_4(dly);

    val = ddr_anaphy->REG_54;
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQU_DLY_5, dly);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQU_DLY_6, dly);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DQU_DLY_7, dly);
    val = SET_BITFIELD(val, DDR_ANA_REG_DDR_RX_DMU_DLY, dly);
    ddr_anaphy->REG_54 = val;
    __DSB();
}

void ddr4_loopback_test(struct DDR_TIMING_T *ddr4)
{
    uint32_t val;

    ddr_mc_fsm_turu_to_config_state();

    ddr_mc->REG_304 = DDRC_T_PHYWRDATA(ddr4->run_timing->t_phywrdata_nck) |
    DDRC_T_PHYWRLAT(ddr4->run_timing->t_phywrlat_nck);

    val = ddr_phy->REG_008;
    val = SET_BITFIELD(val, DDR_PHY_T_DDR_DQ_LAT, 0);
    ddr_phy->REG_008 = val;

    ddr_anaphy->REG_40 = DDR_ANA_REG_DDR_TX_CS_DLY(0) |
        DDR_ANA_REG_DDR_TX_CKE_DLY(0) |
        DDR_ANA_REG_DDR_TX_CLK_DLY(0) |
        DDR_ANA_REG_DDR_TX_ODT_DLY(0);

    ddr_anaphy->REG_44 = DDR_ANA_REG_DDR_DQL_RDGT_DLY(0) |
        DDR_ANA_REG_DDR_DQU_RDGT_DLY(0);

    ddr_anaphy->REG_48 = DDR_ANA_REG_DDR_RX_DQL_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_4(0);

    ddr_anaphy->REG_4C = DDR_ANA_REG_DDR_RX_DQL_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DML_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSL_DLY(0); // for simu

    ddr_anaphy->REG_50 = DDR_ANA_REG_DDR_RX_DQU_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_4(0);

    ddr_anaphy->REG_54 = DDR_ANA_REG_DDR_RX_DQU_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DMU_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSU_DLY(0);

    ddr_anaphy->REG_58 = DDR_ANA_REG_DDR_TX_DQL_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_4(0);

    ddr_anaphy->REG_5C = DDR_ANA_REG_DDR_TX_DQL_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_DML_DLY(0) |
        DDR_ANA_REG_DDR_TX_DQSL_DLY(0x17);

    ddr_anaphy->REG_60 = DDR_ANA_REG_DDR_TX_DQU_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_4(0);

    ddr_anaphy->REG_64 = DDR_ANA_REG_DDR_TX_DQU_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_DMU_DLY(0) |
        DDR_ANA_REG_DDR_TX_DQSU_DLY(0x17);

    ddr_anaphy->REG_68 = DDR_ANA_REG_DDR_TX_CA_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_4(0);

    ddr_anaphy->REG_6C = DDR_ANA_REG_DDR_TX_CA_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_8(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_9(0);
    // CH1:
   ddr_anaphy_ch1->REG_40 = DDR_ANA_REG_DDR_TX_CS_DLY(0) |
        DDR_ANA_REG_DDR_TX_CKE_DLY(0) |
        DDR_ANA_REG_DDR_TX_CLK_DLY(0) |
        DDR_ANA_REG_DDR_TX_ODT_DLY(0);

   ddr_anaphy_ch1->REG_44 = DDR_ANA_REG_DDR_DQL_RDGT_DLY(0) |
        DDR_ANA_REG_DDR_DQU_RDGT_DLY(0);

   ddr_anaphy_ch1->REG_48 = DDR_ANA_REG_DDR_RX_DQL_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_4(0);

   ddr_anaphy_ch1->REG_4C = DDR_ANA_REG_DDR_RX_DQL_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQL_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DML_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSL_DLY(0); // for simu

   ddr_anaphy_ch1->REG_50 = DDR_ANA_REG_DDR_RX_DQU_DLY_0(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_1(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_2(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_3(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_4(0);

   ddr_anaphy_ch1->REG_54 = DDR_ANA_REG_DDR_RX_DQU_DLY_5(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_6(0) |
        DDR_ANA_REG_DDR_RX_DQU_DLY_7(0) |
        DDR_ANA_REG_DDR_RX_DMU_DLY(0) |
        DDR_ANA_REG_DDR_RX_DQSU_DLY(0); // for simu

   ddr_anaphy_ch1->REG_58 = DDR_ANA_REG_DDR_TX_DQL_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_4(0);

   ddr_anaphy_ch1->REG_5C = DDR_ANA_REG_DDR_TX_DQL_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_DQL_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_DML_DLY(0) |
        DDR_ANA_REG_DDR_TX_DQSL_DLY(0x17);   //  T/4

   ddr_anaphy_ch1->REG_60 = DDR_ANA_REG_DDR_TX_DQU_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_4(0);

   ddr_anaphy_ch1->REG_64 = DDR_ANA_REG_DDR_TX_DQU_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_DQU_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_DMU_DLY(0) |
        DDR_ANA_REG_DDR_TX_DQSU_DLY(0x17);   //  T/4

   ddr_anaphy_ch1->REG_68 = DDR_ANA_REG_DDR_TX_CA_DLY_0(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_1(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_2(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_3(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_4(0);

    ddr_anaphy_ch1->REG_6C = DDR_ANA_REG_DDR_TX_CA_DLY_5(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_6(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_7(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_8(0) |
        DDR_ANA_REG_DDR_TX_CA_DLY_9(0);

    ddr_anaphy->REG_38 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PUEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PUEN, 0);
    ddr_anaphy->REG_A8 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PDEN, 0);

    ddr_anaphy_ch1->REG_38 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CKE_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CS_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_N_PUEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PDEN, 1) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_P_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_RSTN_PUEN, 0);
    ddr_anaphy_ch1->REG_A8 =
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA6_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_CA7_PDEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PUEN, 0) |
        DDR_BIT_CONFIG(DDR_ANA_REG_DDR_WK_ODT_PDEN, 0);

    ddr_phy->REG_000 = DDR_PHY_CTRL_DLY_CH0(0) |
        DDR_BIT_CONFIG(DDR_PHY_WPRE_STATIC_CH0, 1) |  // 0?
        DDR_PHY_T_WPRE_CH0(ddr4->run_timing->t_wpre_nhalfck) |
        DDR_PHY_T_WPST_CH0(ddr4->run_timing->t_wpst_nhalfck) |
        DDR_PHY_T_DQSCK0_CH0(ddr4->run_timing->t_dqsck0_nhalfck) |
        DDR_PHY_T_RDGT_EXT0_CH0(ddr4->run_timing->t_rdgt_ext0_nhalfck) |
        DDR_PHY_T_DQSCK1_CH0(ddr4->run_timing->t_dqsck1_nhalfck) |
        DDR_PHY_T_RDGT_EXT1_CH0(ddr4->run_timing->t_rdgt_ext1_nhalfck) |
        DDR_PHY_T_PSRAM_LZ_CH0(0);
#ifdef PSRAMIP_WITH_ANAPHY
    ddr_phy->REG_020 = DDR_PHY_T_PHY_RXLAT_CH0(5);
#else
    ddr_phy->REG_020 = DDR_PHY_T_PHY_RXLAT_CH0(4);
#endif

    ddr_phy->REG_800 = DDR_PHY_CTRL_DLY_CH0(0) |
        DDR_BIT_CONFIG(DDR_PHY_WPRE_STATIC_CH1, 1) |  // 0?
        DDR_PHY_T_WPRE_CH1(ddr4->run_timing->t_wpre_nhalfck) |
        DDR_PHY_T_WPST_CH1(ddr4->run_timing->t_wpst_nhalfck) |
        DDR_PHY_T_DQSCK0_CH1(ddr4->run_timing->t_dqsck0_nhalfck) |
        DDR_PHY_T_RDGT_EXT0_CH1(ddr4->run_timing->t_rdgt_ext0_nhalfck) |
        DDR_PHY_T_DQSCK1_CH1(ddr4->run_timing->t_dqsck1_nhalfck) |
        DDR_PHY_T_RDGT_EXT1_CH1(ddr4->run_timing->t_rdgt_ext1_nhalfck) |
        DDR_PHY_T_PSRAM_LZ_CH1(0);
#ifdef PSRAMIP_WITH_ANAPHY
    ddr_phy->REG_810 = DDR_PHY_T_PHY_RXLAT_CH1(5);
#else
    ddr_phy->REG_810 = DDR_PHY_T_PHY_RXLAT_CH1(4);
#endif

    ddr_mc->REG_240 = DDRC_WRITE_LATENCY(ddr4->run_timing->t_wl_nck);

    ddr_mc->REG_230 = DDRC_READ_LATENCY(ddr4->run_timing->t_wl_nck);

    ddr_mc->REG_300 = DDRC_T_RDDATA_EN(ddr4->run_timing->t_wl_nck) |
        DDRC_T_RDDATA_EN1(ddr4->run_timing->t_wl_nck); // =RL

    ddr_phy->REG_128 &= ~DDR_PHY_CA_LOOPBACK_TEST;
    // ddr_phy->REG_128 |= DDR_PHY_CA_LOOPBACK_TEST;

    ddr_anaphy->REG_34     |= DDR_ANA_REG_DDR_PAD_LOOPBACK;
    ddr_anaphy_ch1->REG_34 |= DDR_ANA_REG_DDR_PAD_LOOPBACK;

loop:
    ddr_mc_add->REG_40 |= DDRC_ADD_RXFIFO_CLR | DDRC_ADD_TXFIFO_CLR;

    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x0001ffff);
    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x22222222);
    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x33333333);
    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x44444444);
    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x55555555);
    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x12345678);
    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x12345678);
    ddr_mc_add->REG_44 = DDRC_ADD_TXFIFO_DATA(0x12345678);

    ddr_mc->REG_108 = DDRC_DIRECT_ADDR(0) | DDRC_DIRECT_BA(0) |
        DDRC_DIRECT_CMD(DIRECT_CMD_LOOPBACK);

    do {
        val = !!(ddr_mc_add->REG_60 & DDRC_ADD_MGR_RXFIFO_EMPTY);
    } while (val == 1);

    hal_sys_timer_delay_us(1000);

    // DDRC_ADD_RXFIFO_DATA/
    val =  ddr_mc_add->REG_5C;
    DDR_TRACE(0,"1-Read FIFO --- 0x%08x", val);

    val =  ddr_mc_add->REG_5C;
    DDR_TRACE(0,"2-Read FIFO --- 0x%08x", val);

    val =  ddr_mc_add->REG_5C;
    DDR_TRACE(0,"3-Read FIFO --- 0x%08x", val);

    val =  ddr_mc_add->REG_5C;
    DDR_TRACE(0,"4-Read FIFO --- 0x%08x", val);

    // hal_sys_timer_delay_us(10000);
    hal_sys_timer_delay(MS_TO_TICKS(500));
goto loop;

    ddr_mc_fsm_turu_to_ready_state();
}

void ddr4_anaphy_sleep_dr(uint8_t lp_mode)
{
    uint32_t val;

    ddr_anaphy->REG_70 |= DDR_ANA_REG_DDR_COM_PU_CKBUF_MAIN_LP |
        DDR_ANA_REG_DDR_CA_PU_CKBUF_LP |
        DDR_ANA_REG_DDR_DQL_PU_CKBUF_LP |
        DDR_ANA_REG_DDR_DQU_PU_CKBUF_LP;

    ddr_anaphy->REG_70 |= DDR_ANA_REG_DDR_DLL_CK_RDY_LP |
        DDR_ANA_REG_DDR_CH_CK_RDY_LP;

    ddr_anaphy->REG_70 |= (lp_mode == 3 ? DDR_ANA_REG_DDR_RSTN_PAD_EN_LP : 0); // lp_mode =3 must set this bit
    ddr_anaphy_ch1->REG_70 = ddr_anaphy->REG_70;

    val = ddr_anaphy->REG_80;
    val |= (DDR_ANA_LP_MODE_DR | DDR_ANA_LP_REQ_DR);
    val = SET_BITFIELD(val, DDR_ANA_LP_MODE, lp_mode);
    val |= DDR_ANA_LP_REQ_SW;
    ddr_anaphy->REG_80 = val;
    ddr_anaphy_ch1->REG_80 = val;
    __DSB();
}

void ddr4_anaphy_wakeup_dr(uint8_t lp_mode)
{
    uint32_t val;

    val = ddr_anaphy->REG_80;
    val |= (DDR_ANA_LP_MODE_DR | DDR_ANA_LP_REQ_DR);
    val = SET_BITFIELD(val, DDR_ANA_LP_MODE, lp_mode);
    val &= ~DDR_ANA_LP_REQ_SW;
    ddr_anaphy->REG_80 = val;
    ddr_anaphy_ch1->REG_80 = val;
    __DSB();
}

void ddr4_sleep(void)
{
    uint32_t val, mode;

    mode = 3;
    val = ddr_anaphy->REG_80;
    val |= (DDR_ANA_LP_MODE_DR | DDR_ANA_LP_REQ_DR);
    val = SET_BITFIELD(val, DDR_ANA_LP_MODE, mode);
    val &= ~DDR_ANA_LP_REQ_SW;
    ddr_anaphy->REG_80 = ddr_anaphy_ch1->REG_80 = val;
    __DSB();

    // ddr_mc_fsm_turu_to_config_state();
    // ddr_ip_set_cmd(DIRECT_CMD_SELFREFRESH_ENTRY);
    ddr_mc_fsm_turu_to_lp_state();
    ddr4_anaphy_sleep_dr(mode);
}

void ddr4_wakeup(void)
{
    uint32_t mode = 3;

    ddr4_anaphy_wakeup_dr(mode);
    ddr_mc_fsm_turu_to_ready_state();
    // ddr_ip_set_cmd(DIRECT_CMD_NOP);
    // ddr_mc_fsm_turu_to_ready_state();
}

void ddr4_init(void)
{
    POSSIBLY_UNUSED uint32_t val;

    DDR_TRACE(0, "ddr4_init: run freq = %d MHz", DDRPLL_MHZ);
    ddr_clk_turn_hightspeed();

    ddr_config_timing_init(ddr_cfg_clk, &ddr4_config_timing);
    ddr_run_timing_init(ddr_cfg_clk, &ddr_run_timing[0]);
    ddr_register(&ddr4_timing, &ddr_device_w66b, &ddr4_config_timing, &ddr_run_timing[0]);

#ifndef SIMU
#ifdef DDR_OFF_CHIP
    ddr_pin_mux_off_chip();
    // ddr_delay_mux_off_chip();
#else
    ddr_pin_mux_on_chip();
    // ddr_delay_mux_on_chip();
#endif
#else
    ddr_pin_mux_on_chip();
#endif

    ddr_phy->REG_12C = DDR_PHY_AUTO_CLK_GATE_MASK(0xFFFFFFFF);
    ddr_mc_init(&ddr4_timing);
    ddr_phy_init(&ddr4_timing);
    ddr_mc_set_timing(&ddr4_timing);
    ddr_anaphy_ch1->REG_08 =
    ddr_anaphy->REG_08 = SET_BITFIELD(ddr_anaphy->REG_08, DDR_ANA_REG_DDR_DLL_RANGE, g_range);
    ddr_anaphy_ch1->REG_18 =
    ddr_anaphy->REG_18 = SET_BITFIELD(ddr_anaphy->REG_18, DDR_ANA_REG_DDR_RANGE, g_range);

    ddr_anaphy_init(&ddr4_timing);

    ddr_anaphy_dll_wait_lock();

    ddr4_powerup_seq_init(&ddr4_timing);

#ifndef SIMU
    mipi_ddr_dll_set_freq(DDRPLL_MHZ);
    ddr_anaphy_dll_wait_lock();
#endif
    // DDR_TRACE(0, "Loopback test--- [mc:reg_000]= 0x%x", ddr_mc->REG_000);
    // ddr4_loopback_test(&ddr4_timing);

    ddr_refresh_enable();
#if defined(DDR_TRAINING)

    DDR_TRACE(0, "\nWRITE LEVELING");
    ddr_ip_tr_write_leveling(&ddr4_timing);

    DDR_TRACE(0, "\nREAD DATA EYE");
    // ddr_ip_tr_read_data_eye(&ddr4_timing);
    ddr_ip_tr_read_data_eye_vref(&ddr4_timing);

    DDR_TRACE(0, "\nREAD GATE");
    ddr_ip_tr_read_gate(&ddr4_timing);

    DDR_TRACE(0, "\nWRITE DQ");
    ddr_ip_tr_write_dq(&ddr4_timing);
    // ddr_ip_tr_write_dq_vref(&ddr4_timing);

    hal_sys_timer_delay(MS_TO_TICKS(10));

#else
#ifdef SIMU
    ddr_dll_init_config_simu();
#else
    ddr_dll_init_config();
#endif
#endif

    ddr_mc_priority_config();
    // ddr_low_power_config();
    ddr_mc_fsm_turu_to_ready_state();
}

void ddr_drivers_register(void)
{
    ddr.info.manufacturers = "NTC";
    ddr.info.type = "ddr4";
    ddr.info.capacity_mb = 512;
    ddr.init = ddr4_init;
    ddr.sleep = ddr4_sleep;
    ddr.wakeup = ddr4_wakeup;
}

