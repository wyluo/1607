#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "cqueue.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "hal_trace.h"
#include "audioflinger.h"
#include "app_utils.h"
#include "audio_dump.h"
#include "app_thirdparty.h"
#include "app_ai_if.h"
#include "app_ai_if_thirdparty.h"
#include "app_ai_voice.h"
#include "ai_thread.h"
#include "nvrecord_bixby_model_file.h"
#include "hal_trace.h"

#include "Samsung_VT_API.h"
#include "app_audio.h"
#include "app_bt_stream.h"

#define MODULE_TRACE_LIMIT  TR_LEVEL_INFO
#define LOG_V(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_VERBOSE) TR_VERBOSE(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_D(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_DEBUG) TR_DEBUG(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_I(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_INFO) TR_INFO(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_W(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_WARN) TR_WARN(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)
#define LOG_E(str, ...)     if (MODULE_TRACE_LIMIT >= TR_LEVEL_ERROR) TR_ERROR(TR_MOD(AI_BIXBY), str, ##__VA_ARGS__)

//#define BIXBY_MIPS_CALCULATE_ENABLE_OUTPUT
#define BIXBY_WAKEUP_PERFORMANCE_DEBUG

// (9918/456) * 60 = 1305ms
// (9576/456) * 60 = 1260ms
// (7581/456) * 60 = 997ms
// (7752/456) * 60 = 1020ms
#define BIXBY_ENCODE_DATA_PREPROLL_LEN                  (9576)
#define BIXBY_ENCODE_ONE_FRAME_DATA_LEN                 (57)

#define BIXBY_PCM_DATA_PREPROLL_LEN                     (38400)
#define BIXBY_PCM_ONE_FRAME_DATA_LEN                    (240)

#define SVT_MODE    VT_ALWAYS_MODE

static appStruct_T appStruct;


#define FRAME_LEN               (SVT_FRAME_LEN)
#define FRAME_SIZE_LEN          (FRAME_LEN*sizeof(short))

// for bixby hotword library use
#define BIXBY_AUDIO_BUF_SIZE    (SVT_AUDIO_BUFFER_LEN*2)

#if (BIXBY_AUDIO_BUF_SIZE > HW_ENGINE_BUF_SIZE)
#error "bixby engine buffer exceed!"
#endif


static uint8_t* ptrAudioBuffer = NULL;

// for each bixby hotword processing audio data unit
static uint8_t frame_data_buf[FRAME_SIZE_LEN];

// #define BIXBY_DUMP_AUDIO_DATA
/// define thirdparty function type as KWS
#define THIRDPARTY_FUNC_TYPE        THIRDPARTY_FUNC_KWS

#define BIXBY_SIGNAL_BIT_OFFSET     (4)
/// signal for start hotword detection
#define BIXBY_START_DETECT_SIGNAL   (0x01<<BIXBY_SIGNAL_BIT_OFFSET)
/// signal for mic data come
#define BIXBY_DATA_COME_SIGNAL      (0x02<<BIXBY_SIGNAL_BIT_OFFSET)
/// signal for hotword detected
#define BIXBY_HW_DETECTED_SIGNAL    (0x04<<BIXBY_SIGNAL_BIT_OFFSET)

#define BIXBY_THREAD_SIGNAL_MASK    (BIXBY_START_DETECT_SIGNAL|BIXBY_DATA_COME_SIGNAL|BIXBY_HW_DETECTED_SIGNAL)
static osThreadId bixby_thread_tid = NULL;
static void bixby_thread(void const *argument);
osThreadDef(bixby_thread, osPriorityAboveNormal, 1, 1024*8, "bixby_hot_word");

static volatile uint32_t bixby_read_offset_in_ai_voice_buffer = 0;
#ifdef BIXBY_WAKEUP_PERFORMANCE_DEBUG
static uint32_t bixby_test_times = 0;
static unsigned short WU_cnt = 0;
#endif
extern "C" uint32_t voice_compression_get_encode_buf_size(void);

static int bixby_start_detect(uint32_t param_ptr, uint32_t param_len);


CQueue bixby_data_out_buf_queue;
uint8_t *bixby_data_out_buf = NULL;
static AIV_WAKEUP_INFO_T wake_word = {0};

static bool bixby_initated = false;
static bool bixby_enable = false;

osMutexDef(bixby_thread_mutex);
static osMutexId bixby_thread_mutex_id = NULL;

static uint32_t _get_read_offset_in_ai_voice_buf(void)
{
    return bixby_read_offset_in_ai_voice_buffer;
}

static void _set_read_offset_in_ai_voice_buf(uint32_t offset)
{
    osMutexWait(bixby_thread_mutex_id, osWaitForever);
    uint32_t buf_len = app_ai_voice_get_ai_voice_buf_len();
    LOG_D("read_offset_in_ai_voice_buf:%d->%d",
          bixby_read_offset_in_ai_voice_buffer, offset % buf_len);
    bixby_read_offset_in_ai_voice_buffer = offset % buf_len;
    osMutexRelease(bixby_thread_mutex_id);
}

static void _on_upstream_stopped(uint32_t offset)
{
    _set_read_offset_in_ai_voice_buf(offset);
    bixby_start_detect(0, 0);
}

static void _on_stream_stopped(void)
{
    app_ai_voice_deinit_encoder(AI_SPEC_BIXBY);
    app_ai_set_is_do_encoding_during_detecting(false, AI_SPEC_BIXBY);
}

static int _on_stream_started(void)
{
    /// use SBC to encode right at stream started
    app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, AIV_DEFAULT_FREQ_VALUE);
    app_ai_voice_init_encoder(AIV_USER_SSB, VOC_ENCODE_SBC);
    app_ai_set_is_do_encoding_during_detecting(true, AI_SPEC_BIXBY);

    //fix bixby read offset not reset to pcm queue data length when restart mic(close mic and open mic).
    _set_read_offset_in_ai_voice_buf(app_ai_voice_get_buf_write_offset());
    /// init stream
    app_ai_voice_stream_init(AIV_USER_SSB);

    bixby_start_detect(0, 0);

    return 0;
}

static void app_bixby_refresh_model_file(void)
{
    int r, vinfo, net, grammar;
    
    memset((void *)&appStruct, 0, sizeof(appStruct_T));

    appStruct_T *ap = &appStruct;
    SVT_Struct *svt_t = &ap->svt_t;

    vinfo = Samsung_VT_version();
    LOG_I("%s: Use Samsung VT lib, Version: 0x%x", __func__, vinfo);

    BIXBY_MODEL_LANGUAGE_E currentLanguage = 
        nv_record_bixby_model_file_get_current_language();
    LOG_I("Current bixby model file language: %d", currentLanguage);

    uint32_t modelFileLen = 0;
    uint8_t* ss_model = 
        nv_record_bixby_model_file_get_content(currentLanguage, &modelFileLen);
    LOG_I("model_start 0x%x len %d", (uint32_t)ss_model, modelFileLen);

    memcpy(&svt_t->netfilesize, ss_model, 4);
    LOG_I("model net size 0x%x", svt_t->netfilesize);

    ss_model += 4;
    net = (int)ss_model;
    ss_model += svt_t->netfilesize;

    memcpy(&svt_t->grammarfilesize, ss_model, 4);
    LOG_I("model grammarfilesize size 0x%x", svt_t->grammarfilesize);

    ss_model += 4;
    grammar = (int)ss_model;

    svt_t->net = net;
    svt_t->grammar = grammar;

    ap->audioBufferStart = (short *)ptrAudioBuffer;
    ap->audioBufferLen = SVT_AUDIO_BUFFER_LEN;
    svt_t->ctrl_SVT_MODE = SVT_MODE;
    LOG_I("bixby engine buff:%p %p len:%d", ap, ap->audioBufferStart, ap->audioBufferLen);
    r = Samsung_VT_init(ap);
    LOG_I("bixby init: r=%x", r);
    Samsung_VT_Reset(ap);
}

static int bixby_init(bool init, const void *)
{
    if (bixby_initated)
    {
        LOG_W("%s has inited", __func__);
        return -1;
    }

    if (NULL == bixby_thread_tid)
    {
        LOG_I("%s osThreadCreate", __func__);
        bixby_thread_tid = osThreadCreate(osThread(bixby_thread), NULL);
    }

    if (NULL == bixby_thread_tid)
    {
        ASSERT(0, "Failed to Create bixby_thread");
    }
    else
    {
        /// update read offset to write offset of AI voice PCM buffer queue
        _set_read_offset_in_ai_voice_buf(app_ai_voice_get_buf_write_offset());
        /// update AI voice read offset for compressoin
        /// this is used for encoder module, since BIXBY will use encoder even if upstream is not started
        LOG_I("Update read offset of AI voice buffer to %d", app_ai_voice_get_buf_write_offset());
        app_ai_voice_set_buf_read_offset(app_ai_voice_get_buf_write_offset());
    }

    LOG_I("bixby_init");
    nv_record_bixby_model_file_init();

    app_ai_set_use_thirdparty(true, AI_SPEC_BIXBY);
    bixby_initated = true;
    if (bixby_thread_mutex_id == NULL)
    {
        bixby_thread_mutex_id = osMutexCreate((osMutex(bixby_thread_mutex)));
    }

    return 0;
}

static int bixby_deinit(bool init, const void *)
{
    if (!bixby_initated)
    {
        LOG_W("%s don't inited", __func__);
        return -1;
    }

    if (bixby_thread_tid)
    {
        osThreadTerminate(bixby_thread_tid);
        bixby_thread_tid = NULL;
    }

    LOG_I("bixby_deinit");
    bixby_initated = false;
    bixby_enable = false;
    ptrAudioBuffer = NULL;
    return 0;
}

static int bixby_attach(bool init, const void *)
{
    LOG_I("%s", __func__);
    osMutexWait(bixby_thread_mutex_id, osWaitForever);
    /// update read offset to write offset of AI voice PCM buffer queue
    _set_read_offset_in_ai_voice_buf(app_ai_voice_get_buf_write_offset());
    /// update AI voice read offset for compressoin
    /// this is used for encoder module, since BIXBY will use encoder even if upstream is not started
    LOG_I("Update read offset of AI voice buffer to %d", app_ai_voice_get_buf_write_offset());
    app_ai_voice_set_buf_read_offset(app_ai_voice_get_buf_write_offset());

    if (NULL == ptrAudioBuffer)
    {
        LOG_I("Init language model audio buffer:%d", BIXBY_AUDIO_BUF_SIZE);
        app_ai_if_mempool_get_buff(&ptrAudioBuffer, BIXBY_AUDIO_BUF_SIZE, AI_CAPTURE_MEMPOOL_USER_HOTWORD_ENGINE);
        memset(ptrAudioBuffer, 0, BIXBY_AUDIO_BUF_SIZE);
    }
    app_bixby_refresh_model_file();
    bixby_enable = true;

    osMutexRelease(bixby_thread_mutex_id);
    return 0;
}

static int bixby_deattach(bool init, const void *)
{
    LOG_I("%s", __func__);
    osMutexWait(bixby_thread_mutex_id, osWaitForever);
    bixby_enable = false;
    ptrAudioBuffer = NULL;
    osMutexRelease(bixby_thread_mutex_id);
    return 0;
}

static int bixby_audio_sample_input(const short *samples, int sampleCount, int ch)
{
    LOG_V("bixby sample input:%p len:%d", appStruct.audioBufferStart, appStruct.audioBufferLen);
    int r = Samsung_VT_run(&appStruct, (short *)samples);
    if (r == KWD_RECOGNIZED) 
    {
        int score = appStruct.svt_t.kwd_score;
        LOG_I("============ Bixby recognized, score: %d =========", score);
        // Reset Bixby(*): If it triggers, it must be reset, it is more safe to add here to reset bixby engine after 
        // hotword is detected.
        if(Samsung_VT_Reset(&appStruct))
        {
            ASSERT(0, "bixby model reset error!!");
        }
#ifdef BIXBY_WAKEUP_PERFORMANCE_DEBUG
        if (WU_cnt>10000) WU_cnt = 0;
        WU_cnt++;
#endif
        osSignalSet(bixby_thread_tid, BIXBY_HW_DETECTED_SIGNAL);
    }
    else
    {
#ifdef BIXBY_WAKEUP_PERFORMANCE_DEBUG
        if(appStruct.svt_t.slide_flag && (bixby_test_times++ % 10 == 0))
        {
            int score = appStruct.svt_t.slide_score;
            short *stmp;
            int *itmp;
            stmp = (short*)appStruct.svt_t.net+2;
            itmp = (int*)appStruct.svt_t.grammar+2;

            LOG_I("Bixby: %d, cnt: %d %d %d", score, WU_cnt,*stmp,*itmp);
            bixby_test_times = 1;
        }
#endif
        return -1;
    }

    return 0;
}

static int bixby_start_detect(uint32_t param_ptr, uint32_t param_len)
{
    LOG_I("%s", __func__);

    /// inform the bixby thread to start detect
    osSignalSet(bixby_thread_tid, BIXBY_START_DETECT_SIGNAL);

    return 0;
}

static int bixby_data_handle(uint32_t param_ptr, uint32_t param_len)
{
    //LOG_V("%s", __func__);

    osSignalSet(bixby_thread_tid, BIXBY_DATA_COME_SIGNAL);

    return 0;
}

static int bixby_stop_detect(uint32_t param_ptr, uint32_t param_len)
{
    LOG_I("%s", __func__);

    return 0;
}

#ifdef BIXBY_MIPS_CALCULATE_ENABLE_OUTPUT
static uint32_t bixby_get_sysfreq(void)
{
    enum HAL_CMU_FREQ_T cpu_freq = hal_sysfreq_get();

    switch(cpu_freq)
    {
        case HAL_CMU_FREQ_32K:
            return 0;
        case HAL_CMU_FREQ_26M:
            return 26;
        case HAL_CMU_FREQ_52M:
            return 52;
        case HAL_CMU_FREQ_78M:
            return 78;
        case HAL_CMU_FREQ_104M:
            return 104;
        case HAL_CMU_FREQ_208M:
            return 208;
        default:
            return 0;
    }
}
#endif

static void bixby_thread_signal_process(uint8_t signal_bitvalue)
{
#ifdef BIXBY_MIPS_CALCULATE_ENABLE_OUTPUT
    static uint32_t stime = 0;
    static uint32_t etime = 0;
    static uint32_t hot_word_start_time_in_us = hal_fast_sys_timer_get();
    static uint32_t total_hot_word_time_in_us = 0;
    static uint32_t hot_word_test_times = 0;
    static uint32_t cpu_freq = bixby_get_sysfreq();
    static uint32_t cpu_freq_last = bixby_get_sysfreq();
#endif
    static uint32_t detect_offset = 0;
    static uint32_t upstream_readOffset = 0;
    static uint32_t length_of_cqueue = 0;
    static bool ret_tmp = true;
    static uint32_t readoffset_tmp = 0;
    uint32_t POSSIBLY_UNUSED lock = 0;

    switch (signal_bitvalue)
    {
    case BIXBY_START_DETECT_SIGNAL:
        bixby_init(true, NULL);
        /// update AI work mode
        app_ai_voice_update_work_mode(AIV_USER_SSB, AIV_WORK_MODE_HW_DETECTING);

        if (nv_record_bixby_model_file_is_pending_for_update())
        {
            app_bixby_refresh_model_file();
            nv_record_bixby_model_file_clear_pending_for_update_flag();
        }
        else
        {
            /// init wake word model buffer to restart local hotword detection
            Samsung_VT_Reset(&appStruct);
        }
        break;
    case BIXBY_DATA_COME_SIGNAL:
        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, AIV_DETECTING_BOOST_FREQ_VALUE);
        do
        {
            if (app_ai_voice_is_upstreaming() || (false == app_ai_voice_get_active_flag(AIV_USER_SSB)) || !bixby_enable)
            {
                LOG_I("will skip data handling when AI upstreaming");
                break;
            }

            osMutexWait(bixby_thread_mutex_id, osWaitForever);
            length_of_cqueue = app_ai_voice_get_cached_len_according_to_read_offset(_get_read_offset_in_ai_voice_buf());
            if (length_of_cqueue >= FRAME_SIZE_LEN)
            {
#ifdef BIXBY_MIPS_CALCULATE_ENABLE_OUTPUT
                stime = hal_fast_sys_timer_get();
#endif
                LOG_D("process queued data, queue write offset:%d, len:%d.",
                                    app_ai_voice_get_buf_write_offset(), length_of_cqueue);
                /// get data from AI pcm data queue
                ret_tmp = app_ai_voice_get_pcm_data(_get_read_offset_in_ai_voice_buf(), frame_data_buf, sizeof(frame_data_buf));
                if (false == ret_tmp)
                {
                    LOG_W("pcm cache queue data is not enough!!");
                    osMutexRelease(bixby_thread_mutex_id);
                    break;
                }

                /// update read offset
                readoffset_tmp = bixby_read_offset_in_ai_voice_buffer;
                bixby_read_offset_in_ai_voice_buffer = \
                                (bixby_read_offset_in_ai_voice_buffer + sizeof(frame_data_buf)) % PCM_DATA_CACHE_BUF_SIZE;
                LOG_D("read_offset_in_ai_voice_buf:%d->%d",
                                    readoffset_tmp, bixby_read_offset_in_ai_voice_buffer);

                /// put audio samples into bixby lib
                if (bixby_enable && (bixby_audio_sample_input((short *)frame_data_buf, sizeof(frame_data_buf) / sizeof(short), 1) == 0))
                {
                    detect_offset = bixby_read_offset_in_ai_voice_buffer;
                    osMutexRelease(bixby_thread_mutex_id);
                    break;
                }
#ifdef BIXBY_MIPS_CALCULATE_ENABLE_OUTPUT
                etime = hal_fast_sys_timer_get();
                total_hot_word_time_in_us += FAST_TICKS_TO_US(etime - stime);
                hot_word_test_times++;
                if (hot_word_test_times % 100 == 0)
                {
                    cpu_freq = bixby_get_sysfreq();
                    LOG_I("Bixby HOT WORD COST MIPS %d", cpu_freq * total_hot_word_time_in_us / FAST_TICKS_TO_US(etime - hot_word_start_time_in_us));
                    LOG_I("hot word time %d test_times %d total time %d", total_hot_word_time_in_us, hot_word_test_times, FAST_TICKS_TO_US(etime - hot_word_start_time_in_us));
                    LOG_I("cpu_freq_last %d cpu_freq %d", cpu_freq_last, cpu_freq);
                    //if (cpu_freq_last != cpu_freq)
                    {
                        cpu_freq_last = cpu_freq;
                        hot_word_start_time_in_us = hal_sys_timer_get();
                        total_hot_word_time_in_us = 0;
                        hot_word_test_times = 0;
                    }
                }
#endif
            }
            else
            {
                osMutexRelease(bixby_thread_mutex_id);
                break;
            }
            osMutexRelease(bixby_thread_mutex_id);
        } while (1);
        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, AIV_DEFAULT_FREQ_VALUE);
        break;
    case BIXBY_HW_DETECTED_SIGNAL:
        // LOG_V("queued sbc len:%d", queuedDataLen);
        wake_word.score = appStruct.svt_t.kwd_score;
        wake_word.triggerType = AIV_WAKEUP_TRIGGER_KEYWORD;
        wake_word.user = AIV_USER_SSB;

        wake_word.hotword_detect_offset_of_encode_queue = voice_compression_get_encode_buf_size();
        /// get the bixby lib required read offset
        upstream_readOffset = app_ai_voice_upstream_read_offset_update(BIXBY_PCM_DATA_PREPROLL_LEN, \
                                                                BIXBY_PCM_ONE_FRAME_DATA_LEN, detect_offset);
        LOG_I("upload readoffset:%d pcmcachequeue detect offset:%d", upstream_readOffset, detect_offset);

        if (!app_thirdparty_callback_handle(AI_SPEC_BIXBY, THIRDPARTY_WAKE_UP_CALLBACK, (void *)&wake_word, upstream_readOffset))
        {
#ifdef BIXBY_MIPS_CALCULATE_ENABLE_OUTPUT
            /// elapse analysis
            cpu_freq_last = bixby_get_sysfreq();
#endif
        }
        else
        {
            LOG_W("Upstream not allowed!!!");
        }
        break;
    default:
        break;
    }
}

static void bixby_thread(void const *argument)
{
    LOG_I("bixby_thread start running.");
    /// register AI voice related handlers
    AIV_HANDLER_BUNDLE_T handlerBundle = {
        .upstreamStopped        = _on_upstream_stopped,
        .streamStarted          = _on_stream_started,
        .streamStopped          = _on_stream_stopped,
        .upstreamDataHandler    = app_ai_voice_default_upstream_data_handler,
        .hwDetectHandler        = app_ai_voice_default_hotword_detect_handler,
        .readOffsetGetter       = _get_read_offset_in_ai_voice_buf,
        .readOffsetSetter       = _set_read_offset_in_ai_voice_buf,
    };
    app_ai_voice_register_ai_handler(AIV_USER_SSB,
                                     &handlerBundle);

    osEvent evt;
    static uint8_t pre_wakeup_signal_record = 0;

    while(1)
    {
        /// wait any signal
        evt = osSignalWait(0x00, osWaitForever);
        if (evt.value.signals != pre_wakeup_signal_record)
        {
            LOG_I("[%s] status = %x, signals = 0x%02x", __func__, evt.status, evt.value.signals);
            pre_wakeup_signal_record = evt.value.signals;
        }

        if (!bixby_enable)
        {
            LOG_W("bixby not enable!");
            continue;
        }
        if(osEventSignal == evt.status)
        {
            if (evt.value.signals & BIXBY_HW_DETECTED_SIGNAL)
            {
                bixby_thread_signal_process(BIXBY_HW_DETECTED_SIGNAL);
            }
            if (evt.value.signals & BIXBY_START_DETECT_SIGNAL)
            {
                bixby_thread_signal_process(BIXBY_START_DETECT_SIGNAL);
            }
            if (evt.value.signals & BIXBY_DATA_COME_SIGNAL)
            {
                bixby_thread_signal_process(BIXBY_DATA_COME_SIGNAL);
            }
        }
        else
        {
            LOG_E("[%s] ERROR: evt.status = %d", __func__, evt.status);
            continue;
        }
    }
}

THIRDPARTY_HANDLER_TAB(BIXBY_NAME)
{
    {TP_EVENT(THIRDPARTY_ID_BIXBY, THIRDPARTY_INIT,              bixby_init),            false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BIXBY, THIRDPARTY_HW_DETECT_START,   bixby_start_detect),    false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BIXBY, THIRDPARTY_MIC_DATA_COME,     bixby_data_handle),     false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BIXBY, THIRDPARTY_HW_DETECT_STOP,    bixby_stop_detect),     false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BIXBY, THIRDPARTY_DEINIT,            bixby_deinit),          false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BIXBY, THIRDPARTY_AI_CONNECT,        bixby_attach),          false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BIXBY, THIRDPARTY_AI_DISCONNECT,     bixby_deattach),        false,  NULL},
};

THIRDPARTY_HANDLER_TAB_SIZE(BIXBY_NAME)
