#include "pmu.h"
#include "math.h"
#include "string.h"
#include "stdlib.h"
#include "net_misc.h"
#include "hal_cmu.h"
#include "cmsis_os.h"
#include "wifi_drv.h"
#include "atomic_cm.h"
#include "hal_trace.h"
#include "hal_phyif.h"
#include "hal_bootmode.h"
#include "hal_analogif.h"
#include "wifi_drv_nonsig.h"
#include "factory_user_api.h"
#include "wifi_drv_cali_power.h"
#include "wifi_rf_cmd.h"

extern int wifi_get_rate_map_index(void);
extern uint8_t wifi_test_cmd_get(void);
static uint32_t __wifi_rf_get_powerlevel(uint32_t *cali_base);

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
    TEST_MAC_RX                        = 10,//a
    TEST_TRIANGLE_SEND                 = 11,//b
    TEST_AMPDU_CONTINUOUS              = 12,//c
    TEST_DC_TONE                       = 13,//d
    TEST_TX_SEND_SUSPEND               = 14,//0xe
    TEST_TX_SEND_RESUME                = 15,//0xf
    TEST_MAC_TX_UNICAST                = 16,//0x10
    TEST_TX_PA_AGING                   = 17,//0x11
    TEST_NUM                           = 18,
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
    RF_RU_TB_26_TONE_1,
    RF_RU_TB_26_TONE_2,
    RF_RU_TB_26_TONE_3,
    RF_RU_TB_26_TONE_4,
    RF_RU_TB_26_TONE_5,
    RF_RU_TB_26_TONE_6,
    RF_RU_TB_26_TONE_7,
    RF_RU_TB_26_TONE_8,
    RF_RU_TB_26_TONE_9,
    RF_RU_TB_26_TONE_10,
    RF_RU_TB_26_TONE_11,
    RF_RU_TB_26_TONE_12,
    RF_RU_TB_26_TONE_13,
    RF_RU_TB_26_TONE_14,
    RF_RU_TB_26_TONE_15,
    RF_RU_TB_26_TONE_16,
    RF_RU_TB_26_TONE_17,
    RF_RU_TB_26_TONE_18,
    RF_RU_TB_26_TONE_19,
    RF_RU_TB_26_TONE_20,
    RF_RU_TB_26_TONE_21,
    RF_RU_TB_26_TONE_22,
    RF_RU_TB_26_TONE_23,
    RF_RU_TB_26_TONE_24,
    RF_RU_TB_26_TONE_25,
    RF_RU_TB_26_TONE_26,
    RF_RU_TB_26_TONE_27,
    RF_RU_TB_26_TONE_28,
    RF_RU_TB_26_TONE_29,
    RF_RU_TB_26_TONE_30,
    RF_RU_TB_26_TONE_31,
    RF_RU_TB_26_TONE_32,
    RF_RU_TB_26_TONE_33,
    RF_RU_TB_26_TONE_34,
    RF_RU_TB_26_TONE_35,
    RF_RU_TB_26_TONE_36,

    RF_RU_TB_52_TONE_37,
    RF_RU_TB_52_TONE_38,
    RF_RU_TB_52_TONE_39,
    RF_RU_TB_52_TONE_40,
    RF_RU_TB_52_TONE_41,
    RF_RU_TB_52_TONE_42,
    RF_RU_TB_52_TONE_43,
    RF_RU_TB_52_TONE_44,
    RF_RU_TB_52_TONE_45,
    RF_RU_TB_52_TONE_46,
    RF_RU_TB_52_TONE_47,
    RF_RU_TB_52_TONE_48,
    RF_RU_TB_52_TONE_49,
    RF_RU_TB_52_TONE_50,
    RF_RU_TB_52_TONE_51,
    RF_RU_TB_52_TONE_52,

    RF_RU_TB_106_TONE_53,
    RF_RU_TB_106_TONE_54,
    RF_RU_TB_106_TONE_55,
    RF_RU_TB_106_TONE_56,
    RF_RU_TB_106_TONE_57,
    RF_RU_TB_106_TONE_58,
    RF_RU_TB_106_TONE_59,
    RF_RU_TB_106_TONE_60,
    RF_RU_TB_242_TONE_61,
    RF_RU_TB_242_TONE_62,
    RF_RU_TB_242_TONE_63,
    RF_RU_TB_242_TONE_64,

    RF_RU_TB_484_TONE_65,
    RF_RU_TB_484_TONE_66,

    RF_RU_TB_996_TONE_67,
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
    RF_TRACE("success: set channel mode");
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
            RF_TRACE("fail: cmd timeout");
            ret = -1;
            break;
        }
    }

    return ret;
}

POSSIBLY_UNUSED  static uint8_t rf_test_band = BAND_2G4;

/***********************wifi rf drv******************************/
extern int wifi_rwnx_set_sa_addr(uint8_t* sa_addr);
extern int wifi_rwnx_set_da_addr(uint8_t* da_addr);
extern int wifi_rwnx_set_own_addr(uint8_t* own_addr);
extern int wifi_rwnx_set_dst_addr(uint8_t* dst_addr);
extern void wifi_rwnx_get_mac_rx_status(char *results, uint16_t size);
extern void wifi_rwnx_get_mac_tx_status(char *results, uint16_t size);
extern void wifi_rwnx_mac_trx_statistic_clr(void);
extern int wifi_drv_rf_get_pa_pwr(void);
extern int wifi_rf_drv_close_pa(void);
extern int wifi_rf_drv_open_pa(void);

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
static volatile uint32_t* wifi_rf_mac_rx_count = (volatile uint32_t*)0x7C000308;
static volatile unsigned short wifi_rf_freq_offset = (volatile unsigned short)0x1d;

/*******************************************************************************************/
typedef struct {
    unsigned short calib_tx_power[BAND_2G_CALIB_NUM];
    unsigned short temperature;
    unsigned short freq_cal;
    unsigned short config_tx_flags;
} calib_param_2g_t;

typedef struct {
    unsigned short calib_tx_power[BAND_5G_CALIB_NUM];
    unsigned short temperature;
    unsigned short freq_cal;
    unsigned short config_tx_flags;
} calib_param_5g_t;

typedef struct {
    unsigned short calib_tx_power[BAND_6G_CALIB_NUM];
    unsigned short config_tx_flags;
} calib_param_6g_t;

calib_param_2g_t g_calib_2g_param = {0};
calib_param_5g_t g_calib_5g_param = {0};
#ifdef WIFI_6G
calib_param_6g_t g_calib_6g_param = {0};
#endif

#if WIFI_CALI
#ifdef __RF_DIG_GAIN_USED__

extern WIFI_DRV_GLOBAL g_wfdrv;

static void wifi_rf_config_tx_power_2g_new_mode(void)
{
    int i;
    uint8_t offset_2g = WIFI_RF_11N_2G4_POWER_CALI_OFFSET - 1;

    /* calib channel: 1, 4, 9, 13 */

    for (i = 0; i < 2; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_2g_param.calib_tx_power[offset_2g];
    }

    for (i = 2; i < 4; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_2g_param.calib_tx_power[offset_2g + 1];
    }

    for (i = 4; i < 7; i++) {
        g_wfdrv.cali_tx_power_val[i] = (g_calib_2g_param.calib_tx_power[offset_2g + 1] +
                                        g_calib_2g_param.calib_tx_power[offset_2g + 2]) / 2;
    }

    for (i = 7; i < 10; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_2g_param.calib_tx_power[offset_2g + 2];
    }

    for (i = 10; i < 14; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_2g_param.calib_tx_power[offset_2g + 3];
    }
}

static void wifi_rf_config_tx_power_2g_old_mode(void)
{
    int i;
    uint8_t offset_2g = WIFI_RF_11N_2G4_POWER_CALI_OFFSET;

    /* calib channel: 1, 7, 13 */

    for (i = 0; i < 2; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_2g_param.calib_tx_power[offset_2g];
    }

    for (i = 2; i < 5; i++) {
        g_wfdrv.cali_tx_power_val[i] = (g_calib_2g_param.calib_tx_power[offset_2g] +
                                       g_calib_2g_param.calib_tx_power[offset_2g + 1]) / 2;
    }

    for (i = 5; i < 8; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_2g_param.calib_tx_power[offset_2g + 1];
    }

    for (i = 8; i < 11; i++) {
        g_wfdrv.cali_tx_power_val[i] = (g_calib_2g_param.calib_tx_power[offset_2g + 1] +
                                        g_calib_2g_param.calib_tx_power[offset_2g + 2]) / 2;
    }

    for(i = 11; i < 14; i++) {
        g_wfdrv.cali_tx_power_val[i] = g_calib_2g_param.calib_tx_power[offset_2g + 2];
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
       RF_TRACE("success: power load success !");

    g_wfdrv.cali_tx_power_type = 0;
    RF_TRACE("wifi_rf_config_tx_power: %p", g_wfdrv.cali_tx_power_val);

    return 0;
}

int wifi_rf_config_tx_power_5g(void)
{
    int i;

    if (g_calib_5g_param.config_tx_flags != 0) {
         for (i = 0; i < BAND_5G_CALIB_NUM; i++) {
            g_wfdrv.cali_tx_power_val_5g[i] = g_calib_5g_param.calib_tx_power[i];
         }

         for (i= 0; i < BAND_5G_CALIB_NUM; i++) {
             RF_TRACE("power_5G[%d] = 0x%04x", i , g_wfdrv.cali_tx_power_val_5g[i]);
         }

         g_wfdrv.cali_tx_power_5g =(uint16_t *)&g_wfdrv.cali_tx_power_val_5g;
         if(g_wfdrv.cali_tx_power_5g != NULL)
             RF_TRACE("success: power 5g load success !");
    } else {
        g_wfdrv.cali_tx_power_5g = NULL;
        return -1;
    }
    return 0;
}

#ifdef WIFI_6G
static int wifi_rf_config_tx_power_6g(void)
{
    int i;

    if (g_calib_6g_param.config_tx_flags != 0) {
         for (i = 0; i < BAND_6G_CALIB_NUM; i++) {
            g_wfdrv.cali_tx_power_val_6g[i] = g_calib_6g_param.calib_tx_power[i];
         }

         for (i= 0; i < BAND_6G_CALIB_NUM; i++) {
             RF_TRACE("power_6G[%d] = 0x%04x", i , g_wfdrv.cali_tx_power_val_6g[i]);
         }

         g_wfdrv.cali_tx_power_6g =(uint16_t *)&g_wfdrv.cali_tx_power_val_6g;
         if (g_wfdrv.cali_tx_power_6g != NULL)
             RF_TRACE("###################power 6g load success !");
    } else {
        g_wfdrv.cali_tx_power_6g = NULL;
        return -1;
    }
    return 0;
}
#endif

int wifi_rf_temp_calibration_open(void)
{
    int ret = 0;

    if (g_calib_2g_param.config_tx_flags == 1 ||
        g_calib_2g_param.config_tx_flags == 2) {
        ret = wifi_rf_config_tx_power_2g();
        if (0 != ret) {
            RF_TRACE("fail: power is not correct");
            return -1;
        }
    }

    if (g_calib_5g_param.config_tx_flags == 1) {
        ret = wifi_rf_config_tx_power_5g();
        if(0 != ret){
            RF_TRACE("fail: power is not correct");
            return -1;
        }
    }

#ifdef WIFI_6G
    if (g_calib_6g_param.config_tx_flags == 1) {
        ret = wifi_rf_config_tx_power_6g();
        if(0 != ret){
            RF_TRACE("fail:power is not correct");
            return -1;
        }
    }
#endif

    wifi_drv_power_set_calib(true);
    RF_TRACE("success: power load into mem success");
    return 0;
}
#endif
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
        RF_TRACE("fail: the rf test mode is error");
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
    } else if (mode == TEST_MACBYP_MODE_RX) {
        value |= (0x1 << 0);
        RF_TRACE("success: wifi enter rx mode");
    } else if (mode == TEST_MACBYP_MODE_TX_SINGLE) {
        value |= (0x2 << 0);
        RF_TRACE("success: wifi enter tx mode");
    } else if (mode == TEST_MACBYP_MODE_TX_CONTINUOUS) {
        value |= (0x3 << 0);
    } else if (mode == TEST_TX_TONE) {
        value |= (0x4 << 0);
    } else if (mode == TEST_RX_TONE) {
        value |= (0x5 << 0);
    } else if (mode == TEST_MEM_TX) {
        value |= (0x6 << 0);
    } else if (mode == TEST_MEM_RX_DUMP){
        value |= (0x7 << 0);
    } else if (mode == TEST_MEM_LOOP_DUMP) {
        value |= (0x8 << 0);
    } else if (mode == TEST_MAC_TX) {
        value |= (0x9 << 0);
    } else if (mode == TEST_MAC_RX) {
        value |= (0xa << 0);
    } else if (mode == TEST_TRIANGLE_SEND){
        value |= (0xb << 0);
    } else if (mode == TEST_DC_TONE) {
        value |= (0xd << 0);
    } else if (mode == TEST_TX_SEND_SUSPEND) {
        value |= (0xe << 0);
    } else if (mode == TEST_TX_SEND_RESUME) {
        value |= (0xf << 0);
    } else if (mode == TEST_MAC_TX_UNICAST) {
        value |= (0x10 << 0);
    } else if (mode == TEST_TX_PA_AGING) {
        value |= (0x11 << 0);
    } else {
        RF_TRACE("fail: not support this rf test mode");
    }
    *gp_rw_test_reg = value | (1 << 31);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("*gp_rw_test_reg(%p) = 0x%08x", gp_rw_test_reg, *gp_rw_test_reg);
    return 0;
}

void wifi_rf_close_pa_en(bool enable)
{
    int ret = 0;
    if (enable) {
        ret = wifi_rf_drv_close_pa();
        if (ret) {
            RF_TRACE("success: close wifi pa successfully");
        } else {
            RF_TRACE("fail: failed to close wifi pa");
        }
    } else {
        ret = wifi_rf_drv_open_pa();
        if (ret) {
            RF_TRACE("success: open wifi pa successfully");
        } else {
            RF_TRACE("fail: failed to open wifi pa");
        }
    }
}

int wifi_rf_set_bandwidth(enum RF_BANDWIDTH  width)
{
    uint32_t value = 0;
    if (width > RF_BAND_NUM) {
        RF_TRACE("fail: the rf test bandwidth is't support");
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
        RF_TRACE("fail: not support this rf test bandwidth =%d", width);
    }
    *gp_bandwidth_control = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success: set band success. *gp_bandwidth_control(%p) = 0x%08x", gp_bandwidth_control, *gp_bandwidth_control);
    return 0;
}

int wifi_rf_set_format(enum RF_PAKT_FORMAT format)
{
    uint32_t value = 0;
    if (format > RF_FORMAT_NUM) {
        RF_TRACE("fail: the rf test format is error");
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
        RF_TRACE("fail: not support this rf test format = %d", format);
    }
    *gp_format_rate_control = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("sucess: set format sucess.*gp_format_rate_control(%p) = 0x%08x", gp_format_rate_control, *gp_format_rate_control);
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

    RF_TRACE("*gp_format_rate_control(%p) = 0x%08x", gp_format_rate_control, *gp_format_rate_control);
    RF_TRACE("success:Set rate sucess index = %d\n", index);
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
        if (((*gp_rw_test_he_tb_ext >> 15) & 0x1) == 0) {
                index_map = index + 68;
        } else {
            if (index == 44) {
                index_map = index + 68;
            } else {
                goto ext_error;
            }
        }
    } else if (index >= 47 && index < 59) {//RF_FORMAT_HE_TB
        index_map = index + 81;
    } else {
        RF_TRACE("fail: the FormatAndRate index is error");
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
        RF_TRACE("fail: not support this rf test format = %d", format);
    }

    value_l |= (index_map & 0xf);
    *gp_format_rate_control = value_h | value_l;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("*gp_format_rate_control(%p) = 0x%08x", gp_format_rate_control, *gp_format_rate_control);

    RF_TRACE("success: set FormatAndRate sucess index = %d\n", index);

    return 0;

ext_error:
    RF_TRACE("fail: this ru is not support the rate");
    return -1;
}

int wifi_rf_set_precomp_config(uint16_t config)
{
    uint32_t value = 0;

    if (config > 1) {
        RF_TRACE("fail: precomp_config is invalid");
        return -1;
    }

    value = *gp_rw_test_reg;
    value &= ~(0x1 << 29);
    value |= (config << 29);
    *gp_rw_test_reg = value | (1 << 31);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success: set precomp config sucess config = %d\n", config);
    return 0;
}

int wifi_rf_set_length_of_frame(uint32_t frame_len)
{
    uint32_t val_u32 = 0;

    if (frame_len > 0xffff) {
        RF_TRACE("fail: frame_len is invalid");
        return -1;
    }

    val_u32 = HW_READ_REG(gp_frame_len_control);
    val_u32 &= ~(0xffff << 0);
    val_u32 |= ((frame_len & 0xffff) << 0) | (1 << 31);//[31]enable ; [15:0]frame_len;
    HW_WRITE_REG(gp_frame_len_control, val_u32);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success: set frame len success frame_len = 0x%04x", frame_len);
    return 0;
}

int wifi_rf_get_length_of_frame(void)
{
    RF_TRACE("success: get frame len sucess frame_len = 0x%04x", (HW_READ_REG(gp_frame_len_control)) & 0xffff );
    return 0;
}

int wifi_rf_set_interval_of_frame(uint32_t interval)
{
    uint32_t value = 0;

    if (interval > 0xffff) {
        RF_TRACE("fail: frame_len is invalid");
        return -1;
    }

    value = *gp_frame_interval_control;
    value &= ~(0xffff << 0);
    value |= (interval << 0) | (0x1 << 31);
    *gp_frame_interval_control = value;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success: set interval sucess interval = 0x%04x", interval);
    return 0;
}

int wifi_rf_get_interval_of_frame(void)
{
    uint32_t value = 0;

    value = *gp_frame_interval_control;
    value = (value >> 0) & 0xffff;

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success: get interval sucess interval = 0x%04x", value);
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
    RF_TRACE("success: set rx dump sucess gp_rw_test_flag = 0x%8x", *gp_rw_test_flag);
    return 0;
}

int wifi_rf_set_powerlevel(int powerlevel)
{
    int mode = wifi_get_rate_map_index();
    struct wifi_pwr_cali_reg_offset reg_offset = {0};
    uint32_t cali_val, cali_base = 0;

    if (powerlevel <= 0 || powerlevel > 0x1fff) {
        RF_TRACE("fail: the powerlevel is not within the range (0~0x1fff)");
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

    cali_val = HW_READ_REG(WIFI_POWER_CALI_ENABLE_REG);
    cali_val &= ~(1 << 29);
    cali_val &= ~(1 << 31);
    HW_WRITE_REG(WIFI_POWER_CALI_ENABLE_REG, cali_val);

    cali_val = __wifi_rf_get_powerlevel(&cali_base);

    RF_TRACE("success: set powerlvel: 0x%x", cali_base);
    return 0;
}

static uint32_t __wifi_rf_get_powerlevel(uint32_t *cali_base)
{
#if WIFI_CALI
    int mode = wifi_get_rate_map_index();
    struct wifi_pwr_cali_reg_offset reg_offset = {0};
    uint32_t cali_val;

    if (!cali_base) {
        RF_TRACE("fail: cali_base is invalid");
        return 0;
    }

    wifi_get_power_cali_reg(mode, &reg_offset);

    cali_val = (WIFI_POWER_CALI_REG_READ(reg_offset.reg) &
                WIFI_POWER_CALI_REG_MASK ) >> (reg_offset.low_bit ? 0 : 13);

    *cali_base = HW_READ_REG(WIFI_POWER_CALI_VALUE_REG) & 0x1FFF;

    return cali_val;
#else
    *cali_base = 0;
    return -1;
#endif
}

uint32_t wifi_rf_get_powerlevel()
{
    uint32_t cali_base = 0;
    uint32_t cali_val = __wifi_rf_get_powerlevel(&cali_base);

    if (cali_val > 0x1fff) {
        RF_TRACE("fail: the powerlevel is out of range > max(0x1fff)");
        return 0;
    }

    RF_TRACE("success: get powerlvel: 0x%x", cali_base);
    return cali_val;
}

int wifi_rf_set_freq_offset(int freqoffset)
{
    uint16_t value = 0;
    if (freqoffset < 0 || freqoffset > 0x1ff) {
        RF_TRACE("fail: the freqoffset is not within the range(0~0x1ff)");
        return -1;
    }

    freqoffset = freqoffset & 0x1ff;
    wfrf_read(wifi_rf_freq_offset, &value);

    value &= ~(0x1ff << 4);
    value |= (freqoffset << 4);

    wfrf_write(wifi_rf_freq_offset, value);
    RF_TRACE("success: set freqoffset : 0x%x", freqoffset);
    return 0;
}

int wifi_rf_get_freq_offset(void)
{
    uint16_t val = 0;

    wfrf_read(wifi_rf_freq_offset, &val);

    val = val >> 4;
    val &= 0x1ff;
    RF_TRACE("success: get freq offset : 0x%x", val);
    return val;
}

void wifi_rf_do_mem_read(volatile uint32_t addr)
{
    uint16_t reg_val = 0;
    uint32_t val = 0;


/*
                            besphy_addr   code
    pmu          reg0       0x0000      hal_analogif_reg_read(0x0000)
    wf           reg0       0x601d      hal_analogif_reg_read(0x601d)
*/

    if (addr > 0x10000) {
        val = *(u32 *)addr;
        RF_TRACE("##0x%08x = 0x%08x", addr, (unsigned int)val);
    } else {
        hal_analogif_reg_read((unsigned short)addr, &reg_val);
        RF_TRACE("##0x%04x = 0x%04x", addr, reg_val);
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

/*
                            besphy_addr   code
    pmu          reg0       0x0000      hal_analogif_reg_write(0x0000)
    wf           reg0       0x601d      hal_analogif_reg_write(0x601d)
*/
    if (addr > 0x10000) {
        *(u32 *)addr = val;
        check_val = *(u32 *)addr;
        RF_TRACE("##write 0x%08x=0x%08x done .(check 0x%08x) ", addr, (unsigned int)val, (unsigned int)check_val);
    } else {
        reg_val = val;
        hal_analogif_reg_write((unsigned short)addr, reg_val);
        hal_analogif_reg_read((unsigned short)addr, &reg_val);
        RF_TRACE("##write 0x%08x=0x%08x done .(check 0x%04x)", addr, (unsigned short)val, reg_val);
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
    if (wifi_test_cmd_get() != TEST_MAC_RX) {
        if (*wifi_rf_rx_count == 0) {
            RF_TRACE("fail: chip did not receive the packet = %d", *wifi_rf_rx_count);
        return -1;
        }
        RF_TRACE("success: get current ack count = %d", *wifi_rf_rx_count);
    } else {
        if (*wifi_rf_mac_rx_count == 0) {
            RF_TRACE("fail: chip did not receive the packet = %d", *wifi_rf_mac_rx_count);
            return -1;
        }
        RF_TRACE("success: get current mac_rx count(%p) = %d", wifi_rf_mac_rx_count, *wifi_rf_mac_rx_count);
    }
    return 0;
}

int wifi_rf_set_rx_ack_statistic(void)
{
    if (wifi_test_cmd_get() != TEST_MAC_RX) {
        (*wifi_rf_rx_clear) |= (0x1 << 4);
        RF_TRACE("wifi_rf_rx_clear(%p) = 0x%08x", wifi_rf_rx_clear, *wifi_rf_rx_clear);
        if (*wifi_rf_rx_count > 0) {
            RF_TRACE("fail: reset counter fail");
            return -1;
        }
        RF_TRACE("success: reset counter of rx counter = %d", *wifi_rf_rx_count);
    } else {
        (*wifi_rf_mac_rx_count) = 0;
        RF_TRACE("mac_rx_clear wifi_rf_mac_rx_count(%p) = 0x%08x", wifi_rf_mac_rx_count, *wifi_rf_mac_rx_count);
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
    *wifi_rf_rx_clear |= 0x1 << 4;
    RF_TRACE("*wifi_rf_rx_clear(%p) = 0x%08x", wifi_rf_rx_clear, *wifi_rf_rx_clear);
    if (*wifi_rf_rx_count > 0) {
        RF_TRACE("fail: reset counter fail");
    }
    RF_TRACE("success: reset counter of rx counter = %d", *wifi_rf_rx_count);

    wifi_rwnx_mac_trx_statistic_clr();
}

int wifi_rf_set_channel(int channel, uint8_t band)
{

#if __WIFI_BAND__ == WIFI_BAND_2G_ONLY
    if (((channel < 0) || (channel > 14)) && (band == BAND_2G4)) {
        RF_TRACE("fail: 2g band set channel = %d error", channel);
        return -1;
    }
#elif __WIFI_BAND__ == WIFI_BAND_5G_ONLY
    if (((channel < 32) || (channel > 177)) && (band == BAND_5G)) {
        RF_TRACE("fail: 5g band set channel = %d error", channel);
        return -1;
    }
#else
    if ((((channel < 0) || (channel > 14)) && (band == BAND_2G4)) ||
        (((channel < 32) || (channel > 177)) && (band == BAND_5G))
    #if __WIFI_BAND__ == WIFI_BAND_TRIPLE
        || (((channel < 0) || (channel > 97)) && (band == BAND_6G))
    #endif
       ) {
        RF_TRACE("dual band fail:set channel =%d error", channel);
        return -1;
    }
#endif

    *gp_channel_control &= ~(0x7ffff << 0);
    *gp_channel_control |= (channel & 0xffff);
    *gp_channel_control |= ((band & 0x7) << 16);

    if (wifi_rf_wait_sync_finish())
        return -1;

    RF_TRACE("success: set channel: %d band: %d success", channel, band);

#ifdef FLASH_NV_FACTORY
    if ((channel <= 14) && (band == BAND_2G4)) {
        rf_test_band = BAND_2G4;
        factory_section_wifi_band_status(BAND_2G4);
    } else if ((channel > 14) && (band == BAND_5G)) {
        rf_test_band = BAND_5G;
        factory_section_wifi_band_status(BAND_5G);
#ifdef WIFI_6G
    } else if ((channel >= 1 && channel <= 97) && (band == BAND_6G)) {
        rf_test_band = BAND_6G;
        factory_section_wifi_band_status(BAND_6G);
#endif
    }
#endif

    return 0;
}

int wifi_rf_get_channel(void)
{
    RF_TRACE("success: get the current channel: %d band: %d", (*gp_channel_control & 0xffff),
            ((*gp_channel_control >> 16) & 0x7));

    return (*gp_channel_control & 0xffff);
}

int wifi_rf_enter_test_mode()
{
    RF_TRACE("success: set system enter rf test mode");
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
    pmu_reboot();
    while(1);
}

extern void hal_iomux_set_analog_i2c(void);

int wifi_rf_switch_uart_to_i2c()
{
    hal_iomux_set_analog_i2c();

    return 0;
}

static int wifi_rf_get_temperature(void)
{
    wifi_drv_current_tmprtr_get();

    return 0;
}

int wifi_rf_switch_to_bt()
{
    //gpio21
    volatile uint32_t* reg600c = (volatile uint32_t*)0x4008600c;
    volatile uint32_t* reg1004 = (volatile uint32_t*)0x40081004;
    volatile uint32_t* reg1000 = (volatile uint32_t*)0x40081000;
    volatile uint32_t* reg100c = (volatile uint32_t*)0x4008100c;

    *reg600c |= (0xf << 4);
    *reg1004 |= (0x1 << 17);
    *reg1000 |= (0x1 << 17);
    *reg100c &= ~(0x1 << 17);

    return 0;
}

#ifdef FLASH_NV_FACTORY
int channel_2_power_table_index_5g(int ch)
{
    if (ch >= 32 && ch < 44)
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
        RF_TRACE("fail: channel %d is not cali channel!", ch);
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
            g_calib_2g_param.calib_tx_power[5] = data.power;
            break;

        case 4:
            data.index = 6;
            g_calib_2g_param.calib_tx_power[6] = data.power;
            break;

        case 9:
            data.index = 7;
            g_calib_2g_param.calib_tx_power[7] = data.power;
            break;

        case 13:
            data.index = 8;
            g_calib_2g_param.calib_tx_power[8] = data.power;
            break;

        default:
            RF_TRACE("fail: this channel %d does not require calibration", channel);
            return -1;
        }
    } else {
        switch (channel) {
        case 1:
            data.index = 6;
            g_calib_2g_param.calib_tx_power[6] = data.power;
            break;

        case 7:
            data.index = 7;
            g_calib_2g_param.calib_tx_power[7] = data.power;
            break;

        case 13:
            data.index = 8;
            g_calib_2g_param.calib_tx_power[8] = data.power;
            break;

        default:
            RF_TRACE("fail: this channel %d does not require calibration", channel);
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
    data.index = channel_2_power_table_index_5g(channel);
    if (data.index <= 0 || data.index < 13 || data.index - 13 >= BAND_5G_CALIB_NUM)
        return -1;
    g_calib_5g_param.calib_tx_power[data.index - 13] = data.power;
    ret = factory_section_save_data_to_flash(FLASH_WIFI_TX_POWER_CH, &data);

    return ret;
}

#ifdef WIFI_6G
int channel_2_power_table_index_6g(int ch)
{
    if (ch % 2 == 0) {
        RF_TRACE("fail:channel %d is not cali channel!", ch);
        return -1;
    }

    if (ch >= 1 && ch < 9)
        return 0;
    else if (ch >= 9 && ch < 17)
        return 1;
    else if (ch >= 17 && ch < 25)
        return 2;
    else if (ch >= 25 && ch < 33)
        return 3;
    else if (ch >= 33 && ch < 41)
        return 4;
    else if (ch >= 41 && ch < 49)
        return 5;
    else if (ch >= 49 && ch < 57)
        return 6;
    else if (ch >= 57 && ch < 65)
        return 7;
    else if (ch >= 65 && ch < 73)
        return 8;
    else if (ch >= 73 && ch < 81)
        return 9;
    else if (ch >= 81 && ch < 89)
        return 10;
    else if (ch >= 89 && ch < 97)
        return 11;
    else if (ch == 97)
        return 12;

    return -1;
}

int wifi_rf_test_save_power_6g(int channel, uint16_t powerlevel)
{
    struct wifi_factory_data data = {0};
    int ret = 0;

    data.power = powerlevel;
    data.index = channel_2_power_table_index_6g(channel);
    if (data.index < 0)
        return -1;

    g_calib_6g_param.calib_tx_power[data.index] = data.power;
    ret = factory_section_save_data_to_flash(FLASH_WIFI_TX_POWER_CH, &data);

    return ret;
}
#endif

int wifi_rf_save_wifi_power(void)
{
    int ret = -1;
    uint32_t powerlevel;
    uint32_t cali_base = 0;
    uint8_t band = ((*gp_channel_control >> 16) & 0x7);

    uint32_t format_rate = *gp_format_rate_control;
    uint32_t bandwidth = *gp_bandwidth_control;
#if ((RF_CAP_SET_1 == WIFI_RF_CAP_SET) || (RF_CAP_SET_2 == WIFI_RF_CAP_SET))
    /* calib in 11n, mcs7, 20M */
    if ((format_rate != 0x00020007) || (bandwidth != 0)) {
#else
    /* calib in 11n, mcs3, 20M */
    if ((format_rate != 0x00020003) || (bandwidth != 0)) {
#endif
        RF_TRACE("fail: save power, format rate or bandwidth error!");
        return -1;
    }

    powerlevel = __wifi_rf_get_powerlevel(&cali_base);
    if (cali_base <= 0 || cali_base > 0x1fff) {
        RF_TRACE("fail: the powerlevel 0x%x is not within the range (0~0x1fff)", cali_base);
        return -1;
    }

    if (powerlevel != DEFALT_DIG_GAIN) {
        RF_TRACE("fail: powerlevel = 0x%x, do not allow save powerlevel", powerlevel);
        return -1;
    }

    int ch = wifi_rf_get_channel();
    if (band < BAND_6G) {
        if (ch >= 1 && ch <= 14)
            ret = wifi_rf_test_save_power_2g(ch, cali_base);
        else if (ch >= 32 && ch <= 177)
            ret = wifi_rf_test_save_power_5g(ch, cali_base);
        else
            ret = -1;
#ifdef WIFI_6G
    } else {
        if (ch >= 1 && ch <= 97)
            ret = wifi_rf_test_save_power_6g(ch, cali_base);
        else
            ret = -1;
#endif
    }

    if (!ret) {
        RF_TRACE("success: save ch = %u, powerlevel = 0x%04x success!", ch, cali_base);
    } else {
        RF_TRACE("fail: save power failed!");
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
        RF_TRACE("fail: the reps buffer is too small");
        return -1;
    }

    if (!wifi_data) {
        RF_TRACE("fail: get powerlevel from flash failed!");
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

#ifdef WIFI_6G
    for (i = 0; i < 13; i++)
        RF_TRACE("power_cali_table_6G[%d]= 0x%04x", i, wifi_data->data.tx_power_ch_6G[i]);
#endif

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
#if ((RF_CAP_SET_1 == WIFI_RF_CAP_SET) || (RF_CAP_SET_2 == WIFI_RF_CAP_SET))
    /* calib in 11n, mcs7, 20M */
    if ((format_rate != 0x00020007) || (bandwidth != 0)) {
#else
    /* calib in 11n, mcs3, 20M */
    if ((format_rate != 0x00020003) || (bandwidth != 0)) {
#endif
        RF_TRACE("fail: save freqoffset, format rate or bandwidth error!");
        return -1;
    }

    data.xtal = wifi_rf_get_freq_offset();
    ret = factory_section_save_data_to_flash(FLASH_WIFI_XTAL, &data);
    if (!ret) {
        RF_TRACE("success: save freq cali = 0x%04x, success", data.xtal);
    } else {
        RF_TRACE("fail: save freqoffest failed!");
    }

    return 0;
}

int wifi_rf_save_wifi_power_calib_finish_flag(void)
{
    int ret = 0;
    struct wifi_factory_data data = {0};
    uint32_t format_rate = *gp_format_rate_control;
    uint32_t bandwidth = *gp_bandwidth_control;
#if ((RF_CAP_SET_1 == WIFI_RF_CAP_SET) || (RF_CAP_SET_2 == WIFI_RF_CAP_SET))
    /* calib in 11n, mcs7, 20M */
    if ((format_rate != 0x00020007) || (bandwidth != 0)) {
#else
    /* calib in 11n, mcs3, 20M */
    if ((format_rate != 0x00020003) || (bandwidth != 0)) {
#endif
        RF_TRACE("fail: set power calib finish flag, format rate or bandwidth error!");
        return -1;
    }

    data.power_type = 0x1;

    if (rf_test_band == BAND_5G) {
        g_calib_5g_param.config_tx_flags = 1;
    } else if(rf_test_band == BAND_2G4) {
        if (wifi_rf_is_new_channel_mode()) {
            data.power_type = 0x2;
            g_calib_2g_param.config_tx_flags = 2;
        } else {
            data.power_type = 0x1;
            g_calib_2g_param.config_tx_flags = 1;
        }
#ifdef WIFI_6G
    } else if (rf_test_band == BAND_6G) {
        g_calib_6g_param.config_tx_flags = 1;
#endif
    }

    ret = factory_section_save_data_to_flash(FLASH_WIFI_POWER_TYPE, &data);
    if (!ret) {
        RF_TRACE("success: set power calib finish flag success");
    } else {
        RF_TRACE("fail: save power calib finish flag, failed!");
    }
    return 0;
}

int wifi_rf_save_wifi_power_calib_finish_5g_flag(void)
{
    int ret = 0;
    struct wifi_factory_data data = {0};

    data.power_type = 0x1;

    if (rf_test_band == BAND_5G) {
        g_calib_5g_param.config_tx_flags = 1;
    }

    ret = factory_section_save_data_to_flash(FLASH_WIFI_POWER_TYPE, &data);
    if (!ret) {
        RF_TRACE("success: set power calib finish 5G flag success");
    } else {
        RF_TRACE("fail: save power calib finish 5G flag, failed!");
    }
    return 0;
}

int wifi_rf_get_wifi_freqoffest()
{
    factory_section_wifi_t *wifi_data = factory_section_get_wifi_data();

    if (!wifi_data) {
        RF_TRACE("fail: get freqoffest failed!");
        return -1;
    }

    RF_TRACE("success: get freq clai: 0x%04x, cali_flag = %d success", wifi_data->data.freq_cal, wifi_data->data.freq_cal_flags);

    return 0;
}

int wifi_rf_set_wifi_addr(char addr[])
{
    int ret = 0;
    struct wifi_factory_data data = {0};

    if (strlen(addr) == 17)
        str2mac(addr, data.wifi_addr);
    else {
        RF_TRACE("fail: input address format error");
        return -1;
    }

    ret = factory_section_save_data_to_flash(FLASH_WIFI_ADDRESS, &data);
    if (!ret) {
        RF_TRACE("success: save address %02x:%02x:%02x:%02x:%02x:%02x, success",
                 data.wifi_addr[0], data.wifi_addr[1], data.wifi_addr[2], data.wifi_addr[3], data.wifi_addr[4], data.wifi_addr[5]);
    } else {
        RF_TRACE("fail: save address failed!");
    }
    return 0;
}

int wifi_rf_get_wifi_addr()
{
    factory_section_wifi_t *wifi_data = factory_section_get_wifi_data();

    if (!wifi_data) {
        RF_TRACE("fail: get address failed!");
        return -1;
    }

    RF_TRACE("success: Get wifi addr: %02x:%02x:%02x:%02x:%02x:%02x", wifi_data->data.mac_addr[0], wifi_data->data.mac_addr[1],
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

volatile uint32_t gp_wifi_tx_mode = 0;

int wifi_rf_tx_suspened(void)
{
    if (((*gp_rw_test_reg & 0xff) == TEST_MACBYP_MODE_TX_CONTINUOUS) || \
        ((*gp_rw_test_reg & 0xff) == TEST_MACBYP_MODE_TX_SINGLE)) {
            gp_wifi_tx_mode = *gp_rw_test_reg & 0xff;
    }
    if (gp_wifi_tx_mode  == TEST_MACBYP_MODE_TX_SINGLE) {
        wifi_rf_test_mode(TEST_TX_SEND_SUSPEND);
        return 0;
    } else if (gp_wifi_tx_mode  == TEST_MACBYP_MODE_TX_CONTINUOUS) {
        wifi_drv_set_rf_trx_status(WIFI_RF_TX_OFF_DR);
        return 0;
    }
    return -1;
}

int wifi_rf_tx_resume(void)
{
    if (((*gp_rw_test_reg & 0xff) == TEST_MACBYP_MODE_TX_CONTINUOUS) || \
        ((*gp_rw_test_reg & 0xff) == TEST_MACBYP_MODE_TX_SINGLE)) {
            gp_wifi_tx_mode = *gp_rw_test_reg & 0xff;
    }

    if (gp_wifi_tx_mode == TEST_MACBYP_MODE_TX_SINGLE) {
        wifi_rf_test_mode(TEST_TX_SEND_RESUME);
        return 0;
    } else if (gp_wifi_tx_mode == TEST_MACBYP_MODE_TX_CONTINUOUS) {
        wifi_drv_set_rf_trx_status(WIFI_RF_TX_ON_DR);
        return 0;
    }
    return -1;
}

void wifi_rf_txon_on(void)
{
    wifi_drv_set_rf_trx_status(WIFI_RF_TX_ON_RX_OFF_DR);
}

void wifi_rf_txon_off(void)
{
    wifi_drv_set_rf_trx_status(WIFI_RF_TRX_DR_CLEAR);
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

int wifi_rf_dump_reg(char* argv[])
{
    volatile uint32_t start_addr, end_addr;
    uint16_t reg_val;
    uint32_t val, i = 0, count = 0;
    uint8_t test_case = 0;

    start_addr = strtoul(argv[2], NULL, 16);
    end_addr = strtoul(argv[3], NULL, 16);

/*
                         besphy_addr  code
    pmu          reg0    0000         hal_analogif_reg_read(0x0000)
    wf           reg0    1c00         hal_analogif_reg_read(0x1c00)
*/
    if (start_addr > 0x10000000) {
        test_case = 3;
        count = (end_addr - start_addr) / 4;
    } else if (((start_addr >> 13) & 0x3) == 0x3) {
        test_case = 1;
        count = (end_addr - start_addr);
    } else {
        TRACE(0,"fail: config reg error !!!");
        return -1;
    }

    if (count > 2000 || end_addr < start_addr) {
        TRACE(0,"fail: dump num is %d max is 2000,start addr = 0x%0x end addr = 0x%0x", count, start_addr, end_addr);
        return -1;
    }

    for (i = 0; i <= count; i++) {
       if (test_case == 1) {
           hal_analogif_reg_read((unsigned short)start_addr, &reg_val);
           TRACE(0, "0x%04x = 0x%04x", start_addr, reg_val);
           start_addr += 1;
           osDelay(50);
       } else if (test_case == 3) {
           val = *(u32 *)start_addr;
           TRACE(0, "0x%08x = 0x%08x",start_addr, val);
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
        RF_TRACE("fail: input address format error");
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
        RF_TRACE("fail: input address format error");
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

int wifi_check_is_rf_mode()
{
    if (gp_rw_test_reg == NULL || gp_rw_test_tx_cfg == NULL || \
        gp_rw_test_flag == NULL || gp_rw_test_he_tb_ext == NULL || \
        gp_channel_control == NULL || gp_bandwidth_control == NULL || \
        gp_format_rate_control == NULL || gp_frame_interval_control == NULL ||\
        gp_frame_len_control == NULL) {
        return 0;
    } else {
        return 1;
    }
}

int wifi_rf_set_own_addr(uint8_t* own_addr)
{
    uint8_t own_buf[6] = {0x00};
    int ret = 0;
    if (strlen((const char*)own_addr) == 17)
        str2mac((const char*)own_addr, own_buf);
    else {
        RF_TRACE("fail: input address format error");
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
        RF_TRACE("fail: input address format error");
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

#if WIFI_CALI
#ifdef __RF_DIG_GAIN_USED__
static int wifi_rf_set_nonsig_pwr(int16_t pwr)
{
    int ret = 0;

    if (!wifi_drv_set_nonsig_pwr(pwr))
        ret = -1;

    if (!ret)
        RF_TRACE("success: to set tx pwr: %d.%d(dBm)", pwr / 10, abs(pwr) % 10);
    else
        RF_TRACE("fail: to set tx pwr: %d", pwr);

    return ret;
}

static int16_t wifi_rf_get_nonsig_pwr(void)
{
    int16_t pwr = 0;

    if (wifi_drv_get_current_pwr(&pwr)) {
        RF_TRACE("success: to get tx pwr: %d.%d(dBm)", pwr / 10, abs(pwr) % 10);
    } else {
        pwr = 0;
        RF_TRACE("fail: to get tx pwr");
    }

    return pwr;
}
#endif
#endif

void wifi_share_mem_do_rx_dump_start(uint8_t mode, uint8_t pos)
{
    int ret = 0;

    ret = wifi_share_mem_rx_dump_start(mode, pos);
    if (!ret) {
        TRACE(0, "success: share mem rx dump successfully");
    } else {
        TRACE(0, "fail: share mem rx dump unsuccessfully !!!");
    }
}

void wifi_share_mem_do_rx_dump_finish(void)
{
    int ret = 0;
    ret = wifi_share_mem_rx_dump_finish();
    if (!ret) {
        TRACE(0, "success: share mem rx dump stop successfully");
    } else {
        TRACE(0, "fail: share mem rx dump stop unsuccessfully !!!");
    }
}

void wifi_mem_do_rx_dump_start(uint8_t mem_offset, uint8_t mem_num, uint8_t mode, uint8_t pos)
{
    int ret = 0;
    ret = wifi_mem_rx_dump_start(mem_offset, mem_num, mode, pos);
    if (!ret) {
        TRACE(0, "success: rx dump successfully");
    } else {
        TRACE(0, "fail: rx dump unsuccessfully !!!");
    }
}

void wifi_mem_do_rx_dump_finish(void)
{
    int ret = 0;
    ret = wifi_mem_rx_dump_finish();

    if (!ret) {
        TRACE(0, "success: rx dump stop successfully");
    } else {
        TRACE(0, "fail: rx dump stop unsuccessfully !!!");
    }
}

#ifdef APSRAM_ENABLE
void wifi_mem_do_cycle_dump(uint8_t mem_offset, uint8_t mem_num, uint8_t mode,
                            uint8_t pos, uint32_t apsram_num)
{
    int ret = 0;
    ret = wifi_cycle_dump_start(mem_offset, mem_num, mode, pos, apsram_num);
    if (!ret) {
        TRACE(0, "success: cycle dump successfully");
    } else {
        TRACE(0, "fail: cycle dump unsuccessfully !!!");
    }
}

void wifi_mem_do_cycle_dump_finish(void)
{
    int ret = 0;
    ret = wifi_mem_cycle_dump_finish();

    if (!ret) {
        TRACE(0, "success: cycle dump stop successfully");
    } else {
        TRACE(0, "fail: cycle dump stop unsuccessfully !!!");
    }
}
#endif // APSRAM_ENABLE

/*
 * If support the cmd, using TRACE(), otherwise using RF_TACE() in the function.
 * Actually, there is only the last else branch, using RF_TACE().
 */
int rf_cmd_process(int argc, char **argv)
{
    if (argc < 2)
        goto invalid_argc;

    TRACE(0, "do cmd %s", argv[1]);

    if (!mystrcmp("start", argv[1])) {
        wifi_rf_enter_test_mode();
        return 0;
    }
    //read/write/dump cmd/set/get mac addr
    if (!mystrcmp("lmac", argv[1])) {

        wifi_rf_uart0_to_lmac();
        return 0;
    } else if (!mystrcmp("read", argv[1])) {
        if (argc == 3)
            wifi_rf_mem_read(argv);
        else
            goto invalid_argc;
        return 0;
    } else if (!mystrcmp("dump_reg", argv[1])) {

        wifi_rf_dump_reg(argv);
        return 0;
    } else if (!mystrcmp("write", argv[1])) {
        if (argc == 4)
            wifi_rf_mem_write(argv);
        else
            goto invalid_argc;
        return 0;
    } else if (!mystrcmp("i2c", argv[1])) {
        wifi_rf_switch_uart_to_i2c();
        return 0;
    } else if(!mystrcmp("get_temp", argv[1])) {

        wifi_rf_get_temperature();
        return 0;

#ifdef FLASH_NV_FACTORY
    } else if (!mystrcmp("set_addr", argv[1])) {
        if (argc == 3)
            wifi_rf_set_wifi_addr(argv[2]);
        else
            goto invalid_argc;
        return 0;
    } else if (!mystrcmp("get_addr", argv[1])) {
        wifi_rf_get_wifi_addr();
        return 0;
#endif
    } else if (!mystrcmp("share_dump_start", argv[1])) {
        wifi_share_mem_do_rx_dump_start(atoi(argv[2]), atoi(argv[3]));
        return 0;

    } else if (!mystrcmp("share_dump_stop", argv[1])) {
        wifi_share_mem_do_rx_dump_finish();
        return 0;

    } else if(!mystrcmp("dump_start", argv[1])) {
        if (argc == 6) {
            wifi_mem_do_rx_dump_start(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
            return 0;
        } else {
            TRACE(0, "fail: ERROR_ARG");
            return -1;
        }

    } else if (!mystrcmp("dump_stop", argv[1])) {
        wifi_mem_do_rx_dump_finish();
        return 0;
    }
#ifdef APSRAM_ENABLE
    else if(!mystrcmp("cycle_dump", argv[1])) {
        if (argc == 7) {
            wifi_mem_do_cycle_dump(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]),
                                   atoi(argv[6]));
            return 0;
        } else {
            TRACE(0, "fail: ERROR_ARG");
            return -1;
        }
    } else if (!mystrcmp("cycle_dump_stop", argv[1])) {
        wifi_mem_do_cycle_dump_finish();
        return 0;
    }
#endif // APSRAM_ENABLE

    if (wifi_check_is_rf_mode() == 0) {
        RF_TRACE("fail: ERROR is not rf test mode");
        return -1;
    }
    if(!mystrcmp("byp_rx", argv[1])) {

        wifi_rf_test_mode(TEST_MACBYP_MODE_RX);
    } else if(!mystrcmp("rx", argv[1])) {

        wifi_rf_test_mode(TEST_MACBYP_MODE_RX);
    }  else if(!mystrcmp("byp_tx_sgl", argv[1])) {

        wifi_rf_test_mode(TEST_MACBYP_MODE_TX_SINGLE);
    } else if(!mystrcmp("tx", argv[1])) {

        wifi_rf_test_mode(TEST_MACBYP_MODE_TX_SINGLE);
    }  else if(!mystrcmp("byp_tx_ctn", argv[1])) {

        wifi_rf_test_mode(TEST_MACBYP_MODE_TX_CONTINUOUS);
    } else if(!mystrcmp("tx_tone", argv[1])) {

        wifi_rf_test_mode(TEST_TX_TONE);
    } else if(!mystrcmp("dc_tone", argv[1])) {

        wifi_rf_test_mode(TEST_DC_TONE);
    } else if (!mystrcmp("memory_tx", argv[1])) {

        wifi_rf_test_mode(TEST_MEM_TX);
    } else if(!mystrcmp("rx_tone", argv[1])){

        wifi_rf_test_mode(TEST_RX_TONE);
    } else if(!mystrcmp("mac_tx", argv[1])) {

        wifi_rf_test_mode(TEST_MAC_TX);
    } else if(!mystrcmp("mac_tx_unicast", argv[1])) {

        wifi_rf_test_mode(TEST_MAC_TX_UNICAST);
    }else if(!mystrcmp("mac_rx", argv[1])) {

        wifi_rf_test_mode(TEST_MAC_RX);
    } else if(!mystrcmp("trg_send", argv[1])) {

        wifi_rf_test_mode(TEST_TRIANGLE_SEND);
    } else if(!mystrcmp("tx_suspend", argv[1])) {

        wifi_rf_tx_suspened();
    } else if(!mystrcmp("tx_resume", argv[1])) {

        wifi_rf_tx_resume();
    } else if(!mystrcmp("bandwidth", argv[1])) {
        if (argc == 3)
            wifi_rf_set_bandwidth(atoi(argv[2]));
        else
            goto invalid_argc;
    } else if(!mystrcmp("format", argv[1])) {
        if (argc == 3)
            wifi_rf_set_format(atoi(argv[2]));
        else
            goto invalid_argc;
    } else if(!mystrcmp("rate_only", argv[1])) {
        if (argc == 3)
            wifi_rf_set_rate_only(atoi(argv[2]));
        else
            goto invalid_argc;
    } else if(!mystrcmp("rate", argv[1])) {
        if (argc == 3)
            wifi_rf_set_format_rate(atoi(argv[2]));
        else
            goto invalid_argc;
    } else if(!mystrcmp("frame_length", argv[1])) {
        if (argc == 3) {
            uint32_t val = strtoul(argv[2], NULL, 16);
            wifi_rf_set_length_of_frame(val);
        } else {
            goto invalid_argc;
        }
    } else if(!mystrcmp("get_frame_length", argv[1])) {

        wifi_rf_get_length_of_frame();
    } else if(!mystrcmp("interval", argv[1])) {
        if (argc == 3) {
            uint32_t val = strtoul(argv[2], NULL, 16);
            wifi_rf_set_interval_of_frame(val);
        } else {
            goto invalid_argc;
        }
    } else if(!mystrcmp("get_interval", argv[1])) {

        wifi_rf_get_interval_of_frame();
#if WIFI_CALI
#ifdef __RF_DIG_GAIN_USED__
    } else if(!mystrcmp("powerlevel", argv[1])) {
        if (argc == 3) {
            uint32_t val = strtoul(argv[2], NULL, 16);
            wifi_rf_set_powerlevel(val);
        } else {
            goto invalid_argc;
        }
    } else if(!mystrcmp("get_powerlevel", argv[1])) {

        wifi_rf_get_powerlevel();
#endif
#if __FLASH_FREQ_OFFSET_UESD__
    } else if(!mystrcmp("freqoffset", argv[1])) {
        if (argc == 3) {
            uint32_t val = strtoul(argv[2], NULL, 16);
            wifi_rf_set_freq_offset(val);
        } else {
            goto invalid_argc;
        }
    } else if(!mystrcmp("get_freqoffset", argv[1])) {

        wifi_rf_get_freq_offset();
#endif
#endif
    } else if(!mystrcmp("channel", argv[1])) {
        if ((argc == 3) || (argc == 4)) {
            if (argc == 3) {
                if (atoi(argv[2]) <= 14) {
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
    } else if(!mystrcmp("get_channel", argv[1])) {

        wifi_rf_get_channel();
    } else if(!mystrcmp("set_chan_mode", argv[1])) {

        wifi_rf_set_new_channel_mode();
    } else if(!mystrcmp("rx_ackset", argv[1])) {

        wifi_rf_set_rx_ack_statistic();
    } else if(!mystrcmp("rx_ackread", argv[1])) {

        wifi_rf_rx_ack_statistic();
#ifdef FLASH_NV_FACTORY
    } else if (!mystrcmp("save", argv[1])) {
        TRACE(0, "save_pwr");
        wifi_rf_save_wifi_power();
    } else if (!mystrcmp("get_save", argv[1])) {
        TRACE(0, "stub cmd: get_save");
        wifi_rf_get_wifi_power();
    } else if (!mystrcmp("save_freqoffset", argv[1])) {
        TRACE(0, "stub cmd : save_freqoffset");
        wifi_rf_save_wifi_freqoffest();
    } else if (!mystrcmp("get_save_freqoffset", argv[1])) {
        TRACE(0, "stub cmd: get_save_freqoffset");
        wifi_rf_get_wifi_freqoffest();
    } else if (!mystrcmp("power_calib_finish", argv[1])) {
        TRACE(0, "stub cmd : power_calib_finish");
        wifi_rf_save_wifi_power_calib_finish_flag();
#endif
    } else if (!mystrcmp("tobt", argv[1])) {
        TRACE(0, "stub cmd : switch to bt");
        wifi_rf_switch_to_bt();
#if WIFI_CALI
#ifdef __RF_DIG_GAIN_USED__
    } else if (!mystrcmp("tpt_en", argv[1])) {
        TRACE(0, "enable tpt ...");
        wifi_rf_temp_calibration_open();
#endif
#endif
    } else if (!mystrcmp("rx_sa_addr", argv[1])) {
        if (argc == 3)
            wifi_rf_set_sa_addr((uint8_t *)argv[2]);
        else
            goto invalid_argc;
    } else if (!mystrcmp("rx_da_addr", argv[1])) {
        if (argc == 3)
            wifi_rf_set_da_addr((uint8_t *)argv[2]);
        else
            goto invalid_argc;
    } else if (!mystrcmp("tx_own_addr", argv[1])) {
        if (argc == 3)
            wifi_rf_set_own_addr((uint8_t *)argv[2]);
        else
            goto invalid_argc;
    } else if (!mystrcmp("tx_dst_addr", argv[1])) {
        if (argc == 3)
            wifi_rf_set_dst_addr((uint8_t *)argv[2]);
        else
            goto invalid_argc;
    } else if (!mystrcmp("close_pa", argv[1])) {
        wifi_rf_close_pa_en(true);

    } else if (!mystrcmp("open_pa", argv[1])) {
        wifi_rf_close_pa_en(false);

    } else if (!mystrcmp("txon_on", argv[1])) {

        wifi_rf_txon_on();
    } else if (!mystrcmp("txon_off", argv[1])) {

        wifi_rf_txon_off();
    }  else if (!mystrcmp("tri_step", argv[1])) {
        if (argc == 3) {
            uint32_t val = strtoul(argv[2], NULL, 16);
            wifi_rf_set_triangle_step(val);
        } else {
            goto invalid_argc;
        }
    } else if (!mystrcmp("get_tri_step", argv[1])) {

        wifi_rf_get_triangle_step();
    } else if (!mystrcmp("tri_gain", argv[1])) {
        if (argc == 3) {
            uint32_t val = strtoul(argv[2], NULL, 16);
            wifi_rf_set_triangle_gain(val);
        } else {
            goto invalid_argc;
        }
    }  else if (!mystrcmp("get_tri_gain", argv[1])) {

        wifi_rf_get_triangle_gain();
    } else if (!mystrcmp("rx_stats", argv[1])) {

        wifi_rf_get_mac_rx_status();
    } else if (!mystrcmp("tx_stats", argv[1])) {

        wifi_rf_get_mac_tx_status();
    } else if (!mystrcmp("mac_trx_statclr", argv[1])) {

        wifi_rf_mac_trx_statistic_clr();
#if WIFI_CALI
#ifdef __RF_DIG_GAIN_USED__
    } else if (!mystrcmp("set_tx_pwr", argv[1])) {
        if (argc == 3) {
            wifi_rf_set_nonsig_pwr(atoi(argv[2]));
        } else {
            goto invalid_argc;
        }
    } else if (!mystrcmp("get_tx_pwr", argv[1])) {
        wifi_rf_get_nonsig_pwr();
#endif
#endif
    } else {
        /* ---> only here use RF_TRACE(), other uses TRACE() in this function! */
        RF_TRACE("fail: not support this cmd");
        return -1;
    }
    return 0;

invalid_argc:
    RF_TRACE("fail: invalid parameters");
    return -1;
}

#if 1//def FHOST_DEVICE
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
    g_Argc = j;

    //RF_TRACE("argc = %s g_Argc = %d ",argstr ,g_Argc);
    //for(i = 0; i < j + 1; i++)
    for (i = 0; i < j; i++) {
        g_Argv[i] = &g_ArgvBuf[i+1][0];
        //RF_TRACE("g_Argv[%d] = %s ", i,g_Argv[i]);
    }
    rf_cmd_process(g_Argc, g_Argv);

    return ret;
}
#endif
