/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

//#define FEED_ALEXA_WAVEFORM

#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_trace.h"
#include <string.h>
#include "app_utils.h"
#include "hal_timer.h"

// for audio
#include "audioflinger.h"
#include "app_audio.h"
#include "app_bt_stream.h"
#include "app_media_player.h"
#include "cqueue.h"
#include "speech_memory.h"
#include "audio_dump.h"
#include "wavereader.h"

#ifdef FEED_ALEXA_WAVEFORM
#include "alexa_waveform_const.h"
#endif

// For VoiceSpot
#include "public/rdsp_voicespot.h"
#include "models/Alexa/EN-US/Alexa_model-standard_en-US_4_SmallVocabularyCompatible.h"

// For AI VOICE
#ifdef __AI_VOICE__
#include "ai_control.h"
#include "ai_thread.h"
#endif

/**< KWS Engine specific configuration   */
#define KWS_ENGINE_INIT(enable)           voicespot_init(enable, NULL)
#define KWS_ENGINE_FEED(frame, n_samples) voicespot_feed((float *) frame, n_samples)
#define KWS_THREAD_STACK_SIZE             (2*1024)

// Floating point input, floating-point mode computations
#define RDSP_DATA_TYPE             RDSP_DATA_TYPE__FLOAT32

// Adaptive threshold modes
// 0: fixed threshold (rdsp_event_threshold)
// 1: adaptive threshold
// 2: adaptive sensitivity
// 3: adaptive threshold + adaptive sensitivity
#define RDSP_ADAPT_THRESHOLD_MODE    2

#define RDSP_ENABLE_HIGHPASS_FILTER  1


/**< Generic KWS configuration settings          */
#define KWS_MIC_BITS_PER_SAMPLE           (16)
//#define KWS_MIC_BITS_PER_SAMPLE           (24)
#define KWS_MIC_VOLUME                    (16)


/**< KWS Engine configuration settings   */
#define KWS_ENGINE_SAMPLES_PER_FRAME      (200)
#define KWS_ENGINE_SAMPLE_RATE            (16000)
#define KWS_ENGINE_SYSFREQ                (APP_SYSFREQ_104M)  // (APP_SYSFREQ_26M)
#define KWS_ENGINE_BYTES_PER_FRAME        (sizeof(float)*KWS_ENGINE_SAMPLES_PER_FRAME)
#define KWS_ENGINE_MIC_QUEUE_SIZE         (4*KWS_ENGINE_BYTES_PER_FRAME)

#define EVENT_DURATION_FRAMES             (2 * KWS_ENGINE_SAMPLE_RATE / KWS_ENGINE_SAMPLES_PER_FRAME)


/* Calcluate the audio-capture frame length */
#define CAPTURE_CHANNEL_NUM               (1)
#define CAPTURE_BUF_SIZE                  (KWS_ENGINE_BYTES_PER_FRAME * CAPTURE_CHANNEL_NUM)


/* Utility functions                     */
#define KWS_TRACE(s, ...)                 TRACE(1,"%s: " s, __FUNCTION__, ## __VA_ARGS__)
#define ALIGN4                            __attribute__((aligned(4)))



/* Prototypes */
static void kws_words_cb(const char *word, int score);
static void kws_queue_audio_frame(void *data, size_t size);
static int kws_engine_thread_init(void);
static int kws_engine_thread_destroy(void);
static void kws_process_task(void const *arg);


/* snoop on the BT SCO mode */
extern uint8_t bt_sco_mode;


/* Local state */
static bool                    kws_is_streaming = false;
volatile bool                  run_flag = false;

static rdsp_voicespot_control  *voicespot_control;
static int32_t                 voicespot_handle;
static char                    **voicespot_class_string;
static uint8_t                 model_blob[sizeof(model_blob_header)] RDSP_MODEL_ALIGNMENT;

static uint8_t                 kws_mic_queue[KWS_ENGINE_MIC_QUEUE_SIZE];
static uint8_t                 codec_capture_buf[CAPTURE_BUF_SIZE] ALIGN4;

/* Add a memory to memory pool (enough to handle allocations by 'Awaken')*/
#define KWS_DEMO_MED_MEM_POOL_SIZE (1024*130)
#define MED_MEM_POOL_SIZE        (KWS_DEMO_MED_MEM_POOL_SIZE)
static uint8_t g_medMemPool[MED_MEM_POOL_SIZE ] ALIGN4;

#ifdef FEED_ALEXA_WAVEFORM
static struct WaveReader reader;
#endif

uint32_t thread_max_stack(osThreadDef_t *thread_def) {
    // Do not know why the first element is 0xE25AE25A
    uint32_t high_mark = 1;
    while (thread_def->tcb.stack[high_mark] == 0xCCCCCCCC)
        high_mark++;
    return thread_def->tcb.priv_stack - (high_mark * 4);
}

/**
 * @breif Handle one-time initialization, like setting up the memory pool
 */
static int voicespot_init(bool create, const void *)
{
	rdsp_voicespot_version voicespot_version;
	char* voicespot_model_string;
	int32_t num_samples_per_frame;
	int32_t num_outputs;
	int32_t voicespot_status;

	static bool done;

	if (!create) {
		KWS_TRACE(0,"deinitialize");

		// Release VoiceSpot control, thereby automatically closing and releasing all instances
		rdspVoiceSpot_ReleaseControl(voicespot_control);

        size_t total = 0, used = 0, max_used = 0;
        speech_memory_info(&total, &used, &max_used);
        KWS_TRACE(3,"SPEECH MALLOC MEM: total - %d, used - %d, max_used - %d.", total, used, max_used);
        ASSERT(used == 0, "[%s] used != 0", __func__);

		done = false;
		return 0;
	}

	KWS_TRACE(0,"Initialize");
	if (done) return 0;
	done = true;

	voicespot_status = rdspVoiceSpot_CreateControl(&voicespot_control, RDSP_DATA_TYPE);
	KWS_TRACE(2,"rdspVoiceSpot_CreateControl: voicespot_status = %d, voicespot_control = 0x%x", (int) voicespot_status, voicespot_control);

	voicespot_status = rdspVoiceSpot_CreateInstance(voicespot_control, &voicespot_handle,
	                       RDSP_ENABLE_HIGHPASS_FILTER, 0);
	KWS_TRACE(2,"rdspVoiceSpot_CreateInstance: voicespot_status = %d, voicespot_handle = %d", (int) voicespot_status, voicespot_handle);

	voicespot_status = rdspVoiceSpot_EnableAdaptiveThreshold(voicespot_control, voicespot_handle,
	                       RDSP_ADAPT_THRESHOLD_MODE);
	KWS_TRACE(1,"rdspVoiceSpot_EnableAdaptiveThreshold: voicespot_status = %d", (int) voicespot_status);

#if 1
	memcpy(model_blob, model_blob_header, sizeof(model_blob_header));
#else
	const uint8_t *model_blob = model_blob_header;                // Pointer to voice model
#endif
	uint32_t model_blob_size = sizeof(model_blob_header);         // Size of voice model
	KWS_TRACE(0,"before OpenInstance\n");

	voicespot_status = rdspVoiceSpot_OpenInstance(voicespot_control, voicespot_handle,
	                       model_blob_size, (uint8_t *)model_blob, 0);
	KWS_TRACE(1,"rdspVoiceSpot_OpenInstance: voicespot_status = %d", (int) voicespot_status);

	rdspVoiceSpot_GetModelInfo(voicespot_control, voicespot_handle,
	                           &voicespot_version, &voicespot_model_string,
	                           &voicespot_class_string, &num_samples_per_frame,
	                           &num_outputs);
	KWS_TRACE(4,"VoiceSpot version %d.%d.%d.%u",
	          (int) voicespot_version.major, (int) voicespot_version.minor,
	          (int) voicespot_version.patch, (unsigned int)voicespot_version.build);
	KWS_TRACE(2,"VoiceSpot model string: %s (outputs: %d)",
	          voicespot_model_string, (int)num_outputs);
	KWS_TRACE(2,"VoiceSpot model parameters: samples-per-frame:%d number-of-outputs:%d",
	          (int)num_samples_per_frame, (int)num_outputs);

    int32_t sens_params[] = {-1, -1, 20, -1, 80 * 20, -1, -1};     // Insert sensitivity parameters here, see spreadsheet for recommended values depending on model
    voicespot_status = rdspVoiceSpot_SetParameter(voicespot_control, voicespot_handle, RDSP_VOICESPOT_PARAMETER_ADAPT_SENS, (uint8_t*) sens_params);
    KWS_TRACE(1,"rdspVoiceSpot_SetParameter: voicespot_status = %d\n", (int) voicespot_status);

    audio_dump_init(KWS_ENGINE_SAMPLES_PER_FRAME, sizeof(float), 1);

#ifdef FEED_ALEXA_WAVEFORM
    wavereader_create(&reader, alexa_waveform, ARRAY_SIZE(alexa_waveform));
#endif

	return 0;
}


/* Process 4 periods before displaying results in terminal */
#define KWS_PROCESSING_PERIOD   4

void voicespot_feed(float *frame, int n_samples)
{
	static int32_t event_threshold = 0; // Threshold for trigger event

	static int frame_count, last_event = -EVENT_DURATION_FRAMES;
	int32_t num_scores = 0;
	int32_t processing_level;

	int32_t  scores[10];

#ifdef FEED_ALEXA_WAVEFORM
    wavereader_read(&reader, frame, n_samples);
#endif

    audio_dump_clear_up();
    audio_dump_add_channel_data(0, (void *)frame, n_samples);
    audio_dump_run();

	if ((frame_count % KWS_PROCESSING_PERIOD) < 4)
		processing_level = RDSP_PROCESSING_LEVEL__FULL;
	else
		processing_level = RDSP_PROCESSING_LEVEL__SKIP_OUTPUT;

	int32_t voicespot_status = rdspVoiceSpot_Process(voicespot_control, voicespot_handle,
	                       processing_level,
	                       (uint8_t*) frame,
	                       &num_scores, scores,
	                       NULL);

	if (voicespot_status != RDSP_VOICESPOT_OK)
		KWS_TRACE(3,"Warning: VoiceSpot returned error code %d, voicespot_handle %d, voicespot_control 0x%x", (int) voicespot_status, voicespot_handle, voicespot_control);

	if (num_scores > 0)
	{
		int32_t condition = (frame_count - last_event >= EVENT_DURATION_FRAMES);
		int32_t score_index;
		score_index = rdspVoiceSpot_CheckIfTriggered(
		                  voicespot_control, voicespot_handle,
		                  scores, condition,
		                  &event_threshold);
        //KWS_TRACE(3,"c:%d, s:%d, eth:%d", condition, score_index, event_threshold);
		if (score_index >= 0)
		{
			// We found a trigger
			kws_words_cb(voicespot_class_string[score_index], scores[score_index]);
			last_event = frame_count;
		}
	}

	frame_count++;
}


/**
 * @brief Process the collected PCM data from MIC.
 *        Resample audio stream to 8KHz and pass audio to kws lib.
 *
 * @param buf       Pointer of the PCM data buffer to access.
 * @param length    Length of the PCM data in the buffer in bytes.
 *
 * @return uint32_t 0 means no error happened
 */
#if RDSP_DATA_TYPE == RDSP_DATA_TYPE__FLOAT32 && KWS_MIC_BITS_PER_SAMPLE == 16
static uint32_t kws_stream_handler(uint8_t *buf, POSSIBLY_UNUSED uint32_t length)
{
	const int16_t *frame = (int16_t *) buf;
	static float floatbuf[KWS_ENGINE_SAMPLES_PER_FRAME];

	// Convert from 16 bit fixed-point to 32 bits

	// Input is 32 bit floating-point; here normalized to the interval -1 to +1
	for (int32_t i = 0; i < KWS_ENGINE_SAMPLES_PER_FRAME; i+=4) {
		floatbuf[i+0] = frame[i+0] * (1.f/32768.f);
		floatbuf[i+1] = frame[i+1] * (1.f/32768.f);
		floatbuf[i+2] = frame[i+2] * (1.f/32768.f);
		floatbuf[i+3] = frame[i+3] * (1.f/32768.f);
	}

	kws_queue_audio_frame((void *) floatbuf, KWS_ENGINE_BYTES_PER_FRAME);

	return 0;
}
#endif

#if RDSP_DATA_TYPE == RDSP_DATA_TYPE__FLOAT32 && KWS_MIC_BITS_PER_SAMPLE == 24
static uint32_t kws_stream_handler(uint8_t *buf, POSSIBLY_UNUSED uint32_t length)
{
	union {
		uint8_t *b8;
		int32_t *i32;
		float *f;
	} u = {.b8 = buf};

	// Convert from 24 bit in 32bit fixed-point to 32 bits floats
	
	// Input is 32 bit floating-point; here normalized to the interval -1 to +1
	for (int32_t i = 0; i < KWS_ENGINE_SAMPLES_PER_FRAME; i+=4) {
		u.f[i+0] = u.i32[i+0] * (1.f/(256*32768.f));
		u.f[i+1] = u.i32[i+1] * (1.f/(256*32768.f));
		u.f[i+2] = u.i32[i+2] * (1.f/(256*32768.f));
		u.f[i+3] = u.i32[i+3] * (1.f/(256*32768.f));
	}

	kws_queue_audio_frame((void *) u.b8, KWS_ENGINE_BYTES_PER_FRAME);

	return 0;
}
#endif


/**
 * @brief Trigger word callback from kws lib
 *
 * @param word      Detected word
 * @param score     Score of word
 *
 */
static void kws_words_cb(const char *word, int score)
{
	KWS_TRACE(2,"Word: %s, score = %d", word, score);
#ifdef __AI_VOICE__
    uint32_t ret = ai_function_handle(CALLBACK_WAKE_UP, NULL ,0);
    KWS_TRACE(1,"ai_function_handle return %d", ret);
#endif
}

static int kws_init(bool init, const void *)
{
    if (init) {
		// Initialize the KWS ENGINE thread
		kws_engine_thread_init();
    } else {
        kws_engine_thread_destroy();
    }

    return 0;
}


/**
 * @brief Setup audio streaming from MIC
 *
 * @param do_stream   start / stop streaming
 *
 * @return int 0 means no error happened
 */
static int kws_stream_start(bool do_stream, const void *)
{
	struct AF_STREAM_CONFIG_T stream_cfg;

	KWS_TRACE(3,"Is running:%d enable:%d, bt_sco_mode:%d",
	          kws_is_streaming, do_stream, bt_sco_mode);

#ifdef __AI_VOICE__
    KWS_TRACE(1,"ai_stream_open: %d", app_ai_is_stream_opened());
    if (app_ai_is_stream_opened() == true &&
        do_stream == true) {
        return 0;
    }
#endif

	if (bt_sco_mode) return 0;

	if (kws_is_streaming == do_stream) return 0;
	kws_is_streaming = do_stream;

	if (do_stream) {
		// Request sufficient system clock
		app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, KWS_ENGINE_SYSFREQ);
		// KWS_TRACE(1,"sys freq calc: %d Hz", hal_sys_timer_calc_cpu_freq(5, 0));

		memset(&stream_cfg, 0, sizeof(stream_cfg));
		stream_cfg.sample_rate = (AUD_SAMPRATE_T) KWS_ENGINE_SAMPLE_RATE;
		stream_cfg.bits        = (AUD_BITS_T) KWS_MIC_BITS_PER_SAMPLE;
		stream_cfg.vol         = KWS_MIC_VOLUME;
		stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
		stream_cfg.io_path     = AUD_INPUT_PATH_VADMIC;
		stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
		stream_cfg.handler     = kws_stream_handler;
		stream_cfg.data_ptr    = codec_capture_buf;
		stream_cfg.data_size   = CAPTURE_BUF_SIZE;

		af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
		af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);

		KWS_TRACE(0,"audio capture ON");
	}
	else {
		af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
		af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);

		app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_32K);
		// KWS_TRACE(1,"sys freq calc:(32K) %d Hz", hal_sys_timer_calc_cpu_freq(5, 0));

		KWS_TRACE(0,"audio capture OFF");
	}

	return 0;
}

// Create dummy symbols to resolve references from VoiceSpot
extern "C" void f_open()  {}
extern "C" void f_close() {}
extern "C" void f_write() {}
extern "C" void f_read()  {}
extern "C" void f_lseek() {}


#include "app_thirdparty.h"

#define THIRDPARTY_FUNC_TYPE    THIRDPARTY_FUNC_NO1
THIRDPARTY_HANDLER_TAB(VOICESPOT_LIB_NAME)
{
    {TP_EVENT(THIRDPARTY_ID_KWS_ENGINE, THIRDPARTY_INIT,        kws_init),           true,   NULL},
    {TP_EVENT(THIRDPARTY_ID_KWS_ENGINE, THIRDPARTY_START,       kws_stream_start),   true,   NULL},
    {TP_EVENT(THIRDPARTY_ID_KWS_ENGINE, THIRDPARTY_STOP,        kws_stream_start),   false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_KWS_ENGINE, THIRDPARTY_DEINIT,      kws_init),           false,   NULL},
};

THIRDPARTY_HANDLER_TAB_SIZE(VOICESPOT_LIB_NAME)

//volatile bool spk_isopen = false;
//int spk_buard_rate = 0;


/* OS abstractions */
#ifdef CMSIS_OS_RTX

#define osSemaphoreId(name) name ## _id

#define SEMAPHORE(name)                   \
	osSemaphoreDef(name);             \
	osSemaphoreId osSemaphoreId(name)

/* Define the semaphore */
SEMAPHORE(data_available);

#define sem_create(name) name ## _id = osSemaphoreCreate(osSemaphore(name), 0)
#define sem_wait(id)     osSemaphoreWait(osSemaphoreId(id), osWaitForever)
#define sem_release(id)  osSemaphoreRelease(osSemaphoreId(id))
#define sem_delete(id)   osSemaphoreDelete(osSemaphoreId(id))

/* Define task object */
osThreadDef(kws_process_task, osPriorityAboveNormal, 1, KWS_THREAD_STACK_SIZE, "kws_process_task");

#endif

/* Define the queue between DMA and the KWS engine handler thread */
static CQueue mic_fifo;


/* kws_cqueue_peek
 *
 * A mostly zero copy dequeue method. Peek into the queue.
 * If data isn't fragmented then return a pointer to the data.
 * If data is fragmented, then copy data out.
 *
 * Flush the record from the queue by calling:
 *   DeCQueue(Q, NULL, record_size);
 */
CQItemType *kws_cqueue_peek(CQueue *Q, CQItemType *e, size_t len)
{
	CQItemType *e1, *e2;
	unsigned int len1, len2;

	if (PeekCQueue(Q, len, &e1, &len1, &e2, &len2) == CQ_ERR)
		return NULL;
	if (len1 == len) return e1;

	memcpy(e, e1, len1);
	memcpy(e + len1, e2, len2);

	return e;
}


/* kws_queue_audio_frame
 *
 * Write data to queue and release semaphore if operation wassuccessful.
 */
static void kws_queue_audio_frame(void *data, size_t size)
{
	if (EnCQueue(&mic_fifo, (CQItemType *) data, size) == CQ_OK)
		sem_release(data_available);
}


/* kws_process_task
 *
 * Wait until a frame of microphone data is available, call KWS engine.
 */
static void kws_process_task(void const *arg)
{
#if MIPS_CONFIG
	uint32_t stime, etime;	
#endif
	float   frame[KWS_ENGINE_SAMPLES_PER_FRAME];
	uint8_t *p_frame = (uint8_t *) frame;
	size_t frame_size = KWS_ENGINE_BYTES_PER_FRAME;

	KWS_TRACE(0,"start poll loop");
	while (run_flag) {
		while ((p_frame = kws_cqueue_peek(&mic_fifo, (CQItemType *) frame, frame_size)) == NULL)
			sem_wait(data_available);

#if MIPS_CONFIG
		stime = hal_sys_timer_get();
#endif

		KWS_ENGINE_FEED(p_frame, KWS_ENGINE_SAMPLES_PER_FRAME);

		DeCQueue(&mic_fifo, NULL, frame_size);

#if MIPS_CONFIG
		etime = hal_sys_timer_get();
		KWS_TRACE(1,"process:%d ms", TICKS_TO_MS(etime - stime));
#endif
	}

	KWS_TRACE(0,"end");
}

static osThreadId tid = NULL;

/* kws_engine_thread_init
 *
 * Create thread to feed KWS ENGINE with audio frames
 */
static int kws_engine_thread_init(void)
{
	InitCQueue(&mic_fifo, KWS_ENGINE_MIC_QUEUE_SIZE, (CQItemType *)&kws_mic_queue[0]);
	sem_create(data_available);

    // init memory pool
    speech_heap_init(&g_medMemPool[0], sizeof(g_medMemPool));

	KWS_TRACE(0,"initialize engine");
	KWS_ENGINE_INIT(true);

	run_flag = true;

	tid = osThreadCreate(osThread(kws_process_task), NULL);
	if (tid == NULL) {
		KWS_TRACE(0,"feed_thread create error");
		return -2;
	}

	osDelay(100);

	return 0;	
}

static int kws_engine_thread_destroy(void)
{
    if (tid != NULL) {
        KWS_TRACE(1,"max stack: %d", thread_max_stack(osThread(kws_process_task)));

        osThreadTerminate(tid);
        tid = NULL;
    }

    sem_delete(data_available);

    KWS_ENGINE_INIT(false);

    run_flag = false;

    return 0;
}
