/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __WIFI_HOOK_H__
#define __WIFI_HOOK_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*HOOK_FUNC_T)(void *, void *, void *);

#define HOOK_TABLE_MAGIC                   0xBE578006

#ifndef __WIFI_FW_USE_MAINLINE__

#if (WFROM_VER == 1)

/* hook_cfg.config_flag bitmap (ROM used)
 */
#define  WIFI_CPU_DIV                      (1<<0)
#define  WIFI_CRYSTAL_FREQ                 (1<<1)
#define  WIFI_LOG_MODE                     (1<<2)
#define  WIFI_TX_BUF_SIZE                  (1<<3)
#define  WIFI_RX_BUF_SIZE                  (1<<4)
#define  WIFI_MAC_BYPASS                   (1<<5)
#define  WIFI_TRACE_COMPO                  (1<<6)
#define  WIFI_TSF_SW_UPDATE                (1<<7)
#define  WIFI_SDIO_EN                      (1<<8)
#define  WIFI_DPD_CALIB_DYNAMIC            (1<<9)
#define  WIFI_LOG_IMMEDIATE                (1<<10)
#define  WIFI_RESERVED1                    (1<<11)
#define  WIFI_IPC_RXBUF_CNT                (1<<12)
#define  WIFI_IPC_RXDESC_CNT               (1<<13)
#define  WIFI_AGCRAM_BYPASS                (1<<14)
#define  WIFI_DEBUG_DUMP                   (1<<15)
#define  WIFI_WAKEUP_PRE_OSC_CFG           (1<<16)
#define  WIFI_WAKEUP_OSC_STAY_CFG          (1<<17)
#define  WIFI_WAKEUP_PRE_DPLL_CFG          (1<<18)
#define  WIFI_SLEEP_OSC_STAY_CFG           (1<<19)
#define  WIFI_USE_WAKEUP_COUNT_MODE_CFG    (1<<20)
#define  WIFI_FASTPS_BYPASS                (1<<21)
#define  WIFI_PS_ENHANCE_BYPASS            (1<<22)
#define  WIFI_TD_TIMER                     (1<<23)
#define  WIFI_DYNAMIC_CPU_FREQ             (1<<24)
#define  WIFI_TRACE_LEVEL_OVERRIDE         (1<<25)
#define  WIFI_LOG_BAUD_RATE                (1<<26)
#define  WIFI_AGG_TX_CNT_THRES             (1<<27)
#define  WIFI_BA_TX_PARAM_CFG              (1<<28)
#define  WIFI_BA_RX_PARAM_CFG              (1<<29)
#define  WIFI_AMSDU_DEAGG_EN               (1<<30)
#define  WIFI_IPC_LP_EN                    (1<<31)

/* hook_cfg.config_flag2 bitmap (ROM used)
 */
#define  WIFI_KEEP_ALIVE_PERIOD            (1<<0)
#define  WIFI_SIG_TEST_MODE                (1<<1)
#define  WIFI_NONSIG_TEST_MODE             (1<<2)
// #define  WIFI_USE_AGC                      (1<<3)
// #define  WIFI_USE_160M_ADC                 (1<<4)
#define  WIFI_PRECOMP_EN                   (1<<3) //replace WIFI_USE_AGC in rom since it is deprecated
#define  WIFI_CHAN_CONN_LESS_DELAY_SET     (1<<4) //replace WIFI_USE_160M_ADC in rom since it is deprecated
#define  WIFI_CHAN_NOA_TIMEOUT             (1<<5)
#define  WIFI_AON_SLEEP                    (1<<6)
#define  WIFI_HOST_BTH                     (1<<7)
/* patch add start */
#define  WIFI_ISPI_12MHz                   (1<<8)
#define  WIFI_ISPI_OSCX2                   (1<<9)
#define  WIFI_RC_LIMIT_RATE_EN             (1<<10)
#define  WIFI_BA_SETUP_WITH_DELBA          (1<<11)
#define  WIFI_MSG_IND_DROP                 (1<<12)
#define  WIFI_COEX_PROTECT_EAP             (1<<13)
#define  WIFI_COEX_PROTECT_CONNECT         (1<<14)
#define  WIFI_FILTER_IND_ON_HOST_SLEEP     (1<<15)
#define  WIFI_CONN_FAIL_DBG_EN             (1<<16)
#define  WIFI_BEACON_LOST_DBG_EN           (1<<17)
#define  WIFI_BCN_LOST_DISC_DBG_EN         (1<<18)
#define  WIFI_BCN_ANORMALY_DETECT_EN       (1<<19)
#define  WIFI_FW_MEM_DUMP_EN               (1<<20)
/* Coex wifi&bt only one rf, only for chip1700 */
#define  WIFI_BT_SHARE_RF                  (1<<21)
#define  WIFI_COEX_PRIORITY_SET            (1<<22)
#define  WIFI_TX_DELAY_STATS_EN            (1<<23)
#define  WIFI_ADAPTIVE_CCA_EN              (1<<24)
#define  WIFI_RADAR_CHAN_ACTIVE_SCAN_EN    (1<<25)
#define  WIFI_COEX_MC_RECV_ALL_BCN_EN      (1<<26)
#define  WIFI_USE_UART_COEX                (1<<27)
#define  WIFI_COEX_GC_NOA_SCHEDULE_EN      (1<<28)
#define  WIFI_OVERRIDE_MAC_ADDR_HI_MASK    (1<<29)
/* patch add end */

/* hook_cfg.run_config_flag bitmap (ROM used, change in runtime)
 */
#define  WIFI_TB_PPDU_DISABLE              (1<<15)
#define  WIFI_DBG_GPIO_EN                  (1<<21)
#define  WIFI_DIAG_ENABLE                  (1<<22)
#define  WIFI_DISCONN_FORCE_FLUSH_TX       (1<<23)
#define  WIFI_DISCONN_NO_DEAUTH            (1<<24)
#define  WIFI_TBTT_SKIP_BEACON_DISALLOW    (1<<25)

/* hook_cfg.patch_flag bitmap (patch used)
 */
#define  WIFI_PATCH_LOG_EN                 (1<<0)
#define  WIFI_CALI_RC_DONE                 (1<<1)
#define  WIFI_CALI_RXDC_DONE               (1<<2)
#define  WIFI_FREQ_OFFSET_CALIB            (1<<3)
#define  WIFI_FREQ_OFFSET_CALIB_BCN        (1<<4)
#define  WIFI_CALI_PA_I_2G_DONE            (1<<5)
#define  WIFI_CALI_PA_I_5G_DONE            (1<<6)
#define  WIFI_TB_TPC_ENABLE                (1<<7)
#define  WIFI_CALI_RXDC_SOFTWARE_2G_EN     (1<<8)
#define  WIFI_CALI_RXDC_SOFTWARE_5G_EN     (1<<9)
#define  WIFI_CALI_DPD_DC_IQ_2G_DONE       (1<<10)
#define  WIFI_CALI_DPD_DC_IQ_5G_DONE       (1<<11)
/* Only recover 2g tx dpd_compresion cali result */
#define  WIFI_CALI_COMPRESION_DONE         (1<<12)
/* Data tx in Beacon queue, only for 1700 dj */
#define  WIFI_TX_IN_BCN_Q                  (1<<13)
/* SW update srrc, snr, evm... in rxv2, only for 1700 dj */
#define  WIFI_RXV_SW_UPDATE                (1<<14)
/* Switch wifi rf reg write by apb or spi, if use apb, need btc is not sleep */
#define  WIFI_RF_USE_BTC_APB               (1<<15)
/* wifi use external fem */
#define  WIFI_EXT_FEM_AVAILABLE            (1<<16)
/* wifi 5g tx cfg need to distinguish ull/no ull chip, only for chip1700 */
#define  WIFI_ULL_WAFER_FLAG               (1<<17)
/* Fix 1700 txon PA issue */
#define  WIFI_COEX_AVOID_TXON_SHORT_PULSE  (1<<18)
/* PATCH_EN starts from bit32 */
#define  WIFI_BT_COEX_PATCH_EN             (1ULL<<32)
#define  WIFI_PS_TWT_PATCH_EN              (1ULL<<33)
#define  WIFI_AP_MODE_PATCH_EN             (1ULL<<34)
#define  WIFI_LOG_IPC_V2_PATCH_EN          (1ULL<<35)
#define  WIFI_SYS_STATE_PATCH_EN           (1ULL<<36)
#define  WIFI_SCHED_SCAN_PATCH_EN          (1ULL<<37)
#define  WIFI_USER_DATA_FLUSH_PATCH_EN     (1ULL<<38)
#define  WIFI_LOGIC_DBG_PATCH_EN           (1ULL<<39)
#define  WIFI_UART_RX_PATCH_EN             (1ULL<<40)

/* Hook config structure
 */
typedef struct HOOK_CFG_S {
    uint32_t magic;
    uint32_t config_flag;
    uint32_t txbuf_size;
    uint32_t rxbuf_size;
    uint32_t cpu_freq_div;
    uint32_t crystal_freq;
    uint32_t log_mode;
    uint32_t trace_compo;                     //used 8
    uint16_t wakeup_pre_osc;
    uint16_t wakeup_osc_stay;
    uint16_t wakeup_pre_dpll;
    uint16_t sleep_osc_stay;                  //used 10
    uint8_t  wf_sdio_en;
    uint8_t  mac_bypass;
    uint8_t  tsf_sw_update;
    uint8_t  use_dynamic_dpd;                 //used 11
    uint8_t  log_immediate;
    uint8_t  reserved1;
    uint8_t  ipc_rxbuf_cnt;
    uint8_t  ipc_rxdesc_cnt;                  //used 12
    uint8_t  agcram_bypass;
    uint8_t  debug_dump;
    uint8_t  use_wakeup_count_mode;
    uint8_t  EptaTransq_en;                   //used 13
    uint32_t td_timeout;                      //used 14
    uint32_t trace_compo_level_ptr;           //used 15
    uint8_t  log_baud_rate_level;             //0:921600; 1:1.5M; 2:2M; 3:3M
    uint8_t  agg_tx_cnt_thres;                //TX packet count for a STA/TID above which we establish a BlockAck agreement
    uint8_t  ba_tx_bufsize_limit;             //Maximum number of buffers for a BlockAck aggrement in ADDBA REQ (must be a power of 2, min 4, max 64)
    uint8_t  ba_tx_amsdu_in_ampdu;            //A-MSDU supported in ADDBA REQ
    uint8_t  ba_rx_bufsize_limit;             //Maximum number of buffers for a BlockAck aggrement in ADDBA RSP (must be a power of 2, min 4, max 64)
    uint8_t  ba_rx_amsdu_in_ampdu;            //A-MSDU supported in ADDBA RSP
    uint16_t keep_alive_period;               //Time period to send a keep-alive frame, in sec

    uint32_t config_flag2;                    //used 18
    uint32_t chan_noa_timeout;                //used 19
    uint32_t run_config_flag;                 //used 20

    /****************** patch used ********************/
    uint64_t patch_flag;                      //used 21-22
    uint32_t macbypass_rx_sta_interval;       //used 23

    uint16_t metal_id;
    uint16_t switch_control_io;               //used 24

    //rx rc
    uint32_t wifi_cali_rst_rc_addr;           //used 25
    //rx dc 2g
    uint32_t wifi_cali_rst_rxdc_ana_2g_addr;  //2(0:20m; 1:40m); 16(0x280~0x28f);
    uint32_t wifi_cali_rst_rxdc_dig_2g_addr;  //2(0:20m; 1:40m); 0x72c0313c;
    //rx dc 5g
    uint32_t wifi_cali_rst_rxdc_ana_5g_addr;  //3(0:20m; 1:40m; 2:80m); 16(0x2c0~0x2cf);
    uint32_t wifi_cali_rst_rxdc_dig_5g_addr;  //3(0:20m; 1:40m; 2:80m); 0x72c0313c;
    //pa i
    uint32_t wifi_cali_rst_pa_i_2g_addr;      //0x1025
    //add for tx_power calib
    //for non-HT: 1M,2M,5.5M,11M,6M,9M,12M,18M,24M,36M,48M,54M
    int8_t   NonHt_txp_off_2g[12];
    int8_t   NonHt_txp_off_5g[12];
    //for HT,VHT, HT: mcs0...mcs11
    int8_t   Ht_txp_off_2g[12];
    int8_t   Ht_txp_off_5g[12];               //used 42
    //add end

    uint32_t wifi_agc_addr[6];                //0:lna; 1:lna_5g; 2:misc_gin; 3:i2v_gain; 4:i2v_inres; 5:remapper_thr; 6:dig_cfg;  used 50

    //dpd,dc,iq
    uint32_t wifi_cali_dpd_ch_2g_addr;        //used 49
    uint32_t wifi_cali_rst_dpd_compresion_2g_addr;
    uint32_t wifi_cali_rst_dpd_tbl_2g_addr;
    uint32_t wifi_cali_rst_tx_dc_2g_addr;
    uint32_t wifi_cali_rst_tx_iq_2g_addr;

    uint32_t wifi_cali_dpd_ch_5g_addr;
    uint32_t wifi_cali_rst_dpd_compresion_5g_addr;
    uint32_t wifi_cali_rst_tx_dc_5g_addr;
    uint32_t wifi_cali_rst_tx_iq_5g_addr;     //used 57

    uint16_t lp_mode_index;
    uint8_t  wifi_ana_yp_cfg;
    uint8_t  wifi_ana_bp_cfg;                 //used 58
    uint32_t chan_conn_less_delay;            //used 59
    uint32_t pwr_calib_addr;                  //used 60
    uint32_t wifi_aon_ram_base;               //used 61

    uint32_t wifi_cali_ch_compresion_addr;      //used 62
    uint32_t wifi_cali_rst_data_compresion_addr; //used 63
    int8_t   tx_max_pwr;
    int8_t   tx_min_pwr;
    uint16_t loadsw_latency;                  //used 64, unit is us. MAX is COEX_PTA_LOAD_SWITCH_MAX_LATENCY (default 2000us)
    uint32_t reserved2;                       //used 65
    uint32_t mac_rx_cnt;                      //used 66
    uint8_t  dbg_gpio[32];                    //used 67-74, 1 byte reprensents 1 GPIO (bit0~6 for pin num and bit7 for validity), in the order of profiling event.

    /* Coex hook config start */
    uint16_t prot_cts_timeout;                //used 75:0-1, Timeout for sending absence protection frame (CTS)
    uint16_t prot_null_timeout;               //used 75:2-3, Timeout for sending absence protection frame (NULL data)
    uint32_t coex_aon_ram_base;               //used 76
    uint8_t  coex_version;                    //used 77:0, Coex version to decide different process
    uint8_t  coex_wifi_pri_map[15];           //used 77-80, Coex WiFi priority map. bit|7-4|3-0| --> |bt_duration >0|=0|
    uint8_t  coex_bt_pri_map[4];              //used 81:0-3, Coex BT priority map, every byte stands for a BT type
    uint8_t  bcn_tx_reserved_thrd;            //used 82:0  unit is ms
    uint8_t  ap_mode_cons_cts_cnt;            //used 82:1, In SoftAP mode, the count of consecutive CTS transmissions in a BT slot
    uint16_t ap_mode_cts_dur;                 //used 82:2-3, In SoftAP mode, the duration value of each CTS protection frame, unit is us
    uint16_t unblkbt_min_margin;              //used 83:0-1, Min time margin to switch antenna to BT, in us
    uint16_t unblkbt_margin;                  //used 83:2-3, Time margin to switch antenna to BT, in us
    uint16_t wifi_conn_prot_thres;            //used 84:0-1, The remain time threshold to allow Wi-Fi connect, in ms
    uint16_t min_wifi_conn_dur;               //used 84:2-3, Min continuous time allocated for Wi-Fi connect, in ms
    uint32_t coex_reserved32[24];             //reserved for coex config, 85-108
    /* Coex hook config end */

    uint32_t ext_lna_gain_range_table_addr;   //used 109, address to save extlna open range table
    uint16_t external_auth_timeout;           //used 110:0-1, WPA external authentication timeout, in ms.
    uint16_t mac_addr_hi_mask;                //used 110:2-3, mask on high bytes of mac_addr (4 and 5) in LSB.
    uint32_t reserved32[146];
} HOOK_CFG_T;


/* Hook function table
 */
typedef struct {
    uint32_t    magic;
    HOOK_FUNC_T system_init;
    HOOK_FUNC_T custom_set_doze;
    HOOK_FUNC_T pre_sleep;
    HOOK_FUNC_T post_wakeup;
    HOOK_FUNC_T pre_ke_evt_schedule;
    HOOK_FUNC_T packet_filter;
    HOOK_FUNC_T hal_sdio_IrqHandler;
    HOOK_FUNC_T test_mode_req_handler;
    HOOK_FUNC_T test_mode_req_post_handler;
    HOOK_FUNC_T pta_cfg_req_handler;
    HOOK_FUNC_T custom_req_handler;
    HOOK_FUNC_T phy_hw_init;
    HOOK_FUNC_T phy_hw_set_channel;
    HOOK_FUNC_T txl_frame_debug;
    HOOK_FUNC_T rxl_frame_debug;
    HOOK_FUNC_T txl_he_tb_prot_trigger_pre_send;
    HOOK_FUNC_T txl_he_tb_prot_trigger_post_send;
    HOOK_FUNC_T dynamic_dpd_handler;
    HOOK_FUNC_T hal_trace_output;
    HOOK_FUNC_T hal_machw_init;
    HOOK_FUNC_T txl_frame_exchange_chain;
    HOOK_FUNC_T rxl_cntrl_evt;
} HOOK_TABLE_T;

#else

#define  WIFI_CRYSTAL_FREQ                 (0)

#define  WIFI_LOG_MODE                     (2)
#define  WIFI_LOG_PRINT_METHOD             (3)
#define  WIFI_LOG_BAUD_RATE                (4)
#define  WIFI_TRACE_COMPO                  (5)
#define  WIFI_TRACE_LEVEL_OVERRIDE         (6)
#define  WIFI_WAKEUP_PRE_OSC_CFG           (7)
#define  WIFI_WAKEUP_OSC_STAY_CFG          (8)
#define  WIFI_WAKEUP_PRE_DPLL_CFG          (9)
#define  WIFI_SLEEP_OSC_STAY_CFG           (10)
#define  WIFI_WAKEUP_WAIT_SWITCH_OSC       (11)
#define  WIFI_USE_WAKEUP_COUNT_MODE_CFG    (12)
#define  WIFI_SIG_TEST_MODE                (13)
#define  WIFI_NONSIG_TEST_MODE             (14)
#define  WIFI_MAC_BYPASS                   (15)
#define  WIFI_TSF_SW_UPDATE                (16)
#define  WIFI_SDIO_EN                      (17)
#define  WIFI_DYNAMIC_CPU_FREQ             (18)
#define  WIFI_IPC_RXBUF_CNT                (19)
#define  WIFI_IPC_RXDESC_CNT               (20)
#define  WIFI_AGCRAM_BYPASS                (21)
#define  WIFI_DEBUG_DUMP                   (22)
#define  WIFI_FASTPS_BYPASS                (23)
#define  WIFI_PS_ENHANCE_BYPASS            (24)
#define  WIFI_TD_TIMER                     (25)
#define  WIFI_AGG_TX_CNT_THRES             (26)
#define  WIFI_BA_SETUP_WITH_DELBA          (27)
#define  WIFI_BA_TX_PARAM_CFG              (28)
#define  WIFI_BA_RX_PARAM_CFG              (29)
#define  WIFI_AMSDU_DEAGG_EN               (30)
#define  WIFI_IPC_LP_EN                    (31)

#define  WIFI_KEEP_ALIVE_PERIOD            (32)
#define  WIFI_ISPI_FREQ                    (33)
#define  WIFI_ISPI_PADDING                 (34)
#define  WIFI_MACBYPASS_RX_STATISTIC       (35)
#define  WIFI_AON_SLEEP                    (36)
#define  WIFI_FTM_ENHANCE_EN               (37)
#define  WIFI_GENERAL_RX_FILTER            (38)
#define  WIFI_WAKEUP_RC_CLK                (39)
#define  WIFI_RC_LIMIT_RATE_EN             (40)
#define  WIFI_CAPA_RM_DISABLE              (41)
#define  WIFI_TRACE_TO_DBG_EN              (42)
#define  WIFI_TRACE_PP_IND_EN              (43)
#define  WIFI_TRACE_USE_CUSTOM_ADDR        (44)
#define  WIFI_PRECOMP_EN                   (45)
#define  WIFI_11B_LONG_PREAMBLE_EN         (46)
//#define  WIFI_TX_USE_MAIN_BUF              (47)  // Obsolete
//#define  WIFI_TX_BCN_BUF_SIZE              (48)  // Obsolete
//#define  WIFI_TX_FULL_THRES                (49)  // Obsolete
//#define  WIFI_TX_MIN_AMPDU_DWNLD           (50)  // Obsolete
#define  WIFI_TB_TX_CHAIN_DELAY            (51)
#define  WIFI_REFCLK_SEL                   (52)
#define  WIFI_DYNAMIC_REFCLK_SEL           (53)
#define  WIFI_MACCORE_CLK_CFG              (54)
#define  WIFI_DYNAMIC_MACCORE_CLK_SEL      (55)
#define  WIFI_SCAN_RSSI_WAY                (56)
#define  WIFI_TX_POWER_LIMIT_OVERRIDE      (57)
#define  WIFI_CONC_CURRENT                 (58)
#define  WIFI_CSI_SNIFF_EN                 (59)
#define  WIFI_ACK_RSSI_EN                  (60)
#define  WIFI_IPC_MSG_IND_DROP             (61)
#define  WIFI_BCN_ANORMALY_DETECT_EN       (62)
#define  WIFI_FW_MEM_DUMP_EN               (63)

#define  WIFI_WAKEUP_INFO_PRINT            (64)
#define  WIFI_TX_DELAY_STATS_EN            (65)
#define  WIFI_ADAPTIVE_CCA_EN              (66)
#define  WIFI_HW_ADAPTIVE_CCA_EN           (67)
#define  WIFI_FAST_JOIN_EN                 (68)
#define  WIFI_LMAC_EXCEPTION_IND           (70)
#define  WIFI_CPU_EXTRA_CFG                (71)
#define  WIFI_RMT_IPC_CFG                  (72)
#define  WIFI_TX_BUFFER_OPT                (73)
#define  WIFI_RADAR_CHAN_ACTIVE_SCAN_EN    (74)
#define  WIFI_SKIP_BAR_EN                  (75)
#define  WIFI_AP_WAKEUP_EN                 (76)
#define  WIFI_FILTER_IND_ON_HOST_SLEEP_EN  (77)
#define  WIFI_UPLOAD_MSDU_WITHOUT_LLC_SNAP (78)
#define  WIFI_AGG_SW_RETRY_ENHANCE         (79)
#define  WIFI_EXPAND_CREDITS_EN            (80)
#define  HARQ_RX_BUF_CFG                   (81)
#define  WIFI_TX_DATA_FRAME_RATE_CONTROL   (82)
#define  WIFI_HW_AGG_EN                    (83)
#define  WIFI_AMPDU_RX_BA_SIZE_VARY        (84)
#define  WIFI_LEGACY_OFDM_TX_MAX_IDX       (85)
#define  WIFI_LEGACY_OFDM_RX_MAX_IDX       (86)
#define  WIFI_HT_TX_MAX_MCS                (87)
#define  WIFI_TX_BREAK_CCA_DETECT_EN       (88)

/* Coex use hook_cfg.config_flags[4]: 128~159 */
#define  WIFI_EPTA_TRANSQ_EN               (128)
#define  WIFI_USE_HW_BCN_PROT              (129)
#define  WIFI_USE_WCI_COEX                 (130)
#define  WIFI_BT_SHARE_RF                  (131)
#define  WIFI_COEX_PRIORITY_SET            (132)
#define  WIFI_COEX_PROTECT_EAP             (133)
#define  WIFI_DUAL_CHIP_COEX_ENABLE        (134)
#define  WIFI_COEX_PTA_GRANT_EXCLUSIVE     (135)
#define  WIFI_COEX_PROTECT_CONNECT         (136)
#define  WIFI_COEX_MC_RECV_ALL_BCN_EN      (137)
#define  WIFI_USE_3WIRE_COEX               (138)
#define  WIFI_COEX_GC_NOA_SCHEDULE_EN      (139)

/* RF use hook_cfg.config_flags[5]: 160~191 */
#define  WIFI_FREQ_OFFSET_CALIB            (160)
#define  WIFI_FREQ_OFFSET_CALIB_BCN        (161)
#define  WIFI_FREQ_OFFSET_CALIB_11B        (162)

/* hook_cfg.run_config_flags[] bit definition (ROM used, change in runtime)
 */
#define  WIFI_TB_PPDU_DISABLE              (0)
#define  WIFI_IGNORE_BCN_EDCA              (1)
#define  WIFI_TX_POLAR_MODE                (2)
#define  WIFI_DBG_GPIO_EN                  (3)
#define  WIFI_DRV_RF_MC_SCAN               (4)
#define  WIFI_TX_IN_BCN_Q                  (5)
#define  WIFI_FREQ_SHIFT_1M                (6)
#define  WIFI_CFG_CLEAR_RESP_TO            (7)
#define  WIFI_DIAG_ENABLE                  (8)
#define  WIFI_DISCONN_FORCE_FLUSH_TX       (9)
#define  WIFI_DISCONN_NO_DEAUTH            (10)
#define  WIFI_TBTT_SKIP_BEACON_DISALLOW    (11)

/* hook_cfg.patch_flags[] bit definition (patch and hook used)
 */

#define  WIFI_CALI_RC_DONE                 (1)
#define  WIFI_CALI_RXDC_DONE               (2)



#define  WIFI_CALI_PA_I_2G_DONE            (6)
#define  WIFI_CALI_PA_I_5G_DONE            (7)
#define  WIFI_CALI_TX_FDIQ_5G_DONE         (8)
#define  WIFI_11B_SHAPE_EN                 (9)
#define  WIFI_TB_TPC_ENABLE                (10)
#define  WIFI_CALI_RXDC_SOFTWARE_2G_EN     (11)
#define  WIFI_CALI_RXDC_SOFTWARE_5G_EN     (12)
#define  WIFI_CALI_DPD_DC_IQ_2G_DONE       (13)
#define  WIFI_CALI_DPD_DC_IQ_5G_DONE       (14)
#define  WIFI_REDUCE_SWITCH_CH_TIME        (15)
#define  WIFI_RF_CUSTOM_RSSI_COMP          (16) //to be deprecated
#define  WIFI_ANA_YP                       (16) //1700 only: YP chip, reuse bit16
#define  WIFI_EXT_FEM_AVAILABLE            (17)
#define  WIFI_CALI_COMPRESION_DONE         (18) //1700 only: only recover 2g tx dpd_compresion cali result
#define  WIFI_ULL_WAFER_FLAG               (19) //1700 only: wifi 5g tx cfg need to distinguish ull/no ull chip
#define  WIFI_RF_6G                        (25)

/* sys_hook.sw_encrypt type
 */
#define SW_ENCRYPT_MACHWKEY_WR              1
#define SW_ENCRYPT_MACHWKEY_DEL             2
#define SW_ENCRYPT_MACHWADDR_DEL            3
#define SW_ENCRYPT_TKIP_WEP_ENCRYPT         4
#define SW_ENCRYPT_TKIP_WEP_DECRYPT         5

/* Hook config structure
 */
#define COEX_PRI_TBL_SIZE                   (15 + 4)

typedef struct HOOK_CFG_S
{
    uint32_t magic;                           //from 1
    uint32_t config_flags[6];
    uint32_t run_config_flags[2];
    uint32_t patch_flags[2];                  //used 11
    uint32_t reserved32_1;
    uint32_t rxbuf_size;
    uint32_t crystal_freq;
    uint8_t  refclk_sel;
    uint8_t  log_mode;
    uint8_t  log_print_method;
    uint8_t  log_baud_rate_level;             //used 15, 0:921600; 1:1.5M; 2:2M; 3:3M
    uint32_t trace_compo;
    uint32_t trace_compo_level_ptr;
    uint16_t wakeup_pre_osc;
    uint16_t wakeup_osc_stay;                 //used 18
    uint16_t wakeup_pre_dpll;
    uint16_t sleep_osc_stay;                  //used 19
    uint16_t wakeup_wait_switch_osc;
    uint16_t int_doze_switchtofastclk_cnt_val;//used 20
    uint8_t  ipc_rxbuf_cnt;
    uint8_t  ipc_rxdesc_cnt;
    uint16_t rxbuf2_size;                     //used 21, in words.
    uint32_t td_timeout;                      //used 22
    uint8_t  use_wakeup_count_mode;
    uint8_t  agg_tx_cnt_thres;                //         TX packet count for a STA/TID above which we establish a BlockAck agreement
    uint8_t  ba_tx_bufsize_limit;             //         Maximum number of buffers for a BlockAck aggrement in ADDBA REQ (must be a power of 2, min 4, max 64)
    uint8_t  ba_tx_amsdu_in_ampdu;            //used 23, A-MSDU supported in ADDBA REQ.
    uint8_t  ba_rx_bufsize_limit;             //         Maximum number of buffers for a BlockAck aggrement in ADDBA RSP (must be a power of 2, min 4, max 64)
    uint8_t  ba_rx_amsdu_in_ampdu;            //         A-MSDU supported in ADDBA RSP
    uint16_t keep_alive_period;               //used 24, Time period to send a keep-alive frame, in sec.
    uint8_t  ispi_freq;                       //         ISPI clock rate, in MHz.
    uint8_t  ispi_padding_cycles;             //         ISPI padding cycles.
    uint16_t macbypass_rx_stat_interval;      //used 25, Time interval to print macbypass RX statistics, in ms.
    uint32_t chan_noa_timeout;                //used 26, Timeout for NoA notify, in us.
    uint32_t chan_conn_less_delay;            //used 27, Delay before switching on a Scan or a ROC channel, in us.
    uint32_t trace_start_addr;                //used 28
    uint32_t trace_end_addr;                  //used 29

    uint32_t txl_bcn_buf_size;                //used 30
    uint32_t txl_full_thres;                  //used 31
    uint32_t txl_min_ampdu_dwnld;             //used 32
    uint16_t txchaindelayinmacclk[3];
    uint16_t maccore_clk_freq;                //used 34
    uint32_t pd_sleep_target_idle;            //used 35
    uint32_t pd_sleep_prewakeup;              //used 36
    uint8_t  dbg_gpio[32];                    //used 37-43, 1 byte represents 1 gpio (bit0~6 for pin num and bit7 for validity), in the order of profiling event.
    uint8_t  scan_rssi_way;
    int8_t   tx_max_pwr;
    int8_t   tx_min_pwr;
    uint8_t  cpu_extra_cfg;                   //used 45
    uint32_t wifi_aon_ram_base;               //used 46
    uint8_t  rmt_ipc_core;
    uint8_t  rmt_ipc_chan;
    uint8_t  rmt_ipc_rx_irq_id_bit;           //         rmt ipc rx irq id or bit
    uint8_t  rmt_ipc_tx_irq_id_bit;           //used 47, rmt ipc tx irq id or bit

    uint8_t  dbg_assert_control;
    uint8_t  rwnx_host_core;
    uint8_t  ap_mailbox_rx_irq_id_bit;
    uint8_t  ap_mailbox_tx_irq_id_bit;        //used 48
    uint16_t cpu_freq;
    uint16_t h_freq;                          //used 49
    int16_t  expand_credits[4];               //used 51
    uint32_t softbit_buf_addr_offset;         //used 52, harq rx mem buf offset addr
    uint32_t softbit_buf_size;                //used 53, harq rx mem buf size
    uint16_t tx_data_frame_rc_magic;          //         magic number for filtering data frames of rate control
    uint8_t  nss_sel;
    uint8_t  ht_tx_max_mcs;                   //used 54
    uint8_t  legacy_ofdm_tx_max_idx;
    uint8_t  legacy_ofdm_rx_max_idx;
    uint16_t hw_agg_flag;                     //used 55
    uint32_t hw_agg_host_mem_addr_start;      //used 56
    uint32_t hw_agg_host_mem_addr_end;        //used 57
    uint16_t hw_agg_mpdu_cnt;
    uint16_t hw_agg_msdu_cnt;                 //used 58
    uint8_t  tx_min_download_cnt[4];          //used 59
    uint16_t mac_addr_hi_mask;                //used 60:0-1, mask on high bytes of mac_addr (4 and 5) in LSB.
    uint16_t external_auth_timeout;           //used 60:2-3
    uint32_t reserved32[94];                  //used 154

    /* Coex hook config start */
    uint16_t reserved16_coex_1;               //used 155:0-1, keep position align with rom
#ifdef WIFI_BT_COEX_USE_LOADSW
    uint16_t loadsw_latency;                  //used 155:2-3, RF switch stabilization latency when PTA switches to block BT, in us, no more than 2000us
#else
    uint16_t reserved16_coex;
#endif
    uint32_t coex_aon_ram_base;               //used 156, keep position align with rom
    uint32_t bt_freerun_addr;                 //used 157, BT iso cnt freerun addr, keep position align with rom
    uint32_t reserved32_coex[34];             //used 191
    uint32_t coex_baudrate;                   //used 192 baudrate for coex WCI/UART, keep position align with rom
    /* Coex hook config end */

    /* RF hook config start */
    uint16_t metal_id;
    uint16_t switch_control_io;               //used 193
    //rx rc
    uint32_t wifi_cali_rst_rc_addr;           //used 194
    //rx dc 2g
    uint32_t wifi_cali_rst_rxdc_ana_2g_addr;  //2(0:20m; 1:40m); 16(0x280~0x28f); used 195
    uint32_t wifi_cali_rst_rxdc_dig_2g_addr;  //2(0:20m; 1:40m); 0x72c0313c; used 196
    //rx dc 5g
    uint32_t wifi_cali_rst_rxdc_ana_5g_addr;  //3(0:20m; 1:40m; 2:80m); 16(0x2c0~0x2cf); used 197
    uint32_t wifi_cali_rst_rxdc_dig_5g_addr;  //3(0:20m; 1:40m; 2:80m); 0x72c0313c; used 198
    //pa i
    uint32_t wifi_cali_rst_pa_i_2g_addr;      //0x18[9:0]                       used 199
    uint32_t wifi_cali_rst_pa_i_5g_addr;      //0x56[9:0]                       used 200
    //logen cap
    uint32_t wifi_cali_rst_logen_cap_2g_addr; //0x20[12:8]; 0x21[14:10];        used 201
    uint32_t wifi_cali_rst_logen_cap_5g_addr; //0x20[12:8]; 0x21[14:10];        used 202
    //tx fdiq
    uint32_t wifi_cali_rst_tx_fdiq_5g_addr;   //0x72c03160 ~ 0x72c03218         used 203

    //add for tx_power calib
    //for non-HT: 1M,2M,5.5M,11M,6M,9M,12M,18M,24M,36M,48M,54M
    int8_t   NonHt_txp_off_2g[12];            //used 206
    int8_t   NonHt_txp_off_5g[12];            //used 209
    //for HT,VHT, HT: mcs0...mcs11
    int8_t   Ht_txp_off_2g[12];               //used 212
    int8_t   Ht_txp_off_5g[12];               //used 215
    //add end

    uint32_t wifi_agc_addr[6];                //0:lna; 1:misc_gin; 2:i2v_gain; 3:remapper_thr; 4:dig_cfg;  used 221

    //dpd,dc,iq
    uint32_t wifi_cali_dpd_ch_2g_addr;                  //used 222
    uint32_t wifi_cali_rst_dpd_compresion_2g_addr;      //used 223
    uint32_t wifi_cali_rst_dpd_tbl_2g_addr;             //used 224
    uint32_t wifi_cali_rst_tx_dc_2g_addr;               //used 225
    uint32_t wifi_cali_rst_tx_iq_2g_addr;               //used 226

    uint32_t wifi_cali_dpd_ch_5g_addr;                  //used 227
    uint32_t wifi_cali_rst_dpd_compresion_5g_addr;      //used 228
    uint32_t wifi_cali_rst_dpd_att_table_5g_addr;       //used 229
    uint32_t wifi_cali_rst_dpd_tbl_5g_addr;             //used 230
    uint32_t wifi_cali_rst_tx_dc_5g_addr;               //used 231
    uint32_t wifi_cali_rst_tx_iq_5g_addr;               //used 232

    uint16_t lp_mode_index;
    uint8_t  pd_sleep_ch;
    uint8_t  pd_sleep_bw;                               //used 233

    uint32_t wifi_ana_cfg_addr;                         //used 234
    uint32_t pwr_calib_addr;                            //used 235

    uint32_t pd_sleep_reg_backup_addr;                  //used 236
    uint32_t freq_calib_data_addr;                      //used 237
    uint32_t ext_lna_gain_range_table_addr;             //used 238
    uint32_t wifi_cali_ch_compresion_addr;              //used 239
    uint32_t wifi_cali_rst_data_compresion_addr;        //used 240
    uint32_t mac_rx_cnt;                                //used 241

    uint32_t wifi_apb_write_rf_if_info_addr;            //used 242
    uint32_t wifi_cali_rst_tx_cap_2g_addr;              //used 243
    uint32_t wifi_rf_ana_reglist_addr;                  //used 244
    uint32_t wifi_rx_rssi_offset_addr;                  //used 245
    uint32_t reserved32_RF[11];                         //used 256
    /* RF hook config end */
} HOOK_CFG_T;


/* Hook function table
 */
typedef struct {
    uint32_t    magic;                                  //used 1
    HOOK_FUNC_T system_init;
    HOOK_FUNC_T custom_set_doze;
    HOOK_FUNC_T pre_sleep;                              //used 4
    HOOK_FUNC_T post_wakeup;
    HOOK_FUNC_T pre_ke_evt_schedule;
    HOOK_FUNC_T packet_filter;
    HOOK_FUNC_T test_mode_req_handler;                  //used 8
    HOOK_FUNC_T phy_hw_init;
    HOOK_FUNC_T phy_hw_set_channel;
    HOOK_FUNC_T txl_frame_debug;
    HOOK_FUNC_T rxl_frame_debug;                        //used 12
    HOOK_FUNC_T txl_he_tb_pre_send;
    HOOK_FUNC_T txl_he_tb_post_send;
    HOOK_FUNC_T rxu_mgmt_filter;
    HOOK_FUNC_T rxu_mgmt_invalid_check;                 //used 16
    HOOK_FUNC_T txu_cntrl_check_rate;
    HOOK_FUNC_T chan_send_switch_ind;
    HOOK_FUNC_T txu_cntrl_mac_hdr_append;
    HOOK_FUNC_T chan_schedule_one_switch;               //used 20
    HOOK_FUNC_T rxu_cntrl_spurious_check;
    HOOK_FUNC_T mm_bcn_transmit;
    HOOK_FUNC_T aon_sleep;
    HOOK_FUNC_T aon_wakeup;                             //used 24
    HOOK_FUNC_T wifi_cali_param_resume;
    HOOK_FUNC_T wifi_cali_param_save;
    HOOK_FUNC_T coex_main_can_pta_switch_timer;
    HOOK_FUNC_T coex_main_can_chan_switch;              //used 28
    HOOK_FUNC_T coex_chan_switch;
    HOOK_FUNC_T coex_main_wifi_cmd_process;
    HOOK_FUNC_T coex_main_get_conn_less_end_ctxt;
    HOOK_FUNC_T coex_btc_evt_start;                     //used 32
    HOOK_FUNC_T coex_btc_evt_end;
    HOOK_FUNC_T coex_main_trigger_sched;
    HOOK_FUNC_T coex_main_sched_need_process;
    HOOK_FUNC_T coex_main_sleep_check;                  //used 36
    HOOK_FUNC_T dump_key_regs;
    HOOK_FUNC_T calc_tbtt_compensation;
    HOOK_FUNC_T config_sleep_target;
    HOOK_FUNC_T filter_specific_log;                    //used 40
    HOOK_FUNC_T crm_init_done;
    HOOK_FUNC_T crm_clk_cfg_div;
    HOOK_FUNC_T crm_clk_current_state_storage;
    HOOK_FUNC_T crm_clk_current_state_restore;          //used 44
    HOOK_FUNC_T crm_clk_close;
    HOOK_FUNC_T crm_clk_open;
    HOOK_FUNC_T crm_maccore_clk_set;
    HOOK_FUNC_T crm_cpu_freq_set;                       //used 48
    HOOK_FUNC_T rf_post_wakeup;
    HOOK_FUNC_T rf_pre_sleep;
    HOOK_FUNC_T hal_machw_reset;
    HOOK_FUNC_T mdm_config_tx_polar_mode_channel;       //used 52
    HOOK_FUNC_T mm_prefin_tbtt_compute;
    HOOK_FUNC_T config_mac_ext;
    HOOK_FUNC_T wifi_narrow_band_set;
    HOOK_FUNC_T txl_hwdesc_config_post;                 //used 56
    HOOK_FUNC_T hal_gpio_output;
    HOOK_FUNC_T software_exception;
    HOOK_FUNC_T hal_cmu_ipc_wakeup_init;
    HOOK_FUNC_T hal_cmu_ipc_wakeup_deinit;              //used 60
    HOOK_FUNC_T mcu_msg_fwd;
    HOOK_FUNC_T ke_msg_handler_replace;
    HOOK_FUNC_T hal_aon_data_req;
    HOOK_FUNC_T random_value_from_uniform;              //used 64
    HOOK_FUNC_T hw_agg_init;
    HOOK_FUNC_T hw_agg_entry_push;
    HOOK_FUNC_T hw_agg_tx_done;
    HOOK_FUNC_T set_basic_rates;
    HOOK_FUNC_T logic_dbg_process;                      //used 69
    HOOK_FUNC_T sw_encrypt;                             //used 70
} HOOK_TABLE_T;

#endif /* WFROM_VER */

#else
#include "common/wifi_hook_main.h"
#endif

extern HOOK_CFG_T *wifi_Hook_cfg;

#if defined(__WIFI_FW_USE_MAINLINE__) || (WFROM_VER == 2)
#include "net_defs.h"
/**
 ****************************************************************************************
 * @brief This function returns the status of a specific bit position inside an array of
 *        bits, represented as an array of bytes.
 * @param[in] array Array of bits to be checked
 * @param[in] pos Bit position to be checked
 * @return true if the specified bit is set, false otherwise
 ****************************************************************************************
 */
__INLINE bool co_bit_is_set(uint32_t const array[], uint32_t pos)
{
    return ((array[pos / 32] & BIT(pos % 32)) != 0);
}

/**
 ****************************************************************************************
 * @brief This function sets a specific bit position inside an array of bits, represented
 * as an array of bytes.
 * @param[in] array Array of bits
 * @param[in] pos Bit position to be set
 ****************************************************************************************
 */
__INLINE void co_bit_set(uint32_t array[], uint32_t pos)
{
    array[pos / 32] |= BIT(pos % 32);
}

/**
 ****************************************************************************************
 * @brief This function clears a specific bit position inside an array of bits,
 * represented as an array of bytes.
 * @param[in] array Array of bits
 * @param[in] pos Bit position to be cleared
 ****************************************************************************************
 */
__INLINE void co_bit_clr(uint32_t array[], uint32_t pos)
{
    array[pos / 32] &= ~BIT(pos % 32);
}

#define HOOK_FLAG_IS_SET(name, bitpos)     co_bit_is_set(wifi_Hook_cfg->name##_flags, bitpos)
#define HOOK_FLAG_SET(name, bitpos)        co_bit_set(wifi_Hook_cfg->name##_flags, bitpos)
#define HOOK_FLAG_CLR(name, bitpos)        co_bit_clr(wifi_Hook_cfg->name##_flags, bitpos)

#define RUN_CONFIG_FLAG_IS_SET(bit)        HOOK_FLAG_IS_SET(run_config, bit)
#define RUN_CONFIG_FLAG_SET(bit)           HOOK_FLAG_SET(run_config, bit)
#define RUN_CONFIG_FLAG_CLR(bit)           HOOK_FLAG_CLR(run_config, bit)
#define PATCH_FLAG_SET(bit)                HOOK_FLAG_SET(patch, bit)
#else
#define RUN_CONFIG_FLAG_IS_SET(bit)        (wifi_Hook_cfg->run_config_flag & bit)
#define RUN_CONFIG_FLAG_SET(bit)           (wifi_Hook_cfg->run_config_flag |= bit)
#define RUN_CONFIG_FLAG_CLR(bit)           (wifi_Hook_cfg->run_config_flag &= ~bit)
#define PATCH_FLAG_SET(bit)                (wifi_Hook_cfg->patch_flag |= bit)
#endif

#ifdef __cplusplus
}
#endif
#endif //__WIFI_HOOK_H__

