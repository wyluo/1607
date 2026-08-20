#include <string.h>
#include "cmsis.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "hal_codec.h"
#include "audioflinger.h"
#ifdef RTOS
#include "cmsis_os.h"
#ifdef KERNEL_RTX
#include "rt_Time.h"
#endif
#endif
#include "Samsung_VT_API.h"
#include "ssvt_stream.h"
#include "sensor_hub_core_app_ai.h"

#define SSVT_STREAM_TEST

#define ALIGNED4 ALIGNED(4)

static bool ssvt_lib_enable = true;
static af_stream_handler_t ssvt_cap_stream_handler[SSVT_STREAM_HDLR_QTY];

int ssvt_stream_listen(bool enable)
{
    ssvt_lib_enable = enable;
    return 0;
}

int ssvt_stream_register_handler(enum SSVT_STREAM_HDLR_ID_T id, af_stream_handler_t handler)
{
    ssvt_cap_stream_handler[id] = handler;
    return 0;
}

int ssvt_stream_unregister_handler(enum SSVT_STREAM_HDLR_ID_T id)
{
    ssvt_cap_stream_handler[id] = NULL;
    return 0;
}

int ssvt_stream_init(bool init, ssvt_key_word_handler_t handler)
{
    ssvt_lib_init(init, handler);
    if (init) {
        ssvt_stream_register_handler(SSVT_STREAM_HDLR_LIB, ssvt_lib_parse_sound);
    } else {
        ssvt_stream_unregister_handler(SSVT_STREAM_HDLR_LIB);
    }
    return 0;
}

static uint32_t ssvt_codec_cap_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t i;

    for (i = 0; i < SSVT_STREAM_HDLR_QTY; i++) {
        if ((i == SSVT_STREAM_HDLR_LIB) && (!ssvt_lib_enable)) {
            continue;
        }
        if (ssvt_cap_stream_handler[i]) {
            ssvt_cap_stream_handler[i](buf, len);
        }
    }
    return 0;
}

int ssvt_stream_start(uint8_t *buf, uint32_t len)
{
    int ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    ASSERT((buf != NULL) && (len > 0), "invalid buf or len,buf=%x,len=%d", (int)buf, len);
    TRACE(1,"%s: start", __func__);

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.sample_rate = SSVT_SAMP_RATE;
    stream_cfg.bits        = SSVT_SAMP_BITS;
    stream_cfg.channel_num = SSVT_CHAN_NUM;
    stream_cfg.channel_map = SSVT_CHAN_MAP;
    stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.vol         = 15;
    stream_cfg.handler     = ssvt_codec_cap_data_handler;
    stream_cfg.io_path     = AUD_INPUT_PATH_VADMIC;
    stream_cfg.data_ptr    = buf;
    stream_cfg.data_size   = len;

    ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open catpure failed: %d", ret);

    TRACE(1, "cap sr=%d,bits=%d", stream_cfg.sample_rate, stream_cfg.bits);

    ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    ASSERT(ret == 0, "af_stream_start catpure failed: %d", ret);
    return 0;
}

int ssvt_stream_stop(void)
{
    int ret = 0;

    ret = af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    ret += af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    return ret;
}

#ifdef SSVT_STREAM_TEST
static void _ssvt_word_handler(void * kws_info,uint16_t len)
{
    static int cnt = 0;
    SS_KWS_Result_T *ss_result = (SS_KWS_Result_T*)kws_info;
    TRACE(1,"[%d] VOICE SUCCESS %d %d", cnt,ss_result->word,ss_result->score);
}

static uint32_t _ssvt_mic_data_handler(uint8_t *buf, uint32_t len)
{
    static int frm_cnt = 0;

    frm_cnt++;
    if (frm_cnt > 1000) {
        TRACE(1,"%s: frm_cnt=[%d]", __func__, frm_cnt);
        frm_cnt = 0;
    }
    return 0;
}

static uint8_t ALIGNED4 ssvt_cap_buf[SSVT_BUFF_SIZE];

void _ssvt_start(bool on)
{
    TRACE(1,"%s: start, on=%d", __func__, on);
    if (on) {
        ssvt_stream_init(true, _ssvt_word_handler);
        ssvt_stream_register_handler(SSVT_STREAM_HDLR_APP, _ssvt_mic_data_handler);
        ssvt_stream_start(ssvt_cap_buf, sizeof(ssvt_cap_buf));
        ssvt_stream_listen(true);
    } else {
        ssvt_stream_stop();
        ssvt_stream_unregister_handler(SSVT_STREAM_HDLR_APP);
        ssvt_stream_init(false, NULL);
        ssvt_stream_listen(false);
    }
}

void ssvt_stream_test(bool on, bool run)
{
    TRACE(1,"%s: start, on=%d", __func__, on);

    _ssvt_start(on);

    TRACE(1,"%s: done", __func__);
    if (run) {
        for(;;) {
#ifndef RTOS
extern void af_thread(void const *argument);
            af_thread(NULL);
#else
            osDelay(20);
#endif
        }
    }
}
#endif /* #ifdef SSVT_STREAM_TEST */

