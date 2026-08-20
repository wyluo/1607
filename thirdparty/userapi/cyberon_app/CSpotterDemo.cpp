#ifdef __CYBERON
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


//for cyberon
#include "CSpotterDemo.h"
#include "CSpotterSDKApi.h"
#include "speech_ssat.h"

//#include "LVADApi.h"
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
//#define Y100_MIC34_LOOP_TEST
//#define __mic_34_use_two

extern void init_amic_dc_bt(void);
extern void dual_mic_compose_one_channel(uint8_t *buf, uint32_t len);

#define SAMPLERATE_16000
//#define SAMPLERATE_8000
#define instruction_command 2
#define vad_command 1


#ifdef SAMPLERATE_16000
#define CSPOTTER_CQ_SIZE (1024*20)
CQueue cspotter_queue;

#if 0 //def Y100_MIC34_LOOP_TEST
#define CSPOTTER_AUDIO_BUFF_SIZE    (160*2*3) //dual mic
#define CSPOTTER_CQ_SIZE (1024*2)
CQueue cspotter_queue;
#else
#define CSPOTTER_AUDIO_BUFF_SIZE    (256*2*2*2)
#define CSPOTTER_AUDIO_BUFF_14P7K_SIZE    (147*2*2*2)
#endif

#elif SAMPLERATE_8000
#define CSPOTTER_AUDIO_BUFF_SIZE    (256*2)
#endif
//--------------------------------------------------
//#define CSPOTTER_AUDIO_BUFF_SIZE      (160*2*2)
#define BT_AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))

#define cyb_combuf_sz (1024*20)
static uint32_t cyb_combuf[cyb_combuf_sz/4];
static uint32_t cyb_combuf_used = 0;

#ifdef Y100_MIC34_LOOP_TEST
static uint32_t cyb_loopback_test_buff[CSPOTTER_CQ_SIZE / 4];
static uint32_t cyb_loopback_speaaker_buff[CSPOTTER_AUDIO_BUFF_SIZE   / 4];
#endif

#if 1
//cyberon
extern unsigned char __g_cybase_start[];
extern unsigned char __g_cygroup_start[];
#define BASE_MODEL_DATA (__g_cybase_start)
#define COMMAND_MODEL_DATA  (__g_cygroup_start)
extern unsigned char __g_cybase_start2[];
extern unsigned char __g_cygroup_start2[];
#define BASE_MODEL_DATA2 (__g_cybase_start2)
#define COMMAND_MODEL_DATA2  (__g_cygroup_start2)
#else
#define BASE_MODEL_DATA (g_lpdwCYBase)
#define COMMAND_MODEL_DATA  (g_lpdwGroup_1)
#endif

HANDLE hCSpotter = NULL;

extern unsigned long vad_store_buf[2048];
extern unsigned long vad_store_buf_len;

//static int16_t *cspotter_audioloop_play_cache = NULL;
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

static void clear_cyb_buffer(void)
{
    cyb_combuf_used = 0;
    memset(cyb_combuf,0x0,cyb_combuf_sz);
}

static uint8_t *alloc_cyb_buffer(uint32_t size)
{
    uint8_t *pmem = NULL;

    if (cyb_combuf_sz < cyb_combuf_used) {
        TRACE(3,"%s, buff used up, sz:%d, used:%d", __func__,
            cyb_combuf_sz, cyb_combuf_used);
        return pmem;
    }
    if (size > (cyb_combuf_sz - cyb_combuf_used)) {
        TRACE(2,"%s, size too large %d", __func__, size);
        return pmem;
    }

    pmem = (uint8_t *)cyb_combuf + cyb_combuf_used;
    cyb_combuf_used += size;

    TRACE(3,"alloc buff %d B at %x done, available %d B",
        size, (uint32_t)pmem, (cyb_combuf_sz - cyb_combuf_used));

    return pmem;
}

#ifdef DEBUG_MIC_DATA
#define CYB_TEMP_BUF_SIZE (1024 * 128)
static uint32_t cyb_temp_buf[CYB_TEMP_BUF_SIZE / 4];
static uint32_t cyb_temp_buf_idx = 0;

static int dump2buffer(uint8_t *buf, uint32_t len)
{
    if (cyb_temp_buf_idx + len < CYB_TEMP_BUF_SIZE) {
        uint8_t *pd = (uint8_t *)cyb_temp_buf + cyb_temp_buf_idx;

        memcpy(pd, buf, len);
        cyb_temp_buf_idx += len;
        return len;
    }
    return 0;
}

static void print_buffer_data(void)
{
    uint32_t i;
    short *p = (short *)cyb_temp_buf;

    TRACE_IMM(0, "########\n short array0[] = {\n");
    for(i = 0; i < cyb_temp_buf_idx / 2; i++) {
        TRACE_IMM(0, "%d,", p[i]);
    }
    TRACE_IMM(0, "};\n\n");
    cyb_temp_buf_idx = 0;
}
#endif /* DEBUG_MIC_DATA */

static int CSpotterInit(int command_type)
{
#define TIMES (1000)
    int i, err;
    int state_size, mem_size;
    uint8_t *state_buffer, *mem_pool;
    static bool init_stat_buff_once = false;

    TRACE(1,"%s",__func__);

   if(command_type == 1)
   	{
     state_size = CSpotter_GetStateSize((BYTE*)COMMAND_MODEL_DATA);
   	}
   else
   	{
   	state_size = CSpotter_GetStateSize((BYTE*)COMMAND_MODEL_DATA2);
   	}
    TRACE(2,"%s, state_size=%d",__func__, state_size);

    //app_audio_mempool_get_buff (&state_buffer, state_size);
    state_buffer = alloc_cyb_buffer(state_size);
    if (!state_buffer) {
        TRACE(0,"alloc state buff failed");
        err = -1;
        goto fail;
    }

    if(!init_stat_buff_once) {
        init_stat_buff_once = true;
        for (i = 0; i < state_size; i++)
            state_buffer[i] = 0;
    }
    if(command_type == 1)
    {
    mem_size = CSpotter_GetMemoryUsage_Sep((BYTE*)BASE_MODEL_DATA, (BYTE*)COMMAND_MODEL_DATA, TIMES);
    }
	else
	{
	mem_size = CSpotter_GetMemoryUsage_Sep((BYTE*)BASE_MODEL_DATA2, (BYTE*)COMMAND_MODEL_DATA2, TIMES);
	}
    TRACE(1,"mem_size=%d",mem_size);

    //app_audio_mempool_get_buff (&mem_pool, mem_size);
    mem_pool = alloc_cyb_buffer(mem_size);
    if (!mem_pool) {
        TRACE(0,"alloc mem pool failed");
        err = -2;
        goto fail;
    }
    if(command_type==1)
    hCSpotter = CSpotter_Init_Sep((BYTE*)BASE_MODEL_DATA, (BYTE*)COMMAND_MODEL_DATA,
            TIMES, mem_pool, mem_size, state_buffer, state_size, &err);
	else
	hCSpotter = CSpotter_Init_Sep((BYTE*)BASE_MODEL_DATA2, (BYTE*)COMMAND_MODEL_DATA2,
            TIMES, mem_pool, mem_size, state_buffer, state_size, &err);
    if (!hCSpotter) {
        TRACE(1,"CSpotter Init fail! err : %d\n", err);
        err = -3;
        goto fail;
    }

#ifdef VOICE_DETECTOR_EN
    if(command_type==1)
    {
        CSpotter_SetWordOptionBeginState(hCSpotter, 0, 0, 6);
    }
#endif
    return 0;

fail:
    return err;
}

static void CSpotterReset()
{
    if (hCSpotter == NULL)
        TRACE(0,"CSpotter Start fail! hCSpotter = NULL");
    CSpotter_Reset(hCSpotter);
}

static int CSpotterAddSample(SHORT* buf, INT len)
{
    return CSpotter_AddSample(hCSpotter, buf, len);
//  return CSpotter_AddSample_14p7K(hCSpotter, buf, len);
}


/*
static int CSpotterIsVoiceActive()
{
    return CSpotter_IsVoiceActive(hCSpotter);
}
*/

static int CSpotterGetResult()
{
    return CSpotter_GetResult(hCSpotter);
}

static int CSpotterRelease()
{
    return CSpotter_Release(hCSpotter);
}

void bt_key_handle_up_key(enum APP_KEY_EVENT_T event);
void bt_key_handle_down_key(enum APP_KEY_EVENT_T event);

int virtual_key_handle(uint8_t id)
{
    TRACE(2,"%s, id=%d", __func__, id);

    switch (id)
    {
        case 0:
            bes_bt_a2dp_key_handler(AVRCP_KEY_PLAY);
            break;
        case 1:
            bes_bt_a2dp_key_handler(AVRCP_KEY_PAUSE);
            break;
        case 2:
            bt_key_handle_up_key(APP_KEY_EVENT_UP);
            //bes_bt_a2dp_key_handler(AVRCP_KEY_VOLUME_UP);
            break;
        case 3:
            bt_key_handle_down_key(APP_KEY_EVENT_UP);
            //bes_bt_a2dp_key_handler(AVRCP_KEY_VOLUME_DOWN);
            break;
        default:
            break;
    }

    return 0;
}


#ifdef Y100_MIC34_LOOP_TEST

#if 0
#define LOOP_TEST_LOG TRACE
#else
#define LOOP_TEST_LOG(...) do{}while(0)
#endif

#define ADDA_PLAYBACK_CHAN    2
#define ADDA_CAPTURE_CHAN     2

struct aud_chan_data {
    uint32_t pos;
    uint32_t size;
    uint8_t  *buf;
    uint32_t (*handler)(uint8_t *buf, uint32_t len);
};

struct aud_stream_data {
    struct aud_chan_data capture;
    struct aud_chan_data playback;
};

#define INIT_AUD_STREAM_BUF(_size, _buf, _handler) \
    { \
        .pos = 0, \
        .size = _size, \
        .buf  = _buf, \
        .handler = _handler, \
    }

static uint32_t mic_stream_handler(uint8_t *buf, uint32_t len);
static uint32_t spk_stream_handler(uint8_t *buf, uint32_t len);

static struct aud_stream_data audstream_data = {
    .capture  = INIT_AUD_STREAM_BUF(CSPOTTER_CQ_SIZE , (uint8_t *)cyb_loopback_test_buff, \
                mic_stream_handler),
    .playback = INIT_AUD_STREAM_BUF(CSPOTTER_AUDIO_BUFF_SIZE, (uint8_t *)cyb_loopback_speaaker_buff, \
                spk_stream_handler),
};

static void audstream_setup_buffer(AUD_STREAM_T id, uint8_t *buf, uint32_t size)
{
    if (id == AUD_STREAM_CAPTURE) {
        audstream_data.capture.buf = buf;
        audstream_data.capture.size = size;
        audstream_data.capture.pos = 0;
    } else if (id == AUD_STREAM_PLAYBACK) {
        audstream_data.playback.buf = buf;
        audstream_data.playback.size = size;
        audstream_data.playback.pos = 0;
    }
}

static uint32_t spk_stream_handler(uint8_t *buf, uint32_t len)
{
    uint32_t cur_time;
    int16_t *src;
    int16_t *dst;
    int16_t *src_end;
    int16_t *dst_end;
    uint32_t avail;
    struct aud_stream_data *ps = &audstream_data;

    cur_time = hal_sys_timer_get();

    if (ps->capture.pos >= ps->playback.pos) {
        avail = ps->capture.pos - ps->playback.pos;
    } else {
        avail = ps->capture.size + ps->capture.pos - ps->playback.pos;
    }

    if (avail * ADDA_PLAYBACK_CHAN / ADDA_CAPTURE_CHAN >= len) {
        src = (int16_t *)(ps->capture.buf + ps->playback.pos);
        src_end = (int16_t *)(ps->capture.buf + ps->capture.size);
        dst = (int16_t *)(buf);
        dst_end = (int16_t *)(buf + len);

        while (dst < dst_end) {
            *dst++ = *src++;
            if (src == src_end) {
                src = (int16_t *)(ps->capture.buf);
            }
#if (ADDA_PLAYBACK_CHAN == 2) && (ADDA_CAPTURE_CHAN == 1)
            *dst = *(dst - 1);
            dst++;
#endif
        }

        ps->playback.pos = (uint32_t)src - (uint32_t)(ps->capture.buf);
    } else {
        memset(buf, 0, len);
    }

    cur_time = hal_sys_timer_get() - cur_time;

    LOOP_TEST_LOG("[%X] playback: len=% 4u cap-pos=% 4u ply-pos=% 4u avail=% 4u",
        cur_time, len, ps->capture.pos, ps->playback.pos, avail);
    return 0;
}

static uint32_t mic_stream_handler(uint8_t *buf, uint32_t len)
{
    uint32_t cur_time;
    struct aud_stream_data *pstream = &audstream_data;

    cur_time = hal_sys_timer_get();

    pstream->capture.pos += len;
    if (pstream->capture.pos >= pstream->capture.size) {
        pstream->capture.pos = 0;
    }

    cur_time = hal_sys_timer_get() - cur_time;

    LOOP_TEST_LOG("[%X] capture : len=% 4u cap-pos=% 4u ply-pos=% 4u",
        cur_time, len, pstream->capture.pos, pstream->playback.pos);
    return 0;
}
#endif /* Y100_MIC34_LOOP_TEST */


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

#ifdef VOICE_DETECTOR_EN
extern unsigned int vad_buf_len;
#endif

osMutexId cyberon_queue_mutex_id = NULL;
osMutexDef(cyberon_queue_mutex);

#define LOCK_CYBERON_QUEUE() \
	 osMutexWait(cyberon_queue_mutex_id, osWaitForever);

#define UNLOCK_CYBERON_QUEUE() \
	 osMutexRelease(cyberon_queue_mutex_id);

CQueue cyberon_queue;
#if defined(CHIP_BEST2300P)
unsigned char cyberon_queue_buff[1024*20] ;//__attribute__((aligned(4)));
#elif defined(CHIP_BEST2300A)
unsigned char cyberon_queue_buff[1024*36] ;//__attribute__((aligned(4)));
#else
unsigned char cyberon_queue_buff[8*1024] ;//__attribute__((aligned(4)));
unsigned char vad_buf_tmp[8*1024] ;
#endif
unsigned char cyberon_data_temp_buff[1024];// __attribute__((aligned(4)));
#define CYBERON_THREAD_SIG_ID (2)
static osThreadId cyberon_thread_tid;
#define CYBERON_PROCESS_SIZE 1024
#define CYBERON_THREAD_STACK_SIZE (1024*2)
static void cyberon_thread(void const *argument);
osThreadDef(cyberon_thread, osPriorityNormal, 1, CYBERON_THREAD_STACK_SIZE, "cyberon");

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

    EnCQueue(&cyberon_queue, (CQItemType *)(vad_buf_tmp), vad_buf_info.buf_size/2);	
#else
    if (start_pos + len <= vad_buf_info.buf_size) {		
        EnCQueue(&cyberon_queue, (CQItemType *)(vad_buf_info.base_addr + start_pos), len);
    } else {
        uint32_t len1, len2;
        len1 = vad_buf_info.buf_size - start_pos;
        len2 = len - len1;
        EnCQueue(&cyberon_queue, (CQItemType *)(vad_buf_info.base_addr + start_pos), len1);
        EnCQueue(&cyberon_queue, (CQItemType *)(vad_buf_info.base_addr), len2)	;
    }
#endif
}
#endif

static uint32_t CSpotter_mic_data_come(uint8_t *buf, uint32_t len)
{
    static uint32_t cycle_counter = 0;
    int ret = 0;

    LOCK_CYBERON_QUEUE();
#ifdef VOICE_DETECTOR_EN
    if(vad_buf_len > 0)
    {
        TRACE(2,"%s, vad_buf_len:%d", __func__, vad_buf_len);
        store_vad_buf_data();
        vad_buf_len = 0;
    }
#endif
    ret = EnCQueue(&cyberon_queue, (CQItemType *)buf, len);

    UNLOCK_CYBERON_QUEUE();

    if (ret == CQ_ERR)
    {
        TRACE(2,"###cyberon_queue overflow, want %d bytes, has %d bytes\n", len, AvailableOfCQueue(&cyberon_queue));
    }
    else
    {
        osSignalSet(cyberon_thread_tid, (1 << CYBERON_THREAD_SIG_ID));
    }

    //if(cycle_counter % 100 == 0) {
    //    TRACE(1,"cycle_counter: %d", cycle_counter);
    //}
    cycle_counter++;

#ifdef VOICE_DETECTOR_EN
    if(cycle_counter % 300 == 0) {
        ResetCQueue(&cyberon_queue);
        if (flag_aud_capture_start) {
            flag_aud_capture_start = 0;
            app_voice_detector_send_event(VOICE_DETECTOR_ID_0, VOICE_DET_EVT_VAD_START);
        }
    }
#endif

    return len;
}

void CSpotter_process(uint8_t* ptrBuf, uint32_t len)
{
    static uint32_t cspotter_counter = 0;
    short *p16data = (short *)ptrBuf;
    uint32_t sample_len = len / 2;
    uint32_t lock;
    int retcode;

    dc_filter_f1(p16data, sample_len, 0.0, 0.0);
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
    retcode = CSpotterAddSample(p16data, sample_len);
    int_unlock(lock);

    if (retcode == CSPOTTER_SUCCESS) {
        int id, score;

        id = CSpotterGetResult();
        TRACE(1,"##### CSpotterGetResult return ID : %d\n", id);

        score = CSpotter_GetResultScore(hCSpotter);
        TRACE(1,"CSpotter_GetResultScore return Score: %d", score);

        CSpotterReset();

        //virtual_key_handle(id);
    }

    if(cspotter_counter % 100 == 0) {
        //TRACE(2,"retcode: %d, %d", retcode, cspotter_counter);
        TRACE(1,"retcode: %d", retcode);
    }
    cspotter_counter++;
}


static void cyberon_thread(void const *argument)
{
    TRACE(1,"%s : running!!!!!!!!", __func__);
    int len  = 0;

    while (1)
    {
        unsigned char *ptrBuf = cyberon_data_temp_buff;
        len  = 0;

        LOCK_CYBERON_QUEUE();
        len = LengthOfCQueue(&cyberon_queue);
        UNLOCK_CYBERON_QUEUE();
        if (len >= CYBERON_PROCESS_SIZE)
        {
            LOCK_CYBERON_QUEUE();
            DeCQueue(&cyberon_queue, ptrBuf, CYBERON_PROCESS_SIZE);
            UNLOCK_CYBERON_QUEUE();

            CSpotter_process(ptrBuf,CYBERON_PROCESS_SIZE);
        }
        else
        {
            osSignalWait((1 << CYBERON_THREAD_SIG_ID), osWaitForever);
        }
    }
}

static uint32_t CSpotter_2mic_data_come(uint8_t *buf, uint32_t len)
{
    short *p16data = (short *)buf;
    uint32_t sample_len = len / 2;
    static uint32_t cycle_counter = 0;
    uint32_t lock;
    int retcode;

	//short temp_buf1[256];

    dc_filter_f2(p16data, sample_len/2, 0.0, 0.0);
    audio_dump_clear_up();

#if defined(SPEECH_CS_2MIC_NS4)
    audio_dump_add_channel_data_from_multi_channels(0, p16data, sample_len/2, 2, 0);
    // audio_dump_add_channel_data_from_multi_channels(1, p16data, sample_len/2, 2, 1);

    sensormic_denoise_process(speech_cs_2mic_ns4_st, p16data, sample_len, p16data);
    // Channel num: two-->one
    sample_len >>= 1;
    for (uint32_t i = 0;i<sample_len;i++)
        p16data[i] = p16data[i]*4;
	  //TRACE(1,"%s, cspotter2mic\n",__func__);
    audio_dump_add_channel_data(1, p16data, sample_len);
#else
    for (uint32_t i = 0;i<sample_len/2;i++)
    {
 		    p16data[i] = p16data[2*i];
    }
    sample_len >>= 1;
#endif
    audio_dump_run();
#if defined(SPEECH_CS_VAD)
    if(VAD_process_run(speech_cs_vad_st, p16data) == 1)
        TRACE(0,"Voice Activity Detected!!!!!!!!!!!!!!");
    else
        TRACE(0,"Sleeping!!!!!!!!!!!!!!!!!!!!!");
#endif
    lock = int_lock();
#ifdef DEBUG_MIC_DATA
    if (!dump2buffer(buf, len)) {
        print_buffer_data();
    }
#endif
    retcode = CSpotterAddSample(p16data, sample_len);
    int_unlock(lock);

    if (retcode == CSPOTTER_SUCCESS) {
        int id, score;

        id = CSpotterGetResult();
        TRACE(1,"##### CSpotterGetResult return ID : %d\n", id);

        score = CSpotter_GetResultScore(hCSpotter);
        TRACE(1,"CSpotter_GetResultScore return Score: %d", score);

        CSpotterReset();

        virtual_key_handle(id);
    }

    if(cycle_counter % 100 == 0) {
        TRACE(1,"retcode: %d", retcode);
    }
    cycle_counter++;
    return len;
}



#ifdef Y100_MIC34_LOOP_TEST
uint32_t CSpotter_spk_data_out(uint8_t *buf, uint32_t len)
{
#if 0
    uint32_t cur_time;

    cur_time = hal_sys_timer_get();

    if(CQ_ERR == DeCQueue(&cspotter_queue,buf,len/2))
    {
        int ql = LengthOfCQueue(&cspotter_queue);

        memset(buf,0x0,len);
        TRACE(2,"[%x], DeCQueue fail, data is not enough, ql=%d", ql);
    }
    else
    {
        //1 -->2 chanel
        uint32_t sample_len = len/2/2;
        short *p16data = (short *)buf;

        for(uint32_t cnt = sample_len; cnt > 0; )
        {
            *(p16data + cnt*2-1) = *(p16data + cnt - 1);
            *(p16data + cnt*2-2) = *(p16data + cnt - 1);
            cnt = cnt -1;
        }

#ifdef __16k_to_48k__
        int *p32data = (int*)buf;
        int sample_num= (int)len/4;
        for(int i = sample_num ; i > 0; )
        {
            *(p32data+(i-1)) =*(p32data+(i-1)/3);
            *(p32data+(i-2)) =*(p32data+(i-1)/3);
            *(p32data+(i-3)) =*(p32data+(i-1)/3);
            i = i-3;
        }
#endif
        TRACE(3,"[%x] playback: buf=%x, len=%d", cur_time, (uint32_t)buf, len);
        //  DUMP16("%04x ",buf,4);
    }
    return len;
#else
    return audstream_data.playback.handler(buf, len);
#endif
}
#endif

/*
static uint32_t CSpotter_speaker_more_data(uint8_t *buf, uint32_t len)
{
    app_bt_stream_copy_track_one_to_two_16bits((int16_t *)buf, cspotter_audioloop_play_cache, len/2/2);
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

void cspotter_mem_init(void)
{
    return;
}

static bool cspotterIsRun =  false;
extern uint8_t bt_sco_mode ;
uint8_t stopbeforestrat  = 0;

extern "C" void ResetCQueue(CQueue *Q);

int cspotter_start(bool on,void *param)
{
    int err;
    struct AF_STREAM_CONFIG_T stream_cfg;

    TRACE(5,"%s, IsRun:%d on:%d, bt_sco_mode:%d, stopbeforestrat:%d",
            __func__, cspotterIsRun, on, bt_sco_mode, stopbeforestrat);

    if(bt_sco_mode)
        return 0;


    if((stopbeforestrat == 1) && (on == 1)){
        stopbeforestrat = 0;
        return 0;
    }

    if (cspotterIsRun == on){
        if((cspotterIsRun == 0) && (on == 0))
            stopbeforestrat = 1;
        return 0;
    }


    if (cspotterIsRun == on)
        return 0;

    if (on) {
        uint8_t *buff_capture;

        clear_cyb_buffer();

        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_26M);
        // TRACE(1,"sys freq calc: %d Hz", hal_sys_timer_calc_cpu_freq(5, 0));

        if (cyberon_queue_mutex_id == NULL)
        {
            cyberon_queue_mutex_id = osMutexCreate((osMutex(cyberon_queue_mutex)));
            if (cyberon_queue_mutex_id == NULL)
            {
                ASSERT(0, "[%s] ERROR: async_enc_queue_mutex_id fail!", __func__);
            }
        }

        InitCQueue(&cyberon_queue, sizeof(cyberon_queue_buff), cyberon_queue_buff);

        if (cyberon_thread_tid == NULL)
        {
            cyberon_thread_tid = osThreadCreate(osThread(cyberon_thread), NULL);
        }

        err = CSpotterInit(vad_command);
        if (err) {
            TRACE(1,"CspotterInit failed, %d", err);
            return 0;
        }
        CSpotterReset();

      //  app_audio_mempool_get_buff(&buff_capture, CSPOTTER_AUDIO_BUFF_SIZE);

        buff_capture = alloc_cyb_buffer(CSPOTTER_AUDIO_BUFF_SIZE);
        if (!buff_capture) {
            TRACE(0,"alloc capture buff failed");
            return 0;
        }
        TRACE(2,"alloc capture buff %d B at %x done",
                CSPOTTER_AUDIO_BUFF_SIZE, (uint32_t)buff_capture);

        audio_dump_init(CSPOTTER_AUDIO_BUFF_SIZE / 2 / 2, sizeof(short), 1);
#ifdef Y100_MIC34_LOOP_TEST
        audstream_setup_buffer(AUD_STREAM_CAPTURE, buff_capture, CSPOTTER_AUDIO_BUFF_SIZE);
#endif
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits        = AUD_BITS_16;
        stream_cfg.vol = 16;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path     = AUD_INPUT_PATH_VADMIC;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
        stream_cfg.handler     = CSpotter_mic_data_come;
        stream_cfg.data_ptr    = BT_AUDIO_CACHE_2_UNCACHE(buff_capture);
        stream_cfg.data_size   = CSPOTTER_AUDIO_BUFF_SIZE;

#ifdef VOICE_DETECTOR_EN
        app_voice_detector_init();
        app_voice_detector_open(VOICE_DETECTOR_ID_0, AUD_VAD_TYPE_MIX);
        app_voice_detector_setup_stream(VOICE_DETECTOR_ID_0,
            AUD_STREAM_CAPTURE, &stream_cfg);
        app_voice_detector_setup_callback(VOICE_DETECTOR_ID_0,
            VOICE_DET_CB_RUN_DONE,voice_detector_cb_run_done, NULL);
#endif
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);

#ifdef Y100_MIC34_LOOP_TEST
        memset(cyb_loopback_speaaker_buff, 0, sizeof(cyb_loopback_speaaker_buff));

        uint32_t size = sizeof(cyb_loopback_test_buff);
        uint8_t *pbuf = (uint8_t *)cyb_loopback_test_buff;

        memset(pbuf,0, size);
        InitCQueue(&cspotter_queue, size,pbuf);
        TRACE(2,"CQueue: buf=%x, size=%d",(uint32_t)pbuf, size);

        audstream_setup_buffer(AUD_STREAM_PLAYBACK, pbuf, size);

        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits        = AUD_BITS_16;
        stream_cfg.vol         = 16;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
        stream_cfg.data_ptr    = BT_AUDIO_CACHE_2_UNCACHE(cyb_loopback_speaaker_buff);
        stream_cfg.data_size   = CSPOTTER_AUDIO_BUFF_SIZE;
        stream_cfg.handler     = CSpotter_spk_data_out;

        err = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
        if (err) {
            af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
        }
        err = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        TRACE(0,"audio playback on");
#endif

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
        osMutexRelease(cyberon_queue_mutex_id);
        ResetCQueue(&cyberon_queue);
 #ifdef VOICE_DETECTOR_EN
        app_voice_detector_close(VOICE_DETECTOR_ID_0);
        TRACE(0,"voice detector off");
#else
         af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
         af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
         TRACE(0,"audio capture off");
#endif
#ifdef Y100_MIC34_LOOP_TEST
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        TRACE(0,"audio playback off");
#endif

#ifdef __DAMIC__
        damic_deinit();
#endif
        CSpotterRelease();
        clear_cyb_buffer();
        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_32K);
    }
    cspotterIsRun=on;
    return 0;
}
int cspotter_start2mic(bool on,void *param)
{
    int err;
    struct AF_STREAM_CONFIG_T stream_cfg;

    TRACE(4,"%s, IsRun:%d on:%d, bt_sco_mode:%d",
            __func__, cspotterIsRun, on, bt_sco_mode);

    if(bt_sco_mode)
        return 0;

    if (cspotterIsRun == on)
        return 0;

    if (on) {
        uint8_t *buff_capture;

        clear_cyb_buffer();

        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_26M);
        // TRACE(1,"sys freq calc: %d Hz", hal_sys_timer_calc_cpu_freq(5, 0));

        err = CSpotterInit(instruction_command);
        if (err) {
            TRACE(1,"CspotterInit failed, %d", err);
            return 0;
        }
        CSpotterReset();

      //  app_audio_mempool_get_buff(&buff_capture, CSPOTTER_AUDIO_BUFF_SIZE);

        buff_capture = alloc_cyb_buffer(CSPOTTER_AUDIO_BUFF_SIZE);
        if (!buff_capture) {
            TRACE(0,"alloc capture buff failed");
            return 0;
        }
        TRACE(2,"alloc capture buff %d B at %x done",
                CSPOTTER_AUDIO_BUFF_SIZE, (uint32_t)buff_capture);

        audio_dump_init(256, sizeof(short),2);
#ifdef Y100_MIC34_LOOP_TEST
        audstream_setup_buffer(AUD_STREAM_CAPTURE, buff_capture, CSPOTTER_AUDIO_BUFF_SIZE);
#endif
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits        = AUD_BITS_16;
        stream_cfg.vol = 16;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path     = AUD_INPUT_PATH_ASRMIC;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.handler     = CSpotter_2mic_data_come;
        stream_cfg.data_ptr    = BT_AUDIO_CACHE_2_UNCACHE(buff_capture);
        stream_cfg.data_size   = CSPOTTER_AUDIO_BUFF_SIZE;
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);

#if defined(SPEECH_CS_2MIC_NS4)
		uint8_t *speech_buf = NULL;
        int speech_buf_size = 1024 * 30;
	    syspool_get_buff(&speech_buf, speech_buf_size);
		speech_heap_init(speech_buf, speech_buf_size);
		speech_cs_2mic_ns4_st = sensormic_denoise_create(stream_cfg.sample_rate, 64, &cs_2mic_ns4);
#endif
#if defined(SPEECH_CS_VAD)
        speech_cs_vad_st = VAD_process_state_init(stream_cfg.sample_rate, 64, &cs_vad);
#endif
        if(!start_by_music) {
            TRACE(0,"audio capture on");
            af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        }
#ifdef __DAMIC__
        damic_init();
#endif
    } else {
         af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
         af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
         TRACE(0,"audio capture off");
#if defined(SPEECH_CS_2MIC_NS4)
	     sensormic_denoise_destroy(speech_cs_2mic_ns4_st);
#endif
#if defined(SPEECH_CS_VAD)
         VAD_destroy(speech_cs_vad_st);
#endif

#ifdef __DAMIC__
        damic_deinit();
#endif
        CSpotterRelease();
        clear_cyb_buffer();
        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_32K);
    }
    cspotterIsRun=on;
    return 0;
}



int cspotter_start_stream(bool on,void *param)
{
    // af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    if(on){
        if(start_by_music)
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    }
   //  CSpotterReset();
    //  damic_init();
    return 0;
}

extern bool app_media_player_on;

int cspotter_status_change(bool on,void *param)
{
    static bool cspotter_on = false;

    if(amgr_is_bluetooth_sco_on()||is_a2dp_mode()||app_media_player_on)
    {
        cspotter_start(false,NULL);
        cspotter_on = false;
        return 0;
    }
    cspotter_on = !cspotter_on;

    open_spk = true;
    cspotter_start(cspotter_on,NULL);
    return 0;
}

#include "app_thirdparty.h"

THIRDPARTY_HANDLER_TAB(CYBERON_LIB_NAME)
{
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_START},(APP_THIRDPARTY_HANDLE_CB_T)cspotter_start,true,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_STOP},(APP_THIRDPARTY_HANDLE_CB_T)cspotter_start,false,NULL},
    //{{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_START2MIC},(APP_THIRDPARTY_HANDLE_CB_T)cspotter_start2mic,true,NULL},
    //{{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_STOP2MIC},(APP_THIRDPARTY_HANDLE_CB_T)cspotter_start2mic,false,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_START2MIC},(APP_THIRDPARTY_HANDLE_CB_T)cspotter_start,true,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_STOP2MIC},(APP_THIRDPARTY_HANDLE_CB_T)cspotter_start,false,NULL},
    {{THIRDPARTY_FUNC_NO1,THIRDPARTY_ID_DEMO,THIRDPARTY_OTHER_EVENT},(APP_THIRDPARTY_HANDLE_CB_T)cspotter_start_stream,true,NULL},
};
THIRDPARTY_HANDLER_TAB_SIZE(CYBERON_LIB_NAME)

#endif
