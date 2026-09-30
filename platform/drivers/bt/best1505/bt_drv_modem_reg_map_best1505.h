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
#include "bt_drv.h"

#ifndef ASSERT_ERR
#define ASSERT_ERR(cond)                             { if (!(cond)) { BT_DRV_TRACE(2,"line is %d file is %s", __LINE__, __FILE__); } }
#endif

#define REG_RPL_WR(reg, mask, shift, v)\
                                                do{ \
                                                    volatile unsigned int tmp = *(volatile unsigned int *)(reg); \
                                                    tmp &= ~mask; \
                                                    tmp |= (v<<shift); \
                                                    *(volatile unsigned int *)(reg) = tmp; \
                                                }while(0)

#define DPD_AMP0_ADDR        0xD0380000
#define DPD_AMP1_ADDR        0xD0380200
#define DPD_AMP2_ADDR        0xD0380400
#define DPD_LIM_AMP_ADDR     0xD0380600
#define DPD_PH0_ADDR         0xD0380800
#define DPD_PH1_ADDR         0xD0380A00
#define DPD_PH2_ADDR         0xD0380C00

#define DPD_TABLE_WRITE_EN   0xD0350034
#define DPD_DPD_EN           0xD0350038
#define DPD_TX_GAIN_DR       0xD0350648

#define CFG_BT_TEST_TXRX_REG0              0xD0350470
#define CFG_BT_TEST_TXRX_REG1              0xD0350474
#define CFG_BT_TEST_TXRX_REG2              0xD0350478
#define CFG_BT_TEST_TXRX_REG3              0xD035047C
#define CFG_BT_TEST_TXRX_REG4              0xD0350480
#define CFG_BT_TEST_TXRX_REG5              0xD0350484
#define CFG_BT_TEST_TXRX_REG6              0xD0350488
#define CFG_BT_TEST_TXRX_REG7              0xD035048C
#define CFG_BT_TEST_TXRX_REG8              0xD0350490

#define CFG_BT_TEST_TX_START_ADDR          0xD03504A0
#define CFG_BT_TEST_TX_END_ADDR            0xD03504A4
#define CFG_BT_TEST_RX_START_ADDR          0xD03504A8
#define CFG_BT_TEST_RX_END_ADDR            0xD03504AC

#define BT_TEST_TXRX_STATUS0               0xD03504B8

#define STAT_ACC_I_TX_DC_ACCL              0xD03504CC
#define STAT_ACC_Q_TX_DC_ACCL              0xD03504D0
#define STAT_ACC_I_SQUARE_TX_DC_ACCL       0xD03504D4
#define STAT_ACC_Q_SQUARE_TX_DC_ACCL       0xD03504D8
#define STAT_ACC_CNT_TX_DC_ACC             0xD03504DC

#define BESMDM_INT_TX_DCCOMP_BASE          0xD0350698

/**
 * @brief BW2M_RC_IF_VALUE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00     bw2m_rc_if_value   0x0
 * </pre>
 */
#define BESMDM_BW2M_RC_IF_VALUE_ADDR    0xD03500D0
#define BESMDM_BW_2M_RC_IF_VALUE_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_BW_2M_RC_IF_VALUE_LSB    0
__STATIC_FORCEINLINE void besmdm_bw_2m_rc_if_value_setf(uint32_t bw2mrcifvalue)
{
    ASSERT_ERR((((uint32_t)bw2mrcifvalue << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_BW2M_RC_IF_VALUE_ADDR, BESMDM_BW_2M_RC_IF_VALUE_MASK, BESMDM_BW_2M_RC_IF_VALUE_LSB, bw2mrcifvalue);
}

/**
 * @brief BW2M_RC_STEP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:00         bw2m_rc_step   0x0
 * </pre>
 */
#define BESMDM_BW2M_RC_STEP_ADDR    0xD035014C
#define BESMDM_BW_2M_RC_STEP_MASK   ((uint32_t)0x01FFFFFF)
#define BESMDM_BW_2M_RC_STEP_LSB    0
__STATIC_FORCEINLINE void besmdm_bw_2m_rc_step_setf(uint32_t bw2mrcstep)
{
    ASSERT_ERR((((uint32_t)bw2mrcstep << 0) & ~((uint32_t)0x01FFFFFF)) == 0);
    REG_RPL_WR(BESMDM_BW2M_RC_STEP_ADDR, BESMDM_BW_2M_RC_STEP_MASK, BESMDM_BW_2M_RC_STEP_LSB, bw2mrcstep);
}

/**
 * @brief BW2M_RC_CH_STEP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:00      bw2m_rc_ch_step   0x0
 * </pre>
 */
#define BESMDM_BW2M_RC_CH_STEP_ADDR   0xD0350154
#define BESMDM_BW_2M_RC_CH_STEP_MASK   ((uint32_t)0x000FFFFF)
#define BESMDM_BW_2M_RC_CH_STEP_LSB    0
__STATIC_FORCEINLINE void besmdm_bw_2m_rc_ch_step_setf(uint32_t bw2mrcchstep)
{
    ASSERT_ERR((((uint32_t)bw2mrcchstep << 0) & ~((uint32_t)0x000FFFFF)) == 0);
    REG_RPL_WR(BESMDM_BW2M_RC_CH_STEP_ADDR, BESMDM_BW_2M_RC_CH_STEP_MASK, BESMDM_BW_2M_RC_CH_STEP_LSB, bw2mrcchstep);
}

/**
 * @brief RX_ADC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:04     adc_clk_sel_bw4m   0x0
 *  03:02     adc_clk_sel_bw2m   0x0
 *  01:00    RX_ADC_CLOCK_RATE   0x0
 * </pre>
 */
#define BESMDM_RX_ADC_ADDR   0xD035015C
#define BESMDM_ADC_CLK_SEL_BW_4M_MASK   ((uint32_t)0x00000030)
#define BESMDM_ADC_CLK_SEL_BW_4M_LSB    4
#define BESMDM_ADC_CLK_SEL_BW_2M_MASK   ((uint32_t)0x0000000C)
#define BESMDM_ADC_CLK_SEL_BW_2M_LSB    2
#define BESMDM_RX_ADC_CLOCK_RATE_MASK   ((uint32_t)0x00000003)
#define BESMDM_RX_ADC_CLOCK_RATE_LSB    0
__STATIC_FORCEINLINE void besmdm_adc_clk_sel_bw_4m_setf(uint8_t adcclkselbw4m)
{
    ASSERT_ERR((((uint32_t)adcclkselbw4m << 4) & ~((uint32_t)0x00000030)) == 0);
    REG_RPL_WR(BESMDM_RX_ADC_ADDR, BESMDM_ADC_CLK_SEL_BW_4M_MASK, BESMDM_ADC_CLK_SEL_BW_4M_LSB, adcclkselbw4m);
}

__STATIC_FORCEINLINE void besmdm_adc_clk_sel_bw_2m_setf(uint8_t adcclkselbw2m)
{
    ASSERT_ERR((((uint32_t)adcclkselbw2m << 2) & ~((uint32_t)0x0000000C)) == 0);
    REG_RPL_WR(BESMDM_RX_ADC_ADDR, BESMDM_ADC_CLK_SEL_BW_2M_MASK, BESMDM_ADC_CLK_SEL_BW_2M_LSB, adcclkselbw2m);
}

__STATIC_FORCEINLINE void besmdm_rx_adc_clock_rate_setf(uint8_t rxadcclockrate)
{
    ASSERT_ERR((((uint32_t)rxadcclockrate << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_RPL_WR(BESMDM_RX_ADC_ADDR, BESMDM_RX_ADC_CLOCK_RATE_MASK, BESMDM_RX_ADC_CLOCK_RATE_LSB, rxadcclockrate);
}

/**
 * @brief RX_IQ_SWAP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16                rc_if   0x0
 *     15        gfsk_bits_out   0
 *     10        bt_psd_avg_en   0
 *     02           rx_iq_swap   0
 * </pre>
 */
#define BESMDM_RX_IQ_SWAP_ADDR   0xD0350240
#define BESMDM_RC_IF_MASK           ((uint32_t)0xFFFF0000)
#define BESMDM_RC_IF_LSB            16
#define BESMDM_GFSK_BITS_OUT_BIT    ((uint32_t)0x00008000)
#define BESMDM_GFSK_BITS_OUT_POS    15
#define BESMDM_BT_PSD_AVG_EN_BIT    ((uint32_t)0x00000400)
#define BESMDM_BT_PSD_AVG_EN_POS    10
#define BESMDM_RX_IQ_SWAP_BIT       ((uint32_t)0x00000004)
#define BESMDM_RX_IQ_SWAP_POS       2
__STATIC_FORCEINLINE void besmdm_rx_iq_swap_pack(uint16_t rcif, uint8_t gfskbitsout, uint8_t btpsdavgen, uint8_t rxiqswap)
{
    ASSERT_ERR((((uint32_t)rcif << 16) & ~((uint32_t)0xFFFF0000)) == 0);
    ASSERT_ERR((((uint32_t)gfskbitsout << 15) & ~((uint32_t)0x00008000)) == 0);
    ASSERT_ERR((((uint32_t)btpsdavgen << 10) & ~((uint32_t)0x00000400)) == 0);
    ASSERT_ERR((((uint32_t)rxiqswap << 2) & ~((uint32_t)0x00000004)) == 0);
    REG_RPL_WR(BESMDM_RX_IQ_SWAP_ADDR, BESMDM_RC_IF_MASK, BESMDM_RC_IF_LSB, rcif);
    REG_RPL_WR(BESMDM_RX_IQ_SWAP_ADDR, BESMDM_GFSK_BITS_OUT_BIT, BESMDM_GFSK_BITS_OUT_POS, gfskbitsout);
    REG_RPL_WR(BESMDM_RX_IQ_SWAP_ADDR, BESMDM_BT_PSD_AVG_EN_BIT, BESMDM_BT_PSD_AVG_EN_POS, btpsdavgen);
    REG_RPL_WR(BESMDM_RX_IQ_SWAP_ADDR, BESMDM_RX_IQ_SWAP_BIT, BESMDM_RX_IQ_SWAP_POS, rxiqswap);
}

__STATIC_FORCEINLINE void besmdm_rx_iq_swap_setf(uint8_t rxiqswap)
{
    ASSERT_ERR((((uint32_t)rxiqswap << 2) & ~((uint32_t)0x00000004)) == 0);
    REG_RPL_WR(BESMDM_RX_IQ_SWAP_ADDR, BESMDM_RX_IQ_SWAP_BIT, BESMDM_RX_IQ_SWAP_POS, rxiqswap);
}

/**
 * @brief RX_RATE_CONVERTER register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:00    rx_rate_converter   0x0
 * </pre>
 */
#define BESMDM_RX_RATE_CONVERTER_ADDR   0xD0350248
#define BESMDM_MDLL_CLK_SEL_BIT         ((uint32_t)0x80000000)
#define BESMDM_MDLL_CLK_SEL_POS         31
#define BESMDM_RX_RATE_CONVERTER_MASK   ((uint32_t)0x01FFFFFF)
#define BESMDM_RX_RATE_CONVERTER_LSB    0
__STATIC_FORCEINLINE void besmdm_rx_rate_converter_pack(uint8_t mdllclksel, uint32_t rxrateconverter)
{
    ASSERT_ERR((((uint32_t)mdllclksel << 31) & ~((uint32_t)0x80000000)) == 0);
    ASSERT_ERR((((uint32_t)rxrateconverter << 0) & ~((uint32_t)0x01FFFFFF)) == 0);
    REG_RPL_WR(BESMDM_RX_RATE_CONVERTER_ADDR,  BESMDM_MDLL_CLK_SEL_BIT, BESMDM_MDLL_CLK_SEL_POS, mdllclksel);
    REG_RPL_WR(BESMDM_RX_RATE_CONVERTER_ADDR,  BESMDM_RX_RATE_CONVERTER_MASK, BESMDM_RX_RATE_CONVERTER_LSB, rxrateconverter);
}

/**
 * @brief GFSK_DSG_DEN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00         gfsk_dsg_den   0x0
 * </pre>
 */
#define BESMDM_GFSK_DSG_DEN_ADDR   0xD0350300
#define BESMDM_GFSK_DSG_DEN_MASK   ((uint32_t)0x0000000F)
#define BESMDM_GFSK_DSG_DEN_LSB    0
__STATIC_FORCEINLINE void besmdm_gfsk_dsg_den_setf(uint8_t gfskdsgden)
{
    ASSERT_ERR((((uint32_t)gfskdsgden << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_RPL_WR(BESMDM_GFSK_DSG_DEN_ADDR, BESMDM_GFSK_DSG_DEN_MASK, BESMDM_GFSK_DSG_DEN_LSB, gfskdsgden);
}

/**
 * @brief GFSK_DSG_NOM register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:10       gfsk_dsg_nom_q   0x0
 *  09:00       gfsk_dsg_nom_i   0x0
 * </pre>
 */
#define BESMDM_GFSK_DSG_NOM_ADDR   0xD0350308
#define BESMDM_GFSK_DSG_NOM_Q_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_GFSK_DSG_NOM_Q_LSB    10
#define BESMDM_GFSK_DSG_NOM_I_MASK   ((uint32_t)0x000003FF)
#define BESMDM_GFSK_DSG_NOM_I_LSB    0
__STATIC_FORCEINLINE void besmdm_gfsk_dsg_nom_pack(uint16_t gfskdsgnomq, uint16_t gfskdsgnomi)
{
    ASSERT_ERR((((uint32_t)gfskdsgnomq << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)gfskdsgnomi << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_RPL_WR(BESMDM_GFSK_DSG_NOM_ADDR, BESMDM_GFSK_DSG_NOM_Q_MASK, BESMDM_GFSK_DSG_NOM_Q_LSB, gfskdsgnomq);
    REG_RPL_WR(BESMDM_GFSK_DSG_NOM_ADDR, BESMDM_GFSK_DSG_NOM_I_MASK, BESMDM_GFSK_DSG_NOM_I_LSB, gfskdsgnomi);
}

/**
 * @brief DPSK_DSG_DEN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00         dpsk_dsg_den   0x0
 * </pre>
 */
#define BESMDM_DPSK_DSG_DEN_ADDR   0xD0350340
#define BESMDM_DPSK_DSG_DEN_MASK   ((uint32_t)0x0000000F)
#define BESMDM_DPSK_DSG_DEN_LSB    0
__STATIC_FORCEINLINE void besmdm_dpsk_dsg_den_setf(uint8_t dpskdsgden)
{
    ASSERT_ERR((((uint32_t)dpskdsgden << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_RPL_WR(BESMDM_DPSK_DSG_DEN_ADDR, BESMDM_DPSK_DSG_DEN_MASK, BESMDM_DPSK_DSG_DEN_LSB, dpskdsgden);
}

/**
 * @brief DPSK_DSG_NOM register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:00         dpsk_dsg_nom   0x0
 * </pre>
 */
#define BESMDM_DPSK_DSG_NOM_ADDR   0xD0350344
#define BESMDM_DPSK_DSG_NOM_MASK   ((uint32_t)0x000003FF)
#define BESMDM_DPSK_DSG_NOM_LSB    0
__STATIC_FORCEINLINE void besmdm_dpsk_dsg_nom_setf(uint16_t dpskdsgnom)
{
    ASSERT_ERR((((uint32_t)dpskdsgnom << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_RPL_WR(BESMDM_DPSK_DSG_NOM_ADDR, BESMDM_DPSK_DSG_NOM_MASK, BESMDM_DPSK_DSG_NOM_LSB, dpskdsgnom);
}

/**
 * @brief TX_IQ_SWAP_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     19           txi_signed   0
 *     18           txq_signed   0
 *     16        tx_iq_swap_en   0
 *     15   int_tx_iq_swap_chsd   0
 *     14   int_tx_iq_swap_iot4   0
 *     13   int_tx_iq_swap_iot3   0
 *     12   int_tx_iq_swap_iot2   0
 *     11   int_tx_iq_swap_iot1   0
 *     10   int_tx_iq_swap_iot0   0
 *     01         int_fmtx2pen   0
 *     00           int_fmtxen   0
 * </pre>
 */
#define BESMDM_TX_IQ_SWAP_EN_ADDR   0xD0350214
#define BESMDM_TXI_SIGNED_BIT              ((uint32_t)0x00080000)
#define BESMDM_TXI_SIGNED_POS              19
#define BESMDM_TXQ_SIGNED_BIT              ((uint32_t)0x00040000)
#define BESMDM_TXQ_SIGNED_POS              18
#define BESMDM_TX_IQ_SWAP_EN_BIT           ((uint32_t)0x00010000)
#define BESMDM_TX_IQ_SWAP_EN_POS           16
#define BESMDM_INT_TX_IQ_SWAP_CHSD_BIT     ((uint32_t)0x00008000)
#define BESMDM_INT_TX_IQ_SWAP_CHSD_POS     15
#define BESMDM_INT_TX_IQ_SWAP_IOT_4_BIT    ((uint32_t)0x00004000)
#define BESMDM_INT_TX_IQ_SWAP_IOT_4_POS    14
#define BESMDM_INT_TX_IQ_SWAP_IOT_3_BIT    ((uint32_t)0x00002000)
#define BESMDM_INT_TX_IQ_SWAP_IOT_3_POS    13
#define BESMDM_INT_TX_IQ_SWAP_IOT_2_BIT    ((uint32_t)0x00001000)
#define BESMDM_INT_TX_IQ_SWAP_IOT_2_POS    12
#define BESMDM_INT_TX_IQ_SWAP_IOT_1_BIT    ((uint32_t)0x00000800)
#define BESMDM_INT_TX_IQ_SWAP_IOT_1_POS    11
#define BESMDM_INT_TX_IQ_SWAP_IOT_0_BIT    ((uint32_t)0x00000400)
#define BESMDM_INT_TX_IQ_SWAP_IOT_0_POS    10
#define BESMDM_INT_FMTX_2PEN_BIT           ((uint32_t)0x00000002)
#define BESMDM_INT_FMTX_2PEN_POS           1
#define BESMDM_INT_FMTXEN_BIT              ((uint32_t)0x00000001)
#define BESMDM_INT_FMTXEN_POS              0
__STATIC_FORCEINLINE void besmdm_tx_iq_swap_en_setf(uint8_t txiqswapen)
{
    ASSERT_ERR((((uint32_t)txiqswapen << 16) & ~((uint32_t)0x00010000)) == 0);
    REG_PL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, (REG_PL_RD(BESMDM_TX_IQ_SWAP_EN_ADDR) & ~((uint32_t)0x00010000)) | ((uint32_t)txiqswapen << 16));
}

__STATIC_FORCEINLINE void besmdm_int_tx_iq_swap_chsd_setf(uint8_t inttxiqswapchsd)
{
    ASSERT_ERR((((uint32_t)inttxiqswapchsd << 15) & ~((uint32_t)0x00008000)) == 0);
    REG_PL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, (REG_PL_RD(BESMDM_TX_IQ_SWAP_EN_ADDR) & ~((uint32_t)0x00008000)) | ((uint32_t)inttxiqswapchsd << 15));
}

__STATIC_FORCEINLINE void besmdm_int_tx_iq_swap_iot_4_setf(uint8_t inttxiqswapiot4)
{
    ASSERT_ERR((((uint32_t)inttxiqswapiot4 << 14) & ~((uint32_t)0x00004000)) == 0);
    REG_PL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, (REG_PL_RD(BESMDM_TX_IQ_SWAP_EN_ADDR) & ~((uint32_t)0x00004000)) | ((uint32_t)inttxiqswapiot4 << 14));
}

__STATIC_FORCEINLINE void besmdm_int_tx_iq_swap_iot_3_setf(uint8_t inttxiqswapiot3)
{
    ASSERT_ERR((((uint32_t)inttxiqswapiot3 << 13) & ~((uint32_t)0x00002000)) == 0);
    REG_PL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, (REG_PL_RD(BESMDM_TX_IQ_SWAP_EN_ADDR) & ~((uint32_t)0x00002000)) | ((uint32_t)inttxiqswapiot3 << 13));
}

__STATIC_FORCEINLINE void besmdm_int_tx_iq_swap_iot_2_setf(uint8_t inttxiqswapiot2)
{
    ASSERT_ERR((((uint32_t)inttxiqswapiot2 << 12) & ~((uint32_t)0x00001000)) == 0);
    REG_PL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, (REG_PL_RD(BESMDM_TX_IQ_SWAP_EN_ADDR) & ~((uint32_t)0x00001000)) | ((uint32_t)inttxiqswapiot2 << 12));
}

__STATIC_FORCEINLINE void besmdm_int_tx_iq_swap_iot_1_setf(uint8_t inttxiqswapiot1)
{
    ASSERT_ERR((((uint32_t)inttxiqswapiot1 << 11) & ~((uint32_t)0x00000800)) == 0);
    REG_PL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, (REG_PL_RD(BESMDM_TX_IQ_SWAP_EN_ADDR) & ~((uint32_t)0x00000800)) | ((uint32_t)inttxiqswapiot1 << 11));
}

__STATIC_FORCEINLINE void besmdm_int_tx_iq_swap_iot_0_setf(uint8_t inttxiqswapiot0)
{
    ASSERT_ERR((((uint32_t)inttxiqswapiot0 << 10) & ~((uint32_t)0x00000400)) == 0);
    REG_PL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, (REG_PL_RD(BESMDM_TX_IQ_SWAP_EN_ADDR) & ~((uint32_t)0x00000400)) | ((uint32_t)inttxiqswapiot0 << 10));
}

__STATIC_FORCEINLINE void besmdm_tx_iq_swap_en_pack(uint8_t txisigned, uint8_t txqsigned, uint8_t txiqswapen)
{
    ASSERT_ERR((((uint32_t)txisigned << 19) & ~((uint32_t)0x00080000)) == 0);
    ASSERT_ERR((((uint32_t)txqsigned << 18) & ~((uint32_t)0x00040000)) == 0);
    ASSERT_ERR((((uint32_t)txiqswapen << 16) & ~((uint32_t)0x00010000)) == 0);
    REG_RPL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, BESMDM_TX_IQ_SWAP_EN_BIT, BESMDM_TX_IQ_SWAP_EN_POS, txisigned);
    REG_RPL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, BESMDM_TXQ_SIGNED_BIT, BESMDM_TXQ_SIGNED_POS, txqsigned);
    REG_RPL_WR(BESMDM_TX_IQ_SWAP_EN_ADDR, BESMDM_TXI_SIGNED_BIT, BESMDM_TXI_SIGNED_POS, txiqswapen);
}

/**
 * @brief RX_DPSK_NEW_MODE_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:22          sto_cnt_len   0x0
 *  04:02      dpsk_shift_gain   0x0
 *     00   rx_dpsk_new_mode_en   0
 * </pre>
 */
#define BESMDM_RX_DPSK_NEW_MODE_EN_ADDR   0xD03501E8
#define BESMDM_STO_CNT_LEN_MASK           ((uint32_t)0xFFC00000)
#define BESMDM_STO_CNT_LEN_LSB            22
#define BESMDM_DPSK_SHIFT_GAIN_MASK       ((uint32_t)0x0000001C)
#define BESMDM_DPSK_SHIFT_GAIN_LSB        2
#define BESMDM_RX_DPSK_NEW_MODE_EN_BIT    ((uint32_t)0x00000001)
#define BESMDM_RX_DPSK_NEW_MODE_EN_POS    0
__STATIC_FORCEINLINE void besmdm_rx_dpsk_new_mode_en_pack(uint16_t stocntlen, uint8_t rxdpsknewmodeen)
{
    ASSERT_ERR((((uint32_t)stocntlen << 22) & ~((uint32_t)0xFFC00000)) == 0);
    ASSERT_ERR((((uint32_t)rxdpsknewmodeen << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_RPL_WR(BESMDM_RX_DPSK_NEW_MODE_EN_ADDR, BESMDM_STO_CNT_LEN_MASK, BESMDM_STO_CNT_LEN_LSB, stocntlen);
    REG_RPL_WR(BESMDM_RX_DPSK_NEW_MODE_EN_ADDR, BESMDM_RX_DPSK_NEW_MODE_EN_BIT, BESMDM_RX_DPSK_NEW_MODE_EN_POS, rxdpsknewmodeen);
}

__STATIC_FORCEINLINE void besmdm_dpsk_shift_gain_setf(uint8_t dpskshiftgain)
{
    ASSERT_ERR((((uint32_t)dpskshiftgain << 2) & ~((uint32_t)0x0000001C)) == 0);
    REG_RPL_WR(BESMDM_RX_DPSK_NEW_MODE_EN_ADDR, BESMDM_DPSK_SHIFT_GAIN_MASK, BESMDM_DPSK_SHIFT_GAIN_LSB, dpskshiftgain);
}

/**
 * @brief EDR_GFSK_DSG_NOM register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     23      edr_gfsk_dsg_en   0
 *  22:20          gsg_edr_den   0x0
 *  19:10        gsg_edr_nom_q   0x0
 *  09:00        gsg_edr_nom_i   0x0
 * </pre>
 */
#define BESMDM_EDR_GFSK_DSG_NOM_ADDR   0xD0350370
#define BESMDM_EDR_GFSK_DSG_EN_BIT    ((uint32_t)0x00800000)
#define BESMDM_EDR_GFSK_DSG_EN_POS    23
#define BESMDM_GSG_EDR_DEN_MASK       ((uint32_t)0x00700000)
#define BESMDM_GSG_EDR_DEN_LSB        20
#define BESMDM_GSG_EDR_NOM_Q_MASK     ((uint32_t)0x000FFC00)
#define BESMDM_GSG_EDR_NOM_Q_LSB      10
#define BESMDM_GSG_EDR_NOM_I_MASK     ((uint32_t)0x000003FF)
#define BESMDM_GSG_EDR_NOM_I_LSB      0
__STATIC_FORCEINLINE void besmdm_edr_gfsk_dsg_nom_pack(uint8_t edrgfskdsgen, uint8_t gsgedrden, uint16_t gsgedrnomq, uint16_t gsgedrnomi)
{
    ASSERT_ERR((((uint32_t)edrgfskdsgen << 23) & ~((uint32_t)0x00800000)) == 0);
    ASSERT_ERR((((uint32_t)gsgedrden << 20) & ~((uint32_t)0x00700000)) == 0);
    ASSERT_ERR((((uint32_t)gsgedrnomq << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)gsgedrnomi << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_RPL_WR(BESMDM_EDR_GFSK_DSG_NOM_ADDR, BESMDM_EDR_GFSK_DSG_EN_BIT, BESMDM_EDR_GFSK_DSG_EN_POS, edrgfskdsgen);
    REG_RPL_WR(BESMDM_EDR_GFSK_DSG_NOM_ADDR, BESMDM_GSG_EDR_DEN_MASK, BESMDM_GSG_EDR_DEN_LSB, gsgedrden);
    REG_RPL_WR(BESMDM_EDR_GFSK_DSG_NOM_ADDR, BESMDM_GSG_EDR_NOM_Q_MASK, BESMDM_GSG_EDR_NOM_Q_LSB, gsgedrnomq);
    REG_RPL_WR(BESMDM_EDR_GFSK_DSG_NOM_ADDR, BESMDM_GSG_EDR_NOM_I_MASK, BESMDM_GSG_EDR_NOM_I_LSB, gsgedrnomi);
}
/**
 * @brief TX_STARTUPDEL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00        tx_startupdel   0x0
 * </pre>
 */
#define BESMDM_TX_STARTUPDEL_ADDR   0xD0350210
#define BESMDM_TX_STARTUPDEL_MASK   ((uint32_t)0x000000FF)
#define BESMDM_TX_STARTUPDEL_LSB    0
__STATIC_FORCEINLINE void besmdm_tx_startupdel_setf(uint8_t txstartupdel)
{
    ASSERT_ERR((((uint32_t)txstartupdel << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_RPL_WR(BESMDM_TX_STARTUPDEL_ADDR, BESMDM_TX_STARTUPDEL_MASK, BESMDM_TX_STARTUPDEL_LSB, txstartupdel);
}

/**
 * @brief RAMP_MODE_DN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  04:03         ramp_mode_dn   0x0
 * </pre>
 */
#define BESMDM_RAMP_MODE_DN_ADDR   0xD0350254
#define BESMDM_RAMP_MODE_DN_MASK   ((uint32_t)0x00000018)
#define BESMDM_RAMP_MODE_DN_LSB    3
__STATIC_FORCEINLINE void besmdm_ramp_mode_dn_setf(uint8_t rampmodedn)
{
    ASSERT_ERR((((uint32_t)rampmodedn << 4) & ~((uint32_t)0x00000030)) == 0);
    REG_RPL_WR(BESMDM_RAMP_MODE_DN_ADDR, BESMDM_RAMP_MODE_DN_MASK, BESMDM_RAMP_MODE_DN_LSB, rampmodedn);
}

/**
 * @brief AHI_HTX_TRACKING_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:04     ahi_k1_parameter   0x0
 * </pre>
 */
#define BESMDM_AHI_HTX_TRACKING_1_ADDR   0xD0350004
// field definitions
#define BESMDM_AHI_K_1_PARAMETER_MASK   ((uint32_t)0x000000F0)
#define BESMDM_AHI_K_1_PARAMETER_LSB    4
__STATIC_FORCEINLINE void besmdm_ahi_k_1_parameter_setf(uint8_t ahik1parameter)
{
    ASSERT_ERR((((uint32_t)ahik1parameter << 4) & ~((uint32_t)0x000000F0)) == 0);
    REG_RPL_WR(BESMDM_AHI_HTX_TRACKING_1_ADDR, BESMDM_AHI_K_1_PARAMETER_MASK, BESMDM_AHI_K_1_PARAMETER_LSB, ahik1parameter);
}

/**
 * @brief AHI_HTX_TRACKING_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:16        ahi_rep_cntth   0x0
 *  03:00           ahi_mean_k   0x0
 * </pre>
 */
#define BESMDM_AHI_HTX_TRACKING_2_ADDR   0xD0350374
#define BESMDM_AHI_REP_CNTTH_MASK   ((uint32_t)0x3FFF0000)
#define BESMDM_AHI_REP_CNTTH_LSB    16
#define BESMDM_AHI_MEAN_K_MASK      ((uint32_t)0x0000000F)
#define BESMDM_AHI_MEAN_K_LSB       0
__STATIC_FORCEINLINE void besmdm_ahi_htx_tracking_2_pack(uint16_t ahirepcntth, uint8_t ahimeank)
{
    ASSERT_ERR((((uint32_t)ahirepcntth << 16) & ~((uint32_t)0x3FFF0000)) == 0);
    ASSERT_ERR((((uint32_t)ahimeank << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_RPL_WR(BESMDM_AHI_HTX_TRACKING_2_ADDR, BESMDM_AHI_REP_CNTTH_MASK, BESMDM_AHI_REP_CNTTH_LSB, ahirepcntth);
    REG_RPL_WR(BESMDM_AHI_HTX_TRACKING_2_ADDR, BESMDM_AHI_MEAN_K_MASK, BESMDM_AHI_MEAN_K_LSB, ahimeank);
}

/**
 * @brief AHI_HTX_TRACKING_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:16          ahi_htx_thl   0x0
 *  11:00          ahi_htx_thh   0x0
 * </pre>
 */
#define BESMDM_AHI_HTX_TRACKING_3_ADDR   0xD0350378
#define BESMDM_AHI_HTX_THL_MASK   ((uint32_t)0x3FFF0000)
#define BESMDM_AHI_HTX_THL_LSB    16
#define BESMDM_AHI_HTX_THH_MASK   ((uint32_t)0x00000FFF)
#define BESMDM_AHI_HTX_THH_LSB    0
__STATIC_FORCEINLINE void besmdm_ahi_htx_tracking_3_pack(uint16_t ahihtxthl, uint16_t ahihtxthh)
{
    ASSERT_ERR((((uint32_t)ahihtxthl << 16) & ~((uint32_t)0x3FFF0000)) == 0);
    ASSERT_ERR((((uint32_t)ahihtxthh << 0) & ~((uint32_t)0x00000FFF)) == 0);
    REG_RPL_WR(BESMDM_AHI_HTX_TRACKING_3_ADDR,  BESMDM_AHI_HTX_THL_MASK, BESMDM_AHI_HTX_THL_LSB, ahihtxthl);
    REG_RPL_WR(BESMDM_AHI_HTX_TRACKING_3_ADDR,  BESMDM_AHI_HTX_THH_MASK, BESMDM_AHI_HTX_THH_LSB, ahihtxthh);
}

/**
 * @brief BT_PSD_FILTER_ON_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     03   psd_filterbypass_bt   0
 * </pre>
 */
#define BESMDM_BT_PSD_FILTER_ON_1_ADDR   0xD03500C0
#define BESMDM_PSD_FILTERBYPASS_BT_BIT    ((uint32_t)0x00000008)
#define BESMDM_PSD_FILTERBYPASS_BT_POS    3
__STATIC_FORCEINLINE void besmdm_psd_filterbypass_bt_setf(uint8_t psdfilterbypassbt)
{
    ASSERT_ERR((((uint32_t)psdfilterbypassbt << 3) & ~((uint32_t)0x00000008)) == 0);
    REG_RPL_WR(BESMDM_BT_PSD_FILTER_ON_1_ADDR, BESMDM_PSD_FILTERBYPASS_BT_BIT, BESMDM_PSD_FILTERBYPASS_BT_POS, psdfilterbypassbt);
}

/**
 * @brief BT_PSD_FILTER_ON_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  26:16     bt_timeinit_bw4m   0x0
 *  10:00     te_timeinit_bw2m   0x0
 * </pre>
 */
#define BESMDM_BT_PSD_FILTER_ON_2_ADDR   0xD03500D4
#define BESMDM_BT_TIMEINIT_BW_4M_MASK   ((uint32_t)0x07FF0000)
#define BESMDM_BT_TIMEINIT_BW_4M_LSB    16
#define BESMDM_TE_TIMEINIT_BW_2M_MASK   ((uint32_t)0x000007FF)
#define BESMDM_TE_TIMEINIT_BW_2M_LSB    0
__STATIC_FORCEINLINE void besmdm_bt_psd_filter_on_2_pack(uint16_t bttimeinitbw4m, uint16_t tetimeinitbw2m)
{
    ASSERT_ERR((((uint32_t)bttimeinitbw4m << 16) & ~((uint32_t)0x07FF0000)) == 0);
    ASSERT_ERR((((uint32_t)tetimeinitbw2m << 0) & ~((uint32_t)0x000007FF)) == 0);
    REG_RPL_WR(BESMDM_BT_PSD_FILTER_ON_2_ADDR, BESMDM_BT_TIMEINIT_BW_4M_MASK, BESMDM_BT_TIMEINIT_BW_4M_LSB, bttimeinitbw4m);
    REG_RPL_WR(BESMDM_BT_PSD_FILTER_ON_2_ADDR, BESMDM_TE_TIMEINIT_BW_2M_MASK, BESMDM_TE_TIMEINIT_BW_2M_LSB, tetimeinitbw2m);
}

/**
 * @brief BT_PSD_FILTER_ON_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:21       te_timeinit_fa   0x0
 *  10:00    be_timeinit_bw_1M   0x0
 * </pre>
 */
#define BESMDM_BT_PSD_FILTER_ON_3_ADDR   0xD03502C4
#define BESMDM_TE_TIMEINIT_FA_MASK       ((uint32_t)0xFFE00000)
#define BESMDM_TE_TIMEINIT_FA_LSB        21
#define BESMDM_BE_TIMEINIT_BW__1M_MASK   ((uint32_t)0x000007FF)
#define BESMDM_BE_TIMEINIT_BW__1M_LSB    0
__STATIC_FORCEINLINE void besmdm_bt_psd_filter_on_3_pack(uint16_t tetimeinitfa, uint16_t betimeinitbw1m)
{
    ASSERT_ERR((((uint32_t)tetimeinitfa << 21) & ~((uint32_t)0xFFE00000)) == 0);
    ASSERT_ERR((((uint32_t)betimeinitbw1m << 0) & ~((uint32_t)0x000007FF)) == 0);
    REG_RPL_WR(BESMDM_BT_PSD_FILTER_ON_3_ADDR, BESMDM_TE_TIMEINIT_FA_MASK, BESMDM_TE_TIMEINIT_FA_LSB, tetimeinitfa);
    REG_RPL_WR(BESMDM_BT_PSD_FILTER_ON_3_ADDR, BESMDM_BE_TIMEINIT_BW__1M_MASK, BESMDM_BE_TIMEINIT_BW__1M_LSB, betimeinitbw1m);
}

/**
 * @brief RX_PWR_EST register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00    rxpwr_k_parameter   0x0
 * </pre>
 */
#define BESMDM_RX_PWR_EST_ADDR   0xD0350018
#define BESMDM_RXPWR_K_PARAMETER_MASK   ((uint32_t)0x00000007)
#define BESMDM_RXPWR_K_PARAMETER_LSB    0
__STATIC_FORCEINLINE void besmdm_rxpwr_k_parameter_setf(uint8_t rxpwrkparameter)
{
    ASSERT_ERR((((uint32_t)rxpwrkparameter << 0) & ~((uint32_t)0x00000007)) == 0);
    REG_RPL_WR(BESMDM_RX_PWR_EST_ADDR, BESMDM_RXPWR_K_PARAMETER_MASK, BESMDM_RXPWR_K_PARAMETER_LSB, rxpwrkparameter);
}

/**
 * @brief SYNC_PARAMETER_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  20:18     synb_adj_bt_bw4m   0x0
 *  17:15    synb_adj_bt_bw_2m   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_1_ADDR   0xD03501BC
#define BESMDM_SYNB_ADJ_BT_BW_4M_MASK    ((uint32_t)0x001C0000)
#define BESMDM_SYNB_ADJ_BT_BW_4M_LSB     18
#define BESMDM_SYNB_ADJ_BT_BW_2M_MASK   ((uint32_t)0x00038000)
#define BESMDM_SYNB_ADJ_BT_BW_2M_LSB    15
__STATIC_FORCEINLINE void besmdm_sync_parameter_1_pack(uint8_t synbadjbtbw4m, uint8_t synbadjbtbw2m)
{
    ASSERT_ERR((((uint32_t)synbadjbtbw4m << 18) & ~((uint32_t)0x001C0000)) == 0);
    ASSERT_ERR((((uint32_t)synbadjbtbw2m << 15) & ~((uint32_t)0x00038000)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_1_ADDR,  BESMDM_SYNB_ADJ_BT_BW_4M_MASK, BESMDM_SYNB_ADJ_BT_BW_4M_LSB, synbadjbtbw4m);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_1_ADDR,  BESMDM_SYNB_ADJ_BT_BW_2M_MASK, BESMDM_SYNB_ADJ_BT_BW_2M_LSB, synbadjbtbw2m);
}

/**
 * @brief SYNC_PARAMETER_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:29          sync_adj_bt   0x0
 *  23:20        max_err_th_bt   0x0
 *  08:00            par_th_bt   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_2_ADDR   0xD03501C0
#define BESMDM_SYNC_ADJ_BT_MASK     ((uint32_t)0xE0000000)
#define BESMDM_SYNC_ADJ_BT_LSB      29
#define BESMDM_MAX_ERR_TH_BT_MASK   ((uint32_t)0x00F00000)
#define BESMDM_MAX_ERR_TH_BT_LSB    20
#define BESMDM_PAR_TH_BT_MASK       ((uint32_t)0x000001FF)
#define BESMDM_PAR_TH_BT_LSB        0
__STATIC_FORCEINLINE void besmdm_sync_parameter_2_pack(uint8_t syncadjbt, uint8_t maxerrthbt, uint16_t parthbt)
{
    ASSERT_ERR((((uint32_t)maxerrthbt << 20) & ~((uint32_t)0x00F00000)) == 0);
    ASSERT_ERR((((uint32_t)parthbt << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_2_ADDR,  BESMDM_SYNC_ADJ_BT_MASK, BESMDM_SYNC_ADJ_BT_LSB, syncadjbt);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_2_ADDR,  BESMDM_MAX_ERR_TH_BT_MASK, BESMDM_MAX_ERR_TH_BT_LSB, maxerrthbt);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_2_ADDR,  BESMDM_PAR_TH_BT_MASK, BESMDM_PAR_TH_BT_LSB, parthbt);
}

/**
 * @brief SYNC_PARAMETER_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28     max_err_th_ble2m   0x0
 *  27:24      max_err_the_ble   0x0
 *  23:15           par_th_ble   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_3_ADDR   0xD03501C4
#define BESMDM_MAX_ERR_TH_BLE_2M_MASK   ((uint32_t)0xF0000000)
#define BESMDM_MAX_ERR_TH_BLE_2M_LSB    28
#define BESMDM_MAX_ERR_THE_BLE_MASK     ((uint32_t)0x0F000000)
#define BESMDM_MAX_ERR_THE_BLE_LSB      24
#define BESMDM_PAR_TH_BLE_MASK          ((uint32_t)0x00FF8000)
#define BESMDM_PAR_TH_BLE_LSB           15
__STATIC_FORCEINLINE void besmdm_sync_parameter_3_pack(uint8_t maxerrthble2m, uint8_t maxerrtheble, uint16_t parthble)
{
    ASSERT_ERR((((uint32_t)maxerrthble2m << 28) & ~((uint32_t)0xF0000000)) == 0);
    ASSERT_ERR((((uint32_t)maxerrtheble << 24) & ~((uint32_t)0x0F000000)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_3_ADDR, BESMDM_MAX_ERR_TH_BLE_2M_MASK, BESMDM_MAX_ERR_TH_BLE_2M_LSB, maxerrthble2m);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_3_ADDR, BESMDM_MAX_ERR_THE_BLE_MASK, BESMDM_MAX_ERR_THE_BLE_LSB, maxerrtheble);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_3_ADDR, BESMDM_PAR_TH_BLE_MASK, BESMDM_PAR_TH_BLE_LSB, parthble);
}

/**
 * @brief SYNC_PARAMETER_4 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28     max_err_th_ble4m   0x0
 *  27:24        max_err_th_fa   0x0
 *  23:15            par_th_fa   0x0
 *  14:00       spwr_min_th_fa   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_4_ADDR   0xD03501C8
#define BESMDM_MAX_ERR_TH_BLE_4M_MASK   ((uint32_t)0xF0000000)
#define BESMDM_MAX_ERR_TH_BLE_4M_LSB    28
#define BESMDM_MAX_ERR_TH_FA_MASK       ((uint32_t)0x0F000000)
#define BESMDM_MAX_ERR_TH_FA_LSB        24
#define BESMDM_PAR_TH_FA_MASK           ((uint32_t)0x00FF8000)
#define BESMDM_PAR_TH_FA_LSB            15
#define BESMDM_SPWR_MIN_TH_FA_MASK      ((uint32_t)0x00007FFF)
#define BESMDM_SPWR_MIN_TH_FA_LSB       0
__STATIC_FORCEINLINE void besmdm_sync_parameter_4_pack(uint8_t maxerrthble4m, uint8_t maxerrthfa, uint16_t parthfa, uint16_t spwrminthfa)
{
    ASSERT_ERR((((uint32_t)maxerrthble4m << 28) & ~((uint32_t)0xF0000000)) == 0);
    ASSERT_ERR((((uint32_t)maxerrthfa << 24) & ~((uint32_t)0x0F000000)) == 0);
    ASSERT_ERR((((uint32_t)parthfa << 15) & ~((uint32_t)0x00FF8000)) == 0);
    ASSERT_ERR((((uint32_t)spwrminthfa << 0) & ~((uint32_t)0x00007FFF)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_4_ADDR, BESMDM_MAX_ERR_TH_BLE_4M_MASK, BESMDM_MAX_ERR_TH_BLE_4M_LSB, maxerrthble4m);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_4_ADDR, BESMDM_MAX_ERR_TH_FA_MASK, BESMDM_MAX_ERR_TH_FA_LSB, maxerrthfa);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_4_ADDR, BESMDM_PAR_TH_FA_MASK, BESMDM_PAR_TH_FA_LSB, parthfa);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_4_ADDR, BESMDM_SPWR_MIN_TH_FA_MASK, BESMDM_SPWR_MIN_TH_FA_LSB, spwrminthfa);
}

/**
 * @brief SYNC_PARAMETER_5 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  28:20         par_th_ble2m   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_5_ADDR   0xD03501CC
#define BESMDM_PAR_TH_BLE_2M_MASK   ((uint32_t)0x1FF00000)
#define BESMDM_PAR_TH_BLE_2M_LSB    20
__STATIC_FORCEINLINE void besmdm_par_th_ble_2m_setf(uint16_t parthble2m)
{
    ASSERT_ERR((((uint32_t)parthble2m << 20) & ~((uint32_t)0x1FF00000)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_5_ADDR, BESMDM_PAR_TH_BLE_2M_MASK, BESMDM_PAR_TH_BLE_2M_LSB, parthble2m);
}

/**
 * @brief SYNC_PARAMETER_6 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  25:22   max_err_th_bt_bw4m   0x0
 *  21:18   max_err_th_bt_bw2m   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_6_ADDR   0xD03501D0
#define BESMDM_MAX_ERR_TH_BT_BW_4M_MASK   ((uint32_t)0x03C00000)
#define BESMDM_MAX_ERR_TH_BT_BW_4M_LSB    22
#define BESMDM_MAX_ERR_TH_BT_BW_2M_MASK   ((uint32_t)0x003C0000)
#define BESMDM_MAX_ERR_TH_BT_BW_2M_LSB    18
__STATIC_FORCEINLINE void besmdm_sync_parameter_6_pack(uint8_t maxerrthbtbw4m, uint8_t maxerrthbtbw2m)
{
    ASSERT_ERR((((uint32_t)maxerrthbtbw4m << 22) & ~((uint32_t)0x03C00000)) == 0);
    ASSERT_ERR((((uint32_t)maxerrthbtbw2m << 18) & ~((uint32_t)0x003C0000)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_6_ADDR, BESMDM_MAX_ERR_TH_BT_BW_4M_MASK, BESMDM_MAX_ERR_TH_BT_BW_4M_LSB, maxerrthbtbw4m);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_6_ADDR, BESMDM_MAX_ERR_TH_BT_BW_2M_MASK, BESMDM_MAX_ERR_TH_BT_BW_2M_LSB, maxerrthbtbw2m);
}

/**
 * @brief SYNC_PARAMETER_7 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00            par_th_bt   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_7_ADDR   0xD03501B4
#define BESMDM_PAR_TH_BT_MASK_1   ((uint32_t)0xFFFFFFFF)
#define BESMDM_PAR_TH_BT_LSB_1    0
__STATIC_FORCEINLINE void besmdm_par_th_bt_setf(uint32_t parthbt)
{
    ASSERT_ERR((((uint32_t)parthbt << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_7_ADDR, BESMDM_PAR_TH_BT_MASK_1, BESMDM_PAR_TH_BT_LSB_1, parthbt);
}

/**
 * @brief SYNC_PARAMETER_8 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:00       err_sum_max_th   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_8_ADDR   0xD0350414
#define BESMDM_ERR_SUM_MAX_TH_MASK   ((uint32_t)0x00FFFFFF)
#define BESMDM_ERR_SUM_MAX_TH_LSB    0
__STATIC_FORCEINLINE void besmdm_err_sum_max_th_setf(uint32_t errsummaxth)
{
    ASSERT_ERR((((uint32_t)errsummaxth << 0) & ~((uint32_t)0x00FFFFFF)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_8_ADDR, BESMDM_ERR_SUM_MAX_TH_MASK, BESMDM_ERR_SUM_MAX_TH_LSB, errsummaxth);
}

/**
 * @brief SYNC_PARAMETER_9 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16            rx_pwr_th   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_9_ADDR   0xD0350230
#define BESMDM_RX_PWR_TH_MASK   ((uint32_t)0xFFFF0000)
#define BESMDM_RX_PWR_TH_LSB    16
__STATIC_FORCEINLINE void besmdm_rx_pwr_th_setf(uint16_t rxpwrth)
{
    ASSERT_ERR((((uint32_t)rxpwrth << 16) & ~((uint32_t)0xFFFF0000)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_9_ADDR, BESMDM_RX_PWR_TH_MASK, BESMDM_RX_PWR_TH_LSB, rxpwrth);
}

/**
 * @brief SYNC_PARAMETER_10 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16        rxpwr_th_bw2m   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_10_ADDR   0xD0350234
#define BESMDM_RXPWR_TH_BW_2M_MASK   ((uint32_t)0xFFFF0000)
#define BESMDM_RXPWR_TH_BW_2M_LSB    16
__STATIC_FORCEINLINE void besmdm_rxpwr_th_bw_2m_setf(uint16_t rxpwrthbw2m)
{
    ASSERT_ERR((((uint32_t)rxpwrthbw2m << 16) & ~((uint32_t)0xFFFF0000)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_10_ADDR, BESMDM_RXPWR_TH_BW_2M_MASK, BESMDM_RXPWR_TH_BW_2M_LSB, rxpwrthbw2m);
}

/**
 * @brief SYNC_PARAMETER_11 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16        rxpwr_th_bw4m   0x0
 * </pre>
 */
#define BESMDM_SYNC_PARAMETER_11_ADDR   0xD0350238
#define BESMDM_RXPWR_TH_BW_4M_MASK   ((uint32_t)0xFFFF0000)
#define BESMDM_RXPWR_TH_BW_4M_LSB    16
__STATIC_FORCEINLINE void besmdm_rxpwr_th_bw_4m_setf(uint16_t rxpwrthbw4m)
{
    ASSERT_ERR((((uint32_t)rxpwrthbw4m << 16) & ~((uint32_t)0xFFFF0000)) == 0);
    REG_RPL_WR(BESMDM_SYNC_PARAMETER_11_ADDR, BESMDM_RXPWR_TH_BW_4M_MASK, BESMDM_RXPWR_TH_BW_4M_LSB, rxpwrthbw4m);
}

/**
 * @brief RC_IN_FILTER_ENABLE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:01      rx_in_filter_en   0x0
 * </pre>
 */
#define BESMDM_RC_IN_FILTER_ENABLE_ADDR   0xD035025C
#define BESMDM_RX_IN_FILTER_EN_MASK   ((uint32_t)0x0000000E)
#define BESMDM_RX_IN_FILTER_EN_LSB    1
__STATIC_FORCEINLINE void besmdm_rx_in_filter_en_setf(uint8_t rxinfilteren)
{
    ASSERT_ERR((((uint32_t)rxinfilteren << 1) & ~((uint32_t)0x0000000E)) == 0);
    REG_RPL_WR(BESMDM_RC_IN_FILTER_ENABLE_ADDR, BESMDM_RX_IN_FILTER_EN_MASK, BESMDM_RX_IN_FILTER_EN_LSB, rxinfilteren);
}

/**
 * @brief EDR_SKY_ON register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  27:25   dpsk_syncoffset_edr2m   0x0
 *  15:08        dpsk_k3_edr3m   0x0
 * </pre>
 */
#define BESMDM_EDR_SKY_ON_ADDR   0xD03501F0
#define BESMDM_DPSK_SYNCOFFSET_EDR_2M_MASK   ((uint32_t)0x0E000000)
#define BESMDM_DPSK_SYNCOFFSET_EDR_2M_LSB    25
#define BESMDM_DPSK_K_3_EDR_3M_MASK   ((uint32_t)0x0000FF00)
#define BESMDM_DPSK_K_3_EDR_3M_LSB    8
__STATIC_FORCEINLINE void besmdm_dpsk_syncoffset_edr_2m_setf(uint8_t dpsksyncoffsetedr2m)
{
    ASSERT_ERR((((uint32_t)dpsksyncoffsetedr2m << 25) & ~((uint32_t)0x0E000000)) == 0);
    REG_RPL_WR(BESMDM_EDR_SKY_ON_ADDR, BESMDM_DPSK_SYNCOFFSET_EDR_2M_MASK, BESMDM_DPSK_SYNCOFFSET_EDR_2M_LSB, dpsksyncoffsetedr2m);
}

__STATIC_FORCEINLINE void besmdm_dpsk_k_3_edr_3m_setf(uint8_t dpskk3edr3m)
{
    ASSERT_ERR((((uint32_t)dpskk3edr3m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_RPL_WR(BESMDM_EDR_SKY_ON_ADDR, BESMDM_DPSK_K_3_EDR_3M_MASK, BESMDM_DPSK_K_3_EDR_3M_LSB, dpskk3edr3m);
}
/**
 * @brief IQMIS_LMS_ON_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00        iqmis_comp_en   0
 * </pre>
 */
#define BESMDM_IQMIS_LMS_ON_1_ADDR   0xD0350040
#define BESMDM_IQMIS_COMP_EN_BIT    ((uint32_t)0x00000001)
#define BESMDM_IQMIS_COMP_EN_POS    0
__STATIC_FORCEINLINE void besmdm_iqmis_comp_en_setf(uint8_t iqmiscompen)
{
    ASSERT_ERR((((uint32_t)iqmiscompen << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_RPL_WR(BESMDM_IQMIS_LMS_ON_1_ADDR, BESMDM_IQMIS_COMP_EN_BIT, BESMDM_IQMIS_COMP_EN_POS, iqmiscompen);
}

/**
 * @brief IQMIS_LMS_ON_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:17        iqmis_comp_en   0x0
 * </pre>
 */
#define BESMDM_IQMIS_LMS_ON_2_ADDR   0xD035005C
#define BESMDM_IQMIS_COMP_EN_MASK   ((uint32_t)0x000E0000)
#define BESMDM_IQMIS_COMP_EN_LSB    17
__STATIC_FORCEINLINE void besmdm_iqmis_comp_setf(uint8_t iqmiscompen)
{
    ASSERT_ERR((((uint32_t)iqmiscompen << 17) & ~((uint32_t)0x000E0000)) == 0);
    REG_RPL_WR(BESMDM_IQMIS_LMS_ON_2_ADDR, BESMDM_IQMIS_COMP_EN_MASK, BESMDM_IQMIS_COMP_EN_LSB, iqmiscompen);
}

/**
 * @brief IQMIS_LMS_ON_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16     iqmis_time_th_lr   0x0
 *  15:00        iqmis_time_th   0x0
 * </pre>
 */
#define BESMDM_IQMIS_LMS_ON_3_ADDR   0xD0350120
#define BESMDM_IQMIS_TIME_TH_LR_MASK   ((uint32_t)0xFFFF0000)
#define BESMDM_IQMIS_TIME_TH_LR_LSB    16
#define BESMDM_IQMIS_TIME_TH_MASK      ((uint32_t)0x0000FFFF)
#define BESMDM_IQMIS_TIME_TH_LSB       0
__STATIC_FORCEINLINE void besmdm_iqmis_lms_on_3_pack(uint16_t iqmistimethlr, uint16_t iqmistimeth)
{
    ASSERT_ERR((((uint32_t)iqmistimethlr << 16) & ~((uint32_t)0xFFFF0000)) == 0);
    ASSERT_ERR((((uint32_t)iqmistimeth << 0) & ~((uint32_t)0x0000FFFF)) == 0);
    REG_RPL_WR(BESMDM_IQMIS_LMS_ON_3_ADDR, BESMDM_IQMIS_TIME_TH_LR_MASK, BESMDM_IQMIS_TIME_TH_LR_LSB, iqmistimethlr);
    REG_RPL_WR(BESMDM_IQMIS_LMS_ON_3_ADDR, BESMDM_IQMIS_TIME_TH_MASK, BESMDM_IQMIS_TIME_TH_LSB, iqmistimeth);
}

/**
 * @brief VALID_POSITION register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  06:04    osr_12_valib_posi   0x0
 * </pre>
 */
#define BESMDM_VALID_POSITION_ADDR   0xD0350440
#define BESMDM_OSR__12_VALIB_POSI_MASK   ((uint32_t)0x00000070)
#define BESMDM_OSR__12_VALIB_POSI_LSB    4
__STATIC_FORCEINLINE void besmdm_osr__12_valib_posi_setf(uint8_t osr12valibposi)
{
    ASSERT_ERR((((uint32_t)osr12valibposi << 4) & ~((uint32_t)0x00000070)) == 0);
    REG_RPL_WR(BESMDM_VALID_POSITION_ADDR, BESMDM_OSR__12_VALIB_POSI_MASK, BESMDM_OSR__12_VALIB_POSI_LSB, osr12valibposi);
}

/** @brief HW_AGC_PWR_LOCK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04     pwr_lock_en_slow   0
 *     03          pwr_lock_en   0
 * </pre>
 */
#define BESMDM_HW_AGC_PWR_LOCK_ADDR    0xD03500E0
#define BESMDM_PWR_LOCK_EN_SLOW_BIT    ((uint32_t)0x00000010)
#define BESMDM_PWR_LOCK_EN_SLOW_POS    4
#define BESMDM_PWR_LOCK_EN_BIT         ((uint32_t)0x00000008)
#define BESMDM_PWR_LOCK_EN_POS         3
__STATIC_FORCEINLINE void besmdm_hw_agc_pwr_lock_pack(uint8_t pwrlockenslow, uint8_t pwrlocken)
{
    ASSERT_ERR((((uint32_t)pwrlockenslow << 4) & ~((uint32_t)0x00000010)) == 0);
    ASSERT_ERR((((uint32_t)pwrlocken << 3) & ~((uint32_t)0x00000008)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_PWR_LOCK_ADDR, BESMDM_PWR_LOCK_EN_SLOW_BIT, BESMDM_PWR_LOCK_EN_SLOW_POS, pwrlockenslow);
    REG_RPL_WR(BESMDM_HW_AGC_PWR_LOCK_ADDR, BESMDM_PWR_LOCK_EN_BIT, BESMDM_PWR_LOCK_EN_POS, pwrlocken);
}

/**
 * @brief HW_AGC_OMEGA_LOCK_BT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24            k_slow_bt   0x0
 *  23:12     omega_lock_th_bt   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR   0xD03500E4
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_OFFSET 0x000000E4
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_INDEX  0x00000039
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_hw_agc_omega_lock_bt_get(void)
{
    return REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR);
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bt_set(uint32_t value)
{
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR, value);
}

// field definitions
#define BESMDM_K_SLOW_BT_MASK          ((uint32_t)0xFF000000)
#define BESMDM_K_SLOW_BT_LSB           24
#define BESMDM_K_SLOW_BT_WIDTH         ((uint32_t)0x00000008)
#define BESMDM_OMEGA_LOCK_TH_BT_MASK   ((uint32_t)0x00FFF000)
#define BESMDM_OMEGA_LOCK_TH_BT_LSB    12
#define BESMDM_OMEGA_LOCK_TH_BT_WIDTH  ((uint32_t)0x0000000C)

#define BESMDM_K_SLOW_BT_RST           0x0
#define BESMDM_OMEGA_LOCK_TH_BT_RST    0x0

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bt_pack(uint8_t kslowbt, uint16_t omegalockthbt)
{
    ASSERT_ERR((((uint32_t)kslowbt << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)omegalockthbt << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR,  ((uint32_t)kslowbt << 24) | ((uint32_t)omegalockthbt << 12));
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bt_unpack(uint8_t* kslowbt, uint16_t* omegalockthbt)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR);

    *kslowbt = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *omegalockthbt = (localVal & ((uint32_t)0x00FFF000)) >> 12;
}

__STATIC_FORCEINLINE uint8_t besmdm_k_slow_bt_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_k_slow_bt_setf(uint8_t kslowbt)
{
    ASSERT_ERR((((uint32_t)kslowbt << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)kslowbt << 24));
}

__STATIC_FORCEINLINE uint16_t besmdm_omega_lock_th_bt_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR);
    return ((localVal & ((uint32_t)0x00FFF000)) >> 12);
}

__STATIC_FORCEINLINE void besmdm_omega_lock_th_bt_setf(uint16_t omegalockthbt)
{
    ASSERT_ERR((((uint32_t)omegalockthbt << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR) & ~((uint32_t)0x00FFF000)) | ((uint32_t)omegalockthbt << 12));
}

/**
 * @brief HW_AGC_OMEGA_LOCK_BLE1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24         k_slow_ble1m   0x0
 *  23:12   omega_lock_th_ble1m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR   0xD03500EC
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_OFFSET 0x000000EC
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_INDEX  0x0000003B
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_hw_agc_omega_lock_ble1m_get(void)
{
    return REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR);
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble1m_set(uint32_t value)
{
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR, value);
}

// field definitions
#define BESMDM_K_SLOW_BLE_1M_MASK          ((uint32_t)0xFF000000)
#define BESMDM_K_SLOW_BLE_1M_LSB           24
#define BESMDM_K_SLOW_BLE_1M_WIDTH         ((uint32_t)0x00000008)
#define BESMDM_OMEGA_LOCK_TH_BLE_1M_MASK   ((uint32_t)0x00FFF000)
#define BESMDM_OMEGA_LOCK_TH_BLE_1M_LSB    12
#define BESMDM_OMEGA_LOCK_TH_BLE_1M_WIDTH  ((uint32_t)0x0000000C)

#define BESMDM_K_SLOW_BLE_1M_RST           0x0
#define BESMDM_OMEGA_LOCK_TH_BLE_1M_RST    0x0

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble1m_pack(uint8_t kslowble1m, uint16_t omegalockthble1m)
{
    ASSERT_ERR((((uint32_t)kslowble1m << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)omegalockthble1m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR,  ((uint32_t)kslowble1m << 24) | ((uint32_t)omegalockthble1m << 12));
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble1m_unpack(uint8_t* kslowble1m, uint16_t* omegalockthble1m)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR);

    *kslowble1m = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *omegalockthble1m = (localVal & ((uint32_t)0x00FFF000)) >> 12;
}

__STATIC_FORCEINLINE uint8_t besmdm_k_slow_ble_1m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_k_slow_ble_1m_setf(uint8_t kslowble1m)
{
    ASSERT_ERR((((uint32_t)kslowble1m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)kslowble1m << 24));
}

__STATIC_FORCEINLINE uint16_t besmdm_omega_lock_th_ble_1m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR);
    return ((localVal & ((uint32_t)0x00FFF000)) >> 12);
}

__STATIC_FORCEINLINE void besmdm_omega_lock_th_ble_1m_setf(uint16_t omegalockthble1m)
{
    ASSERT_ERR((((uint32_t)omegalockthble1m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR) & ~((uint32_t)0x00FFF000)) | ((uint32_t)omegalockthble1m << 12));
}

/**
 * @brief HW_AGC_OMEGA_LOCK_BLE2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24         k_slow_ble2m   0x0
 *  23:12   omega_lock_th_ble2m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR   0xD03500F4
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_OFFSET 0x000000F4
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_INDEX  0x0000003D
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_hw_agc_omega_lock_ble2m_get(void)
{
    return REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR);
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble2m_set(uint32_t value)
{
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR, value);
}

// field definitions
#define BESMDM_K_SLOW_BLE_2M_MASK          ((uint32_t)0xFF000000)
#define BESMDM_K_SLOW_BLE_2M_LSB           24
#define BESMDM_K_SLOW_BLE_2M_WIDTH         ((uint32_t)0x00000008)
#define BESMDM_OMEGA_LOCK_TH_BLE_2M_MASK   ((uint32_t)0x00FFF000)
#define BESMDM_OMEGA_LOCK_TH_BLE_2M_LSB    12
#define BESMDM_OMEGA_LOCK_TH_BLE_2M_WIDTH  ((uint32_t)0x0000000C)

#define BESMDM_K_SLOW_BLE_2M_RST           0x0
#define BESMDM_OMEGA_LOCK_TH_BLE_2M_RST    0x0

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble2m_pack(uint8_t kslowble2m, uint16_t omegalockthble2m)
{
    ASSERT_ERR((((uint32_t)kslowble2m << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)omegalockthble2m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR,  ((uint32_t)kslowble2m << 24) | ((uint32_t)omegalockthble2m << 12));
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble2m_unpack(uint8_t* kslowble2m, uint16_t* omegalockthble2m)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR);

    *kslowble2m = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *omegalockthble2m = (localVal & ((uint32_t)0x00FFF000)) >> 12;
}

__STATIC_FORCEINLINE uint8_t besmdm_k_slow_ble_2m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_k_slow_ble_2m_setf(uint8_t kslowble2m)
{
    ASSERT_ERR((((uint32_t)kslowble2m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)kslowble2m << 24));
}

__STATIC_FORCEINLINE uint16_t besmdm_omega_lock_th_ble_2m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR);
    return ((localVal & ((uint32_t)0x00FFF000)) >> 12);
}

__STATIC_FORCEINLINE void besmdm_omega_lock_th_ble_2m_setf(uint16_t omegalockthble2m)
{
    ASSERT_ERR((((uint32_t)omegalockthble2m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR) & ~((uint32_t)0x00FFF000)) | ((uint32_t)omegalockthble2m << 12));
}


/**
 * @brief HW_AGC_K_BLE2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24              k_ble2m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_K_BLE2M_ADDR   0xD03500F8
#define BESMDM_K_BLE_2M_MASK         ((uint32_t)0xFF000000)
#define BESMDM_K_BLE_2M_LSB          24
__STATIC_FORCEINLINE void besmdm_k_ble_2m_setf(uint8_t kble2m)
{
    ASSERT_ERR((((uint32_t)kble2m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_K_BLE2M_ADDR, BESMDM_K_BLE_2M_MASK, BESMDM_K_BLE_2M_LSB, kble2m);
}

/**
 * @brief HW_AGC_OMEGA_LOCK_BT_BW2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24       k_slow_bt_bw2m   0x0
 *  23:12   omega_lock_th_bt_bw2m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR   0xD0350160
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_OFFSET 0x00000160
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_INDEX  0x00000058
#define BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_hw_agc_omega_lock_bt_bw2m_get(void)
{
    return REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR);
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bt_bw2m_set(uint32_t value)
{
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR, value);
}

// field definitions
#define BESMDM_K_SLOW_BT_BW_2M_MASK          ((uint32_t)0xFF000000)
#define BESMDM_K_SLOW_BT_BW_2M_LSB           24
#define BESMDM_K_SLOW_BT_BW_2M_WIDTH         ((uint32_t)0x00000008)
#define BESMDM_OMEGA_LOCK_TH_BT_BW_2M_MASK   ((uint32_t)0x00FFF000)
#define BESMDM_OMEGA_LOCK_TH_BT_BW_2M_LSB    12
#define BESMDM_OMEGA_LOCK_TH_BT_BW_2M_WIDTH  ((uint32_t)0x0000000C)

#define BESMDM_K_SLOW_BT_BW_2M_RST           0x0
#define BESMDM_OMEGA_LOCK_TH_BT_BW_2M_RST    0x0

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bt_bw2m_pack(uint8_t kslowbtbw2m, uint16_t omegalockthbtbw2m)
{
    ASSERT_ERR((((uint32_t)kslowbtbw2m << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)omegalockthbtbw2m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR,  ((uint32_t)kslowbtbw2m << 24) | ((uint32_t)omegalockthbtbw2m << 12));
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bt_bw2m_unpack(uint8_t* kslowbtbw2m, uint16_t* omegalockthbtbw2m)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR);

    *kslowbtbw2m = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *omegalockthbtbw2m = (localVal & ((uint32_t)0x00FFF000)) >> 12;
}

__STATIC_FORCEINLINE uint8_t besmdm_k_slow_bt_bw_2m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_k_slow_bt_bw_2m_setf(uint8_t kslowbtbw2m)
{
    ASSERT_ERR((((uint32_t)kslowbtbw2m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)kslowbtbw2m << 24));
}

__STATIC_FORCEINLINE uint16_t besmdm_omega_lock_th_bt_bw_2m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR);
    return ((localVal & ((uint32_t)0x00FFF000)) >> 12);
}

__STATIC_FORCEINLINE void besmdm_omega_lock_th_bt_bw_2m_setf(uint16_t omegalockthbtbw2m)
{
    ASSERT_ERR((((uint32_t)omegalockthbtbw2m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR) & ~((uint32_t)0x00FFF000)) | ((uint32_t)omegalockthbtbw2m << 12));
}


/**
 * @brief HW_AGC_OMEGA_LOCK_BW4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24       k_slow_bt_bw4m   0x0
 *  23:12   omega_lock_th_bt_bw4m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR   0xD0350168
#define BESMDM_HW_AGC_OMEGA_LOCK_BW4M_OFFSET 0x00000168
#define BESMDM_HW_AGC_OMEGA_LOCK_BW4M_INDEX  0x0000005A
#define BESMDM_HW_AGC_OMEGA_LOCK_BW4M_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_hw_agc_omega_lock_bw4m_get(void)
{
    return REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR);
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bw4m_set(uint32_t value)
{
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR, value);
}

// field definitions
#define BESMDM_K_SLOW_BT_BW_4M_MASK          ((uint32_t)0xFF000000)
#define BESMDM_K_SLOW_BT_BW_4M_LSB           24
#define BESMDM_K_SLOW_BT_BW_4M_WIDTH         ((uint32_t)0x00000008)
#define BESMDM_OMEGA_LOCK_TH_BT_BW_4M_MASK   ((uint32_t)0x00FFF000)
#define BESMDM_OMEGA_LOCK_TH_BT_BW_4M_LSB    12
#define BESMDM_OMEGA_LOCK_TH_BT_BW_4M_WIDTH  ((uint32_t)0x0000000C)

#define BESMDM_K_SLOW_BT_BW_4M_RST           0x0
#define BESMDM_OMEGA_LOCK_TH_BT_BW_4M_RST    0x0

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bw4m_pack(uint8_t kslowbtbw4m, uint16_t omegalockthbtbw4m)
{
    ASSERT_ERR((((uint32_t)kslowbtbw4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)omegalockthbtbw4m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR,  ((uint32_t)kslowbtbw4m << 24) | ((uint32_t)omegalockthbtbw4m << 12));
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_bw4m_unpack(uint8_t* kslowbtbw4m, uint16_t* omegalockthbtbw4m)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR);

    *kslowbtbw4m = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *omegalockthbtbw4m = (localVal & ((uint32_t)0x00FFF000)) >> 12;
}

__STATIC_FORCEINLINE uint8_t besmdm_k_slow_bt_bw_4m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_k_slow_bt_bw_4m_setf(uint8_t kslowbtbw4m)
{
    ASSERT_ERR((((uint32_t)kslowbtbw4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)kslowbtbw4m << 24));
}

__STATIC_FORCEINLINE uint16_t besmdm_omega_lock_th_bt_bw_4m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR);
    return ((localVal & ((uint32_t)0x00FFF000)) >> 12);
}

__STATIC_FORCEINLINE void besmdm_omega_lock_th_bt_bw_4m_setf(uint16_t omegalockthbtbw4m)
{
    ASSERT_ERR((((uint32_t)omegalockthbtbw4m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR) & ~((uint32_t)0x00FFF000)) | ((uint32_t)omegalockthbtbw4m << 12));
}


/**
 * @brief HW_AGC_OMEGA_LOCK_BLE4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24         k_slow_ble4m   0x0
 *  23:12   omega_lock_th_ble4m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR   0xD0350178
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_OFFSET 0x00000178
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_INDEX  0x0000005E
#define BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_hw_agc_omega_lock_ble4m_get(void)
{
    return REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR);
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble4m_set(uint32_t value)
{
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR, value);
}

// field definitions
#define BESMDM_K_SLOW_BLE_4M_MASK          ((uint32_t)0xFF000000)
#define BESMDM_K_SLOW_BLE_4M_LSB           24
#define BESMDM_K_SLOW_BLE_4M_WIDTH         ((uint32_t)0x00000008)
#define BESMDM_OMEGA_LOCK_TH_BLE_4M_MASK   ((uint32_t)0x00FFF000)
#define BESMDM_OMEGA_LOCK_TH_BLE_4M_LSB    12
#define BESMDM_OMEGA_LOCK_TH_BLE_4M_WIDTH  ((uint32_t)0x0000000C)

#define BESMDM_K_SLOW_BLE_4M_RST           0x0
#define BESMDM_OMEGA_LOCK_TH_BLE_4M_RST    0x0

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble4m_pack(uint8_t kslowble4m, uint16_t omegalockthble4m)
{
    ASSERT_ERR((((uint32_t)kslowble4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)omegalockthble4m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR,  ((uint32_t)kslowble4m << 24) | ((uint32_t)omegalockthble4m << 12));
}

__STATIC_FORCEINLINE void besmdm_hw_agc_omega_lock_ble4m_unpack(uint8_t* kslowble4m, uint16_t* omegalockthble4m)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR);

    *kslowble4m = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *omegalockthble4m = (localVal & ((uint32_t)0x00FFF000)) >> 12;
}

__STATIC_FORCEINLINE uint8_t besmdm_k_slow_ble_4m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_k_slow_ble_4m_setf(uint8_t kslowble4m)
{
    ASSERT_ERR((((uint32_t)kslowble4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)kslowble4m << 24));
}

__STATIC_FORCEINLINE uint16_t besmdm_omega_lock_th_ble_4m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR);
    return ((localVal & ((uint32_t)0x00FFF000)) >> 12);
}

__STATIC_FORCEINLINE void besmdm_omega_lock_th_ble_4m_setf(uint16_t omegalockthble4m)
{
    ASSERT_ERR((((uint32_t)omegalockthble4m << 12) & ~((uint32_t)0x00FFF000)) == 0);
    REG_PL_WR(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR, (REG_PL_RD(BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR) & ~((uint32_t)0x00FFF000)) | ((uint32_t)omegalockthble4m << 12));
}

/**
 * @brief HW_AGC_K_BLE4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24              k_ble4m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_K_BLE4M_ADDR   0xD035017C
#define BESMDM_K_BLE_4M_MASK         ((uint32_t)0xFF000000)
#define BESMDM_K_BLE_4M_LSB          24
__STATIC_FORCEINLINE void besmdm_k_ble_4m_setf(uint8_t kble4m)
{
    ASSERT_ERR((((uint32_t)kble4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_K_BLE4M_ADDR, BESMDM_K_BLE_4M_MASK, BESMDM_K_BLE_4M_LSB, kble4m);
}

/**
 * @brief HW_AGC_K_ANT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                k_ant   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_K_ANT_ADDR   0xD03501B0
#define BESMDM_K_ANT_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_K_ANT_LSB    0
__STATIC_FORCEINLINE void besmdm_hw_agc_k_ant_set(uint32_t value)
{
    REG_RPL_WR(BESMDM_HW_AGC_K_ANT_ADDR, BESMDM_K_ANT_MASK, BESMDM_K_ANT_LSB, value);
}

/**
 * @brief HW_AGC_CNT_LOCK_BT_BLE1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  28:24      sel_fast_pwr_in   0x0
 *  23:00   cnt_lock_th_bt_ble1m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_CNT_LOCK_BT_BLE1M_ADDR   0xD0350104
#define BESMDM_SEL_FAST_PWR_IN_MASK            ((uint32_t)0x1F000000)
#define BESMDM_SEL_FAST_PWR_IN_LSB             24
#define BESMDM_CNT_LOCK_TH_BT_BLE_1M_MASK      ((uint32_t)0x00FFFFFF)
#define BESMDM_CNT_LOCK_TH_BT_BLE_1M_LSB       0
__STATIC_FORCEINLINE void besmdm_hw_agc_cnt_lock_bt_ble1m_pack(uint8_t selfastpwrin, uint32_t cntlockthbtble1m)
{
    ASSERT_ERR((((uint32_t)selfastpwrin << 24) & ~((uint32_t)0x1F000000)) == 0);
    ASSERT_ERR((((uint32_t)cntlockthbtble1m << 0) & ~((uint32_t)0x00FFFFFF)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_BT_BLE1M_ADDR, BESMDM_SEL_FAST_PWR_IN_MASK, BESMDM_SEL_FAST_PWR_IN_LSB, selfastpwrin);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_BT_BLE1M_ADDR, BESMDM_CNT_LOCK_TH_BT_BLE_1M_MASK, BESMDM_CNT_LOCK_TH_BT_BLE_1M_LSB, cntlockthbtble1m);
}

/**
 * @brief HW_AGC_CNT_LOCK_BLE2M_BLELR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  28:24      sel_fast_pwr_in   0x0
 *  23:00   cnt_lock_th_ble2m_blelr   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_CNT_LOCK_BLE2M_BLELR_ADDR   0xD0350108
#define BESMDM_SEL_FAST_PWR_IN_MASK               ((uint32_t)0x1F000000)
#define BESMDM_SEL_FAST_PWR_IN_LSB                24
#define BESMDM_CNT_LOCK_TH_BLE_2M_BLELR_MASK      ((uint32_t)0x00FFFFFF)
#define BESMDM_CNT_LOCK_TH_BLE_2M_BLELR_LSB       0
__STATIC_FORCEINLINE void besmdm_hw_agc_cnt_lock_ble2m_blelr_pack(uint8_t selfastpwrin, uint32_t cntlockthble2mblelr)
{
    ASSERT_ERR((((uint32_t)selfastpwrin << 24) & ~((uint32_t)0x1F000000)) == 0);
    ASSERT_ERR((((uint32_t)cntlockthble2mblelr << 0) & ~((uint32_t)0x00FFFFFF)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_BLE2M_BLELR_ADDR, BESMDM_SEL_FAST_PWR_IN_MASK, BESMDM_SEL_FAST_PWR_IN_LSB, selfastpwrin);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_BLE2M_BLELR_ADDR, BESMDM_CNT_LOCK_TH_BLE_2M_BLELR_MASK, BESMDM_CNT_LOCK_TH_BLE_2M_BLELR_LSB, cntlockthble2mblelr);
}

/**
 * @brief HW_AGC_CNT_LOCK_BW2M_BW4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   cnt_lock_th_bt_bw2m_bw4m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_CNT_LOCK_BW2M_BW4M_ADDR    0xD03501A8
#define BESMDM_CNT_LOCK_TH_BT_BW_2M_BW_4M_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_CNT_LOCK_TH_BT_BW_2M_BW_4M_LSB    0
__STATIC_FORCEINLINE void besmdm_cnt_lock_th_bt_bw_2m_bw_4m_setf(uint32_t cntlockthbtbw2mbw4m)
{
    ASSERT_ERR((((uint32_t)cntlockthbtbw2mbw4m << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_BW2M_BW4M_ADDR, BESMDM_CNT_LOCK_TH_BT_BW_2M_BW_4M_MASK, BESMDM_CNT_LOCK_TH_BT_BW_2M_BW_4M_LSB, cntlockthbtbw2mbw4m);
}

/**
 * @brief HW_AGC_CNT_LOCK_BT_BLE4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  11:00   cnt_lock_th_bt_ble4m   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_CNT_LOCK_BT_BLE4M_ADDR   0xD03501AC
#define BESMDM_CNT_LOCK_TH_BT_BLE_4M_MASK      ((uint32_t)0x00000FFF)
#define BESMDM_CNT_LOCK_TH_BT_BLE_4M_LSB       0
__STATIC_FORCEINLINE void besmdm_cnt_lock_th_bt_ble_4m_setf(uint16_t cntlockthbtble4m)
{
    ASSERT_ERR((((uint32_t)cntlockthbtble4m << 0) & ~((uint32_t)0x00000FFF)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_BT_BLE4M_ADDR, BESMDM_CNT_LOCK_TH_BT_BLE_4M_MASK, BESMDM_CNT_LOCK_TH_BT_BLE_4M_LSB, cntlockthbtble4m);
}

/**
 * @brief HW_AGC_CNT_LOCK_ANT1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   cnt_lock_th_ant1m_pt1_pt2   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_CNT_LOCK_ANT1M_ADDR          0xD0350174
#define BESMDM_CNT_LOCK_TH_ANT_1M_PT_1_PT_2_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_CNT_LOCK_TH_ANT_1M_PT_1_PT_2_LSB    0
__STATIC_FORCEINLINE void besmdm_cnt_lock_th_ant_1m_pt_1_pt_2_setf(uint32_t cntlockthant1mpt1pt2)
{
    ASSERT_ERR((((uint32_t)cntlockthant1mpt1pt2 << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_ANT1M_ADDR, BESMDM_CNT_LOCK_TH_ANT_1M_PT_1_PT_2_MASK, BESMDM_CNT_LOCK_TH_ANT_1M_PT_1_PT_2_LSB, cntlockthant1mpt1pt2);
}

/**
 * @brief HW_AGC_CNT_LOCK_ANT2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   cnt_lock_th_ant2m_pt1_pt2   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_CNT_LOCK_ANT2M_ADDR          0xD0350134
#define BESMDM_CNT_LOCK_TH_ANT_2M_PT_1_PT_2_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_CNT_LOCK_TH_ANT_2M_PT_1_PT_2_LSB    0
__STATIC_FORCEINLINE void besmdm_cnt_lock_th_ant_2m_pt_1_pt_2_setf(uint32_t cntlockthant2mpt1pt2)
{
    ASSERT_ERR((((uint32_t)cntlockthant2mpt1pt2 << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_CNT_LOCK_ANT2M_ADDR, BESMDM_CNT_LOCK_TH_ANT_2M_PT_1_PT_2_MASK, BESMDM_CNT_LOCK_TH_ANT_2M_PT_1_PT_2_LSB, cntlockthant2mpt1pt2);
}

/**
 * @brief HW_AGC_RRC_GAIN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     20   hwagc_rrc_gain_sel   0
 * </pre>
 */
#define BESMDM_HW_AGC_RRC_GAIN_ADDR   0xD03502C0
#define BESMDM_HWAGC_RRC_GAIN_SEL_BIT    ((uint32_t)0x00100000)
#define BESMDM_HWAGC_RRC_GAIN_SEL_POS    20
__STATIC_FORCEINLINE void besmdm_hwagc_rrc_gain_sel_setf(uint8_t hwagcrrcgainsel)
{
    ASSERT_ERR((((uint32_t)hwagcrrcgainsel << 20) & ~((uint32_t)0x00100000)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_RRC_GAIN_ADDR, BESMDM_HWAGC_RRC_GAIN_SEL_BIT, BESMDM_HWAGC_RRC_GAIN_SEL_POS, hwagcrrcgainsel);
}

/**
 * @brief MODEM_DELAY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00          modem_delay   0x0
 * </pre>
 */
#define BESMDM_MODEM_DELAY_ADDR   0xD035020C
#define BESMDM_MODEM_DELAY_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_MODEM_DELAY_LSB    0
__STATIC_FORCEINLINE void besmdm_modem_delay_setf(uint32_t modemdelay)
{
    ASSERT_ERR((((uint32_t)modemdelay << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_MODEM_DELAY_ADDR, BESMDM_MODEM_DELAY_MASK, BESMDM_MODEM_DELAY_LSB, modemdelay);
}

/**
 * @brief ONE_TONE_SET_GAIN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00    one_tone_set_gain   0x0
 * </pre>
 */
#define BESMDM_ONE_TONE_SET_GAIN_ADDR   0xD0350028
#define BESMDM_ONE_TONE_SET_GAIN_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_ONE_TONE_SET_GAIN_LSB    0
__STATIC_FORCEINLINE void besmdm_one_tone_set_gain_setf(uint32_t onetonesetgain)
{
    ASSERT_ERR((((uint32_t)onetonesetgain << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_ONE_TONE_SET_GAIN_ADDR, BESMDM_ONE_TONE_SET_GAIN_MASK, BESMDM_ONE_TONE_SET_GAIN_LSB, onetonesetgain);
}

/**
 * @brief ONE_TONE_SET_FREQ register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00    one_tone_set_freq   0x0
 * </pre>
 */
#define BESMDM_ONE_TONE_SET_FREQ_ADDR   0xD035002C
#define BESMDM_ONE_TONE_SET_FREQ_MASK   ((uint32_t)0x0000000F)
#define BESMDM_ONE_TONE_SET_FREQ_LSB    0
__STATIC_FORCEINLINE void besmdm_one_tone_set_freq_setf(uint8_t onetonesetfreq)
{
    ASSERT_ERR((((uint32_t)onetonesetfreq << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_RPL_WR(BESMDM_ONE_TONE_SET_FREQ_ADDR, BESMDM_ONE_TONE_SET_FREQ_MASK, BESMDM_ONE_TONE_SET_FREQ_LSB, onetonesetfreq);
}

/**
 * @brief MIX_MODE_CONFIG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     30            start_mix   0
 * </pre>
 */
#define BESMDM_MIX_MODE_CONFIG_ADDR   0xD0350334
#define BESMDM_START_MIX_BIT    ((uint32_t)0x40000000)
#define BESMDM_START_MIX_POS    30
__STATIC_FORCEINLINE void besmdm_start_mix_setf(uint8_t startmix)
{
    ASSERT_ERR((((uint32_t)startmix << 30) & ~((uint32_t)0x40000000)) == 0);
    REG_RPL_WR(BESMDM_MIX_MODE_CONFIG_ADDR, BESMDM_START_MIX_BIT, BESMDM_START_MIX_POS, startmix);
}

/**
 * @brief ONE_TONE_ENERGY_GET_I register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  21:00        i_data_energy   0x0
 * </pre>
 */
#define BESMDM_ONE_TONE_ENERGY_GET_I_ADDR   0xD0350338
#define BESMDM_I_DATA_ENERGY_MASK   ((uint32_t)0x003FFFFF)
#define BESMDM_I_DATA_ENERGY_LSB    0
__STATIC_FORCEINLINE void besmdm_i_data_energy_setf(uint32_t idataenergy)
{
    ASSERT_ERR((((uint32_t)idataenergy << 0) & ~((uint32_t)0x003FFFFF)) == 0);
    REG_RPL_WR(BESMDM_ONE_TONE_ENERGY_GET_I_ADDR, BESMDM_I_DATA_ENERGY_MASK, BESMDM_I_DATA_ENERGY_LSB, idataenergy);
}

/**
 * @brief ONE_TONE_ENERGY_GET_Q register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  21:00        q_data_energy   0x0
 * </pre>
 */
#define BESMDM_ONE_TONE_ENERGY_GET_Q_ADDR   0xD035033C
#define BESMDM_Q_DATA_ENERGY_MASK   ((uint32_t)0x003FFFFF)
#define BESMDM_Q_DATA_ENERGY_LSB    0
__STATIC_FORCEINLINE void besmdm_q_data_energy_setf(uint32_t qdataenergy)
{
    ASSERT_ERR((((uint32_t)qdataenergy << 0) & ~((uint32_t)0x003FFFFF)) == 0);
    REG_RPL_WR(BESMDM_ONE_TONE_ENERGY_GET_Q_ADDR, BESMDM_Q_DATA_ENERGY_MASK, BESMDM_Q_DATA_ENERGY_LSB, qdataenergy);
}

/**
 * @brief FASTACK_TXEX register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     30         fastack_txex   0
 *     29           fastack_32   0
 *  28:26     corr_preamble_fa   0x0
 *     25      err_chk_mode_fa   0
 *     24       corr_new_en_fa   0
 *     23         corr_mode_fa   0
 *  22:16           corr_th_fa   0x0
 *  15:08      spwr_corr_th_fa   0x0
 *  07:00           spwr_th_fa   0x0
 * </pre>
 */
#define BESMDM_FASTACK_TXEX_ADDR   0xD0350228
#define BESMDM_FASTACK_TXEX_BIT        ((uint32_t)0x40000000)
#define BESMDM_FASTACK_TXEX_POS        30
#define BESMDM_FASTACK__32_BIT         ((uint32_t)0x20000000)
#define BESMDM_FASTACK__32_POS         29
#define BESMDM_CORR_PREAMBLE_FA_MASK   ((uint32_t)0x1C000000)
#define BESMDM_CORR_PREAMBLE_FA_LSB    26
#define BESMDM_ERR_CHK_MODE_FA_BIT     ((uint32_t)0x02000000)
#define BESMDM_ERR_CHK_MODE_FA_POS     25
#define BESMDM_CORR_NEW_EN_FA_BIT      ((uint32_t)0x01000000)
#define BESMDM_CORR_NEW_EN_FA_POS      24
#define BESMDM_CORR_MODE_FA_BIT        ((uint32_t)0x00800000)
#define BESMDM_CORR_MODE_FA_POS        23
#define BESMDM_CORR_TH_FA_MASK         ((uint32_t)0x007F0000)
#define BESMDM_CORR_TH_FA_LSB          16
#define BESMDM_SPWR_CORR_TH_FA_MASK    ((uint32_t)0x0000FF00)
#define BESMDM_SPWR_CORR_TH_FA_LSB     8
#define BESMDM_SPWR_TH_FA_MASK         ((uint32_t)0x000000FF)
#define BESMDM_SPWR_TH_FA_LSB          0
__STATIC_FORCEINLINE void besmdm_fastack_txex_pack(uint8_t fastacktxex, uint8_t fastack32, uint8_t corrpreamblefa, uint8_t errchkmodefa, uint8_t corrnewenfa, uint8_t corrmodefa, uint8_t corrthfa, uint8_t spwrcorrthfa, uint8_t spwrthfa)
{
    ASSERT_ERR((((uint32_t)fastacktxex << 30) & ~((uint32_t)0x40000000)) == 0);
    ASSERT_ERR((((uint32_t)fastack32 << 29) & ~((uint32_t)0x20000000)) == 0);
    ASSERT_ERR((((uint32_t)corrpreamblefa << 26) & ~((uint32_t)0x1C000000)) == 0);
    ASSERT_ERR((((uint32_t)errchkmodefa << 25) & ~((uint32_t)0x02000000)) == 0);
    ASSERT_ERR((((uint32_t)corrnewenfa << 24) & ~((uint32_t)0x01000000)) == 0);
    ASSERT_ERR((((uint32_t)corrmodefa << 23) & ~((uint32_t)0x00800000)) == 0);
    ASSERT_ERR((((uint32_t)corrthfa << 16) & ~((uint32_t)0x007F0000)) == 0);
    ASSERT_ERR((((uint32_t)spwrcorrthfa << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)spwrthfa << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_FASTACK_TXEX_BIT, BESMDM_FASTACK_TXEX_POS, fastacktxex);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_FASTACK__32_BIT, BESMDM_FASTACK__32_POS, fastack32);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_CORR_PREAMBLE_FA_MASK, BESMDM_CORR_PREAMBLE_FA_LSB, corrpreamblefa);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_ERR_CHK_MODE_FA_BIT, BESMDM_ERR_CHK_MODE_FA_POS, errchkmodefa);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_CORR_NEW_EN_FA_BIT, BESMDM_CORR_NEW_EN_FA_POS, corrnewenfa);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_CORR_MODE_FA_BIT, BESMDM_CORR_MODE_FA_POS, corrmodefa);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_CORR_TH_FA_MASK, BESMDM_CORR_TH_FA_LSB, corrthfa);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_SPWR_CORR_TH_FA_MASK, BESMDM_SPWR_CORR_TH_FA_LSB, spwrcorrthfa);
    REG_RPL_WR(BESMDM_FASTACK_TXEX_ADDR, BESMDM_SPWR_TH_FA_MASK, BESMDM_SPWR_TH_FA_LSB, spwrthfa);
}

/**
 * @brief IQMCNTL_ADDR_CT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31      int_en_mismatch   0
 *     30          int_en_dump   0
 *     29       init_gain_mode   0
 *  27:14      int_tx_dccomp_i   0x0
 *  13:00      int_tx_dccomp_q   0x0
 * </pre>
 */
#define BESMDM_IQMCNTL_ADDR_CT_ADDR   0xD0350250
#define BESMDM_INT_EN_MISMATCH_BIT    ((uint32_t)0x80000000)
#define BESMDM_INT_EN_MISMATCH_POS    31
#define BESMDM_INT_EN_DUMP_BIT        ((uint32_t)0x40000000)
#define BESMDM_INT_EN_DUMP_POS        30
#define BESMDM_HDT_INT_TX_IQIMB_EN_POLAR_BIT      ((uint32_t)0x20000000)
#define BESMDM_HDT_INT_TX_IQIMB_EN_POLAR_POS      29
#define BESMDM_HDT_INT_TX_IQIMB_EN__2POINT_BIT    ((uint32_t)0x10000000)
#define BESMDM_HDT_INT_TX_IQIMB_EN__2POINT_POS    28
#define BESMDM_INT_TX_DCCOMP_I_MASK   ((uint32_t)0x0FFFC000)
#define BESMDM_INT_TX_DCCOMP_I_LSB    14
#define BESMDM_INT_TX_DCCOMP_Q_MASK   ((uint32_t)0x00003FFF)
#define BESMDM_INT_TX_DCCOMP_Q_LSB    0
__STATIC_FORCEINLINE void besmdm_hdt_int_tx_iqimb_en_polar_setf(uint8_t hdtinttxiqimbenpolar)
{
    ASSERT_ERR((((uint32_t)hdtinttxiqimbenpolar << 29) & ~((uint32_t)0x20000000)) == 0);
    REG_RPL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, BESMDM_HDT_INT_TX_IQIMB_EN_POLAR_BIT, BESMDM_HDT_INT_TX_IQIMB_EN_POLAR_POS, hdtinttxiqimbenpolar);
}

__STATIC_FORCEINLINE void besmdm_hdt_int_tx_iqimb_en__2point_setf(uint8_t hdtinttxiqimben2point)
{
    ASSERT_ERR((((uint32_t)hdtinttxiqimben2point << 28) & ~((uint32_t)0x10000000)) == 0);
    REG_RPL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, BESMDM_HDT_INT_TX_IQIMB_EN__2POINT_BIT, BESMDM_HDT_INT_TX_IQIMB_EN__2POINT_POS, hdtinttxiqimben2point);
}

/**
 * @brief RC_CHANNEL_STEP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:00      rc_channel_step   0x0
 * </pre>
 */
#define BESMDM_RC_CHANNEL_STEP_ADDR   0xD035023C
#define BESMDM_RC_CHANNEL_STEP_MASK   ((uint32_t)0x000FFFFF)
#define BESMDM_RC_CHANNEL_STEP_LSB    0
__STATIC_FORCEINLINE void besmdm_rc_channel_step_setf(uint32_t rcchannelstep)
{
    ASSERT_ERR((((uint32_t)rcchannelstep << 0) & ~((uint32_t)0x000FFFFF)) == 0);
    REG_RPL_WR(BESMDM_RC_CHANNEL_STEP_ADDR, BESMDM_RC_CHANNEL_STEP_MASK, BESMDM_RC_CHANNEL_STEP_LSB, rcchannelstep);
}

/**
 * @brief OLD_DEMODULATE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     28       ant_ahi_dem_en   0
 *  13:10          ahi_lock_th   0x0
 *  06:02    ahi_compdl_offset   0x0
 *     00       old_demodulate   0
 * </pre>
 */
#define BESMDM_OLD_DEMODULATE_ADDR   0xD035000C
#define BESMDM_ANT_AHI_DEM_EN_BIT       ((uint32_t)0x10000000)
#define BESMDM_ANT_AHI_DEM_EN_POS       28
#define BESMDM_AHI_LOCK_TH_MASK         ((uint32_t)0x00003C00)
#define BESMDM_AHI_LOCK_TH_LSB          10
#define BESMDM_AHI_COMPDL_OFFSET_MASK   ((uint32_t)0x0000007C)
#define BESMDM_AHI_COMPDL_OFFSET_LSB    2
#define BESMDM_OLD_DEMODULATE_BIT       ((uint32_t)0x00000001)
#define BESMDM_OLD_DEMODULATE_POS       0
__STATIC_FORCEINLINE void besmdm_old_demodulate_pack(uint8_t antahidemen, uint8_t ahilockth, uint8_t ahicompdloffset, uint8_t olddemodulate)
{
    ASSERT_ERR((((uint32_t)antahidemen << 28) & ~((uint32_t)0x10000000)) == 0);
    ASSERT_ERR((((uint32_t)ahilockth << 10) & ~((uint32_t)0x00003C00)) == 0);
    ASSERT_ERR((((uint32_t)ahicompdloffset << 2) & ~((uint32_t)0x0000007C)) == 0);
    ASSERT_ERR((((uint32_t)olddemodulate << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_RPL_WR(BESMDM_OLD_DEMODULATE_ADDR, BESMDM_ANT_AHI_DEM_EN_BIT, BESMDM_ANT_AHI_DEM_EN_POS, antahidemen);
    REG_RPL_WR(BESMDM_OLD_DEMODULATE_ADDR, BESMDM_AHI_LOCK_TH_MASK, BESMDM_AHI_LOCK_TH_LSB, ahilockth);
    REG_RPL_WR(BESMDM_OLD_DEMODULATE_ADDR, BESMDM_AHI_COMPDL_OFFSET_MASK, BESMDM_AHI_COMPDL_OFFSET_LSB, ahicompdloffset);
    REG_RPL_WR(BESMDM_OLD_DEMODULATE_ADDR, BESMDM_OLD_DEMODULATE_BIT, BESMDM_OLD_DEMODULATE_POS, olddemodulate);
}
/**
 * @brief RC_STEP_BW4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:00         rc_step_bw4m   0x0
 * </pre>
 */
#define BESMDM_RC_STEP_BW4M_ADDR   0xD0350150
#define BESMDM_RC_STEP_BW_4M_MASK   ((uint32_t)0x01FFFFFF)
#define BESMDM_RC_STEP_BW_4M_LSB    0
__STATIC_FORCEINLINE void besmdm_rc_step_bw_4m_setf(uint32_t rcstepbw4m)
{
    ASSERT_ERR((((uint32_t)rcstepbw4m << 0) & ~((uint32_t)0x01FFFFFF)) == 0);
    REG_RPL_WR(BESMDM_RC_STEP_BW4M_ADDR, BESMDM_RC_STEP_BW_4M_MASK, BESMDM_RC_STEP_BW_4M_LSB, rcstepbw4m);
}

/**
 * @brief RC_CH_STEP__4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:00        rc_ch_step_4M   0x0
 * </pre>
 */
#define BESMDM_RC_CH_STEP__4M_ADDR   0xD0350158
#define BESMDM_RC_CH_STEP__4M_MASK   ((uint32_t)0x000FFFFF)
#define BESMDM_RC_CH_STEP__4M_LSB    0
__STATIC_FORCEINLINE void besmdm_rc_ch_step__4m_setf(uint32_t rcchstep4m)
{
    ASSERT_ERR((((uint32_t)rcchstep4m << 0) & ~((uint32_t)0x000FFFFF)) == 0);
    REG_RPL_WR(BESMDM_RC_CH_STEP__4M_ADDR, BESMDM_RC_CH_STEP__4M_MASK, BESMDM_RC_CH_STEP__4M_LSB, rcchstep4m);
}


/**
 * @brief FSC_IF_BW4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16          fsc_if_bw4m   0x0
 *  15:00           rx_if_bw4m   0x0
 * </pre>
 */
#define BESMDM_FSC_IF_BW4M_ADDR   0xD0350148
#define BESMDM_FSC_IF_BW_4M_MASK   ((uint32_t)0xFFFF0000)
#define BESMDM_FSC_IF_BW_4M_LSB    16
#define BESMDM_RX_IF_BW_4M_MASK    ((uint32_t)0x0000FFFF)
#define BESMDM_RX_IF_BW_4M_LSB     0
__STATIC_FORCEINLINE void besmdm_fsc_if_bw4m_pack(uint16_t fscifbw4m, uint16_t rxifbw4m)
{
    ASSERT_ERR((((uint32_t)fscifbw4m << 16) & ~((uint32_t)0xFFFF0000)) == 0);
    ASSERT_ERR((((uint32_t)rxifbw4m << 0) & ~((uint32_t)0x0000FFFF)) == 0);
    REG_RPL_WR(BESMDM_FSC_IF_BW4M_ADDR,  BESMDM_FSC_IF_BW_4M_MASK, BESMDM_FSC_IF_BW_4M_LSB, fscifbw4m);
    REG_RPL_WR(BESMDM_FSC_IF_BW4M_ADDR,  BESMDM_RX_IF_BW_4M_MASK, BESMDM_RX_IF_BW_4M_LSB, rxifbw4m);
}

/**
 * @brief RXGFSK_RX_STO register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     17       macphy_glich_en   0x0
 *  16:05   maxhold_delaycnt_th   0x0
 *     00     rxgfsk_rx_sto_en    0x0
 * </pre>
 */
#define BESMDM_RXGFSK_RX_STO_ADDR   0xD0350400
#define BESMDM_MACPHY_GLICH_EN_BIT        ((uint32_t)0x00020000)
#define BESMDM_MACPHY_GLICH_EN_POS        17
#define BESMDM_MAXHOLD_DELAYCNT_TH_MASK   ((uint32_t)0x0001FFE0)
#define BESMDM_MAXHOLD_DELAYCNT_TH_LSB    5
#define BESMDM_RXGFSK_RX_STO_EN_BIT       ((uint32_t)0x00000001)
#define BESMDM_RXGFSK_RX_STO_EN_POS       0

__STATIC_FORCEINLINE void besmdm_macphy_glich_en_setf(uint8_t macphyglichen)
{
    ASSERT_ERR((((uint32_t)macphyglichen << 17) & ~((uint32_t)0x00020000)) == 0);
    REG_PL_WR(BESMDM_RXGFSK_RX_STO_ADDR, (REG_PL_RD(BESMDM_RXGFSK_RX_STO_ADDR) & ~((uint32_t)0x00020000)) | ((uint32_t)macphyglichen << 17));
}

__STATIC_FORCEINLINE void besmdm_maxhold_delaycnt_th_setf(uint16_t maxholddelaycntth)
{
    ASSERT_ERR((((uint32_t)maxholddelaycntth << 5) & ~((uint32_t)0x0001FFE0)) == 0);
    REG_PL_WR(BESMDM_RXGFSK_RX_STO_ADDR, (REG_PL_RD(BESMDM_RXGFSK_RX_STO_ADDR) & ~((uint32_t)0x0001FFE0)) | ((uint32_t)maxholddelaycntth << 5));
}

__STATIC_FORCEINLINE void besmdm_rxgfsk_rx_sto_en_setf(uint8_t rxgfskrxstoen)
{
    ASSERT_ERR((((uint32_t)rxgfskrxstoen << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_PL_WR(BESMDM_RXGFSK_RX_STO_ADDR, (REG_PL_RD(BESMDM_RXGFSK_RX_STO_ADDR) & ~((uint32_t)0x00000001)) | ((uint32_t)rxgfskrxstoen << 0));
}

/**
 * @brief RX_STARTUP_DELAY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24   tx_startup_delay_bw4m   0x0
 *  23:16   tx_startup_delay_bw2m   0x0
 *  15:08   rx_startup_delay_4m   0x0
 *  07:00   rx_startup_delay_bw2m   0x0
 * </pre>
 */
#define BESMDM_RX_STARTUP_DELAY_ADDR   0xD0350438
#define BESMDM_RX_STARTUP_DELAY_OFFSET 0x00000438
#define BESMDM_RX_STARTUP_DELAY_INDEX  0x0000010E
#define BESMDM_RX_STARTUP_DELAY_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_rx_startup_delay_get(void)
{
    return REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR);
}

__STATIC_FORCEINLINE void besmdm_rx_startup_delay_set(uint32_t value)
{
    REG_PL_WR(BESMDM_RX_STARTUP_DELAY_ADDR, value);
}
// field definitions
#define BESMDM_TX_STARTUP_DELAY_BW_4M_MASK   ((uint32_t)0xFF000000)
#define BESMDM_TX_STARTUP_DELAY_BW_4M_LSB    24
#define BESMDM_TX_STARTUP_DELAY_BW_4M_WIDTH  ((uint32_t)0x00000008)
#define BESMDM_TX_STARTUP_DELAY_BW_2M_MASK   ((uint32_t)0x00FF0000)
#define BESMDM_TX_STARTUP_DELAY_BW_2M_LSB    16
#define BESMDM_TX_STARTUP_DELAY_BW_2M_WIDTH  ((uint32_t)0x00000008)
#define BESMDM_RX_STARTUP_DELAY__4M_MASK     ((uint32_t)0x0000FF00)
#define BESMDM_RX_STARTUP_DELAY__4M_LSB      8
#define BESMDM_RX_STARTUP_DELAY__4M_WIDTH    ((uint32_t)0x00000008)
#define BESMDM_RX_STARTUP_DELAY_BW_2M_MASK   ((uint32_t)0x000000FF)
#define BESMDM_RX_STARTUP_DELAY_BW_2M_LSB    0
#define BESMDM_RX_STARTUP_DELAY_BW_2M_WIDTH  ((uint32_t)0x00000008)

#define BESMDM_TX_STARTUP_DELAY_BW_4M_RST    0x0
#define BESMDM_TX_STARTUP_DELAY_BW_2M_RST    0x0
#define BESMDM_RX_STARTUP_DELAY__4M_RST      0x0
#define BESMDM_RX_STARTUP_DELAY_BW_2M_RST    0x0

__STATIC_FORCEINLINE void besmdm_rx_startup_delay_pack(uint8_t txstartupdelaybw4m, uint8_t txstartupdelaybw2m, uint8_t rxstartupdelay4m, uint8_t rxstartupdelaybw2m)
{
    ASSERT_ERR((((uint32_t)txstartupdelaybw4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)txstartupdelaybw2m << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)rxstartupdelay4m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)rxstartupdelaybw2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_RX_STARTUP_DELAY_ADDR,  ((uint32_t)txstartupdelaybw4m << 24) | ((uint32_t)txstartupdelaybw2m << 16) | ((uint32_t)rxstartupdelay4m << 8) | ((uint32_t)rxstartupdelaybw2m << 0));
}

__STATIC_FORCEINLINE void besmdm_rx_startup_delay_unpack(uint8_t* txstartupdelaybw4m, uint8_t* txstartupdelaybw2m, uint8_t* rxstartupdelay4m, uint8_t* rxstartupdelaybw2m)
{
    uint32_t localVal = REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR);

    *txstartupdelaybw4m = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *txstartupdelaybw2m = (localVal & ((uint32_t)0x00FF0000)) >> 16;
    *rxstartupdelay4m = (localVal & ((uint32_t)0x0000FF00)) >> 8;
    *rxstartupdelaybw2m = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__STATIC_FORCEINLINE uint8_t besmdm_tx_startup_delay_bw_4m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_tx_startup_delay_bw_4m_setf(uint8_t txstartupdelaybw4m)
{
    ASSERT_ERR((((uint32_t)txstartupdelaybw4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_RX_STARTUP_DELAY_ADDR, (REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)txstartupdelaybw4m << 24));
}

__STATIC_FORCEINLINE uint8_t besmdm_tx_startup_delay_bw_2m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR);
    return ((localVal & ((uint32_t)0x00FF0000)) >> 16);
}

__STATIC_FORCEINLINE void besmdm_tx_startup_delay_bw_2m_setf(uint8_t txstartupdelaybw2m)
{
    ASSERT_ERR((((uint32_t)txstartupdelaybw2m << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BESMDM_RX_STARTUP_DELAY_ADDR, (REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)txstartupdelaybw2m << 16));
}

__STATIC_FORCEINLINE uint8_t besmdm_rx_startup_delay__4m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR);
    return ((localVal & ((uint32_t)0x0000FF00)) >> 8);
}

__STATIC_FORCEINLINE void besmdm_rx_startup_delay__4m_setf(uint8_t rxstartupdelay4m)
{
    ASSERT_ERR((((uint32_t)rxstartupdelay4m << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BESMDM_RX_STARTUP_DELAY_ADDR, (REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)rxstartupdelay4m << 8));
}

__STATIC_FORCEINLINE uint8_t besmdm_rx_startup_delay_bw_2m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_rx_startup_delay_bw_2m_setf(uint8_t rxstartupdelaybw2m)
{
    ASSERT_ERR((((uint32_t)rxstartupdelaybw2m << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_RX_STARTUP_DELAY_ADDR, (REG_PL_RD(BESMDM_RX_STARTUP_DELAY_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)rxstartupdelaybw2m << 0));
}

/**
 * @brief INT_OSR12_BLE2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00          osr12_ble2m   0x0
 * </pre>
 */
#define BESMDM_INT_OSR12_BLE2M_ADDR   0xD0350140
#define BESMDM_OSR_12_BLE_2M_MASK   ((uint32_t)0x00000003)
#define BESMDM_OSR_12_BLE_2M_LSB    0
__STATIC_FORCEINLINE void besmdm_osr_12_ble_2m_setf(uint8_t osr12ble2m)
{
    ASSERT_ERR((((uint32_t)osr12ble2m << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_RPL_WR(BESMDM_INT_OSR12_BLE2M_ADDR, BESMDM_OSR_12_BLE_2M_MASK, BESMDM_OSR_12_BLE_2M_LSB, osr12ble2m);
}

/**
 * @brief K_BT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24                 k_bt   0x0
 * </pre>
 */
#define BESMDM_K_BT_ADDR   0xD03500E8
#define BESMDM_K_BT_MASK   ((uint32_t)0xFF000000)
#define BESMDM_K_BT_LSB    24
__STATIC_FORCEINLINE void besmdm_k_bt_setf(uint8_t kbt)
{
    ASSERT_ERR((((uint32_t)kbt << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_RPL_WR(BESMDM_K_BT_ADDR, BESMDM_K_BT_MASK, BESMDM_K_BT_LSB, kbt);
}

/**
 * @brief K_BLE_1M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24              k_ble1m   0x0
 * </pre>
 */
#define BESMDM_K_BLE_1M_ADDR   0xD03500F0
#define BESMDM_K_BLE_1M_MASK   ((uint32_t)0xFF000000)
#define BESMDM_K_BLE_1M_LSB    24
__STATIC_FORCEINLINE void besmdm_k_ble_1m_setf(uint8_t kble1m)
{
    ASSERT_ERR((((uint32_t)kble1m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_RPL_WR(BESMDM_K_BLE_1M_ADDR, BESMDM_K_BLE_1M_MASK, BESMDM_K_BLE_1M_LSB, kble1m);
}

/**
 * @brief K_BT_BW_2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24            k_bt_bw2m   0x0
 * </pre>
 */
#define BESMDM_K_BT_BW_2M_ADDR   0xD0350164
#define BESMDM_K_BT_BW_2M_MASK   ((uint32_t)0xFF000000)
#define BESMDM_K_BT_BW_2M_LSB    24
__STATIC_FORCEINLINE void besmdm_k_bt_bw_2m_setf(uint8_t kbtbw2m)
{
    ASSERT_ERR((((uint32_t)kbtbw2m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_RPL_WR(BESMDM_K_BT_BW_2M_ADDR, BESMDM_K_BT_BW_2M_MASK, BESMDM_K_BT_BW_2M_LSB, kbtbw2m);
}

/**
 * @brief K_BT_BW_4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24            k_bt_bw4m   0x0
 * </pre>
 */
#define BESMDM_K_BT_BW_4M_ADDR   0xD035016C
#define BESMDM_K_BT_BW_4M_MASK   ((uint32_t)0xFF000000)
#define BESMDM_K_BT_BW_4M_LSB    24
__STATIC_FORCEINLINE void besmdm_k_bt_bw_4m_setf(uint8_t kbtbw4m)
{
    ASSERT_ERR((((uint32_t)kbtbw4m << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_RPL_WR(BESMDM_K_BT_BW_4M_ADDR, BESMDM_K_BT_BW_4M_MASK, BESMDM_K_BT_BW_4M_LSB, kbtbw4m);
}

/**
 * @brief K_SLOW_ANT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00           k_slow_ant   0x0
 * </pre>
 */
#define BESMDM_K_SLOW_ANT_ADDR   0xD0350170
#define BESMDM_K_SLOW_ANT_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_K_SLOW_ANT_LSB    0
__STATIC_FORCEINLINE void besmdm_k_slow_ant_setf(uint32_t kslowant)
{
    ASSERT_ERR((((uint32_t)kslowant << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_K_SLOW_ANT_ADDR, BESMDM_K_SLOW_ANT_MASK, BESMDM_K_SLOW_ANT_LSB, kslowant);
}

/**
 * @brief INT_DACFIFO_BYPASS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     03   int_dacfifo_bypass   0
 * </pre>
 */
#define BESMDM_INT_DACFIFO_BYPASS_ADDR   0xD0350324
#define BESMDM_INT_DACFIFO_BYPASS_BIT    ((uint32_t)0x00000008)
#define BESMDM_INT_DACFIFO_BYPASS_POS    3
__STATIC_FORCEINLINE void besmdm_int_dacfifo_bypass_setf(uint8_t intdacfifobypass)
{
    ASSERT_ERR((((uint32_t)intdacfifobypass << 3) & ~((uint32_t)0x00000008)) == 0);
    REG_RPL_WR(BESMDM_INT_DACFIFO_BYPASS_ADDR, BESMDM_INT_DACFIFO_BYPASS_BIT, BESMDM_INT_DACFIFO_BYPASS_POS, intdacfifobypass);
}

/**
 * @brief AM_PM_DELAY_TIME register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31   dfe_two_point_enable   0
 *  30:28    two_point_tpc_max   0x0
 *  21:10     reg_am_polar_mag   0x0
 *  09:07     digital_am_delay   0x0
 *  06:04     digital_pm_delay   0x0
 *  03:00   reg_polar_am_chain_delay   0x0
 * </pre>
 */
#define BESMDM_AM_PM_DELAY_TIME_ADDR   0xD035052C
#define BESMDM_DFE_TWO_POINT_ENABLE_BIT        ((uint32_t)0x80000000)
#define BESMDM_DFE_TWO_POINT_ENABLE_POS        31
#define BESMDM_TWO_POINT_TPC_MAX_MASK          ((uint32_t)0x70000000)
#define BESMDM_TWO_POINT_TPC_MAX_LSB           28
#define BESMDM_REG_AM_POLAR_MAG_MASK           ((uint32_t)0x003FFC00)
#define BESMDM_REG_AM_POLAR_MAG_LSB            10
#define BESMDM_DIGITAL_AM_DELAY_MASK           ((uint32_t)0x00000380)
#define BESMDM_DIGITAL_AM_DELAY_LSB            7
#define BESMDM_DIGITAL_PM_DELAY_MASK           ((uint32_t)0x00000070)
#define BESMDM_DIGITAL_PM_DELAY_LSB            4
#define BESMDM_REG_POLAR_AM_CHAIN_DELAY_MASK   ((uint32_t)0x0000000F)
#define BESMDM_REG_POLAR_AM_CHAIN_DELAY_LSB    0
__STATIC_FORCEINLINE void besmdm_dfe_two_point_enable_setf(uint8_t dfetwopointenable)
{
    ASSERT_ERR((((uint32_t)dfetwopointenable << 31) & ~((uint32_t)0x80000000)) == 0);
    REG_RPL_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, BESMDM_DFE_TWO_POINT_ENABLE_BIT, BESMDM_DFE_TWO_POINT_ENABLE_POS, dfetwopointenable);
}

__STATIC_FORCEINLINE void besmdm_two_point_tpc_max_setf(uint8_t twopointtpcmax)
{
    ASSERT_ERR((((uint32_t)twopointtpcmax << 28) & ~((uint32_t)0x70000000)) == 0);
    REG_RPL_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, BESMDM_TWO_POINT_TPC_MAX_MASK, BESMDM_TWO_POINT_TPC_MAX_LSB, twopointtpcmax);
}

__STATIC_FORCEINLINE void besmdm_reg_am_polar_mag_setf(uint16_t regampolarmag)
{
    ASSERT_ERR((((uint32_t)regampolarmag << 10) & ~((uint32_t)0x003FFC00)) == 0);
    REG_RPL_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, BESMDM_REG_AM_POLAR_MAG_MASK, BESMDM_REG_AM_POLAR_MAG_LSB, regampolarmag);
}

__STATIC_FORCEINLINE void besmdm_digital_am_delay_setf(uint8_t digitalamdelay)
{
    ASSERT_ERR((((uint32_t)digitalamdelay << 7) & ~((uint32_t)0x00000380)) == 0);
    REG_RPL_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, BESMDM_DIGITAL_AM_DELAY_MASK, BESMDM_DIGITAL_AM_DELAY_LSB, digitalamdelay);
}

__STATIC_FORCEINLINE void besmdm_digital_pm_delay_setf(uint8_t digitalpmdelay)
{
    ASSERT_ERR((((uint32_t)digitalpmdelay << 4) & ~((uint32_t)0x00000070)) == 0);
    REG_RPL_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, BESMDM_DIGITAL_PM_DELAY_MASK, BESMDM_DIGITAL_PM_DELAY_LSB, digitalpmdelay);
}

__STATIC_FORCEINLINE void besmdm_reg_polar_am_chain_delay_setf(uint8_t regpolaramchaindelay)
{
    ASSERT_ERR((((uint32_t)regpolaramchaindelay << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_RPL_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, BESMDM_REG_POLAR_AM_CHAIN_DELAY_MASK, BESMDM_REG_POLAR_AM_CHAIN_DELAY_LSB, regpolaramchaindelay);
}

/**
 * @brief REG_TX_IQSWAP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     20   reg_tx_iqswap_m0_0   0
 *     19   reg_tx_iqswap_m1_0   0
 *     18   reg_tx_iqswap_m2_0   0
 *     17   reg_tx_iqswap_m3_0   0
 *     16   reg_tx_iqswap_m4_0   0
 *     15   reg_tx_iqswap_m0_1   0
 *     14   reg_tx_iqswap_m1_1   0
 *     13   reg_tx_iqswap_m2_1   0
 *     12   reg_tx_iqswap_m3_1   0
 *     11   reg_tx_iqswap_m4_1   0
 *     10     reg_tx_iqswap_dr   0
 *     09        reg_tx_iqswap   0
 * </pre>
 */
#define BESMDM_REG_TX_IQSWAP_ADDR   0xD0350558
#define BESMDM_REG_TX_IQSWAP_M_0__0_BIT    ((uint32_t)0x00100000)
#define BESMDM_REG_TX_IQSWAP_M_0__0_POS    20
#define BESMDM_REG_TX_IQSWAP_M_1__0_BIT    ((uint32_t)0x00080000)
#define BESMDM_REG_TX_IQSWAP_M_1__0_POS    19
#define BESMDM_REG_TX_IQSWAP_M_2__0_BIT    ((uint32_t)0x00040000)
#define BESMDM_REG_TX_IQSWAP_M_2__0_POS    18
#define BESMDM_REG_TX_IQSWAP_M_3__0_BIT    ((uint32_t)0x00020000)
#define BESMDM_REG_TX_IQSWAP_M_3__0_POS    17
#define BESMDM_REG_TX_IQSWAP_M_4__0_BIT    ((uint32_t)0x00010000)
#define BESMDM_REG_TX_IQSWAP_M_4__0_POS    16
#define BESMDM_REG_TX_IQSWAP_M_0__1_BIT    ((uint32_t)0x00008000)
#define BESMDM_REG_TX_IQSWAP_M_0__1_POS    15
#define BESMDM_REG_TX_IQSWAP_M_1__1_BIT    ((uint32_t)0x00004000)
#define BESMDM_REG_TX_IQSWAP_M_1__1_POS    14
#define BESMDM_REG_TX_IQSWAP_M_2__1_BIT    ((uint32_t)0x00002000)
#define BESMDM_REG_TX_IQSWAP_M_2__1_POS    13
#define BESMDM_REG_TX_IQSWAP_M_3__1_BIT    ((uint32_t)0x00001000)
#define BESMDM_REG_TX_IQSWAP_M_3__1_POS    12
#define BESMDM_REG_TX_IQSWAP_M_4__1_BIT    ((uint32_t)0x00000800)
#define BESMDM_REG_TX_IQSWAP_M_4__1_POS    11
#define BESMDM_REG_TX_IQSWAP_DR_BIT        ((uint32_t)0x00000400)
#define BESMDM_REG_TX_IQSWAP_DR_POS        10
#define BESMDM_REG_TX_IQSWAP_BIT           ((uint32_t)0x00000200)
#define BESMDM_REG_TX_IQSWAP_POS           9
__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_0__0_setf(uint8_t regtxiqswapm00)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm00 << 20) & ~((uint32_t)0x00100000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_0__0_BIT, BESMDM_REG_TX_IQSWAP_M_0__0_POS, regtxiqswapm00);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_1__0_setf(uint8_t regtxiqswapm10)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm10 << 19) & ~((uint32_t)0x00080000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_1__0_BIT, BESMDM_REG_TX_IQSWAP_M_1__0_POS, regtxiqswapm10);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_2__0_setf(uint8_t regtxiqswapm20)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm20 << 18) & ~((uint32_t)0x00040000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_2__0_BIT, BESMDM_REG_TX_IQSWAP_M_2__0_POS, regtxiqswapm20);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_3__0_setf(uint8_t regtxiqswapm30)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm30 << 17) & ~((uint32_t)0x00020000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_3__0_BIT, BESMDM_REG_TX_IQSWAP_M_3__0_POS, regtxiqswapm30);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_4__0_setf(uint8_t regtxiqswapm40)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm40 << 16) & ~((uint32_t)0x00010000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_4__0_BIT, BESMDM_REG_TX_IQSWAP_M_4__0_POS, regtxiqswapm40);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_0__1_setf(uint8_t regtxiqswapm01)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm01 << 15) & ~((uint32_t)0x00008000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_0__1_BIT, BESMDM_REG_TX_IQSWAP_M_0__1_POS, regtxiqswapm01);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_1__1_setf(uint8_t regtxiqswapm11)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm11 << 14) & ~((uint32_t)0x00004000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_1__1_BIT, BESMDM_REG_TX_IQSWAP_M_1__1_POS, regtxiqswapm11);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_2__1_setf(uint8_t regtxiqswapm21)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm21 << 13) & ~((uint32_t)0x00002000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_2__1_BIT, BESMDM_REG_TX_IQSWAP_M_2__1_POS, regtxiqswapm21);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_3__1_setf(uint8_t regtxiqswapm31)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm31 << 12) & ~((uint32_t)0x00001000)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_3__1_BIT, BESMDM_REG_TX_IQSWAP_M_3__1_POS, regtxiqswapm31);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_m_4__1_setf(uint8_t regtxiqswapm41)
{
    ASSERT_ERR((((uint32_t)regtxiqswapm41 << 11) & ~((uint32_t)0x00000800)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_M_4__1_BIT, BESMDM_REG_TX_IQSWAP_M_4__1_POS, regtxiqswapm41);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_dr_setf(uint8_t regtxiqswapdr)
{
    ASSERT_ERR((((uint32_t)regtxiqswapdr << 10) & ~((uint32_t)0x00000400)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_DR_BIT, BESMDM_REG_TX_IQSWAP_DR_POS, regtxiqswapdr);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqswap_setf(uint8_t regtxiqswap)
{
    ASSERT_ERR((((uint32_t)regtxiqswap << 9) & ~((uint32_t)0x00000200)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_IQSWAP_ADDR, BESMDM_REG_TX_IQSWAP_BIT, BESMDM_REG_TX_IQSWAP_POS, regtxiqswap);
}


/**
 * @brief DFE_MODE_PACKAGE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:22   reg_tx_dfe_mode_ble_bw4m   0x0
 *  21:20   reg_tx_dfe_mode_ble_bw2m   0x0
 *  19:18   reg_tx_dfe_mode_ble   0x0
 *  17:16   reg_tx_dfe_mode_edr3m_bw4m   0x0
 *  15:14   reg_tx_dfe_mode_edr3m_bw2m   0x0
 *  13:12   reg_tx_dfe_mode_edr3m   0x0
 *  11:10   reg_tx_dfe_mode_edr2m_bw4m   0x0
 *  09:08   reg_tx_dfe_mode_edr2m_bw2m   0x0
 *  07:06   reg_tx_dfe_mode_edr2m   0x0
 *  05:04   reg_tx_dfe_mode_br_bw4m   0x0
 *  03:02   reg_tx_dfe_mode_br_bw2m   0x0
 *  01:00   reg_tx_dfe_mode_br   0x0
 * </pre>
 */
#define BESMDM_DFE_MODE_PACKAGE_ADDR   0xD0350528
#define BESMDM_REG_TX_DFE_MODE_BLE_BW_4M_MASK      ((uint32_t)0x00C00000)
#define BESMDM_REG_TX_DFE_MODE_BLE_BW_4M_LSB       22
#define BESMDM_REG_TX_DFE_MODE_BLE_BW_2M_MASK      ((uint32_t)0x00300000)
#define BESMDM_REG_TX_DFE_MODE_BLE_BW_2M_LSB       20
#define BESMDM_REG_TX_DFE_MODE_BLE_MASK            ((uint32_t)0x000C0000)
#define BESMDM_REG_TX_DFE_MODE_BLE_LSB             18
#define BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_4M_MASK   ((uint32_t)0x00030000)
#define BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_4M_LSB    16
#define BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_2M_MASK   ((uint32_t)0x0000C000)
#define BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_2M_LSB    14
#define BESMDM_REG_TX_DFE_MODE_EDR_3M_MASK         ((uint32_t)0x00003000)
#define BESMDM_REG_TX_DFE_MODE_EDR_3M_LSB          12
#define BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_4M_MASK   ((uint32_t)0x00000C00)
#define BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_4M_LSB    10
#define BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_2M_MASK   ((uint32_t)0x00000300)
#define BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_2M_LSB    8
#define BESMDM_REG_TX_DFE_MODE_EDR_2M_MASK         ((uint32_t)0x000000C0)
#define BESMDM_REG_TX_DFE_MODE_EDR_2M_LSB          6
#define BESMDM_REG_TX_DFE_MODE_BR_BW_4M_MASK       ((uint32_t)0x00000030)
#define BESMDM_REG_TX_DFE_MODE_BR_BW_4M_LSB        4
#define BESMDM_REG_TX_DFE_MODE_BR_BW_2M_MASK       ((uint32_t)0x0000000C)
#define BESMDM_REG_TX_DFE_MODE_BR_BW_2M_LSB        2
#define BESMDM_REG_TX_DFE_MODE_BR_MASK             ((uint32_t)0x00000003)
#define BESMDM_REG_TX_DFE_MODE_BR_LSB              0
__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_ble_bw_4m_setf(uint8_t regtxdfemodeblebw4m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeblebw4m << 22) & ~((uint32_t)0x00C00000)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_BLE_BW_4M_MASK, BESMDM_REG_TX_DFE_MODE_BLE_BW_4M_LSB, regtxdfemodeblebw4m);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_ble_bw_2m_setf(uint8_t regtxdfemodeblebw2m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeblebw2m << 20) & ~((uint32_t)0x00300000)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_BLE_BW_2M_MASK, BESMDM_REG_TX_DFE_MODE_BLE_BW_2M_LSB, regtxdfemodeblebw2m);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_ble_setf(uint8_t regtxdfemodeble)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeble << 18) & ~((uint32_t)0x000C0000)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_BLE_MASK, BESMDM_REG_TX_DFE_MODE_BLE_LSB, regtxdfemodeble);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_edr_3m_bw_4m_setf(uint8_t regtxdfemodeedr3mbw4m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeedr3mbw4m << 16) & ~((uint32_t)0x00030000)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_4M_MASK, BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_4M_LSB, regtxdfemodeedr3mbw4m);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_edr_3m_bw_2m_setf(uint8_t regtxdfemodeedr3mbw2m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeedr3mbw2m << 14) & ~((uint32_t)0x0000C000)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_2M_MASK, BESMDM_REG_TX_DFE_MODE_EDR_3M_BW_2M_LSB, regtxdfemodeedr3mbw2m);
}


__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_edr_3m_setf(uint8_t regtxdfemodeedr3m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeedr3m << 12) & ~((uint32_t)0x00003000)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_EDR_3M_MASK, BESMDM_REG_TX_DFE_MODE_EDR_3M_LSB, regtxdfemodeedr3m);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_edr_2m_bw_4m_setf(uint8_t regtxdfemodeedr2mbw4m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeedr2mbw4m << 10) & ~((uint32_t)0x00000C00)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_4M_MASK, BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_4M_LSB, regtxdfemodeedr2mbw4m);
}


__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_edr_2m_bw_2m_setf(uint8_t regtxdfemodeedr2mbw2m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeedr2mbw2m << 8) & ~((uint32_t)0x00000300)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_2M_MASK, BESMDM_REG_TX_DFE_MODE_EDR_2M_BW_2M_LSB, regtxdfemodeedr2mbw2m);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_edr_2m_setf(uint8_t regtxdfemodeedr2m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodeedr2m << 6) & ~((uint32_t)0x000000C0)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_EDR_2M_MASK, BESMDM_REG_TX_DFE_MODE_EDR_2M_LSB, regtxdfemodeedr2m);
}


__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_br_bw_4m_setf(uint8_t regtxdfemodebrbw4m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodebrbw4m << 4) & ~((uint32_t)0x00000030)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_BR_BW_4M_MASK, BESMDM_REG_TX_DFE_MODE_BR_BW_4M_LSB, regtxdfemodebrbw4m);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_br_bw_2m_setf(uint8_t regtxdfemodebrbw2m)
{
    ASSERT_ERR((((uint32_t)regtxdfemodebrbw2m << 2) & ~((uint32_t)0x0000000C)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_BR_BW_2M_MASK, BESMDM_REG_TX_DFE_MODE_BR_BW_2M_LSB, regtxdfemodebrbw2m);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode_br_setf(uint8_t regtxdfemodebr)
{
    ASSERT_ERR((((uint32_t)regtxdfemodebr << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_RPL_WR(BESMDM_DFE_MODE_PACKAGE_ADDR, BESMDM_REG_TX_DFE_MODE_BR_MASK, BESMDM_REG_TX_DFE_MODE_BR_LSB, regtxdfemodebr);
}

/**
 * @brief IQIMB2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     29           iqimb_2_en   0
 * </pre>
 */
#define BESMDM_IQIMB2_ADDR   0xD0350524
#define BESMDM_IQIMB__2_EN_BIT    ((uint32_t)0x20000000)
#define BESMDM_IQIMB__2_EN_POS    29
__STATIC_FORCEINLINE void besmdm_iqimb__2_en_setf(uint8_t iqimb2en)
{
    ASSERT_ERR((((uint32_t)iqimb2en << 29) & ~((uint32_t)0x20000000)) == 0);
    REG_RPL_WR(BESMDM_IQIMB2_ADDR, BESMDM_IQIMB__2_EN_BIT, BESMDM_IQIMB__2_EN_POS, iqimb2en);
}

/**
 * @brief TX_DFE_MODE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:28          tx_dfe_mode   0x0
 *     27       tx_dfe_mode_dr   0
 *  26:25   reg_tx_dfe_mode_15p4   0x0
 *  24:21     reg_pm_mask_time   0x0
 *     20   reg_am_tone_gen_en   0
 *  19:18   reg_am_tone_gen_mode   0x0
 *  17:09   reg_polar_rth_bw2m   0x0
 *  08:00   reg_polar_rth_bw4m   0x0
 * </pre>
 */
#define BESMDM_TX_DFE_MODE_ADDR   0xD0350530
#define BESMDM_TX_DFE_MODE_MASK              ((uint32_t)0x30000000)
#define BESMDM_TX_DFE_MODE_LSB               28
#define BESMDM_TX_DFE_MODE_DR_BIT            ((uint32_t)0x08000000)
#define BESMDM_TX_DFE_MODE_DR_POS            27
#define BESMDM_REG_TX_DFE_MODE__15P_4_MASK   ((uint32_t)0x06000000)
#define BESMDM_REG_TX_DFE_MODE__15P_4_LSB    25
#define BESMDM_REG_PM_MASK_TIME_MASK         ((uint32_t)0x01E00000)
#define BESMDM_REG_PM_MASK_TIME_LSB          21
#define BESMDM_REG_AM_TONE_GEN_EN_BIT        ((uint32_t)0x00100000)
#define BESMDM_REG_AM_TONE_GEN_EN_POS        20
#define BESMDM_REG_AM_TONE_GEN_MODE_MASK     ((uint32_t)0x000C0000)
#define BESMDM_REG_AM_TONE_GEN_MODE_LSB      18
#define BESMDM_REG_POLAR_RTH_BW_2M_MASK      ((uint32_t)0x0003FE00)
#define BESMDM_REG_POLAR_RTH_BW_2M_LSB       9
#define BESMDM_REG_POLAR_RTH_BW_4M_MASK      ((uint32_t)0x000001FF)
#define BESMDM_REG_POLAR_RTH_BW_4M_LSB       0
__STATIC_FORCEINLINE void besmdm_tx_dfe_mode_setf(uint8_t txdfemode)
{
    ASSERT_ERR((((uint32_t)txdfemode << 28) & ~((uint32_t)0x30000000)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_TX_DFE_MODE_MASK, BESMDM_TX_DFE_MODE_LSB, txdfemode);
}

__STATIC_FORCEINLINE void besmdm_tx_dfe_mode_dr_setf(uint8_t txdfemodedr)
{
    ASSERT_ERR((((uint32_t)txdfemodedr << 27) & ~((uint32_t)0x08000000)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_TX_DFE_MODE_DR_BIT, BESMDM_TX_DFE_MODE_DR_POS, txdfemodedr);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dfe_mode__15p_4_setf(uint8_t regtxdfemode15p4)
{
    ASSERT_ERR((((uint32_t)regtxdfemode15p4 << 25) & ~((uint32_t)0x06000000)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_REG_TX_DFE_MODE__15P_4_MASK, BESMDM_REG_TX_DFE_MODE__15P_4_LSB, regtxdfemode15p4);
}

__STATIC_FORCEINLINE void besmdm_reg_pm_mask_time_setf(uint8_t regpmmasktime)
{
    ASSERT_ERR((((uint32_t)regpmmasktime << 21) & ~((uint32_t)0x01E00000)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_REG_PM_MASK_TIME_MASK, BESMDM_REG_PM_MASK_TIME_LSB, regpmmasktime);
}

__STATIC_FORCEINLINE void besmdm_reg_am_tone_gen_en_setf(uint8_t regamtonegenen)
{
    ASSERT_ERR((((uint32_t)regamtonegenen << 20) & ~((uint32_t)0x00100000)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_REG_AM_TONE_GEN_EN_BIT, BESMDM_REG_AM_TONE_GEN_EN_POS, regamtonegenen);
}

__STATIC_FORCEINLINE void besmdm_reg_am_tone_gen_mode_setf(uint8_t regamtonegenmode)
{
    ASSERT_ERR((((uint32_t)regamtonegenmode << 18) & ~((uint32_t)0x000C0000)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_REG_AM_TONE_GEN_MODE_MASK, BESMDM_REG_AM_TONE_GEN_MODE_LSB, regamtonegenmode);
}

__STATIC_FORCEINLINE void besmdm_reg_polar_rth_bw_2m_setf(uint16_t regpolarrthbw2m)
{
    ASSERT_ERR((((uint32_t)regpolarrthbw2m << 9) & ~((uint32_t)0x0003FE00)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_REG_POLAR_RTH_BW_2M_MASK, BESMDM_REG_POLAR_RTH_BW_2M_LSB, regpolarrthbw2m);
}

__STATIC_FORCEINLINE void besmdm_reg_polar_rth_bw_4m_setf(uint16_t regpolarrthbw4m)
{
    ASSERT_ERR((((uint32_t)regpolarrthbw4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_ADDR, BESMDM_REG_POLAR_RTH_BW_4M_MASK, BESMDM_REG_POLAR_RTH_BW_4M_LSB, regpolarrthbw4m);
}

/**
 * @brief DPSK_K3_EDR3M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:23       dpsk_k3_edr3m2   0x0
 * </pre>
 */
#define BESMDM_DPSK_K3_EDR3M_ADDR   0xD03501EC
#define BESMDM_DPSK_K_3_EDR_3M_2_MASK   ((uint32_t)0x7F800000)
#define BESMDM_DPSK_K_3_EDR_3M_2_LSB    23
__STATIC_FORCEINLINE void besmdm_dpsk_k_3_edr_3m_2_setf(uint8_t dpskk3edr3m2)
{
    ASSERT_ERR((((uint32_t)dpskk3edr3m2 << 23) & ~((uint32_t)0x7F800000)) == 0);
    REG_RPL_WR(BESMDM_DPSK_K3_EDR3M_ADDR, BESMDM_DPSK_K_3_EDR_3M_2_MASK, BESMDM_DPSK_K_3_EDR_3M_2_LSB, dpskk3edr3m2);
}

/**
 * @brief REG_DPA_SEL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     25       reg_tx_dpa_sel   0
 *     24    reg_tx_dpa_sel_dr   0
 *     23    reg_gfsk_dpa_sel7   0
 *     22    reg_gfsk_dpa_sel6   0
 *     21    reg_gfsk_dpa_sel5   0
 *     20    reg_gfsk_dpa_sel4   0
 *     19    reg_gfsk_dpa_sel3   0
 *     18    reg_gfsk_dpa_sel2   0
 *     17    reg_gfsk_dpa_sel1   0
 *     16    reg_gfsk_dpa_sel0   0
 *     15     reg_ble_dpa_sel7   0
 *     14     reg_ble_dpa_sel6   0
 *     13     reg_ble_dpa_sel5   0
 *     12     reg_ble_dpa_sel4   0
 *     11     reg_ble_dpa_sel3   0
 *     10     reg_ble_dpa_sel2   0
 *     09     reg_ble_dpa_sel1   0
 *     08     reg_ble_dpa_sel0   0
 *     07         reg_dpa_sel7   0
 *     06         reg_dpa_sel6   0
 *     05         reg_dpa_sel5   0
 *     04         reg_dpa_sel4   0
 *     03         reg_dpa_sel3   0
 *     02         reg_dpa_sel2   0
 *     01         reg_dpa_sel1   0
 *     00         reg_dpa_sel0   0
 * </pre>
 */
#define BESMDM_REG_DPA_SEL_ADDR   0xD03505C8

/**
 * @brief CS_RX_SYNC_DLY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     21          rxsyncdlydr    0x0
 *  20:13         rxsyncdlyoff    0x0
 *  12:08         rxsyncdly12m    0x0
 *  07:00            rxsyncdly    0x0
 * </pre>
 */
#define BESMDM_CS_RX_SYNC_DLY_ADDR      0xD035107C
#define BESMDM_CS_RX_SYNC_DLY_DR_MASK   ((uint32_t)0x00200000)
#define BESMDM_CS_RX_SYNC_DLY_DR_LSB    21
#define BESMDM_CS_RX_SYNC_DLY_12M_MASK  ((uint32_t)0x00001F00)
#define BESMDM_CS_RX_SYNC_DLY_12M_LSB   8
__STATIC_FORCEINLINE void besmdm_cs_rx_sync_dly_dr_setf(uint16_t rxsyncdlydr)
{
    ASSERT_ERR((((uint32_t)rxsyncdlydr << 21) & ~((uint32_t)0x00200000)) == 0);
    REG_RPL_WR(BESMDM_CS_RX_SYNC_DLY_ADDR, BESMDM_CS_RX_SYNC_DLY_DR_MASK, BESMDM_CS_RX_SYNC_DLY_DR_LSB, rxsyncdlydr);
}

__STATIC_FORCEINLINE void besmdm_cs_rx_sync_dly_12m_setf(uint16_t rxsyncdly12m)
{
    ASSERT_ERR((((uint32_t)rxsyncdly12m << 8) & ~((uint32_t)0x00001F00)) == 0);
    REG_RPL_WR(BESMDM_CS_RX_SYNC_DLY_ADDR, BESMDM_CS_RX_SYNC_DLY_12M_MASK, BESMDM_CS_RX_SYNC_DLY_12M_LSB, rxsyncdly12m);
}

/**
 * @brief CS_PCT_GAIN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00             pctgain    0x0
 * </pre>
 */
#define BESMDM_CS_PCT_GAIN_ADDR   0xD0351074
#define BESMDM_CS_PCT_GAIN_MASK   ((uint32_t)0x000000FF)
#define BESMDM_CS_PCT_GAIN_LSB    0
__STATIC_FORCEINLINE void besmdm_cs_pct_gain_setf(uint16_t pctgain)
{
    ASSERT_ERR((((uint32_t)pctgain << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_RPL_WR(BESMDM_CS_PCT_GAIN_ADDR, BESMDM_CS_PCT_GAIN_MASK, BESMDM_CS_PCT_GAIN_LSB, pctgain);
}


/**
 * @brief CS_IF_DET_PHASE_DFE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00     IF_DET_PHASE_DFE    0x0
 * </pre>
 */
#define BESMDM_CS_IF_DET_PHASE_DFE_ADDR   0xD0351084
#define BESMDM_CS_IF_DET_PHASE_DFE_MASK   ((uint32_t)0x0000FFFF)
#define BESMDM_CS_IF_DET_PHASE_DFE_LSB    0
__STATIC_FORCEINLINE void besmdm_cs_if_det_phase_dfe_setf(uint16_t ifdfe)
{
    ASSERT_ERR((((uint32_t)ifdfe << 0) & ~((uint32_t)0x0000FFFF)) == 0);
    REG_RPL_WR(BESMDM_CS_IF_DET_PHASE_DFE_ADDR, BESMDM_CS_IF_DET_PHASE_DFE_MASK, BESMDM_CS_IF_DET_PHASE_DFE_LSB, ifdfe);
}

/**
 * @brief CS_IF_DET_PHASE_DFE_2M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00  IF_DET_PHASE_DFE_2M    0x0
 * </pre>
 */
#define BESMDM_CS_IF_DET_PHASE_DFE_2M_ADDR   0xD03510B4
#define BESMDM_CS_IF_DET_PHASE_DFE_2M_MASK   ((uint32_t)0x0000FFFF)
#define BESMDM_CS_IF_DET_PHASE_DFE_2M_LSB    0
__STATIC_FORCEINLINE void besmdm_cs_if_det_phase_dfe_2m_setf(uint16_t ifdfe2m)
{
    ASSERT_ERR((((uint32_t)ifdfe2m << 0) & ~((uint32_t)0x0000FFFF)) == 0);
    REG_RPL_WR(BESMDM_CS_IF_DET_PHASE_DFE_2M_ADDR, BESMDM_CS_IF_DET_PHASE_DFE_2M_MASK, BESMDM_CS_IF_DET_PHASE_DFE_2M_LSB, ifdfe2m);
}

/**
 * @brief CS_TX_DATA_SWITCH register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00  TX_DATA_SWITCH_MODE    0x0
 * </pre>
 */
#define BESMDM_CS_TX_DATA_SWITCH_ADDR        0xD03510CC
#define BESMDM_CS_TX_DATA_SWITCH_MODE_MASK   ((uint32_t)0x00000003)
#define BESMDM_CS_TX_DATA_SWITCH_MODE_LSB    0
__STATIC_FORCEINLINE void besmdm_cs_tx_data_switch_mode_setf(uint16_t mode)
{
    ASSERT_ERR((((uint32_t)mode << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_RPL_WR(BESMDM_CS_TX_DATA_SWITCH_ADDR, BESMDM_CS_TX_DATA_SWITCH_MODE_MASK, BESMDM_CS_TX_DATA_SWITCH_MODE_LSB, mode);
}

/**
 * @brief TX_DEF_MODE_CS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:28       TX_DEF_MODE_CS    0x0
 *     27    TX_DEF_MODE_CS_DR    0x0
 * </pre>
 */
#define BESMDM_TX_DFE_MODE_CS_ADDR   0xD03505CC
#define BESMDM_TX_DFE_MODE_CS_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_TX_DFE_MODE_CS_LSB    0
__STATIC_FORCEINLINE void besmdm_tx_dfe_mode_cs_setf(uint32_t txdfemodecs)
{
    ASSERT_ERR((((uint32_t)txdfemodecs << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_TX_DFE_MODE_CS_ADDR, BESMDM_TX_DFE_MODE_CS_MASK, BESMDM_TX_DFE_MODE_CS_LSB, txdfemodecs);
}

/**
 * @brief TX_DEF_MODE_CS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     24       TX_IQSWAP_CS_1    0x0
 *     23       TX_IQSWAP_CS_0    0x0
 * </pre>
 */
#define BESMDM_TX_IQ_SWAP_CS_ADDR   0xD03505DC
#define BESMDM_TX_IQ_SWAP_CS_MASK   ((uint32_t)0xFFFFFFFF)
#define BESMDM_TX_IQ_SWAP_CS_LSB    0
__STATIC_FORCEINLINE void besmdm_tx_iq_swap_cs_setf(uint32_t txiqswapcs)
{
    ASSERT_ERR((((uint32_t)txiqswapcs << 0) & ~((uint32_t)0xFFFFFFFF)) == 0);
    REG_RPL_WR(BESMDM_TX_IQ_SWAP_CS_ADDR, BESMDM_TX_IQ_SWAP_CS_MASK, BESMDM_TX_IQ_SWAP_CS_LSB, txiqswapcs);
}

/**
 * @brief DCC_REMOVE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:10           dcc_remove   0x0
 * </pre>
 */
#define BESMDM_DCC_REMOVE_ADDR   0xD0351830
#define BESMDM_DCC_REMOVE_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_DCC_REMOVE_LSB    10
__STATIC_FORCEINLINE void besmdm_dcc_remove_setf(uint16_t dccremove)
{
    ASSERT_ERR((((uint32_t)dccremove << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_RPL_WR(BESMDM_DCC_REMOVE_ADDR, BESMDM_DCC_REMOVE_MASK, BESMDM_DCC_REMOVE_LSB, dccremove);
}


/**
 * @brief REG_STO_INDEX register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00        reg_sto_index   0x0
 * </pre>
 */
#define BESMDM_REG_STO_INDEX_ADDR   0xD0351834
#define BESMDM_REG_STO_INDEX_MASK   ((uint32_t)0x0000000F)
#define BESMDM_REG_STO_INDEX_LSB    0
__STATIC_FORCEINLINE void besmdm_reg_sto_index_setf(uint8_t regstoindex)
{
    ASSERT_ERR((((uint32_t)regstoindex << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_RPL_WR(BESMDM_REG_STO_INDEX_ADDR, BESMDM_REG_STO_INDEX_MASK, BESMDM_REG_STO_INDEX_LSB, regstoindex);
}

/**
 * @brief AFH real win register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00(2^n us)    real win    0x0
 * </pre>
 */
#define BESMDM_REG_REAL_WIN_ADDR   0xD035035C
#define BESMDM_REG_REAL_WIN_MASK   ((uint32_t)0x00000003)
#define BESMDM_REG_REAL_WIN_LSB    0
__STATIC_FORCEINLINE void besmdm_reg_real_win_setf(uint8_t win)
{
    ASSERT_ERR((((uint32_t)win << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_RPL_WR(BESMDM_REG_REAL_WIN_ADDR, BESMDM_REG_REAL_WIN_MASK, BESMDM_REG_REAL_WIN_LSB, win);
}

/**
 * @brief DPD_MEM_WRITE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     20        dpd_mem_write   0
 * </pre>
 */
#define BESMDM_DPD_MEM_WRITE_ADDR   0xD035003C
#define BESMDM_DPD_MEM_WRITE_BIT    ((uint32_t)0x00100000)
#define BESMDM_DPD_MEM_WRITE_POS    20
__STATIC_FORCEINLINE void besmdm_dpd_mem_write_setf(uint8_t dpdmemwrite)
{
    ASSERT_ERR((((uint32_t)dpdmemwrite << 20) & ~((uint32_t)0x00100000)) == 0);
    REG_RPL_WR(BESMDM_DPD_MEM_WRITE_ADDR, BESMDM_DPD_MEM_WRITE_BIT, BESMDM_DPD_MEM_WRITE_POS, dpdmemwrite);
}

/**
 * @brief REG_TX_DCCOMP2_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  27:14   reg_tx_dccomp2_q_h   0x0
 *  13:00   reg_tx_dccomp2_i_h   0x0
 * </pre>
 */
#define BESMDM_REG_TX_DCCOMP2_H_ADDR   0xD03505E0
#define BESMDM_REG_TX_DCCOMP_2_Q_H_MASK   ((uint32_t)0x0FFFC000)
#define BESMDM_REG_TX_DCCOMP_2_Q_H_LSB    14
#define BESMDM_REG_TX_DCCOMP_2_I_H_MASK   ((uint32_t)0x00003FFF)
#define BESMDM_REG_TX_DCCOMP_2_I_H_LSB    0
__STATIC_FORCEINLINE void besmdm_reg_tx_dccomp2_h_pack(uint16_t regtxdccomp2qh, uint16_t regtxdccomp2ih)
{
    ASSERT_ERR((((uint32_t)regtxdccomp2qh << 14) & ~((uint32_t)0x0FFFC000)) == 0);
    ASSERT_ERR((((uint32_t)regtxdccomp2ih << 0) & ~((uint32_t)0x00003FFF)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_DCCOMP2_H_ADDR, BESMDM_REG_TX_DCCOMP_2_Q_H_MASK, BESMDM_REG_TX_DCCOMP_2_Q_H_LSB, regtxdccomp2qh);
    REG_RPL_WR(BESMDM_REG_TX_DCCOMP2_H_ADDR, BESMDM_REG_TX_DCCOMP_2_I_H_MASK, BESMDM_REG_TX_DCCOMP_2_I_H_LSB, regtxdccomp2ih);
}


/**
 * @brief REG_TX_DCCOMP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  27:14   reg_tx_dccomp2_q_l   0x0
 *  13:00   reg_tx_dccomp2_i_l   0x0
 * </pre>
 */
#define BESMDM_REG_TX_DCCOMP_ADDR   0xD03505E4
#define BESMDM_REG_TX_DCCOMP_2_Q_L_MASK   ((uint32_t)0x0FFFC000)
#define BESMDM_REG_TX_DCCOMP_2_Q_L_LSB    14
#define BESMDM_REG_TX_DCCOMP_2_I_L_MASK   ((uint32_t)0x00003FFF)
#define BESMDM_REG_TX_DCCOMP_2_I_L_LSB    0
__STATIC_FORCEINLINE void besmdm_reg_tx_dccomp_pack(uint16_t regtxdccomp2ql, uint16_t regtxdccomp2il)
{
    ASSERT_ERR((((uint32_t)regtxdccomp2ql << 14) & ~((uint32_t)0x0FFFC000)) == 0);
    ASSERT_ERR((((uint32_t)regtxdccomp2il << 0) & ~((uint32_t)0x00003FFF)) == 0);
    REG_RPL_WR(BESMDM_REG_TX_DCCOMP_ADDR, BESMDM_REG_TX_DCCOMP_2_Q_L_MASK, BESMDM_REG_TX_DCCOMP_2_Q_L_LSB, regtxdccomp2ql);
    REG_RPL_WR(BESMDM_REG_TX_DCCOMP_ADDR, BESMDM_REG_TX_DCCOMP_2_I_L_MASK, BESMDM_REG_TX_DCCOMP_2_I_L_LSB, regtxdccomp2il);
}

/**
 * @brief REG_CHSD_RX_OSCEN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01   reg_chsd_rx_oscx8_en   0
 * </pre>
 */
#define BESMDM_REG_CHSD_RX_OSCEN_ADDR   0xD03505C4
#define BESMDM_REG_CHSD_RX_OSCX_8_EN_BIT    ((uint32_t)0x00000002)
#define BESMDM_REG_CHSD_RX_OSCX_8_EN_POS    1
__STATIC_FORCEINLINE void besmdm_reg_chsd_rx_oscx_8_en_setf(uint8_t regchsdrxoscx8en)
{
    ASSERT_ERR((((uint32_t)regchsdrxoscx8en << 1) & ~((uint32_t)0x00000002)) == 0);
    REG_RPL_WR(BESMDM_REG_CHSD_RX_OSCEN_ADDR, BESMDM_REG_CHSD_RX_OSCX_8_EN_BIT, BESMDM_REG_CHSD_RX_OSCX_8_EN_POS, regchsdrxoscx8en);
}

/**
 * @brief GSG_DHPI_NOM register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  06:00      gsg_dphi_nom_bt   0x0
 * </pre>
 */
#define BESMDM_GSG_DHPI_NOM_ADDR   0xD0350320
#define BESMDM_GSG_DPHI_NOM_BT_MASK   ((uint32_t)0x0000007F)
#define BESMDM_GSG_DPHI_NOM_BT_LSB    0
__STATIC_FORCEINLINE uint8_t besmdm_gsg_dphi_nom_bt_getf(void)
{
    uint32_t localVal = BTDIGITAL_REG(BESMDM_GSG_DHPI_NOM_ADDR);
    return ((localVal & ((uint32_t)0x0000007F)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_gsg_dphi_nom_bt_setf(uint8_t gsgdphinombt)
{
    ASSERT_ERR((((uint32_t)gsgdphinombt << 0) & ~((uint32_t)0x0000007F)) == 0);
    REG_RPL_WR(BESMDM_GSG_DHPI_NOM_ADDR, BESMDM_GSG_DPHI_NOM_BT_MASK, BESMDM_GSG_DPHI_NOM_BT_LSB, gsgdphinombt);
}

/**
 * @brief REG_DIG_GAIN_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale2   0x0
 *  19:10   reg_dig_gain_scale1   0x0
 *  09:00   reg_dig_gain_scale0   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_1_ADDR   0xD0350640

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_2_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_2_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_1_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_1_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_0_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_0_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_1_pack(uint16_t regdiggainscale2, uint16_t regdiggainscale1, uint16_t regdiggainscale0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_1_ADDR,  ((uint32_t)regdiggainscale2 << 20) | ((uint32_t)regdiggainscale1 << 10) | ((uint32_t)regdiggainscale0 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_1_unpack(uint16_t* regdiggainscale2, uint16_t* regdiggainscale1, uint16_t* regdiggainscale0)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_1_ADDR);

    *regdiggainscale2 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale1 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale0 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_1_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_2_setf(uint16_t regdiggainscale2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_1_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale2 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_1_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_1_setf(uint16_t regdiggainscale1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_1_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale1 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_1_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_0_setf(uint16_t regdiggainscale0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_1_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale0 << 0));
}

/**
 * @brief REG_DIG_GAIN_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale5   0x0
 *  19:10   reg_dig_gain_scale4   0x0
 *  09:00   reg_dig_gain_scale3   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_2_ADDR   0xD0350644

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_5_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_5_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_4_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_4_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_3_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_3_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_2_pack(uint16_t regdiggainscale5, uint16_t regdiggainscale4, uint16_t regdiggainscale3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale4 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_2_ADDR,  ((uint32_t)regdiggainscale5 << 20) | ((uint32_t)regdiggainscale4 << 10) | ((uint32_t)regdiggainscale3 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_2_unpack(uint16_t* regdiggainscale5, uint16_t* regdiggainscale4, uint16_t* regdiggainscale3)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_2_ADDR);

    *regdiggainscale5 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale4 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale3 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_5_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_2_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_5_setf(uint16_t regdiggainscale5)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_2_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale5 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_4_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_2_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_4_setf(uint16_t regdiggainscale4)
{
    ASSERT_ERR((((uint32_t)regdiggainscale4 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_2_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale4 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_2_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_3_setf(uint16_t regdiggainscale3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_2_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale3 << 0));
}

/**
 * @brief REG_DIG_GAIN_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     30    reg_dig_gain_dr_l   0
 *  29:20       reg_dig_gain_l   0x0
 *  19:10   reg_dig_gain_scale7   0x0
 *  09:00   reg_dig_gain_scale6   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_3_ADDR   0xD0350648

// field definitions
#define BESMDM_REG_DIG_GAIN_DR_L_BIT       ((uint32_t)0x40000000)
#define BESMDM_REG_DIG_GAIN_DR_L_POS       30
#define BESMDM_REG_DIG_GAIN_L_MASK         ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_L_LSB          20
#define BESMDM_REG_DIG_GAIN_SCALE_7_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_7_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_6_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_6_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_3_pack(uint8_t regdiggaindrl, uint16_t regdiggainl, uint16_t regdiggainscale7, uint16_t regdiggainscale6)
{
    ASSERT_ERR((((uint32_t)regdiggaindrl << 30) & ~((uint32_t)0x40000000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainl << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale7 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale6 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_3_ADDR,  ((uint32_t)regdiggaindrl << 30) | ((uint32_t)regdiggainl << 20) | ((uint32_t)regdiggainscale7 << 10) | ((uint32_t)regdiggainscale6 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_3_unpack(uint8_t* regdiggaindrl, uint16_t* regdiggainl, uint16_t* regdiggainscale7, uint16_t* regdiggainscale6)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR);

    *regdiggaindrl = (localVal & ((uint32_t)0x40000000)) >> 30;
    *regdiggainl = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale7 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale6 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_dig_gain_dr_l_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR);
    return ((localVal & ((uint32_t)0x40000000)) >> 30);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_dr_l_setf(uint8_t regdiggaindrl)
{
    ASSERT_ERR((((uint32_t)regdiggaindrl << 30) & ~((uint32_t)0x40000000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR) & ~((uint32_t)0x40000000)) | ((uint32_t)regdiggaindrl << 30));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_l_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_l_setf(uint16_t regdiggainl)
{
    ASSERT_ERR((((uint32_t)regdiggainl << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainl << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_7_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_7_setf(uint16_t regdiggainscale7)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale7 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_6_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_6_setf(uint16_t regdiggainscale6)
{
    ASSERT_ERR((((uint32_t)regdiggainscale6 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_3_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale6 << 0));
}

/**
 * @brief REG_DIG_GAIN_M0_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale2_m0   0x0
 *  19:10   reg_dig_gain_scale1_m0   0x0
 *  09:00   reg_dig_gain_scale0_m0   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M0_1_ADDR   0xD035064C

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_0_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_0_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_0_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_0_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_0_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_0_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m0_1_pack(uint16_t regdiggainscale2m0, uint16_t regdiggainscale1m0, uint16_t regdiggainscale0m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m0 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale1m0 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale0m0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_1_ADDR,  ((uint32_t)regdiggainscale2m0 << 20) | ((uint32_t)regdiggainscale1m0 << 10) | ((uint32_t)regdiggainscale0m0 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m0_1_unpack(uint16_t* regdiggainscale2m0, uint16_t* regdiggainscale1m0, uint16_t* regdiggainscale0m0)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_1_ADDR);

    *regdiggainscale2m0 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale1m0 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale0m0 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_2_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_1_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_2_m_0_setf(uint16_t regdiggainscale2m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m0 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_1_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale2m0 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_1_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_1_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_1_m_0_setf(uint16_t regdiggainscale1m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale1m0 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_1_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale1m0 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_0_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_1_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_0_m_0_setf(uint16_t regdiggainscale0m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale0m0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_1_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale0m0 << 0));
}

/**
 * @brief REG_DIG_GAIN_M0_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale5_m0   0x0
 *  19:10   reg_dig_gain_scale4_m0   0x0
 *  09:00   reg_dig_gain_scale3_m0   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M0_2_ADDR   0xD0350650

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_0_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_0_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_0_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_0_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_0_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_0_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m0_2_pack(uint16_t regdiggainscale5m0, uint16_t regdiggainscale4m0, uint16_t regdiggainscale3m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m0 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale4m0 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale3m0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_2_ADDR,  ((uint32_t)regdiggainscale5m0 << 20) | ((uint32_t)regdiggainscale4m0 << 10) | ((uint32_t)regdiggainscale3m0 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m0_2_unpack(uint16_t* regdiggainscale5m0, uint16_t* regdiggainscale4m0, uint16_t* regdiggainscale3m0)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_2_ADDR);

    *regdiggainscale5m0 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale4m0 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale3m0 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_5_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_2_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_5_m_0_setf(uint16_t regdiggainscale5m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m0 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_2_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale5m0 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_4_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_2_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_4_m_0_setf(uint16_t regdiggainscale4m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale4m0 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_2_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale4m0 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_3_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_2_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_3_m_0_setf(uint16_t regdiggainscale3m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale3m0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_2_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale3m0 << 0));
}

/**
 * @brief REG_DIG_GAIN_M0_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:10   reg_dig_gain_scale7_m0   0x0
 *  09:00   reg_dig_gain_scale6_m0   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M0_3_ADDR   0xD0350654

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_0_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_0_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_0_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_0_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m0_3_pack(uint16_t regdiggainscale7m0, uint16_t regdiggainscale6m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m0 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale6m0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_3_ADDR,  ((uint32_t)regdiggainscale7m0 << 10) | ((uint32_t)regdiggainscale6m0 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m0_3_unpack(uint16_t* regdiggainscale7m0, uint16_t* regdiggainscale6m0)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_3_ADDR);

    *regdiggainscale7m0 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale6m0 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_7_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_3_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_7_m_0_setf(uint16_t regdiggainscale7m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m0 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_3_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale7m0 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_6_m_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_3_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_6_m_0_setf(uint16_t regdiggainscale6m0)
{
    ASSERT_ERR((((uint32_t)regdiggainscale6m0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M0_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M0_3_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale6m0 << 0));
}

/**
 * @brief REG_DIG_GAIN_M1_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale2_m1   0x0
 *  19:10   reg_dig_gain_scale1_m1   0x0
 *  09:00   reg_dig_gain_scale0_m1   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M1_1_ADDR   0xD0350658

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_1_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_1_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_1_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_1_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_1_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_1_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m1_1_pack(uint16_t regdiggainscale2m1, uint16_t regdiggainscale1m1, uint16_t regdiggainscale0m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m1 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale1m1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale0m1 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_1_ADDR,  ((uint32_t)regdiggainscale2m1 << 20) | ((uint32_t)regdiggainscale1m1 << 10) | ((uint32_t)regdiggainscale0m1 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m1_1_unpack(uint16_t* regdiggainscale2m1, uint16_t* regdiggainscale1m1, uint16_t* regdiggainscale0m1)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_1_ADDR);

    *regdiggainscale2m1 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale1m1 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale0m1 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_2_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_1_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_2_m_1_setf(uint16_t regdiggainscale2m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m1 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_1_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale2m1 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_1_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_1_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_1_m_1_setf(uint16_t regdiggainscale1m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale1m1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_1_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale1m1 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_0_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_1_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_0_m_1_setf(uint16_t regdiggainscale0m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale0m1 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_1_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale0m1 << 0));
}

/**
 * @brief REG_DIG_GAIN_M1_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale5_m1   0x0
 *  19:10   reg_dig_gain_scale4_m1   0x0
 *  09:00   reg_dig_gain_scale3_m1   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M1_2_ADDR   0xD035065C

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_1_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_1_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_1_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_1_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_1_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_1_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m1_2_pack(uint16_t regdiggainscale5m1, uint16_t regdiggainscale4m1, uint16_t regdiggainscale3m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m1 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale4m1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale3m1 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_2_ADDR,  ((uint32_t)regdiggainscale5m1 << 20) | ((uint32_t)regdiggainscale4m1 << 10) | ((uint32_t)regdiggainscale3m1 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m1_2_unpack(uint16_t* regdiggainscale5m1, uint16_t* regdiggainscale4m1, uint16_t* regdiggainscale3m1)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_2_ADDR);

    *regdiggainscale5m1 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale4m1 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale3m1 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_5_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_2_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_5_m_1_setf(uint16_t regdiggainscale5m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m1 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_2_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale5m1 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_4_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_2_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_4_m_1_setf(uint16_t regdiggainscale4m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale4m1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_2_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale4m1 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_3_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_2_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_3_m_1_setf(uint16_t regdiggainscale3m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale3m1 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_2_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale3m1 << 0));
}

/**
 * @brief REG_DIG_GAIN_M1_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:10   reg_dig_gain_scale7_m1   0x0
 *  09:00   reg_dig_gain_scale6_m1   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M1_3_ADDR   0xD0350660

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_1_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_1_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_1_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_1_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m1_3_pack(uint16_t regdiggainscale7m1, uint16_t regdiggainscale6m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale6m1 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_3_ADDR,  ((uint32_t)regdiggainscale7m1 << 10) | ((uint32_t)regdiggainscale6m1 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m1_3_unpack(uint16_t* regdiggainscale7m1, uint16_t* regdiggainscale6m1)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_3_ADDR);

    *regdiggainscale7m1 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale6m1 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_7_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_3_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_7_m_1_setf(uint16_t regdiggainscale7m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_3_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale7m1 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_6_m_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_3_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_6_m_1_setf(uint16_t regdiggainscale6m1)
{
    ASSERT_ERR((((uint32_t)regdiggainscale6m1 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M1_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M1_3_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale6m1 << 0));
}

/**
 * @brief REG_DIG_GAIN_M2_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale2_m2   0x0
 *  19:10   reg_dig_gain_scale1_m2   0x0
 *  09:00   reg_dig_gain_scale0_m2   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M2_1_ADDR   0xD0350664

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_2_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_2_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_2_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_2_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_2_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_2_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m2_1_pack(uint16_t regdiggainscale2m2, uint16_t regdiggainscale1m2, uint16_t regdiggainscale0m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale1m2 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale0m2 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_1_ADDR,  ((uint32_t)regdiggainscale2m2 << 20) | ((uint32_t)regdiggainscale1m2 << 10) | ((uint32_t)regdiggainscale0m2 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m2_1_unpack(uint16_t* regdiggainscale2m2, uint16_t* regdiggainscale1m2, uint16_t* regdiggainscale0m2)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_1_ADDR);

    *regdiggainscale2m2 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale1m2 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale0m2 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_2_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_1_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_2_m_2_setf(uint16_t regdiggainscale2m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_1_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale2m2 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_1_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_1_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_1_m_2_setf(uint16_t regdiggainscale1m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale1m2 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_1_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale1m2 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_0_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_1_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_0_m_2_setf(uint16_t regdiggainscale0m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale0m2 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_1_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale0m2 << 0));
}

/**
 * @brief REG_DIG_GAIN_M2_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale5_m2   0x0
 *  19:10   reg_dig_gain_scale4_m2   0x0
 *  09:00   reg_dig_gain_scale3_m2   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M2_2_ADDR   0xD0350668

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_2_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_2_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_2_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_2_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_2_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_2_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m2_2_pack(uint16_t regdiggainscale5m2, uint16_t regdiggainscale4m2, uint16_t regdiggainscale3m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale4m2 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale3m2 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_2_ADDR,  ((uint32_t)regdiggainscale5m2 << 20) | ((uint32_t)regdiggainscale4m2 << 10) | ((uint32_t)regdiggainscale3m2 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m2_2_unpack(uint16_t* regdiggainscale5m2, uint16_t* regdiggainscale4m2, uint16_t* regdiggainscale3m2)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_2_ADDR);

    *regdiggainscale5m2 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale4m2 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale3m2 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_5_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_2_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_5_m_2_setf(uint16_t regdiggainscale5m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_2_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale5m2 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_4_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_2_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_4_m_2_setf(uint16_t regdiggainscale4m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale4m2 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_2_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale4m2 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_3_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_2_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_3_m_2_setf(uint16_t regdiggainscale3m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale3m2 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_2_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale3m2 << 0));
}

/**
 * @brief REG_DIG_GAIN_M2_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:10   reg_dig_gain_scale7_m2   0x0
 *  09:00   reg_dig_gain_scale6_m2   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M2_3_ADDR   0xD035066C

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_2_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_2_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_2_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_2_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m2_3_pack(uint16_t regdiggainscale7m2, uint16_t regdiggainscale6m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m2 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale6m2 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_3_ADDR,  ((uint32_t)regdiggainscale7m2 << 10) | ((uint32_t)regdiggainscale6m2 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m2_3_unpack(uint16_t* regdiggainscale7m2, uint16_t* regdiggainscale6m2)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_3_ADDR);

    *regdiggainscale7m2 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale6m2 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_7_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_3_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_7_m_2_setf(uint16_t regdiggainscale7m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m2 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_3_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale7m2 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_6_m_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_3_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_6_m_2_setf(uint16_t regdiggainscale6m2)
{
    ASSERT_ERR((((uint32_t)regdiggainscale6m2 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M2_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M2_3_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale6m2 << 0));
}

/**
 * @brief REG_DIG_GAIN_M3_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale2_m3   0x0
 *  19:10   reg_dig_gain_scale1_m3   0x0
 *  09:00   reg_dig_gain_scale0_m3   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M3_1_ADDR   0xD0350670

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_3_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_2_M_3_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_3_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_1_M_3_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_3_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_0_M_3_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m3_1_pack(uint16_t regdiggainscale2m3, uint16_t regdiggainscale1m3, uint16_t regdiggainscale0m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m3 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale1m3 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale0m3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_1_ADDR,  ((uint32_t)regdiggainscale2m3 << 20) | ((uint32_t)regdiggainscale1m3 << 10) | ((uint32_t)regdiggainscale0m3 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m3_1_unpack(uint16_t* regdiggainscale2m3, uint16_t* regdiggainscale1m3, uint16_t* regdiggainscale0m3)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_1_ADDR);

    *regdiggainscale2m3 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale1m3 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale0m3 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_2_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_1_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_2_m_3_setf(uint16_t regdiggainscale2m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale2m3 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_1_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale2m3 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_1_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_1_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_1_m_3_setf(uint16_t regdiggainscale1m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale1m3 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_1_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale1m3 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_0_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_1_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_0_m_3_setf(uint16_t regdiggainscale0m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale0m3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_1_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_1_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale0m3 << 0));
}

/**
 * @brief REG_DIG_GAIN_M3_2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   reg_dig_gain_scale5_m3   0x0
 *  19:10   reg_dig_gain_scale4_m3   0x0
 *  09:00   reg_dig_gain_scale3_m3   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M3_2_ADDR   0xD0350674

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_3_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_REG_DIG_GAIN_SCALE_5_M_3_LSB    20
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_3_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_4_M_3_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_3_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_3_M_3_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m3_2_pack(uint16_t regdiggainscale5m3, uint16_t regdiggainscale4m3, uint16_t regdiggainscale3m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m3 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale4m3 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale3m3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_2_ADDR,  ((uint32_t)regdiggainscale5m3 << 20) | ((uint32_t)regdiggainscale4m3 << 10) | ((uint32_t)regdiggainscale3m3 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m3_2_unpack(uint16_t* regdiggainscale5m3, uint16_t* regdiggainscale4m3, uint16_t* regdiggainscale3m3)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_2_ADDR);

    *regdiggainscale5m3 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *regdiggainscale4m3 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale3m3 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_5_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_2_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_5_m_3_setf(uint16_t regdiggainscale5m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale5m3 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_2_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)regdiggainscale5m3 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_4_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_2_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_4_m_3_setf(uint16_t regdiggainscale4m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale4m3 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_2_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale4m3 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_3_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_2_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_3_m_3_setf(uint16_t regdiggainscale3m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale3m3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_2_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_2_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale3m3 << 0));
}

/**
 * @brief REG_DIG_GAIN_M3_3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:10   reg_dig_gain_scale7_m3   0x0
 *  09:00   reg_dig_gain_scale6_m3   0x0
 * </pre>
 */
#define BESMDM_REG_DIG_GAIN_M3_3_ADDR   0xD0350678

// field definitions
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_3_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_REG_DIG_GAIN_SCALE_7_M_3_LSB    10
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_3_MASK   ((uint32_t)0x000003FF)
#define BESMDM_REG_DIG_GAIN_SCALE_6_M_3_LSB    0

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m3_3_pack(uint16_t regdiggainscale7m3, uint16_t regdiggainscale6m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m3 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)regdiggainscale6m3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_3_ADDR,  ((uint32_t)regdiggainscale7m3 << 10) | ((uint32_t)regdiggainscale6m3 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_m3_3_unpack(uint16_t* regdiggainscale7m3, uint16_t* regdiggainscale6m3)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_3_ADDR);

    *regdiggainscale7m3 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *regdiggainscale6m3 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_7_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_3_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_7_m_3_setf(uint16_t regdiggainscale7m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale7m3 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_3_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)regdiggainscale7m3 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_reg_dig_gain_scale_6_m_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_3_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_dig_gain_scale_6_m_3_setf(uint16_t regdiggainscale6m3)
{
    ASSERT_ERR((((uint32_t)regdiggainscale6m3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_REG_DIG_GAIN_M3_3_ADDR, (REG_PL_RD(BESMDM_REG_DIG_GAIN_M3_3_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)regdiggainscale6m3 << 0));
}

/**
 * @brief INT_DIG_GAIN0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   int_dig_gain_scale2   0x0
 *  19:10   int_dig_gain_scale1   0x0
 *  09:00   int_dig_gain_scale0   0x0
 * </pre>
 */
#define BESMDM_INT_DIG_GAIN0_ADDR   0xD03500C4

// field definitions
#define BESMDM_INT_DIG_GAIN_SCALE_2_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_INT_DIG_GAIN_SCALE_2_LSB    20
#define BESMDM_INT_DIG_GAIN_SCALE_1_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_INT_DIG_GAIN_SCALE_1_LSB    10
#define BESMDM_INT_DIG_GAIN_SCALE_0_MASK   ((uint32_t)0x000003FF)
#define BESMDM_INT_DIG_GAIN_SCALE_0_LSB    0

__STATIC_FORCEINLINE void besmdm_int_dig_gain0_pack(uint16_t intdiggainscale2, uint16_t intdiggainscale1, uint16_t intdiggainscale0)
{
    ASSERT_ERR((((uint32_t)intdiggainscale2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)intdiggainscale1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)intdiggainscale0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN0_ADDR,  ((uint32_t)intdiggainscale2 << 20) | ((uint32_t)intdiggainscale1 << 10) | ((uint32_t)intdiggainscale0 << 0));
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain0_unpack(uint16_t* intdiggainscale2, uint16_t* intdiggainscale1, uint16_t* intdiggainscale0)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN0_ADDR);

    *intdiggainscale2 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *intdiggainscale1 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *intdiggainscale0 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN0_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_2_setf(uint16_t intdiggainscale2)
{
    ASSERT_ERR((((uint32_t)intdiggainscale2 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN0_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN0_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)intdiggainscale2 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_1_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN0_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_1_setf(uint16_t intdiggainscale1)
{
    ASSERT_ERR((((uint32_t)intdiggainscale1 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN0_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN0_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)intdiggainscale1 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_0_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN0_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_0_setf(uint16_t intdiggainscale0)
{
    ASSERT_ERR((((uint32_t)intdiggainscale0 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN0_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN0_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)intdiggainscale0 << 0));
}

/**
 * @brief INT_DIG_GAIN1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:20   int_dig_gain_scale5   0x0
 *  19:10   int_dig_gain_scale4   0x0
 *  09:00   int_dig_gain_scale3   0x0
 * </pre>
 */
#define BESMDM_INT_DIG_GAIN1_ADDR   0xD03500C8

// field definitions
#define BESMDM_INT_DIG_GAIN_SCALE_5_MASK   ((uint32_t)0x3FF00000)
#define BESMDM_INT_DIG_GAIN_SCALE_5_LSB    20
#define BESMDM_INT_DIG_GAIN_SCALE_4_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_INT_DIG_GAIN_SCALE_4_LSB    10
#define BESMDM_INT_DIG_GAIN_SCALE_3_MASK   ((uint32_t)0x000003FF)
#define BESMDM_INT_DIG_GAIN_SCALE_3_LSB    0

__STATIC_FORCEINLINE void besmdm_int_dig_gain1_pack(uint16_t intdiggainscale5, uint16_t intdiggainscale4, uint16_t intdiggainscale3)
{
    ASSERT_ERR((((uint32_t)intdiggainscale5 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    ASSERT_ERR((((uint32_t)intdiggainscale4 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)intdiggainscale3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN1_ADDR,  ((uint32_t)intdiggainscale5 << 20) | ((uint32_t)intdiggainscale4 << 10) | ((uint32_t)intdiggainscale3 << 0));
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain1_unpack(uint16_t* intdiggainscale5, uint16_t* intdiggainscale4, uint16_t* intdiggainscale3)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN1_ADDR);

    *intdiggainscale5 = (localVal & ((uint32_t)0x3FF00000)) >> 20;
    *intdiggainscale4 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *intdiggainscale3 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_5_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN1_ADDR);
    return ((localVal & ((uint32_t)0x3FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_5_setf(uint16_t intdiggainscale5)
{
    ASSERT_ERR((((uint32_t)intdiggainscale5 << 20) & ~((uint32_t)0x3FF00000)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN1_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN1_ADDR) & ~((uint32_t)0x3FF00000)) | ((uint32_t)intdiggainscale5 << 20));
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_4_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN1_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_4_setf(uint16_t intdiggainscale4)
{
    ASSERT_ERR((((uint32_t)intdiggainscale4 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN1_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN1_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)intdiggainscale4 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_3_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN1_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_3_setf(uint16_t intdiggainscale3)
{
    ASSERT_ERR((((uint32_t)intdiggainscale3 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN1_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN1_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)intdiggainscale3 << 0));
}

/**
 * @brief INT_DIG_GAIN2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:10   int_dig_gain_scale7   0x0
 *  09:00   int_dig_gain_scale6   0x0
 * </pre>
 */
#define BESMDM_INT_DIG_GAIN2_ADDR   0xD03500CC

// field definitions
#define BESMDM_INT_DIG_GAIN_SCALE_7_MASK   ((uint32_t)0x000FFC00)
#define BESMDM_INT_DIG_GAIN_SCALE_7_LSB    10
#define BESMDM_INT_DIG_GAIN_SCALE_6_MASK   ((uint32_t)0x000003FF)
#define BESMDM_INT_DIG_GAIN_SCALE_6_LSB    0

__STATIC_FORCEINLINE void besmdm_int_dig_gain2_pack(uint16_t intdiggainscale7, uint16_t intdiggainscale6)
{
    ASSERT_ERR((((uint32_t)intdiggainscale7 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    ASSERT_ERR((((uint32_t)intdiggainscale6 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN2_ADDR,  ((uint32_t)intdiggainscale7 << 10) | ((uint32_t)intdiggainscale6 << 0));
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain2_unpack(uint16_t* intdiggainscale7, uint16_t* intdiggainscale6)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN2_ADDR);

    *intdiggainscale7 = (localVal & ((uint32_t)0x000FFC00)) >> 10;
    *intdiggainscale6 = (localVal & ((uint32_t)0x000003FF)) >> 0;
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_7_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN2_ADDR);
    return ((localVal & ((uint32_t)0x000FFC00)) >> 10);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_7_setf(uint16_t intdiggainscale7)
{
    ASSERT_ERR((((uint32_t)intdiggainscale7 << 10) & ~((uint32_t)0x000FFC00)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN2_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN2_ADDR) & ~((uint32_t)0x000FFC00)) | ((uint32_t)intdiggainscale7 << 10));
}

__STATIC_FORCEINLINE uint16_t besmdm_int_dig_gain_scale_6_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_INT_DIG_GAIN2_ADDR);
    return ((localVal & ((uint32_t)0x000003FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_int_dig_gain_scale_6_setf(uint16_t intdiggainscale6)
{
    ASSERT_ERR((((uint32_t)intdiggainscale6 << 0) & ~((uint32_t)0x000003FF)) == 0);
    REG_PL_WR(BESMDM_INT_DIG_GAIN2_ADDR, (REG_PL_RD(BESMDM_INT_DIG_GAIN2_ADDR) & ~((uint32_t)0x000003FF)) | ((uint32_t)intdiggainscale6 << 0));
}

/**
 * @brief HW_AGC_K_ANT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24          k_ant1m_pt1   0x0
 *  23:16          k_ant2m_pt1   0x0
 * </pre>
 */
#define BESMDM_HW_AGC_K_ANT_ADDR    0xD03501B0
#define BESMDM_K_ANT_2M_PT_1_MASK   ((uint32_t)0x00FF0000)
#define BESMDM_K_ANT_2M_PT_1_LSB    16
#define BESMDM_K_ANT_1M_PT_1_MASK   ((uint32_t)0x000000FF)
#define BESMDM_K_ANT_1M_PT_1_LSB    0
__STATIC_FORCEINLINE void besmdm_hw_agc_k_ant_pack(uint8_t kant2mpt1, uint8_t kant1mpt1)
{
    ASSERT_ERR((((uint32_t)kant1mpt1 << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)kant2mpt1 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_RPL_WR(BESMDM_HW_AGC_K_ANT_ADDR, BESMDM_K_ANT_2M_PT_1_MASK, BESMDM_K_ANT_2M_PT_1_LSB, kant2mpt1);
    REG_RPL_WR(BESMDM_HW_AGC_K_ANT_ADDR, BESMDM_K_ANT_1M_PT_1_MASK, BESMDM_K_ANT_1M_PT_1_LSB, kant1mpt1);
}

/**
 * @brief REG_FA_MAX_ERR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:04    esync_maxerr_fa64   0x0
 *  03:00    esync_maxerr_fa32   0x0
 * </pre>
 */
#define BESMDM_REG_FA_MAX_ERR_ADDR   0xD0350618
#define BESMDM_ESYNC_MAXERR_FA_64_MASK   ((uint32_t)0x000000F0)
#define BESMDM_ESYNC_MAXERR_FA_64_LSB    4
#define BESMDM_ESYNC_MAXERR_FA_32_MASK   ((uint32_t)0x0000000F)
#define BESMDM_ESYNC_MAXERR_FA_32_LSB    0
__STATIC_FORCEINLINE void besmdm_esync_maxerr_fa_64_setf(uint8_t esyncmaxerrfa64)
{
    ASSERT_ERR((((uint32_t)esyncmaxerrfa64 << 4) & ~((uint32_t)0x000000F0)) == 0);
    REG_PL_WR(BESMDM_REG_FA_MAX_ERR_ADDR, (REG_PL_RD(BESMDM_REG_FA_MAX_ERR_ADDR) & ~((uint32_t)0x000000F0)) | ((uint32_t)esyncmaxerrfa64 << 4));
}

__STATIC_FORCEINLINE void besmdm_esync_maxerr_fa_32_setf(uint8_t esyncmaxerrfa32)
{
    ASSERT_ERR((((uint32_t)esyncmaxerrfa32 << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_PL_WR(BESMDM_REG_FA_MAX_ERR_ADDR, (REG_PL_RD(BESMDM_REG_FA_MAX_ERR_ADDR) & ~((uint32_t)0x0000000F)) | ((uint32_t)esyncmaxerrfa32 << 0));
}

/**
 * @brief REG_HDT_RXRAMPUP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24       reg_lts_ext_dl   0x0
 *  23:20   reg_reusebf_idx_adj   0x0
 *  19:16   reg_dldk_index_adj   0x0
 *  15:12   reg_demoding_control_dly   0x0
 *  11:08   reg_mf_valid_cntmax   0x0
 *  07:00   reg_rxrampup_counter_hdt   0x0
 * </pre>
 */
#define BESMDM_REG_HDT_RXRAMPUP_ADDR   0xD0350C2C
#define BESMDM_REG_HDT_RXRAMPUP_OFFSET 0x00000C2C
#define BESMDM_REG_HDT_RXRAMPUP_INDEX  0x0000030B
#define BESMDM_REG_HDT_RXRAMPUP_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_reg_hdt_rxrampup_get(void)
{
    return REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);
}

__STATIC_FORCEINLINE void besmdm_reg_hdt_rxrampup_set(uint32_t value)
{
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR, value);
}

// field definitions
#define BESMDM_REG_LTS_EXT_DL_MASK             ((uint32_t)0xFF000000)
#define BESMDM_REG_LTS_EXT_DL_LSB              24
#define BESMDM_REG_LTS_EXT_DL_WIDTH            ((uint32_t)0x00000008)
#define BESMDM_REG_REUSEBF_IDX_ADJ_MASK        ((uint32_t)0x00F00000)
#define BESMDM_REG_REUSEBF_IDX_ADJ_LSB         20
#define BESMDM_REG_REUSEBF_IDX_ADJ_WIDTH       ((uint32_t)0x00000004)
#define BESMDM_REG_DLDK_INDEX_ADJ_MASK         ((uint32_t)0x000F0000)
#define BESMDM_REG_DLDK_INDEX_ADJ_LSB          16
#define BESMDM_REG_DLDK_INDEX_ADJ_WIDTH        ((uint32_t)0x00000004)
#define BESMDM_REG_DEMODING_CONTROL_DLY_MASK   ((uint32_t)0x0000F000)
#define BESMDM_REG_DEMODING_CONTROL_DLY_LSB    12
#define BESMDM_REG_DEMODING_CONTROL_DLY_WIDTH  ((uint32_t)0x00000004)
#define BESMDM_REG_MF_VALID_CNTMAX_MASK        ((uint32_t)0x00000F00)
#define BESMDM_REG_MF_VALID_CNTMAX_LSB         8
#define BESMDM_REG_MF_VALID_CNTMAX_WIDTH       ((uint32_t)0x00000004)
#define BESMDM_REG_RXRAMPUP_COUNTER_HDT_MASK   ((uint32_t)0x000000FF)
#define BESMDM_REG_RXRAMPUP_COUNTER_HDT_LSB    0
#define BESMDM_REG_RXRAMPUP_COUNTER_HDT_WIDTH  ((uint32_t)0x00000008)

#define BESMDM_REG_LTS_EXT_DL_RST              0x0
#define BESMDM_REG_REUSEBF_IDX_ADJ_RST         0x0
#define BESMDM_REG_DLDK_INDEX_ADJ_RST          0x0
#define BESMDM_REG_DEMODING_CONTROL_DLY_RST    0x0
#define BESMDM_REG_MF_VALID_CNTMAX_RST         0x0
#define BESMDM_REG_RXRAMPUP_COUNTER_HDT_RST    0x0

__STATIC_FORCEINLINE void besmdm_reg_hdt_rxrampup_pack(uint8_t regltsextdl, uint8_t regreusebfidxadj, uint8_t regdldkindexadj, uint8_t regdemodingcontroldly, uint8_t regmfvalidcntmax, uint8_t regrxrampupcounterhdt)
{
    ASSERT_ERR((((uint32_t)regltsextdl << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)regreusebfidxadj << 20) & ~((uint32_t)0x00F00000)) == 0);
    ASSERT_ERR((((uint32_t)regdldkindexadj << 16) & ~((uint32_t)0x000F0000)) == 0);
    ASSERT_ERR((((uint32_t)regdemodingcontroldly << 12) & ~((uint32_t)0x0000F000)) == 0);
    ASSERT_ERR((((uint32_t)regmfvalidcntmax << 8) & ~((uint32_t)0x00000F00)) == 0);
    ASSERT_ERR((((uint32_t)regrxrampupcounterhdt << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR,  ((uint32_t)regltsextdl << 24) | ((uint32_t)regreusebfidxadj << 20) | ((uint32_t)regdldkindexadj << 16) | ((uint32_t)regdemodingcontroldly << 12) | ((uint32_t)regmfvalidcntmax << 8) | ((uint32_t)regrxrampupcounterhdt << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_hdt_rxrampup_unpack(uint8_t* regltsextdl, uint8_t* regreusebfidxadj, uint8_t* regdldkindexadj, uint8_t* regdemodingcontroldly, uint8_t* regmfvalidcntmax, uint8_t* regrxrampupcounterhdt)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);

    *regltsextdl = (localVal & ((uint32_t)0xFF000000)) >> 24;
    *regreusebfidxadj = (localVal & ((uint32_t)0x00F00000)) >> 20;
    *regdldkindexadj = (localVal & ((uint32_t)0x000F0000)) >> 16;
    *regdemodingcontroldly = (localVal & ((uint32_t)0x0000F000)) >> 12;
    *regmfvalidcntmax = (localVal & ((uint32_t)0x00000F00)) >> 8;
    *regrxrampupcounterhdt = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_lts_ext_dl_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_reg_lts_ext_dl_setf(uint8_t regltsextdl)
{
    ASSERT_ERR((((uint32_t)regltsextdl << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)regltsextdl << 24));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_reusebf_idx_adj_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);
    return ((localVal & ((uint32_t)0x00F00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_reusebf_idx_adj_setf(uint8_t regreusebfidxadj)
{
    ASSERT_ERR((((uint32_t)regreusebfidxadj << 20) & ~((uint32_t)0x00F00000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR) & ~((uint32_t)0x00F00000)) | ((uint32_t)regreusebfidxadj << 20));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_dldk_index_adj_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);
    return ((localVal & ((uint32_t)0x000F0000)) >> 16);
}

__STATIC_FORCEINLINE void besmdm_reg_dldk_index_adj_setf(uint8_t regdldkindexadj)
{
    ASSERT_ERR((((uint32_t)regdldkindexadj << 16) & ~((uint32_t)0x000F0000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR) & ~((uint32_t)0x000F0000)) | ((uint32_t)regdldkindexadj << 16));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_demoding_control_dly_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);
    return ((localVal & ((uint32_t)0x0000F000)) >> 12);
}

__STATIC_FORCEINLINE void besmdm_reg_demoding_control_dly_setf(uint8_t regdemodingcontroldly)
{
    ASSERT_ERR((((uint32_t)regdemodingcontroldly << 12) & ~((uint32_t)0x0000F000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR) & ~((uint32_t)0x0000F000)) | ((uint32_t)regdemodingcontroldly << 12));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_mf_valid_cntmax_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);
    return ((localVal & ((uint32_t)0x00000F00)) >> 8);
}

__STATIC_FORCEINLINE void besmdm_reg_mf_valid_cntmax_setf(uint8_t regmfvalidcntmax)
{
    ASSERT_ERR((((uint32_t)regmfvalidcntmax << 8) & ~((uint32_t)0x00000F00)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR) & ~((uint32_t)0x00000F00)) | ((uint32_t)regmfvalidcntmax << 8));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_rxrampup_counter_hdt_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_rxrampup_counter_hdt_setf(uint8_t regrxrampupcounterhdt)
{
    ASSERT_ERR((((uint32_t)regrxrampupcounterhdt << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRAMPUP_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRAMPUP_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)regrxrampupcounterhdt << 0));
}

/**
 * @brief REG_HDT_PLL_CNT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  26:14   reg_evpacc_begin_at   0x0
 *     13      reg_pll_aid_inv   0
 *     12       reg_pll_aid_en   0
 *  11:03     reg_sts_wait_max   0x0
 *     02    reg_mf_restore_en   0
 *     01   reg_carrire_loopctrl_logicsel   0
 *     00   reg_pca_symbol_inv   0
 * </pre>
 */
#define BESMDM_REG_HDT_PLL_CNT_ADDR   0xD0350CF0
#define BESMDM_REG_STS_WAIT_MAX_MASK                ((uint32_t)0x00000FF8)
#define BESMDM_REG_STS_WAIT_MAX_LSB                 3
__STATIC_FORCEINLINE void besmdm_reg_sts_wait_max_setf(uint16_t regstswaitmax)
{
    ASSERT_ERR((((uint32_t)regstswaitmax << 3) & ~((uint32_t)0x00000FF8)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_PLL_CNT_ADDR, (REG_PL_RD(BESMDM_REG_HDT_PLL_CNT_ADDR) & ~((uint32_t)0x00000FF8)) | ((uint32_t)regstswaitmax << 3));
}

/**
 * @brief REG_HDT_RXRSSI_BASE0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16          rxbase_pwr1   0x0
 *  15:07          rxbase_pwr0   0x0
 *  03:00             rssi_num   0x0
 * </pre>
 */
#define BESMDM_REG_HDT_RXRSSI_BASE0_ADDR   0xD0350CAC
#define BESMDM_RXBASE_PWR_1_MASK   ((uint32_t)0x01FF0000)
#define BESMDM_RXBASE_PWR_1_LSB    16
#define BESMDM_RXBASE_PWR_0_MASK   ((uint32_t)0x0000FF80)
#define BESMDM_RXBASE_PWR_0_LSB    7
#define BESMDM_RSSI_NUM_MASK       ((uint32_t)0x0000000F)
#define BESMDM_RSSI_NUM_LSB        0
__STATIC_FORCEINLINE void besmdm_rxbase_pwr_1_setf(uint16_t rxbasepwr1)
{
    ASSERT_ERR((((uint32_t)rxbasepwr1 << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE0_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)rxbasepwr1 << 16));
}

__STATIC_FORCEINLINE void besmdm_rxbase_pwr_0_setf(uint16_t rxbasepwr0)
{
    ASSERT_ERR((((uint32_t)rxbasepwr0 << 7) & ~((uint32_t)0x0000FF80)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE0_ADDR) & ~((uint32_t)0x0000FF80)) | ((uint32_t)rxbasepwr0 << 7));
}

__STATIC_FORCEINLINE void besmdm_rssi_num_setf(uint8_t rssinum)
{
    ASSERT_ERR((((uint32_t)rssinum << 0) & ~((uint32_t)0x0000000F)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE0_ADDR) & ~((uint32_t)0x0000000F)) | ((uint32_t)rssinum << 0));
}

/**
 * @brief REG_HDT_RXRSSI_BASE1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16          rxbase_pwr3   0x0
 *  08:00          rxbase_pwr2   0x0
 * </pre>
 */
#define BESMDM_REG_HDT_RXRSSI_BASE1_ADDR   0xD0350CB0
#define BESMDM_RXBASE_PWR_3_MASK   ((uint32_t)0x01FF0000)
#define BESMDM_RXBASE_PWR_3_LSB    16
#define BESMDM_RXBASE_PWR_2_MASK   ((uint32_t)0x000001FF)
#define BESMDM_RXBASE_PWR_2_LSB    0
__STATIC_FORCEINLINE void besmdm_rxbase_pwr_3_setf(uint16_t rxbasepwr3)
{
    ASSERT_ERR((((uint32_t)rxbasepwr3 << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE1_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)rxbasepwr3 << 16));
}

__STATIC_FORCEINLINE void besmdm_rxbase_pwr_2_setf(uint16_t rxbasepwr2)
{
    ASSERT_ERR((((uint32_t)rxbasepwr2 << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE1_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)rxbasepwr2 << 0));
}

/**
 * @brief REG_HDT_RXRSSI_BASE2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16          rxbase_pwr5   0x0
 *  08:00          rxbase_pwr4   0x0
 * </pre>
 */
#define BESMDM_REG_HDT_RXRSSI_BASE2_ADDR   0xD0350CB4
#define BESMDM_RXBASE_PWR_5_MASK   ((uint32_t)0x01FF0000)
#define BESMDM_RXBASE_PWR_5_LSB    16
#define BESMDM_RXBASE_PWR_5_WIDTH  ((uint32_t)0x00000009)
#define BESMDM_RXBASE_PWR_4_MASK   ((uint32_t)0x000001FF)
#define BESMDM_RXBASE_PWR_4_LSB    0
__STATIC_FORCEINLINE void besmdm_rxbase_pwr_5_setf(uint16_t rxbasepwr5)
{
    ASSERT_ERR((((uint32_t)rxbasepwr5 << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE2_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)rxbasepwr5 << 16));
}

__STATIC_FORCEINLINE void besmdm_rxbase_pwr_4_setf(uint16_t rxbasepwr4)
{
    ASSERT_ERR((((uint32_t)rxbasepwr4 << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE2_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)rxbasepwr4 << 0));
}

/**
 * @brief REG_HDT_RXRSSI_BASE3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16          rxbase_pwr7   0x0
 *  08:00          rxbase_pwr6   0x0
 * </pre>
 */
#define BESMDM_REG_HDT_RXRSSI_BASE3_ADDR   0xD0350CB8
#define BESMDM_RXBASE_PWR_7_MASK   ((uint32_t)0x01FF0000)
#define BESMDM_RXBASE_PWR_7_LSB    16
#define BESMDM_RXBASE_PWR_6_MASK   ((uint32_t)0x000001FF)
#define BESMDM_RXBASE_PWR_6_LSB    0
__STATIC_FORCEINLINE void besmdm_rxbase_pwr_7_setf(uint16_t rxbasepwr7)
{
    ASSERT_ERR((((uint32_t)rxbasepwr7 << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE3_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)rxbasepwr7 << 16));
}

__STATIC_FORCEINLINE void besmdm_rxbase_pwr_6_setf(uint16_t rxbasepwr6)
{
    ASSERT_ERR((((uint32_t)rxbasepwr6 << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_RXRSSI_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_HDT_RXRSSI_BASE3_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)rxbasepwr6 << 0));
}

/**
 * @brief RSSI_WINDOW_RST_DELAY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:08   rssi_window_rst_delay   0x0
 *  07:00         rssi_acq_dly   0x0
 * </pre>
 */
#define BESMDM_RSSI_WINDOW_RST_DELAY_ADDR   0xD0350D10
#define BESMDM_RSSI_WINDOW_RST_DELAY_MASK   ((uint32_t)0x0000FF00)
#define BESMDM_RSSI_WINDOW_RST_DELAY_LSB    8
#define BESMDM_RSSI_ACQ_DLY_MASK            ((uint32_t)0x000000FF)
#define BESMDM_RSSI_ACQ_DLY_LSB             0
__STATIC_FORCEINLINE void besmdm_rssi_window_rst_delay_setf(uint8_t rssiwindowrstdelay)
{
    ASSERT_ERR((((uint32_t)rssiwindowrstdelay << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BESMDM_RSSI_WINDOW_RST_DELAY_ADDR, (REG_PL_RD(BESMDM_RSSI_WINDOW_RST_DELAY_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)rssiwindowrstdelay << 8));
}

__STATIC_FORCEINLINE void besmdm_rssi_acq_dly_setf(uint8_t rssiacqdly)
{
    ASSERT_ERR((((uint32_t)rssiacqdly << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_RSSI_WINDOW_RST_DELAY_ADDR, (REG_PL_RD(BESMDM_RSSI_WINDOW_RST_DELAY_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)rssiacqdly << 0));
}

/**
 * @brief DGC_Z0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:18       reg_dgc_fine_z   0x0
 *  17:14   reg_dgc_fine_init_n   0x0
 *  13:11           reg_dgc_c1   0x0
 *  10:08           reg_dgc_c0   0x0
 *  07:05           reg_dgc_z1   0x0
 *  04:02               dgc_z0   0x0
 *  01:00            reg_dgc_z   0x0
 * </pre>
 */
#define BESMDM_DGC_Z0_ADDR   0xD0350C08
#define BESMDM_REG_DGC_FINE_Z_MASK        ((uint32_t)0x000C0000)
#define BESMDM_REG_DGC_FINE_Z_LSB         18
#define BESMDM_REG_DGC_FINE_INIT_N_MASK   ((uint32_t)0x0003C000)
#define BESMDM_REG_DGC_FINE_INIT_N_LSB    14
#define BESMDM_REG_DGC_C_1_MASK           ((uint32_t)0x00003800)
#define BESMDM_REG_DGC_C_1_LSB            11
#define BESMDM_REG_DGC_C_0_MASK           ((uint32_t)0x00000700)
#define BESMDM_REG_DGC_C_0_LSB            8
#define BESMDM_REG_DGC_Z_1_MASK           ((uint32_t)0x000000E0)
#define BESMDM_REG_DGC_Z_1_LSB            5
#define BESMDM_DGC_Z_0_MASK               ((uint32_t)0x0000001C)
#define BESMDM_DGC_Z_0_LSB                2
#define BESMDM_REG_DGC_Z_MASK             ((uint32_t)0x00000003)
#define BESMDM_REG_DGC_Z_LSB              0
__STATIC_FORCEINLINE void besmdm_reg_dgc_fine_z_setf(uint8_t regdgcfinez)
{
    ASSERT_ERR((((uint32_t)regdgcfinez << 18) & ~((uint32_t)0x000C0000)) == 0);
    REG_PL_WR(BESMDM_DGC_Z0_ADDR, (REG_PL_RD(BESMDM_DGC_Z0_ADDR) & ~((uint32_t)0x000C0000)) | ((uint32_t)regdgcfinez << 18));
}

__STATIC_FORCEINLINE void besmdm_reg_dgc_fine_init_n_setf(uint8_t regdgcfineinitn)
{
    ASSERT_ERR((((uint32_t)regdgcfineinitn << 14) & ~((uint32_t)0x0003C000)) == 0);
    REG_PL_WR(BESMDM_DGC_Z0_ADDR, (REG_PL_RD(BESMDM_DGC_Z0_ADDR) & ~((uint32_t)0x0003C000)) | ((uint32_t)regdgcfineinitn << 14));
}

__STATIC_FORCEINLINE void besmdm_reg_dgc_c_1_setf(uint8_t regdgcc1)
{
    ASSERT_ERR((((uint32_t)regdgcc1 << 11) & ~((uint32_t)0x00003800)) == 0);
    REG_PL_WR(BESMDM_DGC_Z0_ADDR, (REG_PL_RD(BESMDM_DGC_Z0_ADDR) & ~((uint32_t)0x00003800)) | ((uint32_t)regdgcc1 << 11));
}

__STATIC_FORCEINLINE void besmdm_reg_dgc_c_0_setf(uint8_t regdgcc0)
{
    ASSERT_ERR((((uint32_t)regdgcc0 << 8) & ~((uint32_t)0x00000700)) == 0);
    REG_PL_WR(BESMDM_DGC_Z0_ADDR, (REG_PL_RD(BESMDM_DGC_Z0_ADDR) & ~((uint32_t)0x00000700)) | ((uint32_t)regdgcc0 << 8));
}

__STATIC_FORCEINLINE void besmdm_reg_dgc_z_1_setf(uint8_t regdgcz1)
{
    ASSERT_ERR((((uint32_t)regdgcz1 << 5) & ~((uint32_t)0x000000E0)) == 0);
    REG_PL_WR(BESMDM_DGC_Z0_ADDR, (REG_PL_RD(BESMDM_DGC_Z0_ADDR) & ~((uint32_t)0x000000E0)) | ((uint32_t)regdgcz1 << 5));
}

__STATIC_FORCEINLINE void besmdm_dgc_z_0_setf(uint8_t dgcz0)
{
    ASSERT_ERR((((uint32_t)dgcz0 << 2) & ~((uint32_t)0x0000001C)) == 0);
    REG_PL_WR(BESMDM_DGC_Z0_ADDR, (REG_PL_RD(BESMDM_DGC_Z0_ADDR) & ~((uint32_t)0x0000001C)) | ((uint32_t)dgcz0 << 2));
}

__STATIC_FORCEINLINE void besmdm_reg_dgc_z_setf(uint8_t regdgcz)
{
    ASSERT_ERR((((uint32_t)regdgcz << 0) & ~((uint32_t)0x00000003)) == 0);
    REG_PL_WR(BESMDM_DGC_Z0_ADDR, (REG_PL_RD(BESMDM_DGC_Z0_ADDR) & ~((uint32_t)0x00000003)) | ((uint32_t)regdgcz << 0));
}

/**
 * @brief LUT_DET register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24             lut_det4   0x0
 *  23:16             lut_det3   0x0
 *  15:08             lut_det2   0x0
 *  07:00             lut_det1   0x0
 * </pre>
 */
#define BESMDM_LUT_DET_ADDR   0xD0350CD0
#define BESMDM_LUT_DET_4_MASK   ((uint32_t)0xFF000000)
#define BESMDM_LUT_DET_4_LSB    24
#define BESMDM_LUT_DET_3_MASK   ((uint32_t)0x00FF0000)
#define BESMDM_LUT_DET_3_LSB    16
#define BESMDM_LUT_DET_2_MASK   ((uint32_t)0x0000FF00)
#define BESMDM_LUT_DET_2_LSB    8
#define BESMDM_LUT_DET_1_MASK   ((uint32_t)0x000000FF)
#define BESMDM_LUT_DET_1_LSB    0
__STATIC_FORCEINLINE void besmdm_lut_det_4_setf(uint8_t lutdet4)
{
    ASSERT_ERR((((uint32_t)lutdet4 << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_LUT_DET_ADDR, (REG_PL_RD(BESMDM_LUT_DET_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)lutdet4 << 24));
}

__STATIC_FORCEINLINE void besmdm_lut_det_3_setf(uint8_t lutdet3)
{
    ASSERT_ERR((((uint32_t)lutdet3 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BESMDM_LUT_DET_ADDR, (REG_PL_RD(BESMDM_LUT_DET_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)lutdet3 << 16));
}

__STATIC_FORCEINLINE void besmdm_lut_det_2_setf(uint8_t lutdet2)
{
    ASSERT_ERR((((uint32_t)lutdet2 << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BESMDM_LUT_DET_ADDR, (REG_PL_RD(BESMDM_LUT_DET_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)lutdet2 << 8));
}

__STATIC_FORCEINLINE void besmdm_lut_det_1_setf(uint8_t lutdet1)
{
    ASSERT_ERR((((uint32_t)lutdet1 << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_LUT_DET_ADDR, (REG_PL_RD(BESMDM_LUT_DET_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)lutdet1 << 0));
}

/**
 * @brief LUT_DET_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:16             lut_det7   0x0
 *  15:08             lut_det6   0x0
 *  07:00             lut_det5   0x0
 * </pre>
 */
#define BESMDM_LUT_DET_1_ADDR   0xD0350CD4
#define BESMDM_LUT_DET_7_MASK   ((uint32_t)0x00FF0000)
#define BESMDM_LUT_DET_7_LSB    16
#define BESMDM_LUT_DET_6_MASK   ((uint32_t)0x0000FF00)
#define BESMDM_LUT_DET_6_LSB    8
#define BESMDM_LUT_DET_5_MASK   ((uint32_t)0x000000FF)
#define BESMDM_LUT_DET_5_LSB    0
__STATIC_FORCEINLINE void besmdm_lut_det_7_setf(uint8_t lutdet7)
{
    ASSERT_ERR((((uint32_t)lutdet7 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BESMDM_LUT_DET_1_ADDR, (REG_PL_RD(BESMDM_LUT_DET_1_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)lutdet7 << 16));
}

__STATIC_FORCEINLINE void besmdm_lut_det_6_setf(uint8_t lutdet6)
{
    ASSERT_ERR((((uint32_t)lutdet6 << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BESMDM_LUT_DET_1_ADDR, (REG_PL_RD(BESMDM_LUT_DET_1_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)lutdet6 << 8));
}

__STATIC_FORCEINLINE void besmdm_lut_det_5_setf(uint8_t lutdet5)
{
    ASSERT_ERR((((uint32_t)lutdet5 << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_LUT_DET_1_ADDR, (REG_PL_RD(BESMDM_LUT_DET_1_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)lutdet5 << 0));
}

/**
 * @brief LUT_RSSI_TO_AGC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24     lut_rssi_to_agc4   0x0
 *  23:16     lut_rssi_to_agc3   0x0
 *  15:08     lut_rssi_to_agc2   0x0
 *  07:00     lut_rssi_to_agc1   0x0
 * </pre>
 */
#define BESMDM_LUT_RSSI_TO_AGC_ADDR   0xD0350CC8
#define BESMDM_LUT_RSSI_TO_AGC_4_MASK   ((uint32_t)0xFF000000)
#define BESMDM_LUT_RSSI_TO_AGC_4_LSB    24
#define BESMDM_LUT_RSSI_TO_AGC_3_MASK   ((uint32_t)0x00FF0000)
#define BESMDM_LUT_RSSI_TO_AGC_3_LSB    16
#define BESMDM_LUT_RSSI_TO_AGC_2_MASK   ((uint32_t)0x0000FF00)
#define BESMDM_LUT_RSSI_TO_AGC_2_LSB    8
#define BESMDM_LUT_RSSI_TO_AGC_1_MASK   ((uint32_t)0x000000FF)
#define BESMDM_LUT_RSSI_TO_AGC_1_LSB    0
__STATIC_FORCEINLINE void besmdm_lut_rssi_to_agc_4_setf(uint8_t lutrssitoagc4)
{
    ASSERT_ERR((((uint32_t)lutrssitoagc4 << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_LUT_RSSI_TO_AGC_ADDR, (REG_PL_RD(BESMDM_LUT_RSSI_TO_AGC_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)lutrssitoagc4 << 24));
}

__STATIC_FORCEINLINE void besmdm_lut_rssi_to_agc_3_setf(uint8_t lutrssitoagc3)
{
    ASSERT_ERR((((uint32_t)lutrssitoagc3 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BESMDM_LUT_RSSI_TO_AGC_ADDR, (REG_PL_RD(BESMDM_LUT_RSSI_TO_AGC_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)lutrssitoagc3 << 16));
}

__STATIC_FORCEINLINE void besmdm_lut_rssi_to_agc_2_setf(uint8_t lutrssitoagc2)
{
    ASSERT_ERR((((uint32_t)lutrssitoagc2 << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BESMDM_LUT_RSSI_TO_AGC_ADDR, (REG_PL_RD(BESMDM_LUT_RSSI_TO_AGC_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)lutrssitoagc2 << 8));
}

__STATIC_FORCEINLINE void besmdm_lut_rssi_to_agc_1_setf(uint8_t lutrssitoagc1)
{
    ASSERT_ERR((((uint32_t)lutrssitoagc1 << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_LUT_RSSI_TO_AGC_ADDR, (REG_PL_RD(BESMDM_LUT_RSSI_TO_AGC_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)lutrssitoagc1 << 0));
}

/**
 * @brief LUT_RSSI_TO_AGC_1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:16     lut_rssi_to_agc7   0x0
 *  15:08     lut_rssi_to_agc6   0x0
 *  07:00     lut_rssi_to_agc5   0x0
 * </pre>
 */
#define BESMDM_LUT_RSSI_TO_AGC_1_ADDR   0xD0350CCC
#define BESMDM_LUT_RSSI_TO_AGC_7_MASK   ((uint32_t)0x00FF0000)
#define BESMDM_LUT_RSSI_TO_AGC_7_LSB    16
#define BESMDM_LUT_RSSI_TO_AGC_6_MASK   ((uint32_t)0x0000FF00)
#define BESMDM_LUT_RSSI_TO_AGC_6_LSB    8
#define BESMDM_LUT_RSSI_TO_AGC_5_MASK   ((uint32_t)0x000000FF)
#define BESMDM_LUT_RSSI_TO_AGC_5_LSB    0
__STATIC_FORCEINLINE void besmdm_lut_rssi_to_agc_7_setf(uint8_t lutrssitoagc7)
{
    ASSERT_ERR((((uint32_t)lutrssitoagc7 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BESMDM_LUT_RSSI_TO_AGC_1_ADDR, (REG_PL_RD(BESMDM_LUT_RSSI_TO_AGC_1_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)lutrssitoagc7 << 16));
}

__STATIC_FORCEINLINE void besmdm_lut_rssi_to_agc_6_setf(uint8_t lutrssitoagc6)
{
    ASSERT_ERR((((uint32_t)lutrssitoagc6 << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BESMDM_LUT_RSSI_TO_AGC_1_ADDR, (REG_PL_RD(BESMDM_LUT_RSSI_TO_AGC_1_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)lutrssitoagc6 << 8));
}

__STATIC_FORCEINLINE void besmdm_lut_rssi_to_agc_5_setf(uint8_t lutrssitoagc5)
{
    ASSERT_ERR((((uint32_t)lutrssitoagc5 << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_LUT_RSSI_TO_AGC_1_ADDR, (REG_PL_RD(BESMDM_LUT_RSSI_TO_AGC_1_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)lutrssitoagc5 << 0));
}

/**
 * @brief DCG_G register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     09                dgc_g   0
 * </pre>
 */
#define BESMDM_DCG_G_ADDR   0xD0350CC4
#define BESMDM_DGC_G_BIT    ((uint32_t)0x00000200)
#define BESMDM_DGC_G_POS    9
__STATIC_FORCEINLINE void besmdm_dgc_g_setf(uint8_t dgcg)
{
    ASSERT_ERR((((uint32_t)dgcg << 9) & ~((uint32_t)0x00000200)) == 0);
    REG_PL_WR(BESMDM_DCG_G_ADDR, (uint32_t)dgcg << 9);
}

/**
 * @brief LTS_SYNC_EN_REAL_MODE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12   lts_sync_en_real_mode   0
 *     11      clear_buffer_en   0
 * </pre>
 */
#define BESMDM_LTS_SYNC_EN_REAL_MODE_ADDR   0xD0350CD8
#define BESMDM_LTS_SYNC_EN_REAL_MODE_BIT    ((uint32_t)0x00001000)
#define BESMDM_LTS_SYNC_EN_REAL_MODE_POS    12
#define BESMDM_CLEAR_BUFFER_EN_BIT          ((uint32_t)0x00000800)
#define BESMDM_CLEAR_BUFFER_EN_POS          11
__STATIC_FORCEINLINE void besmdm_lts_sync_en_real_mode_setf(uint8_t ltssyncenrealmode)
{
    ASSERT_ERR((((uint32_t)ltssyncenrealmode << 12) & ~((uint32_t)0x00001000)) == 0);
    REG_PL_WR(BESMDM_LTS_SYNC_EN_REAL_MODE_ADDR, (REG_PL_RD(BESMDM_LTS_SYNC_EN_REAL_MODE_ADDR) & ~((uint32_t)0x00001000)) | ((uint32_t)ltssyncenrealmode << 12));
}

__STATIC_FORCEINLINE void besmdm_clear_buffer_en_setf(uint8_t clearbufferen)
{
    ASSERT_ERR((((uint32_t)clearbufferen << 11) & ~((uint32_t)0x00000800)) == 0);
    REG_PL_WR(BESMDM_LTS_SYNC_EN_REAL_MODE_ADDR, (REG_PL_RD(BESMDM_LTS_SYNC_EN_REAL_MODE_ADDR) & ~((uint32_t)0x00000800)) | ((uint32_t)clearbufferen << 11));
}

/**
 * @brief IQMCNTL_ADDR_CT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31      int_en_mismatch   0
 *     30          int_en_dump   0
 *     29       init_gain_mode   0
 *     28   gain_mode_two_point   0
 *  27:14      int_tx_dccomp_i   0x0
 *  13:00      int_tx_dccomp_q   0x0
 * </pre>
 */
#define BESMDM_IQMCNTL_ADDR_CT_ADDR   0xD0350250
#define BESMDM_IQMCNTL_ADDR_CT_OFFSET 0x00000250
#define BESMDM_IQMCNTL_ADDR_CT_INDEX  0x00000094
#define BESMDM_IQMCNTL_ADDR_CT_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_iqmcntl_addr_ct_get(void)
{
    return REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);
}

__STATIC_FORCEINLINE void besmdm_iqmcntl_addr_ct_set(uint32_t value)
{
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, value);
}

// field definitions
#define BESMDM_INT_EN_MISMATCH_BIT        ((uint32_t)0x80000000)
#define BESMDM_INT_EN_MISMATCH_POS        31
#define BESMDM_INT_EN_DUMP_BIT            ((uint32_t)0x40000000)
#define BESMDM_INT_EN_DUMP_POS            30
#define BESMDM_INIT_GAIN_MODE_BIT         ((uint32_t)0x20000000)
#define BESMDM_INIT_GAIN_MODE_POS         29
#define BESMDM_GAIN_MODE_TWO_POINT_BIT    ((uint32_t)0x10000000)
#define BESMDM_GAIN_MODE_TWO_POINT_POS    28
#define BESMDM_INT_TX_DCCOMP_I_MASK       ((uint32_t)0x0FFFC000)
#define BESMDM_INT_TX_DCCOMP_I_LSB        14
#define BESMDM_INT_TX_DCCOMP_I_WIDTH      ((uint32_t)0x0000000E)
#define BESMDM_INT_TX_DCCOMP_Q_MASK       ((uint32_t)0x00003FFF)
#define BESMDM_INT_TX_DCCOMP_Q_LSB        0
#define BESMDM_INT_TX_DCCOMP_Q_WIDTH      ((uint32_t)0x0000000E)

#define BESMDM_INT_EN_MISMATCH_RST        0x0
#define BESMDM_INT_EN_DUMP_RST            0x0
#define BESMDM_INIT_GAIN_MODE_RST         0x0
#define BESMDM_GAIN_MODE_TWO_POINT_RST    0x0
#define BESMDM_INT_TX_DCCOMP_I_RST        0x0
#define BESMDM_INT_TX_DCCOMP_Q_RST        0x0

__STATIC_FORCEINLINE void besmdm_iqmcntl_addr_ct_pack(uint8_t intenmismatch, uint8_t intendump, uint8_t initgainmode, uint8_t gainmodetwopoint, uint16_t inttxdccompi, uint16_t inttxdccompq)
{
    ASSERT_ERR((((uint32_t)intenmismatch << 31) & ~((uint32_t)0x80000000)) == 0);
    ASSERT_ERR((((uint32_t)intendump << 30) & ~((uint32_t)0x40000000)) == 0);
    ASSERT_ERR((((uint32_t)initgainmode << 29) & ~((uint32_t)0x20000000)) == 0);
    ASSERT_ERR((((uint32_t)gainmodetwopoint << 28) & ~((uint32_t)0x10000000)) == 0);
    ASSERT_ERR((((uint32_t)inttxdccompi << 14) & ~((uint32_t)0x0FFFC000)) == 0);
    ASSERT_ERR((((uint32_t)inttxdccompq << 0) & ~((uint32_t)0x00003FFF)) == 0);
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR,  ((uint32_t)intenmismatch << 31) | ((uint32_t)intendump << 30) | ((uint32_t)initgainmode << 29) | ((uint32_t)gainmodetwopoint << 28) | ((uint32_t)inttxdccompi << 14) | ((uint32_t)inttxdccompq << 0));
}

__STATIC_FORCEINLINE void besmdm_iqmcntl_addr_ct_unpack(uint8_t* intenmismatch, uint8_t* intendump, uint8_t* initgainmode, uint8_t* gainmodetwopoint, uint16_t* inttxdccompi, uint16_t* inttxdccompq)
{
    uint32_t localVal = REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);

    *intenmismatch = (localVal & ((uint32_t)0x80000000)) >> 31;
    *intendump = (localVal & ((uint32_t)0x40000000)) >> 30;
    *initgainmode = (localVal & ((uint32_t)0x20000000)) >> 29;
    *gainmodetwopoint = (localVal & ((uint32_t)0x10000000)) >> 28;
    *inttxdccompi = (localVal & ((uint32_t)0x0FFFC000)) >> 14;
    *inttxdccompq = (localVal & ((uint32_t)0x00003FFF)) >> 0;
}

__STATIC_FORCEINLINE uint8_t besmdm_int_en_mismatch_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    return ((localVal & ((uint32_t)0x80000000)) >> 31);
}

__STATIC_FORCEINLINE void besmdm_int_en_mismatch_setf(uint8_t intenmismatch)
{
    ASSERT_ERR((((uint32_t)intenmismatch << 31) & ~((uint32_t)0x80000000)) == 0);
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, (REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR) & ~((uint32_t)0x80000000)) | ((uint32_t)intenmismatch << 31));
}

__STATIC_FORCEINLINE uint8_t besmdm_int_en_dump_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    return ((localVal & ((uint32_t)0x40000000)) >> 30);
}

__STATIC_FORCEINLINE void besmdm_int_en_dump_setf(uint8_t intendump)
{
    ASSERT_ERR((((uint32_t)intendump << 30) & ~((uint32_t)0x40000000)) == 0);
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, (REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR) & ~((uint32_t)0x40000000)) | ((uint32_t)intendump << 30));
}

__STATIC_FORCEINLINE uint8_t besmdm_init_gain_mode_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    return ((localVal & ((uint32_t)0x20000000)) >> 29);
}

__STATIC_FORCEINLINE void besmdm_init_gain_mode_setf(uint8_t initgainmode)
{
    ASSERT_ERR((((uint32_t)initgainmode << 29) & ~((uint32_t)0x20000000)) == 0);
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, (REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR) & ~((uint32_t)0x20000000)) | ((uint32_t)initgainmode << 29));
}

__STATIC_FORCEINLINE uint8_t besmdm_gain_mode_two_point_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    return ((localVal & ((uint32_t)0x10000000)) >> 28);
}

__STATIC_FORCEINLINE void besmdm_gain_mode_two_point_setf(uint8_t gainmodetwopoint)
{
    ASSERT_ERR((((uint32_t)gainmodetwopoint << 28) & ~((uint32_t)0x10000000)) == 0);
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, (REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR) & ~((uint32_t)0x10000000)) | ((uint32_t)gainmodetwopoint << 28));
}

__STATIC_FORCEINLINE uint16_t besmdm_int_tx_dccomp_i_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    return ((localVal & ((uint32_t)0x0FFFC000)) >> 14);
}

__STATIC_FORCEINLINE void besmdm_int_tx_dccomp_i_setf(uint16_t inttxdccompi)
{
    ASSERT_ERR((((uint32_t)inttxdccompi << 14) & ~((uint32_t)0x0FFFC000)) == 0);
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, (REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR) & ~((uint32_t)0x0FFFC000)) | ((uint32_t)inttxdccompi << 14));
}

__STATIC_FORCEINLINE uint16_t besmdm_int_tx_dccomp_q_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    return ((localVal & ((uint32_t)0x00003FFF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_int_tx_dccomp_q_setf(uint16_t inttxdccompq)
{
    ASSERT_ERR((((uint32_t)inttxdccompq << 0) & ~((uint32_t)0x00003FFF)) == 0);
    REG_PL_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, (REG_PL_RD(BESMDM_IQMCNTL_ADDR_CT_ADDR) & ~((uint32_t)0x00003FFF)) | ((uint32_t)inttxdccompq << 0));
}

/**
 * @brief LR_PREAMBLE_DET_TH register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  28:00   lr_preamble_det_th   0x0
 * </pre>
 */
#define BESMDM_LR_PREAMBLE_DET_TH_ADDR   0xD035036C
#define BESMDM_LR_PREAMBLE_DET_TH_OFFSET 0x0000036C
#define BESMDM_LR_PREAMBLE_DET_TH_INDEX  0x000000DB
#define BESMDM_LR_PREAMBLE_DET_TH_RESET  0x00000000

__STATIC_FORCEINLINE uint32_t besmdm_lr_preamble_det_th_get(void)
{
    return REG_PL_RD(BESMDM_LR_PREAMBLE_DET_TH_ADDR);
}

__STATIC_FORCEINLINE void besmdm_lr_preamble_det_th_set(uint32_t value)
{
    REG_PL_WR(BESMDM_LR_PREAMBLE_DET_TH_ADDR, value);
}

// field definitions
#define BESMDM_LR_PREAMBLE_DET_TH_MASK   ((uint32_t)0x1FFFFFFF)
#define BESMDM_LR_PREAMBLE_DET_TH_LSB    0
#define BESMDM_LR_PREAMBLE_DET_TH_WIDTH  ((uint32_t)0x0000001D)

#define BESMDM_LR_PREAMBLE_DET_TH_RST    0x0

__STATIC_FORCEINLINE uint32_t besmdm_lr_preamble_det_th_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_LR_PREAMBLE_DET_TH_ADDR);
    ASSERT_ERR((localVal & ~((uint32_t)0x1FFFFFFF)) == 0);
    return (localVal >> 0);
}

__STATIC_FORCEINLINE void besmdm_lr_preamble_det_th_setf(uint32_t lrpreambledetth)
{
    ASSERT_ERR((((uint32_t)lrpreambledetth << 0) & ~((uint32_t)0x1FFFFFFF)) == 0);
    REG_PL_WR(BESMDM_LR_PREAMBLE_DET_TH_ADDR, (uint32_t)lrpreambledetth << 0);
}

/**
 * @brief MAXHOLD_DELAYCNT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:20   maxhold_delaycnt_th_2   0x0
 * </pre>
 */
#define BESMDM_MAXHOLD_DELAYCNT_ADDR   0xD0350694
__STATIC_FORCEINLINE void besmdm_maxhold_delaycnt_th__2_setf(uint16_t maxholddelaycntth2)
{
    ASSERT_ERR((((uint32_t)maxholddelaycntth2 << 20) & ~((uint32_t)0xFFF00000)) == 0);
    REG_PL_WR(BESMDM_MAXHOLD_DELAYCNT_ADDR, (REG_PL_RD(BESMDM_MAXHOLD_DELAYCNT_ADDR) & ~((uint32_t)0xFFF00000)) | ((uint32_t)maxholddelaycntth2 << 20));
}

/**
 * @brief REG_TX_IF_BYPASS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     10   reg_tx_if_bypass_other   0
 *     09   reg_tx_if_bypass_hdt   0
 *     08   reg_lpf_set_en_ble2m_2bt   0
 *     07   reg_lpf_set_en_blelr   0
 *     06   reg_lpf_set_en_ble2m   0
 *     05   reg_lpf_set_en_ble1m   0
 *     04    reg_lpf_set_en_bt   0
 *     03   reg_gf_set_en_ble_osr6   0
 *     02   reg_gf_set_en_ble_bt2_osr6   0
 *     01   reg_gf_set_en_ble_osr12   0
 *     00   reg_gf_set_en_bt_osr12   0
 * </pre>
 */
#define BESMDM_REG_TX_IF_BYPASS_ADDR   0xD03506C8
__STATIC_FORCEINLINE void besmdm_reg_tx_if_bypass_other_setf(uint8_t regtxifbypassother)
{
    ASSERT_ERR((((uint32_t)regtxifbypassother << 10) & ~((uint32_t)0x00000400)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000400)) | ((uint32_t)regtxifbypassother << 10));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_if_bypass_hdt_setf(uint8_t regtxifbypasshdt)
{
    ASSERT_ERR((((uint32_t)regtxifbypasshdt << 9) & ~((uint32_t)0x00000200)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000200)) | ((uint32_t)regtxifbypasshdt << 9));
}

__STATIC_FORCEINLINE void besmdm_reg_lpf_set_en_ble_2m__2bt_setf(uint8_t reglpfsetenble2m2bt)
{
    ASSERT_ERR((((uint32_t)reglpfsetenble2m2bt << 8) & ~((uint32_t)0x00000100)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000100)) | ((uint32_t)reglpfsetenble2m2bt << 8));
}

__STATIC_FORCEINLINE void besmdm_reg_lpf_set_en_blelr_setf(uint8_t reglpfsetenblelr)
{
    ASSERT_ERR((((uint32_t)reglpfsetenblelr << 7) & ~((uint32_t)0x00000080)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000080)) | ((uint32_t)reglpfsetenblelr << 7));
}

__STATIC_FORCEINLINE void besmdm_reg_lpf_set_en_ble_2m_setf(uint8_t reglpfsetenble2m)
{
    ASSERT_ERR((((uint32_t)reglpfsetenble2m << 6) & ~((uint32_t)0x00000040)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000040)) | ((uint32_t)reglpfsetenble2m << 6));
}

__STATIC_FORCEINLINE void besmdm_reg_lpf_set_en_ble_1m_setf(uint8_t reglpfsetenble1m)
{
    ASSERT_ERR((((uint32_t)reglpfsetenble1m << 5) & ~((uint32_t)0x00000020)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000020)) | ((uint32_t)reglpfsetenble1m << 5));
}

__STATIC_FORCEINLINE void besmdm_reg_lpf_set_en_bt_setf(uint8_t reglpfsetenbt)
{
    ASSERT_ERR((((uint32_t)reglpfsetenbt << 4) & ~((uint32_t)0x00000010)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000010)) | ((uint32_t)reglpfsetenbt << 4));
}

__STATIC_FORCEINLINE void besmdm_reg_gf_set_en_ble_osr_6_setf(uint8_t reggfsetenbleosr6)
{
    ASSERT_ERR((((uint32_t)reggfsetenbleosr6 << 3) & ~((uint32_t)0x00000008)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000008)) | ((uint32_t)reggfsetenbleosr6 << 3));
}

__STATIC_FORCEINLINE void besmdm_reg_gf_set_en_ble_bt_2_osr_6_setf(uint8_t reggfsetenblebt2osr6)
{
    ASSERT_ERR((((uint32_t)reggfsetenblebt2osr6 << 2) & ~((uint32_t)0x00000004)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000004)) | ((uint32_t)reggfsetenblebt2osr6 << 2));
}

__STATIC_FORCEINLINE void besmdm_reg_gf_set_en_ble_osr_12_setf(uint8_t reggfsetenbleosr12)
{
    ASSERT_ERR((((uint32_t)reggfsetenbleosr12 << 1) & ~((uint32_t)0x00000002)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000002)) | ((uint32_t)reggfsetenbleosr12 << 1));
}

__STATIC_FORCEINLINE void besmdm_reg_gf_set_en_bt_osr_12_setf(uint8_t reggfsetenbtosr12)
{
    ASSERT_ERR((((uint32_t)reggfsetenbtosr12 << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_PL_WR(BESMDM_REG_TX_IF_BYPASS_ADDR, (REG_PL_RD(BESMDM_REG_TX_IF_BYPASS_ADDR) & ~((uint32_t)0x00000001)) | ((uint32_t)reggfsetenbtosr12 << 0));
}

/**
 * @brief REG_FS_IF_DET_PHASE_DFE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16   reg_fs_if_det_phase_dfe_other   0x0
 *  15:00   reg_fs_if_det_phase_dfe_hdt   0x0
 * </pre>
 */
#define BESMDM_REG_FS_IF_DET_PHASE_DFE_ADDR   0xD03506D4
__STATIC_FORCEINLINE void besmdm_reg_fs_if_det_phase_dfe_other_setf(uint16_t regfsifdetphasedfeother)
{
    ASSERT_ERR((((uint32_t)regfsifdetphasedfeother << 16) & ~((uint32_t)0xFFFF0000)) == 0);
    REG_PL_WR(BESMDM_REG_FS_IF_DET_PHASE_DFE_ADDR, (REG_PL_RD(BESMDM_REG_FS_IF_DET_PHASE_DFE_ADDR) & ~((uint32_t)0xFFFF0000)) | ((uint32_t)regfsifdetphasedfeother << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_fs_if_det_phase_dfe_hdt_setf(uint16_t regfsifdetphasedfehdt)
{
    ASSERT_ERR((((uint32_t)regfsifdetphasedfehdt << 0) & ~((uint32_t)0x0000FFFF)) == 0);
    REG_PL_WR(BESMDM_REG_FS_IF_DET_PHASE_DFE_ADDR, (REG_PL_RD(BESMDM_REG_FS_IF_DET_PHASE_DFE_ADDR) & ~((uint32_t)0x0000FFFF)) | ((uint32_t)regfsifdetphasedfehdt << 0));
}

/**
 * @brief REG_RX_BASE_PWR_LB_HDT4M_BASE0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr1_lb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr0_lb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE0_ADDR   0xD0350D9C
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_1_lb_hdt_4m_setf(uint16_t regrxbasepwr1lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr1lbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE0_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr1lbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_0_lb_hdt_4m_setf(uint16_t regrxbasepwr0lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr0lbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE0_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr0lbhdt4m << 0));
}

/**
 * @brief REG_RX_BASE_PWR_LB_HDT4M_BASE1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr3_lb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr2_lb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE1_ADDR   0xD0350DA0
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_3_lb_hdt_4m_setf(uint16_t regrxbasepwr3lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr3lbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE1_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr3lbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_2_lb_hdt_4m_setf(uint16_t regrxbasepwr2lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr2lbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE1_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr2lbhdt4m << 0));
}

/**
 * @brief REG_RX_BASE_PWR_LB_HDT4M_BASE2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr5_lb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr4_lb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE2_ADDR   0xD0350DA4
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_5_lb_hdt_4m_setf(uint16_t regrxbasepwr5lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr5lbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE2_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr5lbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_4_lb_hdt_4m_setf(uint16_t regrxbasepwr4lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr4lbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE2_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr4lbhdt4m << 0));
}

/**
 * @brief REG_RX_BASE_PWR_LB_HDT4M_BASE3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr7_lb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr6_lb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE3_ADDR   0xD0350DA8
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_7_lb_hdt_4m_setf(uint16_t regrxbasepwr7lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr7lbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE3_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr7lbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_6_lb_hdt_4m_setf(uint16_t regrxbasepwr6lbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr6lbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR_LB_HDT4M_BASE3_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr6lbhdt4m << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_BASE0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     26   reg_lts_sync_en_real_mode_hdtx2   0
 *     25   reg_clear_buffer_en_hdtx2   0
 *  24:16   reg_rx_base_pwr1_hb   0x0
 *  08:00   reg_rx_base_pwr0_hb   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR   0xD0350D58
__STATIC_FORCEINLINE void besmdm_reg_lts_sync_en_real_mode_hdtx_2_setf(uint8_t regltssyncenrealmodehdtx2)
{
    ASSERT_ERR((((uint32_t)regltssyncenrealmodehdtx2 << 26) & ~((uint32_t)0x04000000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR) & ~((uint32_t)0x04000000)) | ((uint32_t)regltssyncenrealmodehdtx2 << 26));
}

__STATIC_FORCEINLINE void besmdm_reg_clear_buffer_en_hdtx_2_setf(uint8_t regclearbufferenhdtx2)
{
    ASSERT_ERR((((uint32_t)regclearbufferenhdtx2 << 25) & ~((uint32_t)0x02000000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR) & ~((uint32_t)0x02000000)) | ((uint32_t)regclearbufferenhdtx2 << 25));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_1_hb_setf(uint16_t regrxbasepwr1hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr1hb << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr1hb << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_0_hb_setf(uint16_t regrxbasepwr0hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr0hb << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE0_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr0hb << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_BASE1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr3_hb   0x0
 *  08:00   reg_rx_base_pwr2_hb   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_BASE1_ADDR   0xD0350D5C
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_3_hb_setf(uint16_t regrxbasepwr3hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr3hb << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE1_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr3hb << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_2_hb_setf(uint16_t regrxbasepwr2hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr2hb << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE1_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr2hb << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_BASE2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr5_hb   0x0
 *  08:00   reg_rx_base_pwr4_hb   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_BASE2_ADDR   0xD0350D60
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_5_hb_setf(uint16_t regrxbasepwr5hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr5hb << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE2_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr5hb << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_4_hb_setf(uint16_t regrxbasepwr4hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr4hb << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE2_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr4hb << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_BASE3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr7_hb   0x0
 *  08:00   reg_rx_base_pwr6_hb   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_BASE3_ADDR   0xD0350D64
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_7_hb_setf(uint16_t regrxbasepwr7hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr7hb << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE3_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr7hb << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_6_hb_setf(uint16_t regrxbasepwr6hb)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr6hb << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_BASE3_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr6hb << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_HDT4M_BASE0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr1_hb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr0_hb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE0_ADDR   0xD0350D7C
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_1_hb_hdt_4m_setf(uint16_t regrxbasepwr1hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr1hbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE0_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr1hbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_0_hb_hdt_4m_setf(uint16_t regrxbasepwr0hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr0hbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE0_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE0_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr0hbhdt4m << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_HDT4M_BASE1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr3_hb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr2_hb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE1_ADDR   0xD0350D80
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_3_hb_hdt_4m_setf(uint16_t regrxbasepwr3hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr3hbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE1_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr3hbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_2_hb_hdt_4m_setf(uint16_t regrxbasepwr2hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr2hbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE1_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE1_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr2hbhdt4m << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_HDT4M_BASE2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr5_hb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr4_hb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE2_ADDR   0xD0350D84
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_5_hb_hdt_4m_setf(uint16_t regrxbasepwr5hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr5hbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE2_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr5hbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_4_hb_hdt_4m_setf(uint16_t regrxbasepwr4hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr4hbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE2_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE2_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr4hbhdt4m << 0));
}

/**
 * @brief REG_RX_BASE_PWR0_HB_HDT4M_BASE3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rx_base_pwr7_hb_hdt4m   0x0
 *  08:00   reg_rx_base_pwr6_hb_hdt4m   0x0
 * </pre>
 */
#define BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE3_ADDR   0xD0350D88
__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_7_hb_hdt_4m_setf(uint16_t regrxbasepwr7hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr7hbhdt4m << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE3_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrxbasepwr7hbhdt4m << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_rx_base_pwr_6_hb_hdt_4m_setf(uint16_t regrxbasepwr6hbhdt4m)
{
    ASSERT_ERR((((uint32_t)regrxbasepwr6hbhdt4m << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE3_ADDR, (REG_PL_RD(BESMDM_REG_RX_BASE_PWR0_HB_HDT4M_BASE3_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regrxbasepwr6hbhdt4m << 0));
}

/**
 * @brief REG_TX_DC_IQ_COMP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     30   reg_tx_iqimb2_en_if   0
 *     29     reg_tx_iqimb2_en   0
 *     28   reg_tx_iqimb2_en_dr   0
 *  27:14   reg_tx_dccomp2_q_if   0x0
 *  13:00   reg_tx_dccomp2_i_if   0x0
 * </pre>
 */
#define BESMDM_REG_TX_DC_IQ_COMP_ADDR   0xD03506D0
__STATIC_FORCEINLINE void besmdm_reg_tx_iqimb_2_en_if_setf(uint8_t regtxiqimb2enif)
{
    ASSERT_ERR((((uint32_t)regtxiqimb2enif << 30) & ~((uint32_t)0x40000000)) == 0);
    REG_PL_WR(BESMDM_REG_TX_DC_IQ_COMP_ADDR, (REG_PL_RD(BESMDM_REG_TX_DC_IQ_COMP_ADDR) & ~((uint32_t)0x40000000)) | ((uint32_t)regtxiqimb2enif << 30));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqimb_2_en_setf(uint8_t regtxiqimb2en)
{
    ASSERT_ERR((((uint32_t)regtxiqimb2en << 29) & ~((uint32_t)0x20000000)) == 0);
    REG_PL_WR(BESMDM_REG_TX_DC_IQ_COMP_ADDR, (REG_PL_RD(BESMDM_REG_TX_DC_IQ_COMP_ADDR) & ~((uint32_t)0x20000000)) | ((uint32_t)regtxiqimb2en << 29));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_iqimb_2_en_dr_setf(uint8_t regtxiqimb2endr)
{
    ASSERT_ERR((((uint32_t)regtxiqimb2endr << 28) & ~((uint32_t)0x10000000)) == 0);
    REG_PL_WR(BESMDM_REG_TX_DC_IQ_COMP_ADDR, (REG_PL_RD(BESMDM_REG_TX_DC_IQ_COMP_ADDR) & ~((uint32_t)0x10000000)) | ((uint32_t)regtxiqimb2endr << 28));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dccomp_2_q_if_setf(uint16_t regtxdccomp2qif)
{
    ASSERT_ERR((((uint32_t)regtxdccomp2qif << 14) & ~((uint32_t)0x0FFFC000)) == 0);
    REG_PL_WR(BESMDM_REG_TX_DC_IQ_COMP_ADDR, (REG_PL_RD(BESMDM_REG_TX_DC_IQ_COMP_ADDR) & ~((uint32_t)0x0FFFC000)) | ((uint32_t)regtxdccomp2qif << 14));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_dccomp_2_i_if_setf(uint16_t regtxdccomp2iif)
{
    ASSERT_ERR((((uint32_t)regtxdccomp2iif << 0) & ~((uint32_t)0x00003FFF)) == 0);
    REG_PL_WR(BESMDM_REG_TX_DC_IQ_COMP_ADDR, (REG_PL_RD(BESMDM_REG_TX_DC_IQ_COMP_ADDR) & ~((uint32_t)0x00003FFF)) | ((uint32_t)regtxdccomp2iif << 0));
}

/**
 * @brief CS_RXCTRL_PWRUP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00      cs_rxctrl_pwrup   0x0
 * </pre>
 */
#define BESMDM_CS_RXCTRL_PWRUP_ADDR   0xD0351124
__STATIC_FORCEINLINE void besmdm_cs_rxctrl_pwrup_setf(uint8_t csrxctrlpwrup)
{
    ASSERT_ERR((((uint32_t)csrxctrlpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_CS_RXCTRL_PWRUP_ADDR, (REG_PL_RD(BESMDM_CS_RXCTRL_PWRUP_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)csrxctrlpwrup << 0));
}

/**
 * @brief CS_PHY_RXPWRUP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00       cs_phy_rxpwrup   0x0
 * </pre>
 */
#define BESMDM_CS_PHY_RXPWRUP_ADDR   0xD0351078
__STATIC_FORCEINLINE void besmdm_cs_phy_rxpwrup_setf(uint8_t csphyrxpwrup)
{
    ASSERT_ERR((((uint32_t)csphyrxpwrup << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_CS_PHY_RXPWRUP_ADDR, (REG_PL_RD(BESMDM_CS_PHY_RXPWRUP_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)csphyrxpwrup << 0));
}

/**
 * @brief REG_RXRAMPUP_COUNTER_HDT_HDTX2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  16:09   reg_rxrampup_counter_hdt_hdtx2   0x0
 *  08:00   reg_sts_wait_max_hdtx2   0x0
 * </pre>
 */
#define BESMDM_REG_RXRAMPUP_COUNTER_HDT_HDTX2_ADDR   0xD0350DCC
__STATIC_FORCEINLINE void besmdm_reg_rxrampup_counter_hdt_hdtx_2_setf(uint8_t regrxrampupcounterhdthdtx2)
{
    ASSERT_ERR((((uint32_t)regrxrampupcounterhdthdtx2 << 9) & ~((uint32_t)0x0001FE00)) == 0);
    REG_PL_WR(BESMDM_REG_RXRAMPUP_COUNTER_HDT_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RXRAMPUP_COUNTER_HDT_HDTX2_ADDR) & ~((uint32_t)0x0001FE00)) | ((uint32_t)regrxrampupcounterhdthdtx2 << 9));
}

__STATIC_FORCEINLINE void besmdm_reg_sts_wait_max_hdtx_2_setf(uint16_t regstswaitmaxhdtx2)
{
    ASSERT_ERR((((uint32_t)regstswaitmaxhdtx2 << 0) & ~((uint32_t)0x000001FF)) == 0);
    REG_PL_WR(BESMDM_REG_RXRAMPUP_COUNTER_HDT_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RXRAMPUP_COUNTER_HDT_HDTX2_ADDR) & ~((uint32_t)0x000001FF)) | ((uint32_t)regstswaitmaxhdtx2 << 0));
}

/**
 * @brief REG_RSSI_CLK_CNT_MAX_HDTX2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  24:16   reg_rssi_clk_cnt_max_hdtx2   0x0
 *  15:00      reg_ev_sf_16qam   0x0
 * </pre>
 */
#define BESMDM_REG_RSSI_CLK_CNT_MAX_HDTX2_ADDR   0xD0350C4C
__STATIC_FORCEINLINE void besmdm_reg_rssi_clk_cnt_max_hdtx2_pack(uint16_t regrssiclkcntmaxhdtx2, uint16_t regevsf16qam)
{
    ASSERT_ERR((((uint32_t)regrssiclkcntmaxhdtx2 << 16) & ~((uint32_t)0x01FF0000)) == 0);
    ASSERT_ERR((((uint32_t)regevsf16qam << 0) & ~((uint32_t)0x0000FFFF)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_CLK_CNT_MAX_HDTX2_ADDR,  ((uint32_t)regrssiclkcntmaxhdtx2 << 16) | ((uint32_t)regevsf16qam << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_rssi_clk_cnt_max_hdtx_2_setf(uint16_t regrssiclkcntmaxhdtx2)
{
    ASSERT_ERR((((uint32_t)regrssiclkcntmaxhdtx2 << 16) & ~((uint32_t)0x01FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_CLK_CNT_MAX_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RSSI_CLK_CNT_MAX_HDTX2_ADDR) & ~((uint32_t)0x01FF0000)) | ((uint32_t)regrssiclkcntmaxhdtx2 << 16));
}

__STATIC_FORCEINLINE void besmdm_reg_ev_sf__16qam_setf(uint16_t regevsf16qam)
{
    ASSERT_ERR((((uint32_t)regevsf16qam << 0) & ~((uint32_t)0x0000FFFF)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_CLK_CNT_MAX_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RSSI_CLK_CNT_MAX_HDTX2_ADDR) & ~((uint32_t)0x0000FFFF)) | ((uint32_t)regevsf16qam << 0));
}

/**
 * @brief REG_TX_STARTUPDEL_HDT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:15   reg_oversampling_1m_hdt   0x0
 *  14:07   reg_tx_startupdel_hdt   0x0
 *  06:03   reg_before_txstart_hdt   0x0
 *     02   reg_tx_hdt_core_gclk   0
 *     01   reg_tx_hdt_dfe_gclk   0
 *     00   reg_force_gclk_hdt   0
 * </pre>
 */
#define BESMDM_REG_TX_STARTUPDEL_HDT_ADDR   0xD0350C5C

__STATIC_FORCEINLINE void besmdm_reg_tx_startupdel_hdt_pack(uint8_t regoversampling1mhdt, uint8_t regtxstartupdelhdt, uint8_t regbeforetxstarthdt, uint8_t regtxhdtcoregclk, uint8_t regtxhdtdfegclk, uint8_t regforcegclkhdt)
{
    ASSERT_ERR((((uint32_t)regoversampling1mhdt << 15) & ~((uint32_t)0x000F8000)) == 0);
    ASSERT_ERR((((uint32_t)regtxstartupdelhdt << 7) & ~((uint32_t)0x00007F80)) == 0);
    ASSERT_ERR((((uint32_t)regbeforetxstarthdt << 3) & ~((uint32_t)0x00000078)) == 0);
    ASSERT_ERR((((uint32_t)regtxhdtcoregclk << 2) & ~((uint32_t)0x00000004)) == 0);
    ASSERT_ERR((((uint32_t)regtxhdtdfegclk << 1) & ~((uint32_t)0x00000002)) == 0);
    ASSERT_ERR((((uint32_t)regforcegclkhdt << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR,  ((uint32_t)regoversampling1mhdt << 15) | ((uint32_t)regtxstartupdelhdt << 7) | ((uint32_t)regbeforetxstarthdt << 3) | ((uint32_t)regtxhdtcoregclk << 2) | ((uint32_t)regtxhdtdfegclk << 1) | ((uint32_t)regforcegclkhdt << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_oversampling__1m_hdt_setf(uint8_t regoversampling1mhdt)
{
    ASSERT_ERR((((uint32_t)regoversampling1mhdt << 15) & ~((uint32_t)0x000F8000)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR) & ~((uint32_t)0x000F8000)) | ((uint32_t)regoversampling1mhdt << 15));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_startupdel_hdt_setf(uint8_t regtxstartupdelhdt)
{
    ASSERT_ERR((((uint32_t)regtxstartupdelhdt << 7) & ~((uint32_t)0x00007F80)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR) & ~((uint32_t)0x00007F80)) | ((uint32_t)regtxstartupdelhdt << 7));
}

__STATIC_FORCEINLINE void besmdm_reg_before_txstart_hdt_setf(uint8_t regbeforetxstarthdt)
{
    ASSERT_ERR((((uint32_t)regbeforetxstarthdt << 3) & ~((uint32_t)0x00000078)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR) & ~((uint32_t)0x00000078)) | ((uint32_t)regbeforetxstarthdt << 3));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_hdt_core_gclk_setf(uint8_t regtxhdtcoregclk)
{
    ASSERT_ERR((((uint32_t)regtxhdtcoregclk << 2) & ~((uint32_t)0x00000004)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR) & ~((uint32_t)0x00000004)) | ((uint32_t)regtxhdtcoregclk << 2));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_hdt_dfe_gclk_setf(uint8_t regtxhdtdfegclk)
{
    ASSERT_ERR((((uint32_t)regtxhdtdfegclk << 1) & ~((uint32_t)0x00000002)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR) & ~((uint32_t)0x00000002)) | ((uint32_t)regtxhdtdfegclk << 1));
}

__STATIC_FORCEINLINE void besmdm_reg_force_gclk_hdt_setf(uint8_t regforcegclkhdt)
{
    ASSERT_ERR((((uint32_t)regforcegclkhdt << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_ADDR) & ~((uint32_t)0x00000001)) | ((uint32_t)regforcegclkhdt << 0));
}

/**
 * @brief REG_HDT_TX_GAIN_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  10:01   reg_hdt_tx_gain_scale   0x0
 *     00   reg_hdt_tx_gain_en   0
 * </pre>
 */
#define BESMDM_REG_HDT_TX_GAIN_EN_ADDR   0xD0350CDC
__STATIC_FORCEINLINE void besmdm_reg_hdt_tx_gain_en_pack(uint16_t reghdttxgainscale, uint8_t reghdttxgainen)
{
    ASSERT_ERR((((uint32_t)reghdttxgainscale << 1) & ~((uint32_t)0x000007FE)) == 0);
    ASSERT_ERR((((uint32_t)reghdttxgainen << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_TX_GAIN_EN_ADDR,  ((uint32_t)reghdttxgainscale << 1) | ((uint32_t)reghdttxgainen << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_hdt_tx_gain_scale_setf(uint16_t reghdttxgainscale)
{
    ASSERT_ERR((((uint32_t)reghdttxgainscale << 1) & ~((uint32_t)0x000007FE)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_TX_GAIN_EN_ADDR, (REG_PL_RD(BESMDM_REG_HDT_TX_GAIN_EN_ADDR) & ~((uint32_t)0x000007FE)) | ((uint32_t)reghdttxgainscale << 1));
}

__STATIC_FORCEINLINE void besmdm_reg_hdt_tx_gain_en_setf(uint8_t reghdttxgainen)
{
    ASSERT_ERR((((uint32_t)reghdttxgainen << 0) & ~((uint32_t)0x00000001)) == 0);
    REG_PL_WR(BESMDM_REG_HDT_TX_GAIN_EN_ADDR, (REG_PL_RD(BESMDM_REG_HDT_TX_GAIN_EN_ADDR) & ~((uint32_t)0x00000001)) | ((uint32_t)reghdttxgainen << 0));
}

/**
 * @brief REG_TX_STARTUPDEL_HDT_4M register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  27:20   reg_tx_startupdel_hdt_4m   0x0
 *  19:00   reg_sw_thr01_hdtx2   0x0
 * </pre>
 */
#define BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR   0xD0350DC4
__STATIC_FORCEINLINE void besmdm_reg_tx_startupdel_hdt_4m_pack(uint8_t regtxstartupdelhdt4m, uint32_t regswthr01hdtx2)
{
    ASSERT_ERR((((uint32_t)regtxstartupdelhdt4m << 20) & ~((uint32_t)0x0FF00000)) == 0);
    ASSERT_ERR((((uint32_t)regswthr01hdtx2 << 0) & ~((uint32_t)0x000FFFFF)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR,  ((uint32_t)regtxstartupdelhdt4m << 20) | ((uint32_t)regswthr01hdtx2 << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_tx_startupdel_hdt_4m_unpack(uint8_t* regtxstartupdelhdt4m, uint32_t* regswthr01hdtx2)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR);

    *regtxstartupdelhdt4m = (localVal & ((uint32_t)0x0FF00000)) >> 20;
    *regswthr01hdtx2 = (localVal & ((uint32_t)0x000FFFFF)) >> 0;
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_tx_startupdel_hdt__4m_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR);
    return ((localVal & ((uint32_t)0x0FF00000)) >> 20);
}

__STATIC_FORCEINLINE void besmdm_reg_tx_startupdel_hdt__4m_setf(uint8_t regtxstartupdelhdt4m)
{
    ASSERT_ERR((((uint32_t)regtxstartupdelhdt4m << 20) & ~((uint32_t)0x0FF00000)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR) & ~((uint32_t)0x0FF00000)) | ((uint32_t)regtxstartupdelhdt4m << 20));
}

__STATIC_FORCEINLINE uint32_t besmdm_reg_sw_thr_01_hdtx_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR);
    return ((localVal & ((uint32_t)0x000FFFFF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_sw_thr_01_hdtx_2_setf(uint32_t regswthr01hdtx2)
{
    ASSERT_ERR((((uint32_t)regswthr01hdtx2 << 0) & ~((uint32_t)0x000FFFFF)) == 0);
    REG_PL_WR(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR, (REG_PL_RD(BESMDM_REG_TX_STARTUPDEL_HDT_4M_ADDR) & ~((uint32_t)0x000FFFFF)) | ((uint32_t)regswthr01hdtx2 << 0));
}

/**
 * @brief REG_HDT_IFS_ADJUST register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:16          IFS_ADJUST3   0x0
 *  15:08          IFS_ADJUST2   0x0
 *  07:00          IFS_ADJUST1   0x0
 * </pre>
 */
#define BES_REG_HDT_IFS_ADJUST_ADDR   0xD02215E4

__STATIC_FORCEINLINE void bes_reg_hdt_ifs_adjust_pack(uint8_t ifsadjust3, uint8_t ifsadjust2, uint8_t ifsadjust1)
{
    ASSERT_ERR((((uint32_t)ifsadjust3 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)ifsadjust2 << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)ifsadjust1 << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BES_REG_HDT_IFS_ADJUST_ADDR,  ((uint32_t)ifsadjust3 << 16) | ((uint32_t)ifsadjust2 << 8) | ((uint32_t)ifsadjust1 << 0));
}

__STATIC_FORCEINLINE void bes_reg_hdt_ifs_adjust_unpack(uint8_t* ifsadjust3, uint8_t* ifsadjust2, uint8_t* ifsadjust1)
{
    uint32_t localVal = REG_PL_RD(BES_REG_HDT_IFS_ADJUST_ADDR);

    *ifsadjust3 = (localVal & ((uint32_t)0x00FF0000)) >> 16;
    *ifsadjust2 = (localVal & ((uint32_t)0x0000FF00)) >> 8;
    *ifsadjust1 = (localVal & ((uint32_t)0x000000FF)) >> 0;
}

/**
 * @brief REG_REF_POWER_16QAM register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  28:27     reg_dgc_bw_hdtx2   0x0
 *  26:19     reg_dgc_skip_num   0x0
 *  18:00   reg_ref_power_16qam   0x0
 * </pre>
 */
#define BESMDM_REG_REF_POWER_16QAM_ADDR   0xD0350C38
__STATIC_FORCEINLINE void besmdm_reg_ref_power_16qam_pack(uint8_t regdgcbwhdtx2, uint8_t regdgcskipnum, uint32_t regrefpower16qam)
{
    ASSERT_ERR((((uint32_t)regdgcbwhdtx2 << 27) & ~((uint32_t)0x18000000)) == 0);
    ASSERT_ERR((((uint32_t)regdgcskipnum << 19) & ~((uint32_t)0x07F80000)) == 0);
    ASSERT_ERR((((uint32_t)regrefpower16qam << 0) & ~((uint32_t)0x0007FFFF)) == 0);
    REG_PL_WR(BESMDM_REG_REF_POWER_16QAM_ADDR,  ((uint32_t)regdgcbwhdtx2 << 27) | ((uint32_t)regdgcskipnum << 19) | ((uint32_t)regrefpower16qam << 0));
}

__STATIC_FORCEINLINE void besmdm_reg_dgc_bw_hdtx_2_setf(uint8_t regdgcbwhdtx2)
{
    ASSERT_ERR((((uint32_t)regdgcbwhdtx2 << 27) & ~((uint32_t)0x18000000)) == 0);
    REG_PL_WR(BESMDM_REG_REF_POWER_16QAM_ADDR, (REG_PL_RD(BESMDM_REG_REF_POWER_16QAM_ADDR) & ~((uint32_t)0x18000000)) | ((uint32_t)regdgcbwhdtx2 << 27));
}

__STATIC_FORCEINLINE void besmdm_reg_dgc_skip_num_setf(uint8_t regdgcskipnum)
{
    ASSERT_ERR((((uint32_t)regdgcskipnum << 19) & ~((uint32_t)0x07F80000)) == 0);
    REG_PL_WR(BESMDM_REG_REF_POWER_16QAM_ADDR, (REG_PL_RD(BESMDM_REG_REF_POWER_16QAM_ADDR) & ~((uint32_t)0x07F80000)) | ((uint32_t)regdgcskipnum << 19));
}

__STATIC_FORCEINLINE void besmdm_reg_ref_power_16qam_setf(uint32_t regrefpower16qam)
{
    ASSERT_ERR((((uint32_t)regrefpower16qam << 0) & ~((uint32_t)0x0007FFFF)) == 0);
    REG_PL_WR(BESMDM_REG_REF_POWER_16QAM_ADDR, (REG_PL_RD(BESMDM_REG_REF_POWER_16QAM_ADDR) & ~((uint32_t)0x0007FFFF)) | ((uint32_t)regrefpower16qam << 0));
}

/**
 * @brief REG_RSSI_ACQ_HDTX2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24   reg_rssi_window_rst_delay_hdtx2   0x0
 *  23:16   reg_rssi_acq_dly_hdtx2   0x0
 *  15:08   reg_rssi_acq_min_hdtx2   0x0
 *  07:00   reg_rssi_acq_thr_hdtx2   0x0
 * </pre>
 */
#define BESMDM_REG_RSSI_ACQ_HDTX2_ADDR   0xD0350DD0
__STATIC_FORCEINLINE void besmdm_reg_rssi_acq_hdtx2_pack(uint8_t regrssiwindowrstdelayhdtx2, uint8_t regrssiacqdlyhdtx2, uint8_t regrssiacqminhdtx2, uint8_t regrssiacqthrhdtx2)
{
    ASSERT_ERR((((uint32_t)regrssiwindowrstdelayhdtx2 << 24) & ~((uint32_t)0xFF000000)) == 0);
    ASSERT_ERR((((uint32_t)regrssiacqdlyhdtx2 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    ASSERT_ERR((((uint32_t)regrssiacqminhdtx2 << 8) & ~((uint32_t)0x0000FF00)) == 0);
    ASSERT_ERR((((uint32_t)regrssiacqthrhdtx2 << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR,  ((uint32_t)regrssiwindowrstdelayhdtx2 << 24) | ((uint32_t)regrssiacqdlyhdtx2 << 16) | ((uint32_t)regrssiacqminhdtx2 << 8) | ((uint32_t)regrssiacqthrhdtx2 << 0));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_rssi_window_rst_delay_hdtx_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR);
    return ((localVal & ((uint32_t)0xFF000000)) >> 24);
}

__STATIC_FORCEINLINE void besmdm_reg_rssi_window_rst_delay_hdtx_2_setf(uint8_t regrssiwindowrstdelayhdtx2)
{
    ASSERT_ERR((((uint32_t)regrssiwindowrstdelayhdtx2 << 24) & ~((uint32_t)0xFF000000)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR) & ~((uint32_t)0xFF000000)) | ((uint32_t)regrssiwindowrstdelayhdtx2 << 24));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_rssi_acq_dly_hdtx_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR);
    return ((localVal & ((uint32_t)0x00FF0000)) >> 16);
}

__STATIC_FORCEINLINE void besmdm_reg_rssi_acq_dly_hdtx_2_setf(uint8_t regrssiacqdlyhdtx2)
{
    ASSERT_ERR((((uint32_t)regrssiacqdlyhdtx2 << 16) & ~((uint32_t)0x00FF0000)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR) & ~((uint32_t)0x00FF0000)) | ((uint32_t)regrssiacqdlyhdtx2 << 16));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_rssi_acq_min_hdtx_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR);
    return ((localVal & ((uint32_t)0x0000FF00)) >> 8);
}

__STATIC_FORCEINLINE void besmdm_reg_rssi_acq_min_hdtx_2_setf(uint8_t regrssiacqminhdtx2)
{
    ASSERT_ERR((((uint32_t)regrssiacqminhdtx2 << 8) & ~((uint32_t)0x0000FF00)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR) & ~((uint32_t)0x0000FF00)) | ((uint32_t)regrssiacqminhdtx2 << 8));
}

__STATIC_FORCEINLINE uint8_t besmdm_reg_rssi_acq_thr_hdtx_2_getf(void)
{
    uint32_t localVal = REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR);
    return ((localVal & ((uint32_t)0x000000FF)) >> 0);
}

__STATIC_FORCEINLINE void besmdm_reg_rssi_acq_thr_hdtx_2_setf(uint8_t regrssiacqthrhdtx2)
{
    ASSERT_ERR((((uint32_t)regrssiacqthrhdtx2 << 0) & ~((uint32_t)0x000000FF)) == 0);
    REG_PL_WR(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR, (REG_PL_RD(BESMDM_REG_RSSI_ACQ_HDTX2_ADDR) & ~((uint32_t)0x000000FF)) | ((uint32_t)regrssiacqthrhdtx2 << 0));
}
