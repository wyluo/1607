#include "bwifi_interface.h"
#include "hal_trace.h"
#include "wifi_rc_config.h"

#define RATE_CFG_INDEX                     20
#define RATE_RETRY_INDEX                   19
#define RATE_DCM_INDEX                     6
#define RATE_MID_INDEX                     6
#define RATE_CFG_LEN                       4
#define RATE_RETCRY_LEN                    1
#define RATE_DCM_LEN                       1
#define RATE_MID_LEN                       1
#define RATE_MID_ENABLE                    0x40
#define RATE_DCM_ENABLE                    0x80

#define RATE_STEP0                         0
#define RATE_STEP1                         1
#define RATE_STEP2                         2
#define RATE_STEP3                         3

#define WIFI_BANDWIDTH_20M                 0
#define WIFI_BANDWIDTH_40M                 1
#define WIFI_BANDWIDTH_80M                 2

#define WIFI_HE_GI_TYPE_0_8                1
#define WIFI_HE_GI_TYPE_3_2                0

#define RATE_MCS(n)                        (n)
#define RATE_S_GI                          WIFI_HE_GI_TYPE_0_8
#define RATE_DCM_EN                        1
#define RATE_DCM_DIS                       0

#define RATE_BANDWIDTH                     WIFI_BANDWIDTH_20M

//mcs3 mcs3 dcm 0x90919313

#define RATE_STEP_N_OFT(step)             (step * 8)

//bit0-bit3 for mcs config
#define RATE_STEP_N_MCS_OFT(step)         ((RATE_STEP_N_OFT(step)) + 0)
#define RATE_STEP_N_MCS_MSK(step)         (0xf << RATE_STEP_N_MCS_OFT(step))
#define RATE_STEP_N_MCS_SET(step, value)  ((RATE_STEP_N_MCS_MSK(step)) & (value << RATE_STEP_N_MCS_OFT(step)) )

//bit4-bit5 for bandwidth config
#define RATE_STEP_N_BW_OFT(step)           ((RATE_STEP_N_OFT(step)) + 4)
#define RATE_STEP_N_BW_MSK(step)           (0x3 << RATE_STEP_N_BW_OFT(step))
#define RATE_STEP_N_BW_SET(step, value)    ((RATE_STEP_N_BW_MSK(step)) & (value << RATE_STEP_N_BW_OFT(step)))

//bit6 for s-gi config
#define RATE_STEP_N_GI_OFT(step)           ((RATE_STEP_N_OFT(step)) + 6)
#define RATE_STEP_N_GI_MSK(step)           (0x1 << RATE_STEP_N_GI_OFT(step))
#define RATE_STEP_N_GI_SET(step, value)    ((RATE_STEP_N_GI_MSK(step)) & (value << RATE_STEP_N_GI_OFT(step)))

//bit7 for dcm config
#define RATE_STEP_N_DCM_OFT(step)          ((RATE_STEP_N_OFT(step)) + 7)
#define RATE_STEP_N_DCM_MSK(step)          (0x1 << RATE_STEP_N_DCM_OFT(step))
#define RATE_STEP_N_DCM_SET(step, value)   ((RATE_STEP_N_DCM_MSK(step)) & (value << RATE_STEP_N_DCM_OFT(step)))

//rate retry for rate step
#define RATE_STEP_N_RETRY_OFT(step)         (step * 2)
#define RATE_STEP_N_RETRY_MSK(step)         (0x3 << (RATE_STEP_N_RETRY_OFT(step)))
#define RATE_STEP_N_RETRY_SET(step, value)  (value << RATE_STEP_N_RETRY_OFT(step))
#define RATE_RETYR_N(n)                     (n)

uint32_t vow_get_rate_cfg_value(void)
{
    uint32_t value = 0;
    value |= RATE_STEP_N_MCS_SET(RATE_STEP0, RATE_MCS(5));
    value |= RATE_STEP_N_BW_SET(RATE_STEP0, RATE_BANDWIDTH);
    value |= RATE_STEP_N_GI_SET(RATE_STEP0, RATE_S_GI);
    value |= RATE_STEP_N_DCM_SET(RATE_STEP0, RATE_DCM_DIS);

    value |= RATE_STEP_N_MCS_SET(RATE_STEP1, RATE_MCS(3));
    value |= RATE_STEP_N_BW_SET(RATE_STEP1, RATE_BANDWIDTH);
    value |= RATE_STEP_N_GI_SET(RATE_STEP1, RATE_S_GI);
    value |= RATE_STEP_N_DCM_SET(RATE_STEP1, RATE_DCM_DIS);

    value |= RATE_STEP_N_MCS_SET(RATE_STEP2, RATE_MCS(2));
    value |= RATE_STEP_N_BW_SET(RATE_STEP2, RATE_BANDWIDTH);
    value |= RATE_STEP_N_GI_SET(RATE_STEP2, RATE_S_GI);
    value |= RATE_STEP_N_DCM_SET(RATE_STEP2, RATE_DCM_DIS);

    value |= RATE_STEP_N_MCS_SET(RATE_STEP3, RATE_MCS(1));
    value |= RATE_STEP_N_BW_SET(RATE_STEP3, RATE_BANDWIDTH);
    value |= RATE_STEP_N_GI_SET(RATE_STEP3, RATE_S_GI);
    value |= RATE_STEP_N_DCM_SET(RATE_STEP3, RATE_DCM_DIS);

    TRACE(0,"####config rate value =0x%x", value);
    return value;
}

/*
    the packet tx 8 times,
    the first one + 7 retry, if retry < 7, the low rate will retry more times,
    until retry count used up.
*/
uint8_t vow_get_rate_retry_value(void)
{
    uint8_t value = 0;
    value |= RATE_STEP_N_RETRY_SET(RATE_STEP0, RATE_RETYR_N(0));
    value |= RATE_STEP_N_RETRY_SET(RATE_STEP1, RATE_RETYR_N(1));
    value |= RATE_STEP_N_RETRY_SET(RATE_STEP2, RATE_RETYR_N(1));
    value |= RATE_STEP_N_RETRY_SET(RATE_STEP3, RATE_RETYR_N(1));

    TRACE(0,"####config rate retry value =0x%x", value);
    return value;
}

void vow_user_config_mid_en(int sta_ap_type)
{
    uint32_t value  = 0;
    if (sta_ap_type == WIFI_STA_MODE) {
        value = RATE_MID_ENABLE;
        bwifi_set_vif_info(WIFI_STA_MODE, RATE_MID_INDEX, RATE_MID_LEN, &value);
    } else if (sta_ap_type == WIFI_SOFTAP_MODE) {
        value = RATE_MID_ENABLE;
        bwifi_set_vif_info(WIFI_SOFTAP_MODE, RATE_MID_INDEX, RATE_MID_LEN, &value);
    }
}

void vow_user_config_rate_policy(int sta_ap_type)
{

    static uint32_t value  = 0;
    if (sta_ap_type == WIFI_STA_MODE) {
        value = vow_get_rate_cfg_value();
        bwifi_set_vif_info(WIFI_STA_MODE, RATE_CFG_INDEX, RATE_CFG_LEN, &value);

        value = vow_get_rate_retry_value();
        bwifi_set_vif_info(WIFI_STA_MODE, RATE_RETRY_INDEX, RATE_RETCRY_LEN, &value);

    } else if (sta_ap_type == WIFI_SOFTAP_MODE) {
        value = vow_get_rate_cfg_value();
        bwifi_set_vif_info(WIFI_SOFTAP_MODE, RATE_CFG_INDEX, RATE_CFG_LEN, &value);

        value = vow_get_rate_retry_value();
        bwifi_set_vif_info(WIFI_SOFTAP_MODE, RATE_RETRY_INDEX, RATE_RETCRY_LEN, &value);
    } else if (sta_ap_type == WIFI_P2P_MODE) {
        value = vow_get_rate_cfg_value();
        bwifi_set_vif_info(WIFI_P2P_MODE, RATE_CFG_INDEX, RATE_CFG_LEN, &value);

        value = vow_get_rate_retry_value();
        bwifi_set_vif_info(WIFI_P2P_MODE, RATE_RETRY_INDEX, RATE_RETCRY_LEN, &value);

    }
}

