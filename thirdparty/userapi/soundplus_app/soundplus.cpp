#include "cmsis_os.h"
#include "cmsis.h"
#include "cqueue.h"
#include "hal_trace.h"
#include "app_utils.h"
#include <string.h>
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "os_api.h"
#include "audio_dump.h"
#include "analog.h"
#include "pmu.h"
// for key

#include "app_key.h"
#include "btapp.h"

// for audio
#include "audioflinger.h"
#include "app_audio.h"
#include "audio_manager.h"
#include "app_bt_stream.h"
#include "app_media_player.h"
#ifdef __SNDP
#include "sndp_kwsApi.h"

#if defined(SPEECH_CS_2MIC_NS4)
#include "sensormic_denoise.h"
#include "speech_memory.h"
SensorMicDenoiseState *speech_cs_2mic_ns4_st = NULL;
const SensorMicDenoiseConfig cs_2mic_ns4 = {
	.bypass 			= 0,
	.blend_en           = 0,
	.left_gain			= 1.0f,
	.right_gain 		= 1.0f,
	.delay_tapsM		= 0,
	.delay_tapsS		= 0,
	.delay_tapsC		= 32,
	.coefH			= {{1.0,-2.9085,3.2629,-1.6697,0.3295},{0.5732,-2.2927,3.4390,-2.2927,0.5732}},
    .coefL			= {{1.0,-2.9085,3.2629,-1.6697,0.3295},{0.0009,0.0036,0.0054,0.0036,0.0009}},
};
#endif

#if defined(SPEECH_CS_VAD)
#include "VoiceActivityDetection.h"
#include "speech_memory.h"
VADState *speech_cs_vad_st = NULL;
const VADConfig cs_vad = {
    .snrthd     = 5.f,
    .energythd  = 100.f,
};
#endif

//--------------------------------------------------
extern void init_amic_dc_bt(void);
extern void dual_mic_compose_one_channel(uint8_t *buf, uint32_t len);

#define SAMPLERATE_16000
//#define SAMPLERATE_8000
#define instruction_command 2
#define vad_command 1


#ifdef SAMPLERATE_16000
#define SNDP_CQ_SIZE (1024*20)
CQueue sndp_queue;

#define SNDP_AUDIO_BUFF_SIZE    (1440*2*2)
#define SNDP_AUDIO_BUFF_14P7K_SIZE    (147*2*2*2)

#elif SAMPLERATE_8000
#define SNDP_AUDIO_BUFF_SIZE    (256*2)
#endif
//--------------------------------------------------
//#define SNDP_AUDIO_BUFF_SIZE      (160*2*2)
#define BT_AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))

#define sndp_combuf_sz (1024*50)
static uint32_t sndp_combuf[sndp_combuf_sz/4];
static uint32_t sndp_combuf_used = 0;

extern unsigned long vad_store_buf[2048];
extern unsigned long vad_store_buf_len;

//static int16_t *sndp_audioloop_play_cache = NULL;
//static HANDLE hVAD = NULL;

/*
 * This macro is used to print data comes from micphone
 */
//#define DEBUG_MIC_DATA

#ifdef VOICE_DETECTOR_EN
#include "app_voice_detector.h"

static volatile int flag_aud_capture_start = 0;

void voice_detector_cb_run_done(int state, void *argv)
{
    if (state == VOICE_DET_STATE_AUD_CAP_START) {
        flag_aud_capture_start = 1;
    }
}
#endif

static void clear_sndp_buffer(void)
{
    sndp_combuf_used = 0;
    memset(sndp_combuf,0x0,sndp_combuf_sz);
}

static uint8_t *alloc_sndp_buffer(uint32_t size)
{
    uint8_t *pmem = NULL;

    if (sndp_combuf_sz < sndp_combuf_used) {
        TRACE(3,"%s, buff used up, sz:%d, used:%d", __func__,
            sndp_combuf_sz, sndp_combuf_used);
        return pmem;
    }
    if (size > (sndp_combuf_sz - sndp_combuf_used)) {
        TRACE(2,"%s, size too large %d", __func__, size);
        return pmem;
    }

    pmem = (uint8_t *)sndp_combuf + sndp_combuf_used;
    sndp_combuf_used += size;

    TRACE(3,"alloc buff %d B at %x done, available %d B",
        size, (uint32_t)pmem, (sndp_combuf_sz - sndp_combuf_used));

    return pmem;
}

#ifdef DEBUG_MIC_DATA
#define CYB_TEMP_BUF_SIZE (1024 * 128)
static uint32_t sndp_temp_buf[CYB_TEMP_BUF_SIZE / 4];
static uint32_t sndp_temp_buf_idx = 0;

static int dump2buffer(uint8_t *buf, uint32_t len)
{
    if (sndp_temp_buf_idx + len < CYB_TEMP_BUF_SIZE) {
        uint8_t *pd = (uint8_t *)sndp_temp_buf + sndp_temp_buf_idx;

        memcpy(pd, buf, len);
        sndp_temp_buf_idx += len;
        return len;
    }
    return 0;
}

static void print_buffer_data(void)
{
    uint32_t i;
    short *p = (short *)sndp_temp_buf;

    TRACE_IMM(0, "########\n short array0[] = {\n");
    for(i = 0; i < sndp_temp_buf_idx / 2; i++) {
        TRACE_IMM(0, "%d,", p[i]);
    }
    TRACE_IMM(0, "};\n\n");
    sndp_temp_buf_idx = 0;
}
#endif /* DEBUG_MIC_DATA */

void bt_key_handle_up_key(enum APP_KEY_EVENT_T event);
void bt_key_handle_down_key(enum APP_KEY_EVENT_T event);
extern void bt_key_handle_func_key(enum APP_KEY_EVENT_T event);

int virtual_key_handle(uint8_t id)
{
    TRACE(2,"%s, id=%d", __func__, id);

    switch (id)
    {
        case 0:
            bes_bt_hfp_enable_siri_voice(TRUE);
            break;
        case 1:
            bes_bt_a2dp_key_handler(AVRCP_KEY_BACKWARD);
            break;
        case 2:
            bes_bt_a2dp_key_handler(AVRCP_KEY_FORWARD);
            break;
        case 3:
            bes_bt_a2dp_key_handler(AVRCP_KEY_VOLUME_DOWN);
            break;
        case 4:
            bes_bt_a2dp_key_handler(AVRCP_KEY_VOLUME_UP);
            break;
        case 5:
            bes_bt_a2dp_key_handler(AVRCP_KEY_PLAY);
            break;
        case 6:
            bes_bt_a2dp_key_handler(AVRCP_KEY_PAUSE);
            break;
        case 7:
        case 8:
            bt_key_handle_func_key(APP_KEY_EVENT_CLICK);
            break;
        default:
            break;
    }

    return 0;
}
#if 0
static int State_M_1 = 0;
void dc_filter_f1(short *in, int len, float left_gain, float right_gain)
{
	int tmp1;
	for (int i = 0; i<len; i+=1)
	{
		State_M_1 = (15 * State_M_1 + in[i]) >> 4;
		tmp1 = in[i];
		tmp1 -= State_M_1;
		in[i] = speech_ssat_int16(tmp1);
	}
}

static int State_M_2[2] = {0,0};
void dc_filter_f2(short *in, int len, float left_gain, float right_gain)
{
	int tmp1;
	for (int i = 0; i<len; i+=1)
	{
		State_M_2[0] = (15 * State_M_2[0] + in[2*i]) >> 4;
		tmp1 = in[2*i];
		tmp1 -= State_M_2[0];
		in[2*i] = speech_ssat_int16(tmp1);
		State_M_2[1] = (15 * State_M_2[1] + in[2*i+1]) >> 4;
		tmp1 = in[2*i+1];
		tmp1 -= State_M_2[1];
		in[2*i+1] = speech_ssat_int16(tmp1);
	}
}
#endif
#ifdef VOICE_DETECTOR_EN
extern unsigned int vad_buf_len;
#endif

osMutexId sndperon_queue_mutex_id = NULL;
osMutexDef(sndperon_queue_mutex);

#define LOCK_SNDP_QUEUE() \
	 osMutexWait(sndperon_queue_mutex_id, osWaitForever);

#define UNLOCK_SNDP_QUEUE() \
	 osMutexRelease(sndperon_queue_mutex_id);

CQueue sndperon_queue;
#if defined(CHIP_BEST2300P)
unsigned char sndperon_queue_buff[1024*20] ;//__attribute__((aligned(4)));
#elif defined(CHIP_BEST2300A)
unsigned char sndperon_queue_buff[1024*36] ;//__attribute__((aligned(4)));
#else
unsigned char sndperon_queue_buff[8*1024] ;//__attribute__((aligned(4)));
unsigned char vad_buf_tmp[8*1024] ;
#endif
unsigned char sndperon_data_temp_buff[1024];// __attribute__((aligned(4)));
#define SNDP_THREAD_SIG_ID (2)
static osThreadId sndperon_thread_tid;
#define SNDP_PROCESS_SIZE 1024
#define SNDP_THREAD_STACK_SIZE (1024*2)
static void sndperon_thread(void const *argument);
osThreadDef(sndperon_thread, osPriorityNormal, 1, SNDP_THREAD_STACK_SIZE, "sndperon");

#ifdef VOICE_DETECTOR_EN
void store_vad_buf_data(void)
{
    uint32_t start_pos = 0;
    uint32_t len = 0;
    struct CODEC_VAD_BUF_INFO_T vad_buf_info;
    app_voice_detector_get_vad_data_info(VOICE_DETECTOR_ID_0, &vad_buf_info);
    if ((vad_buf_info.data_count > vad_buf_info.buf_size)|| (vad_buf_info.addr_count > vad_buf_info.buf_size))
        return;

    if (vad_buf_info.addr_count >= vad_buf_info.data_count) {
        start_pos = vad_buf_info.addr_count - vad_buf_info.data_count;
    } else {
        // In this case (src_size == vad_data_cnt)
        start_pos = vad_buf_info.addr_count + vad_buf_info.buf_size - vad_buf_info.data_count;
    }

    len = MIN(vad_buf_info.buf_size, vad_buf_info.data_count);

#if defined(CHIP_BEST2300)
    if (start_pos + len <= vad_buf_info.buf_size) {
        memcpy((void*)vad_buf_tmp, (void*)(vad_buf_info.base_addr + start_pos), len);	
    } else {
        uint32_t len1, len2;
        len1 = vad_buf_info.buf_size - start_pos;
        len2 = len - len1;
        memcpy((void*)vad_buf_tmp, (void*)(vad_buf_info.base_addr + start_pos), len1);
        memcpy((void*)(vad_buf_tmp + len1), (void*)(vad_buf_info.base_addr), len2)	;
    }

    uint32_t* vad_buf_tmp_int = (uint32_t*)vad_buf_tmp;
    uint16_t* vad_buf_tmp_short = (uint16_t*)vad_buf_tmp;

    for(unsigned int i = 0; i < vad_buf_info.buf_size / 4; i++)
        vad_buf_tmp_short[i] = (uint16_t)(vad_buf_tmp_int[i]>>12);

    EnCQueue(&sndperon_queue, (CQItemType *)(vad_buf_tmp), vad_buf_info.buf_size/2);	
#else
    if (start_pos + len <= vad_buf_info.buf_size) {		
        EnCQueue(&sndperon_queue, (CQItemType *)(vad_buf_info.base_addr + start_pos), len);
    } else {
        uint32_t len1, len2;
        len1 = vad_buf_info.buf_size - start_pos;
        len2 = len - len1;
        EnCQueue(&sndperon_queue, (CQItemType *)(vad_buf_info.base_addr + start_pos), len1);
        EnCQueue(&sndperon_queue, (CQItemType *)(vad_buf_info.base_addr), len2)	;
    }
#endif
}
#endif

static uint32_t sndp_mic_data_come(uint8_t *buf, uint32_t len)
{
    static uint32_t cycle_counter = 0;
    int ret = 0;

    LOCK_SNDP_QUEUE();
#ifdef VOICE_DETECTOR_EN
    if(vad_buf_len > 0)
    {
        TRACE(2,"%s, vad_buf_len:%d", __func__, vad_buf_len);
        store_vad_buf_data();
        vad_buf_len = 0;
    }
#endif
    //soundplus_kws_deal_Aec((short *)buf,(short *)buf,(short *)buf,len/2);
#if 0
    ret = EnCQueue(&sndperon_queue, (CQItemType *)buf, len);

    UNLOCK_SNDP_QUEUE();

    if (ret == CQ_ERR)
    {
        TRACE(2,"###sndperon_queue overflow, want %d bytes, has %d bytes\n", len, AvailableOfCQueue(&sndperon_queue));
    }
    else
    {
        osSignalSet(sndperon_thread_tid, (1 << SNDP_THREAD_SIG_ID));
    }
#else
    ret= soundplus_kws_recognition((short *)buf, len/2);
    if(ret != -1) {
        //TRACE(2,"retcode: %d, %d", retcode, sndp_counter);
        TRACE(1,"retcode: %d", ret);
        virtual_key_handle(ret);
    }
#endif
    //if(cycle_counter % 100 == 0) {
    //    TRACE(1,"cycle_counter: %d", cycle_counter);
    //}
    cycle_counter++;

#ifdef VOICE_DETECTOR_EN
    if(cycle_counter % 300 == 0) {
        ResetCQueue(&sndperon_queue);
        if (flag_aud_capture_start) {
            flag_aud_capture_start = 0;
            app_voice_detector_send_event(VOICE_DETECTOR_ID_0, VOICE_DET_EVT_VAD_START);
        }
    }
#endif

    return len;
}

void sndp_process(uint8_t* ptrBuf, uint32_t len)
{
    static uint32_t sndp_counter = 0;
    short *p16data = (short *)ptrBuf;
    uint32_t sample_len = len / 2;
    uint32_t lock;
    int retcode;

    //dc_filter_f1(p16data, sample_len, 0.0, 0.0);
    for (uint32_t i = 0;i<sample_len;i++)
#if defined(CHIP_BEST2300P)
        p16data[i] = p16data[i];
#else
        p16data[i] = p16data[i];
#endif

    audio_dump_clear_up();
    audio_dump_add_channel_data(0, p16data, sample_len);
    //audio_dump_add_channel_data(1, temp_buf, sample_len);
    audio_dump_run();


    lock = int_lock();
    retcode = soundplus_kws_recognition(p16data, sample_len);
    int_unlock(lock);

    if(sndp_counter % 100 == 0) {
        //TRACE(2,"retcode: %d, %d", retcode, sndp_counter);
        TRACE(1,"retcode: %d", retcode);
    }
    sndp_counter++;
}


static void sndperon_thread(void const *argument)
{
    TRACE(1,"%s : running!!!!!!!!", __func__);
    int len  = 0;

    while (1)
    {
        unsigned char *ptrBuf = sndperon_data_temp_buff;
        len  = 0;

        LOCK_SNDP_QUEUE();
        len = LengthOfCQueue(&sndperon_queue);
        UNLOCK_SNDP_QUEUE();
        if (len >= SNDP_PROCESS_SIZE)
        {
            LOCK_SNDP_QUEUE();
            DeCQueue(&sndperon_queue, ptrBuf, SNDP_PROCESS_SIZE);
            UNLOCK_SNDP_QUEUE();

            sndp_process(ptrBuf,SNDP_PROCESS_SIZE);
        }
        else
        {
            osSignalWait((1 << SNDP_THREAD_SIG_ID), osWaitForever);
        }
    }
}

/*
static uint32_t sndp_speaker_more_data(uint8_t *buf, uint32_t len)
{
    app_bt_stream_copy_track_one_to_two_16bits((int16_t *)buf, sndp_audioloop_play_cache, len/2/2);
    return len;
}
*/

extern "C" void damic_init(void);
extern "C" void damic_deinit (void);
extern void init_amic_dc_bt (void);
extern void ds_fir_init(void);
extern void us_fir_init(void);
extern "C" void app_anc_turnoff_by_sco(void);

static bool open_spk = false;
extern bool start_by_music;

void sndp_mem_init(void)
{
    return;
}

static bool sndpIsRun =  false;
extern uint8_t bt_sco_mode ;
uint8_t stopbeforestrat  = 0;

extern "C" void ResetCQueue(CQueue *Q);
extern "C" bool app_ibrt_if_is_right_side(void);
extern "C" bool app_ibrt_if_unknown_side(void);
extern "C" bool app_ibrt_if_is_left_side(void);

int sndp_start(bool on,void *param)
{
    int err;
    struct AF_STREAM_CONFIG_T stream_cfg;

    TRACE(5,"%s, IsRun:%d on:%d, bt_sco_mode:%d, stopbeforestrat:%d,is_right_side=%d",
            __func__, sndpIsRun, on, bt_sco_mode, stopbeforestrat,app_ibrt_if_is_right_side());
    if (app_ibrt_if_is_left_side())
        return 0;
    if(bt_sco_mode)
        return 0;


    if((stopbeforestrat == 1) && (on == 1)){
        stopbeforestrat = 0;
        return 0;
    }

    if (sndpIsRun == on){
        if((sndpIsRun == 0) && (on == 0))
            stopbeforestrat = 1;
        return 0;
    }


    if (sndpIsRun == on)
        return 0;

    if (on) {
        uint8_t *buff_capture;

        clear_sndp_buffer();

        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_208M);
        // TRACE(1,"sys freq calc: %d Hz", hal_sys_timer_calc_cpu_freq(5, 0));

        if (sndperon_queue_mutex_id == NULL)
        {
            sndperon_queue_mutex_id = osMutexCreate((osMutex(sndperon_queue_mutex)));
            if (sndperon_queue_mutex_id == NULL)
            {
                ASSERT(0, "[%s] ERROR: async_enc_queue_mutex_id fail!", __func__);
            }
        }

        InitCQueue(&sndperon_queue, sizeof(sndperon_queue_buff), sndperon_queue_buff);

        if (sndperon_thread_tid == NULL)
        {
            sndperon_thread_tid = osThreadCreate(osThread(sndperon_thread), NULL);
        }

        err = soundplus_kws_init();
        if (err) {
            TRACE(1,"soundplus_kws_init failed, %d", err);
            return 0;
        }

      //  app_audio_mempool_get_buff(&buff_capture, SNDP_AUDIO_BUFF_SIZE);

        buff_capture = alloc_sndp_buffer(SNDP_AUDIO_BUFF_SIZE);
        if (!buff_capture) {
            TRACE(0,"alloc capture buff failed");
            return 0;
        }
        TRACE(2,"alloc capture buff %d B at %x done",
                SNDP_AUDIO_BUFF_SIZE, (uint32_t)buff_capture);

        audio_dump_init(SNDP_AUDIO_BUFF_SIZE / 2 / 2, sizeof(short), 1);
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits        = AUD_BITS_16;
        stream_cfg.vol = 16;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path     = AUD_INPUT_PATH_VADMIC;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
        stream_cfg.handler     = sndp_mic_data_come;
        stream_cfg.data_ptr    = BT_AUDIO_CACHE_2_UNCACHE(buff_capture);
        stream_cfg.data_size   = SNDP_AUDIO_BUFF_SIZE;

#ifdef VOICE_DETECTOR_EN
        app_voice_detector_init();
        app_voice_detector_open(VOICE_DETECTOR_ID_0, AUD_VAD_TYPE_MIX);
        app_voice_detector_setup_stream(VOICE_DETECTOR_ID_0,
            AUD_STREAM_CAPTURE, &stream_cfg);
        app_voice_detector_setup_callback(VOICE_DETECTOR_ID_0,
            VOICE_DET_CB_RUN_DONE,voice_detector_cb_run_done, NULL);
#endif
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);

#ifdef VOICE_DETECTOR_EN
        TRACE(0,"voice detector on");
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        app_voice_detector_send_event(VOICE_DETECTOR_ID_0, VOICE_DET_EVT_VAD_START);
#else
        if(!start_by_music) {
            TRACE(0,"audio capture on");
            af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        }
#endif /* VOICE_DETECTOR_EN */

#ifdef __DAMIC__
        damic_init();
#endif
    } else {
        osMutexRelease(sndperon_queue_mutex_id);
        ResetCQueue(&sndperon_queue);
 #ifdef VOICE_DETECTOR_EN
        app_voice_detector_close(VOICE_DETECTOR_ID_0);
        TRACE(0,"voice detector off");
#else
         af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
         af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
         TRACE(0,"audio capture off");
#endif

#ifdef __DAMIC__
        damic_deinit();
#endif
        soundplus_kws_deinit();
        clear_sndp_buffer();
        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_32K);
    }
    sndpIsRun=on;
    return 0;
}

int sndp_start_stream(bool on,void *param)
{
    // af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    if(on){
        if(start_by_music)
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    }
    return 0;
}

extern bool app_media_player_on;

int sndp_status_change(bool on,void *param)
{
    static bool sndp_on = false;

    if(amgr_is_bluetooth_sco_on()||is_a2dp_mode()||app_media_player_on)
    {
        sndp_start(false,NULL);
        sndp_on = false;
        return 0;
    }
    sndp_on = !sndp_on;

    open_spk = true;
    sndp_start(sndp_on,NULL);
    return 0;
}

#include "app_thirdparty.h"

THIRDPARTY_HANDLER_TAB(SNDP_NAME)
{
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_START},(APP_THIRDPARTY_HANDLE_CB_T)sndp_start,true,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_STOP},(APP_THIRDPARTY_HANDLE_CB_T)sndp_start,false,NULL},
    //{{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_START2MIC},(APP_THIRDPARTY_HANDLE_CB_T)sndp_start2mic,true,NULL},
    //{{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_STOP2MIC},(APP_THIRDPARTY_HANDLE_CB_T)sndp_start2mic,false,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_START2MIC},(APP_THIRDPARTY_HANDLE_CB_T)sndp_start,true,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_STOP2MIC},(APP_THIRDPARTY_HANDLE_CB_T)sndp_start,false,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_OTHER_EVENT},(APP_THIRDPARTY_HANDLE_CB_T)sndp_start_stream,true,NULL},
};
THIRDPARTY_HANDLER_TAB_SIZE(SNDP_NAME)

#else
#include "app_thirdparty.h"

THIRDPARTY_HANDLER_TAB(DEMO_LIB_NAME)
{
    {{THIRDPARTY_FUNC_DEMO,THIRDPARTY_ID_DEMO,THIRDPARTY_START},(APP_THIRDPARTY_HANDLE_CB_T)NULL,true,NULL},
    {{THIRDPARTY_FUNC_DEMO,THIRDPARTY_ID_DEMO,THIRDPARTY_STOP},(APP_THIRDPARTY_HANDLE_CB_T)NULL,true,NULL},
    {{THIRDPARTY_FUNC_DEMO,THIRDPARTY_ID_DEMO,THIRDPARTY_INIT},(APP_THIRDPARTY_HANDLE_CB_T)NULL,true,NULL},
};

THIRDPARTY_HANDLER_TAB_SIZE(DEMO_LIB_NAME)

#endif

