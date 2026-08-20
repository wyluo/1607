#include <stdbool.h>
#include "voice_enhancement.h"
#include "speech_2mic_ns2_denoise.h"
#include "speech_ns.h"
#include "lc_mmse_ns_float.h"
#include "ns3.h"
#include "agc.h"
#include "app_audio.h"
#include "speech_memory.h"
#include "hal_trace.h"
#include "speech_eq.h"
//#include "cmsis.h"
#include "speech_ssat.h"

#undef SPEECH_TX_2MIC_NS2
#undef SPEECH_TX_NS
#undef SPEECH_TX_NS2
#undef SPEECH_TX_NS3
#undef SPEECH_TX_AGC
#undef SPEECH_TX_EQ
#undef HIGH_PASS

#if defined(SPEECH_TX_2MIC_NS2)
static Speech2MicNs2State *ai_2mic_ns2_st = NULL;
static const Speech2MicNs2Config ai_2mic_ns2_cfg = {
    .bypass = 0,
    .delay_taps = 1,
    .freq_smooth_enable = 1,
    .wnr_enable = 0,
};
#endif

#if defined(SPEECH_TX_NS)
static SpeechNsState *ai_ns_st = NULL;
static const SpeechNsConfig ai_ns_cfg = {
    .bypass = 0,
    .denoise_dB = -10,
};
#endif

#if defined(SPEECH_TX_NS2)
static SpeechNs2FloatState *ai_ns2_st = NULL;
static const SpeechNs2FloatConfig ai_ns2_cfg = {
    .bypass = 0,
    .denoise_dB = -10,
};
#endif

#if defined(SPEECH_TX_NS3)
static Ns3State *ai_ns3_st = NULL;
static const Ns3Config ai_ns3_cfg = {
    .bypass = 0,
    .mode = NS3_SUPPRESSION_MID
};
#endif

#if defined(SPEECH_TX_AGC)
static AgcState *ai_agc_st = NULL;
static const AgcConfig ai_agc_cfg = {
    .bypass = 0,
    .target_level = 2,
    .compression_gain = 3,
    .limiter_enable = 1,
};
#endif

#if defined(SPEECH_TX_EQ)
static EqState *ai_eq_st = NULL;
static const EqConfig ai_eq_cfg = {
    .gain = 0.f,
    .num = 4,
    .params = {
        //{IIR_BIQUARD_HIGHSHELF, 2000, 8, 0.707f},
        //{IIR_BIQUARD_PEAKINGEQ, 3900, 8, 20.f},
        {IIR_BIQUARD_PEAKINGEQ, {{1000, 5, 0.3f}}}, 
        {IIR_BIQUARD_PEAKINGEQ, {{2000, 5, 1.0f}}},
        {IIR_BIQUARD_PEAKINGEQ, {{3600, 8, 0.5f}}},
        {IIR_BIQUARD_PEAKINGEQ, {{5500, 5, 1.0f}}},
    },
};
#endif

#define MED_MEM_POOL_SIZE (24 * 1024)
//#define MED_MEM_POOL_SIZE 0

#if MED_MEM_POOL_SIZE > 0
static uint8_t *g_medMemPool = NULL;
#endif

extern int app_audio_mempool_get_buff(uint8_t **buff, uint32_t size);

#if defined(MED_MULTI_INSTANCE)
struct med_heap_instance ai_voice_med_heap_inst;
#endif

#ifdef HIGH_PASS
short highPassFilter(int32_t PcmValue)
{
	// float gain_back = 2.0F;
	const float NUM[3] = { 0.972614, -1.945228, 0.972614 };
	const float DEN[3] = { 1.000000, -1.944478, 0.945978 };

	static float y0 = 0, y1 = 0, y2 = 0, x0 = 0, x1 = 0, x2 = 0;
	int32_t PcmOut = 0;

	// Left channel
	x0 = PcmValue;
	y0 = x0*NUM[0] + x1*NUM[1] + x2*NUM[2] - y1*DEN[1] - y2*DEN[2];
	y2 = y1;
	y1 = y0;
	x2 = x1;
	x1 = x0;

	PcmOut = (int32_t)(y0);
	// PcmOut = (int32_t)(y0 * gain_back);

	PcmOut = speech_ssat_int16(PcmOut);

	return (short)PcmOut;
}
#endif

void sv_enhancement_init(int sample_rate, int frame_size, int channels)
{
    ASSERT(sample_rate == 16000, "[%s] Only support 16k voice, current samplerate is %d", __FUNCTION__, sample_rate);
    ASSERT(frame_size == SV_ENHANCEMENT_FRAME_SIZE, "[%s] Only support 10ms frame, current frame size is %d", __FUNCTION__, frame_size);

    TRACE(4,"[%s] sample rate - %d, frame size - %d, channels - %d",
        __FUNCTION__, sample_rate, frame_size, channels);

#if MED_MEM_POOL_SIZE > 0
    app_capture_audio_mempool_get_buff(&g_medMemPool, MED_MEM_POOL_SIZE);
    speech_heap_init(g_medMemPool, MED_MEM_POOL_SIZE);
#endif

#if defined(SPEECH_TX_2MIC_NS2)
    ai_2mic_ns2_st = speech_2mic_ns2_create(sample_rate, frame_size / channels / 2, &ai_2mic_ns2_cfg);
#endif

#if defined(SPEECH_TX_NS)
    ai_ns_st = speech_ns_create(sample_rate, frame_size, &ai_ns_cfg);
#endif

#if defined(SPEECH_TX_NS2)
    ai_ns2_st = speech_ns2float_create(sample_rate, frame_size / channels, &ai_ns2_cfg);
#endif

#if defined(SPEECH_TX_NS3)
    ai_ns3_st = ns3_create(sample_rate, frame_size / channels, &ai_ns3_cfg);
#endif

#if defined(SPEECH_TX_AGC)
    ai_agc_st = agc_state_create(sample_rate, frame_size / channels, &ai_agc_cfg);
#endif

#if defined(SPEECH_TX_EQ)
	ai_eq_st = eq_init(sample_rate, frame_size / channels, &ai_eq_cfg);
#endif
}

void sv_enhancement_destroy(void)
{
#if defined(SPEECH_TX_AGC)
    agc_state_destroy(ai_agc_st);
#endif

#if defined(SPEECH_TX_NS)
    speech_ns_destroy(ai_ns_st);
#endif

#if defined(SPEECH_TX_NS2)
    speech_ns2float_destroy(ai_ns2_st);
#endif

#if defined(SPEECH_TX_NS3)
    ns3_destroy(ai_ns3_st);
#endif

#if defined(SPEECH_TX_2MIC_NS2)
    speech_2mic_ns2_destroy(ai_2mic_ns2_st);
#endif

#if defined(SPEECH_TX_EQ)
	eq_destroy(ai_eq_st);
#endif

#if MED_MEM_POOL_SIZE > 0
    size_t total = 0, used = 0, max_used = 0;
    speech_memory_info(&total, &used, &max_used);

    TRACE(4,"[%s] MED MALLOC MEM: total - %d, used - %d, max_used - %d.",
        __FUNCTION__, total, used, max_used);
    ASSERT(used == 0, "[%s] used != 0", __FUNCTION__);
#endif
}

static void capture_step(int16_t *buf, int16_t *out, int frame_size)
{
    ASSERT(frame_size == SV_ENHANCEMENT_FRAME_SIZE, "[%s] Only support 10ms frame, current frame size is %d",
        __FUNCTION__, frame_size);

#ifdef SPEECH_TX_2MIC_NS2
    speech_2mic_ns2_process(ai_2mic_ns2_st, (int16_t *)buf, frame_size, (int16_t *)out);
    // Channel num: two-->one
    frame_size >>= 1;
#elif defined(SPEECH_CAPTURE_TWO_CHANNEL)
    for (uint32_t i = 0; i < frame_size / 2; i++)
    {
        out[i] = buf[2 * i];      // Left channel
        // buf[i] = buf[2 * i + 1]; // Right channel
    }
    // Channel num: two-->one
    frame_size >>= 1;
#else // single channel
    memcpy(out, buf, sizeof(int16_t) * frame_size);
#endif

#ifdef HIGH_PASS
	for (int32_t i = 0; i < frame_size; i++)
		{
		buf[i] = highPassFilter(buf[i]);
		}
	
#endif

for (int32_t i = 0; i < frame_size; i++)
	{
	int temp = buf[i];
	temp = temp *4;
	buf[i] = speech_ssat_int16(temp);
	}

#ifdef SPEECH_TX_NS
    speech_ns_process(ai_ns_st, out, frame_size);
#endif

#ifdef SPEECH_TX_NS2
    speech_ns2float_process(ai_ns2_st, out, frame_size);
#endif

#if defined(SPEECH_TX_NS3)
    ns3_process(ai_ns3_st, out, frame_size);
#endif

#if defined(SPEECH_TX_AGC)
    agc_process(ai_agc_st, out, frame_size);
#endif

#if defined(SPEECH_TX_EQ)
	eq_process(ai_eq_st, out, frame_size);
#endif

}

uint32_t sv_enhancement_process_capture(uint8_t *buf, uint32_t len)
{
    int16_t *buf16 = (int16_t *)buf;
    int frame_size = len / 2;
    ASSERT(frame_size % SV_ENHANCEMENT_FRAME_SIZE == 0, "[%s] Only support 10ms * N frame, current frame size is %d",
        __FUNCTION__, frame_size);

// pass through
#if 0
#ifdef SPEECH_CAPTURE_TWO_CHANNEL
    // Test MIC: Get one channel data
    // Enable this, should bypass SPEECH_TX_2MIC_NS and SPEECH_TX_2MIC_NS2
    for (uint32_t i = 0; i < frame_size / 2; i++)
    {
        buf16[i] = buf16[2 * i + 1];      // Left channel
        // buf16[i] = buf16[2 * i + 1]; // Right channel
    }

    frame_size >>= 1;

    return len / 2;
#else
    return len;
#endif
#endif
    
    for (int offset = 0; offset < frame_size; offset += SV_ENHANCEMENT_FRAME_SIZE) {
    #if defined(SPEECH_CAPTURE_TWO_CHANNEL)
        capture_step(buf16 + offset, buf16 + offset / 2, SV_ENHANCEMENT_FRAME_SIZE);
    #else
        capture_step(buf16 + offset, buf16 + offset, SV_ENHANCEMENT_FRAME_SIZE);
    #endif
    }

    return len;
}
