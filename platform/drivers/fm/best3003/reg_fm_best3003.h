#ifndef _REG_FM_BEST3003_H_
#define _REG_FM_BEST3003_H_

// REG_01
#define REG_FM_LNA_BIAS_RESN_SHIFT          0
#define REG_FM_LNA_BIAS_RESN_MASK           (0xF << REG_FM_LNA_BIAS_RESN_SHIFT)
#define REG_FM_LNA_BIAS_RESN(n)             BITFIELD_VAL(REG_FM_LNA_BIAS_RESN, n)
#define REG_FM_LNA_BIAS_RESP_SHIFT          4
#define REG_FM_LNA_BIAS_RESP_MASK           (0xF << REG_FM_LNA_BIAS_RESP_SHIFT)
#define REG_FM_LNA_BIAS_RESP(n)             BITFIELD_VAL(REG_FM_LNA_BIAS_RESP, n)
#define REG_FM_LNA_IC1_SHIFT                8
#define REG_FM_LNA_IC1_MASK                 (0xF << REG_FM_LNA_IC1_SHIFT)
#define REG_FM_LNA_IC1(n)                   BITFIELD_VAL(REG_FM_LNA_IC1, n)
#define REG_FM_LNA_IC2_SHIFT                12
#define REG_FM_LNA_IC2_MASK                 (0x7 << REG_FM_LNA_IC2_SHIFT)
#define REG_FM_LNA_IC2(n)                   BITFIELD_VAL(REG_FM_LNA_IC2, n)

// REG_02
#define REG_FM_LNA_LDO1_SHIFT               0
#define REG_FM_LNA_LDO1_MASK                (0x7 << REG_FM_LNA_LDO1_SHIFT)
#define REG_FM_LNA_LDO1(n)                  BITFIELD_VAL(REG_FM_LNA_LDO1, n)
#define REG_FM_LNA_LDO2_SHIFT               3
#define REG_FM_LNA_LDO2_MASK                (0x7 << REG_FM_LNA_LDO2_SHIFT)
#define REG_FM_LNA_LDO2(n)                  BITFIELD_VAL(REG_FM_LNA_LDO2, n)
#define REG_FM_LNA_VREF_SHIFT               6
#define REG_FM_LNA_VREF_MASK                (0x7 << REG_FM_LNA_VREF_SHIFT)
#define REG_FM_LNA_VREF(n)                  BITFIELD_VAL(REG_FM_LNA_VREF, n)
#define REG_FM_MIXER_RC_SHIFT               9
#define REG_FM_MIXER_RC_MASK                (0x7 << REG_FM_MIXER_RC_SHIFT)
#define REG_FM_MIXER_RC(n)                  BITFIELD_VAL(REG_FM_MIXER_RC, n)

// REG_03
#define REG_FM_MIXER_BIAS_SHIFT             0
#define REG_FM_MIXER_BIAS_MASK              (0xF << REG_FM_MIXER_BIAS_SHIFT)
#define REG_FM_MIXER_BIAS(n)                BITFIELD_VAL(REG_FM_MIXER_BIAS, n)
#define REG_RXBB_CORNER_SEL_SHIFT           4
#define REG_RXBB_CORNER_SEL_MASK            (0xFF << REG_RXBB_CORNER_SEL_SHIFT)
#define REG_RXBB_CORNER_SEL(n)              BITFIELD_VAL(REG_RXBB_CORNER_SEL, n)
#define REG_I2V_SEL_MODE_SHIFT              12
#define REG_I2V_SEL_MODE_MASK               (0xF << REG_I2V_SEL_MODE_SHIFT)
#define REG_I2V_SEL_MODE(n)                 BITFIELD_VAL(REG_I2V_SEL_MODE, n)

// REG_04
#define REG_RXBB_CPLX_DIR_SHIFT             0
#define REG_RXBB_CPLX_DIR_MASK              (0x7 << REG_RXBB_CPLX_DIR_SHIFT)
#define REG_RXBB_CPLX_DIR(n)                BITFIELD_VAL(REG_RXBB_CPLX_DIR, n)
#define REG_RXBB_DCCAL_EN_FLT               (1 << 3)
#define REG_RXBB_DCCAL_EN_I2V               (1 << 4)
#define REG_RXBB_DCCAL_FLT_RANGE_SHIFT      5
#define REG_RXBB_DCCAL_FLT_RANGE_MASK       (0x3 << REG_RXBB_DCCAL_FLT_RANGE_SHIFT)
#define REG_RXBB_DCCAL_FLT_RANGE(n)         BITFIELD_VAL(REG_RXBB_DCCAL_FLT_RANGE, n)
#define REG_RXBB_DCCAL_I2V_RANGE_SHIFT      7
#define REG_RXBB_DCCAL_I2V_RANGE_MASK       (0x3 << REG_RXBB_DCCAL_I2V_RANGE_SHIFT)
#define REG_RXBB_DCCAL_I2V_RANGE(n)         BITFIELD_VAL(REG_RXBB_DCCAL_I2V_RANGE, n)
#define REG_RXBB_DCCAL_PU_FLT_IDAC          (1 << 9)
#define REG_RXBB_DCCAL_PU_I2V_IDAC          (1 << 10)
#define REG_RXBB_EN_TST_SHIFT               11
#define REG_RXBB_EN_TST_MASK                (0x3 << REG_RXBB_EN_TST_SHIFT)
#define REG_RXBB_EN_TST(n)                  BITFIELD_VAL(REG_RXBB_EN_TST, n)
#define REG_RXBB_FLT_BW_SEL_SHIFT           13
#define REG_RXBB_FLT_BW_SEL_MASK            (0x7 << REG_RXBB_FLT_BW_SEL_SHIFT)
#define REG_RXBB_FLT_BW_SEL(n)              BITFIELD_VAL(REG_RXBB_FLT_BW_SEL, n)

// REG_05
#define REG_RXBB_FLT_IF_SEL_SHIFT           0
#define REG_RXBB_FLT_IF_SEL_MASK            (0x3 << REG_RXBB_FLT_IF_SEL_SHIFT)
#define REG_RXBB_FLT_IF_SEL(n)              BITFIELD_VAL(REG_RXBB_FLT_IF_SEL, n)
#define REG_RXBB_I2V_IF_SEL_SHIFT           2
#define REG_RXBB_I2V_IF_SEL_MASK            (0x3 << REG_RXBB_I2V_IF_SEL_SHIFT)
#define REG_RXBB_I2V_IF_SEL(n)              BITFIELD_VAL(REG_RXBB_I2V_IF_SEL, n)
#define REG_RXBB_SEL_ADC_BIAS_SHIFT         4
#define REG_RXBB_SEL_ADC_BIAS_MASK          (0x3 << REG_RXBB_SEL_ADC_BIAS_SHIFT)
#define REG_RXBB_SEL_ADC_BIAS(n)            BITFIELD_VAL(REG_RXBB_SEL_ADC_BIAS, n)
#define REG_RXBB_SEL_FLT_BIAS_SHIFT         6
#define REG_RXBB_SEL_FLT_BIAS_MASK          (0x3 << REG_RXBB_SEL_FLT_BIAS_SHIFT)
#define REG_RXBB_SEL_FLT_BIAS(n)            BITFIELD_VAL(REG_RXBB_SEL_FLT_BIAS, n)
#define REG_RXBB_SEL_VREF_0V75_SHIFT        8
#define REG_RXBB_SEL_VREF_0V75_MASK         (0x7 << REG_RXBB_SEL_VREF_0V75_SHIFT)
#define REG_RXBB_SEL_VREF_0V75(n)           BITFIELD_VAL(REG_RXBB_SEL_VREF_0V75, n)
#define REG_RXBB_TX_CAL_ENABLE              (1 << 11)
#define REG_ADC_CLK_SEL                     (1 << 12)
#define REG_ADC_EN_DWA                      (1 << 13)
#define REG_ADC_EN_TEST                     (1 << 14)
#define REG_RXBB_REBOOT_ENB                 (1 << 15)

// REG_06
#define REG_ADC_SEL_CORNER_SHIFT            0
#define REG_ADC_SEL_CORNER_MASK             (0x3F << REG_ADC_SEL_CORNER_SHIFT)
#define REG_ADC_SEL_CORNER(n)               BITFIELD_VAL(REG_ADC_SEL_CORNER, n)
#define REG_VCO_KVCO_SHIFT                  6
#define REG_VCO_KVCO_MASK                   (0x7 << REG_VCO_KVCO_SHIFT)
#define REG_VCO_KVCO(n)                     BITFIELD_VAL(REG_VCO_KVCO, n)

// REG_07
#define REG_ADC_SEL_CPLX_DIR_SHIFT          1
#define REG_ADC_SEL_CPLX_DIR_MASK           (0x7 << REG_ADC_SEL_CPLX_DIR_SHIFT)
#define REG_ADC_SEL_CPLX_DIR(n)             BITFIELD_VAL(REG_ADC_SEL_CPLX_DIR, n)
#define REG_ADC_SEL_CPLX_RES_SHIFT          4
#define REG_ADC_SEL_CPLX_RES_MASK           (0x3 << REG_ADC_SEL_CPLX_RES_SHIFT)
#define REG_ADC_SEL_CPLX_RES(n)             BITFIELD_VAL(REG_ADC_SEL_CPLX_RES, n)
#define REG_ADC_SEL_DVDDRC_SHIFT            6
#define REG_ADC_SEL_DVDDRC_MASK             (0x3 << REG_ADC_SEL_DVDDRC_SHIFT)
#define REG_ADC_SEL_DVDDRC(n)               BITFIELD_VAL(REG_ADC_SEL_DVDDRC, n)
#define REG_ADC_SEL_NTCH_SHIFT              8
#define REG_ADC_SEL_NTCH_MASK               (0x3 << REG_ADC_SEL_NTCH_SHIFT)
#define REG_ADC_SEL_NTCH(n)                 BITFIELD_VAL(REG_ADC_SEL_NTCH, n)
#define REG_ADC_SEL_VGATE_SHIFT             10
#define REG_ADC_SEL_VGATE_MASK              (0x3 << REG_ADC_SEL_VGATE_SHIFT)
#define REG_ADC_SEL_VGATE(n)                BITFIELD_VAL(REG_ADC_SEL_VGATE, n)
#define REG_ADC_SEL_VREF_SHIFT              12
#define REG_ADC_SEL_VREF_MASK               (0x3 << REG_ADC_SEL_VREF_SHIFT)
#define REG_ADC_SEL_VREF(n)                 BITFIELD_VAL(REG_ADC_SEL_VREF, n)
#define REG_VCO_CS_FLT_SHIFT                14
#define REG_VCO_CS_FLT_MASK                 (0x3 << REG_VCO_CS_FLT_SHIFT)
#define REG_VCO_CS_FLT(n)                   BITFIELD_VAL(REG_VCO_CS_FLT, n)

// REG_08
#define REG_VCO_BUF1_VRES_INT_SHIFT         0
#define REG_VCO_BUF1_VRES_INT_MASK          (0xF << REG_VCO_BUF1_VRES_INT_SHIFT)
#define REG_VCO_BUF1_VRES_INT(n)            BITFIELD_VAL(REG_VCO_BUF1_VRES_INT, n)
#define REG_VCO_DIV2_VB_SHIFT               4
#define REG_VCO_DIV2_VB_MASK                (0x7 << REG_VCO_DIV2_VB_SHIFT)
#define REG_VCO_DIV2_VB(n)                  BITFIELD_VAL(REG_VCO_DIV2_VB, n)
#define REG_VCO_DIV2_VRES_SHIFT             7
#define REG_VCO_DIV2_VRES_MASK              (0xF << REG_VCO_DIV2_VRES_SHIFT)
#define REG_VCO_DIV2_VRES(n)                BITFIELD_VAL(REG_VCO_DIV2_VRES, n)
#define REG_VCO_IBIAS_TEMP_SHIFT            11
#define REG_VCO_IBIAS_TEMP_MASK             (0x7 << REG_VCO_IBIAS_TEMP_SHIFT)
#define REG_VCO_IBIAS_TEMP(n)               BITFIELD_VAL(REG_VCO_IBIAS_TEMP, n)

// REG_09
#define REG_VCO_IBIAS_LP_INT                (1 << 0)
#define REG_VCO_ICTRL_SHIFT                 1
#define REG_VCO_ICTRL_MASK                  (0xF << REG_VCO_ICTRL_SHIFT)
#define REG_VCO_ICTRL(n)                    BITFIELD_VAL(REG_VCO_ICTRL, n)
#define REG_VCO_LDO_PSR_ADJ_SHIFT           5
#define REG_VCO_LDO_PSR_ADJ_MASK            (0xF << REG_VCO_LDO_PSR_ADJ_SHIFT)
#define REG_VCO_LDO_PSR_ADJ(n)              BITFIELD_VAL(REG_VCO_LDO_PSR_ADJ, n)
#define REG_VCO_LDO_VCTRL_SHIFT             9
#define REG_VCO_LDO_VCTRL_MASK              (0x7 << REG_VCO_LDO_VCTRL_SHIFT)
#define REG_VCO_LDO_VCTRL(n)                BITFIELD_VAL(REG_VCO_LDO_VCTRL, n)
#define REG_VCO_RFLT_BIT_INT_SHIFT          12
#define REG_VCO_RFLT_BIT_INT_MASK           (0x7 << REG_VCO_RFLT_BIT_INT_SHIFT)
#define REG_VCO_RFLT_BIT_INT(n)             BITFIELD_VAL(REG_VCO_RFLT_BIT_INT, n)

// REG_0A
#define REG_VCO_VBN_BIAS_SHIFT              0
#define REG_VCO_VBN_BIAS_MASK               (0x7 << REG_VCO_VBN_BIAS_SHIFT)
#define REG_VCO_VBN_BIAS(n)                 BITFIELD_VAL(REG_VCO_VBN_BIAS, n)
#define REG_VCO_VRAC_BIAS_SHIFT             3
#define REG_VCO_VRAC_BIAS_MASK              (0x7 << REG_VCO_VRAC_BIAS_SHIFT)
#define REG_VCO_VRAC_BIAS(n)                BITFIELD_VAL(REG_VCO_VRAC_BIAS, n)
#define REG_VCO_FMLO_DIVRC_SHIFT            6
#define REG_VCO_FMLO_DIVRC_MASK             (0xF << REG_VCO_FMLO_DIVRC_SHIFT)
#define REG_VCO_FMLO_DIVRC(n)               BITFIELD_VAL(REG_VCO_FMLO_DIVRC, n)
#define REG_VCO_FMLO_ADCCLK_RC_SHIFT        10
#define REG_VCO_FMLO_ADCCLK_RC_MASK         (0xF << REG_VCO_FMLO_ADCCLK_RC_SHIFT)
#define REG_VCO_FMLO_ADCCLK_RC(n)           BITFIELD_VAL(REG_VCO_FMLO_ADCCLK_RC, n)

// REG_0B
#define REG_BG_BYPASS                       (1 << 6)
#define REG_BG_IBIAS_SHIFT                  7
#define REG_BG_IBIAS_MASK                   (0x7 << REG_BG_IBIAS_SHIFT)
#define REG_BG_IBIAS(n)                     BITFIELD_VAL(REG_BG_IBIAS, n)
#define REG_BG_LDO_VOUT_SHIFT               10
#define REG_BG_LDO_VOUT_MASK                (0x3 << REG_BG_LDO_VOUT_SHIFT)
#define REG_BG_LDO_VOUT(n)                  BITFIELD_VAL(REG_BG_LDO_VOUT, n)
#define REG_BG_TEMP_SHIFT                   12
#define REG_BG_TEMP_MASK                    (0x7 << REG_BG_TEMP_SHIFT)
#define REG_BG_TEMP(n)                      BITFIELD_VAL(REG_BG_TEMP, n)
#define REG_PU_ABB_RC_OSC                   (1 << 15)

// REG_0C
#define REG_I2V_DC_CAL_EN                   (1 << 0)
#define REG_I2V_DC_CAL_POLARITY             (1 << 1)
#define REG_I2V_DC_CAL_INIT_DELAY_SHIFT     2
#define REG_I2V_DC_CAL_INIT_DELAY_MASK      (0x3 << REG_I2V_DC_CAL_INIT_DELAY_SHIFT)
#define REG_I2V_DC_CAL_INIT_DELAY(n)        BITFIELD_VAL(REG_I2V_DC_CAL_INIT_DELAY, n)
#define REG_I2V_DC_CAL_WAIT_SHIFT           4
#define REG_I2V_DC_CAL_WAIT_MASK            (0xF << REG_I2V_DC_CAL_WAIT_SHIFT)
#define REG_I2V_DC_CAL_WAIT(n)              BITFIELD_VAL(REG_I2V_DC_CAL_WAIT, n)
#define REG_I2V_DC_CAL_IQ_SWAP              (1 << 8)
#define REG_AGC_MODE                        (1 << 9)
#define REG_BT_I2V_DC_I_DR                  (1 << 10)
#define REG_BT_I2V_DC_Q_DR                  (1 << 11)
#define REG_BT_I2V_DCCAL_READY_DR           (1 << 12)
#define REG_BT_I2V_DCCAL_READY              (1 << 13)

// REG_0D
#define REG_BT_I2V_DC_I_0_SHIFT             0
#define REG_BT_I2V_DC_I_0_MASK              (0x3F << REG_BT_I2V_DC_I_0_SHIFT)
#define REG_BT_I2V_DC_I_0(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_0, n)
#define REG_BT_I2V_DC_Q_0_SHIFT             6
#define REG_BT_I2V_DC_Q_0_MASK              (0x3F << REG_BT_I2V_DC_Q_0_SHIFT)
#define REG_BT_I2V_DC_Q_0(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_0, n)

// REG_0E
#define REG_BT_I2V_DC_I_1_SHIFT             0
#define REG_BT_I2V_DC_I_1_MASK              (0x3F << REG_BT_I2V_DC_I_1_SHIFT)
#define REG_BT_I2V_DC_I_1(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_1, n)
#define REG_BT_I2V_DC_Q_1_SHIFT             6
#define REG_BT_I2V_DC_Q_1_MASK              (0x3F << REG_BT_I2V_DC_Q_1_SHIFT)
#define REG_BT_I2V_DC_Q_1(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_1, n)

// REG_0F
#define REG_BT_I2V_DC_I_2_SHIFT             0
#define REG_BT_I2V_DC_I_2_MASK              (0x3F << REG_BT_I2V_DC_I_2_SHIFT)
#define REG_BT_I2V_DC_I_2(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_2, n)
#define REG_BT_I2V_DC_Q_2_SHIFT             6
#define REG_BT_I2V_DC_Q_2_MASK              (0x3F << REG_BT_I2V_DC_Q_2_SHIFT)
#define REG_BT_I2V_DC_Q_2(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_2, n)

// REG_11
#define REG_BT_I2V_DC_I_3_SHIFT             0
#define REG_BT_I2V_DC_I_3_MASK              (0x3F << REG_BT_I2V_DC_I_3_SHIFT)
#define REG_BT_I2V_DC_I_3(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_3, n)
#define REG_BT_I2V_DC_Q_3_SHIFT             6
#define REG_BT_I2V_DC_Q_3_MASK              (0x3F << REG_BT_I2V_DC_Q_3_SHIFT)
#define REG_BT_I2V_DC_Q_3(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_3, n)

// REG_12
#define REG_BT_I2V_DC_I_4_SHIFT             0
#define REG_BT_I2V_DC_I_4_MASK              (0x3F << REG_BT_I2V_DC_I_4_SHIFT)
#define REG_BT_I2V_DC_I_4(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_4, n)
#define REG_BT_I2V_DC_Q_4_SHIFT             6
#define REG_BT_I2V_DC_Q_4_MASK              (0x3F << REG_BT_I2V_DC_Q_4_SHIFT)
#define REG_BT_I2V_DC_Q_4(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_4, n)

// REG_13
#define REG_BT_I2V_DC_I_5_SHIFT             0
#define REG_BT_I2V_DC_I_5_MASK              (0x3F << REG_BT_I2V_DC_I_5_SHIFT)
#define REG_BT_I2V_DC_I_5(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_5, n)
#define REG_BT_I2V_DC_Q_5_SHIFT             6
#define REG_BT_I2V_DC_Q_5_MASK              (0x3F << REG_BT_I2V_DC_Q_5_SHIFT)
#define REG_BT_I2V_DC_Q_5(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_5, n)

// REG_14
#define REG_BT_I2V_DC_I_6_SHIFT             0
#define REG_BT_I2V_DC_I_6_MASK              (0x3F << REG_BT_I2V_DC_I_6_SHIFT)
#define REG_BT_I2V_DC_I_6(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_6, n)
#define REG_BT_I2V_DC_Q_6_SHIFT             6
#define REG_BT_I2V_DC_Q_6_MASK              (0x3F << REG_BT_I2V_DC_Q_6_SHIFT)
#define REG_BT_I2V_DC_Q_6(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_6, n)

// REG_15
#define REG_BT_I2V_DC_I_7_SHIFT             0
#define REG_BT_I2V_DC_I_7_MASK              (0x3F << REG_BT_I2V_DC_I_7_SHIFT)
#define REG_BT_I2V_DC_I_7(n)                BITFIELD_VAL(REG_BT_I2V_DC_I_7, n)
#define REG_BT_I2V_DC_Q_7_SHIFT             6
#define REG_BT_I2V_DC_Q_7_MASK              (0x3F << REG_BT_I2V_DC_Q_7_SHIFT)
#define REG_BT_I2V_DC_Q_7(n)                BITFIELD_VAL(REG_BT_I2V_DC_Q_7, n)

// REG_16
#define REG_RXFLT_DC_CAL_EN                 (1 << 0)
#define REG_RXFLT_DC_CAL_INIT_DELAY_SHIFT   1
#define REG_RXFLT_DC_CAL_INIT_DELAY_MASK    (0x3 << REG_RXFLT_DC_CAL_INIT_DELAY_SHIFT)
#define REG_RXFLT_DC_CAL_INIT_DELAY(n)      BITFIELD_VAL(REG_RXFLT_DC_CAL_INIT_DELAY, n)
#define REG_RXFLT_DC_CAL_POLARITY           (1 << 3)
#define REG_RXFLT_DC_CAL_WAIT_SHIFT         4
#define REG_RXFLT_DC_CAL_WAIT_MASK          (0xF << REG_RXFLT_DC_CAL_WAIT_SHIFT)
#define REG_RXFLT_DC_CAL_WAIT(n)            BITFIELD_VAL(REG_RXFLT_DC_CAL_WAIT, n)
#define REG_RXFLT_DC_CAL_IQ_SWAP            (1 << 8)
#define REG_BT_RXFLT_DC_I_DR                (1 << 9)
#define REG_BT_RXFLT_DC_Q_DR                (1 << 10)
#define REG_BT_FLT_DCCAL_READY_DR           (1 << 11)
#define REG_BT_FLT_DCCAL_READY              (1 << 12)

// REG_17
#define REG_BT_RXFLT_DC_I_0_SHIFT           0
#define REG_BT_RXFLT_DC_I_0_MASK            (0x1F << REG_BT_RXFLT_DC_I_0_SHIFT)
#define REG_BT_RXFLT_DC_I_0(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_0, n)
#define REG_BT_RXFLT_DC_Q_0_SHIFT           8
#define REG_BT_RXFLT_DC_Q_0_MASK            (0x1F << REG_BT_RXFLT_DC_Q_0_SHIFT)
#define REG_BT_RXFLT_DC_Q_0(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_0, n)

// REG_18
#define REG_BT_RXFLT_DC_I_1_SHIFT           0
#define REG_BT_RXFLT_DC_I_1_MASK            (0x1F << REG_BT_RXFLT_DC_I_1_SHIFT)
#define REG_BT_RXFLT_DC_I_1(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_1, n)
#define REG_BT_RXFLT_DC_Q_1_SHIFT           8
#define REG_BT_RXFLT_DC_Q_1_MASK            (0x1F << REG_BT_RXFLT_DC_Q_1_SHIFT)
#define REG_BT_RXFLT_DC_Q_1(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_1, n)

// REG_19
#define REG_BT_RXFLT_DC_I_2_SHIFT           0
#define REG_BT_RXFLT_DC_I_2_MASK            (0x1F << REG_BT_RXFLT_DC_I_2_SHIFT)
#define REG_BT_RXFLT_DC_I_2(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_2, n)
#define REG_BT_RXFLT_DC_Q_2_SHIFT           8
#define REG_BT_RXFLT_DC_Q_2_MASK            (0x1F << REG_BT_RXFLT_DC_Q_2_SHIFT)
#define REG_BT_RXFLT_DC_Q_2(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_2, n)

// REG_1A
#define REG_BT_RXFLT_DC_I_3_SHIFT           0
#define REG_BT_RXFLT_DC_I_3_MASK            (0x1F << REG_BT_RXFLT_DC_I_3_SHIFT)
#define REG_BT_RXFLT_DC_I_3(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_3, n)
#define REG_BT_RXFLT_DC_Q_3_SHIFT           8
#define REG_BT_RXFLT_DC_Q_3_MASK            (0x1F << REG_BT_RXFLT_DC_Q_3_SHIFT)
#define REG_BT_RXFLT_DC_Q_3(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_3, n)

// REG_1B
#define REG_BT_RXFLT_DC_I_4_SHIFT           0
#define REG_BT_RXFLT_DC_I_4_MASK            (0x1F << REG_BT_RXFLT_DC_I_4_SHIFT)
#define REG_BT_RXFLT_DC_I_4(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_4, n)
#define REG_BT_RXFLT_DC_Q_4_SHIFT           8
#define REG_BT_RXFLT_DC_Q_4_MASK            (0x1F << REG_BT_RXFLT_DC_Q_4_SHIFT)
#define REG_BT_RXFLT_DC_Q_4(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_4, n)

// REG_1C
#define REG_BT_RXFLT_DC_I_5_SHIFT           0
#define REG_BT_RXFLT_DC_I_5_MASK            (0x1F << REG_BT_RXFLT_DC_I_5_SHIFT)
#define REG_BT_RXFLT_DC_I_5(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_5, n)
#define REG_BT_RXFLT_DC_Q_5_SHIFT           8
#define REG_BT_RXFLT_DC_Q_5_MASK            (0x1F << REG_BT_RXFLT_DC_Q_5_SHIFT)
#define REG_BT_RXFLT_DC_Q_5(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_5, n)

// REG_1D
#define REG_BT_RXFLT_DC_I_6_SHIFT           0
#define REG_BT_RXFLT_DC_I_6_MASK            (0x1F << REG_BT_RXFLT_DC_I_6_SHIFT)
#define REG_BT_RXFLT_DC_I_6(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_6, n)
#define REG_BT_RXFLT_DC_Q_6_SHIFT           8
#define REG_BT_RXFLT_DC_Q_6_MASK            (0x1F << REG_BT_RXFLT_DC_Q_6_SHIFT)
#define REG_BT_RXFLT_DC_Q_6(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_6, n)

// REG_1E
#define REG_BT_RXFLT_DC_I_7_SHIFT           0
#define REG_BT_RXFLT_DC_I_7_MASK            (0x1F << REG_BT_RXFLT_DC_I_7_SHIFT)
#define REG_BT_RXFLT_DC_I_7(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_I_7, n)
#define REG_BT_RXFLT_DC_Q_7_SHIFT           8
#define REG_BT_RXFLT_DC_Q_7_MASK            (0x1F << REG_BT_RXFLT_DC_Q_7_SHIFT)
#define REG_BT_RXFLT_DC_Q_7(n)              BITFIELD_VAL(REG_BT_RXFLT_DC_Q_7, n)

// REG_1F
#define REG_FM_RSTB_CNT_SHIFT               0
#define REG_FM_RSTB_CNT_MASK                (0xFF << REG_FM_RSTB_CNT_SHIFT)
#define REG_FM_RSTB_CNT(n)                  BITFIELD_VAL(REG_FM_RSTB_CNT, n)
#define REG_RFPLL_BW_SEL_SHIFT              8
#define REG_RFPLL_BW_SEL_MASK               (0xF << REG_RFPLL_BW_SEL_SHIFT)
#define REG_RFPLL_BW_SEL(n)                 BITFIELD_VAL(REG_RFPLL_BW_SEL, n)
#define REG_RFPLL_BYPASS                    (1 << 12)
#define REG_RFPLL_CAL_CLK_SEL               (1 << 13)
#define REG_RFPLL_SDM_CLK_SEL               (1 << 14)

// REG_20
#define REG_RFPLL_CP_SHIFT                  0
#define REG_RFPLL_CP_MASK                   (0x7 << REG_RFPLL_CP_SHIFT)
#define REG_RFPLL_CP(n)                     BITFIELD_VAL(REG_RFPLL_CP, n)
#define REG_RFPLL_CP_IDN_SHIFT              3
#define REG_RFPLL_CP_IDN_MASK               (0x1F << REG_RFPLL_CP_IDN_SHIFT)
#define REG_RFPLL_CP_IDN(n)                 BITFIELD_VAL(REG_RFPLL_CP_IDN, n)
#define REG_RFPLL_CP_IOFST_SHIFT            8
#define REG_RFPLL_CP_IOFST_MASK             (0x1F << REG_RFPLL_CP_IOFST_SHIFT)
#define REG_RFPLL_CP_IOFST(n)               BITFIELD_VAL(REG_RFPLL_CP_IOFST, n)
#define REG_RFPLL_DIV_SHIFT                 13
#define REG_RFPLL_DIV_MASK                  (0x7 << REG_RFPLL_DIV_SHIFT)
#define REG_RFPLL_DIV(n)                    BITFIELD_VAL(REG_RFPLL_DIV, n)

// REG_21
#define REG_RFPLL_CP_IUP_SHIFT              0
#define REG_RFPLL_CP_IUP_MASK               (0x1F << REG_RFPLL_CP_IUP_SHIFT)
#define REG_RFPLL_CP_IUP(n)                 BITFIELD_VAL(REG_RFPLL_CP_IUP, n)
#define REG_RFPLL_DIV_DLY_CAP_SHIFT         5
#define REG_RFPLL_DIV_DLY_CAP_MASK          (0xF << REG_RFPLL_DIV_DLY_CAP_SHIFT)
#define REG_RFPLL_DIV_DLY_CAP(n)            BITFIELD_VAL(REG_RFPLL_DIV_DLY_CAP, n)
#define REG_RFPLL_FBC_SEL_SHIFT             9
#define REG_RFPLL_FBC_SEL_MASK              (0x7 << REG_RFPLL_FBC_SEL_SHIFT)
#define REG_RFPLL_FBC_SEL(n)                BITFIELD_VAL(REG_RFPLL_FBC_SEL, n)
#define REG_RFPLL_LCKDET_WIN_SHIFT          12
#define REG_RFPLL_LCKDET_WIN_MASK           (0x7 << REG_RFPLL_LCKDET_WIN_SHIFT)
#define REG_RFPLL_LCKDET_WIN(n)             BITFIELD_VAL(REG_RFPLL_LCKDET_WIN, n)

// REG_22
#define REG_RFPLL_LDO_FBRES_SHIFT           0
#define REG_RFPLL_LDO_FBRES_MASK            (0x7 << REG_RFPLL_LDO_FBRES_SHIFT)
#define REG_RFPLL_LDO_FBRES(n)              BITFIELD_VAL(REG_RFPLL_LDO_FBRES, n)
#define REG_RFPLL_PFD_SHIFT                 3
#define REG_RFPLL_PFD_MASK                  (0x7 << REG_RFPLL_PFD_SHIFT)
#define REG_RFPLL_PFD(n)                    BITFIELD_VAL(REG_RFPLL_PFD, n)
#define REG_RFPLL_PFD_DLY                   (1 << 6)
#define REG_RFPLL_TST_EN                    (1 << 7)
#define REG_RFPLL_TST_VREF_SHIFT            8
#define REG_RFPLL_TST_VREF_MASK             (0x7 << REG_RFPLL_TST_VREF_SHIFT)
#define REG_RFPLL_TST_VREF(n)               BITFIELD_VAL(REG_RFPLL_TST_VREF, n)

// REG_23
#define REG_VCO_CAP_BANK_SHIFT              0
#define REG_VCO_CAP_BANK_MASK               (0xFFF << REG_VCO_CAP_BANK_SHIFT)
#define REG_VCO_CAP_BANK(n)                 BITFIELD_VAL(REG_VCO_CAP_BANK, n)
#define REG_VCO_CAP_BANK_DR                 (1 << 12)

// REG_24
#define REG_BT_VCO_CALEN                    (1 << 0)
#define REG_BT_CAL_CLK_DIV_VALUE_SHIFT      1
#define REG_BT_CAL_CLK_DIV_VALUE_MASK       (0x3F << REG_BT_CAL_CLK_DIV_VALUE_SHIFT)
#define REG_BT_CAL_CLK_DIV_VALUE(n)         BITFIELD_VAL(REG_BT_CAL_CLK_DIV_VALUE, n)
#define REG_BT_TXDC_CAL_RESETN              (1 << 7)
#define REG_BT_RXLOWIFDC_CAL_RESETN         (1 << 8)
#define REG_BT_AAC_CAL_RESETN_DR            (1 << 9)
#define REG_BT_AAC_CAL_RESETN               (1 << 10)
#define REG_BT_PLL_SDM_RESETN_DR            (1 << 11)
#define REG_BT_PLL_SDM_RESETN               (1 << 12)
#define REG_BT_PLL_DIV_CLK_EN_DR            (1 << 13)
#define REG_BT_PLL_DIV_CLK_EN               (1 << 14)
#define REG_BT_RFPLL_CAL_RESETN_DR          (1 << 15)

// REG_25
#define REG_BT_TXCAL_EN                     (1 << 0)
#define REG_BT_TRX_CAL_EN                   (1 << 1)
#define REG_BT_RFPLL_CAL_RESETN             (1 << 2)
#define REG_BT_VCO_GAIN_RESETN_DR           (1 << 3)
#define REG_BT_VCO_GAIN_RESETN              (1 << 4)
#define REG_BT_PLL_CAL_CLK_EN_DR            (1 << 5)
#define REG_BT_PLL_CAL_CLK_EN               (1 << 6)
#define REG_RC_CAL_DIV_SHIFT                7
#define REG_RC_CAL_DIV_MASK                 (0x3 << REG_RC_CAL_DIV_SHIFT)
#define REG_RC_CAL_DIV(n)                   BITFIELD_VAL(REG_RC_CAL_DIV, n)
#define REG_RSTN_RC_CAL                     (1 << 9)
#define REG_HWAGC_LUT_ITG_EN                (1 << 10)
#define REG_RSTN_LOG_CAL                    (1 << 11)
#define REG_RXFIL_RC_CAL_EN                 (1 << 12)
#define REG_PDT_CAL_RUN                     (1 << 13)
#define REG_PDT_CAL_RESETN                  (1 << 14)
#define REG_PDT_CAL_RESETN_DR               (1 << 15)

// REG_26
#define REG_CLK_DIV_VALUE_SHIFT             0
#define REG_CLK_DIV_VALUE_MASK              (0x1F << REG_CLK_DIV_VALUE_SHIFT)
#define REG_CLK_DIV_VALUE(n)                BITFIELD_VAL(REG_CLK_DIV_VALUE, n)
#define REG_CLK_BG_EN                       (1 << 5)
#define REG_AUX_ADC_DCLK_SELECT_SHIFT       6
#define REG_AUX_ADC_DCLK_SELECT_MASK        (0x3 << REG_AUX_ADC_DCLK_SELECT_SHIFT)
#define REG_AUX_ADC_DCLK_SELECT(n)          BITFIELD_VAL(REG_AUX_ADC_DCLK_SELECT, n)
#define REG_AUX_ADC_DCLK_EN                 (1 << 8)
#define REG_RFPLL_PFD_RESETB                (1 << 9)

// REG_27
#define REG_FM_LNA_2ND_RES_SHIFT            0
#define REG_FM_LNA_2ND_RES_MASK             (0xF << REG_FM_LNA_2ND_RES_SHIFT)
#define REG_FM_LNA_2ND_RES(n)               BITFIELD_VAL(REG_FM_LNA_2ND_RES, n)
#define REG_FM_LNA_ATT_SHIFT                4
#define REG_FM_LNA_ATT_MASK                 (0xF << REG_FM_LNA_ATT_SHIFT)
#define REG_FM_LNA_ATT(n)                   BITFIELD_VAL(REG_FM_LNA_ATT, n)
#define REG_FM_LNA_ATT_EN                   (1 << 8)
#define REG_FM_LNA_GAIN1_SHIFT              9
#define REG_FM_LNA_GAIN1_MASK               (0x7 << REG_FM_LNA_GAIN1_SHIFT)
#define REG_FM_LNA_GAIN1(n)                 BITFIELD_VAL(REG_FM_LNA_GAIN1, n)
#define REG_FM_LNA_GAIN2_SHIFT              12
#define REG_FM_LNA_GAIN2_MASK               (0x3 << REG_FM_LNA_GAIN2_SHIFT)
#define REG_FM_LNA_GAIN2(n)                 BITFIELD_VAL(REG_FM_LNA_GAIN2, n)

// REG_28
#define REG_BT_RFPLL_INT_DEC_SEL_SHIFT      0
#define REG_BT_RFPLL_INT_DEC_SEL_MASK       (0x7 << REG_BT_RFPLL_INT_DEC_SEL_SHIFT)
#define REG_BT_RFPLL_INT_DEC_SEL(n)         BITFIELD_VAL(REG_BT_RFPLL_INT_DEC_SEL, n)
#define REG_BT_RFPLL_CLK_FBC_EDGE           (1 << 3)
#define REG_BT_RFPLL_DITHER_BYPASS          (1 << 4)

// REG_29
#define REG_BT_RFPLL_DIV_DR                 (1 << 1)
#define REG_AAC_CAL_AUTO_EN                 (1 << 4)
#define REG_BT_RFPLL_CAL_MANUAL             (1 << 5)
#define REG_BT_RFPLL_SECOND_EN              (1 << 6)
#define REG_BT_RFPLL_CAL_AUTO_EN            (1 << 7)

// REG_2A
#define REG_BT_RFPLL_CAL_OPT                (1 << 1)
#define REG_BT_RFPLL_INIT_DELAY_SHIFT       2
#define REG_BT_RFPLL_INIT_DELAY_MASK        (0x7 << REG_BT_RFPLL_INIT_DELAY_SHIFT)
#define REG_BT_RFPLL_INIT_DELAY(n)          BITFIELD_VAL(REG_BT_RFPLL_INIT_DELAY, n)
#define REG_BT_RFPLL_CNT_TIME_SHIFT         5
#define REG_BT_RFPLL_CNT_TIME_MASK          (0x7 << REG_BT_RFPLL_CNT_TIME_SHIFT)
#define REG_BT_RFPLL_CNT_TIME(n)            BITFIELD_VAL(REG_BT_RFPLL_CNT_TIME, n)
#define REG_BT_RFPLL_WAIT_TIME_SHIFT        8
#define REG_BT_RFPLL_WAIT_TIME_MASK         (0x7 << REG_BT_RFPLL_WAIT_TIME_SHIFT)
#define REG_BT_RFPLL_WAIT_TIME(n)           BITFIELD_VAL(REG_BT_RFPLL_WAIT_TIME, n)
#define REG_BT_RFPLL_CAL_CNT_EN_DR          (1 << 11)
#define REG_BT_RFPLL_CAL_CNT_EN             (1 << 12)
#define REG_BT_RFPLL_CAL_EN_DR              (1 << 13)
#define REG_BT_RFPLL_CAL_EN                 (1 << 14)
#define REG_BT_VCO_CAPBANK_DR               (1 << 15)

// REG_2B
#define REG_BT_RFPLL_BANK_0_SHIFT           0
#define REG_BT_RFPLL_BANK_0_MASK            (0x1FF << REG_BT_RFPLL_BANK_0_SHIFT)
#define REG_BT_RFPLL_BANK_0(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_0, n)

// REG_2C
#define REG_BT_RFPLL_BANK_1_SHIFT           0
#define REG_BT_RFPLL_BANK_1_MASK            (0x1FF << REG_BT_RFPLL_BANK_1_SHIFT)
#define REG_BT_RFPLL_BANK_1(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_1, n)

// REG_2D
#define REG_BT_RFPLL_BANK_2_SHIFT           0
#define REG_BT_RFPLL_BANK_2_MASK            (0x1FF << REG_BT_RFPLL_BANK_2_SHIFT)
#define REG_BT_RFPLL_BANK_2(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_2, n)

// REG_2E
#define REG_BT_RFPLL_BANK_3_SHIFT           0
#define REG_BT_RFPLL_BANK_3_MASK            (0x1FF << REG_BT_RFPLL_BANK_3_SHIFT)
#define REG_BT_RFPLL_BANK_3(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_3, n)

// REG_2F
#define REG_BT_RFPLL_BANK_4_SHIFT           0
#define REG_BT_RFPLL_BANK_4_MASK            (0x1FF << REG_BT_RFPLL_BANK_4_SHIFT)
#define REG_BT_RFPLL_BANK_4(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_4, n)

// REG_30
#define REG_BT_RFPLL_BANK_5_SHIFT           0
#define REG_BT_RFPLL_BANK_5_MASK            (0x1FF << REG_BT_RFPLL_BANK_5_SHIFT)
#define REG_BT_RFPLL_BANK_5(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_5, n)

// REG_31
#define REG_BT_RFPLL_BANK_6_SHIFT           0
#define REG_BT_RFPLL_BANK_6_MASK            (0x1FF << REG_BT_RFPLL_BANK_6_SHIFT)
#define REG_BT_RFPLL_BANK_6(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_6, n)

// REG_32
#define REG_BT_RFPLL_BANK_7_SHIFT           0
#define REG_BT_RFPLL_BANK_7_MASK            (0x1FF << REG_BT_RFPLL_BANK_7_SHIFT)
#define REG_BT_RFPLL_BANK_7(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_7, n)

// REG_33
#define REG_BT_RFPLL_BANK_8_SHIFT           0
#define REG_BT_RFPLL_BANK_8_MASK            (0x1FF << REG_BT_RFPLL_BANK_8_SHIFT)
#define REG_BT_RFPLL_BANK_8(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_8, n)

// REG_34
#define REG_BT_RFPLL_BANK_9_SHIFT           0
#define REG_BT_RFPLL_BANK_9_MASK            (0x1FF << REG_BT_RFPLL_BANK_9_SHIFT)
#define REG_BT_RFPLL_BANK_9(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_9, n)

// REG_35
#define REG_BT_RFPLL_BANK_A_SHIFT           0
#define REG_BT_RFPLL_BANK_A_MASK            (0x1FF << REG_BT_RFPLL_BANK_A_SHIFT)
#define REG_BT_RFPLL_BANK_A(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_A, n)

// REG_36
#define REG_BT_RFPLL_BANK_B_SHIFT           0
#define REG_BT_RFPLL_BANK_B_MASK            (0x1FF << REG_BT_RFPLL_BANK_B_SHIFT)
#define REG_BT_RFPLL_BANK_B(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_B, n)

// REG_37
#define REG_BT_RFPLL_BANK_C_SHIFT           0
#define REG_BT_RFPLL_BANK_C_MASK            (0x1FF << REG_BT_RFPLL_BANK_C_SHIFT)
#define REG_BT_RFPLL_BANK_C(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_C, n)

// REG_38
#define REG_BT_RFPLL_BANK_D_SHIFT           0
#define REG_BT_RFPLL_BANK_D_MASK            (0x1FF << REG_BT_RFPLL_BANK_D_SHIFT)
#define REG_BT_RFPLL_BANK_D(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_D, n)

// REG_39
#define REG_BT_RFPLL_BANK_E_SHIFT           0
#define REG_BT_RFPLL_BANK_E_MASK            (0x1FF << REG_BT_RFPLL_BANK_E_SHIFT)
#define REG_BT_RFPLL_BANK_E(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_E, n)

// REG_3A
#define REG_BT_RFPLL_BANK_F_SHIFT           0
#define REG_BT_RFPLL_BANK_F_MASK            (0x1FF << REG_BT_RFPLL_BANK_F_SHIFT)
#define REG_BT_RFPLL_BANK_F(n)              BITFIELD_VAL(REG_BT_RFPLL_BANK_F, n)

// REG_3B
#define REG_BT_RFPLL_DIV_INT_SHIFT          0
#define REG_BT_RFPLL_DIV_INT_MASK           (0x7F << REG_BT_RFPLL_DIV_INT_SHIFT)
#define REG_BT_RFPLL_DIV_INT(n)             BITFIELD_VAL(REG_BT_RFPLL_DIV_INT, n)
#define REG_BT_RFPLL_DIV_FRAC_SHIFT         7
#define REG_BT_RFPLL_DIV_FRAC_MASK          (0x3 << REG_BT_RFPLL_DIV_FRAC_SHIFT)
#define REG_BT_RFPLL_DIV_FRAC(n)            BITFIELD_VAL(REG_BT_RFPLL_DIV_FRAC, n)
#define REG_BT_RFPLL_FREQ_NUM_SHIFT         9
#define REG_BT_RFPLL_FREQ_NUM_MASK          (0x7F << REG_BT_RFPLL_FREQ_NUM_SHIFT)
#define REG_BT_RFPLL_FREQ_NUM(n)            BITFIELD_VAL(REG_BT_RFPLL_FREQ_NUM, n)

// REG_3C
#define REG_BT_VCO_CAPBANK_SHIFT            0
#define REG_BT_VCO_CAPBANK_MASK             (0xFFF << REG_BT_VCO_CAPBANK_SHIFT)
#define REG_BT_VCO_CAPBANK(n)               BITFIELD_VAL(REG_BT_VCO_CAPBANK, n)
#define REG_BT_RFPLL_PRESCALER_DEL_SHIFT    12
#define REG_BT_RFPLL_PRESCALER_DEL_MASK     (0xF << REG_BT_RFPLL_PRESCALER_DEL_SHIFT)
#define REG_BT_RFPLL_PRESCALER_DEL(n)       BITFIELD_VAL(REG_BT_RFPLL_PRESCALER_DEL, n)

// REG_3D
#define CHIP_ADDR_I2C_SHIFT                 0
#define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)

// REG_3E
#define REG_FM_LNA_LDO2_ICLNAMAX_SHIFT      0
#define REG_FM_LNA_LDO2_ICLNAMAX_MASK       (0xF << REG_FM_LNA_LDO2_ICLNAMAX_SHIFT)
#define REG_FM_LNA_LDO2_ICLNAMAX(n)         BITFIELD_VAL(REG_FM_LNA_LDO2_ICLNAMAX, n)
#define REG_FM_LNA_LDO2_ICLOMAX_SHIFT       4
#define REG_FM_LNA_LDO2_ICLOMAX_MASK        (0x7 << REG_FM_LNA_LDO2_ICLOMAX_SHIFT)
#define REG_FM_LNA_LDO2_ICLOMAX(n)          BITFIELD_VAL(REG_FM_LNA_LDO2_ICLOMAX, n)
#define REG_FM_LNA_VREF2_SHIFT              7
#define REG_FM_LNA_VREF2_MASK               (0x7 << REG_FM_LNA_VREF2_SHIFT)
#define REG_FM_LNA_VREF2(n)                 BITFIELD_VAL(REG_FM_LNA_VREF2, n)

// REG_3F
#define REG_PU_TST_BUFFER                   (1 << 0)
#define REG_TST_BUFFER_BYPASS               (1 << 1)
#define REG_TST_BUFFER_ISO                  (1 << 2)
#define REG_TST_BUFFER_SEL_GAIN_SHIFT       3
#define REG_TST_BUFFER_SEL_GAIN_MASK        (0x3 << REG_TST_BUFFER_SEL_GAIN_SHIFT)
#define REG_TST_BUFFER_SEL_GAIN(n)          BITFIELD_VAL(REG_TST_BUFFER_SEL_GAIN, n)
#define REG_TST_BUFFER_SEL_IBIAS_SHIFT      5
#define REG_TST_BUFFER_SEL_IBIAS_MASK       (0x3 << REG_TST_BUFFER_SEL_IBIAS_SHIFT)
#define REG_TST_BUFFER_SEL_IBIAS(n)         BITFIELD_VAL(REG_TST_BUFFER_SEL_IBIAS, n)
#define REG_TST_BUFFER_SEL_IVCM_SHIFT       7
#define REG_TST_BUFFER_SEL_IVCM_MASK        (0x3 << REG_TST_BUFFER_SEL_IVCM_SHIFT)
#define REG_TST_BUFFER_SEL_IVCM(n)          BITFIELD_VAL(REG_TST_BUFFER_SEL_IVCM, n)
#define REG_TST_BUFFER_SEL_VIN_SHIFT        9
#define REG_TST_BUFFER_SEL_VIN_MASK         (0x7 << REG_TST_BUFFER_SEL_VIN_SHIFT)
#define REG_TST_BUFFER_SEL_VIN(n)           BITFIELD_VAL(REG_TST_BUFFER_SEL_VIN, n)
#define REG_TST_BUFFER_SEL_VOUT_SHIFT       12
#define REG_TST_BUFFER_SEL_VOUT_MASK        (0x7 << REG_TST_BUFFER_SEL_VOUT_SHIFT)
#define REG_TST_BUFFER_SEL_VOUT(n)          BITFIELD_VAL(REG_TST_BUFFER_SEL_VOUT, n)

// REG_40
#define REG_BG_EN_RX_IOUT1_SHIFT            0
#define REG_BG_EN_RX_IOUT1_MASK             (0xF << REG_BG_EN_RX_IOUT1_SHIFT)
#define REG_BG_EN_RX_IOUT1(n)               BITFIELD_VAL(REG_BG_EN_RX_IOUT1, n)
#define REG_BG_EN_RX_IOUT2_SHIFT            4
#define REG_BG_EN_RX_IOUT2_MASK             (0xF << REG_BG_EN_RX_IOUT2_SHIFT)
#define REG_BG_EN_RX_IOUT2(n)               BITFIELD_VAL(REG_BG_EN_RX_IOUT2, n)
#define REG_BG_EN_RX_IOUT3_7_0_SHIFT        8
#define REG_BG_EN_RX_IOUT3_7_0_MASK         (0xFF << REG_BG_EN_RX_IOUT3_7_0_SHIFT)
#define REG_BG_EN_RX_IOUT3_7_0(n)           BITFIELD_VAL(REG_BG_EN_RX_IOUT3_7_0, n)

// REG_41
#define REG_BG_EN_RX_IOUT3_23_8_SHIFT       0
#define REG_BG_EN_RX_IOUT3_23_8_MASK        (0xFFFF << REG_BG_EN_RX_IOUT3_23_8_SHIFT)
#define REG_BG_EN_RX_IOUT3_23_8(n)          BITFIELD_VAL(REG_BG_EN_RX_IOUT3_23_8, n)

// REG_42
#define REG_BG_EN_RX_IOUT3_39_24_SHIFT      0
#define REG_BG_EN_RX_IOUT3_39_24_MASK       (0xFFFF << REG_BG_EN_RX_IOUT3_39_24_SHIFT)
#define REG_BG_EN_RX_IOUT3_39_24(n)         BITFIELD_VAL(REG_BG_EN_RX_IOUT3_39_24, n)

// REG_43
#define REG_RFPLL_CAL_CNT_15_0_SHIFT        0
#define REG_RFPLL_CAL_CNT_15_0_MASK         (0xFFFF << REG_RFPLL_CAL_CNT_15_0_SHIFT)
#define REG_RFPLL_CAL_CNT_15_0(n)           BITFIELD_VAL(REG_RFPLL_CAL_CNT_15_0, n)

// REG_44
#define REG_RFPLL_CAL_CNT_16                (1 << 0)
#define DIG_RFPLL_LOCK                      (1 << 1)
#define RCCAL_DONE_SHIFT                    2
#define RCCAL_DONE_MASK                     (0x1FFF << RCCAL_DONE_SHIFT)
#define RCCAL_DONE(n)                       BITFIELD_VAL(RCCAL_DONE, n)
#define TST_VCTRL_COMP                      (1 << 15)

// REG_45
#define REG_RCCAL_EN                        (1 << 0)
#define REG_TST_BUFFER_RC_SHIFT             1
#define REG_TST_BUFFER_RC_MASK              (0x3 << REG_TST_BUFFER_RC_SHIFT)
#define REG_TST_BUFFER_RC(n)                BITFIELD_VAL(REG_TST_BUFFER_RC, n)
#define REG_FM_LNA_LOAD_SEL_SHIFT           3
#define REG_FM_LNA_LOAD_SEL_MASK            (0x7 << REG_FM_LNA_LOAD_SEL_SHIFT)
#define REG_FM_LNA_LOAD_SEL(n)              BITFIELD_VAL(REG_FM_LNA_LOAD_SEL, n)
#define REG_FM_LNA_LDO_CONG_RES_SHIFT       6
#define REG_FM_LNA_LDO_CONG_RES_MASK        (0x7 << REG_FM_LNA_LDO_CONG_RES_SHIFT)
#define REG_FM_LNA_LDO_CONG_RES(n)          BITFIELD_VAL(REG_FM_LNA_LDO_CONG_RES, n)
#define REG_RXBB_FLT_GAIN_SEL_SHIFT         9
#define REG_RXBB_FLT_GAIN_SEL_MASK          (0x7 << REG_RXBB_FLT_GAIN_SEL_SHIFT)
#define REG_RXBB_FLT_GAIN_SEL(n)            BITFIELD_VAL(REG_RXBB_FLT_GAIN_SEL, n)

// REG_46
#define REG_ADC_LDO_IEN_SHIFT               0
#define REG_ADC_LDO_IEN_MASK                (0x7 << REG_ADC_LDO_IEN_SHIFT)
#define REG_ADC_LDO_IEN(n)                  BITFIELD_VAL(REG_ADC_LDO_IEN, n)
#define REG_ADC_LDO_VTUNE_SHIFT             3
#define REG_ADC_LDO_VTUNE_MASK              (0x7 << REG_ADC_LDO_VTUNE_SHIFT)
#define REG_ADC_LDO_VTUNE(n)                BITFIELD_VAL(REG_ADC_LDO_VTUNE, n)
#define REG_FM_LNA_IBIAS_SEL_SHIFT          6
#define REG_FM_LNA_IBIAS_SEL_MASK           (0x3 << REG_FM_LNA_IBIAS_SEL_SHIFT)
#define REG_FM_LNA_IBIAS_SEL(n)             BITFIELD_VAL(REG_FM_LNA_IBIAS_SEL, n)

// REG_47
#define REG_FM_TIMING_R1_SHIFT              0
#define REG_FM_TIMING_R1_MASK               (0xFF << REG_FM_TIMING_R1_SHIFT)
#define REG_FM_TIMING_R1(n)                 BITFIELD_VAL(REG_FM_TIMING_R1, n)
#define REG_FM_TIMING_R2_SHIFT              8
#define REG_FM_TIMING_R2_MASK               (0xFF << REG_FM_TIMING_R2_SHIFT)
#define REG_FM_TIMING_R2(n)                 BITFIELD_VAL(REG_FM_TIMING_R2, n)

// REG_48
#define REG_FM_TIMING_R3_SHIFT              0
#define REG_FM_TIMING_R3_MASK               (0xFF << REG_FM_TIMING_R3_SHIFT)
#define REG_FM_TIMING_R3(n)                 BITFIELD_VAL(REG_FM_TIMING_R3, n)
#define REG_FM_TIMING_R4_SHIFT              8
#define REG_FM_TIMING_R4_MASK               (0xFF << REG_FM_TIMING_R4_SHIFT)
#define REG_FM_TIMING_R4(n)                 BITFIELD_VAL(REG_FM_TIMING_R4, n)

// REG_49
#define REG_FM_TIMING_R5_SHIFT              0
#define REG_FM_TIMING_R5_MASK               (0xFF << REG_FM_TIMING_R5_SHIFT)
#define REG_FM_TIMING_R5(n)                 BITFIELD_VAL(REG_FM_TIMING_R5, n)
#define REG_FM_TIMING_R6_SHIFT              8
#define REG_FM_TIMING_R6_MASK               (0xFF << REG_FM_TIMING_R6_SHIFT)
#define REG_FM_TIMING_R6(n)                 BITFIELD_VAL(REG_FM_TIMING_R6, n)

// REG_4A
#define REG_FM_TIMING_R7_SHIFT              0
#define REG_FM_TIMING_R7_MASK               (0xFF << REG_FM_TIMING_R7_SHIFT)
#define REG_FM_TIMING_R7(n)                 BITFIELD_VAL(REG_FM_TIMING_R7, n)
#define REG_FM_PRECHARGE_VALUE_SHIFT        8
#define REG_FM_PRECHARGE_VALUE_MASK         (0xFF << REG_FM_PRECHARGE_VALUE_SHIFT)
#define REG_FM_PRECHARGE_VALUE(n)           BITFIELD_VAL(REG_FM_PRECHARGE_VALUE, n)

// REG_4B
#define REG_RFPLL_SDM_FREQ_15_0_SHIFT       0
#define REG_RFPLL_SDM_FREQ_15_0_MASK        (0xFFFF << REG_RFPLL_SDM_FREQ_15_0_SHIFT)
#define REG_RFPLL_SDM_FREQ_15_0(n)          BITFIELD_VAL(REG_RFPLL_SDM_FREQ_15_0, n)

// REG_4C
#define REG_RFPLL_SDM_FREQ_31_16_SHIFT      0
#define REG_RFPLL_SDM_FREQ_31_16_MASK       (0xFFFF << REG_RFPLL_SDM_FREQ_31_16_SHIFT)
#define REG_RFPLL_SDM_FREQ_31_16(n)         BITFIELD_VAL(REG_RFPLL_SDM_FREQ_31_16, n)

// REG_4D
#define REG_RFPLL_SDM_FREQ_DR               (1 << 0)
#define REG_PU_RFPLL_DR                     (1 << 1)
#define REG_PU_RFPLL                        (1 << 2)
#define REG_RFPLL_PRECHARGE_DR              (1 << 3)
#define REG_RFPLL_PRECHARGE                 (1 << 4)
#define REG_PU_RXBB_FLT_DR                  (1 << 5)
#define REG_PU_RXBB_FLT                     (1 << 6)
#define REG_PU_RXBB_DR                      (1 << 7)
#define REG_PU_RXBB                         (1 << 8)
#define REG_RXBB_FLT_VCM_RSTB_DR            (1 << 9)
#define REG_RXBB_FLT_VCM_RSTB               (1 << 10)
#define REG_RXBB_VCM_RSTB_DR                (1 << 11)
#define REG_RXBB_VCM_RSTB                   (1 << 12)
#define REG_PU_ADC_DR                       (1 << 13)
#define REG_PU_ADC                          (1 << 14)

// REG_4E
#define REG_ADC_RSTB_DR                     (1 << 0)
#define REG_ADC_RSTB                        (1 << 1)
#define REG_PU_VCO_DR                       (1 << 2)
#define REG_PU_VCO                          (1 << 3)
#define REG_VCO_PRECHARGE_DR                (1 << 4)
#define REG_VCO_PRECHARGE                   (1 << 5)
#define REG_PU_BG_DR                        (1 << 6)
#define REG_PU_BG                           (1 << 7)
#define REG_BG_PRECHARGE_DR                 (1 << 8)
#define REG_BG_PRECHARGE                    (1 << 9)
#define REG_ADC_LDO_PRECHARGE_DR            (1 << 10)
#define REG_ADC_LDO_PRECHARGE               (1 << 11)
#define REG_LNA_PRECHARGE_LDO1_DR           (1 << 12)
#define REG_LNA_PRECHARGE_LDO1              (1 << 13)
#define REG_LNA_PRECHARGE_LDO2_DR           (1 << 14)
#define REG_LNA_PRECHARGE_LDO2              (1 << 15)

// REG_50
#define REG_PU_LNA_DR                       (1 << 0)
#define REG_PU_LNA                          (1 << 1)
#define REG_PU_ADC_LDO_DR                   (1 << 2)
#define REG_PU_ADC_LDO                      (1 << 3)

// REG_51
#define REG_BG_EN_IDLE_IOUT1_SHIFT          0
#define REG_BG_EN_IDLE_IOUT1_MASK           (0xF << REG_BG_EN_IDLE_IOUT1_SHIFT)
#define REG_BG_EN_IDLE_IOUT1(n)             BITFIELD_VAL(REG_BG_EN_IDLE_IOUT1, n)
#define REG_BG_EN_IDLE_IOUT2_SHIFT          4
#define REG_BG_EN_IDLE_IOUT2_MASK           (0xF << REG_BG_EN_IDLE_IOUT2_SHIFT)
#define REG_BG_EN_IDLE_IOUT2(n)             BITFIELD_VAL(REG_BG_EN_IDLE_IOUT2, n)
#define REG_BG_EN_IDLE_IOUT3_7_0_SHIFT      8
#define REG_BG_EN_IDLE_IOUT3_7_0_MASK       (0xFF << REG_BG_EN_IDLE_IOUT3_7_0_SHIFT)
#define REG_BG_EN_IDLE_IOUT3_7_0(n)         BITFIELD_VAL(REG_BG_EN_IDLE_IOUT3_7_0, n)

// REG_52
#define REG_BG_EN_IDLE_IOUT3_23_8_SHIFT     0
#define REG_BG_EN_IDLE_IOUT3_23_8_MASK      (0xFFFF << REG_BG_EN_IDLE_IOUT3_23_8_SHIFT)
#define REG_BG_EN_IDLE_IOUT3_23_8(n)        BITFIELD_VAL(REG_BG_EN_IDLE_IOUT3_23_8, n)

// REG_53
#define REG_BG_EN_IDLE_IOUT3_39_24_SHIFT    0
#define REG_BG_EN_IDLE_IOUT3_39_24_MASK     (0xFFFF << REG_BG_EN_IDLE_IOUT3_39_24_SHIFT)
#define REG_BG_EN_IDLE_IOUT3_39_24(n)       BITFIELD_VAL(REG_BG_EN_IDLE_IOUT3_39_24, n)

// REG_54
#define REG_VCO_FMLO_DIVN_SHIFT             0
#define REG_VCO_FMLO_DIVN_MASK              (0x1F << REG_VCO_FMLO_DIVN_SHIFT)
#define REG_VCO_FMLO_DIVN(n)                BITFIELD_VAL(REG_VCO_FMLO_DIVN, n)
#define REG_FM_LNA_CMFB1_CAP_SHIFT          5
#define REG_FM_LNA_CMFB1_CAP_MASK           (0x7 << REG_FM_LNA_CMFB1_CAP_SHIFT)
#define REG_FM_LNA_CMFB1_CAP(n)             BITFIELD_VAL(REG_FM_LNA_CMFB1_CAP, n)
#define REG_FM_LNA_CMFB2_CAP_SHIFT          8
#define REG_FM_LNA_CMFB2_CAP_MASK           (0x3 << REG_FM_LNA_CMFB2_CAP_SHIFT)
#define REG_FM_LNA_CMFB2_CAP(n)             BITFIELD_VAL(REG_FM_LNA_CMFB2_CAP, n)

// REG_55
#define REG_FM_LNA_PRECHARGE_LDO1_CNT_SHIFT 0
#define REG_FM_LNA_PRECHARGE_LDO1_CNT_MASK  (0x3F << REG_FM_LNA_PRECHARGE_LDO1_CNT_SHIFT)
#define REG_FM_LNA_PRECHARGE_LDO1_CNT(n)    BITFIELD_VAL(REG_FM_LNA_PRECHARGE_LDO1_CNT, n)
#define REG_FM_LNA_PRECHARGE_LDO2_CNT_SHIFT 6
#define REG_FM_LNA_PRECHARGE_LDO2_CNT_MASK  (0x3F << REG_FM_LNA_PRECHARGE_LDO2_CNT_SHIFT)
#define REG_FM_LNA_PRECHARGE_LDO2_CNT(n)    BITFIELD_VAL(REG_FM_LNA_PRECHARGE_LDO2_CNT, n)
#define REG_LNA_IC_DR                       (1 << 12)
#define REG_LNA_IC_SHIFT                    13
#define REG_LNA_IC_MASK                     (0x3 << REG_LNA_IC_SHIFT)
#define REG_LNA_IC(n)                       BITFIELD_VAL(REG_LNA_IC, n)

// REG_56
#define REG_SDM_FREQ_OFFSET_BYPASS          (1 << 0)
#define REG_SDM_FREQ_OFFSET_MV_DIRECT       (1 << 1)
#define REG_SDM_FREQ_OFFSET_MV_BITS_SHIFT   2
#define REG_SDM_FREQ_OFFSET_MV_BITS_MASK    (0x1F << REG_SDM_FREQ_OFFSET_MV_BITS_SHIFT)
#define REG_SDM_FREQ_OFFSET_MV_BITS(n)      BITFIELD_VAL(REG_SDM_FREQ_OFFSET_MV_BITS, n)
#define REG_SDM_FREQ_OFFSET_OPERATOR        (1 << 7)
#define REG_VCO_GAIN_EN                     (1 << 8)
#define REG_RXGAIN_DR                       (1 << 9)
#define REG_RXGAIN_IDX_SHIFT                10
#define REG_RXGAIN_IDX_MASK                 (0x7 << REG_RXGAIN_IDX_SHIFT)
#define REG_RXGAIN_IDX(n)                   BITFIELD_VAL(REG_RXGAIN_IDX, n)
#define REG_SWAGC_RXIDX_SHIFT               13
#define REG_SWAGC_RXIDX_MASK                (0x7 << REG_SWAGC_RXIDX_SHIFT)
#define REG_SWAGC_RXIDX(n)                  BITFIELD_VAL(REG_SWAGC_RXIDX, n)

// REG_57
#define REG_LNA_ATT_DR                      (1 << 1)
#define REG_LNA_ATT_SHIFT                   2
#define REG_LNA_ATT_MASK                    (0x3 << REG_LNA_ATT_SHIFT)
#define REG_LNA_ATT(n)                      BITFIELD_VAL(REG_LNA_ATT, n)
#define REG_I2V_GAIN_DR                     (1 << 4)
#define REG_I2V_GAIN_SHIFT                  5
#define REG_I2V_GAIN_MASK                   (0xF << REG_I2V_GAIN_SHIFT)
#define REG_I2V_GAIN(n)                     BITFIELD_VAL(REG_I2V_GAIN, n)
#define REG_FLT_GAIN_DR                     (1 << 9)
#define REG_FLT_GAIN_SHIFT                  10
#define REG_FLT_GAIN_MASK                   (0x7 << REG_FLT_GAIN_SHIFT)
#define REG_FLT_GAIN(n)                     BITFIELD_VAL(REG_FLT_GAIN, n)
#define REG_ADC_GAIN_DR                     (1 << 13)
#define REG_ADC_GAIN_SHIFT                  14
#define REG_ADC_GAIN_MASK                   (0x3 << REG_ADC_GAIN_SHIFT)
#define REG_ADC_GAIN(n)                     BITFIELD_VAL(REG_ADC_GAIN, n)

// REG_58
#define REG_RXGAIN_0_SHIFT                  0
#define REG_RXGAIN_0_MASK                   (0xFFFF << REG_RXGAIN_0_SHIFT)
#define REG_RXGAIN_0(n)                     BITFIELD_VAL(REG_RXGAIN_0, n)

// REG_59
#define REG_RXGAIN_1_SHIFT                  0
#define REG_RXGAIN_1_MASK                   (0xFFFF << REG_RXGAIN_1_SHIFT)
#define REG_RXGAIN_1(n)                     BITFIELD_VAL(REG_RXGAIN_1, n)

// REG_5A
#define REG_RXGAIN_2_SHIFT                  0
#define REG_RXGAIN_2_MASK                   (0xFFFF << REG_RXGAIN_2_SHIFT)
#define REG_RXGAIN_2(n)                     BITFIELD_VAL(REG_RXGAIN_2, n)

// REG_5B
#define REG_RXGAIN_3_SHIFT                  0
#define REG_RXGAIN_3_MASK                   (0xFFFF << REG_RXGAIN_3_SHIFT)
#define REG_RXGAIN_3(n)                     BITFIELD_VAL(REG_RXGAIN_3, n)

// REG_5C
#define REG_RXGAIN_4_SHIFT                  0
#define REG_RXGAIN_4_MASK                   (0xFFFF << REG_RXGAIN_4_SHIFT)
#define REG_RXGAIN_4(n)                     BITFIELD_VAL(REG_RXGAIN_4, n)

// REG_5D
#define REG_RXGAIN_5_SHIFT                  0
#define REG_RXGAIN_5_MASK                   (0xFFFF << REG_RXGAIN_5_SHIFT)
#define REG_RXGAIN_5(n)                     BITFIELD_VAL(REG_RXGAIN_5, n)

// REG_5E
#define REG_RXGAIN_6_SHIFT                  0
#define REG_RXGAIN_6_MASK                   (0xFFFF << REG_RXGAIN_6_SHIFT)
#define REG_RXGAIN_6(n)                     BITFIELD_VAL(REG_RXGAIN_6, n)

// REG_5F
#define REG_RXGAIN_7_SHIFT                  0
#define REG_RXGAIN_7_MASK                   (0xFFFF << REG_RXGAIN_7_SHIFT)
#define REG_RXGAIN_7(n)                     BITFIELD_VAL(REG_RXGAIN_7, n)

// REG_60
#define REG_PLL_SDM_FREQWORD_OFFSET_15_0_SHIFT 0
#define REG_PLL_SDM_FREQWORD_OFFSET_15_0_MASK (0xFFFF << REG_PLL_SDM_FREQWORD_OFFSET_15_0_SHIFT)
#define REG_PLL_SDM_FREQWORD_OFFSET_15_0(n) BITFIELD_VAL(REG_PLL_SDM_FREQWORD_OFFSET_15_0, n)

// REG_61
#define REG_PLL_SDM_FREQWORD_OFFSET_17_16_SHIFT 0
#define REG_PLL_SDM_FREQWORD_OFFSET_17_16_MASK (0x3 << REG_PLL_SDM_FREQWORD_OFFSET_17_16_SHIFT)
#define REG_PLL_SDM_FREQWORD_OFFSET_17_16(n) BITFIELD_VAL(REG_PLL_SDM_FREQWORD_OFFSET_17_16, n)
#define REG_PLL_SDM_FREQWORD_OFFSET_DR      (1 << 2)

#define REG_RFPLL_SDM_FREQWORD_INT_DR       (1 << 3)

// REG_62
#define REG_RFPLL_SDM_FREQWORD_INT_15_0_SHIFT 0
#define REG_RFPLL_SDM_FREQWORD_INT_15_0_MASK (0xFFFF << REG_RFPLL_SDM_FREQWORD_INT_15_0_SHIFT)
#define REG_RFPLL_SDM_FREQWORD_INT_15_0(n)  BITFIELD_VAL(REG_RFPLL_SDM_FREQWORD_INT_15_0, n)

// REG_63
#define REG_RFPLL_SDM_FREQWORD_INT_31_16_SHIFT 0
#define REG_RFPLL_SDM_FREQWORD_INT_31_16_MASK (0xFFFF << REG_RFPLL_SDM_FREQWORD_INT_31_16_SHIFT)
#define REG_RFPLL_SDM_FREQWORD_INT_31_16(n) BITFIELD_VAL(REG_RFPLL_SDM_FREQWORD_INT_31_16, n)


enum FM_REG_T {
    FM_REG_00 = 0x00,
    FM_REG_01,
    FM_REG_02,
    FM_REG_03,
    FM_REG_04,
    FM_REG_05,
    FM_REG_06,
    FM_REG_07,
    FM_REG_08,
    FM_REG_09,
    FM_REG_0A,
    FM_REG_0B,
    FM_REG_0C,
    FM_REG_0D,
    FM_REG_0E,
    FM_REG_0F,
    FM_REG_10,
    FM_REG_11,
    FM_REG_12,
    FM_REG_13,
    FM_REG_14,
    FM_REG_15,
    FM_REG_16,
    FM_REG_17,
    FM_REG_18,
    FM_REG_19,
    FM_REG_1A,
    FM_REG_1B,
    FM_REG_1C,
    FM_REG_1D,
    FM_REG_1E,
    FM_REG_1F,
    FM_REG_20,
    FM_REG_21,
    FM_REG_22,
    FM_REG_23,
    FM_REG_24,
    FM_REG_25,
    FM_REG_26,
    FM_REG_27,
    FM_REG_28,
    FM_REG_29,
    FM_REG_2A,
    FM_REG_2B,
    FM_REG_2C,
    FM_REG_2D,
    FM_REG_2E,
    FM_REG_2F,
	FM_REG_30,
    FM_REG_31,
    FM_REG_32,
    FM_REG_33,
    FM_REG_34,
    FM_REG_35,
    FM_REG_36,
    FM_REG_37,
    FM_REG_38,
    FM_REG_39,
    FM_REG_3A,
    FM_REG_3B,
    FM_REG_3C,
    FM_REG_3D,
    FM_REG_3E,
    FM_REG_3F,
	FM_REG_40,
    FM_REG_41,
    FM_REG_42,
    FM_REG_43,
    FM_REG_44,
    FM_REG_45,
    FM_REG_46,
    FM_REG_47,
    FM_REG_48,
    FM_REG_49,
    FM_REG_4A,
    FM_REG_4B,
    FM_REG_4C,
    FM_REG_4D,
    FM_REG_4E,
    FM_REG_4F,
	FM_REG_50,
    FM_REG_51,
    FM_REG_52,
    FM_REG_53,
    FM_REG_54,
    FM_REG_55,
    FM_REG_56,
    FM_REG_57,
    FM_REG_58,
    FM_REG_59,
    FM_REG_5A,
    FM_REG_5B,
    FM_REG_5C,
    FM_REG_5D,
    FM_REG_5E,
    FM_REG_5F,
	FM_REG_60,
    FM_REG_61,
    FM_REG_62,
    FM_REG_63,
};

#endif // _REG_FM_BEST3003_H_
