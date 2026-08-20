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

#ifndef __DDR_TIMING_H
#define __DDR_TIMING_H

#define DDR_CEIL(f)  (((f) - (int)(f)) > 0 ? (int)(f + 1) : (int)(f))
#define DDR_FLOOR(f) ((int)(f))

#define DDR_DIV_CEIL(m, n)  (((m) + (n) - 1 ) / (n))
#define DDR_DIV_FLOOR(m, n)  ((m) / (n))

#define T_NS_TO_CYCLE_NUM(clk, ns) \
            ((uint32_t)(((clk) / 1000000 * (ns) + (1000 - 1)) / 1000))

/// TODO: rename
#define T_NS_TO_CYCLE_NUM_FLOOR(clk, ns) \
            ((uint32_t)(((clk) / 1000000 * (ns)) / 1000))
#define T_NS_TO_CYCLE_NUM_CEIL T_NS_TO_CYCLE_NUM

#define T_US_TO_CYCLE_NUM(clk, us) \
            ((clk) / 1000000 * (us) + 1)
#define T_MS_TO_CYCLE_NUM(clk, ms) \
            ((clk) / 1000 * (ms) + 1)

// #define T_CONFIG_CLK        20  //nanosecond (ns)
// #define T_RUN_CLK           1.250   //ns --800MHz (1000000000/runclk)

/**********************************************************************************
****************************** PHY Timing *****************************************
**********************************************************************************/
// anaphy powerup timing
#define T_LP_PU1        (200)
#define T_LP_PU2        (300)
#define T_LP_PU3        (500)
#define T_LP_PRECHARGE  (5000)
#define T_LP_WAIT       (4)
#define T_LP_PAD        (10)
#define T_DLL_LOCK      (800)
#define T_CALI_LOCK     (1000)
#define T_LP_PU_VDDQ    (20*1000*1000)

/**********************************************************************************
*************************** LPDDR4 Timing *****************************************
**********************************************************************************/
#define T_INIT1         (200*1000)
#define T_INIT2         (10)
#define T_INIT3         (2000*1000)
#define T_INIT4_C       (5)
#define T_INIT5         (2000)
#define T_INIT_MRS_C    (10) /// ? static

// 800Mhz
#define INIT_806MHZ_MR13            (0)  /// ?
#define INIT_806MHZ_MR1             (0x34) /// ?  -- (old: 52) my 36
#define INIT_806MHZ_MR1_ON_THE_FLY  (0x36)
#define INIT_806MHZ_MR2             (0x1B) /// ?  -- (old：27) my 18
#define INIT_806MHZ_MR3             (49) /// ?

// 1066Mhz
#define INIT_1066MHZ_MR13            (0)
#define INIT_1066MHZ_MR1             (0x34)
#define INIT_1066MHZ_MR1_ON_THE_FLY  (0x36)
#define INIT_1066MHZ_MR2             (0x1B)
#define INIT_1066MHZ_MR3             (49)

// 1600Mhz
#define INIT_1600MHZ_MR13            (0)
#define INIT_1600MHZ_MR1             (0x54)
#define INIT_1600MHZ_MR1_ON_THE_FLY  (0x56)
#define INIT_1600MHZ_MR2             (0x2D)
#define INIT_1600MHZ_MR3             (49)
// 2133Mhz
#define INIT_2133MHZ_MR13            (0)
#define INIT_2133MHZ_MR1             (0x74)
#define INIT_2133MHZ_MR1_ON_THE_FLY  (0x76)
#define INIT_2133MHZ_MR2             (0x3f)
#define INIT_2133MHZ_MR3             (49)

// 50Mhz
#define INIT_50MHZ_MR13             (0)
#define INIT_50MHZ_MR1              (4)
#define INIT_50MHZ_MR1_ON_THE_FLY   (6)
#define INIT_50MHZ_MR2              (0)
#define INIT_50MHZ_MR3              (49)

#define _INIT_MR(_mr, _freq)        INIT_##_freq##MHZ_MR##_mr
#define INIT_MR(mr, freq)           _INIT_MR(mr, freq)
#define _INIT_MR_OTF(_mr, _freq)    INIT_##_freq##MHZ_MR##_mr##_ON_THE_FLY
#define INIT_MR_OTF(mr, freq)       _INIT_MR_OTF(mr, freq)

// lpddr4 core timing
// define wl             (8)
#define T_RCD_T         (18)
#define T_RCD_C         (4)
#define T_RRD_T         (10)
#define T_RRD_C         (4)
#define T_RAS_T         (42)
#define T_RAS_C         (3)
#define T_RPPB_T        (18)
#define T_RPPB_C        (4)
#define T_RPAB_T        (21)
#define T_RPAB_C        (4)
#define T_MRD_T         (14)
#define T_MRD_C         (10)
#define T_RTP_T         (7.5)
#define T_RTP_C         (8)
#define T_WR_T          (18)
#define T_WR_C          (6)
#define T_ZQCAL         (1000)
#define T_ZQLAT_T       (30)
#define T_ZQLAT_C       (8)
#define T_ZQCKE_T       (1.75)
#define T_ZQCKE_C       (3)
#define T_CMDCKE_T      (1.75)
#define T_CMDCKE_C      (3)
#define T_MRWCKEL_T     (14)
#define T_MRWCKEL_C     (10)
#define T_CKE_T         (7.5)
#define T_CKE_C         (4)
#define T_XP_T          (7.5)
#define T_XP_C          (5)
#define T_WTR_T         (10)
#define T_WTR_C         (8)
#define T_RFCAB         (130)
#define T_RFCPB         (60)
#define T_SDO_T         (12)
#define T_SDO_C         (20)
#define T_MRW_T         (10)
#define T_MRW_C         (10)
#define T_ADR_MAX       (20)
#define T_CACD          (T_ADR_MAX + 30) /// ?
#define T_ESCKE_T       (1.75)
#define T_ESCKE_C       (3)
#define T_XSR_T         (T_RFCAB + 7.7)
#define T_XSR_C         (2)
#define T_SR_T          (15)
#define T_SR_C          (3)
#define T_CKELCK_T      (5)
#define T_CKELCK_C      (5)
#define T_CKCKEH_T      (1.75)
#define T_CKCKEH_C      (3)
#define T_REFI          (488)
#define T_FAW           (40)
#define T_XCBT_T        (250)
#define T_XCBT_C        (5)
#define T_CAENT         (250)
#define T_VREFCA_LONG   (250)
#define T_WLDQSEN_C     (20)
#define T_WLO           (20)
#define T_WLMRD_C       (40)
#define T_VRCG_DIS      (100)
#define T_VRCG_EN       (200)
#define T_ODTON_MIN     (1.5)
#define T_ODTON_MAX     (3.5)

/**********************************************************************************
***************************** DDR4 Timing *****************************************
**********************************************************************************/
#define DDR4_T_WLMRD_C          (40)
#define DDR4_T_WLDQSEN          (25) //ns
#define DDR4_T_WLO_MAX          (9.5)  // 9.5ns



typedef  unsigned int   uint32_t;
typedef  unsigned short uint16_t;
typedef  unsigned char  uint8_t;

struct LPDDR4_PW_TIMING_T {
    uint16_t t_init1_nck;
    uint16_t t_init2_nck;
    uint32_t t_init3_nck;
    uint8_t  t_init4_nck;
    uint8_t  t_init5_nck;
    uint8_t  t_init_mrs_nck;
    uint8_t  t_zqcal_nck;           //
    uint8_t  t_zqlat_nck;           //
    uint8_t  init_mr13_val;         //
    uint8_t  init_mr1_val;          //
    uint8_t  init_mr2_val;
    uint8_t  init_mr3_val;
};

struct DDR4_PW_TIMING_T {
    uint32_t t_reset_l;
    uint32_t t_reset_h_min;
    uint16_t t_dllk;
    uint8_t  t_mod;
    uint8_t  t_mrd;
    uint8_t  t_xpr;
    uint8_t  t_cksrx;
    uint32_t t_zqinit;
    uint16_t  init_mr0;
    uint16_t  init_mr1;
    uint16_t  init_mr2;
    uint16_t  init_mr3;
    uint16_t  init_mr4;
    uint16_t  init_mr5;
    uint16_t  init_mr6;
};

struct DDR_CONFIG_TIMING_T {
    // ana phy
    uint16_t t_pu1_nck;
    uint16_t t_pu2_nck;
    uint16_t t_pu3_nck;
    uint16_t t_precharge_nck;
    uint8_t  t_wait_nck;
    uint8_t  t_pad_nck;
    uint16_t t_dll_lock_nck;
    uint16_t t_cali_lock_nck;
    uint32_t t_lp_pu_vddq_nck;
    union {
        struct DDR4_PW_TIMING_T ddr4;
        struct LPDDR4_PW_TIMING_T lpddr4;
    } device_pw_timing;
};

#define DDR_PW_TIMING_DDR4(p_config_timing, f)   ((p_config_timing)->device_pw_timing.ddr4.f)
#define DDR_PW_TIMING_LPDDR4(p_config_timing, f) ((p_config_timing)->device_pw_timing.lpddr4.f)

struct DDR_RUN_TIMING_T {
// setting
    uint32_t clk_freq;
    uint8_t  odt_ca_en;  // CK_t, CK_c, CS and CA[5:0] signals
    uint8_t  odt_dq_en;  /// ?
    uint8_t  odt_ca_val;
    uint8_t  odt_dq_val;

// phy side
    uint8_t  t_wturn_nhalfck;
    uint8_t  is_wpre_static;    // according to mr
    uint8_t  t_wpre_nhalfck;    // according to mr
    uint8_t  t_wpst_nhalfck;    // according to mr
    uint8_t  t_rpst_nhalfck;    // according to mr
    uint8_t  t_dqsck0_nhalfck;      // 6
    uint8_t  t_dqsck0_max_nhalfck;
    uint8_t  t_rdgt_ext0_nhalfck;   // 2
    uint8_t  t_dqsck1_nhalfck;      // 6
    uint8_t  t_dqsck1_max_nhalfck;
    uint8_t  t_rdgt_ext1_nhalfck;   // 2

/// mc side
    uint8_t  t_bl_nck;
    uint8_t  t_wl_nck;          // according to mr  -- depend on freq and setA or setB
    uint8_t  t_rl_nck;          // according to mr  -- depend on freq and setA or setB
    uint8_t  t_phywrlat_nck;    // `f_run_wl-`f_run_t_wpre/2+1
    uint8_t  t_phywrdata_nck;   // `f_run_t_wpre/2
    uint8_t  t_wdqs_on_nck;     // ?  according to mr  -- depend on freq and setA or setB
    uint8_t  t_wdqs_off_nck;    /// ?  according to mr   <<Table 26 - WDQS_on / WDQS_off Definition>>
    uint8_t  t_mrw_nck;         /// ? is correct

// ddr device timing
    uint8_t  is_setb_config;    // (default:0-set "A") according to mr
    uint8_t  t_mr_mr1_nwr_nck;  /// ? (f_run_nWR) according to mr1, <<table 25 - Read and Write Latencies>>
    uint8_t  t_mr_mr2_nrtp_nck; /// ? (f_run_nRTP) according to mr2
    /// ?
    uint8_t  t_wr_nck;
    uint8_t  t_run_wr_nck;   /// ? `ddrc_max(`tWR_tck,`f_run_nWR)
    // uint8_t  t_mc_wr_nck;   /// ? `f_run_wl+`bl_tck+`f_run_wr+1
    // uint8_t  t_mc_rtp_nck;  // `ddrc_max(`tRTP_tck,`f_run_nRTP)
    uint8_t  t_rtp_nck;  // `ddrc_max(`tRTP_tck,`f_run_nRTP)
    uint8_t  t_ds_wtr_nck;  /// ? `tWTR_tck
    // uint8_t  t_mc_wtr_nck;  /// ? `f_run_wl+`bl_tck+`f_run_t_WTR+1
    uint8_t  t_wtr_nck;  /// ? `f_run_wl+`bl_tck+`f_run_t_WTR+1
    uint8_t  t_run_wtr_nck;
    uint8_t  t_ccd_l_nck;
    uint8_t  t_ras_nck;     // `tRAS_min_tck
    uint8_t  t_rrd_nck;     //`tRRD_tck
    uint8_t  t_rrd_l_nck;
    uint8_t  t_rcd_nck;     // `tRCD_tck
    uint8_t  t_rppb_nck;    // `tRPpb_tck
    uint8_t  t_rpab_nck;    // `tRPab_tck
    uint8_t  t_mod_nck;
    uint8_t  t_mrd_nck;
    uint16_t t_vrcg_nck;    /// `ddrc_max(`tVRCG_ENABLE_tck,`tVRCG_DISABLE_tck)
    uint8_t  t_mrr_nck;     // 8

    uint8_t  t_rtw_nck; /// ? `f_run_rl+`bl_tck+`f_run_t_wpre/2+1-`f_run_wl
    uint16_t t_rfcab_nck;      // `tRFCpb_tck
    uint16_t t_rfcpb_nck;      // `tRFCab_tck
    uint16_t t_refi_nck;        // `tREFI_tck
    uint8_t  t_faw_nck;         // `tFAW_tck
    uint32_t t_ep_nck;          // `tCKE_tck
    uint16_t t_xp_nck;          // `tXP_tck
    uint16_t t_xpdll_nck;
    uint16_t t_esr_nck;         // `ddrc_max(`tSR_tck,`tCKE_tck)
    uint16_t t_xsr_nck;         // `tXSR_tck
    uint16_t t_xsrdll_nck;
    uint8_t  t_eckd_nck;        // `tCKCKEH_tck
    uint8_t  t_xckd_nck;        // `tCKELCK_tck
    uint8_t  t_ckd_nck;
    uint8_t  t_srckd_nck;       // `tCKELCK_tck
    uint8_t  t_cksrd_nck;       // `tCKCKEH_tck
    uint16_t t_zqc_nck;       // `tZQCAL_tck
    uint16_t t_zqcl_nck;       // `tZQLAT_tck
    uint8_t  t_zqcs_nck;
    uint8_t  t_escke_nck;       // `tESCKE_tck
    uint8_t  t_cmdcke_nck;      // `tCMDCKE_tck

///tr timing
    uint32_t t_tr_fs_dll_ck_rdy;
    uint16_t t_tr_fs_dll_resetb;
    uint8_t  t_vrefca_en_nck;           // `f_run_t_mrd
    uint8_t  t_vrefca_mrd_nck;          // `f_run_t_mrd
    uint8_t  t_vrefca_ckelck_nck;       // `tCKELCK_tck
    uint8_t  t_vrefca_caent_time_nck;   // `tCAENT_tck
    uint8_t  t_vrefca_set_time_nck;     // `tVREFCA_LONG_tck
    uint8_t  t_vrefca_ckckeh_nck;       // `tCKCKEH_tck
    uint8_t  t_vrefca_adr_nck;          // `tADRmax_tck
    uint8_t  t_vrefca_cc_nck;           // `tCACD_tck
    uint16_t t_vrefca_xcbt_nck;         // `tXCBT_tck
    uint8_t  t_odtlon_nck;
    uint8_t  t_odtloff_nck;
    uint8_t  t_tr_wrlvl_wldqsen_nck;    // `tWLDQSEN_tck
    uint8_t  t_tr_wrlvl_wlo_nck;        // `tWLO_tck
    uint8_t  t_wrlvl_en_nck;            // `f_run_t_mrd
    uint8_t  t_wrlvl_ww_nck;            // 4+`tWLO_tck+8
    uint8_t  t_rdlvl_rr_nck;            // 4+`f_run_rl+`bl_tck+8
    uint8_t  t_rdlvl_en_nck;            // `f_run_t_mrd
};

struct DDR_DEVICE_DETAILS_T {

    // uint8_t  is_use_set_b;
    // uint8_t  odt_enable;
    // uint8_t  bdi_enable;
    uint8_t io_width;
    uint8_t column_bits;
    uint8_t row_bits;
    uint8_t bank_num;
    uint8_t channel_num;
    char *manufacturer;
    /// ? the value chuange to eunm or macro
    uint8_t stripe_decode;
    uint8_t address_decode;
    //
    // uint8_t memory_burst_len;
};

struct LPDDR_AC_TIMING_NS_T
{
    uint16_t fre_mhz;  //freq
    uint16_t t_rcd;
    uint16_t t_rrd;
    uint16_t t_ras;
    uint16_t t_rppb; //per bank
    uint16_t t_rpab; //all bank
    uint16_t t_mrd;
    uint16_t t_rtp;
    uint16_t t_wr;
    uint16_t t_zqcal;
    uint16_t t_zqlat;
    uint16_t t_zqcke;
    uint16_t t_cmdcke;
    uint16_t t_mrwckel;
    uint16_t t_cke;
    uint16_t t_xp;
    uint16_t t_wtr;
    uint16_t t_rfcpb;
    uint16_t t_rfcab;
    uint16_t t_sdo;
    uint16_t t_mrw;
    uint16_t t_adr_max;
    //uint16_t t_cacd;     // t_adr_max + 30
    uint16_t t_escke;
    /// uint16_t t_xsr; t_rfcab + 7.7
    uint16_t t_sr;
    uint16_t t_ckelck;
    uint16_t t_ckckeh;
    uint16_t t_refi;
    uint16_t t_faw;
    uint16_t t_xcbt;
    uint16_t t_caent;
    uint16_t t_vrefca_long;
    uint16_t t_wldqsen;
    uint16_t t_wlo;
};



struct DDR_TIMING_T {
    struct DDR_DEVICE_DETAILS_T  *ddr_device_detail;
    struct DDR_CONFIG_TIMING_T *config_timing;
    struct DDR_RUN_TIMING_T    *run_timing;
};

#if 0
    struct DDR_FREQ_PARAM_T{
        struct DDR_SETTING_T {};    // param setting when running (odt_eanble, odt_vale ...)
        struct DDR_AC_TIMING {};   // timing from datasheet
    }
    struct winbon_w66B {
        struct DDR_DEVICE_DETAILS_T device_detail;
        struct DDR_FREQ_PARAM_T freq_setting[];
    }

    //ddr ip timing set,Calculation by ddr_ac_timimg
    struct ddr_ip_timing_nck {};
#endif


void ddr_config_timing_init(uint32_t clk, struct DDR_CONFIG_TIMING_T *c);
void ddr_register(struct DDR_TIMING_T *ddr, struct DDR_DEVICE_DETAILS_T *d, struct DDR_CONFIG_TIMING_T *c, struct DDR_RUN_TIMING_T *r);


#endif /* __DDR_TIMING_H */
