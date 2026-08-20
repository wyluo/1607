#include "alsa_config.h"
#include "alsa_extra.h"
#include "hal_trace.h"

#ifdef ALSA_AUDIO_PROCESS_EN
#include "alsa.h"
#include <stdio.h>
#include "cmsis_os.h"
#include "audio_process.h"
#include "string.h"
#include "tgt_hardware.h"
#ifdef AUDIO_PROCESS_IN_CP
#include "cp_server.h"
#include "hal_location.h"
#endif
#ifdef MULTI_AUDIO_PROCESS_CFG
#include "tg_odm.h"
#endif
#if defined(EXTERNAL_SET_SW_IIR_EQ)
#include "tg_eq.h"
#endif
typedef enum
{
    ALSA_AUDIO_PROCESS_DEFAULT_MODE = 0,
    ALSA_AUDIO_PROCESS_TUNING_MODE,
} alsa_audio_process_mode_t;

#ifdef AUDIO_PROCESS_IN_CP
CP_BSS_LOC
#endif
static alsa_audio_process_mode_t alsa_audio_process_mode = ALSA_AUDIO_PROCESS_DEFAULT_MODE;

#ifdef AUDIO_PROCESS_IN_CP
CP_BSS_LOC
#endif
osMutexDef(alsa_audio_process_mtx);

#ifdef AUDIO_PROCESS_IN_CP
CP_BSS_LOC
#endif
static osMutexId alsa_audio_process_mtx_id = NULL;

#if defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
#define ALSA_AUDIO_PROCESS_BUF_SIZE ALSA_PLAYBACK_DMA_BUFFER_SIZE
#ifdef AUDIO_PROCESS_IN_CP
CP_BSS_LOC
#endif
static uint8_t alsa_audio_process_buffer[ALSA_AUDIO_PROCESS_BUF_SIZE] __attribute__((aligned(4)));
#endif

#if defined(__SW_IIR_EQ_PROCESS__)
// static uint8_t audio_eq_sw_iir_index = 0; /* Not used */
extern const IIR_CFG_T *const audio_eq_sw_iir_cfg_list[];
#ifdef AUDIO_PROCESS_SUPPORT_APPEND_CFG
extern const IIR_CFG_T *const audio_eq_sw_iir_append_cfg_list[];
#endif
#endif

#if defined(__HW_FIR_EQ_PROCESS__)
static uint8_t audio_eq_hw_fir_index = 0;
extern const FIR_CFG_T *const audio_eq_hw_fir_cfg_list[];
#endif

#if defined(__HW_DAC_IIR_EQ_PROCESS__)
static uint8_t audio_eq_hw_dac_iir_index = 0;
extern const IIR_CFG_T *const audio_eq_hw_dac_iir_cfg_list[];
#endif

#if defined(__HW_IIR_EQ_PROCESS__)
static uint8_t audio_eq_hw_iir_index = 0;
extern const IIR_CFG_T *const audio_eq_hw_iir_cfg_list[];
#endif

#if defined(EXTERNAL_SET_SW_IIR_EQ)
extern const IIR_CFG_T *const audio_eq_sw_env_cfg_list[];
extern const IIR_CFG_T *const audio_eq_sw_vol_cfg_list[][EQ_SW_IIR_VOL_CFG_NUM];
#endif

static void alsa_audio_process_mtx_init(void);
static int lock_alsa_audio_process(void);
static int unlock_alsa_audio_process(void);
static int alsa_audio_process_mode_set(alsa_audio_process_mode_t mode);
static alsa_audio_process_mode_t alsa_audio_process_mode_get(void);

#ifdef AUDIO_PROCESS_IN_CP
static void CP_TEXT_SRAM_LOC audio_process_cp_task(void *param)
{
    CP_MSG_EQ_DRC_T *eq_msg = (CP_MSG_EQ_DRC_T *)param;
    audio_process_run((uint8_t *)eq_msg->buf_addr, (uint32_t)eq_msg->buf_len);
    eq_msg->result = 0;
}

static int audio_process_send_to_cp(uint8_t *buf, uint32_t len)
{
    CP_MSG_EQ_DRC_T eq_msg;
    eq_msg.buf_addr = (uint32_t)buf;
    eq_msg.buf_len = (uint32_t)len;
    cp_server_send_msg_to_cp(CP_SRV_ID_EQ_DRC, (void *)&eq_msg);
    return eq_msg.result;
}
#endif

static uint8_t g_current_eq_index = 0;

static uint8_t alsa_get_eq_index()
{
#ifdef MULTI_AUDIO_PROCESS_CFG
    return tg_odm_id_to_audio_process_id();
#endif
    return g_current_eq_index;
}

#if defined(EXTERNAL_SET_SW_IIR_EQ)
static int merge_iir_cfg(const IIR_CFG_T *iir_cfg_1, const IIR_CFG_T *iir_cfg_2, IIR_CFG_T *iir_cfg_merged);
static int alsa_set_external_sw_iir_eq(void)
{
    int vol_eq_idx = tg_eq_get("volume");
    int env_eq_idx = tg_eq_get("env");
    if (vol_eq_idx < 0) {
        vol_eq_idx = 0;
    }
    if (env_eq_idx < 0) {
        env_eq_idx = 0;
    }
    TRACE(0, "%s vol_eq_idx %d env_eq_idx %d", __func__, vol_eq_idx, env_eq_idx);
    IIR_CFG_T iir_cfg = {0};
    merge_iir_cfg(audio_eq_sw_env_cfg_list[env_eq_idx], audio_eq_sw_vol_cfg_list[env_eq_idx][vol_eq_idx], &iir_cfg);

    return audio_eq_set_cfg(NULL, &iir_cfg, AUDIO_EQ_TYPE_SW_IIR);
}
#endif

static uint32_t alsa_set_eq(AUDIO_EQ_TYPE_T audio_eq_type, uint8_t index)
{
    FIR_CFG_T fir_cfg;
    memset(&fir_cfg, 0, sizeof(FIR_CFG_T));
    IIR_CFG_T iir_cfg;
    memset(&iir_cfg, 0, sizeof(IIR_CFG_T));

    TRACE(0, "[%s] audio_eq_type=%d, index=%d", __func__, audio_eq_type, index);

#if defined(__SW_IIR_EQ_PROCESS__) || defined(__HW_FIR_EQ_PROCESS__) || defined(__HW_DAC_IIR_EQ_PROCESS__) || defined(__HW_IIR_EQ_PROCESS__)
    switch (audio_eq_type)
    {
#if defined(__SW_IIR_EQ_PROCESS__)
    case AUDIO_EQ_TYPE_SW_IIR:
    {
        if (index >= EQ_SW_IIR_LIST_NUM)
        {
            TRACE(0, "[%s] index %u > EQ_SW_IIR_LIST_NUM", __func__, index);
            return 1;
        }

        memcpy(&iir_cfg, audio_eq_sw_iir_cfg_list[index], sizeof(IIR_CFG_T));
    }
    break;
#endif

#if defined(__HW_FIR_EQ_PROCESS__)
    case AUDIO_EQ_TYPE_HW_FIR:
    {
        if (index >= EQ_HW_FIR_LIST_NUM)
        {
            TRACE(0, "[%s] index %u > EQ_HW_FIR_LIST_NUM", __func__, index);
            return 1;
        }

        memcpy(&fir_cfg, audio_eq_hw_fir_cfg_list[index], sizeof(FIR_CFG_T));
    }
    break;
#endif

#if defined(__HW_DAC_IIR_EQ_PROCESS__)
    case AUDIO_EQ_TYPE_HW_DAC_IIR:
    {
        if (index >= EQ_HW_DAC_IIR_LIST_NUM)
        {
            TRACE(0, "[%s] index %u > EQ_HW_DAC_IIR_LIST_NUM", __func__, index);
            return 1;
        }

        memcpy(&iir_cfg, audio_eq_hw_dac_iir_cfg_list[index], sizeof(IIR_CFG_T));
    }
    break;
#endif

#if defined(__HW_IIR_EQ_PROCESS__)
    case AUDIO_EQ_TYPE_HW_IIR:
    {
        if (index >= EQ_HW_IIR_LIST_NUM)
        {
            TRACE(0, "[%s] index %u > EQ_HW_IIR_LIST_NUM", __func__, index);
            return 1;
        }

        memcpy(&iir_cfg, audio_eq_hw_iir_cfg_list[index], sizeof(IIR_CFG_T));
    }
    break;
#endif
    default:
    {
        ASSERT(false, "[%s]Error eq type!", __func__);
    }
    }
#endif

#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
    if (alsa_audio_process_bypass_eq_get())
    {
        TRACE(0, "Bypass EQ : disable iir filter");
        iir_cfg.num = 0;
    }
#endif

    return audio_eq_set_cfg(&fir_cfg, &iir_cfg, audio_eq_type);
}

#if defined(AUDIO_PROCESS_SUPPORT_APPEND_CFG) || defined(EXTERNAL_SET_SW_IIR_EQ)
static int merge_iir_cfg(const IIR_CFG_T *iir_cfg_1, const IIR_CFG_T *iir_cfg_2, IIR_CFG_T *iir_cfg_merged)
{
    if (!(iir_cfg_merged && iir_cfg_1 && iir_cfg_2))
    {
        TRACE(0, "%s arg NULL error", __func__);
        return -1;
    }
    if ((iir_cfg_1->num + iir_cfg_2->num) > IIR_PARAM_NUM)
    {
        TRACE(0, "%s num error", __func__);
        return -1;
    }

#if 0
    if (iir_cfg_1->gain0 != iir_cfg_2->gain0)
    {
        TRACE(0, "%s gain0 error", __func__);
        return -1;
    }
    if (iir_cfg_1->gain1 != iir_cfg_2->gain1)
    {
        TRACE(0, "%s gain1 error", __func__);
        return -1;
    }
#endif

    uint8_t offset = 0;
    iir_cfg_merged->gain0 = iir_cfg_1->gain0;
    iir_cfg_merged->gain1 = iir_cfg_1->gain1;
    iir_cfg_merged->num = iir_cfg_1->num + iir_cfg_2->num;

    offset = 0;
    memcpy(&iir_cfg_merged->param[offset], &iir_cfg_1->param[0], sizeof(IIR_PARAM_T) * iir_cfg_1->num);
    offset = iir_cfg_1->num;
    memcpy(&iir_cfg_merged->param[offset], &iir_cfg_2->param[0], sizeof(IIR_PARAM_T) * iir_cfg_2->num);
    return 0;
}
#endif

int alsa_audio_process_append_cfg(uint8_t cfg_index)
{
#ifdef AUDIO_PROCESS_SUPPORT_APPEND_CFG
    uint8_t normal_index = alsa_get_eq_index();
    IIR_CFG_T iif_cfg_new;
    memset(&iif_cfg_new, 0, sizeof(IIR_CFG_T));

    if (0 == merge_iir_cfg(audio_eq_sw_iir_cfg_list[normal_index], audio_eq_sw_iir_append_cfg_list[cfg_index], &iif_cfg_new))
    {
        return audio_eq_set_cfg(NULL, &iif_cfg_new, AUDIO_EQ_TYPE_SW_IIR);
    }
    return -1;
#else
    TRACE(0, "%s current not support", __func__);
    return 0;
#endif
}

int alsa_audio_process_append_cfg_on_vol_changed(uint32_t vol)
{
#ifdef AUDIO_PROCESS_SUPPORT_APPEND_CFG
    uint8_t index = 0;
    bool append = false;
    bool restore = false;
    static uint32_t last_vol = 0;

    if (vol >= 0 && vol < 30)
    {
        if (!(last_vol >= 0 && last_vol < 30))
        {
            restore = true;
        }
    }
    else if (vol >= 30 && vol < 40)
    {
        if (!(last_vol >= 30 && last_vol < 40))
        {
            append = true;
            index = 5;
        }
    }
    else if (vol >= 40 && vol < 50)
    {
        if (!(last_vol >= 40 && last_vol < 50))
        {
            append = true;
            index = 4;
        }
    }
    else if (vol >= 50 && vol < 60)
    {
        if (!(last_vol >= 50 && last_vol < 60))
        {
            append = true;
            index = 3;
        }
    }
    else if (vol >= 60 && vol < 70)
    {
        if (!(last_vol >= 60 && last_vol < 70))
        {
            append = true;
            index = 2;
        }
    }
    else if (vol >= 70 && vol < 80)
    {
        if (!(last_vol >= 70 && last_vol < 80))
        {
            append = true;
            index = 1;
        }
    }
    else if (vol >= 80 && vol < 90)
    {
        if (!(last_vol >= 80 && last_vol < 90))
        {
            append = true;
            index = 0;
        }
    }
    else if (vol >= 90 && vol <= 100)
    {
        if (!(last_vol >= 90 && last_vol <= 100))
        {
            restore = true;
        }
    }

    TRACE(0, "audio_process_cfg. last_vol %d, vol %d, append %d, index %d, restore %d",
          last_vol, vol, append, index, restore);

    last_vol = vol;

    if (append)
        return alsa_audio_process_append_cfg(index);

    if (restore)
        return alsa_set_eq(AUDIO_EQ_TYPE_SW_IIR, alsa_get_eq_index());

    return -1;
#else
    TRACE(0, "%s current not support", __func__);
    return 0;
#endif
}

int alsa_audio_process_open(int sample_rate, int sw_ch_num, int hw_ch_num, int in_bits, int out_bits, uint32_t timeout)
{
    alsa_audio_process_mtx_init();
    uint32_t dma_data_size = ALSA_PLAYBACK_DMA_BUFFER_SIZE;
#ifdef ALSA_PLAYBACK_SUPPORT_ADJUST_DMA_BUFFER_SIZE
    dma_data_size = alsa_deamon_get_playback_dma_buffer_size();
#endif
#if defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
    audio_process_open(sample_rate, in_bits, sw_ch_num, hw_ch_num,
                       dma_data_size / (in_bits <= AUD_BITS_16 ? 2 : 4) / 2,
                       alsa_audio_process_buffer,
                       ALSA_AUDIO_PROCESS_BUF_SIZE);
#else
    audio_process_open(sample_rate, in_bits, sw_ch_num, hw_ch_num,
                       dma_data_size / (in_bits <= AUD_BITS_16 ? 2 : 4) / hw_ch_num /2,
                       NULL,
                       0);
#endif
#ifdef AUDIO_PROCESS_IN_CP
    cp_server_register_task(CP_SRV_ID_EQ_DRC, audio_process_cp_task);
#endif

#ifdef AUDIO_PROCESS_ALWAYS_SUPPORT_TUNING
    if (alsa_audio_process_is_tuning_mode())
    {
        return 0;
    }
#endif

#ifdef __SW_IIR_EQ_PROCESS__
#if defined(EXTERNAL_SET_SW_IIR_EQ)
    alsa_set_external_sw_iir_eq();
#else
    alsa_set_eq(AUDIO_EQ_TYPE_SW_IIR, alsa_get_eq_index());
#endif
#endif

#ifdef __HW_FIR_EQ_PROCESS__
    alsa_set_eq(AUDIO_EQ_TYPE_HW_FIR, alsa_get_eq_index());
#endif

#ifdef __HW_DAC_IIR_EQ_PROCESS__
    alsa_set_eq(AUDIO_EQ_TYPE_HW_DAC_IIR, alsa_get_eq_index());
#endif

#ifdef __HW_IIR_EQ_PROCESS__
    alsa_set_eq(AUDIO_EQ_TYPE_HW_IIR, alsa_get_eq_index());
#endif
    return 0;
}

int alsa_audio_process_close(void)
{
    return audio_process_close();
}

int alsa_audio_process(uint8_t *buf, uint32_t len)
{
#ifdef AUDIO_PROCESS_IN_CP
    return audio_process_send_to_cp(buf, len);
#else
    return audio_process_run(buf, len);
#endif
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
static void alsa_audio_process_mtx_init(void)
{
    if (alsa_audio_process_mtx_id)
        return;
    alsa_audio_process_mtx_id = osMutexCreate(osMutex(alsa_audio_process_mtx));
    ASSERT(alsa_audio_process_mtx_id, "alsa_audio_process_mtx_init error");
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
static int lock_alsa_audio_process(void)
{
    if (alsa_audio_process_mtx_id)
        return osMutexWait(alsa_audio_process_mtx_id, osWaitForever);
    return -1;
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
static int unlock_alsa_audio_process(void)
{
    if (alsa_audio_process_mtx_id)
        return osMutexRelease(alsa_audio_process_mtx_id);
    return -1;
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
static int alsa_audio_process_mode_set(alsa_audio_process_mode_t mode)
{
    alsa_audio_process_mtx_init();
    lock_alsa_audio_process();
    if (alsa_audio_process_mode != mode)
    {
        TRACE(0, "audio_process_mode %d->%d", alsa_audio_process_mode, mode);
        alsa_audio_process_mode = mode;
    }
    unlock_alsa_audio_process();
    return 0;
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
static alsa_audio_process_mode_t alsa_audio_process_mode_get(void)
{
    alsa_audio_process_mtx_init();
    lock_alsa_audio_process();
    alsa_audio_process_mode_t mode = alsa_audio_process_mode;
    unlock_alsa_audio_process();
    return mode;
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
void alsa_audio_process_enter_tuning_mode(void)
{
    alsa_audio_process_mode_set(ALSA_AUDIO_PROCESS_TUNING_MODE);
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
void alsa_audio_process_leave_tuning_mode(void)
{
    alsa_audio_process_mode_set(ALSA_AUDIO_PROCESS_DEFAULT_MODE);
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
bool alsa_audio_process_is_tuning_mode(void)
{
    bool tuning_mode = alsa_audio_process_mode_get();
    TRACE(0, "%s tuning_mode=%d", __func__, tuning_mode);
    if (ALSA_AUDIO_PROCESS_DEFAULT_MODE == tuning_mode)
    {
        return false;
    }
    else
    {
        return true;
    }
}

#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
#ifdef AUDIO_PROCESS_IN_CP
CP_BSS_LOC
#endif
static uint8_t alsa_audio_process_by_pass_eq_enable = 0;
#endif

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
void alsa_audio_process_bypass_eq_set(uint8_t enable)
{
#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
    alsa_audio_process_by_pass_eq_enable = enable;
    alsa_set_eq(AUDIO_EQ_TYPE_SW_IIR, alsa_get_eq_index());
#endif
}

#ifdef AUDIO_PROCESS_IN_CP
CP_TEXT_SRAM_LOC
#endif
uint8_t alsa_audio_process_bypass_eq_get(void)
{
#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
    return alsa_audio_process_by_pass_eq_enable;
#else
    return 0;
#endif
}

#endif // ALSA_AUDIO_PROCESS_EN
