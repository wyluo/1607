/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __BT_1505_REG_MAP_H__
#define __BT_1505_REG_MAP_H__

#ifndef ASSERT_ERR
#define ASSERT_ERR(cond)                             { if (!(cond)) { BT_DRV_TRACE(2,"line is %d file is %s", __LINE__, __FILE__); } }
#endif

/***************************************************************************
 *BES 1505 CHIP base address define
 ****************************************************************************/
#define  CFG_MODEM_BASE_ADDR  0xd0350000

#define  CFG_GPIO_BASE_ADDR  0xd0340000

#define  CFG_AUDMA_BASE_ADDR  0xd0100000

#define  CFG_UART0_BASE_ADDR  0xd0300000

#define  CFG_CMU_BASE_ADDR  0xd0330000

#define  CFG_WDT_BASE_ADDR  0xd0320000

#define  CFG_APB_RFINF_BASE_ADDR  0xd0390000

#define  CFG_AON_BASE_ADDR  0xd0360000

//#define  CFG_TRANSQ_BASE_ADDR  0xd0380000

#define  CFG_IQ_BASE_ADDR  0xd0370000

#define  CFG_CPU_DUMP_BASE_ADDR  0xd0700000

#define  EM_BASE_ADDR 0xd0200000

#define  RAM_BASE_ADDR  0xc0000000

#define  RAM_REMAPPED_ADDR  0xa0200000

#define  ROM_BASE_ADDR  0xa0000000

#define  BT_CORE_BASE_ADDR 0xd0220000

/**
 * @brief REG_58 register definition
 */
#define CMU_REG_58_ADDR   0xD0330058
#define CMU_REG_58_OFFSET 0x00000058
#define CMU_REG_58_INDEX  0x00000016
#define CMU_REG_58_RESET  0x00000000

/**
 * @brief REG_60 register definition
 */
#define CMU_REG_60_ADDR   0xD0330060
#define CMU_REG_60_OFFSET 0x00000060
#define CMU_REG_60_INDEX  0x00000018
#define CMU_REG_60_RESET  0x00000000

/**
 * @brief REG_64 register definition
 */
#define CMU_REG_64_ADDR   0xD0330064
#define CMU_REG_64_OFFSET 0x00000064
#define CMU_REG_64_INDEX  0x00000019
#define CMU_REG_64_RESET  0x00000000

#define BESMDM_INT_TX_IQCOMP_BASE   0xD0310000


/***************************************************************************
 * BT CMU registers
 ****************************************************************************/

/**
 * @brief BT_SYSTEM_CLK_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     15         HCLK_MONITOR   0
 *     05            PCLK_GPIO   0
 *     03         PCLK_RFREGWR   0
 * </pre>
 */
#define CMU_BT_SYSTEM_CLK_EN_ADDR   (CFG_CMU_BASE_ADDR)

/**
 * @brief BUS_MONITOR_CLREN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     09        RF_APBWR_MODE   0
 *     08   MANUAL_EN_BTC2WIFI   0
 *     07    MANUAL_EN_BTC2SYS   0
 *     06    MANUAL_EN_BTC2BTH   0
 *     05           OSCX2_OPEN   0
 *     04         CACHEC_REMAP   0
 *     03        MANUAL_EN_AON   0
 *     02     BM_IRQ_TARGET_OP   0
 *     01            BM_IRQ_EN   0
 *     00           BM_IRQ_CLR   0
 * </pre>
 */
#define CMU_BUS_MONITOR_CLREN_ADDR   (CFG_CMU_BASE_ADDR + 0x2C)
__STATIC_FORCEINLINE void cmu_manual_en_aon_setf(uint8_t manualenaon)
{
    ASSERT_ERR((((uint32_t)manualenaon << 3) & ~((uint32_t)0x00000008)) == 0);
    REG_PL_WR(CMU_BUS_MONITOR_CLREN_ADDR, (REG_PL_RD(CMU_BUS_MONITOR_CLREN_ADDR) & ~((uint32_t)0x00000008)) | ((uint32_t)manualenaon << 3));
}

#define CMU_CLKREG_ADDR   (CFG_CMU_BASE_ADDR + 0x38)
__STATIC_FORCEINLINE void cmu_pol_clk_oscx4_setf(uint8_t polclk_oscx4)
{
    ASSERT_ERR((((uint32_t)polclk_oscx4 << 25) & ~((uint32_t)0x02000000)) == 0);
    REG_PL_WR(CMU_CLKREG_ADDR, (REG_PL_RD(CMU_CLKREG_ADDR) & ~((uint32_t)0x02000000)) | ((uint32_t)polclk_oscx4 << 25));
}

__STATIC_FORCEINLINE void cmu_pol_clk_dac_setf(uint8_t polclkdac)
{
    ASSERT_ERR((((uint32_t)polclkdac << 13) & ~((uint32_t)0x00002000)) == 0);
    REG_PL_WR(CMU_CLKREG_ADDR, (REG_PL_RD(CMU_CLKREG_ADDR) & ~((uint32_t)0x00002000)) | ((uint32_t)polclkdac << 13));
}

__STATIC_FORCEINLINE void cmu_pol_clk_adc_setf(uint8_t polclkadc)
{
    ASSERT_ERR((((uint32_t)polclkadc << 12) & ~((uint32_t)0x00001000)) == 0);
    REG_PL_WR(CMU_CLKREG_ADDR, (REG_PL_RD(CMU_CLKREG_ADDR) & ~((uint32_t)0x00001000)) | ((uint32_t)polclkadc << 12));
}

__STATIC_FORCEINLINE void cmu_sel_sys_div_2_setf(uint8_t selsysdiv2)
{
    ASSERT_ERR((((uint32_t)selsysdiv2 << 8) & ~((uint32_t)0x00000100)) == 0);
    REG_PL_WR(CMU_CLKREG_ADDR, (REG_PL_RD(CMU_CLKREG_ADDR) & ~((uint32_t)0x00000100)) | ((uint32_t)selsysdiv2 << 8));
}

__STATIC_FORCEINLINE void cmu_sel_sys_oscx_2_setf(uint8_t selsysoscx2)
{
    ASSERT_ERR((((uint32_t)selsysoscx2 << 7) & ~((uint32_t)0x00000080)) == 0);
    REG_PL_WR(CMU_CLKREG_ADDR, (REG_PL_RD(CMU_CLKREG_ADDR) & ~((uint32_t)0x00000080)) | ((uint32_t)selsysoscx2 << 7));
}

/**
 * @brief CMU_IRQ_CNTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04    BTCORE_WAKEUP_REQ   0
 *     03     BT2MCU_DATA_IND1   0
 *     02     BT2MCU_DATA_IND0   0
 *     01    MCU2BT_DATA_DONE1   0
 *     00    MCU2BT_DATA_DONE0   0
 * </pre>
 */
#define CMU_CMU_IRQ_CNTL_ADDR  (CFG_CMU_BASE_ADDR + 0x50)

#define CMU_REG_54_CNTL_ADDR  (CFG_CMU_BASE_ADDR + 0x54)

/**
 * @brief IRQ_STATE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     27   sys2bt_data1_intr_msk   0
 *     26   sys2bt_data_intr_msk   0
 *     25   bt2sys_data1_intr_msk   0
 *     24   bt2sys_data_intr_msk   0
 *     23    sys2bt_data1_intr   0
 *     22     sys2bt_data_intr   0
 *     21    bt2sys_data1_intr   0
 *     20     bt2sys_data_intr   0
 *     19   sys2bt_data1_msk_set   0
 *     18   sys2bt_data_msk_set   0
 *     17   bt2sys_data1_msk_set   0
 *     16   bt2sys_data_msk_set   0
 *     11   mcu2bt_data1_intr_msk   0
 *     10   mcu2bt_data_intr_msk   0
 *     09   bt2mcu_data1_intr_msk   0
 *     08   bt2mcu_data_intr_msk   0
 *     07    mcu2bt_data1_intr   0
 *     06     mcu2bt_data_intr   0
 *     05    bt2mcu_data1_intr   0
 *     04     bt2mcu_data_intr   0
 *     03   mcu2bt_data1_msk_set   0
 *     02   mcu2bt_data_msk_set   0
 *     01   bt2mcu_data1_msk_set   0
 *     00   bt2mcu_data_msk_set   0
 * </pre>
 */
#define BT_CMU_IRQ_STATE_ADDR   (CFG_CMU_BASE_ADDR + 0xa0)

__STATIC_FORCEINLINE void bt_cmu_sys_2bt_data_1_msk_setf(uint8_t sys2btdata1mskset)
{
    REG_PL_WR(BT_CMU_IRQ_STATE_ADDR, (REG_PL_RD(BT_CMU_IRQ_STATE_ADDR) & ~((uint32_t)0x00080000)) | ((uint32_t)sys2btdata1mskset << 19));
}

__STATIC_FORCEINLINE void bt_cmu_mcu_2bt_data_1_msk_setf(uint8_t mcu2btdata1mskset)
{
    REG_PL_WR(BT_CMU_IRQ_STATE_ADDR, (REG_PL_RD(BT_CMU_IRQ_STATE_ADDR) & ~((uint32_t)0x00000008)) | ((uint32_t)mcu2btdata1mskset << 3));
}

#define BT_CONTROLLER_CRASH_DUMP_ADDR_PC  (CFG_CMU_BASE_ADDR + 0xbc)
/***************************************************************************
 * BT modem registers
 ****************************************************************************/
#define MODEM_BLE_TX_POWR_ADDR (CFG_MODEM_BASE_ADDR + 0xC4)

/***************************************************************************
 *BES ARM cortex M33 BT ROM Patch registers
 ****************************************************************************/

#define SRAM_BASE_ADDR                      (0xC04E0000)
#define SRAM_REMAPPED_ADDR                  (0xA04E0000)

#define BTDRV_PATCH_EN_REG                  0xa01ffe00

//instruction patch compare src address
#define BTDRV_PATCH_INS_COMP_ADDR_START     0xa01ffe00

#define BTDRV_PATCH_INS_REMAP_ADDR_START    0xa01fff00

/***************************************************************************
 *BT SRAM define
 ****************************************************************************/

#define BT_SRAM_SIZE 0x18000

#ifndef BT_CONTROLLER_CRASH_DUMP_ADDR_BASE
#define BT_CONTROLLER_CRASH_DUMP_ADDR_BASE  (RAM_BASE_ADDR + 0x40A0)
#endif
/***************************************************************************
 * BT EM define
 ****************************************************************************/

#define EM_SIZE 0x1C000

/***************************************************************************
 * rwip error registers
 ****************************************************************************/
#define BT_ERRORTYPESTAT_ADDR          (BT_CORE_BASE_ADDR + 0x460)
#define BLE_ERRORTYPESTAT_ADDR         (BT_CORE_BASE_ADDR + 0x860)
/***************************************************************************
 * BT CORE registers
 ****************************************************************************/
/**
 * @brief DIAGCNTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31             DIAG3_EN   0
 *  29:24                DIAG3   0x0
 *     23             DIAG2_EN   0
 *  21:16                DIAG2   0x0
 *     15             DIAG1_EN   0
 *  13:08                DIAG1   0x0
 *     07             DIAG0_EN   0
 *  05:00                DIAG0   0x0
 * </pre>
 */
#define IP_DIAGCNTL_ADDR               (BT_CORE_BASE_ADDR + 0x50)

#define IP_SWPROFILING_ADDR            (BT_CORE_BASE_ADDR + 0x64)

#define BT_REG_CLKCAP_REG_ADDR         (BT_CORE_BASE_ADDR + 0xE00)
#define BT_BES_CLK_REG1_ADDR           (BT_CORE_BASE_ADDR + 0xE04)
#define BT_BES_CLK_REG2_ADDR           (BT_CORE_BASE_ADDR + 0xE08)
#define BT_REG_CLKNCNT_CAP0_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE00)
#define BT_BES_FINECNT_CAP0_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE08)
#define BT_REG_CLKNCNT_CAP1_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE1C)
#define BT_BES_FINECNT_CAP1_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE20)
#define BT_REG_CLKNCNT_CAP2_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE24)
#define BT_BES_FINECNT_CAP2_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE28)
#define BT_REG_CLKNCNT_CAP3_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE2C)
#define BT_BES_FINECNT_CAP3_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE30)
#define BT_REG_CLKNCNT_CAP4_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE34)
#define BT_BES_FINECNT_CAP4_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE38)
#define BT_REG_CLKNCNT_CAP5_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE3C)
#define BT_BES_FINECNT_CAP5_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE40)
#define BT_REG_CLKNCNT_CAP6_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE44)
#define BT_BES_FINECNT_CAP6_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE48)
#define BT_REG_CLKNCNT_CAP7_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE4C)
#define BT_BES_FINECNT_CAP7_REG_ADDR   (BT_CORE_BASE_ADDR + 0xE50)

/**
 * @brief TRIG_CNTL6 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  20:18              et_mode   0x0
 *  17:13         dm_cs_format   0x0
 *  12:07         trig_on_flag   0x0
 * </pre>
 */
#define BT_TRIG_CNTL6_ADDR     (BT_CORE_BASE_ADDR + 0xE60)

__STATIC_FORCEINLINE uint8_t bt_trig_cntl6_et_mode_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_TRIG_CNTL6_ADDR);
    return ((localVal & ((uint32_t)0x001C0000)) >> 18);
}

__STATIC_FORCEINLINE void bt_trig_cntl6_et_mode_setf(uint8_t etmode)
{
    ASSERT_ERR((((uint32_t)etmode << 18) & ~((uint32_t)0x001C0000)) == 0);
    REG_BT_WR(BT_TRIG_CNTL6_ADDR, (REG_BT_RD(BT_TRIG_CNTL6_ADDR) & ~((uint32_t)0x001C0000)) | ((uint32_t)etmode << 18));
}

__STATIC_FORCEINLINE uint8_t bt_trig_cntl6_dm_cs_format_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_TRIG_CNTL6_ADDR);
    return ((localVal & ((uint32_t)0x0003E000)) >> 13);
}

__STATIC_FORCEINLINE void bt_trig_cntl6_dm_cs_format_setf(uint8_t dmcsformat)
{
    ASSERT_ERR((((uint32_t)dmcsformat << 13) & ~((uint32_t)0x0003E000)) == 0);
    REG_BT_WR(BT_TRIG_CNTL6_ADDR, (REG_BT_RD(BT_TRIG_CNTL6_ADDR) & ~((uint32_t)0x0003E000)) | ((uint32_t)dmcsformat << 13));
}

__STATIC_FORCEINLINE uint8_t bt_trig_cntl6_trig_on_flag_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_TRIG_CNTL6_ADDR);
    return ((localVal & ((uint32_t)0x00001F80)) >> 7);
}

__STATIC_FORCEINLINE void bt_trig_cntl6_trig_on_flag_setf(uint8_t trigonflag)
{
    ASSERT_ERR((((uint32_t)trigonflag << 7) & ~((uint32_t)0x00001F80)) == 0);
    REG_BT_WR(BT_TRIG_CNTL6_ADDR, (REG_BT_RD(BT_TRIG_CNTL6_ADDR) & ~((uint32_t)0x00001F80)) | ((uint32_t)trigonflag << 7));
}

/**
 * @brief BES_TESTMODE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00          bt_testmode   0x0
 * </pre>
 */
#define BT_BES_TESTMODE_ADDR   (BT_CORE_BASE_ADDR + 0xC00)

#define BT_BES_TESTMODE_5G_ADDR   (BT_CORE_BASE_ADDR + 0x175C)

/**
 * @brief BES_CNTL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31    reg_ecc_dsb_sniff   0
 *     30       reg_ecc_dir_dr   0
 *     29          reg_ecc_dir   0
 *     28    reg_hwspi_mask_fa   0
 *     27   reg_setreg_rxneg_en   0
 *     26   reg_setreg_txneg_en   0
 *     25   reg_setreg_rxpos_en   0
 *     24   reg_setreg_txpos_en   0
 *     23      reg_wide_afh_en   0
 *     22   reg_rxgain_index_dr   0
 *     21   reg_txpwr_index_dr   0
 *     20      reg_txarqn_mask   0
 *     19     reg_dp_right_sel   0
 *     18   reg_testloop_patch_en   0
 *     17          reg_bw2m_dr   0
 *     16             reg_bw2m   0
 *  15:12     reg_rxgain_index   0x0
 *  11:08      reg_txpwr_index   0x0
 *  05:00   bt_testmode_ramptime   0x0
 * </pre>
 */
#define BT_BES_CNTL0_ADDR   (BT_CORE_BASE_ADDR + 0xC04)

__STATIC_FORCEINLINE void bt_bes_cntl0_reg_setreg_rxpos_en_setf(uint8_t regsetregrxposen)
{
    ASSERT_ERR((((uint32_t)regsetregrxposen << 25) & ~((uint32_t)0x02000000)) == 0);
    REG_BT_WR(BT_BES_CNTL0_ADDR, (REG_BT_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x02000000)) | ((uint32_t)regsetregrxposen << 25));
}

__STATIC_FORCEINLINE void bt_bes_cntl0_reg_setreg_txpos_en_setf(uint8_t regsetregtxposen)
{
    ASSERT_ERR((((uint32_t)regsetregtxposen << 24) & ~((uint32_t)0x01000000)) == 0);
    REG_BT_WR(BT_BES_CNTL0_ADDR, (REG_BT_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x01000000)) | ((uint32_t)regsetregtxposen << 24));
}

__STATIC_FORCEINLINE void bt_bes_cntl0_reg_rxgain_index_dr_setf(uint8_t regrxgainindexdr)
{
    ASSERT_ERR((((uint32_t)regrxgainindexdr << 22) & ~((uint32_t)0x00400000)) == 0);
    REG_BT_WR(BT_BES_CNTL0_ADDR, (REG_BT_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x00400000)) | ((uint32_t)regrxgainindexdr << 22));
}

__STATIC_FORCEINLINE void bt_bes_cntl0_reg_txpwr_index_dr_setf(uint8_t regtxpwrindexdr)
{
    ASSERT_ERR((((uint32_t)regtxpwrindexdr << 21) & ~((uint32_t)0x00200000)) == 0);
    REG_BT_WR(BT_BES_CNTL0_ADDR, (REG_BT_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x00200000)) | ((uint32_t)regtxpwrindexdr << 21));
}

/**
 * @brief BES_CNTL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  25:20     trig_on_flag_clr   0x0
 *     17    reg_rxintr_bt_clr   0
 *     16   reg_rxintr_ble_clr   0
 *     15   reg_bt2mcu_slpint_clr   0
 *     14        sync_intr_clr   0
 *     13     reg_sync_cnt_clr   0
 *     12   reg_bttime_int_clr   0
 *     11   reg_afh_monitor_start   0
 *     07              settrig   0
 *     06   new_swagc_rxidx_vld_ble   0
 *     05   new_swagc_rxidx_vld_bt   0
 *     04   playtime_stamp_clr   0
 *     03   reg_clr_rx_faok_flag   0
 *     02        reg_set_btclk   0
 *     01   reg_clr_fa_to_flag   0
 *     00            tim_store   0
 * </pre>
 */
#define BT_BES_CNTL1_ADDR              (BT_CORE_BASE_ADDR + 0xC08)

__STATIC_FORCEINLINE uint8_t bt_bes_cntl1_trig_on_flag_clr_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_BES_CNTL1_ADDR);
    return ((localVal & ((uint32_t)0x03F00000)) >> 20);
}

__STATIC_FORCEINLINE void bt_bes_cntl1_trig_on_flag_clr_setf(uint8_t trigonflagclr)
{
    ASSERT_ERR((((uint32_t)trigonflagclr << 20) & ~((uint32_t)0x03F00000)) == 0);
    REG_BT_WR(BT_BES_CNTL1_ADDR, (REG_BT_RD(BT_BES_CNTL1_ADDR) & ~((uint32_t)0x03F00000)) | ((uint32_t)trigonflagclr << 20));
}

/**
 * @brief BES_CNTL2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24      reg_fatxpwrupct   0x0
 *  23:16      reg_farxpwrupct   0x0
 *  15:11       reg_cnt_pkt_us   0x0
 *  10:07      reg_txon_off_fa   0x0
 *     06      reg_acl_fa_only   0
 *     05     reg_esco_fa_only   0
 *     04            reg_fa_en   0
 *     03       reg_tx_silence   0
 *     02    reg_tx_silence_dr   0
 *  01:00   reg_tx_silence_sel   0x0
 * </pre>
 */
#define BT_BES_CNTL2_ADDR              (BT_CORE_BASE_ADDR + 0xC0C)

__STATIC_FORCEINLINE void bt_bes_cntl2_reg_fatxpwrupct_setf(uint8_t regfatxpwrupct)
{
    ASSERT_ERR((((uint32_t)regfatxpwrupct << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_BT_WR(BT_BES_CNTL2_ADDR, (REG_BT_RD(BT_BES_CNTL2_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)regfatxpwrupct << 24));
}

__STATIC_FORCEINLINE void bt_bes_cntl2_reg_farxpwrupct_setf(uint8_t regfarxpwrupct)
{
    ASSERT_ERR((((uint32_t)regfarxpwrupct << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_BT_WR(BT_BES_CNTL2_ADDR, (REG_BT_RD(BT_BES_CNTL2_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)regfarxpwrupct << 16));
}

__STATIC_FORCEINLINE void bt_bes_cntl2_reg_cnt_pkt_us_setf(uint8_t regcntpktus)
{
    ASSERT_ERR((((uint32_t)regcntpktus << 11) & ~((uint32_t)0x0000F800)) == 0);
    REG_BT_WR(BT_BES_CNTL2_ADDR, (REG_BT_RD(BT_BES_CNTL2_ADDR) & ~((uint32_t)0x0000F800)) | ((uint32_t)regcntpktus << 11));
}

/**
 * @brief BES_CNTL3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31      poll_null_fa_en   0
 *     30       reg_fa_gain_en   0
 *     29      reg_fa_txpwr_en   0
 *  28:25          reg_fatxpwr   0x0
 *  24:21         reg_farxgain   0x0
 *  20:16     reg_fec_comp_bit   0x0
 *  15:08     reg_cnt_ecc_act2   0x0
 *  07:00     reg_cnt_ecc_act1   0x0
 * </pre>
 */

#define BT_BES_CNTL3_ADDR              (BT_CORE_BASE_ADDR + 0xC10)

__STATIC_FORCEINLINE void bt_bes_cntl3_reg_farxgain_setf(uint8_t regfarxgain)
{
    ASSERT_ERR((((uint32_t)regfarxgain << 21) & ~((uint32_t)0x01E00000)) == 0);
    REG_BT_WR(BT_BES_CNTL3_ADDR, (REG_BT_RD(BT_BES_CNTL3_ADDR) & ~((uint32_t)0x01E00000)) | ((uint32_t)regfarxgain << 21));
}

__STATIC_FORCEINLINE void bt_bes_cntl3_reg_fatxpwr_setf(uint8_t regfatxpwr)
{
    ASSERT_ERR((((uint32_t)regfatxpwr << 25) & ~((uint32_t)0x1E000000)) == 0);
    REG_BT_WR(BT_BES_CNTL3_ADDR, (REG_BT_RD(BT_BES_CNTL3_ADDR) & ~((uint32_t)0x1E000000)) | ((uint32_t)regfatxpwr << 25));
}

__STATIC_FORCEINLINE void bt_bes_cntl3_reg_fa_txpwr_en_setf(uint8_t regfatxpwren)
{
    ASSERT_ERR((((uint32_t)regfatxpwren << 29) & ~((uint32_t)0x20000000)) == 0);
    REG_BT_WR(BT_BES_CNTL3_ADDR, (REG_BT_RD(BT_BES_CNTL3_ADDR) & ~((uint32_t)0x20000000)) | ((uint32_t)regfatxpwren << 29));
}

__STATIC_FORCEINLINE void bt_bes_cntl3_reg_fa_gain_en_setf(uint8_t regfagainen)
{
    ASSERT_ERR((((uint32_t)regfagainen << 30) & ~((uint32_t)0x40000000)) == 0);
    REG_BT_WR(BT_BES_CNTL3_ADDR, (REG_BT_RD(BT_BES_CNTL3_ADDR) & ~((uint32_t)0x40000000)) | ((uint32_t)regfagainen << 30));
}

__STATIC_FORCEINLINE void bt_bes_cntl3_reg_fec_comp_bit_setf(uint8_t regfeccompbit)
{
    ASSERT_ERR((((uint32_t)regfeccompbit << 16) & ~((uint32_t)0x001F0000)) == 0);
    REG_PL_WR(BT_BES_CNTL3_ADDR, (REG_PL_RD(BT_BES_CNTL3_ADDR) & ~((uint32_t)0x001F0000)) | ((uint32_t)regfeccompbit << 16));
}

/**
 * @brief BES_CNTL5 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31   fatx_pull_pre_on_en   0
 *     30            ud_bid_en   0
 *     29     hec_winsz_fix_en   0
 *     28   null_ack_stop_sco_retx   0
 *     27   fa_done_clr_xsco_en   0
 *     26          fastlock_en   0
 *     25        multifa_mode1   0
 *     24        multifa_mode0   0
 *  23:22       mode1_fa_times   0x0
 *  21:17   more_fa_start_mode1   0x0
 *     16           fa_mp_mode   0
 *     15       normal_mp_mode   0
 *     14         ble_hwspi_en   0
 *     13          bt_hwspi_en   0
 *     12      pcm_read_tog_en   0
 *     11     pcm_data_flag_en   0
 *     10      sbc_eccdsb_mask   0
 *     09         sbc_sniff_en   0
 *     08               sbc_en   0
 *     07    reg_fa_timeout_en   0
 *  06:03   reg_fa_timeout_num   0x0
 *     02     reg_set_btclk_en   0
 *     01   reg_acl_pkt_ecc_en   0
 *     00         reg_ecc_mode   0
 * </pre>
 */
#define BT_BES_CNTL5_ADDR              (BT_CORE_BASE_ADDR + 0xC18)

__STATIC_FORCEINLINE void bt_bes_cntl5_fa_mp_mode_setf(uint8_t fampmode)
{
    ASSERT_ERR((((uint32_t)fampmode << 16) & ~((uint32_t)0x00010000)) == 0);
    REG_BT_WR(BT_BES_CNTL5_ADDR, (REG_BT_RD(BT_BES_CNTL5_ADDR) & ~((uint32_t)0x00010000)) | ((uint32_t)fampmode << 16));
}

__STATIC_FORCEINLINE void bt_bes_cntl5_multifa_mode_0_setf(uint8_t multifamode0)
{
    ASSERT_ERR((((uint32_t)multifamode0 << 24) & ~((uint32_t)0x01000000)) == 0);
    REG_BT_WR(BT_BES_CNTL5_ADDR, (REG_BT_RD(BT_BES_CNTL5_ADDR) & ~((uint32_t)0x01000000)) | ((uint32_t)multifamode0 << 24));
}

__STATIC_FORCEINLINE void bt_bes_cntl5_multifa_mode_1_setf(uint8_t multifamode1)
{
    ASSERT_ERR((((uint32_t)multifamode1 << 25) & ~((uint32_t)0x02000000)) == 0);
    REG_BT_WR(BT_BES_CNTL5_ADDR, (REG_BT_RD(BT_BES_CNTL5_ADDR) & ~((uint32_t)0x02000000)) | ((uint32_t)multifamode1 << 25));
}

__STATIC_FORCEINLINE void bt_bes_cntl5_mode_1_fa_times_setf(uint8_t mode1fatimes)
{
    ASSERT_ERR((((uint32_t)mode1fatimes << 22) & ~((uint32_t)0x00C00000)) == 0);
    REG_BT_WR(BT_BES_CNTL5_ADDR, (REG_BT_RD(BT_BES_CNTL5_ADDR) & ~((uint32_t)0x00C00000)) | ((uint32_t)mode1fatimes << 22));
}

/**
 * @brief BES_CNTL10 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:25   sync_agc_guard_update_time   0x0
 *     24         time_irq_msk   0
 *     23          time_irq_en   0
 *  22:20    time_irq_interval   0x0
 *  19:00   reg_fa_to_packet_type   0x0
 * </pre>
 */
#define BT_BES_CNTL10_ADDR   (BT_CORE_BASE_ADDR + 0xC2C)

__STATIC_FORCEINLINE void bt_bes_cntl10_sync_agc_guard_update_time_setf(uint8_t syncagcguardupdatetime)
{
    ASSERT_ERR((((uint32_t)syncagcguardupdatetime << 25) & ~((uint32_t)0xFE000000)) == 0);
    REG_BT_WR(BT_BES_CNTL10_ADDR, (REG_BT_RD(BT_BES_CNTL10_ADDR) & ~((uint32_t)0xFE000000)) | ((uint32_t)syncagcguardupdatetime << 25));
}

#define BT_BTMPRIO1_ADDR               (BT_CORE_BASE_ADDR + 0x564)
#define BT_BTMPRIO2_ADDR               (BT_CORE_BASE_ADDR + 0x568)
#define BT_BES_CNTLX_ADDR              (BT_CORE_BASE_ADDR + 0xC7C)
#define BT_CAP_GPIO_SEL_ADDR           (BT_CORE_BASE_ADDR + 0xC4C)
#define BT_CAP_SEL_ADDR                (BT_CORE_BASE_ADDR + 0xC50)
#define BT_REG_17_ADDR                 (BT_CORE_BASE_ADDR + 0xC5C)

/**
 * @brief TRIGREG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31   reg_epta_freqnum_dr   0
 *     30    reg_relay_arqn_en   0
 *  29:27     reg_cnt_pkt_us_h   0x0
 *     26     reg_rxintr_bt_en   0
 *     25    reg_rxintr_ble_en   0
 *  24:18   reg_2dh5_fa_waitlen   0x0
 *     17     pkt_2dh3bideccen   0
 *     16     pkt_3dh5bideccen   0
 *     15     pkt_2dh5bideccen   0
 *     14             fafreqen   0
 *     11        fa_mt_2dh3_en   0
 *     10        fa_mt_3dh5_en   0
 *     09        fa_mt_2dh5_en   0
 *  08:02   pkt_2dh3_reduce_byte   0x0
 *     00       trig_lock_mode   1
 * </pre>
 */
#define BT_TRIGREG_ADDR                (BT_CORE_BASE_ADDR + 0xC80)


__STATIC_FORCEINLINE void bt_trigreg_reg_cnt_pkt_us_h_setf(uint8_t regcntpktush)
{
    ASSERT_ERR((((uint32_t)regcntpktush << 27) & ~((uint32_t)0x38000000)) == 0);
    REG_BT_WR(BT_TRIGREG_ADDR, (REG_BT_RD(BT_TRIGREG_ADDR) & ~((uint32_t)0x38000000)) | ((uint32_t)regcntpktush << 27));
}

#define BT_TWSBTCLKREG_ADDR            (BT_CORE_BASE_ADDR + 0xC84)

/**
 * @brief BES_PCMCNTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28      reg_pcm_enh_num   0x0
 *  27:20      pcmout_fix_data   0x0
 *     19   pcmout_fix_data_en   0
 *     18       pcmout_test_en   0
 *     17          pcm_enhmode   0
 *     16     reg_enh_pcm_mask   0
 *     15         pcm_fastmode   0
 *  14:08   pcm_esco_frame_num   0x3B
 *     07         pcm_write_en   1
 *  06:00     pcm_fastmode_cnt   0xF
 * </pre>
 */
#define BT_BES_PCMCNTL_ADDR            (BT_CORE_BASE_ADDR + 0xC88)

__STATIC_FORCEINLINE void bt_bes_pcmcntl_pcm_enhmode_setf(uint8_t pcmenhmode)
{
    ASSERT_ERR((((uint32_t)pcmenhmode << 17) & ~((uint32_t)0x00020000)) == 0);
    REG_BT_WR(BT_BES_PCMCNTL_ADDR, (REG_BT_RD(BT_BES_PCMCNTL_ADDR) & ~((uint32_t)0x00020000)) | ((uint32_t)pcmenhmode << 17));
}

__STATIC_FORCEINLINE void bt_bes_pcmcntl_pcm_fastmode_setf(uint8_t pcmfastmode)
{
    ASSERT_ERR((((uint32_t)pcmfastmode << 15) & ~((uint32_t)0x00008000)) == 0);
    REG_BT_WR(BT_BES_PCMCNTL_ADDR, (REG_BT_RD(BT_BES_PCMCNTL_ADDR) & ~((uint32_t)0x00008000)) | ((uint32_t)pcmfastmode << 15));
}

__STATIC_FORCEINLINE void bt_bes_pcmcntl_pcm_esco_frame_num_setf(uint8_t pcmescoframenum)
{
    ASSERT_ERR((((uint32_t)pcmescoframenum << 8) & ~((uint32_t)0x00007F00)) == 0);
    REG_BT_WR(BT_BES_PCMCNTL_ADDR, (REG_BT_RD(BT_BES_PCMCNTL_ADDR) & ~((uint32_t)0x00007F00)) | ((uint32_t)pcmescoframenum << 8));
}
/**
 * @brief BES_FACNTL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31      reg_forceack_en   0
 *     30    reg_farx_alwayson   1
 *     29       reg_ecc_bid_en   0
 *     28      reg_fasync_mode   1
 *     27   reg_tws_slave_retx_ecc_en   0
 *  26:18      reg_type_ecc_en   0x1FF
 *     17      reg_faac_inv_en   0
 *  16:10   reg_farx_timeout_cnt   0x0
 *     09   reg_farx_timeout_en   0
 *     08   reg_esco_pkt_ecc_en   1
 *  05:03         reg_fa_guard   0x6
 *  02:01   reg_fa_rate_mode_xsco   0x2
 *     00       reg_2m_fa_mode   0
 * </pre>
 */
#define BT_BES_FACNTL0_ADDR            (BT_CORE_BASE_ADDR + 0xC8C)

__STATIC_FORCEINLINE void bt_bes_facntl0_reg_faac_inv_en_setf(uint8_t regfaacinven)
{
    ASSERT_ERR((((uint32_t)regfaacinven << 17) & ~((uint32_t)0x00020000)) == 0);
    REG_BT_WR(BT_BES_FACNTL0_ADDR, (REG_BT_RD(BT_BES_FACNTL0_ADDR) & ~((uint32_t)0x00020000)) | ((uint32_t)regfaacinven << 17));
}

__STATIC_FORCEINLINE void bt_bes_facntl0_reg_farx_alwayson_setf(uint8_t regfarxalwayson)
{
    ASSERT_ERR((((uint32_t)regfarxalwayson << 30) & ~((uint32_t)0x40000000)) == 0);
    REG_BT_WR(BT_BES_FACNTL0_ADDR, (REG_BT_RD(BT_BES_FACNTL0_ADDR) & ~((uint32_t)0x40000000)) | ((uint32_t)regfarxalwayson << 30));
}

__STATIC_FORCEINLINE void bt_bes_facntl0_reg__2m_fa_mode_setf(uint8_t reg2mfamode)
{
    ASSERT_ERR((((uint32_t)reg2mfamode << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_BT_WR(BT_BES_FACNTL0_ADDR, (REG_BT_RD(BT_BES_FACNTL0_ADDR) & ~((uint32_t)0x00000001)) | ((uint32_t)reg2mfamode << 0));
}

__STATIC_FORCEINLINE void bt_bes_facntl0_reg_fasync_mode_setf(uint8_t regfasyncmode)
{
    ASSERT_ERR((((uint32_t)regfasyncmode << 28) & ~((uint32_t)0x10000000)) == 0);
    REG_BT_WR(BT_BES_FACNTL0_ADDR, (REG_BT_RD(BT_BES_FACNTL0_ADDR) & ~((uint32_t)0x10000000)) | ((uint32_t)regfasyncmode << 28));
}
/**
 * @brief BES_FACNTL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31         reg_fa_sw_dr   0
 *  30:24       reg_fa_rxwinsz   0x1A
 *     23   reg_pkt_ecc_len_dr   0
 *  22:16      reg_pkt_ecc_len   0x1A
 *  15:05    reg_ecc_frame_len   0x0
 *     04   reg_ecc_frame_len_dr   0
 *     03   reg_low_txpwr_sel_en   0
 *  02:00           reg_t_mode   0x0
 * </pre>
 */
#define BT_BES_FACNTL1_ADDR            (BT_CORE_BASE_ADDR + 0xC90)

__STATIC_FORCEINLINE void bt_bes_facntl1_reg_fa_rxwinsz_setf(uint8_t regfarxwinsz)
{
    ASSERT_ERR((((uint32_t)regfarxwinsz << 24) & ~((uint32_t)0x7F000000)) == 0);
    REG_BT_WR(BT_BES_FACNTL1_ADDR, (REG_BT_RD(BT_BES_FACNTL1_ADDR) & ~((uint32_t)0x7F000000)) | ((uint32_t)regfarxwinsz << 24));
}

#define BT_BES_TG_CLKNCNT_ADDR         (BT_CORE_BASE_ADDR + 0xC94)
#define BT_BES_TG_FINECNT_ADDR         (BT_CORE_BASE_ADDR + 0xC98)


/**
 * @brief BES_SETREG0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   reg_setreg_addr_tx   0x0
 * </pre>
 */
#define BT_BES_SETREG0_ADDR            (BT_CORE_BASE_ADDR + 0xCA4)

__STATIC_FORCEINLINE void bt_bes_setreg0_set(uint32_t value)
{
    REG_BT_WR(BT_BES_SETREG0_ADDR, value);
}

/**
 * @brief BES_SETREG1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   reg_setreg_addr_rx   0x0
 * </pre>
 */
#define BT_BES_SETREG1_ADDR            (BT_CORE_BASE_ADDR + 0xCA8)

__STATIC_FORCEINLINE void bt_bes_setreg1_set(uint32_t value)
{
    REG_BT_WR(BT_BES_SETREG1_ADDR, value);
}

/**
 * @brief BES_SETREG2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   reg_setreg_data_txpos   0x0
 * </pre>
 */
#define BT_BES_SETREG2_ADDR            (BT_CORE_BASE_ADDR + 0xCAC)

__STATIC_FORCEINLINE void bt_bes_setreg2_set(uint32_t value)
{
    REG_BT_WR(BT_BES_SETREG2_ADDR, value);
}

/**
 * @brief BES_SETREG4 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   reg_setreg_data_rxpos   0x0
 * </pre>
 */
#define BT_BES_SETREG4_ADDR            (BT_CORE_BASE_ADDR + 0xCB4)

__STATIC_FORCEINLINE void bt_bes_setreg4_set(uint32_t value)
{
    REG_BT_WR(BT_BES_SETREG4_ADDR, value);
}
#define BT_BES_TG_CLKNCNT1_ADDR        (BT_CORE_BASE_ADDR + 0xD08)
#define BT_BES_TG_FINECNT1_ADDR        (BT_CORE_BASE_ADDR + 0xD0C)
#define BT_BES_TG_CLKNCNT2_ADDR        (BT_CORE_BASE_ADDR + 0xD10)
#define BT_BES_TG_FINECNT2_ADDR        (BT_CORE_BASE_ADDR + 0xD14)
#define BT_BES_TG_CLKNCNT3_ADDR        (BT_CORE_BASE_ADDR + 0xD18)
#define BT_BES_TG_FINECNT3_ADDR        (BT_CORE_BASE_ADDR + 0xD1C)
#define BT_BES_TG_CLKNCNT4_ADDR        (BT_CORE_BASE_ADDR + 0xD80)
#define BT_BES_TG_FINECNT4_ADDR        (BT_CORE_BASE_ADDR + 0xD84)
#define BT_BES_TG_CLKNCNT5_ADDR        (BT_CORE_BASE_ADDR + 0xD88)
#define BT_BES_TG_FINECNT5_ADDR        (BT_CORE_BASE_ADDR + 0xD8C)
#define BT_BES_SYNC_INTR_ADDR          (BT_CORE_BASE_ADDR + 0xD28)
#define BT_BES_TOG_CNTL_ADDR           (BT_CORE_BASE_ADDR + 0xD70)
#define BT_BES_PCM_DF_REG1_ADDR        (BT_CORE_BASE_ADDR + 0xCA0)
#define BT_BES_PCM_DF_REG_ADDR         (BT_CORE_BASE_ADDR + 0xC9C)
#define BT_BES_FA_SWREG0_ADDR          (BT_CORE_BASE_ADDR + 0xCC4)
#define BT_BES_FA_SWREG1_ADDR          (BT_CORE_BASE_ADDR + 0xCC8)
#define BT_E_SCOMUTECNTL_0_ADDR        (BT_CORE_BASE_ADDR + 0x614)
#define BT_E_SCOTRCNTL_ADDR            (BT_CORE_BASE_ADDR + 0x624)
#define BT_E_SCOMUTECNTL_1_ADDR        (BT_CORE_BASE_ADDR + 0x634)
#define BT_E_SCOCURRENTTXPTR_ADDR      (BT_CORE_BASE_ADDR + 0x618)
#define BT_AUDIOCNTL0_ADDR             (BT_CORE_BASE_ADDR + 0x670)
#define BT_AUDIOCNTL1_ADDR             (BT_CORE_BASE_ADDR + 0x674)
#define BT_PCMGENCNTL_ADDR             (BT_CORE_BASE_ADDR + 0x680)

/**
 * @brief PCMPHYSCNTL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31               CLKINV   0
 *  23:16          PCMCLKLIMIT   0x0
 *  08:00            PCMCLKVAL   0x0
 * </pre>
 */

#define BT_PCMPHYSCNTL1_ADDR           (BT_CORE_BASE_ADDR + 0x688)
#define BT_RADIOPWRUPDN_ADDR           (BT_CORE_BASE_ADDR + 0x48C)
#define BT_RADIOTXRXTIM_ADDR           (BT_CORE_BASE_ADDR + 0x490)

/**
 * @brief BES_ENHPCM_CNTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31     SLOT_AUTO_SEL_EN   0
 *  29:27           afh_rxgain   0x0
 *  26:23   bidecc_wait_offset   0x0
 *  15:06          bid_ecc_len   0x0
 *     05           bid_ecc_en   0
 *  04:01   pcm_enhmode2_slot_cnt   0x5
 *     00     reg_pcm_enhmode2   0
 * </pre>
 */

#define BT_BES_ENHPCM_CNTL_ADDR        (BT_CORE_BASE_ADDR + 0xCBC)

__STATIC_FORCEINLINE void bt_bes_enhpcm_cntl_afh_rxgain_setf(uint8_t afhrxgain)
{
    ASSERT_ERR((((uint32_t)afhrxgain << 27) & ~((uint32_t)0x38000000)) == 0);
    REG_BT_WR(BT_BES_ENHPCM_CNTL_ADDR, (REG_BT_RD(BT_BES_ENHPCM_CNTL_ADDR) & ~((uint32_t)0x38000000)) | ((uint32_t)afhrxgain << 27));
}

#define BT_CURRENTRXDESCPTR_ADDR       (BT_CORE_BASE_ADDR + 0x428)
#define BT_AFH_MONITOR_ADDR            (BT_CORE_BASE_ADDR + 0xD54)
#define IP_SLOTCLK_ADDR                (BT_CORE_BASE_ADDR + 0x100)
#define IP_ISOCNTSAMP_ADDR             (BT_CORE_BASE_ADDR + 0x9C4)

/**
 * @brief RADIOCNTL3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:30           RXRATE3CFG   0x3
 *  29:28           RXRATE2CFG   0x2
 *  27:26           RXRATE1CFG   0x1
 *  25:24           RXRATE0CFG   0x0
 *  22:20         GETRSSIDELAY   0x4
 *     18       RXSYNC_ROUTING   0
 *  17:16          RXVALID_BEH   0x0
 *  15:14           TXRATE3CFG   0x3
 *  13:12           TXRATE2CFG   0x2
 *  11:10           TXRATE1CFG   0x1
 *  09:08           TXRATE0CFG   0x0
 *  01:00          TXVALID_BEH   0x0
 * </pre>
 */
#define BLE_RADIOCNTL3_ADDR   (BT_CORE_BASE_ADDR + 0x87C)
/**
 * @brief RADIOPWRUPDN0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24       SYNC_POSITION0   0x0
 *  23:16             RXPWRUP0   0x0
 *  14:08             TXPWRDN0   0x0
 *  07:00             TXPWRUP0   0x0
 * </pre>
 */
#define BLE_RADIOPWRUPDN0_ADDR   (BT_CORE_BASE_ADDR + 0x880)
/**
 * @brief RADIOPWRUPDN1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24       SYNC_POSITION1   0x0
 *  23:16             RXPWRUP1   0x0
 *  14:08             TXPWRDN1   0x0
 *  07:00             TXPWRUP1   0x0
 * </pre>
 */
#define BLE_RADIOPWRUPDN1_ADDR   (BT_CORE_BASE_ADDR + 0x884)
/**
 * @brief RADIOPWRUPDN2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24       SYNC_POSITION2   0x0
 *  23:16             RXPWRUP2   0x0
 *  14:08             TXPWRDN2   0x0
 *  07:00             TXPWRUP2   0x0
 * </pre>
 */
#define BLE_RADIOPWRUPDN2_ADDR   (BT_CORE_BASE_ADDR + 0x888)
/**
 * @brief RADIOPWRUPDN3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  14:08             TXPWRDN3   0x0
 *  07:00             TXPWRUP3   0x0
 * </pre>
 */
#define BLE_RADIOPWRUPDN3_ADDR   (BT_CORE_BASE_ADDR + 0x88c)
/**
 * @brief RADIOTXRXTIM0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  22:16            RFRXTMDA0   0x0
 *  14:08           RXPATHDLY0   0x0
 *  06:00           TXPATHDLY0   0x0
 * </pre>
 */
#define BLE_RADIOTXRXTIM0_ADDR   (BT_CORE_BASE_ADDR + 0x890)
/**
 * @brief RADIOTXRXTIM1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  22:16            RFRXTMDA1   0x0
 *  14:08           RXPATHDLY1   0x0
 *  06:00           TXPATHDLY1   0x0
 * </pre>
 */
#define BLE_RADIOTXRXTIM1_ADDR   (BT_CORE_BASE_ADDR + 0x894)
/**
 * @brief RADIOTXRXTIM2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24      RXFLUSHPATHDLY2   0x0
 *  23:16            RFRXTMDA2   0x0
 *  15:08           RXPATHDLY2   0x0
 *  06:00           TXPATHDLY2   0x0
 * </pre>
 */
#define BLE_RADIOTXRXTIM2_ADDR   (BT_CORE_BASE_ADDR + 0x898)
/**
 * @brief RADIOTXRXTIM3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24      RXFLUSHPATHDLY3   0x0
 *  22:16            RFRXTMDA3   0x0
 *  06:00           TXPATHDLY3   0x0
 * </pre>
 */
#define BLE_RADIOTXRXTIM3_ADDR   (BT_CORE_BASE_ADDR + 0x89C)

/**
 * @brief BES_TESTMODE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00          bt_testmode   0x0
 * </pre>
 */
#define BT_BES_TESTMODE_ADDR   (BT_CORE_BASE_ADDR + 0xC00)

__STATIC_FORCEINLINE void bt_bes_testmode_set(uint32_t value)
{
    REG_BT_WR(BT_BES_TESTMODE_ADDR, value);
}
/**
 * @brief BES_CNTL4 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:29         sbc_link_sel   0x0
 *     28         sbc_type_sel   0
 *  27:24        reg_sbc_type2   0x0
 *  23:20        reg_sbc_type1   0x0
 *  19:16        reg_sbc_type0   0x0
 *     15         reg_sbc_edr2   0
 *     14         reg_sbc_edr1   0
 *     13         reg_sbc_edr0   0
 *  06:00       reg_rampdn_cnt   0x0
 * </pre>
 */
#define BT_BES_CNTL4_ADDR   (BT_CORE_BASE_ADDR + 0xC14)

__STATIC_FORCEINLINE void bt_core_cntl4_reg_rampdn_cnt_setf(uint8_t regrampdncnt)
{
    REG_BT_WR(BT_BES_CNTL4_ADDR, (REG_BT_RD(BT_BES_CNTL4_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)regrampdncnt << 0));
}
/**
 * @brief SWAGC_RX_BT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31         bt_wifi_coex   0
 *     30   bt_sniff_to_fix_en   0
 *  29:27    new_swagc_rxidx10   0x0
 *  26:24     new_swagc_rxidx9   0x0
 *  23:21     new_swagc_rxidx8   0x0
 *  20:18     new_swagc_rxidx7   0x0
 *  17:15     new_swagc_rxidx6   0x0
 *  14:12     new_swagc_rxidx5   0x0
 *  11:09     new_swagc_rxidx4   0x0
 *  08:06     new_swagc_rxidx3   0x0
 *  05:03     new_swagc_rxidx2   0x0
 *  02:00     new_swagc_rxidx1   0x0
 * </pre>
 */
#define BT_SWAGC_RX_ADDR   (BT_CORE_BASE_ADDR + 0xC38)

__STATIC_FORCEINLINE void bt_core_sniff_to_fix_en_setf(uint8_t btsnifftofixen)
{
    REG_BT_WR(BT_SWAGC_RX_ADDR, (REG_BT_RD(BT_SWAGC_RX_ADDR) & ~((uint32_t)0x40000000)) | ((uint32_t)btsnifftofixen << 30));
}

__STATIC_FORCEINLINE void bt_swagc_rx_bt_bt_wifi_coex_setf(uint8_t btwificoex)
{
    ASSERT_ERR((((uint32_t)btwificoex << 31) & ~((uint32_t)0x80000000)) == 0);
    REG_BT_WR(BT_SWAGC_RX_ADDR, (REG_BT_RD(BT_SWAGC_RX_ADDR) & ~((uint32_t)0x80000000)) | ((uint32_t)btwificoex << 31));
}

/**
 * @brief AGC_BLE_RX register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:30       dig_i2v_bypass   0x0
 *  29:27   new_swagc_rxidx10_ble   0x0
 *  26:24   new_swagc_rxidx9_ble   0x0
 *  23:21   new_swagc_rxidx8_ble   0x0
 *  20:18   new_swagc_rxidx7_ble   0x0
 *  17:15   new_swagc_rxidx6_ble   0x0
 *  14:12   new_swagc_rxidx5_ble   0x0
 *  11:09   new_swagc_rxidx4_ble   0x0
 *  08:06   new_swagc_rxidx3_ble   0x0
 *  05:03   new_swagc_rxidx2_ble   0x0
 *  02:00   new_swagc_rxidx1_ble   0x0
 * </pre>
 */
#define BT_AGC_BLE_RX_ADDR   (BT_CORE_BASE_ADDR + 0xC3C)

__STATIC_FORCEINLINE void bt_agc_ble_rx_dig_i_2v_bypass_setf(uint8_t digi2vbypass)
{
    ASSERT_ERR((((uint32_t)digi2vbypass << 30) & ~((uint32_t)0xC0000000)) == 0);
    REG_BT_WR(BT_AGC_BLE_RX_ADDR, (REG_BT_RD(BT_AGC_BLE_RX_ADDR) & ~((uint32_t)0xC0000000)) | ((uint32_t)digi2vbypass << 30));
}

/**
 * @brief HDT_4M_TXPATHDLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     23       mode_timing_en   0
 *  22:16         bt_txpwrdn4m   0x0
 *  15:07         bt_txpwrup4m   0x0
 *  06:00       bt_txpathdly4m   0x0
 * </pre>
 */
#define BT_HDT_4M_TXPATHDLY_ADDR   (BT_CORE_BASE_ADDR + 0xC60)
__STATIC_FORCEINLINE void btdrv_hdt_4m_txpathdly_pack(uint8_t modetimingen, uint8_t bttxpwrdn4m, uint8_t bttxpwrup4m, uint8_t bttxpathdly4m)
{
    ASSERT_ERR((((uint32_t)modetimingen << 23) & ~((uint32_t)0x00800000)) == 0);
    ASSERT_ERR((((uint32_t)bttxpwrdn4m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)bttxpwrup4m << 7) & ~((uint32_t)0x0000FF80)) == 0);
    ASSERT_ERR((((uint32_t)bttxpathdly4m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(BT_HDT_4M_TXPATHDLY_ADDR,  ((uint32_t)modetimingen << 23) | ((uint32_t)bttxpwrdn4m << 16) | ((uint32_t)bttxpwrup4m << 7) | ((uint32_t)bttxpathdly4m << 0));
}

/**
 * @brief HDT_4M_RXPATHDLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:16         bt_syncpos4m   0x0
 *  15:08         bt_rxpwrup4m   0x0
 *  06:00       bt_rxpathdly4m   0x0
 * </pre>
 */
#define BT_HDT_4M_RXPATHDLY_ADDR   (BT_CORE_BASE_ADDR + 0xC64)
__STATIC_FORCEINLINE void btdrv_hdt_4m_rxpathdly_pack(uint8_t btsyncpos4m, uint8_t btrxpwrup4m, uint8_t btrxpathdly4m)
{
    ASSERT_ERR((((uint32_t)btsyncpos4m << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)btrxpwrup4m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)btrxpathdly4m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(BT_HDT_4M_RXPATHDLY_ADDR,  ((uint32_t)btsyncpos4m << 16) | ((uint32_t)btrxpwrup4m << 8) | ((uint32_t)btrxpathdly4m << 0));
}


/**
 * @brief HDT_2M_TXPATHDLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  22:16         bt_txpwrdn2m   0x0
 *  15:08         bt_txpwrup2m   0x0
 *  06:00       bt_txpathdly2m   0x0
 * </pre>
 */
#define BT_HDT_2M_TXPATHDLY_ADDR   (BT_CORE_BASE_ADDR + 0xC68)
__STATIC_FORCEINLINE void btdrv_hdt_2m_txpathdly_pack(uint8_t bttxpwrdn2m, uint8_t bttxpwrup2m, uint8_t bttxpathdly2m)
{
    ASSERT_ERR((((uint32_t)bttxpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)bttxpwrup2m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)bttxpathdly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(BT_HDT_2M_TXPATHDLY_ADDR,  ((uint32_t)bttxpwrdn2m << 16) | ((uint32_t)bttxpwrup2m << 8) | ((uint32_t)bttxpathdly2m << 0));
}

/**
 * @brief HDT_2M_RXPATHDLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:16         bt_syncpos2m   0x0
 *  15:08         bt_rxpwrup2m   0x0
 *  06:00       bt_rxpathdly2m   0x0
 * </pre>
 */
#define BT_HDT_2M_RXPATHDLY_ADDR   (BT_CORE_BASE_ADDR + 0xC6C)
__STATIC_FORCEINLINE void btdrv_hdt_2m_rxpathdly_pack(uint8_t btsyncpos2m, uint8_t btrxpwrup2m, uint8_t btrxpathdly2m)
{
    ASSERT_ERR((((uint32_t)btsyncpos2m << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)btrxpwrup2m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)btrxpathdly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(BT_HDT_2M_RXPATHDLY_ADDR,  ((uint32_t)btsyncpos2m << 16) | ((uint32_t)btrxpwrup2m << 8) | ((uint32_t)btrxpathdly2m << 0));
}
/**
 * @brief BES_CNTL15 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     30         reg_relay_en   0
 *  29:22        reg_cnt_relay   0x0
 *  19:10               rf_spi   0x0
 *  08          reg_rfspi_mask
 *  07:04     reg_radd_cnt_rec   0x0
 *  03:00     reg_wadd_cnt_rec   0x0
 * </pre>
 */
#define BT_BES_CNTL15_ADDR   (BT_CORE_BASE_ADDR + 0xD04)

__STATIC_FORCEINLINE void bt_bes_cntl_15_reg_rfspi_mask_setf(uint8_t mask)
{
    ASSERT_ERR((((uint32_t)mask << 8) & ~((uint32_t)0x00000100)) == 0);
    REG_BT_WR(BT_BES_CNTL15_ADDR, (REG_BT_RD(BT_BES_CNTL15_ADDR) & ~((uint32_t)0x00000100)) | ((uint32_t)mask << 8));
}
/**
 * @brief MTK_MHDT_0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     30   reg_trigger_irq_en   0
 *     28   reg_soft_rst_irq_en   0
 *     26   reg_mhdt_ble_fa_dsb   0
 *     25      reg_mhdt_fa_dsb   0
 *  24:23       ble_txrate4cfg   0x0
 *  22:16    reg_ble_txpathdly   0x0
 *  15:08    reg_ble_txpwrup4m   0x0
 *  06:00      reg_ble_pwrdn4m   0x0
 * </pre>
 */
#define BLE_MTK_MHDT_0_ADDR   (BT_CORE_BASE_ADDR + 0xD78)
__STATIC_FORCEINLINE void ble_mtk_mhdt_0_pack(uint8_t trigirqen, uint8_t micerrlendsb, uint8_t softrstirqen, uint8_t micpktlensel, uint8_t mhdtblefadsb, uint8_t mhdtfadsb, uint8_t txrate4cfg, uint8_t bletxpathdly4m, uint8_t bletxpwrup4m, uint8_t bletxpwrdn4m)
{
    ASSERT_ERR((((uint32_t)trigirqen << 30) & ~((uint32_t)0x40000000)) == 0);
    ASSERT_ERR((((uint32_t)micerrlendsb << 29) & ~((uint32_t)0x20000000)) == 0);
    ASSERT_ERR((((uint32_t)softrstirqen << 28) & ~((uint32_t)0x10000000)) == 0);
    ASSERT_ERR((((uint32_t)micpktlensel << 27) & ~((uint32_t)0x08000000)) == 0);
    ASSERT_ERR((((uint32_t)mhdtblefadsb << 26) & ~((uint32_t)0x04000000)) == 0);
    ASSERT_ERR((((uint32_t)mhdtfadsb << 25) & ~((uint32_t)0x02000000)) == 0);
    ASSERT_ERR((((uint32_t)txrate4cfg << 23) & ~((uint32_t)0x01800000)) == 0);
    ASSERT_ERR((((uint32_t)bletxpathdly4m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)bletxpwrup4m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)bletxpwrdn4m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(BLE_MTK_MHDT_0_ADDR,  ((uint32_t)trigirqen << 30) | ((uint32_t)micerrlendsb << 29) | ((uint32_t)softrstirqen << 28) | ((uint32_t)micpktlensel << 27) | ((uint32_t)mhdtblefadsb << 26) | ((uint32_t)mhdtfadsb << 25) | ((uint32_t)txrate4cfg << 23) | ((uint32_t)bletxpathdly4m << 16) | ((uint32_t)bletxpwrup4m << 8) | ((uint32_t)bletxpwrdn4m << 0));
}

__STATIC_FORCEINLINE void ble_mtk_mhdt_0_pack_mic_pktlen_setf(uint8_t enable)
{
    ASSERT_ERR((((uint32_t)enable << 27) & ~((uint32_t)0x8000000)) == 0);
    REG_BT_WR(BLE_MTK_MHDT_0_ADDR, (REG_BT_RD(BLE_MTK_MHDT_0_ADDR) & ~((uint32_t)0x8000000)) | ((uint32_t)enable << 27));
}


/**
 * @brief MTK_HDTBW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  25:24         ble_rate4cfg   0x0
 *  23:16   eg_ble_rxpathdelay4m   0x0
 *  15:08    reg_ble_rxpwrup4m   0x0
 *  07:00   reg_ble_sync_position4m   0x0
 * </pre>
 */
#define BLE_MTK_HDTBW_ADDR   (BT_CORE_BASE_ADDR + 0xD7C)
__STATIC_FORCEINLINE void ble_mtk_hdtbw_pack(uint8_t blerate4cfg, uint8_t egblerxpathdelay4m, uint8_t regblerxpwrup4m, uint8_t regblesyncposition4m)
{
    ASSERT_ERR((((uint32_t)blerate4cfg << 24) & ~((uint32_t)0x03000000)) == 0);
    ASSERT_ERR((((uint32_t)egblerxpathdelay4m << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)regblerxpwrup4m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)regblesyncposition4m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(BLE_MTK_HDTBW_ADDR,  ((uint32_t)blerate4cfg << 24) | ((uint32_t)egblerxpathdelay4m << 16) | ((uint32_t)regblerxpwrup4m << 8) | ((uint32_t)regblesyncposition4m << 0));
}

/**
 * @brief BES_CNTL_190 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31    reg_bt_active_sel   0
 *     30   reg_bt_active_mask   0
 *     29     reg_bt_prio_mask   0
 *  28:21   reg_iot_preabt_time   0x0
 *     20   reg_ltaddr_err_dsb   0
 *     19     reg_fec_error_en   0
 *  18:14    reg_fec_error_thr   0x0
 *     13   reg_txrxtst_enhanced_type_en   0
 *  12:08   reg_txrxtst_enhanced_type   0x0
 *  07:04   reg_ble_txadvance_time   0x0
 *  03:00   reg_bt_txadvance_time   0x0
 * </pre>
 */
#define BT_BES_CNTL_190_ADDR   (BT_CORE_BASE_ADDR + 0xD90)

__STATIC_FORCEINLINE void bt_bes_cntl_190_reg_fec_error_en_setf(uint8_t regfecerroren)
{
    ASSERT_ERR((((uint32_t)regfecerroren << 19) & ~((uint32_t)0x00080000)) == 0);
    REG_BT_WR(BT_BES_CNTL_190_ADDR, (REG_BT_RD(BT_BES_CNTL_190_ADDR) & ~((uint32_t)0x00080000)) | ((uint32_t)regfecerroren << 19));
}

__STATIC_FORCEINLINE void bt_bes_cntl_190_reg_fec_error_thr_setf(uint8_t regfecerrorthr)
{
    ASSERT_ERR((((uint32_t)regfecerrorthr << 14) & ~((uint32_t)0x0007C000)) == 0);
    REG_BT_WR(BT_BES_CNTL_190_ADDR, (REG_BT_RD(BT_BES_CNTL_190_ADDR) & ~((uint32_t)0x0007C000)) | ((uint32_t)regfecerrorthr << 14));
}


/**
 * @brief ISOCNT_FREERUN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              iso_cnt   0x0
 * </pre>
 */
#define BT_ISOCNT_FREERUN_ADDR   (BT_CORE_BASE_ADDR + 0xE78)

__STATIC_FORCEINLINE uint32_t bt_isocnt_freerun_get(void)
{
    return REG_BT_RD(BT_ISOCNT_FREERUN_ADDR);
}

/**
 * @brief AFH_MONITOR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24              win_num   0x0
 *  22:16          win_spacing   0x0
 *  14:08             win_size   0x0
 *  03:00          bt_prio_thd   0x0
 * </pre>
 */
//#define BT_AFH_MONITOR_ADDR   0xD0220D54
#define BT_AFH_MONITOR_OFFSET 0x00000154
#define BT_AFH_MONITOR_INDEX  0x00000055
#define BT_AFH_MONITOR_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t bt_afh_monitor_get(void)
{
    return REG_BT_RD(BT_AFH_MONITOR_ADDR);
}

__STATIC_FORCEINLINE void bt_afh_monitor_set(uint32_t value)
{
    REG_BT_WR(BT_AFH_MONITOR_ADDR, value);
}

// field definitions
#define BT_WIN_NUM_MASK       ((uint32_t)0x3F000000)
#define BT_WIN_NUM_LSB        24
#define BT_WIN_NUM_WIDTH      ((uint32_t)0x00000006)
#define BT_WIN_SPACING_MASK   ((uint32_t)0x007F0000)
#define BT_WIN_SPACING_LSB    16
#define BT_WIN_SPACING_WIDTH  ((uint32_t)0x00000007)
#define BT_WIN_SIZE_MASK      ((uint32_t)0x00007F00)
#define BT_WIN_SIZE_LSB       8
#define BT_WIN_SIZE_WIDTH     ((uint32_t)0x00000007)
#define BT_BT_PRIO_THD_MASK   ((uint32_t)0x0000000F)
#define BT_BT_PRIO_THD_LSB    0
#define BT_BT_PRIO_THD_WIDTH  ((uint32_t)0x00000004)

#define BT_WIN_NUM_RST        0x0
#define BT_WIN_SPACING_RST    0x0
#define BT_WIN_SIZE_RST       0x0
#define BT_BT_PRIO_THD_RST    0x0

__STATIC_FORCEINLINE void bt_afh_monitor_pack(uint8_t winnum, uint8_t winspacing, uint8_t winsize, uint8_t btpriothd)
{
    ASSERT_ERR((((uint32_t)winnum << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)winspacing << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)winsize << 8) & ~((uint32_t)0x00007F00)) == 0);
    ASSERT_ERR((((uint32_t)btpriothd << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_BT_WR(BT_AFH_MONITOR_ADDR,  ((uint32_t)winnum << 24) | ((uint32_t)winspacing << 16) | ((uint32_t)winsize << 8) | ((uint32_t)btpriothd << 0));
}

__STATIC_FORCEINLINE void bt_afh_monitor_unpack(uint8_t* winnum, uint8_t* winspacing, uint8_t* winsize, uint8_t* btpriothd)
{
    uint32_t localVal = REG_BT_RD(BT_AFH_MONITOR_ADDR);

    *winnum = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *winspacing = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *winsize = (localVal & ((uint32_t)0x00007F00)) >> 8;
    *btpriothd = (localVal & ((uint32_t)0x0000000F)) >> 0;
}

__STATIC_FORCEINLINE uint8_t bt_afh_monitor_win_num_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_AFH_MONITOR_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__STATIC_FORCEINLINE void bt_afh_monitor_win_num_setf(uint8_t winnum)
{
    ASSERT_ERR((((uint32_t)winnum << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(BT_AFH_MONITOR_ADDR, (REG_BT_RD(BT_AFH_MONITOR_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)winnum << 24));
}

__STATIC_FORCEINLINE uint8_t bt_afh_monitor_win_spacing_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_AFH_MONITOR_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__STATIC_FORCEINLINE void bt_afh_monitor_win_spacing_setf(uint8_t winspacing)
{
    ASSERT_ERR((((uint32_t)winspacing << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(BT_AFH_MONITOR_ADDR, (REG_BT_RD(BT_AFH_MONITOR_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)winspacing << 16));
}

__STATIC_FORCEINLINE uint8_t bt_afh_monitor_win_size_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_AFH_MONITOR_ADDR);
    return ((localVal & ((uint32_t)0x00007F00)) >> 8);
}

__STATIC_FORCEINLINE void bt_afh_monitor_win_size_setf(uint8_t winsize)
{
    ASSERT_ERR((((uint32_t)winsize << 8) & ~((uint32_t)0x00007F00)) == 0);
    REG_BT_WR(BT_AFH_MONITOR_ADDR, (REG_BT_RD(BT_AFH_MONITOR_ADDR) & ~((uint32_t)0x00007F00)) | ((uint32_t)winsize << 8));
}

__STATIC_FORCEINLINE uint8_t bt_afh_monitor_bt_prio_thd_getf(void)
{
    uint32_t localVal = REG_BT_RD(BT_AFH_MONITOR_ADDR);
    return ((localVal & ((uint32_t)0x0000000F)) >> 0);
}

__STATIC_FORCEINLINE void bt_afh_monitor_bt_prio_thd_setf(uint8_t btpriothd)
{
    ASSERT_ERR((((uint32_t)btpriothd << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_BT_WR(BT_AFH_MONITOR_ADDR, (REG_BT_RD(BT_AFH_MONITOR_ADDR) & ~((uint32_t)0x0000000F)) | ((uint32_t)btpriothd << 0));
}


/**
 * @brief BT_SYSTEM_CLK_MODE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     18   reg_setreg_hclk_mode   0
 * </pre>
 */
#define CMU_BT_SYSTEM_CLK_MODE_ADDR   (CFG_CMU_BASE_ADDR + 0x8)
__INLINE void cmu_reg_setreg_hclk_mode_setf(uint8_t regsetreghclkmode)
{
    ASSERT_ERR((((uint32_t)regsetreghclkmode << 18) & ~((uint32_t)0x00040000)) == 0);
    REG_PL_WR(CMU_BT_SYSTEM_CLK_MODE_ADDR, (uint32_t)regsetreghclkmode << 18);
}


/**
 * @brief BT_SYSTEM_CLK_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     18   reg_setreg_hclk_en   0
 *     15         HCLK_MONITOR   0
 *     03         PCLK_RFREGWR   0
 * </pre>
 */
//#define CMU_BT_SYSTEM_CLK_EN_ADDR   0xD0330000
__INLINE void cmu_reg_setreg_hclk_en_setf(uint8_t regsetreghclken)
{
    ASSERT_ERR((((uint32_t)regsetreghclken << 18) & ~((uint32_t)0x00040000)) == 0);
    REG_PL_WR(CMU_BT_SYSTEM_CLK_EN_ADDR, (REG_PL_RD(CMU_BT_SYSTEM_CLK_EN_ADDR) & ~((uint32_t)0x00040000)) | ((uint32_t)regsetreghclken << 18));
}

/**
 * @brief NOSYNC_AFH_CFG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  28:26   reg_nosync_afh_gain   0x0
 *  25:20   reg_nosync_afh_rxwin_num   0x0
 *  19:13   reg_nosync_afh_wait_timer   0x0
 *  12:06   reg_nosync_afh_timer   0x0
 *     05       rxfreq_trig_en   0
 *     04       txfreq_trig_en   0
 *  03:02          rx_trig_cnt   0x0
 *  01:00          tx_trig_cnt   0x0
 * </pre>
 */
#define BES_NOSYNC_AFH_CFG_ADDR   (BT_CORE_BASE_ADDR + 0x1478)
__INLINE void bes_nosync_afh_cfg_rx_trig_cnt_setf(uint8_t rxtrigcnt)
{
    ASSERT_ERR((((uint32_t)rxtrigcnt << 2) & ~((uint32_t)0x0000000C)) == 0);
    REG_PL_WR(BES_NOSYNC_AFH_CFG_ADDR, (REG_PL_RD(BES_NOSYNC_AFH_CFG_ADDR) & ~((uint32_t)0x0000000C)) | ((uint32_t)rxtrigcnt << 2));
}

__INLINE void bes_nosync_afh_cfg_tx_trig_cnt_setf(uint8_t txtrigcnt)
{
    ASSERT_ERR((((uint32_t)txtrigcnt << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_PL_WR(BES_NOSYNC_AFH_CFG_ADDR, (REG_PL_RD(BES_NOSYNC_AFH_CFG_ADDR) & ~((uint32_t)0x00000003)) | ((uint32_t)txtrigcnt << 0));
}

__INLINE void bes_nosync_afh_cfg_rxfreq_trig_en_setf(uint8_t rxfreqtrigen)
{
    ASSERT_ERR((((uint32_t)rxfreqtrigen << 5) & ~((uint32_t)0x00000020)) == 0);
    REG_PL_WR(BES_NOSYNC_AFH_CFG_ADDR, (REG_PL_RD(BES_NOSYNC_AFH_CFG_ADDR) & ~((uint32_t)0x00000020)) | ((uint32_t)rxfreqtrigen << 5));
}

__INLINE void bes_nosync_afh_cfg_txfreq_trig_en_setf(uint8_t txfreqtrigen)
{
    ASSERT_ERR((((uint32_t)txfreqtrigen << 4) & ~((uint32_t)0x00000010)) == 0);
    REG_PL_WR(BES_NOSYNC_AFH_CFG_ADDR, (REG_PL_RD(BES_NOSYNC_AFH_CFG_ADDR) & ~((uint32_t)0x00000010)) | ((uint32_t)txfreqtrigen << 4));
}

/**
 * @brief EDRCNTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     16     TXRATE_SWINSTANT   0
 *     15             EDRBCAST   0
 *     13              RX_SWAP   0
 *     12              TX_SWAP   0
 *  10:08      GUARD_BAND_TIME   0x5
 *     07           RXGUARDDSB   0
 *     06    GB_TXQUAL_GEN_DSB   0
 *  05:00        RXGRD_TIMEOUT   0x12
 * </pre>
 */
#define BT_EDRCNTL_ADDR   (BT_CORE_BASE_ADDR + 0x534)
#define BT_RXGRD_TIMEOUT_MASK       ((uint32_t)0x0000003F)
#define BT_RXGRD_TIMEOUT_LSB        0
static __INLINE void bt_edrcntl_rxgrd_timeout_setf(uint8_t rxgrdtimeout)
{
    ASSERT_ERR((((uint32_t)rxgrdtimeout << 0) & ~((uint32_t)0x0000003F)) == 0);
    REG_BT_WR(BT_EDRCNTL_ADDR, (REG_BT_RD(BT_EDRCNTL_ADDR) & ~((uint32_t)0x0000003F)) | ((uint32_t)rxgrdtimeout << 0));
}

/**
 * @brief BES_TESTMODE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00          bt_testmode   0x0
 * </pre>
 */
#define BT_BES_TESTMODE_ADDR   (BT_CORE_BASE_ADDR + 0xC00)

/**
 * @brief BES_CNTL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31    reg_ecc_dsb_sniff   0
 *     30       reg_ecc_dir_dr   0
 *     29          reg_ecc_dir   0
 *     28    reg_hwspi_mask_fa   0
 *     27   reg_setreg_rxneg_en   0
 *     26   reg_setreg_txneg_en   0
 *     25   reg_setreg_rxpos_en   0
 *     24   reg_setreg_txpos_en   0
 *     23      reg_wide_afh_en   0
 *     22   reg_rxgain_index_dr   0
 *     21   reg_txpwr_index_dr   0
 *     20      reg_txarqn_mask   0
 *     19     reg_dp_right_sel   0
 *     18   reg_testloop_patch_en   0
 *     17          reg_bw2m_dr   0
 *     16             reg_bw2m   0
 *  15:12     reg_rxgain_index   0x0
 *  11:08      reg_txpwr_index   0x0
 *  05:00   bt_testmode_ramptime   0x0
 * </pre>
 */
#define BT_BES_CNTL0_ADDR   (BT_CORE_BASE_ADDR + 0xC04)

__INLINE void bt_bes_cntl0_reg_hwspi_mask_fa_setf(uint8_t reghwspimaskfa)
{
    ASSERT_ERR((((uint32_t)reghwspimaskfa << 28) & ~((uint32_t)0x10000000)) == 0);
    REG_PL_WR(BT_BES_CNTL0_ADDR, (REG_PL_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x10000000)) | ((uint32_t)reghwspimaskfa << 28));
}

__INLINE void bt_bes_cntl0_reg_setreg_rxneg_en_setf(uint8_t regsetregrxnegen)
{
    ASSERT_ERR((((uint32_t)regsetregrxnegen << 27) & ~((uint32_t)0x08000000)) == 0);
    REG_PL_WR(BT_BES_CNTL0_ADDR, (REG_PL_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x08000000)) | ((uint32_t)regsetregrxnegen << 27));
}

__INLINE void bt_bes_cntl0_reg_setreg_txneg_en_setf(uint8_t regsetregtxnegen)
{
    ASSERT_ERR((((uint32_t)regsetregtxnegen << 26) & ~((uint32_t)0x04000000)) == 0);
    REG_PL_WR(BT_BES_CNTL0_ADDR, (REG_PL_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x04000000)) | ((uint32_t)regsetregtxnegen << 26));
}

__INLINE void bt_bes_cntl0_reg_txpwr_index_setf(uint8_t regtxpwrindex)
{
    ASSERT_ERR((((uint32_t)regtxpwrindex << 8) & ~((uint32_t)0x00000F00)) == 0);
    REG_PL_WR(BT_BES_CNTL0_ADDR, (REG_PL_RD(BT_BES_CNTL0_ADDR) & ~((uint32_t)0x00000F00)) | ((uint32_t)regtxpwrindex << 8));
}

/**
 * @brief AON_INF_CNTL13 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00    rx_trig_9_12_addr   0x0
 * </pre>
 */
#define BT_AON_INF_CNTL13_ADDR   (BT_CORE_BASE_ADDR + 0xCA8)
__INLINE void bt_aon_inf_cntl13_rx_trig__9__12_addr_setf(uint32_t rxtrig912addr)
{
    ASSERT_ERR((((uint32_t)rxtrig912addr << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BT_AON_INF_CNTL13_ADDR, (uint32_t)rxtrig912addr << 0);
}

/**
 * @brief AON_INF_CNLT16 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       rx_trig_9_data   0x0
 * </pre>
 */
#define BT_AON_INF_CNLT16_ADDR   (BT_CORE_BASE_ADDR + 0xCB4)
__INLINE void bt_aon_inf_cnlt16_rx_trig__9_data_setf(uint32_t rxtrig9data)
{
    ASSERT_ERR((((uint32_t)rxtrig9data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BT_AON_INF_CNLT16_ADDR, (uint32_t)rxtrig9data << 0);
}

/**
 * @brief AON_INF_CNLT17 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       rx_trig12_data   0x0
 * </pre>
 */
#define BT_AON_INF_CNLT17_ADDR   (BT_CORE_BASE_ADDR + 0xCB8)
__INLINE void bt_aon_inf_cnlt17_rx_trig_12_data_setf(uint32_t rxtrig12data)
{
    ASSERT_ERR((((uint32_t)rxtrig12data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BT_AON_INF_CNLT17_ADDR, (uint32_t)rxtrig12data << 0);
}

/**
 * @brief AON_INF_CNTL2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   rx_trig_10_13_addr   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL2_ADDR   (BT_CORE_BASE_ADDR + 0x1450)
__INLINE void bes_aon_inf_cntl2_rx_trig__10__13_addr_setf(uint32_t rxtrig1013addr)
{
    ASSERT_ERR((((uint32_t)rxtrig1013addr << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL2_ADDR, (uint32_t)rxtrig1013addr << 0);
}

/**
 * @brief AON_INF_CNTL8 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       rx_trig10_data   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL8_ADDR   (BT_CORE_BASE_ADDR + 0x1468)
__INLINE void bes_aon_inf_cntl8_rx_trig_10_data_setf(uint32_t rxtrig10data)
{
    ASSERT_ERR((((uint32_t)rxtrig10data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL8_ADDR, (uint32_t)rxtrig10data << 0);
}

/**
 * @brief AON_INF_CNTL10 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       rx_trig13_data   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL10_ADDR   (BT_CORE_BASE_ADDR + 0x1470)
__INLINE void bes_aon_inf_cntl10_rx_trig_13_data_setf(uint32_t rxtrig13data)
{
    ASSERT_ERR((((uint32_t)rxtrig13data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL10_ADDR, (uint32_t)rxtrig13data << 0);
}

/**
 * @brief AON_SPI_CNTL3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   rx_trig_11_14_addr   0x0
 * </pre>
 */
#define BES_AON_SPI_CNTL3_ADDR   (BT_CORE_BASE_ADDR + 0x1454)
__INLINE void bes_aon_spi_cntl3_rx_trig__11__14_addr_setf(uint32_t rxtrig1114addr)
{
    ASSERT_ERR((((uint32_t)rxtrig1114addr << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_SPI_CNTL3_ADDR, (uint32_t)rxtrig1114addr << 0);
}


/**
 * @brief AON_INF_CNTL9 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       rx_trig11_data   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL9_ADDR   (BT_CORE_BASE_ADDR + 0x146C)
__INLINE void bes_aon_inf_cntl9_rx_trig_11_data_setf(uint32_t rxtrig11data)
{
    ASSERT_ERR((((uint32_t)rxtrig11data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL9_ADDR, (uint32_t)rxtrig11data << 0);
}

/**
 * @brief AON_INF_CNTL11 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       rx_trig14_data   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL11_ADDR   (BT_CORE_BASE_ADDR + 0x1474)
__INLINE void bes_aon_inf_cntl11_rx_trig_14_data_setf(uint32_t rxtrig14data)
{
    ASSERT_ERR((((uint32_t)rxtrig14data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL11_ADDR, (uint32_t)rxtrig14data << 0);
}

/**
 * @brief AON_INF_CNTL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00     tx_trig_3_6_addr   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL0_ADDR   0xD0221448
__INLINE void bes_aon_inf_cntl0_tx_trig__3__6_addr_setf(uint32_t txtrig36addr)
{
    ASSERT_ERR((((uint32_t)txtrig36addr << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL0_ADDR, (uint32_t)txtrig36addr << 0);
}

/**
 * @brief AON_INF_CNTL4 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00         tx_pos3_data   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL4_ADDR   0xD0221458
__INLINE void bes_aon_inf_cntl4_tx_pos_3_data_setf(uint32_t txpos3data)
{
    ASSERT_ERR((((uint32_t)txpos3data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL4_ADDR, (uint32_t)txpos3data << 0);
}

/**
 * @brief AON_INF_CNTL6 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00        tx_trig6_data   0x0
 * </pre>
 */
#define BES_AON_INF_CNTL6_ADDR   0xD0221460
__INLINE void bes_aon_inf_cntl6_tx_trig_6_data_setf(uint32_t txtrig6data)
{
    ASSERT_ERR((((uint32_t)txtrig6data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BES_AON_INF_CNTL6_ADDR, (uint32_t)txtrig6data << 0);
}

/**
 * @brief AON_INF_CNTL12 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00     tx_trig_2_5_addr   0x0
 * </pre>
 */
#define BT_AON_INF_CNTL12_ADDR   (BT_CORE_BASE_ADDR + 0xCA4)
__INLINE void bt_aon_inf_cntl12_tx_trig__2__5_addr_setf(uint32_t txtrig25addr)
{
    ASSERT_ERR((((uint32_t)txtrig25addr << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BT_AON_INF_CNTL12_ADDR, (uint32_t)txtrig25addr << 0);
}

/**
 * @brief AON_INF_CNTL14 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       tx_trig_2_data   0x0
 * </pre>
 */
#define BT_AON_INF_CNTL14_ADDR   (BT_CORE_BASE_ADDR + 0xCAC)
__INLINE void bt_aon_inf_cntl14_tx_trig__2_data_setf(uint32_t txtrig2data)
{
    ASSERT_ERR((((uint32_t)txtrig2data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BT_AON_INF_CNTL14_ADDR, (uint32_t)txtrig2data << 0);
}

/**
 * @brief AON_INF_CNTL15 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00       tx_trig_5_data   0x0
 * </pre>
 */
#define BT_AON_INF_CNTL15_ADDR   (BT_CORE_BASE_ADDR + 0xCB0)
__INLINE void bt_aon_inf_cntl15_tx_trig__5_data_setf(uint32_t txtrig5data)
{
    ASSERT_ERR((((uint32_t)txtrig5data << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_PL_WR(BT_AON_INF_CNTL15_ADDR, (uint32_t)txtrig5data << 0);
}

/**
 * @brief BES_CNTL10 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:26   reg_sync_update_time   0x0
 *     25   reg_guard_update_en   0
 *     24         time_irq_msk   0
 *     23          time_irq_en   0
 *  22:20    time_irq_interval   0x0
 *  19:00   reg_fa_to_packet_type   0x0
 * </pre>
 */
#define BT_BES_CNTL10_ADDR   (BT_CORE_BASE_ADDR + 0xC2C)
__INLINE void bt_bes_cntl10_reg_sync_update_time_setf(uint8_t regsyncupdatetime)
{
    ASSERT_ERR((((uint32_t)regsyncupdatetime << 26) & ~((uint32_t)0xFC000000)) == 0);
    REG_PL_WR(BT_BES_CNTL10_ADDR, (REG_PL_RD(BT_BES_CNTL10_ADDR) & ~((uint32_t)0xFC000000)) | ((uint32_t)regsyncupdatetime << 26));
}

/*
 * @brief MODE0TXPWR1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0TXPWRDN1M_FINE   0x0
 *  22:16       MODE0TXPWRDN1M   0x0
 *  13:08   MODE0TXPWRUP1M_FINE   0x0
 *  07:00       MODE0TXPWRUP1M   0x0
 * </pre>
 */
#define CHSD_MODE0TXPWR1M_ADDR   0xD022181C
#define CHSD_MODE0TXPWR1M_OFFSET 0x0000001C
#define CHSD_MODE0TXPWR1M_INDEX  0x00000007
#define CHSD_MODE0TXPWR1M_RESET  0x00000000

__INLINE uint32_t chsd_mode0txpwr1m_get(void)
{
    return REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR);
}

__INLINE void chsd_mode0txpwr1m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0TXPWR1M_ADDR, value);
}

// field definitions
#define CHSD_MODE0TXPWRDN1M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0TXPWRDN1M_FINE_LSB    24
#define CHSD_MODE0TXPWRDN1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXPWRDN1M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0TXPWRDN1M_LSB         16
#define CHSD_MODE0TXPWRDN1M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0TXPWRUP1M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0TXPWRUP1M_FINE_LSB    8
#define CHSD_MODE0TXPWRUP1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXPWRUP1M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE0TXPWRUP1M_LSB         0
#define CHSD_MODE0TXPWRUP1M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE0TXPWRDN1M_FINE_RST    0x0
#define CHSD_MODE0TXPWRDN1M_RST         0x0
#define CHSD_MODE0TXPWRUP1M_FINE_RST    0x0
#define CHSD_MODE0TXPWRUP1M_RST         0x0

__INLINE void chsd_mode0txpwr1m_pack(uint8_t mode0txpwrdn1mfine, uint8_t mode0txpwrdn1m, uint8_t mode0txpwrup1mfine, uint8_t mode0txpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode0txpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0txpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR1M_ADDR,  ((uint32_t)mode0txpwrdn1mfine << 24) | ((uint32_t)mode0txpwrdn1m << 16) | ((uint32_t)mode0txpwrup1mfine << 8) | ((uint32_t)mode0txpwrup1m << 0));
}

__INLINE void chsd_mode0txpwr1m_unpack(uint8_t* mode0txpwrdn1mfine, uint8_t* mode0txpwrdn1m, uint8_t* mode0txpwrup1mfine, uint8_t* mode0txpwrup1m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR);

    *mode0txpwrdn1mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0txpwrdn1m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0txpwrup1mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0txpwrup1m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode0txpwr1m_mode0txpwrdn1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0txpwr1m_mode0txpwrdn1m_fine_setf(uint8_t mode0txpwrdn1mfine)
{
    ASSERT_ERR((((uint32_t)mode0txpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0txpwrdn1mfine << 24));
}

__INLINE uint8_t chsd_mode0txpwr1m_mode0txpwrdn1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0txpwr1m_mode0txpwrdn1m_setf(uint8_t mode0txpwrdn1m)
{
    ASSERT_ERR((((uint32_t)mode0txpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0txpwrdn1m << 16));
}

__INLINE uint8_t chsd_mode0txpwr1m_mode0txpwrup1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0txpwr1m_mode0txpwrup1m_fine_setf(uint8_t mode0txpwrup1mfine)
{
    ASSERT_ERR((((uint32_t)mode0txpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0txpwrup1mfine << 8));
}

__INLINE uint8_t chsd_mode0txpwr1m_mode0txpwrup1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode0txpwr1m_mode0txpwrup1m_setf(uint8_t mode0txpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode0txpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR1M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode0txpwrup1m << 0));
}

/**
 * @brief MODE0RXPWR1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0RXPWRDN1M_FINE   0x0
 *  22:16       MODE0RXPWRDN1M   0x0
 *  13:08   MODE0RXPWRUP1M_FINE   0x0
 *  07:00       MODE0RXPWRUP1M   0x0
 * </pre>
 */
#define CHSD_MODE0RXPWR1M_ADDR   0xD0221820
#define CHSD_MODE0RXPWR1M_OFFSET 0x00000020
#define CHSD_MODE0RXPWR1M_INDEX  0x00000008
#define CHSD_MODE0RXPWR1M_RESET  0x00000000

__INLINE uint32_t chsd_mode0rxpwr1m_get(void)
{
    return REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR);
}

__INLINE void chsd_mode0rxpwr1m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0RXPWR1M_ADDR, value);
}

// field definitions
#define CHSD_MODE0RXPWRDN1M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0RXPWRDN1M_FINE_LSB    24
#define CHSD_MODE0RXPWRDN1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXPWRDN1M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0RXPWRDN1M_LSB         16
#define CHSD_MODE0RXPWRDN1M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0RXPWRUP1M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0RXPWRUP1M_FINE_LSB    8
#define CHSD_MODE0RXPWRUP1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXPWRUP1M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE0RXPWRUP1M_LSB         0
#define CHSD_MODE0RXPWRUP1M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE0RXPWRDN1M_FINE_RST    0x0
#define CHSD_MODE0RXPWRDN1M_RST         0x0
#define CHSD_MODE0RXPWRUP1M_FINE_RST    0x0
#define CHSD_MODE0RXPWRUP1M_RST         0x0

__INLINE void chsd_mode0rxpwr1m_pack(uint8_t mode0rxpwrdn1mfine, uint8_t mode0rxpwrdn1m, uint8_t mode0rxpwrup1mfine, uint8_t mode0rxpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR1M_ADDR,  ((uint32_t)mode0rxpwrdn1mfine << 24) | ((uint32_t)mode0rxpwrdn1m << 16) | ((uint32_t)mode0rxpwrup1mfine << 8) | ((uint32_t)mode0rxpwrup1m << 0));
}

__INLINE void chsd_mode0rxpwr1m_unpack(uint8_t* mode0rxpwrdn1mfine, uint8_t* mode0rxpwrdn1m, uint8_t* mode0rxpwrup1mfine, uint8_t* mode0rxpwrup1m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR);

    *mode0rxpwrdn1mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0rxpwrdn1m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0rxpwrup1mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0rxpwrup1m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode0rxpwr1m_mode0rxpwrdn1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0rxpwr1m_mode0rxpwrdn1m_fine_setf(uint8_t mode0rxpwrdn1mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0rxpwrdn1mfine << 24));
}

__INLINE uint8_t chsd_mode0rxpwr1m_mode0rxpwrdn1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0rxpwr1m_mode0rxpwrdn1m_setf(uint8_t mode0rxpwrdn1m)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0rxpwrdn1m << 16));
}

__INLINE uint8_t chsd_mode0rxpwr1m_mode0rxpwrup1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0rxpwr1m_mode0rxpwrup1m_fine_setf(uint8_t mode0rxpwrup1mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0rxpwrup1mfine << 8));
}

__INLINE uint8_t chsd_mode0rxpwr1m_mode0rxpwrup1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode0rxpwr1m_mode0rxpwrup1m_setf(uint8_t mode0rxpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR1M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode0rxpwrup1m << 0));
}

/**
 * @brief MODE0CSSYNCDLY1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0RXCSSYNCDLY1M_FINE   0x0
 *  22:16   MODE0RXCSSYNCDLY1M   0x0
 *  13:08   MODE0TXCSSYNCDLY1M_FINE   0x0
 *  06:00   MODE0TXCSSYNCDLY1M   0x0
 * </pre>
 */
#define CHSD_MODE0CSSYNCDLY1M_ADDR   0xD0221824
#define CHSD_MODE0CSSYNCDLY1M_OFFSET 0x00000024
#define CHSD_MODE0CSSYNCDLY1M_INDEX  0x00000009
#define CHSD_MODE0CSSYNCDLY1M_RESET  0x00000000

__INLINE uint32_t chsd_mode0cssyncdly1m_get(void)
{
    return REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR);
}

__INLINE void chsd_mode0cssyncdly1m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0CSSYNCDLY1M_ADDR, value);
}

// field definitions
#define CHSD_MODE0RXCSSYNCDLY1M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0RXCSSYNCDLY1M_FINE_LSB    24
#define CHSD_MODE0RXCSSYNCDLY1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXCSSYNCDLY1M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0RXCSSYNCDLY1M_LSB         16
#define CHSD_MODE0RXCSSYNCDLY1M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0TXCSSYNCDLY1M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0TXCSSYNCDLY1M_FINE_LSB    8
#define CHSD_MODE0TXCSSYNCDLY1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXCSSYNCDLY1M_MASK        ((uint32_t)0x0000007F)
#define CHSD_MODE0TXCSSYNCDLY1M_LSB         0
#define CHSD_MODE0TXCSSYNCDLY1M_WIDTH       ((uint32_t)0x00000007)

#define CHSD_MODE0RXCSSYNCDLY1M_FINE_RST    0x0
#define CHSD_MODE0RXCSSYNCDLY1M_RST         0x0
#define CHSD_MODE0TXCSSYNCDLY1M_FINE_RST    0x0
#define CHSD_MODE0TXCSSYNCDLY1M_RST         0x0

__INLINE void chsd_mode0cssyncdly1m_pack(uint8_t mode0rxcssyncdly1mfine, uint8_t mode0rxcssyncdly1m, uint8_t mode0txcssyncdly1mfine, uint8_t mode0txcssyncdly1m)
{
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txcssyncdly1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0txcssyncdly1m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY1M_ADDR,  ((uint32_t)mode0rxcssyncdly1mfine << 24) | ((uint32_t)mode0rxcssyncdly1m << 16) | ((uint32_t)mode0txcssyncdly1mfine << 8) | ((uint32_t)mode0txcssyncdly1m << 0));
}

__INLINE void chsd_mode0cssyncdly1m_unpack(uint8_t* mode0rxcssyncdly1mfine, uint8_t* mode0rxcssyncdly1m, uint8_t* mode0txcssyncdly1mfine, uint8_t* mode0txcssyncdly1m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR);

    *mode0rxcssyncdly1mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0rxcssyncdly1m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0txcssyncdly1mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0txcssyncdly1m = (localVal & ((uint32_t)0x0000007F)) >> 0;
}

__INLINE uint8_t chsd_mode0cssyncdly1m_mode0rxcssyncdly1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0cssyncdly1m_mode0rxcssyncdly1m_fine_setf(uint8_t mode0rxcssyncdly1mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0rxcssyncdly1mfine << 24));
}

__INLINE uint8_t chsd_mode0cssyncdly1m_mode0rxcssyncdly1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0cssyncdly1m_mode0rxcssyncdly1m_setf(uint8_t mode0rxcssyncdly1m)
{
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0rxcssyncdly1m << 16));
}

__INLINE uint8_t chsd_mode0cssyncdly1m_mode0txcssyncdly1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0cssyncdly1m_mode0txcssyncdly1m_fine_setf(uint8_t mode0txcssyncdly1mfine)
{
    ASSERT_ERR((((uint32_t)mode0txcssyncdly1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0txcssyncdly1mfine << 8));
}

__INLINE uint8_t chsd_mode0cssyncdly1m_mode0txcssyncdly1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__INLINE void chsd_mode0cssyncdly1m_mode0txcssyncdly1m_setf(uint8_t mode0txcssyncdly1m)
{
    ASSERT_ERR((((uint32_t)mode0txcssyncdly1m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY1M_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)mode0txcssyncdly1m << 0));
}

/**
 * @brief MODE0TONEDLY1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0RXTONEDLY1M_FINE   0x0
 *  22:16     MODE0RXTONEDLY1M   0x0
 *  13:08   MODE0TXTONEDLY1M_FINE   0x0
 *  06:00     MODE0TXTONEDLY1M   0x0
 * </pre>
 */
#define CHSD_MODE0TONEDLY1M_ADDR   0xD0221828
#define CHSD_MODE0TONEDLY1M_OFFSET 0x00000028
#define CHSD_MODE0TONEDLY1M_INDEX  0x0000000A
#define CHSD_MODE0TONEDLY1M_RESET  0x00000000

__INLINE uint32_t chsd_mode0tonedly1m_get(void)
{
    return REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR);
}

__INLINE void chsd_mode0tonedly1m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0TONEDLY1M_ADDR, value);
}

// field definitions
#define CHSD_MODE0RXTONEDLY1M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0RXTONEDLY1M_FINE_LSB    24
#define CHSD_MODE0RXTONEDLY1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXTONEDLY1M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0RXTONEDLY1M_LSB         16
#define CHSD_MODE0RXTONEDLY1M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0TXTONEDLY1M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0TXTONEDLY1M_FINE_LSB    8
#define CHSD_MODE0TXTONEDLY1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXTONEDLY1M_MASK        ((uint32_t)0x0000007F)
#define CHSD_MODE0TXTONEDLY1M_LSB         0
#define CHSD_MODE0TXTONEDLY1M_WIDTH       ((uint32_t)0x00000007)

#define CHSD_MODE0RXTONEDLY1M_FINE_RST    0x0
#define CHSD_MODE0RXTONEDLY1M_RST         0x0
#define CHSD_MODE0TXTONEDLY1M_FINE_RST    0x0
#define CHSD_MODE0TXTONEDLY1M_RST         0x0

__INLINE void chsd_mode0tonedly1m_pack(uint8_t mode0rxtonedly1mfine, uint8_t mode0rxtonedly1m, uint8_t mode0txtonedly1mfine, uint8_t mode0txtonedly1m)
{
    ASSERT_ERR((((uint32_t)mode0rxtonedly1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxtonedly1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txtonedly1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0txtonedly1m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY1M_ADDR,  ((uint32_t)mode0rxtonedly1mfine << 24) | ((uint32_t)mode0rxtonedly1m << 16) | ((uint32_t)mode0txtonedly1mfine << 8) | ((uint32_t)mode0txtonedly1m << 0));
}

__INLINE void chsd_mode0tonedly1m_unpack(uint8_t* mode0rxtonedly1mfine, uint8_t* mode0rxtonedly1m, uint8_t* mode0txtonedly1mfine, uint8_t* mode0txtonedly1m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR);

    *mode0rxtonedly1mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0rxtonedly1m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0txtonedly1mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0txtonedly1m = (localVal & ((uint32_t)0x0000007F)) >> 0;
}

__INLINE uint8_t chsd_mode0tonedly1m_mode0rxtonedly1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0tonedly1m_mode0rxtonedly1m_fine_setf(uint8_t mode0rxtonedly1mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxtonedly1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0rxtonedly1mfine << 24));
}

__INLINE uint8_t chsd_mode0tonedly1m_mode0rxtonedly1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0tonedly1m_mode0rxtonedly1m_setf(uint8_t mode0rxtonedly1m)
{
    ASSERT_ERR((((uint32_t)mode0rxtonedly1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0rxtonedly1m << 16));
}

__INLINE uint8_t chsd_mode0tonedly1m_mode0txtonedly1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0tonedly1m_mode0txtonedly1m_fine_setf(uint8_t mode0txtonedly1mfine)
{
    ASSERT_ERR((((uint32_t)mode0txtonedly1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0txtonedly1mfine << 8));
}

__INLINE uint8_t chsd_mode0tonedly1m_mode0txtonedly1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__INLINE void chsd_mode0tonedly1m_mode0txtonedly1m_setf(uint8_t mode0txtonedly1m)
{
    ASSERT_ERR((((uint32_t)mode0txtonedly1m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY1M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY1M_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)mode0txtonedly1m << 0));
}

/**
 * @brief MODE1TXPWR1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE1TXPWRDN1M_FINE   0x0
 *  22:16       MODE1TXPWRDN1M   0x0
 *  13:08   MODE1TXPWRUP1M_FINE   0x0
 *  07:00       MODE1TXPWRUP1M   0x0
 * </pre>
 */
#define CHSD_MODE1TXPWR1M_ADDR   0xD022184C
#define CHSD_MODE1TXPWR1M_OFFSET 0x0000004C
#define CHSD_MODE1TXPWR1M_INDEX  0x00000013
#define CHSD_MODE1TXPWR1M_RESET  0x00000000

__INLINE uint32_t chsd_mode1txpwr1m_get(void)
{
    return REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR);
}

__INLINE void chsd_mode1txpwr1m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE1TXPWR1M_ADDR, value);
}

// field definitions
#define CHSD_MODE1TXPWRDN1M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE1TXPWRDN1M_FINE_LSB    24
#define CHSD_MODE1TXPWRDN1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1TXPWRDN1M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE1TXPWRDN1M_LSB         16
#define CHSD_MODE1TXPWRDN1M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE1TXPWRUP1M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE1TXPWRUP1M_FINE_LSB    8
#define CHSD_MODE1TXPWRUP1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1TXPWRUP1M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE1TXPWRUP1M_LSB         0
#define CHSD_MODE1TXPWRUP1M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE1TXPWRDN1M_FINE_RST    0x0
#define CHSD_MODE1TXPWRDN1M_RST         0x0
#define CHSD_MODE1TXPWRUP1M_FINE_RST    0x0
#define CHSD_MODE1TXPWRUP1M_RST         0x0

__INLINE void chsd_mode1txpwr1m_pack(uint8_t mode1txpwrdn1mfine, uint8_t mode1txpwrdn1m, uint8_t mode1txpwrup1mfine, uint8_t mode1txpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode1txpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode1txpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode1txpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode1txpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR1M_ADDR,  ((uint32_t)mode1txpwrdn1mfine << 24) | ((uint32_t)mode1txpwrdn1m << 16) | ((uint32_t)mode1txpwrup1mfine << 8) | ((uint32_t)mode1txpwrup1m << 0));
}

__INLINE void chsd_mode1txpwr1m_unpack(uint8_t* mode1txpwrdn1mfine, uint8_t* mode1txpwrdn1m, uint8_t* mode1txpwrup1mfine, uint8_t* mode1txpwrup1m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR);

    *mode1txpwrdn1mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode1txpwrdn1m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode1txpwrup1mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode1txpwrup1m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode1txpwr1m_mode1txpwrdn1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode1txpwr1m_mode1txpwrdn1m_fine_setf(uint8_t mode1txpwrdn1mfine)
{
    ASSERT_ERR((((uint32_t)mode1txpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode1txpwrdn1mfine << 24));
}

__INLINE uint8_t chsd_mode1txpwr1m_mode1txpwrdn1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode1txpwr1m_mode1txpwrdn1m_setf(uint8_t mode1txpwrdn1m)
{
    ASSERT_ERR((((uint32_t)mode1txpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode1txpwrdn1m << 16));
}

__INLINE uint8_t chsd_mode1txpwr1m_mode1txpwrup1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode1txpwr1m_mode1txpwrup1m_fine_setf(uint8_t mode1txpwrup1mfine)
{
    ASSERT_ERR((((uint32_t)mode1txpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode1txpwrup1mfine << 8));
}

__INLINE uint8_t chsd_mode1txpwr1m_mode1txpwrup1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode1txpwr1m_mode1txpwrup1m_setf(uint8_t mode1txpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode1txpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR1M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode1txpwrup1m << 0));
}

/**
 * @brief MODE1RXPWR1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE1RXPWRDN1M_FINE   0x0
 *  22:16       MODE1RXPWRDN1M   0x0
 *  13:08   MODE1RXPWRUP1M_FINE   0x0
 *  07:00       MODE1RXPWRUP1M   0x0
 * </pre>
 */
#define CHSD_MODE1RXPWR1M_ADDR   0xD0221850
#define CHSD_MODE1RXPWR1M_OFFSET 0x00000050
#define CHSD_MODE1RXPWR1M_INDEX  0x00000014
#define CHSD_MODE1RXPWR1M_RESET  0x00000000

__INLINE uint32_t chsd_mode1rxpwr1m_get(void)
{
    return REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR);
}

__INLINE void chsd_mode1rxpwr1m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE1RXPWR1M_ADDR, value);
}

// field definitions
#define CHSD_MODE1RXPWRDN1M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE1RXPWRDN1M_FINE_LSB    24
#define CHSD_MODE1RXPWRDN1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1RXPWRDN1M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE1RXPWRDN1M_LSB         16
#define CHSD_MODE1RXPWRDN1M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE1RXPWRUP1M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE1RXPWRUP1M_FINE_LSB    8
#define CHSD_MODE1RXPWRUP1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1RXPWRUP1M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE1RXPWRUP1M_LSB         0
#define CHSD_MODE1RXPWRUP1M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE1RXPWRDN1M_FINE_RST    0x0
#define CHSD_MODE1RXPWRDN1M_RST         0x0
#define CHSD_MODE1RXPWRUP1M_FINE_RST    0x0
#define CHSD_MODE1RXPWRUP1M_RST         0x0

__INLINE void chsd_mode1rxpwr1m_pack(uint8_t mode1rxpwrdn1mfine, uint8_t mode1rxpwrdn1m, uint8_t mode1rxpwrup1mfine, uint8_t mode1rxpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR1M_ADDR,  ((uint32_t)mode1rxpwrdn1mfine << 24) | ((uint32_t)mode1rxpwrdn1m << 16) | ((uint32_t)mode1rxpwrup1mfine << 8) | ((uint32_t)mode1rxpwrup1m << 0));
}

__INLINE void chsd_mode1rxpwr1m_unpack(uint8_t* mode1rxpwrdn1mfine, uint8_t* mode1rxpwrdn1m, uint8_t* mode1rxpwrup1mfine, uint8_t* mode1rxpwrup1m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR);

    *mode1rxpwrdn1mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode1rxpwrdn1m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode1rxpwrup1mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode1rxpwrup1m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode1rxpwr1m_mode1rxpwrdn1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode1rxpwr1m_mode1rxpwrdn1m_fine_setf(uint8_t mode1rxpwrdn1mfine)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrdn1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode1rxpwrdn1mfine << 24));
}

__INLINE uint8_t chsd_mode1rxpwr1m_mode1rxpwrdn1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode1rxpwr1m_mode1rxpwrdn1m_setf(uint8_t mode1rxpwrdn1m)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrdn1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode1rxpwrdn1m << 16));
}

__INLINE uint8_t chsd_mode1rxpwr1m_mode1rxpwrup1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode1rxpwr1m_mode1rxpwrup1m_fine_setf(uint8_t mode1rxpwrup1mfine)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrup1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode1rxpwrup1mfine << 8));
}

__INLINE uint8_t chsd_mode1rxpwr1m_mode1rxpwrup1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode1rxpwr1m_mode1rxpwrup1m_setf(uint8_t mode1rxpwrup1m)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrup1m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR1M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR1M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode1rxpwrup1m << 0));
}

/**
 * @brief MODE1CSSYNCDLY1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE1RXCSSYNCDLY1M_FINE   0x0
 *  22:16   MODE1RXCSSYNCDLY1M   0x0
 *  13:08   MODE1TXCSSYNCDLY1M_FINE   0x0
 *  06:00   MODE1TXCSSYNCDLY1M   0x0
 * </pre>
 */
#define CHSD_MODE1CSSYNCDLY1M_ADDR   0xD0221854
#define CHSD_MODE1CSSYNCDLY1M_OFFSET 0x00000054
#define CHSD_MODE1CSSYNCDLY1M_INDEX  0x00000015
#define CHSD_MODE1CSSYNCDLY1M_RESET  0x00000000

__INLINE uint32_t chsd_mode1cssyncdly1m_get(void)
{
    return REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR);
}

__INLINE void chsd_mode1cssyncdly1m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE1CSSYNCDLY1M_ADDR, value);
}

// field definitions
#define CHSD_MODE1RXCSSYNCDLY1M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE1RXCSSYNCDLY1M_FINE_LSB    24
#define CHSD_MODE1RXCSSYNCDLY1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1RXCSSYNCDLY1M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE1RXCSSYNCDLY1M_LSB         16
#define CHSD_MODE1RXCSSYNCDLY1M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE1TXCSSYNCDLY1M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE1TXCSSYNCDLY1M_FINE_LSB    8
#define CHSD_MODE1TXCSSYNCDLY1M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1TXCSSYNCDLY1M_MASK        ((uint32_t)0x0000007F)
#define CHSD_MODE1TXCSSYNCDLY1M_LSB         0
#define CHSD_MODE1TXCSSYNCDLY1M_WIDTH       ((uint32_t)0x00000007)

#define CHSD_MODE1RXCSSYNCDLY1M_FINE_RST    0x0
#define CHSD_MODE1RXCSSYNCDLY1M_RST         0x0
#define CHSD_MODE1TXCSSYNCDLY1M_FINE_RST    0x0
#define CHSD_MODE1TXCSSYNCDLY1M_RST         0x0

__INLINE void chsd_mode1cssyncdly1m_pack(uint8_t mode1rxcssyncdly1mfine, uint8_t mode1rxcssyncdly1m, uint8_t mode1txcssyncdly1mfine, uint8_t mode1txcssyncdly1m)
{
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode1txcssyncdly1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode1txcssyncdly1m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY1M_ADDR,  ((uint32_t)mode1rxcssyncdly1mfine << 24) | ((uint32_t)mode1rxcssyncdly1m << 16) | ((uint32_t)mode1txcssyncdly1mfine << 8) | ((uint32_t)mode1txcssyncdly1m << 0));
}

__INLINE void chsd_mode1cssyncdly1m_unpack(uint8_t* mode1rxcssyncdly1mfine, uint8_t* mode1rxcssyncdly1m, uint8_t* mode1txcssyncdly1mfine, uint8_t* mode1txcssyncdly1m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR);

    *mode1rxcssyncdly1mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode1rxcssyncdly1m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode1txcssyncdly1mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode1txcssyncdly1m = (localVal & ((uint32_t)0x0000007F)) >> 0;
}

__INLINE uint8_t chsd_mode1cssyncdly1m_mode1rxcssyncdly1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode1cssyncdly1m_mode1rxcssyncdly1m_fine_setf(uint8_t mode1rxcssyncdly1mfine)
{
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly1mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode1rxcssyncdly1mfine << 24));
}

__INLINE uint8_t chsd_mode1cssyncdly1m_mode1rxcssyncdly1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode1cssyncdly1m_mode1rxcssyncdly1m_setf(uint8_t mode1rxcssyncdly1m)
{
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly1m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode1rxcssyncdly1m << 16));
}

__INLINE uint8_t chsd_mode1cssyncdly1m_mode1txcssyncdly1m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode1cssyncdly1m_mode1txcssyncdly1m_fine_setf(uint8_t mode1txcssyncdly1mfine)
{
    ASSERT_ERR((((uint32_t)mode1txcssyncdly1mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode1txcssyncdly1mfine << 8));
}

__INLINE uint8_t chsd_mode1cssyncdly1m_mode1txcssyncdly1m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__INLINE void chsd_mode1cssyncdly1m_mode1txcssyncdly1m_setf(uint8_t mode1txcssyncdly1m)
{
    ASSERT_ERR((((uint32_t)mode1txcssyncdly1m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY1M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY1M_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)mode1txcssyncdly1m << 0));
}

/**
 * @brief MODE2TXPWR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24    MODE2TXPWRDN_FINE   0x0
 *  22:16         MODE2TXPWRDN   0x0
 *  13:08    MODE2TXPWRUP_FINE   0x0
 *  07:00         MODE2TXPWRUP   0x0
 * </pre>
 */
#define CHSD_MODE2TXPWR_ADDR   0xD0221874
#define CHSD_MODE2TXPWR_OFFSET 0x00000074
#define CHSD_MODE2TXPWR_INDEX  0x0000001D
#define CHSD_MODE2TXPWR_RESET  0x00000000

__INLINE uint32_t chsd_mode2txpwr_get(void)
{
    return REG_BT_RD(CHSD_MODE2TXPWR_ADDR);
}

__INLINE void chsd_mode2txpwr_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE2TXPWR_ADDR, value);
}

// field definitions
#define CHSD_MODE2TXPWRDN_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE2TXPWRDN_FINE_LSB    24
#define CHSD_MODE2TXPWRDN_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE2TXPWRDN_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE2TXPWRDN_LSB         16
#define CHSD_MODE2TXPWRDN_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE2TXPWRUP_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE2TXPWRUP_FINE_LSB    8
#define CHSD_MODE2TXPWRUP_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE2TXPWRUP_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE2TXPWRUP_LSB         0
#define CHSD_MODE2TXPWRUP_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE2TXPWRDN_FINE_RST    0x0
#define CHSD_MODE2TXPWRDN_RST         0x0
#define CHSD_MODE2TXPWRUP_FINE_RST    0x0
#define CHSD_MODE2TXPWRUP_RST         0x0

__INLINE void chsd_mode2txpwr_pack(uint8_t mode2txpwrdnfine, uint8_t mode2txpwrdn, uint8_t mode2txpwrupfine, uint8_t mode2txpwrup)
{
    ASSERT_ERR((((uint32_t)mode2txpwrdnfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode2txpwrdn << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode2txpwrupfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode2txpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE2TXPWR_ADDR,  ((uint32_t)mode2txpwrdnfine << 24) | ((uint32_t)mode2txpwrdn << 16) | ((uint32_t)mode2txpwrupfine << 8) | ((uint32_t)mode2txpwrup << 0));
}

__INLINE void chsd_mode2txpwr_unpack(uint8_t* mode2txpwrdnfine, uint8_t* mode2txpwrdn, uint8_t* mode2txpwrupfine, uint8_t* mode2txpwrup)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TXPWR_ADDR);

    *mode2txpwrdnfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode2txpwrdn = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode2txpwrupfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode2txpwrup = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode2txpwr_mode2txpwrdn_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TXPWR_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode2txpwr_mode2txpwrdn_fine_setf(uint8_t mode2txpwrdnfine)
{
    ASSERT_ERR((((uint32_t)mode2txpwrdnfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE2TXPWR_ADDR, (REG_BT_RD(CHSD_MODE2TXPWR_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode2txpwrdnfine << 24));
}

__INLINE uint8_t chsd_mode2txpwr_mode2txpwrdn_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TXPWR_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode2txpwr_mode2txpwrdn_setf(uint8_t mode2txpwrdn)
{
    ASSERT_ERR((((uint32_t)mode2txpwrdn << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE2TXPWR_ADDR, (REG_BT_RD(CHSD_MODE2TXPWR_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode2txpwrdn << 16));
}

__INLINE uint8_t chsd_mode2txpwr_mode2txpwrup_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TXPWR_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode2txpwr_mode2txpwrup_fine_setf(uint8_t mode2txpwrupfine)
{
    ASSERT_ERR((((uint32_t)mode2txpwrupfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE2TXPWR_ADDR, (REG_BT_RD(CHSD_MODE2TXPWR_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode2txpwrupfine << 8));
}

__INLINE uint8_t chsd_mode2txpwr_mode2txpwrup_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TXPWR_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode2txpwr_mode2txpwrup_setf(uint8_t mode2txpwrup)
{
    ASSERT_ERR((((uint32_t)mode2txpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE2TXPWR_ADDR, (REG_BT_RD(CHSD_MODE2TXPWR_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode2txpwrup << 0));
}

/**
 * @brief MODE2RXPWR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24    MODE2RXPWRDN_FINE   0x0
 *  22:16         MODE2RXPWRDN   0x0
 *  13:08    MODE2RXPWRUP_FINE   0x0
 *  07:00         MODE2RXPWRUP   0x0
 * </pre>
 */
#define CHSD_MODE2RXPWR_ADDR   0xD0221878
#define CHSD_MODE2RXPWR_OFFSET 0x00000078
#define CHSD_MODE2RXPWR_INDEX  0x0000001E
#define CHSD_MODE2RXPWR_RESET  0x00000000

__INLINE uint32_t chsd_mode2rxpwr_get(void)
{
    return REG_BT_RD(CHSD_MODE2RXPWR_ADDR);
}

__INLINE void chsd_mode2rxpwr_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE2RXPWR_ADDR, value);
}

// field definitions
#define CHSD_MODE2RXPWRDN_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE2RXPWRDN_FINE_LSB    24
#define CHSD_MODE2RXPWRDN_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE2RXPWRDN_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE2RXPWRDN_LSB         16
#define CHSD_MODE2RXPWRDN_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE2RXPWRUP_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE2RXPWRUP_FINE_LSB    8
#define CHSD_MODE2RXPWRUP_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE2RXPWRUP_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE2RXPWRUP_LSB         0
#define CHSD_MODE2RXPWRUP_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE2RXPWRDN_FINE_RST    0x0
#define CHSD_MODE2RXPWRDN_RST         0x0
#define CHSD_MODE2RXPWRUP_FINE_RST    0x0
#define CHSD_MODE2RXPWRUP_RST         0x0

__INLINE void chsd_mode2rxpwr_pack(uint8_t mode2rxpwrdnfine, uint8_t mode2rxpwrdn, uint8_t mode2rxpwrupfine, uint8_t mode2rxpwrup)
{
    ASSERT_ERR((((uint32_t)mode2rxpwrdnfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode2rxpwrdn << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode2rxpwrupfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode2rxpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE2RXPWR_ADDR,  ((uint32_t)mode2rxpwrdnfine << 24) | ((uint32_t)mode2rxpwrdn << 16) | ((uint32_t)mode2rxpwrupfine << 8) | ((uint32_t)mode2rxpwrup << 0));
}

__INLINE void chsd_mode2rxpwr_unpack(uint8_t* mode2rxpwrdnfine, uint8_t* mode2rxpwrdn, uint8_t* mode2rxpwrupfine, uint8_t* mode2rxpwrup)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2RXPWR_ADDR);

    *mode2rxpwrdnfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode2rxpwrdn = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode2rxpwrupfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode2rxpwrup = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode2rxpwr_mode2rxpwrdn_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2RXPWR_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode2rxpwr_mode2rxpwrdn_fine_setf(uint8_t mode2rxpwrdnfine)
{
    ASSERT_ERR((((uint32_t)mode2rxpwrdnfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE2RXPWR_ADDR, (REG_BT_RD(CHSD_MODE2RXPWR_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode2rxpwrdnfine << 24));
}

__INLINE uint8_t chsd_mode2rxpwr_mode2rxpwrdn_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2RXPWR_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode2rxpwr_mode2rxpwrdn_setf(uint8_t mode2rxpwrdn)
{
    ASSERT_ERR((((uint32_t)mode2rxpwrdn << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE2RXPWR_ADDR, (REG_BT_RD(CHSD_MODE2RXPWR_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode2rxpwrdn << 16));
}

__INLINE uint8_t chsd_mode2rxpwr_mode2rxpwrup_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2RXPWR_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode2rxpwr_mode2rxpwrup_fine_setf(uint8_t mode2rxpwrupfine)
{
    ASSERT_ERR((((uint32_t)mode2rxpwrupfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE2RXPWR_ADDR, (REG_BT_RD(CHSD_MODE2RXPWR_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode2rxpwrupfine << 8));
}

__INLINE uint8_t chsd_mode2rxpwr_mode2rxpwrup_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2RXPWR_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode2rxpwr_mode2rxpwrup_setf(uint8_t mode2rxpwrup)
{
    ASSERT_ERR((((uint32_t)mode2rxpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE2RXPWR_ADDR, (REG_BT_RD(CHSD_MODE2RXPWR_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode2rxpwrup << 0));
}

/**
 * @brief MODE2TONEDLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE2RXTONEDLY_FINE   0x0
 *  22:16       MODE2RXTONEDLY   0x0
 *  13:08   MODE2TXTONEDLY_FINE   0x0
 *  06:00       MODE2TXTONEDLY   0x0
 * </pre>
 */
#define CHSD_MODE2TONEDLY_ADDR   0xD022187C
#define CHSD_MODE2TONEDLY_OFFSET 0x0000007C
#define CHSD_MODE2TONEDLY_INDEX  0x0000001F
#define CHSD_MODE2TONEDLY_RESET  0x00000000

__INLINE uint32_t chsd_mode2tonedly_get(void)
{
    return REG_BT_RD(CHSD_MODE2TONEDLY_ADDR);
}

__INLINE void chsd_mode2tonedly_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE2TONEDLY_ADDR, value);
}

// field definitions
#define CHSD_MODE2RXTONEDLY_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE2RXTONEDLY_FINE_LSB    24
#define CHSD_MODE2RXTONEDLY_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE2RXTONEDLY_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE2RXTONEDLY_LSB         16
#define CHSD_MODE2RXTONEDLY_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE2TXTONEDLY_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE2TXTONEDLY_FINE_LSB    8
#define CHSD_MODE2TXTONEDLY_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE2TXTONEDLY_MASK        ((uint32_t)0x0000007F)
#define CHSD_MODE2TXTONEDLY_LSB         0
#define CHSD_MODE2TXTONEDLY_WIDTH       ((uint32_t)0x00000007)

#define CHSD_MODE2RXTONEDLY_FINE_RST    0x0
#define CHSD_MODE2RXTONEDLY_RST         0x0
#define CHSD_MODE2TXTONEDLY_FINE_RST    0x0
#define CHSD_MODE2TXTONEDLY_RST         0x0

__INLINE void chsd_mode2tonedly_pack(uint8_t mode2rxtonedlyfine, uint8_t mode2rxtonedly, uint8_t mode2txtonedlyfine, uint8_t mode2txtonedly)
{
    ASSERT_ERR((((uint32_t)mode2rxtonedlyfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode2rxtonedly << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode2txtonedlyfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode2txtonedly << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE2TONEDLY_ADDR,  ((uint32_t)mode2rxtonedlyfine << 24) | ((uint32_t)mode2rxtonedly << 16) | ((uint32_t)mode2txtonedlyfine << 8) | ((uint32_t)mode2txtonedly << 0));
}

__INLINE void chsd_mode2tonedly_unpack(uint8_t* mode2rxtonedlyfine, uint8_t* mode2rxtonedly, uint8_t* mode2txtonedlyfine, uint8_t* mode2txtonedly)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TONEDLY_ADDR);

    *mode2rxtonedlyfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode2rxtonedly = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode2txtonedlyfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode2txtonedly = (localVal & ((uint32_t)0x0000007F)) >> 0;
}

__INLINE uint8_t chsd_mode2tonedly_mode2rxtonedly_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TONEDLY_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode2tonedly_mode2rxtonedly_fine_setf(uint8_t mode2rxtonedlyfine)
{
    ASSERT_ERR((((uint32_t)mode2rxtonedlyfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE2TONEDLY_ADDR, (REG_BT_RD(CHSD_MODE2TONEDLY_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode2rxtonedlyfine << 24));
}

__INLINE uint8_t chsd_mode2tonedly_mode2rxtonedly_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TONEDLY_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode2tonedly_mode2rxtonedly_setf(uint8_t mode2rxtonedly)
{
    ASSERT_ERR((((uint32_t)mode2rxtonedly << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE2TONEDLY_ADDR, (REG_BT_RD(CHSD_MODE2TONEDLY_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode2rxtonedly << 16));
}

__INLINE uint8_t chsd_mode2tonedly_mode2txtonedly_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TONEDLY_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode2tonedly_mode2txtonedly_fine_setf(uint8_t mode2txtonedlyfine)
{
    ASSERT_ERR((((uint32_t)mode2txtonedlyfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE2TONEDLY_ADDR, (REG_BT_RD(CHSD_MODE2TONEDLY_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode2txtonedlyfine << 8));
}

__INLINE uint8_t chsd_mode2tonedly_mode2txtonedly_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE2TONEDLY_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__INLINE void chsd_mode2tonedly_mode2txtonedly_setf(uint8_t mode2txtonedly)
{
    ASSERT_ERR((((uint32_t)mode2txtonedly << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE2TONEDLY_ADDR, (REG_BT_RD(CHSD_MODE2TONEDLY_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)mode2txtonedly << 0));
}

/**
 * @brief MODE0TXPWR2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0TXPWRDN2M_FINE   0x0
 *  22:16       MODE0TXPWRDN2M   0x0
 *  13:08   MODE0TXPWRUP2M_FINE   0x0
 *  07:00       MODE0TXPWRUP2M   0x0
 * </pre>
 */
#define CHSD_MODE0TXPWR2M_ADDR   0xD0221834
#define CHSD_MODE0TXPWR2M_OFFSET 0x00000034
#define CHSD_MODE0TXPWR2M_INDEX  0x0000000D
#define CHSD_MODE0TXPWR2M_RESET  0x00000000

__INLINE uint32_t chsd_mode0txpwr2m_get(void)
{
    return REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR);
}

__INLINE void chsd_mode0txpwr2m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0TXPWR2M_ADDR, value);
}

// field definitions
#define CHSD_MODE0TXPWRDN2M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0TXPWRDN2M_FINE_LSB    24
#define CHSD_MODE0TXPWRDN2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXPWRDN2M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0TXPWRDN2M_LSB         16
#define CHSD_MODE0TXPWRDN2M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0TXPWRUP2M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0TXPWRUP2M_FINE_LSB    8
#define CHSD_MODE0TXPWRUP2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXPWRUP2M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE0TXPWRUP2M_LSB         0
#define CHSD_MODE0TXPWRUP2M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE0TXPWRDN2M_FINE_RST    0x0
#define CHSD_MODE0TXPWRDN2M_RST         0x0
#define CHSD_MODE0TXPWRUP2M_FINE_RST    0x0
#define CHSD_MODE0TXPWRUP2M_RST         0x0

__INLINE void chsd_mode0txpwr2m_pack(uint8_t mode0txpwrdn2mfine, uint8_t mode0txpwrdn2m, uint8_t mode0txpwrup2mfine, uint8_t mode0txpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode0txpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0txpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR2M_ADDR,  ((uint32_t)mode0txpwrdn2mfine << 24) | ((uint32_t)mode0txpwrdn2m << 16) | ((uint32_t)mode0txpwrup2mfine << 8) | ((uint32_t)mode0txpwrup2m << 0));
}

__INLINE void chsd_mode0txpwr2m_unpack(uint8_t* mode0txpwrdn2mfine, uint8_t* mode0txpwrdn2m, uint8_t* mode0txpwrup2mfine, uint8_t* mode0txpwrup2m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR);

    *mode0txpwrdn2mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0txpwrdn2m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0txpwrup2mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0txpwrup2m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode0txpwr2m_mode0txpwrdn2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0txpwr2m_mode0txpwrdn2m_fine_setf(uint8_t mode0txpwrdn2mfine)
{
    ASSERT_ERR((((uint32_t)mode0txpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0txpwrdn2mfine << 24));
}

__INLINE uint8_t chsd_mode0txpwr2m_mode0txpwrdn2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0txpwr2m_mode0txpwrdn2m_setf(uint8_t mode0txpwrdn2m)
{
    ASSERT_ERR((((uint32_t)mode0txpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0txpwrdn2m << 16));
}

__INLINE uint8_t chsd_mode0txpwr2m_mode0txpwrup2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0txpwr2m_mode0txpwrup2m_fine_setf(uint8_t mode0txpwrup2mfine)
{
    ASSERT_ERR((((uint32_t)mode0txpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0txpwrup2mfine << 8));
}

__INLINE uint8_t chsd_mode0txpwr2m_mode0txpwrup2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode0txpwr2m_mode0txpwrup2m_setf(uint8_t mode0txpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode0txpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0TXPWR2M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode0txpwrup2m << 0));
}

/**
 * @brief MODE0RXPWR2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0RXPWRDN2M_FINE   0x0
 *  22:16       MODE0RXPWRDN2M   0x0
 *  13:08   MODE0RXPWRUP2M_FINE   0x0
 *  07:00       MODE0RXPWRUP2M   0x0
 * </pre>
 */
#define CHSD_MODE0RXPWR2M_ADDR   0xD0221838
#define CHSD_MODE0RXPWR2M_OFFSET 0x00000038
#define CHSD_MODE0RXPWR2M_INDEX  0x0000000E
#define CHSD_MODE0RXPWR2M_RESET  0x00000000

__INLINE uint32_t chsd_mode0rxpwr2m_get(void)
{
    return REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR);
}

__INLINE void chsd_mode0rxpwr2m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0RXPWR2M_ADDR, value);
}

// field definitions
#define CHSD_MODE0RXPWRDN2M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0RXPWRDN2M_FINE_LSB    24
#define CHSD_MODE0RXPWRDN2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXPWRDN2M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0RXPWRDN2M_LSB         16
#define CHSD_MODE0RXPWRDN2M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0RXPWRUP2M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0RXPWRUP2M_FINE_LSB    8
#define CHSD_MODE0RXPWRUP2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXPWRUP2M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE0RXPWRUP2M_LSB         0
#define CHSD_MODE0RXPWRUP2M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE0RXPWRDN2M_FINE_RST    0x0
#define CHSD_MODE0RXPWRDN2M_RST         0x0
#define CHSD_MODE0RXPWRUP2M_FINE_RST    0x0
#define CHSD_MODE0RXPWRUP2M_RST         0x0

__INLINE void chsd_mode0rxpwr2m_pack(uint8_t mode0rxpwrdn2mfine, uint8_t mode0rxpwrdn2m, uint8_t mode0rxpwrup2mfine, uint8_t mode0rxpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR2M_ADDR,  ((uint32_t)mode0rxpwrdn2mfine << 24) | ((uint32_t)mode0rxpwrdn2m << 16) | ((uint32_t)mode0rxpwrup2mfine << 8) | ((uint32_t)mode0rxpwrup2m << 0));
}

__INLINE void chsd_mode0rxpwr2m_unpack(uint8_t* mode0rxpwrdn2mfine, uint8_t* mode0rxpwrdn2m, uint8_t* mode0rxpwrup2mfine, uint8_t* mode0rxpwrup2m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR);

    *mode0rxpwrdn2mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0rxpwrdn2m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0rxpwrup2mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0rxpwrup2m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode0rxpwr2m_mode0rxpwrdn2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0rxpwr2m_mode0rxpwrdn2m_fine_setf(uint8_t mode0rxpwrdn2mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0rxpwrdn2mfine << 24));
}

__INLINE uint8_t chsd_mode0rxpwr2m_mode0rxpwrdn2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0rxpwr2m_mode0rxpwrdn2m_setf(uint8_t mode0rxpwrdn2m)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0rxpwrdn2m << 16));
}

__INLINE uint8_t chsd_mode0rxpwr2m_mode0rxpwrup2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0rxpwr2m_mode0rxpwrup2m_fine_setf(uint8_t mode0rxpwrup2mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0rxpwrup2mfine << 8));
}

__INLINE uint8_t chsd_mode0rxpwr2m_mode0rxpwrup2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode0rxpwr2m_mode0rxpwrup2m_setf(uint8_t mode0rxpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode0rxpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE0RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE0RXPWR2M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode0rxpwrup2m << 0));
}

/**
 * @brief MODE0CSSYNCDLY2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0RXCSSYNCDLY2M_FINE   0x0
 *  22:16   MODE0RXCSSYNCDLY2M   0x0
 *  13:08   MODE0TXCSSYNCDLY2M_FINE   0x0
 *  06:00   MODE0TXCSSYNCDLY2M   0x0
 * </pre>
 */
#define CHSD_MODE0CSSYNCDLY2M_ADDR   0xD022183C
#define CHSD_MODE0CSSYNCDLY2M_OFFSET 0x0000003C
#define CHSD_MODE0CSSYNCDLY2M_INDEX  0x0000000F
#define CHSD_MODE0CSSYNCDLY2M_RESET  0x00000000

__INLINE uint32_t chsd_mode0cssyncdly2m_get(void)
{
    return REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR);
}

__INLINE void chsd_mode0cssyncdly2m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0CSSYNCDLY2M_ADDR, value);
}

// field definitions
#define CHSD_MODE0RXCSSYNCDLY2M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0RXCSSYNCDLY2M_FINE_LSB    24
#define CHSD_MODE0RXCSSYNCDLY2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXCSSYNCDLY2M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0RXCSSYNCDLY2M_LSB         16
#define CHSD_MODE0RXCSSYNCDLY2M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0TXCSSYNCDLY2M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0TXCSSYNCDLY2M_FINE_LSB    8
#define CHSD_MODE0TXCSSYNCDLY2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXCSSYNCDLY2M_MASK        ((uint32_t)0x0000007F)
#define CHSD_MODE0TXCSSYNCDLY2M_LSB         0
#define CHSD_MODE0TXCSSYNCDLY2M_WIDTH       ((uint32_t)0x00000007)

#define CHSD_MODE0RXCSSYNCDLY2M_FINE_RST    0x0
#define CHSD_MODE0RXCSSYNCDLY2M_RST         0x0
#define CHSD_MODE0TXCSSYNCDLY2M_FINE_RST    0x0
#define CHSD_MODE0TXCSSYNCDLY2M_RST         0x0

__INLINE void chsd_mode0cssyncdly2m_pack(uint8_t mode0rxcssyncdly2mfine, uint8_t mode0rxcssyncdly2m, uint8_t mode0txcssyncdly2mfine, uint8_t mode0txcssyncdly2m)
{
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txcssyncdly2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0txcssyncdly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY2M_ADDR,  ((uint32_t)mode0rxcssyncdly2mfine << 24) | ((uint32_t)mode0rxcssyncdly2m << 16) | ((uint32_t)mode0txcssyncdly2mfine << 8) | ((uint32_t)mode0txcssyncdly2m << 0));
}

__INLINE void chsd_mode0cssyncdly2m_unpack(uint8_t* mode0rxcssyncdly2mfine, uint8_t* mode0rxcssyncdly2m, uint8_t* mode0txcssyncdly2mfine, uint8_t* mode0txcssyncdly2m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR);

    *mode0rxcssyncdly2mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0rxcssyncdly2m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0txcssyncdly2mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0txcssyncdly2m = (localVal & ((uint32_t)0x0000007F)) >> 0;
}

__INLINE uint8_t chsd_mode0cssyncdly2m_mode0rxcssyncdly2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0cssyncdly2m_mode0rxcssyncdly2m_fine_setf(uint8_t mode0rxcssyncdly2mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0rxcssyncdly2mfine << 24));
}

__INLINE uint8_t chsd_mode0cssyncdly2m_mode0rxcssyncdly2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0cssyncdly2m_mode0rxcssyncdly2m_setf(uint8_t mode0rxcssyncdly2m)
{
    ASSERT_ERR((((uint32_t)mode0rxcssyncdly2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0rxcssyncdly2m << 16));
}

__INLINE uint8_t chsd_mode0cssyncdly2m_mode0txcssyncdly2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0cssyncdly2m_mode0txcssyncdly2m_fine_setf(uint8_t mode0txcssyncdly2mfine)
{
    ASSERT_ERR((((uint32_t)mode0txcssyncdly2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0txcssyncdly2mfine << 8));
}

__INLINE uint8_t chsd_mode0cssyncdly2m_mode0txcssyncdly2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__INLINE void chsd_mode0cssyncdly2m_mode0txcssyncdly2m_setf(uint8_t mode0txcssyncdly2m)
{
    ASSERT_ERR((((uint32_t)mode0txcssyncdly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0CSSYNCDLY2M_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)mode0txcssyncdly2m << 0));
}

/**
 * @brief MODE0TONEDLY2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE0RXTONEDLY2M_FINE   0x0
 *  22:16     MODE0RXTONEDLY2M   0x0
 *  13:08   MODE0TXTONEDLY2M_FINE   0x0
 *  06:00     MODE0TXTONEDLY2M   0x0
 * </pre>
 */
#define CHSD_MODE0TONEDLY2M_ADDR   0xD0221840
#define CHSD_MODE0TONEDLY2M_OFFSET 0x00000040
#define CHSD_MODE0TONEDLY2M_INDEX  0x00000010
#define CHSD_MODE0TONEDLY2M_RESET  0x00000000

__INLINE uint32_t chsd_mode0tonedly2m_get(void)
{
    return REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR);
}

__INLINE void chsd_mode0tonedly2m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE0TONEDLY2M_ADDR, value);
}

// field definitions
#define CHSD_MODE0RXTONEDLY2M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE0RXTONEDLY2M_FINE_LSB    24
#define CHSD_MODE0RXTONEDLY2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0RXTONEDLY2M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE0RXTONEDLY2M_LSB         16
#define CHSD_MODE0RXTONEDLY2M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE0TXTONEDLY2M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE0TXTONEDLY2M_FINE_LSB    8
#define CHSD_MODE0TXTONEDLY2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE0TXTONEDLY2M_MASK        ((uint32_t)0x0000007F)
#define CHSD_MODE0TXTONEDLY2M_LSB         0
#define CHSD_MODE0TXTONEDLY2M_WIDTH       ((uint32_t)0x00000007)

#define CHSD_MODE0RXTONEDLY2M_FINE_RST    0x0
#define CHSD_MODE0RXTONEDLY2M_RST         0x0
#define CHSD_MODE0TXTONEDLY2M_FINE_RST    0x0
#define CHSD_MODE0TXTONEDLY2M_RST         0x0

__INLINE void chsd_mode0tonedly2m_pack(uint8_t mode0rxtonedly2mfine, uint8_t mode0rxtonedly2m, uint8_t mode0txtonedly2mfine, uint8_t mode0txtonedly2m)
{
    ASSERT_ERR((((uint32_t)mode0rxtonedly2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode0rxtonedly2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode0txtonedly2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode0txtonedly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY2M_ADDR,  ((uint32_t)mode0rxtonedly2mfine << 24) | ((uint32_t)mode0rxtonedly2m << 16) | ((uint32_t)mode0txtonedly2mfine << 8) | ((uint32_t)mode0txtonedly2m << 0));
}

__INLINE void chsd_mode0tonedly2m_unpack(uint8_t* mode0rxtonedly2mfine, uint8_t* mode0rxtonedly2m, uint8_t* mode0txtonedly2mfine, uint8_t* mode0txtonedly2m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR);

    *mode0rxtonedly2mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode0rxtonedly2m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode0txtonedly2mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode0txtonedly2m = (localVal & ((uint32_t)0x0000007F)) >> 0;
}

__INLINE uint8_t chsd_mode0tonedly2m_mode0rxtonedly2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode0tonedly2m_mode0rxtonedly2m_fine_setf(uint8_t mode0rxtonedly2mfine)
{
    ASSERT_ERR((((uint32_t)mode0rxtonedly2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode0rxtonedly2mfine << 24));
}

__INLINE uint8_t chsd_mode0tonedly2m_mode0rxtonedly2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode0tonedly2m_mode0rxtonedly2m_setf(uint8_t mode0rxtonedly2m)
{
    ASSERT_ERR((((uint32_t)mode0rxtonedly2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode0rxtonedly2m << 16));
}

__INLINE uint8_t chsd_mode0tonedly2m_mode0txtonedly2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode0tonedly2m_mode0txtonedly2m_fine_setf(uint8_t mode0txtonedly2mfine)
{
    ASSERT_ERR((((uint32_t)mode0txtonedly2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode0txtonedly2mfine << 8));
}

__INLINE uint8_t chsd_mode0tonedly2m_mode0txtonedly2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__INLINE void chsd_mode0tonedly2m_mode0txtonedly2m_setf(uint8_t mode0txtonedly2m)
{
    ASSERT_ERR((((uint32_t)mode0txtonedly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE0TONEDLY2M_ADDR, (REG_BT_RD(CHSD_MODE0TONEDLY2M_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)mode0txtonedly2m << 0));
}

/**
 * @brief MODE1TXPWR2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE1TXPWRDN2M_FINE   0x0
 *  22:16       MODE1TXPWRDN2M   0x0
 *  13:08   MODE1TXPWRUP2M_FINE   0x0
 *  07:00       MODE1TXPWRUP2M   0x0
 * </pre>
 */
#define CHSD_MODE1TXPWR2M_ADDR   0xD0221860
#define CHSD_MODE1TXPWR2M_OFFSET 0x00000060
#define CHSD_MODE1TXPWR2M_INDEX  0x00000018
#define CHSD_MODE1TXPWR2M_RESET  0x00000000

__INLINE uint32_t chsd_mode1txpwr2m_get(void)
{
    return REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR);
}

__INLINE void chsd_mode1txpwr2m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE1TXPWR2M_ADDR, value);
}

// field definitions
#define CHSD_MODE1TXPWRDN2M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE1TXPWRDN2M_FINE_LSB    24
#define CHSD_MODE1TXPWRDN2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1TXPWRDN2M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE1TXPWRDN2M_LSB         16
#define CHSD_MODE1TXPWRDN2M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE1TXPWRUP2M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE1TXPWRUP2M_FINE_LSB    8
#define CHSD_MODE1TXPWRUP2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1TXPWRUP2M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE1TXPWRUP2M_LSB         0
#define CHSD_MODE1TXPWRUP2M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE1TXPWRDN2M_FINE_RST    0x0
#define CHSD_MODE1TXPWRDN2M_RST         0x0
#define CHSD_MODE1TXPWRUP2M_FINE_RST    0x0
#define CHSD_MODE1TXPWRUP2M_RST         0x0

__INLINE void chsd_mode1txpwr2m_pack(uint8_t mode1txpwrdn2mfine, uint8_t mode1txpwrdn2m, uint8_t mode1txpwrup2mfine, uint8_t mode1txpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode1txpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode1txpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode1txpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode1txpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR2M_ADDR,  ((uint32_t)mode1txpwrdn2mfine << 24) | ((uint32_t)mode1txpwrdn2m << 16) | ((uint32_t)mode1txpwrup2mfine << 8) | ((uint32_t)mode1txpwrup2m << 0));
}

__INLINE void chsd_mode1txpwr2m_unpack(uint8_t* mode1txpwrdn2mfine, uint8_t* mode1txpwrdn2m, uint8_t* mode1txpwrup2mfine, uint8_t* mode1txpwrup2m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR);

    *mode1txpwrdn2mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode1txpwrdn2m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode1txpwrup2mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode1txpwrup2m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode1txpwr2m_mode1txpwrdn2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode1txpwr2m_mode1txpwrdn2m_fine_setf(uint8_t mode1txpwrdn2mfine)
{
    ASSERT_ERR((((uint32_t)mode1txpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode1txpwrdn2mfine << 24));
}

__INLINE uint8_t chsd_mode1txpwr2m_mode1txpwrdn2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode1txpwr2m_mode1txpwrdn2m_setf(uint8_t mode1txpwrdn2m)
{
    ASSERT_ERR((((uint32_t)mode1txpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode1txpwrdn2m << 16));
}

__INLINE uint8_t chsd_mode1txpwr2m_mode1txpwrup2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode1txpwr2m_mode1txpwrup2m_fine_setf(uint8_t mode1txpwrup2mfine)
{
    ASSERT_ERR((((uint32_t)mode1txpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode1txpwrup2mfine << 8));
}

__INLINE uint8_t chsd_mode1txpwr2m_mode1txpwrup2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode1txpwr2m_mode1txpwrup2m_setf(uint8_t mode1txpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode1txpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1TXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1TXPWR2M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode1txpwrup2m << 0));
}

/**
 * @brief MODE1RXPWR2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE1RXPWRDN2M_FINE   0x0
 *  22:16       MODE1RXPWRDN2M   0x0
 *  13:08   MODE1RXPWRUP2M_FINE   0x0
 *  07:00       MODE1RXPWRUP2M   0x0
 * </pre>
 */
#define CHSD_MODE1RXPWR2M_ADDR   0xD0221864
#define CHSD_MODE1RXPWR2M_OFFSET 0x00000064
#define CHSD_MODE1RXPWR2M_INDEX  0x00000019
#define CHSD_MODE1RXPWR2M_RESET  0x00000000

__INLINE uint32_t chsd_mode1rxpwr2m_get(void)
{
    return REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR);
}

__INLINE void chsd_mode1rxpwr2m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE1RXPWR2M_ADDR, value);
}

// field definitions
#define CHSD_MODE1RXPWRDN2M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE1RXPWRDN2M_FINE_LSB    24
#define CHSD_MODE1RXPWRDN2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1RXPWRDN2M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE1RXPWRDN2M_LSB         16
#define CHSD_MODE1RXPWRDN2M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE1RXPWRUP2M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE1RXPWRUP2M_FINE_LSB    8
#define CHSD_MODE1RXPWRUP2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1RXPWRUP2M_MASK        ((uint32_t)0x000000FF)
#define CHSD_MODE1RXPWRUP2M_LSB         0
#define CHSD_MODE1RXPWRUP2M_WIDTH       ((uint32_t)0x00000008)

#define CHSD_MODE1RXPWRDN2M_FINE_RST    0x0
#define CHSD_MODE1RXPWRDN2M_RST         0x0
#define CHSD_MODE1RXPWRUP2M_FINE_RST    0x0
#define CHSD_MODE1RXPWRUP2M_RST         0x0

__INLINE void chsd_mode1rxpwr2m_pack(uint8_t mode1rxpwrdn2mfine, uint8_t mode1rxpwrdn2m, uint8_t mode1rxpwrup2mfine, uint8_t mode1rxpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR2M_ADDR,  ((uint32_t)mode1rxpwrdn2mfine << 24) | ((uint32_t)mode1rxpwrdn2m << 16) | ((uint32_t)mode1rxpwrup2mfine << 8) | ((uint32_t)mode1rxpwrup2m << 0));
}

__INLINE void chsd_mode1rxpwr2m_unpack(uint8_t* mode1rxpwrdn2mfine, uint8_t* mode1rxpwrdn2m, uint8_t* mode1rxpwrup2mfine, uint8_t* mode1rxpwrup2m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR);

    *mode1rxpwrdn2mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode1rxpwrdn2m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode1rxpwrup2mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode1rxpwrup2m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t chsd_mode1rxpwr2m_mode1rxpwrdn2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode1rxpwr2m_mode1rxpwrdn2m_fine_setf(uint8_t mode1rxpwrdn2mfine)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrdn2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode1rxpwrdn2mfine << 24));
}

__INLINE uint8_t chsd_mode1rxpwr2m_mode1rxpwrdn2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode1rxpwr2m_mode1rxpwrdn2m_setf(uint8_t mode1rxpwrdn2m)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrdn2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode1rxpwrdn2m << 16));
}

__INLINE uint8_t chsd_mode1rxpwr2m_mode1rxpwrup2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode1rxpwr2m_mode1rxpwrup2m_fine_setf(uint8_t mode1rxpwrup2mfine)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrup2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode1rxpwrup2mfine << 8));
}

__INLINE uint8_t chsd_mode1rxpwr2m_mode1rxpwrup2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void chsd_mode1rxpwr2m_mode1rxpwrup2m_setf(uint8_t mode1rxpwrup2m)
{
    ASSERT_ERR((((uint32_t)mode1rxpwrup2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_BT_WR(CHSD_MODE1RXPWR2M_ADDR, (REG_BT_RD(CHSD_MODE1RXPWR2M_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)mode1rxpwrup2m << 0));
}

/**
 * @brief MODE1CSSYNCDLY2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24   MODE1RXCSSYNCDLY2M_FINE   0x0
 *  22:16   MODE1RXCSSYNCDLY2M   0x0
 *  13:08   MODE1TXCSSYNCDLY2M_FINE   0x0
 *  06:00   MODE1TXCSSYNCDLY2M   0x0
 * </pre>
 */
#define CHSD_MODE1CSSYNCDLY2M_ADDR   0xD0221868
#define CHSD_MODE1CSSYNCDLY2M_OFFSET 0x00000068
#define CHSD_MODE1CSSYNCDLY2M_INDEX  0x0000001A
#define CHSD_MODE1CSSYNCDLY2M_RESET  0x00000000

__INLINE uint32_t chsd_mode1cssyncdly2m_get(void)
{
    return REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR);
}

__INLINE void chsd_mode1cssyncdly2m_set(uint32_t value)
{
    REG_BT_WR(CHSD_MODE1CSSYNCDLY2M_ADDR, value);
}

// field definitions
#define CHSD_MODE1RXCSSYNCDLY2M_FINE_MASK   ((uint32_t)0x3F000000)
#define CHSD_MODE1RXCSSYNCDLY2M_FINE_LSB    24
#define CHSD_MODE1RXCSSYNCDLY2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1RXCSSYNCDLY2M_MASK        ((uint32_t)0x007F0000)
#define CHSD_MODE1RXCSSYNCDLY2M_LSB         16
#define CHSD_MODE1RXCSSYNCDLY2M_WIDTH       ((uint32_t)0x00000007)
#define CHSD_MODE1TXCSSYNCDLY2M_FINE_MASK   ((uint32_t)0x00003F00)
#define CHSD_MODE1TXCSSYNCDLY2M_FINE_LSB    8
#define CHSD_MODE1TXCSSYNCDLY2M_FINE_WIDTH  ((uint32_t)0x00000006)
#define CHSD_MODE1TXCSSYNCDLY2M_MASK        ((uint32_t)0x0000007F)
#define CHSD_MODE1TXCSSYNCDLY2M_LSB         0
#define CHSD_MODE1TXCSSYNCDLY2M_WIDTH       ((uint32_t)0x00000007)

#define CHSD_MODE1RXCSSYNCDLY2M_FINE_RST    0x0
#define CHSD_MODE1RXCSSYNCDLY2M_RST         0x0
#define CHSD_MODE1TXCSSYNCDLY2M_FINE_RST    0x0
#define CHSD_MODE1TXCSSYNCDLY2M_RST         0x0

__INLINE void chsd_mode1cssyncdly2m_pack(uint8_t mode1rxcssyncdly2mfine, uint8_t mode1rxcssyncdly2m, uint8_t mode1txcssyncdly2mfine, uint8_t mode1txcssyncdly2m)
{
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)mode1txcssyncdly2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    ASSERT_ERR((((uint32_t)mode1txcssyncdly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY2M_ADDR,  ((uint32_t)mode1rxcssyncdly2mfine << 24) | ((uint32_t)mode1rxcssyncdly2m << 16) | ((uint32_t)mode1txcssyncdly2mfine << 8) | ((uint32_t)mode1txcssyncdly2m << 0));
}

__INLINE void chsd_mode1cssyncdly2m_unpack(uint8_t* mode1rxcssyncdly2mfine, uint8_t* mode1rxcssyncdly2m, uint8_t* mode1txcssyncdly2mfine, uint8_t* mode1txcssyncdly2m)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR);

    *mode1rxcssyncdly2mfine = (localVal & ((uint32_t)0x3F000000)) >> 24;
    *mode1rxcssyncdly2m = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *mode1txcssyncdly2mfine = (localVal & ((uint32_t)0x00003F00)) >> 8;
    *mode1txcssyncdly2m = (localVal & ((uint32_t)0x0000007F)) >> 0;
}

__INLINE uint8_t chsd_mode1cssyncdly2m_mode1rxcssyncdly2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x3F000000)) >> 24);
}

__INLINE void chsd_mode1cssyncdly2m_mode1rxcssyncdly2m_fine_setf(uint8_t mode1rxcssyncdly2mfine)
{
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly2mfine << 24) & ~((uint32_t)0x3F000000)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR) & ~((uint32_t)0x3F000000)) | ((uint32_t)mode1rxcssyncdly2mfine << 24));
}

__INLINE uint8_t chsd_mode1cssyncdly2m_mode1rxcssyncdly2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void chsd_mode1cssyncdly2m_mode1rxcssyncdly2m_setf(uint8_t mode1rxcssyncdly2m)
{
    ASSERT_ERR((((uint32_t)mode1rxcssyncdly2m << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)mode1rxcssyncdly2m << 16));
}

__INLINE uint8_t chsd_mode1cssyncdly2m_mode1txcssyncdly2m_fine_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x00003F00)) >> 8);
}

__INLINE void chsd_mode1cssyncdly2m_mode1txcssyncdly2m_fine_setf(uint8_t mode1txcssyncdly2mfine)
{
    ASSERT_ERR((((uint32_t)mode1txcssyncdly2mfine << 8) & ~((uint32_t)0x00003F00)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR) & ~((uint32_t)0x00003F00)) | ((uint32_t)mode1txcssyncdly2mfine << 8));
}

__INLINE uint8_t chsd_mode1cssyncdly2m_mode1txcssyncdly2m_getf(void)
{
    uint32_t localVal = REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__INLINE void chsd_mode1cssyncdly2m_mode1txcssyncdly2m_setf(uint8_t mode1txcssyncdly2m)
{
    ASSERT_ERR((((uint32_t)mode1txcssyncdly2m << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_BT_WR(CHSD_MODE1CSSYNCDLY2M_ADDR, (REG_BT_RD(CHSD_MODE1CSSYNCDLY2M_ADDR) & ~((uint32_t)0x0000007F)) | ((uint32_t)mode1txcssyncdly2m << 0));
}

/**
 * @brief HDT_CNTL2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:24      reg_hdt_txpwrdn   0x7
 *  23:16   reg_hdt_sync_position   0x0
 *  15:08      reg_hdt_rxpwrup   0x37
 *  07:00      reg_hdt_txpwrup   0x32
 * </pre>
 */
#define BES_HDT_CNTL2_ADDR   (BT_CORE_BASE_ADDR + 0x1408)
#define BES_HDT_CNTL2_OFFSET 0x00000008
#define BES_HDT_CNTL2_INDEX  0x00000002
#define BES_HDT_CNTL2_RESET  0x07003732

__INLINE uint32_t bes_hdt_cntl2_get(void)
{
    return REG_PL_RD(BES_HDT_CNTL2_ADDR);
}

__INLINE void bes_hdt_cntl2_set(uint32_t value)
{
    REG_PL_WR(BES_HDT_CNTL2_ADDR, value);
}

// field definitions
#define BES_REG_HDT_TXPWRDN_MASK         ((uint32_t)0x7F000000)
#define BES_REG_HDT_TXPWRDN_LSB          24
#define BES_REG_HDT_TXPWRDN_WIDTH        ((uint32_t)0x00000007)
#define BES_REG_HDT_SYNC_POSITION_MASK   ((uint32_t)0x00FF0000)
#define BES_REG_HDT_SYNC_POSITION_LSB    16
#define BES_REG_HDT_SYNC_POSITION_WIDTH  ((uint32_t)0x00000008)
#define BES_REG_HDT_RXPWRUP_MASK         ((uint32_t)0x0000FF00)
#define BES_REG_HDT_RXPWRUP_LSB          8
#define BES_REG_HDT_RXPWRUP_WIDTH        ((uint32_t)0x00000008)
#define BES_REG_HDT_TXPWRUP_MASK         ((uint32_t)0x000000FF)
#define BES_REG_HDT_TXPWRUP_LSB          0
#define BES_REG_HDT_TXPWRUP_WIDTH        ((uint32_t)0x00000008)

#define BES_REG_HDT_TXPWRDN_RST          0x7
#define BES_REG_HDT_SYNC_POSITION_RST    0x0
#define BES_REG_HDT_RXPWRUP_RST          0x37
#define BES_REG_HDT_TXPWRUP_RST          0x32

__INLINE void bes_hdt_cntl2_pack(uint8_t reghdttxpwrdn, uint8_t reghdtsyncposition, uint8_t reghdtrxpwrup, uint8_t reghdttxpwrup)
{
    ASSERT_ERR((((uint32_t)reghdttxpwrdn << 24) & ~((uint32_t)0x7F000000)) == 0);
    ASSERT_ERR((((uint32_t)reghdtsyncposition << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)reghdtrxpwrup << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)reghdttxpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDT_CNTL2_ADDR,  ((uint32_t)reghdttxpwrdn << 24) | ((uint32_t)reghdtsyncposition << 16) | ((uint32_t)reghdtrxpwrup << 8) | ((uint32_t)reghdttxpwrup << 0));
}

__INLINE void bes_hdt_cntl2_unpack(uint8_t* reghdttxpwrdn, uint8_t* reghdtsyncposition, uint8_t* reghdtrxpwrup, uint8_t* reghdttxpwrup)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL2_ADDR);

    *reghdttxpwrdn = (localVal & ((uint32_t)0x7F000000)) >> 24;
    *reghdtsyncposition = (localVal & ((uint32_t)0x00FF0000)) >> 16;
    *reghdtrxpwrup = (localVal & ((uint32_t)0x0000FF00)) >> 8;
    *reghdttxpwrup = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t bes_hdt_cntl2_reg_hdt_txpwrdn_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL2_ADDR);
    return ((localVal & ((uint32_t)0x7F000000)) >> 24);
}

__INLINE void bes_hdt_cntl2_reg_hdt_txpwrdn_setf(uint8_t reghdttxpwrdn)
{
    ASSERT_ERR((((uint32_t)reghdttxpwrdn << 24) & ~((uint32_t)0x7F000000)) == 0);
    REG_PL_WR(BES_HDT_CNTL2_ADDR, (REG_PL_RD(BES_HDT_CNTL2_ADDR) & ~((uint32_t)0x7F000000)) | ((uint32_t)reghdttxpwrdn << 24));
}

__INLINE uint8_t bes_hdt_cntl2_reg_hdt_sync_position_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL2_ADDR);
    return ((localVal & ((uint32_t)0x00FF0000)) >> 16);
}

__INLINE void bes_hdt_cntl2_reg_hdt_sync_position_setf(uint8_t reghdtsyncposition)
{
    ASSERT_ERR((((uint32_t)reghdtsyncposition << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BES_HDT_CNTL2_ADDR, (REG_PL_RD(BES_HDT_CNTL2_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)reghdtsyncposition << 16));
}

__INLINE uint8_t bes_hdt_cntl2_reg_hdt_rxpwrup_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL2_ADDR);
    return ((localVal & ((uint32_t)0x0000FF00)) >> 8);
}

__INLINE void bes_hdt_cntl2_reg_hdt_rxpwrup_setf(uint8_t reghdtrxpwrup)
{
    ASSERT_ERR((((uint32_t)reghdtrxpwrup << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BES_HDT_CNTL2_ADDR, (REG_PL_RD(BES_HDT_CNTL2_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)reghdtrxpwrup << 8));
}

__INLINE uint8_t bes_hdt_cntl2_reg_hdt_txpwrup_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL2_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void bes_hdt_cntl2_reg_hdt_txpwrup_setf(uint8_t reghdttxpwrup)
{
    ASSERT_ERR((((uint32_t)reghdttxpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDT_CNTL2_ADDR, (REG_PL_RD(BES_HDT_CNTL2_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)reghdttxpwrup << 0));
}

/**
 * @brief HDT_CNTL3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  22:16    reg_hdt_txpathdly   0x2
 *  15:08     reg_hdt_rfrxtmda   0x0
 *  07:00    reg_hdt_rxpathdly   0xE
 * </pre>
 */
#define BES_HDT_CNTL3_ADDR   (BT_CORE_BASE_ADDR + 0x140C)
#define BES_HDT_CNTL3_OFFSET 0x0000000C
#define BES_HDT_CNTL3_INDEX  0x00000003
#define BES_HDT_CNTL3_RESET  0x0002000E

__INLINE uint32_t bes_hdt_cntl3_get(void)
{
    return REG_PL_RD(BES_HDT_CNTL3_ADDR);
}

__INLINE void bes_hdt_cntl3_set(uint32_t value)
{
    REG_PL_WR(BES_HDT_CNTL3_ADDR, value);
}

// field definitions
#define BES_REG_HDT_TXPATHDLY_MASK   ((uint32_t)0x007F0000)
#define BES_REG_HDT_TXPATHDLY_LSB    16
#define BES_REG_HDT_TXPATHDLY_WIDTH  ((uint32_t)0x00000007)
#define BES_REG_HDT_RFRXTMDA_MASK    ((uint32_t)0x0000FF00)
#define BES_REG_HDT_RFRXTMDA_LSB     8
#define BES_REG_HDT_RFRXTMDA_WIDTH   ((uint32_t)0x00000008)
#define BES_REG_HDT_RXPATHDLY_MASK   ((uint32_t)0x000000FF)
#define BES_REG_HDT_RXPATHDLY_LSB    0
#define BES_REG_HDT_RXPATHDLY_WIDTH  ((uint32_t)0x00000008)

#define BES_REG_HDT_TXPATHDLY_RST    0x2
#define BES_REG_HDT_RFRXTMDA_RST     0x0
#define BES_REG_HDT_RXPATHDLY_RST    0xE

__INLINE void bes_hdt_cntl3_pack(uint8_t reghdttxpathdly, uint8_t reghdtrfrxtmda, uint8_t reghdtrxpathdly)
{
    ASSERT_ERR((((uint32_t)reghdttxpathdly << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)reghdtrfrxtmda << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)reghdtrxpathdly << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDT_CNTL3_ADDR,  ((uint32_t)reghdttxpathdly << 16) | ((uint32_t)reghdtrfrxtmda << 8) | ((uint32_t)reghdtrxpathdly << 0));
}

__INLINE void bes_hdt_cntl3_unpack(uint8_t* reghdttxpathdly, uint8_t* reghdtrfrxtmda, uint8_t* reghdtrxpathdly)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL3_ADDR);

    *reghdttxpathdly = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *reghdtrfrxtmda = (localVal & ((uint32_t)0x0000FF00)) >> 8;
    *reghdtrxpathdly = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t bes_hdt_cntl3_reg_hdt_txpathdly_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL3_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void bes_hdt_cntl3_reg_hdt_txpathdly_setf(uint8_t reghdttxpathdly)
{
    ASSERT_ERR((((uint32_t)reghdttxpathdly << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_PL_WR(BES_HDT_CNTL3_ADDR, (REG_PL_RD(BES_HDT_CNTL3_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)reghdttxpathdly << 16));
}

__INLINE uint8_t bes_hdt_cntl3_reg_hdt_rfrxtmda_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL3_ADDR);
    return ((localVal & ((uint32_t)0x0000FF00)) >> 8);
}

__INLINE void bes_hdt_cntl3_reg_hdt_rfrxtmda_setf(uint8_t reghdtrfrxtmda)
{
    ASSERT_ERR((((uint32_t)reghdtrfrxtmda << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BES_HDT_CNTL3_ADDR, (REG_PL_RD(BES_HDT_CNTL3_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)reghdtrfrxtmda << 8));
}

__INLINE uint8_t bes_hdt_cntl3_reg_hdt_rxpathdly_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDT_CNTL3_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void bes_hdt_cntl3_reg_hdt_rxpathdly_setf(uint8_t reghdtrxpathdly)
{
    ASSERT_ERR((((uint32_t)reghdtrxpathdly << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDT_CNTL3_ADDR, (REG_PL_RD(BES_HDT_CNTL3_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)reghdtrxpathdly << 0));
}

/**
 * @brief HDTP_REDIODLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24              txpwrdn   0xD
 *  23:16        sync_position   0x0
 *  15:08              rxpwrup   0x37
 *  07:00              txpwrup   0x32
 * </pre>
 */
#define BES_HDTP_REDIODLY_ADDR   (BT_CORE_BASE_ADDR + 0x166C)
#define BES_HDTP_REDIODLY_OFFSET 0x0000026C
#define BES_HDTP_REDIODLY_INDEX  0x0000009B
#define BES_HDTP_REDIODLY_RESET  0x0D003732

__INLINE uint32_t bes_hdtp_rediodly_get(void)
{
    return REG_PL_RD(BES_HDTP_REDIODLY_ADDR);
}

__INLINE void bes_hdtp_rediodly_set(uint32_t value)
{
    REG_PL_WR(BES_HDTP_REDIODLY_ADDR, value);
}

__INLINE void bes_hdtp_rediodly_pack(uint8_t txpwrdn, uint8_t syncposition, uint8_t rxpwrup, uint8_t txpwrup)
{
    ASSERT_ERR((((uint32_t)txpwrdn << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)syncposition << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)rxpwrup << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)txpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDTP_REDIODLY_ADDR,  ((uint32_t)txpwrdn << 24) | ((uint32_t)syncposition << 16) | ((uint32_t)rxpwrup << 8) | ((uint32_t)txpwrup << 0));
}

__INLINE void bes_hdtp_rediodly_unpack(uint8_t* txpwrdn, uint8_t* syncposition, uint8_t* rxpwrup, uint8_t* txpwrup)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_REDIODLY_ADDR);

    *txpwrdn = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *syncposition = (localVal & ((uint32_t)0x00FF0000)) >> 16;
    *rxpwrup = (localVal & ((uint32_t)0x0000FF00)) >> 8;
    *txpwrup = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t bes_hdtp_rediodly_txpwrdn_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_REDIODLY_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__INLINE void bes_hdtp_rediodly_txpwrdn_setf(uint8_t txpwrdn)
{
    ASSERT_ERR((((uint32_t)txpwrdn << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BES_HDTP_REDIODLY_ADDR, (REG_PL_RD(BES_HDTP_REDIODLY_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)txpwrdn << 24));
}

__INLINE uint8_t bes_hdtp_rediodly_sync_position_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_REDIODLY_ADDR);
    return ((localVal & ((uint32_t)0x00FF0000)) >> 16);
}

__INLINE void bes_hdtp_rediodly_sync_position_setf(uint8_t syncposition)
{
    ASSERT_ERR((((uint32_t)syncposition << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BES_HDTP_REDIODLY_ADDR, (REG_PL_RD(BES_HDTP_REDIODLY_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)syncposition << 16));
}

__INLINE uint8_t bes_hdtp_rediodly_rxpwrup_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_REDIODLY_ADDR);
    return ((localVal & ((uint32_t)0x0000FF00)) >> 8);
}

__INLINE void bes_hdtp_rediodly_rxpwrup_setf(uint8_t rxpwrup)
{
    ASSERT_ERR((((uint32_t)rxpwrup << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BES_HDTP_REDIODLY_ADDR, (REG_PL_RD(BES_HDTP_REDIODLY_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)rxpwrup << 8));
}

__INLINE uint8_t bes_hdtp_rediodly_txpwrup_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_REDIODLY_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void bes_hdtp_rediodly_txpwrup_setf(uint8_t txpwrup)
{
    ASSERT_ERR((((uint32_t)txpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDTP_REDIODLY_ADDR, (REG_PL_RD(BES_HDTP_REDIODLY_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)txpwrup << 0));
}

/**
 * @brief HDTP_PATHDLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:23       ctrl_rxpathdly   0x1
 *  22:16            txpathdly   0x2
 *  15:08             rfrxtmda   0x1
 *  07:00            rxpathdly   0x6
 * </pre>
 */
#define BES_HDTP_PATHDLY_ADDR   (BT_CORE_BASE_ADDR + 0x1670)
#define BES_HDTP_PATHDLY_OFFSET 0x00000270
#define BES_HDTP_PATHDLY_INDEX  0x0000009C
#define BES_HDTP_PATHDLY_RESET  0x00820106

__INLINE uint32_t bes_hdtp_pathdly_get(void)
{
    return REG_PL_RD(BES_HDTP_PATHDLY_ADDR);
}

__INLINE void bes_hdtp_pathdly_set(uint32_t value)
{
    REG_PL_WR(BES_HDTP_PATHDLY_ADDR, value);
}

// field definitions
#define BES_CTRL_RXPATHDLY_MASK   ((uint32_t)0x7F800000)
#define BES_CTRL_RXPATHDLY_LSB    23
#define BES_CTRL_RXPATHDLY_WIDTH  ((uint32_t)0x00000008)
#define BES_TXPATHDLY_MASK        ((uint32_t)0x007F0000)
#define BES_TXPATHDLY_LSB         16
#define BES_TXPATHDLY_WIDTH       ((uint32_t)0x00000007)
#define BES_RFRXTMDA_MASK         ((uint32_t)0x0000FF00)
#define BES_RFRXTMDA_LSB          8
#define BES_RFRXTMDA_WIDTH        ((uint32_t)0x00000008)
#define BES_RXPATHDLY_MASK        ((uint32_t)0x000000FF)
#define BES_RXPATHDLY_LSB         0
#define BES_RXPATHDLY_WIDTH       ((uint32_t)0x00000008)

#define BES_CTRL_RXPATHDLY_RST    0x1
#define BES_TXPATHDLY_RST         0x2
#define BES_RFRXTMDA_RST          0x1
#define BES_RXPATHDLY_RST         0x6

__INLINE void bes_hdtp_pathdly_pack(uint8_t ctrlrxpathdly, uint8_t txpathdly, uint8_t rfrxtmda, uint8_t rxpathdly)
{
    ASSERT_ERR((((uint32_t)ctrlrxpathdly << 23) & ~((uint32_t)0x7F800000)) == 0);
    ASSERT_ERR((((uint32_t)txpathdly << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)rfrxtmda << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)rxpathdly << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDTP_PATHDLY_ADDR,  ((uint32_t)ctrlrxpathdly << 23) | ((uint32_t)txpathdly << 16) | ((uint32_t)rfrxtmda << 8) | ((uint32_t)rxpathdly << 0));
}

__INLINE void bes_hdtp_pathdly_unpack(uint8_t* ctrlrxpathdly, uint8_t* txpathdly, uint8_t* rfrxtmda, uint8_t* rxpathdly)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_PATHDLY_ADDR);

    *ctrlrxpathdly = (localVal & ((uint32_t)0x7F800000)) >> 23;
    *txpathdly = (localVal & ((uint32_t)0x007F0000)) >> 16;
    *rfrxtmda = (localVal & ((uint32_t)0x0000FF00)) >> 8;
    *rxpathdly = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__INLINE uint8_t bes_hdtp_pathdly_ctrl_rxpathdly_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_PATHDLY_ADDR);
    return ((localVal & ((uint32_t)0x7F800000)) >> 23);
}

__INLINE void bes_hdtp_pathdly_ctrl_rxpathdly_setf(uint8_t ctrlrxpathdly)
{
    ASSERT_ERR((((uint32_t)ctrlrxpathdly << 23) & ~((uint32_t)0x7F800000)) == 0);
    REG_PL_WR(BES_HDTP_PATHDLY_ADDR, (REG_PL_RD(BES_HDTP_PATHDLY_ADDR) & ~((uint32_t)0x7F800000)) | ((uint32_t)ctrlrxpathdly << 23));
}

__INLINE uint8_t bes_hdtp_pathdly_txpathdly_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_PATHDLY_ADDR);
    return ((localVal & ((uint32_t)0x007F0000)) >> 16);
}

__INLINE void bes_hdtp_pathdly_txpathdly_setf(uint8_t txpathdly)
{
    ASSERT_ERR((((uint32_t)txpathdly << 16) & ~((uint32_t)0x007F0000)) == 0);
    REG_PL_WR(BES_HDTP_PATHDLY_ADDR, (REG_PL_RD(BES_HDTP_PATHDLY_ADDR) & ~((uint32_t)0x007F0000)) | ((uint32_t)txpathdly << 16));
}

__INLINE uint8_t bes_hdtp_pathdly_rfrxtmda_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_PATHDLY_ADDR);
    return ((localVal & ((uint32_t)0x0000FF00)) >> 8);
}

__INLINE void bes_hdtp_pathdly_rfrxtmda_setf(uint8_t rfrxtmda)
{
    ASSERT_ERR((((uint32_t)rfrxtmda << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BES_HDTP_PATHDLY_ADDR, (REG_PL_RD(BES_HDTP_PATHDLY_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)rfrxtmda << 8));
}

__INLINE uint8_t bes_hdtp_pathdly_rxpathdly_getf(void)
{
    uint32_t localVal = REG_PL_RD(BES_HDTP_PATHDLY_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__INLINE void bes_hdtp_pathdly_rxpathdly_setf(uint8_t rxpathdly)
{
    ASSERT_ERR((((uint32_t)rxpathdly << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_HDTP_PATHDLY_ADDR, (REG_PL_RD(BES_HDTP_PATHDLY_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)rxpathdly << 0));
}

/**
 * @brief MODE2TXPWR2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24         CHSDRDTONE2M   0x0
 *  23:16         CHSDRDSYNC2M   0x0
 *  15:08         CHSDRDTONE1M   0x0
 *  07:00         CHSDRDSYNC1M   0x0
 * </pre>
 */
#define CHSD_RD_TIME_ADDR   0xD02218E4
#define CHSD_RD_TIME_OFFSET 0x000000E4
#define CHSD_RD_TIME_INDEX  0x00000039
#define CHSD_RD_TIME_RESET  0x00000000

__INLINE uint32_t chsd_rdtime_get(void)
{
    return REG_BT_RD(CHSD_RD_TIME_ADDR);
}

__INLINE void chsd_rdtime_set(uint32_t value)
{
    REG_BT_WR(CHSD_RD_TIME_ADDR, value);
}

/**
 * @brief REG_HDT_BIS_FARX_WAIT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:24    reg_hbhdt_txpwrdn   0x0
 *  23:16   reg_hbhdt_sync_position   0x0
 *  15:08    reg_hbhdt_rxpwrup   0x0
 *  07:00    reg_hbhdt_txpwrup   0x0
 * </pre>
 */
#define BES_REG_HDT_BIS_FARX_WAIT_ADDR   0xD0221760
__STATIC_FORCEINLINE void bes_reg_hdt_bis_farx_wait_pack(uint8_t reghbhdttxpwrdn, uint8_t reghbhdtsyncposition, uint8_t reghbhdtrxpwrup, uint8_t reghbhdttxpwrup)
{
    ASSERT_ERR((((uint32_t)reghbhdttxpwrdn << 24) & ~((uint32_t)0x7F000000)) == 0);
    ASSERT_ERR((((uint32_t)reghbhdtsyncposition << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)reghbhdtrxpwrup << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)reghbhdttxpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_REG_HDT_BIS_FARX_WAIT_ADDR,  ((uint32_t)reghbhdttxpwrdn << 24) | ((uint32_t)reghbhdtsyncposition << 16) | ((uint32_t)reghbhdtrxpwrup << 8) | ((uint32_t)reghbhdttxpwrup << 0));
}

__INLINE void bes_reg_hdt_bis_farx_wait_reg_hbhdt_txpwrdn_setf(uint8_t reghbhdttxpwrdn)
{
    ASSERT_ERR((((uint32_t)reghbhdttxpwrdn << 24) & ~((uint32_t)0x7F000000)) == 0);
    REG_PL_WR(BES_REG_HDT_BIS_FARX_WAIT_ADDR, (REG_PL_RD(BES_REG_HDT_BIS_FARX_WAIT_ADDR) & ~((uint32_t)0x7F000000)) | ((uint32_t)reghbhdttxpwrdn << 24));
}

__INLINE void bes_reg_hdt_bis_farx_wait_reg_hbhdt_sync_position_setf(uint8_t reghbhdtsyncposition)
{
    ASSERT_ERR((((uint32_t)reghbhdtsyncposition << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BES_REG_HDT_BIS_FARX_WAIT_ADDR, (REG_PL_RD(BES_REG_HDT_BIS_FARX_WAIT_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)reghbhdtsyncposition << 16));
}

__INLINE void bes_reg_hdt_bis_farx_wait_reg_hbhdt_rxpwrup_setf(uint8_t reghbhdtrxpwrup)
{
    ASSERT_ERR((((uint32_t)reghbhdtrxpwrup << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BES_REG_HDT_BIS_FARX_WAIT_ADDR, (REG_PL_RD(BES_REG_HDT_BIS_FARX_WAIT_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)reghbhdtrxpwrup << 8));
}

__INLINE void bes_reg_hdt_bis_farx_wait_reg_hbhdt_txpwrup_setf(uint8_t reghbhdttxpwrup)
{
    ASSERT_ERR((((uint32_t)reghbhdttxpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_REG_HDT_BIS_FARX_WAIT_ADDR, (REG_PL_RD(BES_REG_HDT_BIS_FARX_WAIT_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)reghbhdttxpwrup << 0));
}

/**
 * @brief RFUSE_CONTROL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28      reg_dly_fetch_tx_time[30:27]   0x0
 *  27:26            reg_bypass_snerr        0x0
 *  25            reg_delay_fetch_tx_en      0x0
 *  24            reg_5g_6g_en               0x0
 *  23            reg_5g_6g_en_dr            0x0
 *  22:20       reg_rxnexgtrig[22:20]       0x0
 *  19:17       reg_txnegtrig_num[19:17]    0x0
 *  16            reg_rxpostrig_num_h       0x0
 *  15            reg_txpostrig_num_h       0x0
 *  14            em_ready_mode              0x0
 *  13            adv_monitor_en             0x0
 *  12            reg_chsd_rstn_en           0x0
 *  11:4        reg_chsd_enable_cnt[11:4]   0x0
 *  3            reg_tesco_no_started_fix    0x0
 *  2            reg_pkntcnt_usecswinsz_org  0x0
 *  1:0          reg_hdt_bs_rxpadding_mode[1:0] 0x0
 * </pre>
 */
#define RFUSE_CONTROL_ADDR   0xD02215EC
#define RFUSE_CONTROL_OFFSET 0x000000EC
#define RFUSE_CONTROL_INDEX  0x0000003A
#define RFUSE_CONTROL_RESET  0x00000000

__STATIC_FORCEINLINE void rfuse_control_pack(uint32_t reg_dly_fetch_tx_time, uint8_t reg_bypass_snerr, uint8_t reg_delay_fetch_tx_en, uint8_t reg_5g_6g_en, uint8_t reg_5g_6g_en_dr, uint32_t reg_rxnexgtrig, uint32_t reg_txnegtrig_num, uint8_t reg_rxpostrig_num_h, uint8_t reg_txpostrig_num_h, uint8_t em_ready_mode, uint8_t adv_monitor_en, uint8_t reg_chsd_rstn_en, uint16_t reg_chsd_enable_cnt, uint8_t reg_tesco_no_started_fix, uint8_t reg_pkntcnt_usecswinsz_org, uint16_t reg_hdt_bs_rxpadding_mode)
{
    ASSERT_ERR((((uint32_t)reg_dly_fetch_tx_time << 28) & ~((uint32_t)0xF0000000)) == 0);
    ASSERT_ERR((((uint32_t)reg_bypass_snerr << 26) & ~((uint32_t)0x0C000000)) == 0);
    ASSERT_ERR((((uint32_t)reg_delay_fetch_tx_en << 25) & ~((uint32_t)0x02000000)) == 0);
    ASSERT_ERR((((uint32_t)reg_5g_6g_en << 24) & ~((uint32_t)0x01000000)) == 0);
    ASSERT_ERR((((uint32_t)reg_5g_6g_en_dr << 23) & ~((uint32_t)0x00800000)) == 0);
    ASSERT_ERR((((uint32_t)reg_rxnexgtrig << 20) & ~((uint32_t)0x00700000)) == 0);
    ASSERT_ERR((((uint32_t)reg_txnegtrig_num << 17) & ~((uint32_t)0x000E0000)) == 0);
    ASSERT_ERR((((uint32_t)reg_rxpostrig_num_h << 16) & ~((uint32_t)0x00010000)) == 0);
    ASSERT_ERR((((uint32_t)reg_txpostrig_num_h << 15) & ~((uint32_t)0x00008000)) == 0);
    ASSERT_ERR((((uint32_t)em_ready_mode << 14) & ~((uint32_t)0x00004000)) == 0);
    ASSERT_ERR((((uint32_t)adv_monitor_en << 13) & ~((uint32_t)0x00002000)) == 0);
    ASSERT_ERR((((uint32_t)reg_chsd_rstn_en << 12) & ~((uint32_t)0x00001000)) == 0);
    ASSERT_ERR((((uint32_t)reg_chsd_enable_cnt << 4) & ~((uint32_t)0x00000FF0)) == 0);
    ASSERT_ERR((((uint32_t)reg_tesco_no_started_fix << 3) & ~((uint32_t)0x00000008)) == 0);
    ASSERT_ERR((((uint32_t)reg_pkntcnt_usecswinsz_org << 2) & ~((uint32_t)0x00000004)) == 0);
    ASSERT_ERR((((uint32_t)reg_hdt_bs_rxpadding_mode << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, ((uint32_t)reg_dly_fetch_tx_time << 28) | ((uint32_t)reg_bypass_snerr << 26) | ((uint32_t)reg_delay_fetch_tx_en << 25) | ((uint32_t)reg_5g_6g_en << 24) | ((uint32_t)reg_5g_6g_en_dr << 23) | ((uint32_t)reg_rxnexgtrig << 20) | ((uint32_t)reg_txnegtrig_num << 17) | ((uint32_t)reg_rxpostrig_num_h << 16) | ((uint32_t)reg_txpostrig_num_h << 15) | ((uint32_t)em_ready_mode << 14) | ((uint32_t)adv_monitor_en << 13) | ((uint32_t)reg_chsd_rstn_en << 12) | ((uint32_t)reg_chsd_enable_cnt << 4) | ((uint32_t)reg_tesco_no_started_fix << 3) | ((uint32_t)reg_pkntcnt_usecswinsz_org << 2) | ((uint32_t)reg_hdt_bs_rxpadding_mode << 0));
}

__INLINE void rfuse_control_reg_dly_fetch_tx_time_setf(uint32_t reg_dly_fetch_tx_time)
{
    ASSERT_ERR((((uint32_t)reg_dly_fetch_tx_time << 28) & ~((uint32_t)0xF0000000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0xF0000000)) | ((uint32_t)reg_dly_fetch_tx_time << 28));
}

__INLINE void rfuse_control_reg_bypass_snerr_setf(uint8_t reg_bypass_snerr)
{
    ASSERT_ERR((((uint32_t)reg_bypass_snerr << 26) & ~((uint32_t)0x0C000000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x0C000000)) | ((uint32_t)reg_bypass_snerr << 26));
}

__INLINE void rfuse_control_reg_delay_fetch_tx_en_setf(uint8_t reg_delay_fetch_tx_en)
{
    ASSERT_ERR((((uint32_t)reg_delay_fetch_tx_en << 25) & ~((uint32_t)0x02000000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x02000000)) | ((uint32_t)reg_delay_fetch_tx_en << 25));
}

__INLINE void rfuse_control_reg_5g_6g_en_setf(uint8_t reg_5g_6g_en)
{
    ASSERT_ERR((((uint32_t)reg_5g_6g_en << 24) & ~((uint32_t)0x01000000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x01000000)) | ((uint32_t)reg_5g_6g_en << 24));
}

__INLINE void rfuse_control_reg_5g_6g_en_dr_setf(uint8_t reg_5g_6g_en_dr)
{
    ASSERT_ERR((((uint32_t)reg_5g_6g_en_dr << 23) & ~((uint32_t)0x00800000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00800000)) | ((uint32_t)reg_5g_6g_en_dr << 23));
}

__INLINE void rfuse_control_reg_rxnexgtrig_setf(uint32_t reg_rxnexgtrig)
{
    ASSERT_ERR((((uint32_t)reg_rxnexgtrig << 20) & ~((uint32_t)0x00700000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00700000)) | ((uint32_t)reg_rxnexgtrig << 20));
}

__INLINE void rfuse_control_reg_txnegtrig_num_setf(uint32_t reg_txnegtrig_num)
{
    ASSERT_ERR((((uint32_t)reg_txnegtrig_num << 17) & ~((uint32_t)0x000E0000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x000E0000)) | ((uint32_t)reg_txnegtrig_num << 17));
}

__INLINE void rfuse_control_reg_rxpostrig_num_h_setf(uint8_t reg_rxpostrig_num_h)
{
    ASSERT_ERR((((uint32_t)reg_rxpostrig_num_h << 16) & ~((uint32_t)0x00010000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00010000)) | ((uint32_t)reg_rxpostrig_num_h << 16));
}

__INLINE void rfuse_control_reg_txpostrig_num_h_setf(uint8_t reg_txpostrig_num_h)
{
    ASSERT_ERR((((uint32_t)reg_txpostrig_num_h << 15) & ~((uint32_t)0x00008000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00008000)) | ((uint32_t)reg_txpostrig_num_h << 15));
}

__INLINE void rfuse_control_em_ready_mode_setf(uint8_t em_ready_mode)
{
    ASSERT_ERR((((uint32_t)em_ready_mode << 14) & ~((uint32_t)0x00004000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00004000)) | ((uint32_t)em_ready_mode << 14));
}

__INLINE void rfuse_control_adv_monitor_en_setf(uint8_t adv_monitor_en)
{
    ASSERT_ERR((((uint32_t)adv_monitor_en << 13) & ~((uint32_t)0x00002000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00002000)) | ((uint32_t)adv_monitor_en << 13));
}

__INLINE void rfuse_control_reg_chsd_rstn_en_setf(uint8_t reg_chsd_rstn_en)
{
    ASSERT_ERR((((uint32_t)reg_chsd_rstn_en << 12) & ~((uint32_t)0x00001000)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00001000)) | ((uint32_t)reg_chsd_rstn_en << 12));
}

__INLINE void rfuse_control_reg_chsd_enable_cnt_setf(uint16_t reg_chsd_enable_cnt)
{
    ASSERT_ERR((((uint32_t)reg_chsd_enable_cnt << 4) & ~((uint32_t)0x00000FF0)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00000FF0)) | ((uint32_t)reg_chsd_enable_cnt << 4));
}

__INLINE void rfuse_control_reg_tesco_no_started_fix_setf(uint8_t reg_tesco_no_started_fix)
{
    ASSERT_ERR((((uint32_t)reg_tesco_no_started_fix << 3) & ~((uint32_t)0x00000008)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00000008)) | ((uint32_t)reg_tesco_no_started_fix << 3));
}

__INLINE void rfuse_control_reg_pkntcnt_usecswinsz_org_setf(uint8_t reg_pkntcnt_usecswinsz_org)
{
    ASSERT_ERR((((uint32_t)reg_pkntcnt_usecswinsz_org << 2) & ~((uint32_t)0x00000004)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00000004)) | ((uint32_t)reg_pkntcnt_usecswinsz_org << 2));
}

__INLINE void rfuse_control_reg_hdt_bs_rxpadding_mode_setf(uint16_t reg_hdt_bs_rxpadding_mode)
{
    ASSERT_ERR((((uint32_t)reg_hdt_bs_rxpadding_mode << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_PL_WR(RFUSE_CONTROL_ADDR, (REG_PL_RD(RFUSE_CONTROL_ADDR) & ~((uint32_t)0x00000003)) | ((uint32_t)reg_hdt_bs_rxpadding_mode << 0));
}
#endif//__BT_1505_REG_MAP_H__
