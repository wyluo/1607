#include "hal_trace.h"
#include "string.h"
#include "stdlib.h"
#include "hal_bootmode.h"
#include "hal_phyif.h"
#include "net_misc.h"
#include "factory_user_api.h"
#include "hal_cmu.h"
#include "hal_analogif.h"
#include "cmsis_os.h"
#include "pmu.h"
#include "wifi_drv.h"
#include "atomic_cm.h"
#include "wifi_drv_cali_power.h"
#include "wifi_drv_cali_common.h"
#ifdef NEW_NV_RECORD_ENABLED
#include "nvrecord_dev.h"
#endif
#include "wifi_drv_nonsig.h"

extern int wifi_get_rate_map_index(void);

#ifdef __RF_TRACE_BY_SPRINTF__

#define WIFI_TRACE_BUF_SIZE 1024
static char g_trace_buffer[WIFI_TRACE_BUF_SIZE];

#define RF_TRACE(str, ...)      \
    do {                            \
        if (str) {  \
            char *p = g_trace_buffer;   \
            int buf_size = WIFI_TRACE_BUF_SIZE; \
            int trace_len = strlen(p);  \
            if (trace_len >= WIFI_TRACE_BUF_SIZE - 2) /* reserve 2 bytes for \n and \0 */   \
                break;  \
            p += trace_len; \
            buf_size -= trace_len;  \
            if (p != g_trace_buffer) {  \
                *p++ = '\n';    \
                buf_size--; \
            }   \
            snprintf(p, buf_size, str, ##__VA_ARGS__);  \
        }   \
    } while (0)
#else
#define RF_TRACE(str, ...) TRACE(0, str, ##__VA_ARGS__)
#endif

void rf_wifi_trace_callback(char *resp, size_t rsp_size)
{
#ifdef DEBUG_RF_LONG_TRACE
    char *str = g_trace_buffer;
    TRACE(0, "[%s]: %d", __FUNCTION__, __LINE__);
    TRACE(0, "%s", g_trace_buffer);
    char tmp[128];
    int beg = 0;
    for (int end = 0; end < strlen(g_trace_buffer);) {
        if (*str == '\n') {
            memset(tmp, 0, 128);
            int j = 0;
            for (int i = beg; i <= end; i++)
                tmp[j++] = g_trace_buffer[i];
            end++;
            beg = end;
            TRACE(0, "tmp:  %s", tmp);
        } else {
            end++;
        }
        str++;
    }
#endif

#ifdef __RF_TRACE_BY_SPRINTF__
    if (resp) {
        strncpy(resp, g_trace_buffer, rsp_size);
        resp[rsp_size - 1] = '\0';
        memset(g_trace_buffer, 0, WIFI_TRACE_BUF_SIZE);
    }
#endif
}

// g_wifi_cali_enable_flag
#ifndef WIFI_CALI_EN_FLG_GAIN_TEMPRTR_COMP
#define WIFI_CALI_EN_FLG_GAIN_TEMPRTR_COMP     (1 << 0)
#endif
#ifndef WIFI_CALI_EN_FLG_STEP3_BY_TEMPRTR
#define WIFI_CALI_EN_FLG_STEP3_BY_TEMPRTR      (1 << 1)
#endif
// end g_wifi_cali_enable_flag

enum RF_TEST_MODE {
    TEST_MACBYP_MODE_IDLE              = 0,
    TEST_MACBYP_MODE_RX                = 1,
    TEST_MACBYP_MODE_TX_SINGLE         = 2,
    TEST_MACBYP_MODE_TX_CONTINUOUS     = 3,
    TEST_TX_TONE                       = 4,
    TEST_RX_TONE                       = 5,
    TEST_MEM_TX                        = 6,
    TEST_MEM_RX_DUMP                   = 7,
    TEST_MEM_LOOP_DUMP                 = 8,
    TEST_MAC_TX                        = 9,
    TEST_MAC_RX                        = 10,//0xa
    TEST_TRIANGLE_SEND                 = 11,//0xb
    TEST_AMPDU_CONTINUOUS              = 12,//0xc
    TEST_DC_TONE                       = 13,//0xd
    TEST_TX_SEND_SUSPEND               = 14,//0xe
    TEST_TX_SEND_RESUME                = 15,//0xf
    TEST_MAC_TX_UNICAST                = 16,//0x10
    TEST_NUM                           = 16,
};

enum RF_BANDWIDTH {
    RF_BAND_20M = 20,
    RF_BAND_40M = 40,
    RF_BAND_80M = 80,
    RF_BAND_160M = 160,
    RF_BAND_NUM,
};

enum RF_PAKT_FORMAT {
    RF_FORMAT_NON_HT =0,
    RF_FORMAT_NON_HT_DUP_OFDM =1,
    RF_FORMAT_HT_MM =2,
    RF_FORMAT_HT_GF =3,
    RF_FORMAT_VHT =4,
    RF_FORMAT_HE_SU =5,
    RF_FORMAT_HE_MU =6,
    RF_FORMAT_HE_EXT_SU =7,
    RF_FORMAT_HE_TB =8,
    RF_FORMAT_NUM,
};

/**
 * must sync event.
 * No variables used, only identifying events that need to be synchronized.
 */
enum rf_cmd_sync_type {
    RF_CMD_TEST_SYNC_NONE = 0,
    RF_CMD_TEST_SYNC_MODE,
    RF_CMD_TEST_SYNC_SET_CHANNEL,
    RF_CMD_TEST_SYNC_SET_BW,
    RF_CMD_TEST_SYNC_SET_RATE,
    RF_CMD_TEST_SYNC_FRAME_INTERVAL,
    RF_CMD_TEST_SYNC_FRAME_LEN,

    RF_CMD_SYNC_TEST_NUM,
};

enum RF_HE_TB_RU {
    RF_RU_TB_26_TONE_0 = 0,
    RF_RU_TB_26_TONE_1 = 1,
    RF_RU_TB_26_TONE_2 = 2,
    RF_RU_TB_26_TONE_3 = 3,
    RF_RU_TB_26_TONE_4 = 4,
    RF_RU_TB_26_TONE_5 = 5,
    RF_RU_TB_26_TONE_6 = 6,
    RF_RU_TB_26_TONE_7 = 7,
    RF_RU_TB_26_TONE_8 = 8,
    RF_RU_TB_52_TONE_37 = 37,
    RF_RU_TB_52_TONE_38 = 38,
    RF_RU_TB_52_TONE_39 = 39,
    RF_RU_TB_52_TONE_40 = 40,
    RF_RU_TB_106_TONE_53 = 53,
    RF_RU_TB_106_TONE_54 = 54,
    RF_RU_TB_242_TONE_61 = 61,

};

enum RF_HE_EXT_SU_RU {
    RF_RU_EXT_SU_242_TONE_0 = 0,
    RF_RU_EXT_SU_106_TONE_1 = 1,
};

/* ch: 1, 7, 13 */
#define WIFI_RF_OLD_CHANNEL_2G_MODE false
/* ch: 1, 4, 9, 13 */
#define WIFI_RF_NEW_CHANNEL_2G_MODE true

static bool wifi_rf_new_ch_mode = WIFI_RF_OLD_CHANNEL_2G_MODE;

static void wifi_rf_set_new_channel_mode(void)
{
    wifi_rf_new_ch_mode = WIFI_RF_NEW_CHANNEL_2G_MODE;
    RF_TRACE("success:set channel mode");
}

static POSSIBLY_UNUSED bool wifi_rf_is_new_channel_mode(void)
{
    return wifi_rf_new_ch_mode;
}

#define RF_CMD_SYNC_STATE_NONE (0)
#define RF_CMD_SYNC_STATE_IN (1)

static uint32_t g_sync_stat = RF_CMD_SYNC_STATE_NONE;

uint32_t wifi_rf_get_sync_state(void)
{
    return g_sync_stat;
}

void wifi_rf_clear_sync_state(void)
{
    atomic_clr32(&g_sync_stat, RF_CMD_SYNC_STATE_IN);
}

static int wifi_rf_wait_sync_finish(void)
{
    uint8_t single_time = 10;
    uint16_t wait_timeout = 1000;
    uint16_t wait_cnt = 0;
    int ret = 0;

    atomic_set32(&g_sync_stat, RF_CMD_SYNC_STATE_IN);

    while (g_sync_stat != RF_CMD_SYNC_STATE_NONE) {
        osDelay(single_time);
        wait_cnt++;
        if (wait_cnt * single_time > wait_timeout) {
            RF_TRACE("failed! cmd timeout");
            ret = -1;
            break;
        }
    }

    return ret;
}

POSSIBLY_UNUSED  static uint8_t rf_test_band = BAND_2G4;

extern int wifi_rwnx_set_sa_addr(uint8_t* sa_addr);
extern int wifi_rwnx_set_da_addr(uint8_t* da_addr);
extern int wifi_rwnx_set_own_addr(uint8_t* own_addr);
extern int wifi_rwnx_set_dst_addr(uint8_t* dst_addr);
extern void wifi_rwnx_get_mac_rx_status(char *results, uint16_t size);
extern void wifi_rwnx_get_mac_tx_status(char *results, uint16_t size);
extern void wifi_rwnx_mac_trx_statistic_clr(void);
extern volatile uint32_t* gp_rw_test_reg;            //0x200001a8
extern volatile uint32_t* gp_rw_test_tx_cfg;         //0x200001ac
extern volatile uint32_t* gp_rw_test_flag;           //0x200001b0
extern volatile uint32_t* gp_rw_test_he_tb_ext;      //0x200001b4

extern volatile uint32_t* gp_channel_control;
extern volatile uint32_t* gp_bandwidth_control;
extern volatile uint32_t* gp_format_rate_control;
extern volatile uint32_t* gp_frame_interval_control;
extern volatile uint32_t* gp_frame_len_control;
extern volatile uint32_t* gp_triangle_step;
extern volatile uint32_t* gp_triangle_gain;

static volatile uint32_t* wifi_rf_rx_clear = (volatile uint32_t*)0x72c60000;
static volatile uint32_t* wifi_rf_rx_count = (volatile uint32_t*)0x72c60080;
static uint16_t mac_rx_flag = 0;
static volatile unsigned short wifi_rf_freq_offset = (volatile unsigned short)0x3010;

typedef struct {
        unsigned short calib_tx_power[9];
        unsigned short temperature;
        unsigned short freq_cal;
        unsigned short config_tx_flags;
}calib_param_t;

typedef struct {
        unsigned short calib_tx_power_5G[26];
        unsigned short temperature_5G;
        unsigned short freq_cal;
        unsigned short config_tx_flags;
}calib_param_5G_t;
calib_param_t    g_calib_param = {0};
calib_param_5G_t g_calib_5G_param = {0};

#ifdef __RF_DIG_GAIN_USED__
#include "wifi_drv_cali_power.h"
extern WIFI_DRV_GLOBAL g_wfdrv;

static void wifi_rf_config_tx_power_2g_new_mode(void)
{
    int i;
    uint8_t offset_2g = WIFI_RF_11N_2G4_POWER_CALI_OFFSET - 1;

    /* calib channel: 1, 4, 9, 13 */

    for (i = 0; i < 2; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_param.calib_tx_power[offset_2g];
    }

    for (i = 2; i < 4; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_param.calib_tx_power[offset_2g + 1];
    }

    for (i = 4; i < 7; i++) {
        g_wfdrv.cali_tx_power_val[i] = (g_calib_param.calib_tx_power[offset_2g + 1] +
                                        g_calib_param.calib_tx_power[offset_2g + 2]) / 2;
    }

    for (i = 7; i < 10; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_param.calib_tx_power[offset_2g + 2];
    }

    for (i = 10; i < 14; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_param.calib_tx_power[offset_2g + 3];
    }
}

static void wifi_rf_config_tx_power_2g_old_mode(void)
{
    int i;
    uint8_t offset_2g = WIFI_RF_11N_2G4_POWER_CALI_OFFSET;

    /* calib channel: 1, 7, 13 */

    for (i = 0; i < 2; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_param.calib_tx_power[offset_2g];
    }

    for (i = 2; i < 5; i++) {
        g_wfdrv.cali_tx_power_val[i] = (g_calib_param.calib_tx_power[offset_2g] +
                                        g_calib_param.calib_tx_power[offset_2g + 1]) / 2;
    }

    for (i = 5; i < 8; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_param.calib_tx_power[offset_2g + 1];
    }

    for (i = 8; i < 11; i++) {
        g_wfdrv.cali_tx_power_val[i] = (g_calib_param.calib_tx_power[offset_2g + 1] +
                                        g_calib_param.calib_tx_power[offset_2g + 2]) / 2;
    }

    for(i = 11; i < 14; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_param.calib_tx_power[offset_2g + 2];
    }
}

int wifi_rf_config_tx_power_2g(void)
{
    if (wifi_rf_is_new_channel_mode())
        wifi_rf_config_tx_power_2g_new_mode();
    else
        wifi_rf_config_tx_power_2g_old_mode();

    g_wfdrv.cali_tx_power =(uint16_t *)&g_wfdrv.cali_tx_power_val;
    if(g_wfdrv.cali_tx_power != NULL)
       RF_TRACE("###################power load success !");

    g_wfdrv.cali_tx_power_type = 0;
    RF_TRACE("wifi_rf_config_tx_power: %p",g_wfdrv.cali_tx_power_val);

    return 0;
}

int wifi_rf_config_tx_power_5g(void)
{
    int i;

    if (g_calib_5G_param.config_tx_flags != 0) {
         for (i = 0; i < BAND_5G_CALIB_NUM; i++) {
            g_wfdrv.cali_tx_power_val_5g[i] = g_calib_5G_param.calib_tx_power_5G[i + 13];
         }

         for (i= 0; i < BAND_5G_CALIB_NUM; i++) {
             RF_TRACE("power_5G[%d] = 0x%04x", i , g_wfdrv.cali_tx_power_val_5g[i]);
         }

         g_wfdrv.cali_tx_power_5g =(uint16_t *)&g_wfdrv.cali_tx_power_val_5g;
         if(g_wfdrv.cali_tx_power_5g != NULL)
             RF_TRACE("###################power 5g load success !");
    } else {
        g_wfdrv.cali_tx_power_5g = NULL;
        return -1;
    }
    return 0;
}

int wifi_rf_temp_calibration_open()
{
    int ret = 0;

    if (g_calib_param.config_tx_flags == 1 ||
        g_calib_param.config_tx_flags == 2) {
        ret = wifi_rf_config_tx_power_2g();
        if (0 != ret) {
            RF_TRACE("fail:power is not correct");
            return -1;
        }
    }

    if (g_calib_5G_param.config_tx_flags == 1) {
        ret = wifi_rf_config_tx_power_5g();
        if(0 != ret){
            RF_TRACE("fail:power is not correct");
            return -1;
        }
    }

    wifi_drv_power_set_calib(true);
    RF_TRACE("success: power load into mem success");
    return 0;
}
#endif

static int mystrcmp(const char* str1, const char* str2)
{
    int ret = 0;
    if(!str1 || !str2)
    {
        //RF_TRACE("mymemcpy NULL pointer ....");
        return -1;
    }
    while(!(ret=*(unsigned char*)str1-*(unsigned char*)str2) && *str1)
    {
        str1++;
        str2++;
    }
    if (ret < 0)
    {
        return -1;
    }
    else if (ret > 0)
    {
        return 1;
    }
    return 0;
}

#if 0
static uint32_t StringToHex(char *str, unsigned char *out, unsigned int *outlen)
{
    char *p = str;
    char high = 0, low = 0;
    int tmplen = strlen(p), cnt = 0;
    uint32_t result = 0;
    tmplen = strlen(p);

    while(cnt < (tmplen / 2))
    {
        high = ((*p > '9') && ((*p <= 'F') || (*p <= 'f'))) ? *p - 48 - 7 : *p - 48;
        low = (*(++ p) > '9' && ((*p <= 'F') || (*p <= 'f'))) ? *(p) - 48 - 7 : *(p) - 48;
        out[cnt] = ((high & 0x0f) << 4 | (low & 0x0f));
        p ++;
        result |= out[cnt] << (cnt *8);
        cnt ++;
    }


    if(tmplen % 2 != 0)
    {
        out[cnt] = ((*p > '9') && ((*p <= 'F') || (*p <= 'f'))) ? *p - 48 - 7 : *p - 48;
        result |= out[cnt] << (cnt *8);
    }

    if (outlen != NULL)
        *outlen = tmplen / 2 + tmplen % 2;

    return result;
}
#endif

int wifi_rf_test_mode(enum RF_TEST_MODE mode)
{
    uint32_t value = 0;
    if (mode > TEST_NUM) {
        RF_TRACE("fail:the rf test mode is error");
    }
#if __WIFI_BAND__ == WIFI_BAND_2G_ONLY
    if ((*gp_channel_control & 0xffff) > 14) {
        *gp_channel_control &= ~(0x7ffff << 0);
        *gp_channel_control |= 0x7;
    }
#endif

#if __WIFI_BAND__ == WIFI_BAND_5G_ONLY
    if ((*gp_channel_control & 0xffff) < 34) {
        *gp_channel_control &= ~(0x7ffff << 0);
        *gp_channel_control |= (0xA1 | (0x1 << 16));
    }
#endif
    value = *gp_rw_test_reg;
    value &= ~(0x1f << 0);

    if (mode == TEST_MACBYP_MODE_IDLE) {
        value |= (0x0 << 0);
    } else if (mode == TEST_MACBYP_MODE_RX){
        value |= (0x1 << 0);
        mac_rx_flag = 0;
        RF_TRACE("success:wifi enter rx mode");
    } else if (mode == TEST_MACBYP_MODE_TX_SINGLE){
        value |= (0x2 << 0);
        RF_TRACE("success:wifi enter tx mode");
    } else if (mode == TEST_MACBYP_MODE_TX_CONTINUOUS){
        value |= (0x3 << 0);
    } else if (mode == TEST_TX_TONE){
        value |= (0x4 << 0);
    } else if (mode == TEST_RX_TONE){
        value |= (0x5 << 0);
    } else if (mode == TEST_MEM_TX){
        value |= (0x6 << 0);
    } else if (mode == TEST_MEM_RX_DUMP){
        value |= (0x7 << 0);
    } else if (mode == TEST_MEM_LOOP_DUMP){
        value |= (0x8 << 0);
    } else if (mode == TEST_MAC_TX){
        value |= (0x9 << 0);
    } else if (mode == TEST_MAC_RX){
        value |= (0xa << 0);
        mac_rx_flag = 1;
    } else if (mode == TEST_TRIANGLE_SEND){
        value |= (0xb << 0);
    } else if (mode == TEST_DC_TONE){
        value |= (0xd << 0);
    } else if (mode == TEST_TX_SEND_SUSPEND){
        value |= (0xe << 0);
    } else if (mode == TEST_TX_SEND_RESUME){
        value |= (0xf << 0);
    } else if (mode == TEST_MAC_TX_UNICAST){
        value |= (0x10 << 0);
    } else {
        RF_TRACE("fail:not support this rf test mode");
    }
    *gp_rw_test_reg = value | (1 << 31);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("*gp_rw_test_reg(%p) = 0x%08x", gp_rw_test_reg,*gp_rw_test_reg);
    return 0;
}



int wifi_rf_set_bandwidth(enum RF_BANDWIDTH  width)
{
    uint32_t value = 0;
    if (width > RF_BAND_NUM) {
        RF_TRACE("fail:the rf test bandwidth is't support");
    }

    value = *gp_bandwidth_control;
    value &= ~(0xf);

    if (width == RF_BAND_20M) {
        value |= 0x0;
    } else if (width == RF_BAND_40M) {
        value |= 0x1;
    } else if (width == RF_BAND_80M) {
        value |= 0x2;
    } else if (width == RF_BAND_160M) {
        value |= 0x3;
    } else {
        RF_TRACE("fail:not support this rf test bandwidth =%d",width);
    }
    *gp_bandwidth_control = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("sucess:set band success. *gp_bandwidth_control(%p) = 0x%08x", gp_bandwidth_control,*gp_bandwidth_control);
    return 0;
}

int wifi_rf_set_format(enum RF_PAKT_FORMAT format)
{
    uint32_t value = 0;
    if (format > RF_FORMAT_NUM) {
        RF_TRACE("fail:the rf test format is error");
    }

    value = *gp_format_rate_control;
    value &= ~(0xffff << 16);

    if (format == RF_FORMAT_NON_HT) {
        value |= (0x0 << 16);
    } else if (format == RF_FORMAT_NON_HT_DUP_OFDM) {
        value |= (0x1 << 16);
    } else if (format == RF_FORMAT_HT_MM) {
        value |= (0x2 << 16);
    } else if (format == RF_FORMAT_HT_GF) {
        value |= (0x3 << 16);
    } else if (format == RF_FORMAT_VHT) {
        value |= (0x4 << 16);
    } else if (format == RF_FORMAT_HE_SU) {
        value |= (0x5 << 16);
    } else if (format == RF_FORMAT_HE_MU) {
        value |= (0x6 << 16);
    } else if (format == RF_FORMAT_HE_EXT_SU) {
        value |= (0x7 << 16);
    } else if (format == RF_FORMAT_HE_TB) {
        value |= (0x8 << 16);
    } else {
        RF_TRACE("fail:not support this rf test format =%d",format);
    }
    *gp_format_rate_control = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("sucess:set format sucess.*gp_format_rate_control(%p) = 0x%08x", gp_format_rate_control,*gp_format_rate_control);
    return 0;
}

int wifi_rf_set_rate_only(int index)
{
    uint32_t value = 0;
    if (index < 0) {
        RF_TRACE("fail: the rate index is error");
        return -1;
    }

    value = *gp_format_rate_control;
    value &= ~(0xffff);
    value |= (index & 0xffff);
    *gp_format_rate_control = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("*gp_format_rate_control(%p) = 0x%08x", gp_format_rate_control,*gp_format_rate_control);
    RF_TRACE("success:Set rate sucess index = %d\n",index);
    return 0;
}

int wifi_rf_set_format_rate(int index)
{
    uint32_t value_h = 0;
    uint32_t value_l = 0;
    enum RF_PAKT_FORMAT format;
    int index_map;

    if (index >= 0 && index < 4) {
        index_map = index;
    } else if (index >= 6 && index < 14) {
        if (index == 6)
            index_map = 11;
        else if (index == 7)
            index_map = 15;
        else if (index == 8)
            index_map = 10;
        else if (index == 9)
            index_map = 14;
        else if (index == 10)
            index_map = 9;
        else if (index == 11)
            index_map = 13;
        else if (index == 12)
            index_map = 8;
        else
            index_map = 12;
    } else if (index >= 14 && index < 22) {
        index_map = index + 18;
    } else if (index >= 22 && index < 32) {
        index_map = index + 42;
    } else if (index >= 32 && index < 44) {
        index_map = index + 48;
    } else if (index >= 44 && index < 47) {//RF_FORMAT_HE_EXT_SU
        index_map = index + 68;
    } else if (index >= 47 && index < 59) {//RF_FORMAT_HE_TB
        index_map = index + 81;
    } else {
        RF_TRACE("fail:the FormatAndRate index is error");
        return -1;
    }


    format = ((index_map >> 4) & 0xf);

    if (format == RF_FORMAT_NON_HT) {
        value_h |= (0x0 << 16);
    } else if (format == RF_FORMAT_NON_HT_DUP_OFDM) {
        value_h |= (0x1 << 16);
    } else if (format == RF_FORMAT_HT_MM) {
        value_h |= (0x2 << 16);
    } else if (format == RF_FORMAT_HT_GF) {
        value_h |= (0x3 << 16);
    } else if (format == RF_FORMAT_VHT) {
        value_h |= (0x4 << 16);
    } else if (format == RF_FORMAT_HE_SU) {
        value_h |= (0x5 << 16);
    } else if (format == RF_FORMAT_HE_MU) {
        value_h |= (0x6 << 16);
    } else if (format == RF_FORMAT_HE_EXT_SU) {
        value_h |= (0x7 << 16);
    } else if (format == RF_FORMAT_HE_TB) {
        value_h |= (0x8 << 16);
    } else {
        RF_TRACE("fail:not support this rf test format =%d",format);
    }

    value_l |= (index_map & 0xf);
    *gp_format_rate_control = value_h | value_l;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("*gp_format_rate_control(%p) = 0x%08x", gp_format_rate_control,*gp_format_rate_control);

    RF_TRACE("success:set FormatAndRate sucess index = %d\n",index);

    return 0;
}

int wifi_rf_set_dpd_status(int status)
{
    uint32_t value = 0;
    value = *gp_rw_test_reg;
    value &= ~(0xf << 27);
    value |= (status << 27);
    *gp_rw_test_reg = value | (1 << 31);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:set dpd status sucess status = %d\n",status);
    return 0;
}

int wifi_rf_set_band(int band)
{
    uint32_t value = 0;
    value = *gp_rw_test_reg;
    value &= ~(0xf << 28);
    value |= (band << 28);
    *gp_rw_test_reg = value | (1 << 31);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:set band sucess band = %d\n",band);
    return 0;
}

int wifi_rf_set_temp_calib_config(int config)
{
    uint32_t value = 0;
    value = *gp_rw_test_reg;
    value &= ~(0x1 << 30);
    value |= (config << 30);
    *gp_rw_test_reg = value | (1 << 31);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:set rfpll config sucess config = %d\n",config);
    return 0;
}

int wifi_rf_test_enable(int config)
{
    uint32_t value = 0;
    value = *gp_rw_test_reg;
    value &= ~(0x1 << 31);
    value |= (config << 31);
    *gp_rw_test_reg = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:enable wifi rf test = %d\n",config);
    return 0;
}


int wifi_rf_set_precomp_config(int config)
{
    uint32_t value = 0;
    value = *gp_rw_test_reg;
    value &= ~(0x1 << 29);
    value |= (config << 29);
    *gp_rw_test_reg = value | (1 << 31);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:set precomp config sucess config = %d\n",config);
    return 0;
}

int wifi_rf_set_length_of_frame(int frame_len)
{
    uint32_t val_u32 = 0;
    val_u32 = HW_READ_REG(gp_frame_len_control);
    val_u32 &= ~(0xffff << 0);
    val_u32 |= ((frame_len & 0xffff) << 0) | (1 << 31);//[31]enable ; [15:0]frame_len;
    HW_WRITE_REG(gp_frame_len_control, val_u32);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:set frame len success frmae_len= 0x%04x", frame_len);
    return 0;
}

int wifi_rf_get_length_of_frame(void)
{
    RF_TRACE("success:get frame len sucess frmae_len= 0x%04x",(HW_READ_REG(gp_frame_len_control)) & 0xffff );
    return 0;
}

int wifi_rf_set_interval_of_frame(int interval)
{
    uint32_t value = 0;
    value = *gp_frame_interval_control;
    value &= ~(0xffff << 0);
    value |= (interval << 0) | (0x1 << 31);
    *gp_frame_interval_control = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:set interval sucess interval= 0x%04x", interval);
    return 0;
}

int wifi_rf_get_interval_of_frame(void)
{
    uint32_t value = 0;
    value = *gp_frame_interval_control;
    value = (value >> 0) & 0xffff;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:get interval sucess interval= 0x%04x",value);
    return 0;
}

int wifi_rf_set_sync_rx_dump(void)
{
    uint32_t value = 0;
    value = *gp_rw_test_flag;
    value &= ~(0x1 << 31 | 0x1 << 28);
    value |= (0x1 << 31);
    value |= (0x1 << 28);
    *gp_rw_test_flag = value;
    RF_TRACE("success:set rx dump sucess gp_rw_test_flag= 0x%8x", *gp_rw_test_flag);
    return 0;
}

static uint32_t __wifi_rf_get_powerlevel(uint32_t *cali_base)
{
    int mode = wifi_get_rate_map_index();
    struct wifi_pwr_cali_reg_offset reg_offset = {0};
    uint32_t cali_val;

    wifi_get_power_cali_reg(mode, &reg_offset);

    cali_val = (WIFI_POWER_CALI_REG_READ(reg_offset.reg) &
                WIFI_POWER_CALI_REG_MASK ) >> (reg_offset.low_bit ? 0 : 13);

    *cali_base = HW_READ_REG(WIFI_POWER_CALI_VALUE_REG) & 0x1FFF;

    return cali_val;
}

int wifi_rf_set_powerlevel(int powerlevel)
{
    int mode = wifi_get_rate_map_index();
    struct wifi_pwr_cali_reg_offset reg_offset = {0};
    uint32_t cali_val, cali_base = 0;

    if (powerlevel <= 0 || powerlevel > 0x1fff) {
        RF_TRACE("fail:the powerlevel is not within the range (0~0x1fff)");
        return -1;
    }

    wifi_get_power_cali_reg(mode, &reg_offset);

    /* set default powerlevel to rate offset reg */
    cali_val = WIFI_POWER_CALI_REG_READ(reg_offset.reg);
    cali_val &= ~(WIFI_POWER_CALI_REG_MASK);
    cali_val |= (DEFALT_DIG_GAIN << (reg_offset.low_bit ? 0 : 13));
    WIFI_POWER_CALI_REG_WRITE(reg_offset.reg, cali_val);

    /* write powerlevel to power cali base reg */
    cali_val = HW_READ_REG(WIFI_POWER_CALI_VALUE_REG);
    cali_val &= ~(0x1FFF << 0);
    cali_val |= (powerlevel & 0x1FFF);
    HW_WRITE_REG(WIFI_POWER_CALI_VALUE_REG, cali_val);

    cali_val = __wifi_rf_get_powerlevel(&cali_base);

    RF_TRACE("success:set powerlvel: 0x%x", cali_base);
    return 0;
}

uint32_t wifi_rf_get_powerlevel()
{
    uint32_t cali_base = 0;
    uint32_t cali_val = __wifi_rf_get_powerlevel(&cali_base);

    if (cali_val > 0x1fff) {
        RF_TRACE("fail:the powerlevel is out of range > max(0x1fff)");
        return 0;
    }

    RF_TRACE("success:get powerlvel: 0x%x", cali_base);
    return cali_val;
}

int wifi_rf_set_freq_offset(int freqoffset)
{
    uint16_t value = 0;
    if (freqoffset < 0 || freqoffset > 0x1ff) {
        RF_TRACE("fail:the freqoffset is not within the range(0~0x1ff)");
        return -1;
    }

    freqoffset &= 0x1ff;
    wfrf_read(wifi_rf_freq_offset, &value);

    value &= ~(0x1ff << 0);
    value |= (freqoffset << 0);

    wfrf_write(wifi_rf_freq_offset, value);
    RF_TRACE("success:set freqoffset : 0x%x", freqoffset);
    return 0;
}

int wifi_rf_get_freq_offset(void)
{
    uint16_t val = 0;
    wfrf_read(wifi_rf_freq_offset, &val);

    val &= 0x1ff;
    RF_TRACE("success:get freq offset : 0x%x", val);
    return val;
}

void wifi_rf_do_mem_read(volatile uint32_t addr)
{
    uint16_t reg_val = 0;
    uint32_t val = 0;

    if (addr < 0x3FFF) {//pmu
        wfrf_read((unsigned short)addr, &reg_val);
        RF_TRACE("##0x%04x = 0x%04x", addr, reg_val);
    } else if (addr > 0x10000000) {
        val = *(u32 *)addr;
        RF_TRACE("##0x%08x = 0x%08x", addr, (unsigned int)val);
    }
}

void wifi_rf_mem_read(char* argv[])
{
    volatile uint32_t addr;

    addr = strtoul(argv[2], NULL, 16);

    wifi_rf_do_mem_read(addr);
}

void wifi_rf_do_mem_write(volatile uint32_t addr, uint32_t val)
{
    uint32_t check_val = 0;
    uint16_t reg_val = 0;

    if (addr < 0x3FFF) {
        reg_val = (val & 0xffff);
        wfrf_write((unsigned short)addr, reg_val);
        wfrf_read((unsigned short)addr, &reg_val);
        RF_TRACE("##write 0x%08x=0x%08x done .(check 0x%04x)", addr, (unsigned short)val, reg_val);
    } else {
        *(u32 *)addr = val;
        check_val = *(u32 *)addr;
        RF_TRACE("##write 0x%08x=0x%08x done .(check 0x%08x) ", addr, (unsigned int)val, (unsigned int)check_val);
    }
}

int wifi_rf_mem_write(char* argv[])
{
    volatile uint32_t addr;
    uint32_t val;

    addr = strtoul(argv[2], NULL, 16);
    val = strtoul(argv[3], NULL, 16);

    wifi_rf_do_mem_write(addr, val);

    return 0;
}

int wifi_rf_rx_ack_statistic(void)
{
    if (0 == mac_rx_flag) {
        if (*wifi_rf_rx_count == 0) {
            RF_TRACE("error:chip did not receive the packet = %d", *wifi_rf_rx_count);
        return -1;
        }
        RF_TRACE("success:get current ack count = %d", *wifi_rf_rx_count);
    } else {
        if (wifi_Hook_cfg->mac_rx_cnt == 0) {
            RF_TRACE("error:chip did not receive the packet = %d", wifi_Hook_cfg->mac_rx_cnt);
            return -1;
        }
        RF_TRACE("success:get current mac_rx count = %d", wifi_Hook_cfg->mac_rx_cnt);
    }
    return 0;
}

int wifi_rf_set_rx_ack_statistic(void)
{
    if (0 == mac_rx_flag) {
        (*wifi_rf_rx_clear) |= (0x1 << 4);
        RF_TRACE("*wifi_rf_rx_clear(%p) = 0x%08x", wifi_rf_rx_clear, *wifi_rf_rx_clear);
        if (*wifi_rf_rx_count > 0) {
            RF_TRACE("fail:reset counter fail");
            return -1;
        }
        RF_TRACE("success:reset counter of rx counter=  %d", *wifi_rf_rx_count);
    } else {
        wifi_Hook_cfg->mac_rx_cnt = 0;
        RF_TRACE("mac_rx_clear wifi_rf_mac_rx_count = 0x%08x", wifi_Hook_cfg->mac_rx_cnt);
    }
    return 0;
}

int wifi_rf_get_mac_tx_status(void)
{
    char res[256] = {0};

    wifi_rwnx_get_mac_tx_status(res, sizeof(res));
    RF_TRACE("%s", res);

    return 0;
}

int wifi_rf_get_mac_rx_status(void)
{
    char res[256] = {0};

    wifi_rwnx_get_mac_rx_status(res, sizeof(res));
    RF_TRACE("%s", res);

    return 0;
}

void wifi_rf_mac_trx_statistic_clr(void)
{
    if (1 == mac_rx_flag) {
        (*wifi_rf_rx_clear) |= (0x1 << 4);
        RF_TRACE("*wifi_rf_rx_clear(%p) = 0x%08x", wifi_rf_rx_clear, *wifi_rf_rx_clear);
        if (*wifi_rf_rx_count > 0) {
            RF_TRACE("fail:reset counter fail");
        }
        RF_TRACE("success:reset counter of rx counter=  %d", *wifi_rf_rx_count);

        wifi_Hook_cfg->mac_rx_cnt = 0;
        RF_TRACE("mac_rx_clear wifi_rf_mac_rx_count = 0x%08x", wifi_Hook_cfg->mac_rx_cnt);
    }

    wifi_rwnx_mac_trx_statistic_clr();
}

void wifi_drv_set_tpc_level(uint16_t level)
{
    int ret = 0;
    if ((level < 0) || (level > 5)) {
        RF_TRACE("Error:level:%d out of TPC level range[0:5]", level);
    }
    ret = wifi_drv_set_tpc_level_1700(level);

    if (ret) {
        RF_TRACE("Set TPC level %d success", level);
    } else {
        RF_TRACE("Error set TPC level fail");
    }
}

int wifi_rf_set_channel(int channel, uint8_t band)
{
#if __WIFI_BAND__ == WIFI_BAND_2G_ONLY
    if (channel < 0 || channel > 14) {
        RF_TRACE("2g band fail:set channel =%d error", channel);
        return -1;
    }
#elif __WIFI_BAND__ == WIFI_BAND_5G_ONLY
    if (channel < 34 || channel > 177) {
        RF_TRACE("5g band fail: set channel =%d error", channel);
        return -1;
    }
#else
    if (channel < 0 || channel > 177) {
        RF_TRACE("dual band fail:set channel =%d error", channel);
        return -1;
    }
#endif

    *gp_channel_control &= ~(0x7ffff << 0);
    *gp_channel_control |= (channel & 0xffff);
    *gp_channel_control |= ((band & 0x7) << 16);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success:set channel =%d band:%d success", channel, band);

#ifdef FLASH_NV_FACTORY
    if (channel < 36) {
        rf_test_band = BAND_2G4;
        factory_section_wifi_band_status(BAND_2G4);
    } else if (channel > 14) {
        rf_test_band = BAND_5G;
        factory_section_wifi_band_status(BAND_5G);
    }
#endif

    return 0;
}

int wifi_rf_get_channel(void)
{
    RF_TRACE("success:get the current channel:%d band:%d", (*gp_channel_control & 0xffff),
            ((*gp_channel_control >> 16) & 0x7));

    return (*gp_channel_control & 0xffff);
}

int wifi_rf_enter_test_mode(void)
{
    RF_TRACE("success:set system enter rf test mdoe");
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
    pmu_reboot();
    while(1);
}

int wifi_rf_switch_uart_to_i2c(void)
{
    hal_iomux_set_i2c0();
    return 0;
}

int wifi_rf_switch_to_bt(void)
{
    extern int rwnx_nonsig_wifi_test(bool test_mode_en);
    return rwnx_nonsig_wifi_test(false);
}

#ifdef FLASH_NV_FACTORY
int channel_2_power_table_index(int ch)
{
    if (ch >= 36 && ch < 44)
        return 13;
    else if (ch >= 44 && ch < 52)
        return 14;
    else if (ch >= 52 && ch < 60)
        return 15;
    else if (ch >= 60 && ch < 100)
        return 16;
    else if (ch >= 100 && ch < 108)
        return 17;
    else if (ch >= 108 && ch < 116)
        return 18;
    else if (ch >= 116 && ch < 124)
        return 19;
    else if (ch >= 124 && ch < 132)
        return 20;
    else if (ch >= 132 && ch < 140)
        return 21;
    else if (ch >= 140 && ch < 149)
        return 22;
    else if (ch >= 149 && ch < 157)
        return 23;
    else if (ch >= 157 && ch < 165)
        return 24;
    else if (ch >= 165 && ch < 173)
        return 25;
    else if (ch >= 173 && ch <= 177)
        return 26;
    else {
        RF_TRACE("fail:channel %d is not cali channel!", ch);
        return -1;
    }

    return 0;
}

/*
 * two case:
 * 1. ch 1, 7, 13:    offset: ch1->idx6, ch7->idx7, ch13->idx8
 * 2. ch 1(1~2), 4(3~4), 9(8~10), 13(11~13): offset: ch1->idx5, ch4->idx6, ch9->idx7, ch13->idx8
 */
int wifi_rf_test_save_power_2g(int channel, uint16_t powerlevel)
{
    struct wifi_factory_data data = {0};
    int ret;

    data.power = powerlevel;

    if (wifi_rf_is_new_channel_mode()) {
        switch (channel) {
        case 1:
            data.index = 5;
            g_calib_param.calib_tx_power[5] = data.power;
            break;

        case 4:
            data.index = 6;
            g_calib_param.calib_tx_power[6] = data.power;
            break;

        case 9:
            data.index = 7;
            g_calib_param.calib_tx_power[7] = data.power;
            break;

        case 13:
            data.index = 8;
            g_calib_param.calib_tx_power[8] = data.power;
            break;

        default:
            RF_TRACE("fail:this channel %d does not require calibration", channel);
            return -1;
        }
    } else {
        switch (channel) {
        case 1:
            data.index = 6;
            g_calib_param.calib_tx_power[6] = data.power;
            break;

        case 7:
            data.index = 7;
            g_calib_param.calib_tx_power[7] = data.power;
            break;

        case 13:
            data.index = 8;
            g_calib_param.calib_tx_power[8] = data.power;
            break;

        default:
            RF_TRACE("fail:this channel %d does not require calibration", channel);
            return -1;
        }
    }

    ret = factory_section_save_data_to_flash(FLASH_WIFI_TX_POWER_CH, &data);
    return ret;
}

int wifi_rf_test_save_power_5g(int channel, uint16_t powerlevel)
{
    struct wifi_factory_data data = {0};
    int ret = 0;

    data.power = powerlevel;
    data.index = channel_2_power_table_index(channel);
    if (data.index <= 0)
        return -1;
    g_calib_5G_param.calib_tx_power_5G[data.index] = data.power;
    ret = factory_section_save_data_to_flash(FLASH_WIFI_TX_POWER_CH, &data);

    return ret;
}


int wifi_rf_save_wifi_power(void)
{
    int ret;
    uint32_t powerlevel;
    uint32_t cali_base = 0;
    uint32_t format_rate = *gp_format_rate_control;
    uint32_t bandwidth = *gp_bandwidth_control;

    /* calib in 11n, mcs7, 20M */
    if ((format_rate != 0x00020007) || (bandwidth != 0)) {
        RF_TRACE("save power, format rate or bandwidth error!");
        return -1;
    }

    powerlevel = __wifi_rf_get_powerlevel(&cali_base);
    if (cali_base <= 0 || cali_base > 0x1fff) {
        RF_TRACE("fail:the powerlevel 0x%x is not within the range (0~0x1fff)", cali_base);
        return -1;
    }

    if (powerlevel != DEFALT_DIG_GAIN) {
        RF_TRACE("oft powerlevel = 0x%x, do not allow save powerlevel", powerlevel);
        return -1;
    }

    int ch = wifi_rf_get_channel();
    if (ch < 36) {
        ret = wifi_rf_test_save_power_2g(ch, cali_base);
    } else if (ch > 14) {
        ret = wifi_rf_test_save_power_5g(ch, cali_base);
    }
    if (!ret) {
        RF_TRACE("success:save ch = %u, powerlevel = 0x%04x success!", ch, cali_base);
    } else {
        RF_TRACE("fail:save power failed!");
    }
    return 0;
}

WEAK uint8_t *wifi_rf_get_wifi_power_reps_data(uint16_t *size)
{
    *size = 0;
    return NULL;
}

uint16_t wifi_rf_conn_get_wifi_power_reps_size(void)
{
    return sizeof(struct wifi_get_power_cali_t);
}

int wifi_rf_get_wifi_power(void)
{
    uint16_t reps_size = 0;
    uint8_t *reps_data = wifi_rf_get_wifi_power_reps_data(&reps_size);
    factory_section_wifi_t *wifi_data = factory_section_get_wifi_data();
    /* data for connectivity response */
    struct wifi_get_power_cali_t *power_cali = NULL;
    uint8_t offset_2g = WIFI_RF_11N_2G4_POWER_CALI_OFFSET;
    uint8_t num_2g = 3;

    if (reps_data != NULL)
        power_cali = (struct wifi_get_power_cali_t *)reps_data;

    if ((reps_data != NULL) && (reps_size < sizeof(struct wifi_get_power_cali_t ))) {
        RF_TRACE("The reps buffer is too small");
        return -1;
    }

    if (!wifi_data) {
        RF_TRACE("fail:get powerlevel from flash failed!");
        return -1;
    }

    if (wifi_rf_is_new_channel_mode()) {
        offset_2g -= 1;
        num_2g += 1;
    }

#ifndef __WIFI_CONN_NOSIGNALING_MODE__
    int i;
    for (i = offset_2g; i < offset_2g + num_2g; i++)
        RF_TRACE("power_cali_table_2G4[%d] = 0x%04x", i, wifi_data->data.tx_power_ch[i]);

    RF_TRACE("2G4 power cali finish flag: %d", wifi_data->data.tx_power_type);

    for (i = WIFI_RF_11N_5G_POWER_CALI_OFFSET; i < WIFI_RF_11N_5G_POWER_CALI_OFFSET + 14; i++)
        RF_TRACE("power_cali_table_5G[%d]= 0x%04x", i, wifi_data->data.tx_power_ch_5G[i]);

    RF_TRACE("5G power cali finish flag: %d", wifi_data->data.tx_power_flags_5G);
#endif

    if (reps_data != NULL) {
        power_cali->cali_chan_mode = 1;
        if (wifi_rf_is_new_channel_mode() || wifi_data->data.tx_power_type == 2)
            power_cali->cali_chan_mode = 2;

        memcpy(power_cali->tx_power_ch, wifi_data->data.tx_power_ch + offset_2g,
              sizeof(power_cali->tx_power_ch));
        memcpy(power_cali->tx_power_ch_5G, wifi_data->data.tx_power_ch_5G + WIFI_RF_11N_5G_POWER_CALI_OFFSET,
               sizeof(power_cali->tx_power_ch_5G));
        power_cali->tx_power_type = wifi_data->data.tx_power_type;
        power_cali->tx_power_flags_5G = wifi_data->data.tx_power_flags_5G;
    }

    return 0;
}

int wifi_rf_save_wifi_freqoffest()
{
    int ret = 0;
    struct wifi_factory_data data = {0};
    uint32_t format_rate = *gp_format_rate_control;
    uint32_t bandwidth = *gp_bandwidth_control;

    /* calib in 11n, mcs7, 20M */
    if ((format_rate != 0x00020007) || (bandwidth != 0)) {
        RF_TRACE("fail:save freqoffset, format rate or bandwidth error!");
        return -1;
    }

    data.xtal = wifi_rf_get_freq_offset();
    ret = factory_section_save_data_to_flash(FLASH_WIFI_XTAL, &data);

#ifdef NEW_NV_RECORD_ENABLED
    factory_section_xtal_fcap_set(data.xtal);
#endif
    if (!ret) {
        RF_TRACE("success:save freq cali = 0x%04x, success", data.xtal);
    } else {
        RF_TRACE("fail:save freqoffest failed!");
    }

    return 0;
}

int wifi_rf_save_wifi_power_calib_finish_flag(void)
{
    int ret = 0;
    struct wifi_factory_data data = {0};
    uint32_t format_rate = *gp_format_rate_control;
    uint32_t bandwidth = *gp_bandwidth_control;

    /* calib in 11n, mcs7, 20M */
    if ((format_rate != 0x00020007) || (bandwidth != 0)) {
        RF_TRACE("fail:set power calib finish flag, format rate or bandwidth error!");
        return -1;
    }

    data.power_type = 0x1;

    if (rf_test_band == BAND_5G) {
        g_calib_5G_param.config_tx_flags = 1;
    } else if(rf_test_band == BAND_2G4) {
        if (wifi_rf_is_new_channel_mode()) {
            data.power_type = 0x2;
            g_calib_param.config_tx_flags = 2;
        } else {
            data.power_type = 0x1;
            g_calib_param.config_tx_flags = 1;
        }
    }

    ret = factory_section_save_data_to_flash(FLASH_WIFI_POWER_TYPE, &data);
    if (!ret) {
        RF_TRACE("success:set power calib finish flag success");
    } else {
        RF_TRACE("fail:save power calib finish flag, failed!");
    }
    return 0;
}

int wifi_rf_get_wifi_power_finish_flag(void)
{
    //bit 0: 5g, bit1 2.4g flags
    int finish_flg = 0;
    finish_flg = factory_section_get_data_from_flash(FLASH_WIFI_POWER_TYPE);
    RF_TRACE("sucess: get power finish flag 24g flags = %d, 5g flags = %d", finish_flg & 0x01, (finish_flg >> 1) & 0x01);
    return 0;
}

int wifi_rf_get_wifi_freqoffest()
{
    factory_section_wifi_t *wifi_data = factory_section_get_wifi_data();

    if (!wifi_data) {
        RF_TRACE("fail:get freqoffest failed!");
        return -1;
    }

    RF_TRACE("success:get freq clai: 0x%04x, cali_flag = %d success", wifi_data->data.freq_cal, wifi_data->data.freq_cal_flags);

    return 0;
}

int wifi_rf_set_wifi_addr(char addr[])
{
    int ret = 0;
    struct wifi_factory_data data = {0};

    if (strlen(addr) == 17)
        str2mac(addr, data.wifi_addr);
    else {
        RF_TRACE("fail:input address format error");
        return -1;
    }

    ret = factory_section_save_data_to_flash(FLASH_WIFI_ADDRESS, &data);
    if (!ret) {
        RF_TRACE("success:save address %02x:%02x:%02x:%02x:%02x:%02x, success",
                 data.wifi_addr[0], data.wifi_addr[1], data.wifi_addr[2], data.wifi_addr[3], data.wifi_addr[4], data.wifi_addr[5]);
    } else {
        RF_TRACE("fail:save address failed!");
    }
    return 0;
}

int wifi_rf_get_wifi_addr()
{
    factory_section_wifi_t *wifi_data = factory_section_get_wifi_data();

    if (!wifi_data) {
        RF_TRACE("fail:get address failed!");
        return -1;
    }

    RF_TRACE("success:Get wifi addr: %02x:%02x:%02x:%02x:%02x:%02x", wifi_data->data.mac_addr[0], wifi_data->data.mac_addr[1],
             wifi_data->data.mac_addr[2], wifi_data->data.mac_addr[3], wifi_data->data.mac_addr[4], wifi_data->data.mac_addr[5]);

    return 0;
}
#endif

void wifi_rf_uart0_to_lmac(void)
{
    volatile uint32_t* reg1= (volatile uint32_t*)0x40086050;
    volatile uint32_t* reg2= (volatile uint32_t*)0x40086008;
    uint32_t value = 0;
    RF_TRACE("switch uart0 gpio17 for lmac, gpio16 for mcu");
    value = *reg1;
    value &= ~(1 << 16);
    *reg1 = value;

    value = *reg2;
    value &= ~(0xf << 28);
    value |= (0x2 << 28);
    *reg2 = value;
}

void wifi_rf_txon_on(void)
{
    uint16_t val_u16;
    wfrf_read(0x131, &val_u16);
    val_u16 &= ~(0xf << 0);
    val_u16 |= (0x7 << 0);
    wfrf_write(0x131, val_u16);
}

void wifi_rf_txon_off(void)
{
    uint16_t val_u16;
    wfrf_read(0x131, &val_u16);
    val_u16 &= ~(0xf << 0);
    val_u16 |= (0x0 << 0);
    wfrf_write(0x131, val_u16);
}

static void wifi_rf_set_cali_enable_flag(uint32_t val)
{
    wifi_cali_set_enable_flag(val, true);
    RF_TRACE("OK_BES_RF: wifi cali set 0x%04x success", val);
}

static void wifi_rf_clear_cali_enable_flag(uint32_t val)
{
    wifi_cali_set_enable_flag(val, false);
    RF_TRACE("OK_BES_RF: wifi cali clear 0x%04x success", val);
}

void wifi_rf_set_triangle_step(uint32_t step)
{
    HW_WRITE_REG(gp_triangle_step, step);
    RF_TRACE("OK_BES_RF:set triangle step sucess step:0x%08x", step);
}

void wifi_rf_get_triangle_step(void)
{
    RF_TRACE("OK_BES_RF:get triangle step sucess step:0x%08x", HW_READ_REG(gp_triangle_step));
}

void wifi_rf_set_triangle_gain(uint32_t gain)
{
    HW_WRITE_REG(gp_triangle_gain, gain);
    RF_TRACE("OK_BES_RF:set triangle gain sucess gain:0x%08x", gain);
}

void wifi_rf_get_triangle_gain(void)
{
    RF_TRACE("OK_BES_RF:get triangle gain sucess gain:0x%08x", HW_READ_REG(gp_triangle_gain));
}

static void wifi_rf_open_all_temp_comp(void)
{
    wifi_cali_open_all_temp_comp();
    RF_TRACE("OK_BES_RF: open all temp");
}

static void wifi_rf_close_all_temp_comp(void)
{
    wifi_cali_close_all_temp_comp();
    RF_TRACE("OK_BES_RF: close all temp");
}


int wifi_rf_dump_reg(char* argv[])
{
    volatile uint32_t start_addr, end_addr;
    uint16_t reg_val;
    uint32_t val, i = 0, count = 0;
    uint8_t test_case = 0;

    start_addr = strtoul(argv[2], NULL, 16);
    end_addr = strtoul(argv[3], NULL, 16);

    if (start_addr < 0x4000) {
        test_case = 1;
        count = (end_addr - start_addr);
    } else if (start_addr < 0x8000) {
        start_addr -= 0x4000;
        count = (end_addr - start_addr);
        test_case = 2;
    } else if (start_addr > 0x10000000) {
        test_case = 3;
        count = (end_addr - start_addr) / 4;
    } else {
        TRACE(0,"config reg error !!!");
        return -1;
    }

    if (count > 2000 || end_addr < start_addr) {
        TRACE(0,"dump num is %d max is 2000,start addr = 0x%0x end addr = 0x%0x", count, start_addr, end_addr);
	return -1;
    }

    for (i = 0; i <= count; i++) {
       if (test_case == 1 || test_case == 2) {
           hal_analogif_reg_read((unsigned short)start_addr, &reg_val);
           TRACE(0, "0x%x = 0x%x", start_addr, reg_val);
            start_addr += 1;
            osDelay(50);
       } else if (test_case == 3){
           val = *(u32 *)start_addr;
           TRACE(0, "0x%x = 0x%x",start_addr, val);
            start_addr += 4;
            osDelay(50);
       }
    }
    RF_TRACE("OK_BES_RF: dump reg success");

    return 0;
}

int wifi_rf_set_da_addr(uint8_t* da_addr)
{
    uint8_t da_buf[6] = {0x00};
    int ret = 0;
    if (strlen((const char*)da_addr) == 17)
        str2mac((const char*)da_addr, da_buf);
    else {
        RF_TRACE("fail:input address format error");
        return -1;
    }

    ret = wifi_rwnx_set_da_addr(da_buf);
    if (ret) {
        RF_TRACE("fail: set rx da addr fail");
    } else {
        RF_TRACE("success: set rx da addr: %02x:%02x:%02x:%02x:%02x:%02x", da_buf[0], da_buf[1],
                 da_buf[2], da_buf[3], da_buf[4], da_buf[5]);
    }
    return 0;
}

int wifi_rf_set_sa_addr(uint8_t* sa_addr)
{
    uint8_t sa_buf[6] = {0x00};
    int ret = 0;
    if (strlen((const char*)sa_addr) == 17)
        str2mac((const char*)sa_addr, sa_buf);
    else {
        RF_TRACE("fail:input address format error");
        return -1;
    }

    ret = wifi_rwnx_set_sa_addr(sa_buf);
    if (ret) {
        RF_TRACE("fail: set rx sa addr fail");
    } else {
        RF_TRACE("success: set rx sa addr: %02x:%02x:%02x:%02x:%02x:%02x", sa_buf[0], sa_buf[1],
                 sa_buf[2], sa_buf[3], sa_buf[4], sa_buf[5]);
    }
    return 0;
}

int wifi_rf_set_own_addr(uint8_t* own_addr)
{
    uint8_t own_buf[6] = {0x00};
    int ret = 0;
    if (strlen((const char*)own_addr) == 17)
        str2mac((const char*)own_addr, own_buf);
    else {
        RF_TRACE("fail:input address format error");
        return -1;
    }

    ret = wifi_rwnx_set_own_addr(own_buf);
    if (ret) {
        RF_TRACE("fail: set tx own addr fail");
    } else {
        RF_TRACE("success: set tx own addr: %02x:%02x:%02x:%02x:%02x:%02x", own_buf[0], own_buf[1],
                 own_buf[2], own_buf[3], own_buf[4], own_buf[5]);
    }
    return 0;
}

int wifi_rf_set_dst_addr(uint8_t* dst_addr)
{
    uint8_t dst_buf[6] = {0x00};
    int ret = 0;
    if (strlen((const char*)dst_addr) == 17)
        str2mac((const char*)dst_addr, dst_buf);
    else {
        RF_TRACE("fail:input address format error");
        return -1;
    }

    ret = wifi_rwnx_set_dst_addr(dst_buf);
    if (ret) {
        RF_TRACE("fail: set tx dst addr fail");
    } else {
        RF_TRACE("success: set tx dst addr: %02x:%02x:%02x:%02x:%02x:%02x", dst_buf[0], dst_buf[1],
                 dst_buf[2], dst_buf[3], dst_buf[4], dst_buf[5]);
    }
    return 0;
}

int wifi_rf_set_tb_expected_power(uint8_t expected_power)
{
    if (expected_power < 0 || expected_power > 0xff) {
        TRACE(0, "fail : expected power %x out of range [0:0xff]\n", expected_power);
        return -1;
    }

    uint32_t val_u32;

    val_u32 = *gp_rw_test_he_tb_ext;
    val_u32 &= ~(0xff << 0);
    val_u32 |= expected_power & 0xff;
    *gp_rw_test_he_tb_ext = val_u32;

    TRACE(0, "successfully set tb tx expected power:%x\n", expected_power);

    return 0;
}

int wifi_rf_set_tb_ext_ru(uint8_t ru)
{
    uint32_t val_u32;
    uint32_t value = 0;

    if (((*gp_format_rate_control >> 16) & 0xffff) == RF_FORMAT_HE_EXT_SU) {
        if (ru == RF_RU_EXT_SU_242_TONE_0) {
            value |= (0x0 << 0);
        } else if (ru == RF_RU_EXT_SU_106_TONE_1) {
            value |= (0x1 << 0);
        } else {
            TRACE(0, "fail : not support this he ext su tone ru=%d \n", ru);
            return -1;
        }
        val_u32 = *gp_rw_test_he_tb_ext;
        val_u32 &= ~(0x1 << 15);
        val_u32 |= (value & 0x1) << 15;
        *gp_rw_test_he_tb_ext = val_u32;

        TRACE(0, "successfully set he ext su ru:%d \n", ru);
    } else if (((*gp_format_rate_control >> 16) & 0xffff) == RF_FORMAT_HE_TB) {
        if (ru == RF_RU_TB_26_TONE_0) {
            value |= (0x0 << 0);
        } else if (ru == RF_RU_TB_26_TONE_1) {
            value |= (0x1 << 0);
        } else if (ru == RF_RU_TB_26_TONE_2) {
            value |= (0x2 << 0);
        } else if (ru == RF_RU_TB_26_TONE_3) {
            value |= (0x3 << 0);
        } else if (ru == RF_RU_TB_26_TONE_4) {
            value |= (0x4 << 0);
        } else if (ru == RF_RU_TB_26_TONE_5) {
            value |= (0x5 << 0);
        } else if (ru == RF_RU_TB_26_TONE_6) {
            value |= (0x6 << 0);
        } else if (ru == RF_RU_TB_26_TONE_7) {
            value |= (0x7 << 0);
        } else if (ru == RF_RU_TB_26_TONE_8) {
            value |= (0x8 << 0);
        } else if (ru == RF_RU_TB_52_TONE_37) {
            value |= (0x25 << 0);
        } else if (ru == RF_RU_TB_52_TONE_38) {
            value |= (0x26 << 0);
        } else if (ru == RF_RU_TB_52_TONE_39) {
            value |= (0x27 << 0);
        } else if (ru == RF_RU_TB_52_TONE_40) {
            value |= (0x28 << 0);
        } else if (ru == RF_RU_TB_106_TONE_53) {
            value |= (0x35 << 0);
        } else if (ru == RF_RU_TB_106_TONE_54) {
            value |= (0x36 << 0);
        } else if (ru == RF_RU_TB_242_TONE_61) {
            value |= (0x3d << 0);
        } else {
            TRACE(0, "fail : not support this he tb tone ru=%d \n", ru);
            return -1;
        }
        val_u32 = *gp_rw_test_he_tb_ext;
        val_u32 &= ~(0x7f << 8);
        val_u32 |= (value & 0x7f) << 8;
        *gp_rw_test_he_tb_ext = val_u32;

        TRACE(0, "successfully set he tb ru:%d \n", ru);
    } else {
        TRACE(0, "fail : this cmd only for he tb and he ext su");
            return -1;
    }

    return 0;
}

void wifi_mem_do_rx_dump_start(uint8_t mem_offset, uint8_t mem_num, uint8_t mode, uint8_t pos)
{
    int ret = 0;
    ret = wifi_mem_rx_dump_start(mem_offset, mem_num, mode, pos);
    if (!ret) {
        TRACE(0, "rx dump successfully");
    } else {
        TRACE(0, "rx dump unsuccessfully !!!");
    }
}

void wifi_mem_do_rx_dump_finish(void)
{
    wifi_mem_rx_dump_finish();
}

/*
 * If support the cmd, using TRACE(), otherwise using RF_TACE() in the function.
 * Actually, there is only the last else branch, using RF_TACE().
 */
int rf_cmd_process(int argc, char **argv)
{
    if (argc < 2)
        goto invalid_argc;

    if (!mystrcmp("start",argv[1])) {
        TRACE(0, "start");
        wifi_rf_enter_test_mode();
    } else if(!mystrcmp("lmac",argv[1])) {
        wifi_rf_uart0_to_lmac();
    } else if(!mystrcmp("byp_rx",argv[1])) {
        wifi_rf_test_mode(TEST_MACBYP_MODE_RX);

    } else if(!mystrcmp("rx",argv[1])) {
        wifi_rf_test_mode(TEST_MACBYP_MODE_RX);

    }  else if(!mystrcmp("byp_tx_sgl",argv[1])) {
        wifi_rf_test_mode(TEST_MACBYP_MODE_TX_SINGLE);

    } else if(!mystrcmp("tx",argv[1])) {
        wifi_rf_test_mode(TEST_MACBYP_MODE_TX_SINGLE);

    }  else if(!mystrcmp("byp_tx_ctn",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_MACBYP_MODE_TX_CONTINUOUS);

    } else if(!mystrcmp("tx_tone",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_TX_TONE);
    } else if(!mystrcmp("dc_tone",argv[1])) {
            TRACE(0, "stub cmd");
            wifi_rf_test_mode(TEST_DC_TONE);

    } else if(!mystrcmp("rx_tone",argv[1])){
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_RX_TONE);

    } else if(!mystrcmp("mem_rx_dump",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_MEM_RX_DUMP);

    } else if(!mystrcmp("dump_start",argv[1])) {
        if (argc == 6) {
            wifi_mem_do_rx_dump_start(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
            return 0;
        } else {
            TRACE(0, "ERROR_ARG");
            return -1;
        }

    } else if (!mystrcmp("dump_stop", argv[1])) {
        wifi_mem_do_rx_dump_finish();
        return 0;

    } else if(!mystrcmp("mem_loop_dump",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_MEM_LOOP_DUMP);

    } else if(!mystrcmp("mac_tx",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_MAC_TX);

    } else if(!mystrcmp("mac_tx_unicast",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_MAC_TX_UNICAST);

    } else if(!mystrcmp("mac_rx",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_MAC_RX);

    } else if (!mystrcmp("memory_tx", argv[1])) {
        wifi_rf_test_mode(TEST_MEM_TX);

    } else if(!mystrcmp("trg_send",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_TRIANGLE_SEND);

    } else if(!mystrcmp("tx_suspend",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_TX_SEND_SUSPEND);

    } else if(!mystrcmp("tx_resume",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_test_mode(TEST_TX_SEND_RESUME);

    } else if(!mystrcmp("bandwidth",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_bandwidth(atoi(argv[2]));

    } else if(!mystrcmp("format",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_format(atoi(argv[2]));

    } else if(!mystrcmp("rate_only",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_rate_only(atoi(argv[2]));

    } else if(!mystrcmp("rate",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_format_rate(atoi(argv[2]));

    }  else if(!mystrcmp("dpd_test",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_dpd_status(atoi(argv[2]));

    } else if(!mystrcmp("band",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_band(atoi(argv[2]));

    } else if(!mystrcmp("enable",argv[1])) {
        TRACE(0, "enable");
        wifi_rf_test_enable(atoi(argv[2]));

    } else if(!mystrcmp("frame_length",argv[1])) {
        TRACE(0, "stub cmd");
        uint32_t val = strtoul(argv[2], NULL, 16);
        wifi_rf_set_length_of_frame(val);

    } else if(!mystrcmp("get_frame_length",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_get_length_of_frame();

    } else if(!mystrcmp("interval",argv[1])) {
        TRACE(0, "stub cmd");
        uint32_t val = strtoul(argv[2], NULL, 16);
        wifi_rf_set_interval_of_frame(val);

    } else if(!mystrcmp("get_interval",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_get_interval_of_frame();

    } else if(!mystrcmp("temp_calib",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_temp_calib_config(atoi(argv[2]));

    } else if(!mystrcmp("powerlevel",argv[1])) {
        uint32_t val = strtoul(argv[2], NULL, 16);
        TRACE(0, "stub cmd");
        wifi_rf_set_powerlevel(val);

    } else if(!mystrcmp("get_powerlevel",argv[1])) {
        TRACE(0, "get_powerlevel");
        wifi_rf_get_powerlevel();
    } else if(!mystrcmp("freqoffset",argv[1])) {
        TRACE(0, "stub cmd : freqoffset");
        uint32_t val = strtoul(argv[2], NULL, 16);
        wifi_rf_set_freq_offset(val);
    } else if(!mystrcmp("get_freqoffset",argv[1])) {
        TRACE(0, "stub cmd : get_freqoffset");
        wifi_rf_get_freq_offset();
    } else if(!mystrcmp("channel",argv[1])) {
        TRACE(0, "stub cmd");
        if ((argc == 3) || (argc == 4)) {
            if (argc == 3) {
                if (atoi(argv[2]) < 14) {
                    wifi_rf_set_channel(atoi(argv[2]), 0);
                } else {
                    wifi_rf_set_channel(atoi(argv[2]), 1);
                }
            } else {
                wifi_rf_set_channel(atoi(argv[2]), atoi(argv[3]));
            }
        } else {
            goto invalid_argc;
        }
    } else if(!mystrcmp("get_channel",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_get_channel();

    } else if(!mystrcmp("set_chan_mode",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_set_new_channel_mode();

    } else if(!mystrcmp("dump",argv[1])) {
        TRACE(0, "stub cmd");

    } else if(!mystrcmp("get_temp",argv[1])) {
        TRACE(0, "stub cmd");

    } else if(!mystrcmp("rx_ackset",argv[1])){
        TRACE(0, "stub cmd");
        wifi_rf_set_rx_ack_statistic();
    } else if(!mystrcmp("rx_ackread",argv[1])){
        TRACE(0, "stub cmd");
        wifi_rf_rx_ack_statistic();
    } else if(!mystrcmp("read", argv[1])) {
        TRACE(0, "stub cmd :read");
        wifi_rf_mem_read(argv);
    } else if (!mystrcmp("dump_reg", argv[1])) {
        wifi_rf_dump_reg(argv);
    } else if(!mystrcmp("write", argv[1])) {
        TRACE(0, "stub cmd :write");
        wifi_rf_mem_write(argv);
    } else if (!mystrcmp("tpc_level",argv[1])) {
        uint32_t level = strtoul(argv[2], NULL, 16);
        wifi_drv_set_tpc_level(level);
#ifdef FLASH_NV_FACTORY
    } else if (!mystrcmp("save",argv[1])) {
        TRACE(0, "save_pwr");
        wifi_rf_save_wifi_power();
    } else if (!mystrcmp("get_save",argv[1])) {
        TRACE(0, "stub cmd: get_save");
        wifi_rf_get_wifi_power();
    } else if (!mystrcmp("save_freqoffset",argv[1])) {
        TRACE(0, "stub cmd : save_freqoffset");
        wifi_rf_save_wifi_freqoffest();
    } else if (!mystrcmp("get_save_freqoffset",argv[1])) {
        TRACE(0, "stub cmd: get_save_freqoffset");
        wifi_rf_get_wifi_freqoffest();
    } else if (!mystrcmp("power_calib_finish",argv[1])) {
        TRACE(0, "stub cmd : power_calib_finish");
        wifi_rf_save_wifi_power_calib_finish_flag();
    } else if (!mystrcmp("get_finish_flags",argv[1])) {
        TRACE(0, "stub cmd : get_power_finish");
        wifi_rf_get_wifi_power_finish_flag();
    } else if (!mystrcmp("set_addr", argv[1])) {
        TRACE(0, "stub cmd : set address");
        wifi_rf_set_wifi_addr(argv[2]);
    } else if (!mystrcmp("get_addr", argv[1])) {
        TRACE(0, "stub cmd: get address");
        wifi_rf_get_wifi_addr();
#endif
    } else if (!mystrcmp("i2c", argv[1])) {
        TRACE(0, "stub cmd : switch to i2c");
        wifi_rf_switch_uart_to_i2c();
    } else if (!mystrcmp("tobt", argv[1])) {
        TRACE(0, "stub cmd : switch to bt");
        wifi_rf_switch_to_bt();
#ifdef __RF_DIG_GAIN_USED__
    } else if (!mystrcmp("tpt_en", argv[1])) {
        TRACE(0, "enable tpt ...");
        wifi_rf_temp_calibration_open();
#endif
    } else if (!mystrcmp("rx_sa_addr", argv[1])) {
        wifi_rf_set_sa_addr((uint8_t *)argv[2]);
    } else if (!mystrcmp("rx_da_addr", argv[1])) {
        wifi_rf_set_da_addr((uint8_t *)argv[2]);
    } else if (!mystrcmp("tx_own_addr", argv[1])) {
        wifi_rf_set_own_addr((uint8_t *)argv[2]);
    } else if (!mystrcmp("tx_dst_addr", argv[1])) {
        wifi_rf_set_dst_addr((uint8_t *)argv[2]);
    } else if (!mystrcmp("txon_on",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_txon_on();
    } else if (!mystrcmp("txon_off",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_txon_off();
    } else if (!mystrcmp("tri_step",argv[1])) {
        TRACE(0, "stub cmd");
        uint32_t val = strtoul(argv[2], NULL, 16);
        wifi_rf_set_triangle_step(val);
    } else if (!mystrcmp("get_tri_step",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_get_triangle_step();
    } else if (!mystrcmp("tri_gain",argv[1])) {
        TRACE(0, "stub cmd");
        uint32_t val = strtoul(argv[2], NULL, 16);
        wifi_rf_set_triangle_gain(val);
    }  else if (!mystrcmp("get_tri_gain",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_get_triangle_gain();
    } else if (!mystrcmp("open_temp",argv[1])) {

        wifi_rf_open_all_temp_comp();
    } else if (!mystrcmp("close_temp",argv[1])) {

        wifi_rf_close_all_temp_comp();
    } else if (!mystrcmp("open_gain_temp",argv[1])) {

        wifi_rf_set_cali_enable_flag(WIFI_CALI_EN_FLG_GAIN_TEMPRTR_COMP);
    } else if (!mystrcmp("close_gain_temp",argv[1])) {

        wifi_rf_clear_cali_enable_flag(WIFI_CALI_EN_FLG_GAIN_TEMPRTR_COMP);
    } else if (!mystrcmp("open_step3_temp",argv[1])) {

        wifi_rf_set_cali_enable_flag(WIFI_CALI_EN_FLG_STEP3_BY_TEMPRTR);
    } else if (!mystrcmp("close_step3_temp",argv[1])) {

        wifi_rf_clear_cali_enable_flag(WIFI_CALI_EN_FLG_STEP3_BY_TEMPRTR);
    } else if (!mystrcmp("open_rfpll_temp",argv[1])) {

        wifi_rf_set_cali_enable_flag(WIFI_CALI_EN_FLG_RFPLL_COMP);
    } else if (!mystrcmp("close_rfpll_temp",argv[1])) {

        wifi_rf_clear_cali_enable_flag(WIFI_CALI_EN_FLG_RFPLL_COMP);
    } else if (!mystrcmp("open_bbpll_temp",argv[1])) {

        wifi_rf_set_cali_enable_flag(WIFI_CALI_EN_FLG_BBPLL_COMP);
    } else if (!mystrcmp("close_bbpll_temp",argv[1])) {

        wifi_rf_clear_cali_enable_flag(WIFI_CALI_EN_FLG_BBPLL_COMP);
    } else if (!mystrcmp("rx_stats",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_get_mac_rx_status();
    } else if (!mystrcmp("tx_stats",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_get_mac_tx_status();
    } else if (!mystrcmp("mac_trx_statclr",argv[1])) {
        TRACE(0, "stub cmd");
        wifi_rf_mac_trx_statistic_clr();
    } else if (!mystrcmp("tb_power", argv[1])) {
        wifi_rf_set_tb_expected_power(strtoul(argv[2], NULL, 16));

    } else if (!mystrcmp("tb_ru", argv[1])) {
        wifi_rf_set_tb_ext_ru(strtoul(argv[2], NULL, 16));

    } else if (!mystrcmp("ext_ru", argv[1])) {
        wifi_rf_set_tb_ext_ru(strtoul(argv[2], NULL, 16));

    } else {
        /* ---> only here use RF_TRACE(), other uses TRACE() in this function! */
        RF_TRACE("fail:not support this cmd");
        return -1;
    }
    return 0;
invalid_argc:
    RF_TRACE("invalid parameters");
    return -1;
}

#ifdef FHOST_SDIO_DEVICE
char* g_Argv[10];
char g_Argc;
char g_ArgvBuf[10][64];

int rf_parse_command(char *argstr)
{
    int ret;
    int i, len, j, k;

    memset(&g_ArgvBuf[0][0], 0x00, (10 * 64));

    len = strlen(argstr);
    //strcpy(&g_ArgvBuf[0][0], "phy");
    j = 0;
    k = 0;
    ret = 0;
    for(i = 0; i < len; i++) {
        if((argstr[i] == '\n') || (argstr[i] == 0x00))
            break;
        else if (argstr[i] == ' ') {
            if (ret == 1) {
                ret = 0;
            }
        } else {
            if (ret == 0) {
                j++;
                k = 0;
            }
            g_ArgvBuf[j][k++] = argstr[i];
            ret = 1;
        }
    }
    memset(&g_Argv[0], 0x00000000, (10));
    g_Argc = j + 1;

    //RF_TRACE("argc = %s g_Argc = %d ",argstr ,g_Argc);
    //for(i = 0; i < j + 1; i++)
    for (i = 0; i < j; i++) {
        g_Argv[i] = &g_ArgvBuf[i+1][0];
        //RF_TRACE("g_Argv[%d] = %s ", i,g_Argv[i]);
    }
    rf_cmd_process(g_Argc,g_Argv);

    return ret;
}

static const osThreadAttr_t wifi_rf_test_thread_attr = {
    .name = "wifi_rf_test_thread",
    .stack_size = 4096,
    .priority = osPriorityNormal,
};

extern void rwnx_nonsig_test_mode(void);
static void wifi_rf_test_main(void* arg)
{
    rwnx_nonsig_test_mode();
    while (1) {
        osDelay(1000);
    }
}

int wifi_rf_test_task_init(void)
{
    osThreadNew(wifi_rf_test_main, NULL, &wifi_rf_test_thread_attr);
    return 0;
}
#endif
