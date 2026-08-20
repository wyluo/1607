#include "alsa_config.h"
#include "alsa_extra.h"
#include "hal_trace.h"

#ifdef ALSA_AUDIO_PROCESS_RENDER_EN
#include "speech_msg.h"
#include "cmsis_os.h"
#include "audio_user_process.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "alsa.h"
#include "heart_beat.h"
#include <string.h>

extern int get_a7_boot_flag(void);

// #define ALSA_AUDIO_PROCESS_RENDER_ENABLE_A7

// #define ALSA_AUDIO_PROCESS_RENDER_TIME_STAT

#ifdef ALSA_AUDIO_PROCESS_RENDER_SIMULATE
#include "alsa_extra.h"
int alsa_audio_process_render_open(alsa_audio_process_render_user_t user, int sample_rate,
                                   int in_channels, int out_channels,
                                   int in_bits, int out_bits, uint32_t timeout)
{
    return 0;
}

int alsa_audio_process_render_close(void)
{
    return 0;
}

int alsa_audio_process_render(uint8_t *data, uint32_t *in_out_length)
{
    if (data == NULL)
    {
        return -1;
    }

    uint32_t process_len = *in_out_length;
    alsa_stereo_to_mono_32bit(data, &process_len);
    *in_out_length = process_len;
    return 0;
}

int alsa_audio_process_render_set_cfg_preset(short *preset, uint32_t preset_size)
{
    return 0;
}

int alsa_audio_process_render_set_cfg_param(short *param, uint32_t param_size)
{
    return 0;
}

#else

#include "dsp_audio_process.h"

typedef struct
{
    uint32_t input_sample_rate;
    uint32_t output_sample_rate;
    uint8_t input_bit_num;
    uint8_t output_bit_num;
    uint8_t input_channel_num;
    uint8_t output_channel_num;
    uint32_t timeout;
} alsa_audio_process_render_cfg_t;

typedef dsp_audio_process_msg_t audio_process_render_msg_t;

#define ALSA_ADUIO_PROCESS_RENDER_CB_DEBUG_EN
#define AUDIO_PROCESS_RENDER_DATA_LENGTH_MAX (DSP_AUDIO_PROCESS_DATA_LENGTH_MAX)
#define ALSA_AUDIO_PROCESS_TIMEOUT_COUNT_MAX (10)

#define ALSA_AUDIO_PROCESS_RENDER_MUST_BY_PASS_A7_NOT_ENABLE 1
#define ALSA_AUDIO_PROCESS_RENDER_MUST_BY_PASS_OPEN_ERROR 2
static uint8_t alsa_audio_process_render_must_bypass = 0;
static bool alsa_audio_process_render_bypass_en = 0;
static uint32_t alsa_audio_process_render_index = 0;
static audio_process_render_msg_t audio_process_render_msg;
static uint8_t alsa_audio_process_timeout_count = 0;
static uint8_t alsa_audio_process_timeout_bypass_mode = 0;
static uint8_t alsa_audio_process_render_not_support_reset = 0;
static alsa_audio_process_render_user_t alsa_audio_process_render_current_user = ALSA_AUDIO_PROCESS_RENDER_USER_NOT;
static int audio_process_render_init = 0;
static int audio_process_render_enable = 0;
static uint8_t alsa_audio_process_render_bypass_log = 0;
static int alsa_audio_process_render_a7_status = A7_RECOVER_DONE;
#ifdef ALSA_ADUIO_PROCESS_RENDER_CB_DEBUG_EN
static uint32_t pcm_a7_to_m33_count = 0;
#endif
static alsa_audio_process_render_cfg_t alsa_audio_process_render_cfg = {0};
#ifndef KERNEL_FREERTOS
static
#endif
    osMutexDef(audio_process_render_user_mtx);
static osMutexId audio_process_render_user_mtx_id = NULL;
#ifndef KERNEL_FREERTOS
static
#endif
    osSemaphoreDef(audio_process_render_block_m33_sem);
static osSemaphoreId audio_process_render_block_m33_sem_id = NULL;
#ifndef KERNEL_FREERTOS
static
#endif
    osMutexDef(audio_process_render_mtx);
static osMutexId audio_process_render_mtx_id = NULL;

static int convert_24bit_to_32bit(uint8_t *buf, uint32_t *in_out_len);
static uint8_t *convert_16bit_to_32bit(uint8_t **buf, uint32_t *in_out_len);
static int convert_32bit_to_16bit(uint8_t *buf, uint32_t *in_out_len);
static int convert_32bit_to_24bit(uint8_t *buf, uint32_t *in_out_len);
static uint8_t *convert_mono_to_stereo_16bit(uint8_t **buf, uint32_t *in_out_len);
static uint8_t *convert_mono_to_stereo_32bit(uint8_t **buf, uint32_t *in_out_len);
static int convert_stereo_to_mono_32bit(uint8_t *buf, uint32_t *in_out_len);
static int alsa_audio_process_render_reset(uint8_t *cfg, uint32_t cfg_size);
#ifdef ALSA_AUDIO_PROCESS_RENDER_ENABLE_A7
static int alsa_audio_process_render_factory_init(void);
#endif
static void alsa_audio_process_render_dump_cb_invoke(int type, const uint8_t *data, uint32_t length);
static int alsa_audio_process_render_get_open_result(void);

static int alsa_audio_process_render_bypass_process(uint8_t *buf, uint32_t *in_out_len)
{
    /**
     * Bypass process
     * input 32bit 2ch
     * output 32bit ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM
     * **/

#if ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM == 1
    uint32_t input_length = *in_out_len;
    uint32_t total_sample_count = input_length / sizeof(int32_t);
    int32_t *sample_32bit_2ch_ptr = (int32_t *)buf;
    int32_t *sample_32bit_1ch_ptr = (int32_t *)buf;
    int iter_stereo = 0, iter_mono = 0;

    while (1)
    {
        int32_t sample_16bit_l = (int32_t)(sample_32bit_2ch_ptr[iter_stereo++] >> 16);
        int32_t sample_16bit_r = (int32_t)(sample_32bit_2ch_ptr[iter_stereo++] >> 16);
        int32_t sample_16bit_merge = sample_16bit_l + sample_16bit_r;
        sample_16bit_merge /= 2;
        sample_32bit_1ch_ptr[iter_mono++] = (int32_t)(sample_16bit_merge << 16);
        if (iter_stereo == total_sample_count)
        {
            break;
        }
    }

    if (alsa_audio_process_render_bypass_log < 10)
    {
        TRACE(0, "BYPASS: input_length = %d, iter_stereo = %d, iter_mono = %d", input_length, iter_stereo, iter_mono);
        alsa_audio_process_render_bypass_log++;
    }
    *in_out_len = input_length / 2;
#else
    // pass same data
    if (alsa_audio_process_render_bypass_log < 10)
    {
        TRACE(0, "BYPASS: input_length = %d, output_length %d", *in_out_len, *in_out_len);
        alsa_audio_process_render_bypass_log++;
    }
#endif

    return 0;
}

static void print_dsp_msg(dsp_audio_process_msg_type_t type, uint32_t length)
{
#ifdef ALSA_ADUIO_PROCESS_RENDER_CB_DEBUG_EN
    switch (type)
    {
    case DSP_PCM_A7_TO_M33:
        if (pcm_a7_to_m33_count % 100 == 0)
        {
            TRACE(0, "recv A7msg DSP_PCM_A7_TO_M33 msg. len %d, count = %d", length, pcm_a7_to_m33_count);
        }
        pcm_a7_to_m33_count++;
        break;
    case DSP_SET_CFG_PRESET_A7_TO_M33:
        TRACE(0, "recv A7msg DSP_SET_CFG_PRESET_A7_TO_M33. len %d", length);
        break;
    case DSP_SET_CFG_PARAM_A7_TO_M33:
        TRACE(0, "recv A7msg DSP_SET_CFG_PARAM_A7_TO_M33. len %d", length);
        break;
    case DSP_SET_TYPE_A7_TO_M33:
        TRACE(0, "recv A7msg DSP_SET_TYPE_A7_TO_M33. len %d", length);
        break;
    case DSP_RESET:
        TRACE(0, "recv A7msg DSP_RESET. len %d", length);
        break;
    case DSP_SET_VOL_A7_TO_M33:
        TRACE(0, "recv A7msg DSP_SET_VOL_A7_TO_M33. len %d", length);
        break;
    case DSP_SET_BASS_TUNING_A7_TO_M33:
        TRACE(0, "recv A7msg DSP_SET_BASS_TUNING_A7_TO_M33. len %d", length);
        break;
    case DSP_OPEN_RESULT_A7_TO_M33:
        TRACE(0, "recv A7msg DSP_OPEN_RESULT_A7_TO_M33. len %d", length);
        break;
    default:
        break;
    }
#endif
}

static void alsa_audio_process_rander_msg_handler(void *msg, int size)
{
    if (!msg)
        return;

    if (audio_process_render_enable == 0)
    {
        return;
    }

    audio_process_render_msg_t *render_msg = (audio_process_render_msg_t *)msg;
    print_dsp_msg(render_msg->msg_type, render_msg->data_len);
    switch (render_msg->msg_type)
    {
    case DSP_PCM_A7_TO_M33:
        if (render_msg->index == alsa_audio_process_render_index)
        {
            audio_process_render_msg.msg_type = render_msg->msg_type;
            audio_process_render_msg.index = render_msg->index;
            if (render_msg->data_len && render_msg->data)
                memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
            audio_process_render_msg.data_len = render_msg->data_len;
            osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        }
        else
        {
            TRACE(0, "discard PCM_A7_TO_M33. recv %d curr %d", render_msg->index, alsa_audio_process_render_index);
        }
        break;
    case DSP_SET_CFG_PRESET_A7_TO_M33:
        audio_process_render_msg.msg_type = render_msg->msg_type;
        audio_process_render_msg.index = render_msg->index;
        if (render_msg->data_len && render_msg->data)
            memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
        audio_process_render_msg.data_len = render_msg->data_len;
        osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        break;
    case DSP_SET_CFG_PARAM_A7_TO_M33:
        audio_process_render_msg.msg_type = render_msg->msg_type;
        audio_process_render_msg.index = render_msg->index;
        if (render_msg->data_len && render_msg->data)
            memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
        audio_process_render_msg.data_len = render_msg->data_len;
        osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        break;
    case DSP_SET_TYPE_A7_TO_M33:
        audio_process_render_msg.msg_type = render_msg->msg_type;
        audio_process_render_msg.index = render_msg->index;
        if (render_msg->data_len && render_msg->data)
            memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
        audio_process_render_msg.data_len = render_msg->data_len;
        osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        break;
    case DSP_RESET:
        audio_process_render_msg.msg_type = render_msg->msg_type;
        audio_process_render_msg.index = render_msg->index;
        if (render_msg->data_len && render_msg->data)
            memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
        audio_process_render_msg.data_len = render_msg->data_len;
        osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        break;
    case DSP_SET_VOL_A7_TO_M33:
        audio_process_render_msg.msg_type = render_msg->msg_type;
        audio_process_render_msg.index = render_msg->index;
        if (render_msg->data_len && render_msg->data)
            memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
        audio_process_render_msg.data_len = render_msg->data_len;
        osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        break;
    case DSP_SET_BASS_TUNING_A7_TO_M33:
        audio_process_render_msg.msg_type = render_msg->msg_type;
        audio_process_render_msg.index = render_msg->index;
        if (render_msg->data_len && render_msg->data)
            memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
        audio_process_render_msg.data_len = render_msg->data_len;
        osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        break;
    case DSP_OPEN_RESULT_A7_TO_M33:
        audio_process_render_msg.msg_type = render_msg->msg_type;
        audio_process_render_msg.index = render_msg->index;
        if (render_msg->data_len && render_msg->data)
            memcpy(audio_process_render_msg.data, render_msg->data, render_msg->data_len);
        audio_process_render_msg.data_len = render_msg->data_len;
        osSemaphoreRelease(audio_process_render_block_m33_sem_id);
        break;
    default:
        break;
    }
}

static void alsa_audio_process_render_a7_recover_callback(int status)
{
    if (status != alsa_audio_process_render_a7_status)
    {
        TRACE(0, "alsa_audio_process_render_a7_status %d => %d", alsa_audio_process_render_a7_status, status);
        alsa_audio_process_render_a7_status = status;
    }
}

static bool alsa_audio_process_render_check_a7_usable(void)
{
    if (alsa_audio_process_render_a7_status == A7_RECOVER_DONE)
        return true;
    else
        return false;
}

static int alsa_audio_process_render_init(void)
{
    if (audio_process_render_init == 0)
    {
#ifdef ALSA_AUDIO_PROCESS_RENDER_ENABLE_A7
        alsa_audio_process_render_factory_init();
#endif
        audio_process_render_block_m33_sem_id = osSemaphoreCreate(osSemaphore(audio_process_render_block_m33_sem), 0);
        if (audio_process_render_block_m33_sem_id == NULL)
        {
            return -1;
        }

        audio_process_render_mtx_id = osMutexCreate(osMutex(audio_process_render_mtx));
        if (audio_process_render_mtx_id == NULL)
        {
            TRACE(0, "%s audio_process_render_mtx_id create error", __func__);
            if (audio_process_render_block_m33_sem_id)
            {
                osSemaphoreDelete(audio_process_render_block_m33_sem_id);
            }
            return -1;
        }

        audio_process_render_user_mtx_id = osMutexCreate(osMutex(audio_process_render_user_mtx));
        if (audio_process_render_user_mtx_id == NULL)
        {
            TRACE(0, "%s audio_process_render_user_mtx_id create error", __func__);
            if (audio_process_render_block_m33_sem_id)
            {
                osSemaphoreDelete(audio_process_render_block_m33_sem_id);
            }
            if (audio_process_render_mtx_id)
            {
                osMutexDelete(audio_process_render_mtx_id);
            }
            return -1;
        }

        speech_msg_subscribe(alsa_audio_process_rander_msg_handler);

        if (0 == get_a7_boot_flag())
        {
            TRACE(0, "%s A7 not boot, bypass audio process render.", __func__);
            alsa_audio_process_render_set_bypass_state(true);
            alsa_audio_process_render_must_bypass = ALSA_AUDIO_PROCESS_RENDER_MUST_BY_PASS_A7_NOT_ENABLE;
        }

        audio_process_render_init = 1;

        if (0 != alsa_audio_process_render_get_open_result())
        {
            TRACE(0, "%s audio process open error. bypass it", __func__);
            alsa_audio_process_render_set_bypass_state(true);
            alsa_audio_process_render_must_bypass = ALSA_AUDIO_PROCESS_RENDER_MUST_BY_PASS_OPEN_ERROR;
        }

        if (0 == alsa_audio_process_render_must_bypass)
        {
            a7_dsp_recover_subscribe(alsa_audio_process_render_a7_recover_callback);
        }
    }

    return 0;
}

int alsa_audio_process_render_open(alsa_audio_process_render_user_t user, int sample_rate,
                                   int in_channels, int out_channels,
                                   int in_bits, int out_bits, uint32_t timeout)
{
    alsa_audio_process_render_user_t current_user;
    uint8_t need_reset = 0;

    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            return -1;
        }
    }
    else
    {
        need_reset = 1;
    }

    ASSERT(timeout, "%s timeout == 0 error", __func__);

#if 1
    while (1)
    {
        osMutexAcquire(audio_process_render_user_mtx_id, osWaitForever);
        current_user = alsa_audio_process_render_current_user;
        TRACE(0, "%s current_user = %d", __func__, current_user);
        osMutexRelease(audio_process_render_user_mtx_id);
        if (current_user == user)
        {
            TRACE(0, "WARNING: %s current user %d same with new userr %d", __func__, current_user, user);
            break;
        }
        if (current_user != ALSA_AUDIO_PROCESS_RENDER_USER_NOT)
        {
            TRACE(0, "wait last user finish... last_user %d, new_user %d", current_user, user);
            osDelay(100);
        }
        else
        {
            break;
        }
    }
#else
    osMutexAcquire(audio_process_render_user_mtx_id, osWaitForever);
    current_user = alsa_audio_process_render_current_user;
    osMutexRelease(audio_process_render_user_mtx_id);
    if (current_user != ALSA_AUDIO_PROCESS_RENDER_USER_NOT)
    {
        TRACE(0, "%s already enable", __func__);
        return 0;
    }
    else
#endif
    {
        osMutexAcquire(audio_process_render_user_mtx_id, osWaitForever);
        alsa_audio_process_render_current_user = user;
        int frame_type = 0;
#if 0
        if (user == ALSA_AUDIO_PROCESS_RENDER_USER_BT_BIS)
        {
            frame_type = 1;
            need_reset = 1;
        }
#endif
        if (need_reset)
        {
            alsa_audio_process_render_reset((uint8_t *)&frame_type, sizeof(frame_type));
        }
        alsa_audio_process_render_cfg.input_sample_rate = sample_rate;
        alsa_audio_process_render_cfg.output_sample_rate = sample_rate;
        alsa_audio_process_render_cfg.input_bit_num = in_bits;
        alsa_audio_process_render_cfg.output_bit_num = out_bits;
        alsa_audio_process_render_cfg.input_channel_num = in_channels;
        alsa_audio_process_render_cfg.output_channel_num = out_channels;
        alsa_audio_process_render_cfg.timeout = timeout * 2;
        TRACE(0, "alsa_audio_process_render_cfg.input_sample_rate = %d", alsa_audio_process_render_cfg.input_sample_rate);
        TRACE(0, "alsa_audio_process_render_cfg.output_sample_rate = %d", alsa_audio_process_render_cfg.output_sample_rate);
        TRACE(0, "alsa_audio_process_render_cfg.input_bit_num = %d", alsa_audio_process_render_cfg.input_bit_num);
        TRACE(0, "alsa_audio_process_render_cfg.output_bit_num = %d", alsa_audio_process_render_cfg.output_bit_num);
        TRACE(0, "alsa_audio_process_render_cfg.input_channel_num = %d", alsa_audio_process_render_cfg.input_channel_num);
        TRACE(0, "alsa_audio_process_render_cfg.output_channel_num = %d", alsa_audio_process_render_cfg.output_channel_num);
        TRACE(0, "alsa_audio_process_render_cfg timeout = %d", alsa_audio_process_render_cfg.timeout);
        TRACE(0, "alsa_audio_process_render. dsp output channel %d", ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM);
        audio_process_render_enable = 1;
#ifdef ALSA_DUMP_EN
        alsa_dump_before_audio_process_config(ALSA_AUDIO_PROCESS_RENDER_SAMPLE_RATE,
                                              ALSA_AUDIO_PROCESS_RENDER_DSP_INPUT_BITS,
                                              ALSA_AUDIO_PROCESS_RENDER_DSP_INPUT_CHANNEL_NUM);
        alsa_dump_after_audio_process_config(ALSA_AUDIO_PROCESS_RENDER_SAMPLE_RATE,
                                             ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_BITS,
                                             ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM);
#endif
        osMutexRelease(audio_process_render_user_mtx_id);
    }

    return 0;
}

int alsa_audio_process_render_close(alsa_audio_process_render_user_t user)
{
    osMutexAcquire(audio_process_render_user_mtx_id, osWaitForever);
    if (user != alsa_audio_process_render_current_user)
    {
        TRACE(0, "%s user %d current_user %d error", __func__, user, alsa_audio_process_render_current_user);
        osMutexRelease(audio_process_render_user_mtx_id);
        return -1;
    }

    TRACE(0, "%s user %d", __func__, alsa_audio_process_render_current_user);
    audio_process_render_enable = 0;
    alsa_audio_process_render_current_user = ALSA_AUDIO_PROCESS_RENDER_USER_NOT;
    osMutexRelease(audio_process_render_user_mtx_id);
    return 0;
}

int alsa_audio_process_render(uint8_t *data, uint32_t *in_out_length)
{
    int error = 0;

    if (!data)
    {
        TRACE(0, "%s data NULL error", __func__);
        return -1;
    }

    if (!in_out_length)
    {
        TRACE(0, "%s in_out_length NULL error", __func__);
        return -1;
    }

    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            TRACE(0, "%s %d error", __func__, __LINE__);
            return -1;
        }
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);

#ifdef ALSA_AUDIO_PROCESS_RENDER_TIME_STAT
    uint32_t start_ticks = 0, end_ticks = 0, process_start_ticks = 0, process_end_ticks = 0;
    start_ticks = hal_fast_sys_timer_get();
#endif

    uint8_t *process_buffer = data;
    uint32_t process_length = *in_out_length;
    uint8_t *bit_convert_new_buf_ptr = NULL;
    uint8_t *input_mono_to_stereo_new_buf_ptr = NULL;
    uint8_t *output_mono_to_stereo_new_buf_ptr = NULL;

    switch (alsa_audio_process_render_cfg.input_bit_num)
    {
    case 16:
        if (alsa_audio_process_render_cfg.input_channel_num == 1)
        {
            input_mono_to_stereo_new_buf_ptr = convert_mono_to_stereo_16bit(&process_buffer, &process_length);
            if (!input_mono_to_stereo_new_buf_ptr)
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
        bit_convert_new_buf_ptr = convert_16bit_to_32bit(&process_buffer, &process_length);
        if (!bit_convert_new_buf_ptr)
        {
            TRACE(0, "%s %d error", __func__, __LINE__);
            osMutexRelease(audio_process_render_mtx_id);
            error = -1;
            goto exit;
        }
        break;
    case 24:
        if (alsa_audio_process_render_cfg.input_channel_num == 1)
        {
            input_mono_to_stereo_new_buf_ptr = convert_mono_to_stereo_32bit(&process_buffer, &process_length);
            if (!input_mono_to_stereo_new_buf_ptr)
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
        convert_24bit_to_32bit(process_buffer, &process_length);
        break;
    case 32:
        if (alsa_audio_process_render_cfg.input_channel_num == 1)
        {
            input_mono_to_stereo_new_buf_ptr = convert_mono_to_stereo_32bit(&process_buffer, &process_length);
            if (!input_mono_to_stereo_new_buf_ptr)
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
        break;
    default:
        TRACE(0, "%s current not support input %d bits", __func__, alsa_audio_process_render_cfg.input_bit_num);
        osMutexRelease(audio_process_render_mtx_id);
        return -1;
    }

    if (process_buffer == NULL)
    {
        TRACE(0, "%s %d error", __func__, __LINE__);
        osMutexRelease(audio_process_render_mtx_id);
        error = -1;
        goto exit;
    }

    if (process_length > AUDIO_PROCESS_RENDER_DATA_LENGTH_MAX || process_length == 0)
    {
        TRACE(0, "%s %d process_length = %d, AUDIO_PROCESS_RENDER_DATA_LENGTH_MAX = %d", __func__, __LINE__, process_length, AUDIO_PROCESS_RENDER_DATA_LENGTH_MAX);
        osMutexRelease(audio_process_render_mtx_id);
        error = -1;
        goto exit;
    }

    /**
     * input
     * 32bit 48k 2ch
     * **/

#ifdef ALSA_DUMP_EN
    alsa_dump_point(ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS, process_buffer, process_length);
#endif
    alsa_audio_process_render_dump_cb_invoke(0, (const uint8_t *)process_buffer, process_length);

    if (alsa_audio_process_render_bypass_en)
    {
        alsa_audio_process_render_bypass_process(process_buffer, &process_length);
    }
    else if (!alsa_audio_process_render_check_a7_usable())
    {
        alsa_audio_process_render_bypass_process(process_buffer, &process_length);
        alsa_audio_process_timeout_count = 0;
        if (alsa_audio_process_timeout_bypass_mode)
        {
            alsa_audio_process_timeout_bypass_mode = 0;
            alsa_audio_process_render_cfg.timeout *= 2;
            TRACE(0, "%s A7_RECOVERING LEAVE bypass mode. timeout set to %d", __func__, alsa_audio_process_render_cfg.timeout);
        }
    }
    else
    {
        memcpy(&audio_process_render_msg.data[0], process_buffer, process_length);
        audio_process_render_msg.data_len = process_length;
        audio_process_render_msg.index = alsa_audio_process_render_index;
        audio_process_render_msg.msg_type = DSP_PCM_M33_TO_A7;
#ifdef ALSA_AUDIO_PROCESS_RENDER_TIME_STAT
        process_start_ticks = hal_fast_sys_timer_get();
#endif
        speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
        osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, alsa_audio_process_render_cfg.timeout);
        if (status != osOK)
        {
            TRACE(0, "alsa_audio_process_render PCM_M33_TO_A7 status %d. alsa_audio_process_timeout_count %d timeout %d", status, alsa_audio_process_timeout_count, alsa_audio_process_render_cfg.timeout);
            if (alsa_audio_process_timeout_bypass_mode == 0)
            {
                alsa_audio_process_timeout_count++;
            }
            if (alsa_audio_process_timeout_count >= ALSA_AUDIO_PROCESS_TIMEOUT_COUNT_MAX)
            {
                if (alsa_audio_process_timeout_bypass_mode == 0)
                {
                    alsa_audio_process_timeout_bypass_mode = 1;
                    alsa_audio_process_render_cfg.timeout /= 2;
                    TRACE(0, "%s ENTER bypass mode. timeout set to %d", __func__, alsa_audio_process_render_cfg.timeout);
                }
            }
            if (alsa_audio_process_timeout_bypass_mode)
            {
                alsa_audio_process_render_bypass_process(&audio_process_render_msg.data[0], &audio_process_render_msg.data_len);
            }
            else
            {
                TRACE(0, "%s silence_mode %d", __func__, audio_process_render_msg.data_len);
                memset(&audio_process_render_msg.data[0], 0, audio_process_render_msg.data_len);
                audio_process_render_msg.data_len /= 2;
                TRACE(0, "%s silence_mode => %d", __func__, audio_process_render_msg.data_len);
            }
        }
        else
        {
#ifdef ALSA_AUDIO_PROCESS_RENDER_TIME_STAT
            process_end_ticks = hal_fast_sys_timer_get();
#endif
            alsa_audio_process_timeout_count = 0;
            if (alsa_audio_process_timeout_bypass_mode)
            {
                alsa_audio_process_timeout_bypass_mode = 0;
                alsa_audio_process_render_cfg.timeout *= 2;
                TRACE(0, "%s LEAVE bypass mode. timeout set to %d", __func__, alsa_audio_process_render_cfg.timeout);
            }
        }

        process_buffer = (uint8_t *)&audio_process_render_msg.data[0];
        process_length = audio_process_render_msg.data_len;
    }

    /**
     * output:
     * 32bit 48k ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM
     * **/

#ifdef ALSA_DUMP_EN
    alsa_dump_point(ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS, process_buffer, process_length);
#endif
    alsa_audio_process_render_dump_cb_invoke(1, (const uint8_t *)process_buffer, process_length);

    switch (alsa_audio_process_render_cfg.output_bit_num)
    {
    case 16:
        convert_32bit_to_16bit(process_buffer, &process_length);
#if ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM == 1
        if (alsa_audio_process_render_cfg.output_channel_num == 2)
        {
            output_mono_to_stereo_new_buf_ptr = convert_mono_to_stereo_16bit(&process_buffer, &process_length);
            if (!output_mono_to_stereo_new_buf_ptr)
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
#else
        // DSP output 2ch
        if (alsa_audio_process_render_cfg.output_channel_num == 1)
        {
            if (0 != convert_stereo_to_mono_32bit(process_buffer, &process_length))
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
#endif
        break;
    case 24:
        convert_32bit_to_24bit(process_buffer, &process_length);
#if ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM == 1
        if (alsa_audio_process_render_cfg.output_channel_num == 2)
        {
            output_mono_to_stereo_new_buf_ptr = convert_mono_to_stereo_32bit(&process_buffer, &process_length);
            if (!output_mono_to_stereo_new_buf_ptr)
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
#else
        // DSP output 2ch
        if (alsa_audio_process_render_cfg.output_channel_num == 1)
        {
            if (0 != convert_stereo_to_mono_32bit(process_buffer, &process_length))
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
#endif
        break;
    case 32:
#if ALSA_AUDIO_PROCESS_RENDER_DSP_OUTPUT_CHANNEL_NUM == 1
        if (alsa_audio_process_render_cfg.output_channel_num == 2)
        {
            output_mono_to_stereo_new_buf_ptr = convert_mono_to_stereo_32bit(&process_buffer, &process_length);
            if (!output_mono_to_stereo_new_buf_ptr)
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
#else
        // DSP output 2ch
        if (alsa_audio_process_render_cfg.output_channel_num == 1)
        {
            if (0 != convert_stereo_to_mono_32bit(process_buffer, &process_length))
            {
                TRACE(0, "%s %d error", __func__, __LINE__);
                osMutexRelease(audio_process_render_mtx_id);
                error = -1;
                goto exit;
            }
        }
#endif
        break;
    default:
        TRACE(0, "%s %d error", __func__, __LINE__);
        osMutexRelease(audio_process_render_mtx_id);
        error = -1;
        goto exit;
        break;
    }

    alsa_audio_process_render_index++;
#ifdef ALSA_AUDIO_PROCESS_RENDER_TIME_STAT
    end_ticks = hal_fast_sys_timer_get();
#endif
    osMutexRelease(audio_process_render_mtx_id);

exit:

    if (error != 0)
    {
        TRACE(0, "%s error. silence playback data", __func__);
        memset(data, 0, *in_out_length);
    }
    else
    {
        memcpy(data, process_buffer, process_length);
        *in_out_length = process_length;
    }

    if (bit_convert_new_buf_ptr)
    {
        free(bit_convert_new_buf_ptr);
    }

    if (input_mono_to_stereo_new_buf_ptr)
    {
        free(input_mono_to_stereo_new_buf_ptr);
    }

    if (output_mono_to_stereo_new_buf_ptr)
    {
        free(output_mono_to_stereo_new_buf_ptr);
    }
#ifdef ALSA_AUDIO_PROCESS_RENDER_TIME_STAT
    TRACE(0, "total [%d], process_used [%d]", FAST_TICKS_TO_US(end_ticks - start_ticks), FAST_TICKS_TO_US(process_end_ticks - process_start_ticks));
#endif
    return error;
}

int alsa_audio_process_render_set_cfg_preset(uint8_t *cfg, uint32_t cfg_size)
{
    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            return -1;
        }
    }

    if (cfg == NULL)
    {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }

    if (cfg_size == 0)
    {
        TRACE(0, "%s cfg_size 0 error", __func__);
        return -1;
    }

    uint8_t enable_audio_process_render = 0;

    if (!alsa_audio_process_render_check_a7_usable())
    {
        TRACE(0, "%s error. a7 not usable", __func__);
        return -1;
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);

    memcpy(&audio_process_render_msg.data[0], cfg, cfg_size);
    audio_process_render_msg.data_len = cfg_size;
    audio_process_render_msg.msg_type = DSP_SET_CFG_PRESET_M33_TO_A7;
    if (audio_process_render_enable == 0)
    {
        audio_process_render_enable = 1;
        enable_audio_process_render = 1;
    }
    speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
    osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, 100);
    if (enable_audio_process_render)
    {
        audio_process_render_enable = 0;
    }
    int result = 0;
    if (status != osOK)
    {
        TRACE(0, "%s acquire sem timeout", __func__);
        result = -1;
    }
    else
    {
        result = (int)*(int *)&audio_process_render_msg.data[0];
        if (result != 0)
        {
            TRACE(0, "preset set ERROR. error = %d", result);
        }
        else
        {
            TRACE(0, "preset set SUCC");
        }
    }

    osMutexRelease(audio_process_render_mtx_id);

    return result;
}

int alsa_audio_process_render_set_cfg_param(uint8_t *cfg, uint32_t cfg_size)
{
    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            return -1;
        }
    }

    if (cfg == NULL)
    {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }

    if (cfg_size == 0)
    {
        TRACE(0, "%s cfg_size 0 error", __func__);
        return -1;
    }

    uint8_t enable_audio_process_render = 0;

    if (!alsa_audio_process_render_check_a7_usable())
    {
        TRACE(0, "%s error. a7 not usable", __func__);
        return -1;
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);

    memcpy(&audio_process_render_msg.data[0], cfg, cfg_size);
    audio_process_render_msg.data_len = cfg_size;
    audio_process_render_msg.msg_type = DSP_SET_CFG_PARAM_M33_TO_A7;
    if (audio_process_render_enable == 0)
    {
        audio_process_render_enable = 1;
        enable_audio_process_render = 1;
    }
    speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
    osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, 100);
    if (enable_audio_process_render)
    {
        audio_process_render_enable = 0;
    }
    int result = 0;
    if (status != osOK)
    {
        TRACE(0, "%s acquire sem timeout", __func__);
        result = -1;
    }
    else
    {
        result = (int)*(int *)&audio_process_render_msg.data[0];
        if (result != 0)
        {
            TRACE(0, "param set ERROR. error = %d", result);
        }
        else
        {
            TRACE(0, "param set SUCC");
        }
    }

    osMutexRelease(audio_process_render_mtx_id);

    return result;
}

int alsa_audio_process_render_set_type(uint8_t *cfg, uint32_t cfg_size)
{
    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            return -1;
        }
    }

    if (cfg == NULL)
    {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }

    if (cfg_size == 0)
    {
        TRACE(0, "%s cfg_size 0 error", __func__);
        return -1;
    }

    uint8_t enable_audio_process_render = 0;

    if (!alsa_audio_process_render_check_a7_usable())
    {
        TRACE(0, "%s error. a7 not usable", __func__);
        return -1;
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);

    memcpy(&audio_process_render_msg.data[0], cfg, cfg_size);
    audio_process_render_msg.data_len = cfg_size;
    audio_process_render_msg.msg_type = DSP_SET_TYPE_M33_TO_A7;
    if (audio_process_render_enable == 0)
    {
        audio_process_render_enable = 1;
        enable_audio_process_render = 1;
    }
    speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
    osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, 100);
    if (enable_audio_process_render)
    {
        audio_process_render_enable = 0;
    }
    int result = 0;
    if (status != osOK)
    {
        TRACE(0, "%s acquire sem timeout", __func__);
        result = -1;
    }
    else
    {
        result = (int)*(int *)&audio_process_render_msg.data[0];
        if (result != 0)
        {
            TRACE(0, "type set ERROR. error = %d", result);
        }
        else
        {
            TRACE(0, "type set SUCC");
        }
    }
    osMutexRelease(audio_process_render_mtx_id);

    return result;
}

int alsa_audio_process_render_set_vol(uint8_t *cfg, uint32_t cfg_size)
{
    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            return -1;
        }
    }

    if (cfg == NULL)
    {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }

    if (cfg_size == 0)
    {
        TRACE(0, "%s cfg_size 0 error", __func__);
        return -1;
    }

    uint8_t enable_audio_process_render = 0;

    if (!alsa_audio_process_render_check_a7_usable())
    {
        TRACE(0, "%s error. a7 not usable", __func__);
        return -1;
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);

    memcpy(&audio_process_render_msg.data[0], cfg, cfg_size);
    audio_process_render_msg.data_len = cfg_size;
    audio_process_render_msg.msg_type = DSP_SET_VOL_M33_TO_A7;
    if (audio_process_render_enable == 0)
    {
        audio_process_render_enable = 1;
        enable_audio_process_render = 1;
    }
    speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
    osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, 100);
    if (enable_audio_process_render)
    {
        audio_process_render_enable = 0;
    }
    int result = 0;
    if (status != osOK)
    {
        TRACE(0, "%s acquire sem timeout", __func__);
        result = -1;
    }
    else
    {
        result = (int)*(int *)&audio_process_render_msg.data[0];
        if (result != 0)
        {
            TRACE(0, "vol set ERROR. error = %d", result);
        }
        else
        {
            TRACE(0, "vol set SUCC");
        }
    }
    osMutexRelease(audio_process_render_mtx_id);

    return result;
}

int alsa_audio_process_render_reset_enable(bool enable)
{
    if (enable)
    {
        alsa_audio_process_render_not_support_reset = 0;
    }
    else
    {
        alsa_audio_process_render_not_support_reset = 1;
    }
    return 0;
}

static int alsa_audio_process_render_reset(uint8_t *cfg, uint32_t cfg_size)
{
    if (alsa_audio_process_render_not_support_reset)
    {
        TRACE(0, "%s not support", __func__);
        return 0;
    }

    if (cfg == NULL)
    {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }

    if (cfg_size == 0)
    {
        TRACE(0, "%s cfg_size 0 error", __func__);
        return -1;
    }

    uint8_t enable_audio_process_render = 0;

    if (!alsa_audio_process_render_check_a7_usable())
    {
        TRACE(0, "%s error. a7 not usable", __func__);
        return -1;
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);
    memcpy(&audio_process_render_msg.data[0], cfg, cfg_size);
    audio_process_render_msg.data_len = cfg_size;
    audio_process_render_msg.msg_type = DSP_RESET;
    if (audio_process_render_enable == 0)
    {
        audio_process_render_enable = 1;
        enable_audio_process_render = 1;
    }
    speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
    osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, 100);
    if (enable_audio_process_render)
    {
        audio_process_render_enable = 0;
    }
    int result = 0;
    if (status != osOK)
    {
        TRACE(0, "%s acquire sem timeout", __func__);
        result = -1;
    }
    else
    {
        result = (int)*(int *)&audio_process_render_msg.data[0];
        if (result != 0)
        {
            TRACE(0, "preset set ERROR. error = %d", result);
        }
        else
        {
            TRACE(0, "preset set SUCC");
        }
    }
    osMutexRelease(audio_process_render_mtx_id);

    audio_process_render_enable = 0;
    memset(&alsa_audio_process_render_cfg, 0, sizeof(alsa_audio_process_render_cfg_t));
    alsa_audio_process_timeout_bypass_mode = 0;
    alsa_audio_process_timeout_count = 0;
    return 0;
}

int alsa_audio_process_render_set_bass_tuning(uint8_t *cfg, uint32_t cfg_size)
{
    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            return -1;
        }
    }

    if (cfg == NULL)
    {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }

    if (cfg_size == 0)
    {
        TRACE(0, "%s cfg_size 0 error", __func__);
        return -1;
    }

    uint8_t enable_audio_process_render = 0;

    if (!alsa_audio_process_render_check_a7_usable())
    {
        TRACE(0, "%s error. a7 not usable", __func__);
        return -1;
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);

    memcpy(&audio_process_render_msg.data[0], cfg, cfg_size);
    audio_process_render_msg.data_len = cfg_size;
    audio_process_render_msg.msg_type = DSP_SET_BASS_TUNING_M33_TO_A7;
    if (audio_process_render_enable == 0)
    {
        audio_process_render_enable = 1;
        enable_audio_process_render = 1;
    }
    speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
    osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, 100);
    if (enable_audio_process_render)
    {
        audio_process_render_enable = 0;
    }
    int result = 0;
    if (status != osOK)
    {
        TRACE(0, "%s acquire sem timeout", __func__);
        result = -1;
    }
    else
    {
        result = (int)*(int *)&audio_process_render_msg.data[0];
        if (result != 0)
        {
            TRACE(0, "bass_tuning_value set ERROR. error = %d", result);
        }
        else
        {
            TRACE(0, "bass_tuning_value set SUCC");
        }
    }
    osMutexRelease(audio_process_render_mtx_id);

    return result;
}

static int alsa_audio_process_render_get_open_result(void)
{
    if (audio_process_render_init == 0)
    {
        if (0 != alsa_audio_process_render_init())
        {
            return -1;
        }
    }
    uint8_t enable_audio_process_render = 0;

    if (!alsa_audio_process_render_check_a7_usable())
    {
        TRACE(0, "%s error. a7 not usable", __func__);
        return -1;
    }

    osMutexAcquire(audio_process_render_mtx_id, osWaitForever);
    audio_process_render_msg.msg_type = DSP_OPEN_RESULT_M33_TO_A7;
    if (audio_process_render_enable == 0)
    {
        audio_process_render_enable = 1;
        enable_audio_process_render = 1;
    }
    speech_msg_send(&audio_process_render_msg, sizeof(dsp_audio_process_msg_t));
    osStatus_t status = osSemaphoreAcquire(audio_process_render_block_m33_sem_id, 100);
    if (enable_audio_process_render)
    {
        audio_process_render_enable = 0;
    }
    int result = 0;
    if (status != osOK)
    {
        TRACE(0, "%s acquire sem timeout", __func__);
        result = -1;
    }
    else
    {
        result = (int)*(int *)&audio_process_render_msg.data[0];
    }
    TRACE(0, "audio_process_open_result = %d", result);
    osMutexRelease(audio_process_render_mtx_id);

    return result;
}

#ifdef ALSA_AUDIO_PROCESS_RENDER_ENABLE_A7
#ifdef __A7_DSP_ENABLE__
extern void pmu_vcore_set_normal_volt();
extern void a7_dsp_boot(void);
extern void a7_vcore_recover_main_thread_init(void);
extern int set_a7_boot_flag(void);
#endif

static int alsa_audio_process_render_factory_init(void)
{
    if (get_a7_boot_flag())
        return 0;

    TRACE(0, "%s open a7_dsp start", __func__);
    a7_dsp_boot();
    a7_vcore_recover_main_thread_init();
    set_a7_boot_flag();
    osDelay(1000);
    TRACE(0, "%s open a7_dsp finish", __func__);
    return 0;
}
#endif

static alsa_audio_process_render_dump_cb_t alsa_audio_process_render_dump_cb = {0};

int alsa_audio_process_render_dump_cb_register(alsa_audio_process_render_dump_cb_t *cb)
{
    if (!cb)
    {
        TRACE(0, "%s cb NULL error", __func__);
        return -1;
    }

    alsa_audio_process_render_dump_cb.before_process_cb = cb->before_process_cb;
    alsa_audio_process_render_dump_cb.after_process_cb = cb->after_process_cb;

    return 0;
}

int alsa_audio_process_render_dump_cb_unregister(void)
{
    alsa_audio_process_render_dump_cb.before_process_cb = 0;
    alsa_audio_process_render_dump_cb.after_process_cb = 0;
    return 0;
}

static void alsa_audio_process_render_dump_cb_invoke(int type, const uint8_t *data, uint32_t length)
{
    if (type == 0)
    {
        if (alsa_audio_process_render_dump_cb.before_process_cb != 0)
        {
            alsa_audio_process_render_dump_cb.before_process_cb(data, length);
        }
    }

    if (type == 1)
    {
        if (alsa_audio_process_render_dump_cb.after_process_cb != 0)
        {
            alsa_audio_process_render_dump_cb.after_process_cb(data, length);
        }
    }
}

int alsa_audio_process_render_set_bypass_state(bool enable)
{
    if (alsa_audio_process_render_must_bypass && enable == false)
    {
        TRACE(0, "%s alsa_audio_process_render_must_bypass = %d", __func__, alsa_audio_process_render_must_bypass);
        return 0;
    }

    if (enable == false)
    {
        alsa_audio_process_render_bypass_en = 0;
    }
    else
    {
        alsa_audio_process_render_bypass_en = 1;
        alsa_audio_process_render_bypass_log = 0;
    }
    return 0;
}

bool alsa_audio_process_render_get_bypass_state(void)
{
    return alsa_audio_process_render_bypass_en;
}

static int convert_24bit_to_32bit(uint8_t *buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        TRACE(0, "%s in_out_len NULL error", __func__);
        return -1;
    }
    if (buf == NULL)
    {
        TRACE(0, "%s buf NULL error", __func__);
        *in_out_len = 0;
        return -1;
    }

    uint32_t len = *in_out_len;
    if (0 == alsa_convert_24bit_to_32bit(buf, len))
    {
        *in_out_len = len;
        return 0;
    }
    else
    {
        *in_out_len = 0;
        return -1;
    }
}

static uint8_t *convert_16bit_to_32bit(uint8_t **buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        TRACE(0, "%s in_out_len NULL error", __func__);
        return NULL;
    }
    if (buf == NULL)
    {
        TRACE(0, "%s buf NULL error", __func__);
        *in_out_len = 0;
        return NULL;
    }

    return alsa_convert_16bit_to_32bit_with_new_buffer(buf, in_out_len);
}

static int convert_32bit_to_16bit(uint8_t *buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        TRACE(0, "%s in_out_len NULL error", __func__);
        return -1;
    }
    if (buf == NULL)
    {
        TRACE(0, "%s buf NULL error", __func__);
        *in_out_len = 0;
        return -1;
    }

    return alsa_convert_32bit_to_16bit(buf, in_out_len);
}

static int convert_32bit_to_24bit(uint8_t *buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        TRACE(0, "%s in_out_len NULL error", __func__);
        return -1;
    }
    if (buf == NULL)
    {
        TRACE(0, "%s buf NULL error", __func__);
        *in_out_len = 0;
        return -1;
    }

    uint32_t len = *in_out_len;
    if (0 == alsa_convert_32bit_to_24bit(buf, len))
    {
        *in_out_len = len;
        return 0;
    }
    else
    {
        *in_out_len = 0;
        return -1;
    }
}

static uint8_t *convert_mono_to_stereo_16bit(uint8_t **buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        TRACE(0, "%s in_out_len NULL error", __func__);
        return NULL;
    }
    if (buf == NULL)
    {
        TRACE(0, "%s buf NULL error", __func__);
        *in_out_len = 0;
        return NULL;
    }

    return alsa_mono_to_stereo_16bit_with_new_buffer(buf, in_out_len);
}

static uint8_t *convert_mono_to_stereo_32bit(uint8_t **buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        TRACE(0, "%s in_out_len NULL error", __func__);
        return NULL;
    }
    if (buf == NULL)
    {
        TRACE(0, "%s buf NULL error", __func__);
        *in_out_len = 0;
        return NULL;
    }

    return alsa_mono_to_stereo_32bit_with_new_buffer(buf, in_out_len);
}

static int convert_stereo_to_mono_32bit(uint8_t *buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        TRACE(0, "%s in_out_len NULL error", __func__);
        return -1;
    }
    if (buf == NULL)
    {
        TRACE(0, "%s buf NULL error", __func__);
        *in_out_len = 0;
        return -1;
    }

    return alsa_stereo_to_mono_32bit(buf, in_out_len);
}

#endif // not def ALSA_AUDIO_PROCESS_RENDER_SIMULATE
#endif // ALSA_AUDIO_PROCESS_RENDER_EN