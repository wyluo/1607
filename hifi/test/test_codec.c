/*
 * test_codec.c
 *
 *  Created on: 2021Äê2ÔÂ1ÈÕ
 *      Author: DELL
 */

/*    i2s test    */
#include "audioflinger.h"
#include "hal_trace.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "test.h"
#include <xtensa/hal-certified.h>

void af_thread(void const *argument);
void test_uart0_send(const char*ptr);
int codec_test_output_pcmpatten(uint8_t *buf, uint32_t len);

#define AUDIO_LOOP_TEST_BUFF_SIZE (1024 * 2 * 2 * 2)

uint8_t audio_loop_dma_input_cache[AUDIO_LOOP_TEST_BUFF_SIZE] = {0,};
uint8_t audio_loop_dma_output_cache[AUDIO_LOOP_TEST_BUFF_SIZE] = {0,};
uint8_t audio_loop_cache[AUDIO_LOOP_TEST_BUFF_SIZE] = {0,};

#if 0
static uint32_t codec_audio_loop_input_hdl(uint8_t *buf, uint32_t len)
{
    TRACE(0,"codec_audio_loop_input_hdl");
    //inv cache
    xthal_dcache_region_invalidate(buf, len);
    //read
    return len;
}
#endif
static uint32_t codec_audio_loop_output_hdl(uint8_t *buf, uint32_t len)
{
    TRACE(0,"codec_audio_loop_output_hdl buf:%p len:%d", buf, len);
    codec_test_output_pcmpatten(buf, len);
    return len;
}

static uint32_t codec_audio_loop_input_hdl(uint8_t *buf, uint32_t len)
{
    //TRACE(0,"codec_audio_loop_input_hdl buf:%p len:%d", buf, len);
    DUMP16("%d ", buf, 10);
    return len;
}

int codec_audio_i2s_dmaout_test(bool on)
{
    uint8_t *buff_play = NULL;
    uint8_t *buff_capture = NULL;
    struct AF_STREAM_CONFIG_T stream_cfg;
    static bool isRun =  false;
    TRACE(3,"codec_audio_loop_test work:%d op:%d", isRun, on);

    //if (isRun==on)
    //    return 0;

//    pcmpatten.buf = (uint16_t *)test_sin;
//    pcmpatten.cuur_buf_pos = 0;
//    pcmpatten.len = sizeof(test_sin);

    //if (on){

        memset(audio_loop_dma_input_cache, 0, sizeof(audio_loop_dma_input_cache));
        memset(audio_loop_dma_output_cache, 0, sizeof(audio_loop_dma_output_cache));

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.sample_rate = AUD_SAMPRATE_48000;
        stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
        stream_cfg.vol = TGT_VOLUME_LEVEL_15;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_audio_loop_input_hdl;

        buff_capture = audio_loop_dma_input_cache;
        stream_cfg.data_ptr = buff_capture;
        stream_cfg.data_size = AUDIO_LOOP_TEST_BUFF_SIZE;
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);

        buff_play = audio_loop_dma_output_cache;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = codec_audio_loop_output_hdl;
        stream_cfg.data_ptr = buff_play;
        stream_cfg.data_size = AUDIO_LOOP_TEST_BUFF_SIZE;
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);

        TRACE(0,"codec_audio_loop_test on in:%p/%p out:%p/%p", audio_loop_dma_input_cache, buff_capture,
                                                               audio_loop_dma_output_cache, buff_play);
    /*} else {
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        TRACE(0,"codec_audio_loop_test off");
    }*/

    isRun=on;
    return 0;
}

#include "hal_i2s.h"
int codec_audio_i2s_out_test(bool on)
{
    enum HAL_I2S_ID_T id = HAL_I2S_ID_0;
    enum AUD_STREAM_T stream = AUD_STREAM_PLAYBACK;
    enum HAL_I2S_MODE_T mode = HAL_I2S_MODE_MASTER;

    int rst = hal_i2s_open(id,stream,mode);
    if(rst){
        TRACE(1,"hal_i2s_open fail:%d",rst);
        return rst;
    }
    ///
    struct HAL_I2S_CONFIG_T cfg;
    cfg.use_dma = false;
    cfg.chan_sep_buf = false;
    cfg.sync_start = false;
    cfg.cycles = 0;
    cfg.bits = 16;
    cfg.channel_num = 2;
    cfg.channel_map = AUD_CHANNEL_MAP_END;
    cfg.sample_rate = 48000;
    rst = hal_i2s_setup_stream(id,stream,&cfg);
    if(rst){
        TRACE(1,"hal_i2s_setup_stream fail:%d",rst);
        return rst;
    }
    ///
    rst = hal_i2s_start_stream(id,stream);
    if(rst){
        TRACE(1,"hal_i2s_start_stream fail:%d",rst);
        return rst;
    }
    ///
    uint8_t *data = audio_loop_dma_output_cache;
    int size = sizeof(audio_loop_dma_output_cache);
    TRACE(1,"data:%p,size:%d",data,size);
    //memset(data,0x3f,size);
    //xthal_dcache_region_writeback(data,size);
    unsigned cnt = 0;
    while(1){
        memset(data,cnt&0xff,size);
        xthal_dcache_region_writeback(data,size);
        cnt++;
        hal_i2s_send(id, data, size);
        TRACE(1,"data:%p,size:%d,0x%02x",data,size,cnt&0xff);
        test_delay_1s();
    }
    ///
}


void test_audio_flinger(){
    TRACE(0, "[%d]audio flinger test\n",__LINE__);
    af_open();
    codec_audio_i2s_dmaout_test(1);
    int count = 0;
    while(1){
        af_thread(NULL);
        TRACE(0, "[%d]af_thread:%d\n",__LINE__, count++);
    }
}

