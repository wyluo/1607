/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>

#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "hal_wifitsf.h"
#include "audioflinger.h"

#include "vow_dev.h"
#include "vow_session.h"
#include "vow_stream.h"
#include "vowlan_main.h"
#include "wi2s.h"
#include "wui.h"
#include "hal_i2s.h"

/*
    I2S0 for 8 channel audio on ch0 ch1 ch2 ch3
    I2S1 for 2 channel audio on ch0
*/
#define I2S0_STREAM_ID                  AUD_STREAM_ID_1
#define I2S1_STREAM_ID                  AUD_STREAM_ID_2


#define I2S0_AUD_DEV                    AUD_STREAM_USE_I2S0_SLAVE//AUD_STREAM_USE_I2S0_SLAVE//AUD_STREAM_USE_I2S0_MASTER
#define I2S1_AUD_DEV                    AUD_STREAM_USE_I2S1_SLAVE//AUD_STREAM_USE_I2S1_SLAVE//AUD_STREAM_USE_I2S0_MASTER

#define I2S0_CHANNEL_NUM                8
#define I2S0_CHANNEL_BUF_SIZE           (48*4*8*VOW_PLAY_INTERVAL)//24bit 8channel 5ms
#define I2S0_CHANNEL_DAT_SIZE           (48*4*2*VOW_PLAY_INTERVAL)//24bit 2channel 5ms
#define I2S1_CHANNEL_BUF_SIZE           (48*4*2*VOW_PLAY_INTERVAL)//24bit 2channel 5ms

#define I2S0_DMA_BUFFER_SIZE            (2 * I2S0_CHANNEL_BUF_SIZE)
#define I2S1_DMA_BUFFER_SIZE            (2 * I2S1_CHANNEL_BUF_SIZE * 2) //for 4ch size

#define ALIGNED4                        ALIGNED(4)

//POSSIBLY_UNUSED ALIGNED4 uint8_t i2s0_ch[I2S0_CHANNEL_BUF_SIZE];          /* for 8channel auido */
POSSIBLY_UNUSED static ALIGNED4 uint8_t i2s0_data01[2*I2S0_CHANNEL_DAT_SIZE];    /* for 4channel auido */
POSSIBLY_UNUSED static ALIGNED4 uint8_t i2s0_data23[2*I2S0_CHANNEL_DAT_SIZE];    /* for 4channel auido */

POSSIBLY_UNUSED static ALIGNED4 uint8_t i2s1_ch[I2S1_CHANNEL_BUF_SIZE];         /* for 2channel audio */


static ALIGNED4 uint8_t i2s0_stream_dma_buf[I2S0_DMA_BUFFER_SIZE];
static ALIGNED4 uint8_t i2s1_stream_dma_buf[I2S1_DMA_BUFFER_SIZE];
static uint32_t count_i2s0 = 0;
static uint32_t count_i2s1 = 0;

static VOW_AUDIO_CFG rf_out_audio_cfg;
static VOW_AUDIO_CFG local_out_i2s_audio_cfg;
static int8_t slave_vsess_id[VOWLAN_RF_OUTPUT_NUM] = {0};
static int8_t master_vsess_id = -1;

static void i2s_audio_init(enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T depth);
/*
    8 channel i2s data formate
        data0 L | data0 R |data1 L | data1 R |data2 L | data2 R |data3 L | data3 R

data0   data0 L | data0 R
data1   data1 L | data1 R
data2   data2 L | data2 R
data3   data3 L | data3 R
*/
//#define I2S_DATA_DEBUG_PATTEN

#ifdef I2S_DATA_DEBUG_PATTEN
static uint8_t dump_flags = 1;
#endif

__attribute__((weak)) void vow_session_updata(VOW_DEVICE *vodev, SceneParam_t *sceneparam)
{

    uint8_t i = 0;
    VOW_SESSION *session = NULL;
    for (i = 0; i < sceneparam->rf_tx_number; i++) {
        session = vow_get_session(i);
        if ((slave_vsess_id[i] != -1) && (session == NULL)) {   /* dev off line -> reconnection */
            slave_vsess_id[i] = vow_session_alloc(vodev, &rf_out_audio_cfg, VOW_SOURCE_USB, VOW_DEST_WIFI);
            if (slave_vsess_id[i] < 0) {
                TRACE(0, "%s:%d,vow_session_alloc fail, slave_vsess_id[%d]=%d", __func__, __LINE__,i, slave_vsess_id[i]);
                break;
            }
            TRACE(0, "slave_vsess_id[%d]:%d", i, slave_vsess_id[i]);
        }
    }
}

void wi2s_init(VOW_DEVICE *vodev, SceneParam_t *sceneparam)
{
    int i = 0;

    if (!vodev) {
        TRACE(0, "wi2s_init fail, vodev error");
        return;
    }

    /* net audio session alloc */
    if (sceneparam->output_device & VOW_OUTPUT_WIFI) {
        rf_out_audio_cfg.sample_rate = sceneparam->sample_freq;
        rf_out_audio_cfg.sample_depth = sceneparam->sample_depth;
        
        /* play retardation
        must be a multiple of dma_interval, otherwise the PID error will be significant.*/
        rf_out_audio_cfg.delay = sceneparam->play_interval * VOW_BEAT_TIME_NUM;

        rf_out_audio_cfg.mute_state = 0;
        rf_out_audio_cfg.channel_num = sceneparam->play_ch_num;
        rf_out_audio_cfg.vol = 15;
        rf_out_audio_cfg.burst_size = 1;

        for (i = 0; i < sceneparam->rf_tx_number; i++) {
            slave_vsess_id[i] = -1;
            slave_vsess_id[i] = vow_session_alloc(vodev, &rf_out_audio_cfg, VOW_SOURCE_IIS, VOW_DEST_WIFI);
            if (slave_vsess_id[i] < 0) {
                TRACE(0, "%s:%d, vow_session_alloc fail, wi2s_tran_vsess_id[%d]=%d", __func__, __LINE__, i, slave_vsess_id[i]);
                goto FAIL;
            }
            TRACE(0, "wi2s_tran_vsess_id[%d]:%d", i, slave_vsess_id[i]);
        }
    }

    /* local audio session alloc */
    if ((sceneparam->output_device & VOW_OUTPUT_IIS) || (sceneparam->output_device & VOW_OUTPUT_DAC)) {
        local_out_i2s_audio_cfg.sample_rate = sceneparam->sample_freq;
        local_out_i2s_audio_cfg.sample_depth = sceneparam->sample_depth;
        local_out_i2s_audio_cfg.delay = sceneparam->play_interval * VOW_BEAT_TIME_NUM;      /* paly retardation */

        local_out_i2s_audio_cfg.mute_state = 0;
        local_out_i2s_audio_cfg.channel_num = sceneparam->play_ch_num;
        local_out_i2s_audio_cfg.vol = 15;
        local_out_i2s_audio_cfg.burst_size = 1;

        if (sceneparam->output_device & VOW_OUTPUT_IIS)
            master_vsess_id = vow_session_alloc(vodev, &local_out_i2s_audio_cfg, VOW_SOURCE_IIS, VOW_DEST_IIS);
        else if (sceneparam->output_device & VOW_OUTPUT_DAC)
            master_vsess_id = vow_session_alloc(vodev, &local_out_i2s_audio_cfg, VOW_SOURCE_IIS, VOW_DEST_DAC);

        if (master_vsess_id < 0) {
            TRACE(0, "%s:%d, vow_session_alloc fail", __func__, __LINE__);
            goto FAIL;
        }
        TRACE(0, "master_vsess_id: %d", master_vsess_id);
    }

    i2s_audio_init(sceneparam->sample_freq, sceneparam->sample_depth);
    return;

FAIL:
    if (sceneparam->output_device & VOW_OUTPUT_WIFI) {
        for (i = 0; i < sceneparam->rf_tx_number; i++) {
            if (slave_vsess_id[i] >= 0) {
                vow_session_free(slave_vsess_id[i]);
                slave_vsess_id[i] = -1;
            }
        }
    }

    if (master_vsess_id >= 0) {
        vow_session_free(master_vsess_id);
        master_vsess_id = -1;
    }

    return;

}

void vow_audio_4ch_32bit_to_24bit(void)
{
    POSSIBLY_UNUSED uint8_t* i2s0_data01_ptr = (uint8_t*)i2s0_data01; /* for 4channel auido */
    POSSIBLY_UNUSED uint8_t* i2s0_data23_ptr = (uint8_t*)i2s0_data23; /* for 4channel auido */
    uint32_t temp_len= 0, len = 2 * I2S0_CHANNEL_DAT_SIZE;
    uint8_t* ptr_32bit_2_24bit = NULL;

    //convert 32bit to 24bit 4ch audio
    temp_len = len;
    vow_stereo_convert_32bit_to_24bit(i2s0_data01_ptr, &temp_len, &ptr_32bit_2_24bit, 4);
    memset(i2s0_data01_ptr, 0, temp_len);
    memcpy(i2s0_data01_ptr, ptr_32bit_2_24bit, temp_len);

    temp_len = len;
    vow_stereo_convert_32bit_to_24bit(i2s0_data23_ptr, &temp_len, &ptr_32bit_2_24bit, 4);
    memset(i2s0_data23_ptr, 0, temp_len);
    memcpy(i2s0_data23_ptr, ptr_32bit_2_24bit, temp_len);
}

void vow_audio_2ch_32bit_to_24bit(void)
{
    POSSIBLY_UNUSED uint8_t* i2s1_data0_ptr = (uint8_t*)i2s1_ch;      /* for 2channel auido */
    uint32_t temp_len= 0, len = 2 * I2S0_CHANNEL_DAT_SIZE;
    uint8_t* ptr_32bit_2_24bit = NULL;

    temp_len = len / 2;
    vow_stereo_convert_32bit_to_24bit(i2s1_data0_ptr, &temp_len, &ptr_32bit_2_24bit, 2);
    memcpy(i2s1_data0_ptr, ptr_32bit_2_24bit, temp_len);
}

static void master_send_4ch_data_2_slave(uint64_t tsf)
{
    POSSIBLY_UNUSED VOW_SESSION *session = NULL;
    POSSIBLY_UNUSED uint32 i = 0;
    POSSIBLY_UNUSED SceneParam_t *sceneparam = vow_get_scene_param();

#ifdef SEND_SPLIT_4CH
    uint16_t len_24bit = ((I2S0_CHANNEL_DAT_SIZE / 4) * 3 );//bit0-14 for lenth, bit 15 frag flags,default 0
    uint16_t len_temp = 0;
#else
    uint16_t len_24bit = ((I2S0_CHANNEL_DAT_SIZE / 4) * 3 * 2);//bit0-14 for lenth, bit 15 frag flags,default 0
#endif

    vow_audio_4ch_32bit_to_24bit();

    for (i = 0; i < sceneparam->rf_tx_number; i++) {
        session = vow_get_session(i);
        if (session == NULL) {
            TRACE(0,"%s, session[%d] is NULL", __func__, i);
            continue;
        }

        if (session->audio_channel == VOW_CHANNEL_FL) {
            vow_session_input(slave_vsess_id[i], (uint8_t *)i2s0_data01, len_24bit, &tsf);
            session->seq_num++;
#ifdef SEND_SPLIT_4CH
            len_temp = len_24bit | (1 << 15);
            vow_session_input(slave_vsess_id[i], (uint8_t *)i2s0_data01 + len_24bit, len_temp, &tsf);
            session->seq_num++;
            len_temp = 0;
#endif
        }

        if (session->audio_channel == VOW_CHANNEL_FR) {
            vow_session_input(slave_vsess_id[i], (uint8_t *)i2s0_data23, len_24bit, &tsf);
            session->seq_num++;
#ifdef SEND_SPLIT_4CH
            len_temp = len_24bit | (1 << 15);
            vow_session_input(slave_vsess_id[i], (uint8_t *)i2s0_data23 + len_24bit, len_temp, &tsf);
            session->seq_num++;
            len_temp = 0;
#endif
        }
    }
}

static void master_send_2ch_data_2_slave(uint64_t tsf)
{
    POSSIBLY_UNUSED VOW_SESSION *session = NULL;
    POSSIBLY_UNUSED uint32 i = 0;
    POSSIBLY_UNUSED SceneParam_t *sceneparam = vow_get_scene_param();
    uint16_t len_24bit = ((I2S0_CHANNEL_DAT_SIZE / 4) * 3);//bit0-14 for lenth, bit 15 frag flags,default 0
    uint16_t len_temp = 0;

    vow_audio_2ch_32bit_to_24bit();

    for (i = 0; i < sceneparam->rf_tx_number; i++) {
        session = vow_get_session(i);
        if (session == NULL) {
            TRACE(0,"%s, session[%d] is NULL", __func__, i);
            continue;
        }

        if (session->audio_channel == VOW_CHANNEL_FC) {
            vow_session_input(slave_vsess_id[i], (uint8_t *)i2s1_ch, len_24bit, &tsf);
            session->seq_num++;
        }
    }
}

static void i2s0_split_2ch4_data(uint8_t *buf, uint32_t len)
{
    POSSIBLY_UNUSED uint32_t* i2s0_data01_ptr = (uint32_t*)i2s0_data01;/* for 4channel auido */
    POSSIBLY_UNUSED uint32_t* i2s0_data23_ptr = (uint32_t*)i2s0_data23;/* for 4channel auido */
    uint32_t* dma_ptr = (uint32_t*)buf;
    int i = 0;
    int sample_count = 0;

    sample_count = len / (I2S0_CHANNEL_NUM * sizeof(uint32_t));

#ifdef I2S_DATA_DEBUG_PATTEN
    sample_count = I2S0_CHANNEL_BUF_SIZE / (I2S0_CHANNEL_NUM * sizeof(uint32_t));
    uint32_t* ptr  = (uint32_t*)dma_ptr;
    for (i = 0; i < sample_count; i++) {
        *ptr++ = 11; //data0 L
        *ptr++ = 12; //data0 R
        *ptr++ = 22; //data1 L
        *ptr++ = 23; //data1 R

        *ptr++ = 33; //data2 L
        *ptr++ = 34; //data2 R
        *ptr++ = 44; //data3 L
        *ptr++ = 45; //data3 R
    }
#endif

    for (i = 0; i < sample_count; i++) {
        //FL 4ch data
        memcpy((void*)i2s0_data01_ptr, (void*)dma_ptr, sizeof(int)*4);
        i2s0_data01_ptr += 4;//data0 L R data1 L R
        dma_ptr += 4;

        //FR 4ch data
        memcpy((void*)i2s0_data23_ptr, (void*)dma_ptr, sizeof(int)*4);
        i2s0_data23_ptr += 4;//data2 L R data3 L R
        dma_ptr += 4;
    }

#ifdef I2S_DATA_DEBUG_PATTEN
    if (dump_flags) {
        dump_flags = 0;
        i2s0_data01_ptr = (uint32_t*)i2s0_data01;/* for 4channel auido */
        i2s0_data23_ptr = (uint32_t*)i2s0_data23;/* for 4channel auido */
        TRACE(0,"data0 L = %u data0 R =%u", i2s0_data01_ptr[0], i2s0_data01_ptr[1]);
        TRACE(0,"data1 L = %u data1 R =%u", i2s0_data01_ptr[2], i2s0_data01_ptr[3]);
        TRACE(0,"data2 L = %u data2 R =%u", i2s0_data23_ptr[0], i2s0_data23_ptr[1]);
        TRACE(0,"data3 L = %u data3 R =%u", i2s0_data23_ptr[2], i2s0_data23_ptr[3]);
    }
#endif
}

static uint32_t i2s0_stream_dma_callback(uint8_t *buf, uint32_t len)
{

    uint64_t dma_tsf = hal_wifitsf_dma_time_get();

    //TRACE(0, "## count_i2s0 %u tsf = %u ", count_i2s0, (uint32_t)(dma_tsf & 0xffffffff));

    i2s0_split_2ch4_data(buf, len);

    //send data to slave
    master_send_4ch_data_2_slave(dma_tsf + rf_out_audio_cfg.delay);

    count_i2s0++;
    return 0;
}

POSSIBLY_UNUSED  ALIGNED4 uint8_t i2s1_out_0[I2S1_CHANNEL_BUF_SIZE];    /* for 2channel auido */
POSSIBLY_UNUSED  ALIGNED4 uint8_t i2s1_out_1[I2S1_CHANNEL_BUF_SIZE];    /* for 2channel auido */
/*8 channel i2s data formate
    data0 L | data0 R  |data1 L  | data1 R  |data2 L | data2 R|data3 L | data3 R......
    data0   data0 L | data0 R
    data1   data1 L | data1 R
    data2   data2 L | data2 R
    data3   data3 L | data3 R
*/
static int start_L = 2, start_R = 3;
static void i2s1_split_2ch_data(uint8_t *buf, uint32_t len)
{
    POSSIBLY_UNUSED uint32_t* ptr1 = (uint32_t*)i2s1_out_0; /* for 2channel auido */
    POSSIBLY_UNUSED uint32_t* ptr2 = (uint32_t*)i2s1_out_1; /* for 2channel auido */
    memset(i2s1_out_0, 0x00, I2S1_CHANNEL_BUF_SIZE);
    memset(i2s1_out_1, 0x00, I2S1_CHANNEL_BUF_SIZE);
    int sample_count = 0;
    sample_count = len / (4 * sizeof(uint32_t));

    /* test data*/
    // uint32_t* ptr_dump = (uint32_t*) buf;
    // TRACE(0, "dma");
    // for (int i = 0; i < 8; i++) {
    //     TRACE(0, "buf[%d]=0x%x", i, ptr_dump[i]);
    // }
    // ptr_dump[2] = 0x123456;
    // ptr_dump[3] = 0x789abc;
    // ptr_dump[6] = 0xa0a0a0;
    // ptr_dump[7] = 0xdefdef;
    // TRACE(0, "\r\n end \r\n");

    uint32_t* dma_ptr = (uint32_t*)buf;
    for (int j = 0; j < sample_count; j++) {
        //FL 2ch data
        memcpy((void*)ptr1, dma_ptr, sizeof(int)*2);
        ptr1 += 2;//data0 L R
        dma_ptr += 2;

        //FR 2ch data
        //*dma_ptr = start_L;
        //*(dma_ptr + 1) = start_R;
        memcpy((void*)ptr2, dma_ptr, sizeof(int)*2);
        ptr2 += 2;//data1 L R
        dma_ptr += 2;

        //start_L += 2;
        //start_R += 2;
    }

    memcpy(i2s1_ch, i2s1_out_1, I2S1_CHANNEL_BUF_SIZE);
}


static uint32_t i2s1_stream_dma_callback(uint8_t *buf, uint32_t len)
{
    uint64_t dma_tsf = hal_wifitsf_dma_time_get();
    //TRACE(0, "## count_i2s1 %u tsf = %u", count_i2s1, (uint32_t)(dma_tsf & 0xffffffff));
    count_i2s1++;

    i2s1_split_2ch_data(buf, len);
    master_send_2ch_data_2_slave(dma_tsf + rf_out_audio_cfg.delay);

    return 0;
}

static void i2s_audio_init(enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T depth)
{
        struct AF_STREAM_CONFIG_T stream_cfg;
        memset(&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));

        stream_cfg.bits = depth;
        stream_cfg.sample_rate = sample_rate;

        /* for I2S0 need set channel to 8 */
        stream_cfg.channel_num = AUD_CHANNEL_NUM_8;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 |
                                AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH3 |
                                AUD_CHANNEL_MAP_CH4 | AUD_CHANNEL_MAP_CH5 |
                                AUD_CHANNEL_MAP_CH6 | AUD_CHANNEL_MAP_CH7);

        stream_cfg.data_ptr = i2s0_stream_dma_buf;
        stream_cfg.data_size = I2S0_DMA_BUFFER_SIZE;
        stream_cfg.handler = i2s0_stream_dma_callback;
        stream_cfg.device = I2S0_AUD_DEV;
        stream_cfg.io_path = AUD_IO_PATH_NULL;
        stream_cfg.vol = 15;
        af_stream_open(I2S0_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);

        memset(&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));

        stream_cfg.bits = depth;
        stream_cfg.sample_rate = sample_rate;

        /* for I2S1 need set channel to 2 */
        stream_cfg.channel_num = AUD_CHANNEL_NUM_4;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 |
                                                            AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH3);
        stream_cfg.data_ptr = i2s1_stream_dma_buf;
        stream_cfg.data_size = I2S1_DMA_BUFFER_SIZE;
        stream_cfg.handler = i2s1_stream_dma_callback;
        stream_cfg.device = I2S1_AUD_DEV;
        stream_cfg.io_path = AUD_IO_PATH_NULL;
        stream_cfg.vol = 15;
        af_stream_open(I2S1_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
}

static bool i2s_capture_start = false;
void vow_i2s_capture_start(void)
{
    if (i2s_capture_start == true)
        return;

    uint64_t tsf_init = 0;
    uint32_t low_tsf = 0;
    uint32_t hig_tsf = 0;
#if 0
    volatile uint32_t * i2s0_trg = (volatile uint32_t*)0x4000f1d4;
    volatile uint32_t * i2s0_cfg = (volatile uint32_t*)0x4000f1c8;
    volatile uint32_t * i2s1_trg = (volatile uint32_t*)0x400171d4;
#endif

    // hal_wifitsf_enable();
    // hal_wifitsf_timer_set(65536);

    //i2s clk trigger config
#if 0
    *i2s0_trg = 0x70;
    *i2s1_trg = 0x70;
    *i2s0_cfg |= (1 << 3);
#endif

    //i2s rx trigger config
    hal_i2s_rx_sync_enable(HAL_I2S_ID_0, HAL_I2S_SYNC_TYPE_WIFI);
    hal_i2s_rx_sync_enable(HAL_I2S_ID_1, HAL_I2S_SYNC_TYPE_WIFI);

    tsf_init = hal_wifitsf_timer_get() + 1000*1000*5;
    //TRACE(0,"i2s trigger init tsf = %u i2s0 0x4000f1d4 =0x%0x i2s1 0x400171d4 = 0x%0x", (uint32_t)tsf_init, *i2s0_trg, *i2s1_trg);

    hal_wifitsf_set_trigger_time(tsf_init);

    af_stream_dma_tc_irq_enable(I2S0_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_dma_tc_irq_enable(I2S1_STREAM_ID, AUD_STREAM_CAPTURE);

    af_set_priority(AF_USER_WIFI, osPriorityRealtime);

    af_stream_start(I2S0_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_start(I2S1_STREAM_ID, AUD_STREAM_CAPTURE);

    i2s_capture_start = true;
}

void vow_i2s_capture_stop(void)
{
    if (i2s_capture_start == false)
        return;

    af_stream_dma_tc_irq_disable(I2S0_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_dma_tc_irq_disable(I2S1_STREAM_ID, AUD_STREAM_CAPTURE);

    af_stream_stop(I2S0_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_stop(I2S1_STREAM_ID, AUD_STREAM_CAPTURE);
    i2s_capture_start = false;
}


static void i2s_sync_test_task(void const *pArg)
{
    uint64_t tsf_init = 0;
    uint32_t low_tsf = 0;
    uint32_t hig_tsf = 0;
    //volatile uint32_t * i2s0_trg = (volatile uint32_t*)0x4000f1d4;
    //volatile uint32_t * i2s0_cfg = (volatile uint32_t*)0x4000f1c8;
    //volatile uint32_t * i2s1_trg = (volatile uint32_t*)0x400171d4;

    hal_wifitsf_enable();
    hal_wifitsf_timer_set(65536);

    i2s_audio_init(AUD_SAMPRATE_48000, AUD_BITS_24);

#if 0
    *i2s0_trg = 0x70;
    *i2s1_trg = 0x70;
    *i2s0_cfg |= (1 << 3);
#endif

    tsf_init = hal_wifitsf_timer_get() + 1000*1000*10;
    //TRACE(0,"i2s trigger init tsf = %u i2s0 0x4000f1d4 =0x%0x i2s1 0x400171d4 = 0x%0x", (uint32_t)tsf_init, *i2s0_trg, *i2s1_trg);

    hal_wifitsf_set_trigger_time(tsf_init);

    af_stream_dma_tc_irq_enable(I2S0_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_dma_tc_irq_enable(I2S1_STREAM_ID, AUD_STREAM_CAPTURE);

    af_set_priority(AF_USER_WIFI, osPriorityRealtime);
    af_stream_start(I2S0_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_start(I2S1_STREAM_ID, AUD_STREAM_CAPTURE);

    while (1) {
        osDelay(10000);
    }
}

#define VOWLAN_MAIN_THREAD_STACK_SIZE               (8 * 1024)
static osThreadId i2s_sync_tid = NULL;
osThreadDef(i2s_sync_test_task, osPriorityAboveNormal, 1, VOWLAN_MAIN_THREAD_STACK_SIZE, "i2s_sync");
static void do_i2s_sync_test(int argc, char *argv[])
{
    if (i2s_sync_tid == NULL)
        i2s_sync_tid = osThreadCreate(osThread(i2s_sync_test_task), NULL);

    ASSERT(i2s_sync_tid, "%s %d fail to create i2s_sync_test task", __func__, __LINE__);
}

static uint32_t i2s0_dma_playback_data(uint8_t *buf, uint32_t len)
{
    uint64_t dma_tsf = hal_wifitsf_dma_time_get();
    //TRACE(0, "## playback count_i2s1 %u tsf = %u", count_i2s1, (uint32_t)(dma_tsf & 0xffffffff));
    count_i2s1++;

    memcpy(buf, i2s1_ch, len);

    return 0;
}


static uint32_t i2s1_dma_capture_data(uint8_t *buf, uint32_t len)
{
    uint64_t dma_tsf = hal_wifitsf_dma_time_get();
    //TRACE(0, "## capture count_i2s1 %u tsf = %u", count_i2s1, (uint32_t)(dma_tsf & 0xffffffff));
    count_i2s1++;

    i2s1_split_2ch_data(buf, len);

    return 0;
}

static void do_i2s1_in_i2s0_out_init(enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T depth)
{
    struct AF_STREAM_CONFIG_T stream_cfg;

    memset(&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));

    stream_cfg.bits = depth;
    stream_cfg.sample_rate = sample_rate;

    /* for I2S1 need set channel to 2 */
    stream_cfg.channel_num = AUD_CHANNEL_NUM_4;
    stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 |
                                                        AUD_CHANNEL_MAP_CH2 | AUD_CHANNEL_MAP_CH3);
    stream_cfg.data_ptr = i2s1_stream_dma_buf;
    stream_cfg.data_size = I2S1_DMA_BUFFER_SIZE;
    stream_cfg.handler = i2s1_dma_capture_data;
    stream_cfg.device = AUD_STREAM_USE_I2S1_SLAVE;
    stream_cfg.io_path = AUD_IO_PATH_NULL;
    stream_cfg.vol = 15;
    af_stream_open(I2S1_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);

    memset(&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));
    stream_cfg.bits = depth;
    stream_cfg.sample_rate = sample_rate;

    /* for I2S0 need set channel to 2 */
    stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    stream_cfg.data_ptr = i2s0_stream_dma_buf;
    stream_cfg.data_size = I2S0_DMA_BUFFER_SIZE / 4;//default for 8 ch buf size
    stream_cfg.handler = i2s0_dma_playback_data;
    stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
    stream_cfg.io_path = AUD_IO_PATH_NULL;
    stream_cfg.vol = 15;
    af_stream_open(I2S0_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);

    af_stream_start(I2S1_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_start(I2S0_STREAM_ID, AUD_STREAM_PLAYBACK);
}

static void do_i2s1_in_i2s0_out(int argc, char *argv[])
{
    do_i2s1_in_i2s0_out_init(AUD_SAMPRATE_48000, AUD_BITS_24);
}
// I2S test code
static const int32_t tone_1k_samp_48k[] = {
    0,
    3422,
    6785,
    10032,
    13107,
    15958,
    18536,
    20797,
    22702,
    24219,
    25321,
    25990,
    26214,
    25990,
    25321,
    24219,
    22702,
    20797,
    18536,
    15958,
    13107,
    10032,
    6785,
    3422,
    0,
    -3422,
    -6785,
    -10032,
    -13107,
    -15958,
    -18536,
    -20797,
    -22702,
    -24219,
    -25321,
    -25990,
    -26214,
    -25990,
    -25321,
    -24219,
    -22702,
    -20797,
    -18536,
    -15958,
    -13107,
    -10032,
    -6785,
    -3422,
};
static int data_channel = 0;
/*data0L data0 R data3 L data3 R | data0L data0 R data3 L data3 R | data0L data0 R data3 L data3 R*/
static uint32_t i2s0_playback_data0_data3(uint8_t *buf, uint32_t len)
{
    int sample_count = len / (sizeof(int) * 4);//sample count for 4ch 24bit
    int16_t* ptr_data = (int16_t*)tone_1k_samp_48k;
    int32_t* ptr_buf = (int32_t*)buf;
    int i = 0;

    if (data_channel == 0) {
        for (i = 0; i < sample_count; i++) {
            *ptr_buf++ = (*ptr_data << 16);//data0 L
             ptr_data++;
            *ptr_buf++ = 0;                //data0 R
            *ptr_buf++ = 0;                //data3 L
            *ptr_buf++ = 0;                //data3 R
        }
    } else if (data_channel == 1) {
        for (i = 0; i < sample_count; i++) {
            *ptr_buf++ = 0;
            *ptr_buf++ = (*ptr_data << 16);
             ptr_data++;
            *ptr_buf++ = 0;
            *ptr_buf++ = 0;
        }

    } else if (data_channel == 2) {
        for (i = 0; i < sample_count; i++) {
            *ptr_buf++ = 0;
            *ptr_buf++ = 0;
            *ptr_buf++ = (*ptr_data << 16);
             ptr_data++;
            *ptr_buf++ = 0;
        }

    } else if (data_channel == 3) {
        for (i = 0; i < sample_count; i++) {
            *ptr_buf++ = 0;
            *ptr_buf++ = 0;
            *ptr_buf++ = 0;
            *ptr_buf++ = (*ptr_data << 16);
             ptr_data++;
        }
    }
    return 0;
}

static void i2s0_playback_4ch_data0_data3(enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T depth)
{
    struct AF_STREAM_CONFIG_T stream_cfg;

    memset(&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));
    stream_cfg.bits = depth;
    stream_cfg.sample_rate = sample_rate;

    /* for I2S1 need set channel to 2 */
    stream_cfg.channel_num = AUD_CHANNEL_NUM_4;
    stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 |
                                                        AUD_CHANNEL_MAP_CH6 | AUD_CHANNEL_MAP_CH7);
    stream_cfg.data_ptr = i2s1_stream_dma_buf;
    stream_cfg.data_size = 2 * (4 * sizeof(tone_1k_samp_48k));
    stream_cfg.handler = i2s0_playback_data0_data3;
    stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
    stream_cfg.io_path = AUD_IO_PATH_NULL;
    stream_cfg.vol = 15;
    af_stream_open(I2S0_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
    af_stream_start(I2S0_STREAM_ID, AUD_STREAM_PLAYBACK);
}
void do_i2s0_playback_4ch_init(int argc, char *argv[])
{
    if (argc < 2) {
        TRACE(0,"i2s0_play_4ch num(0-3)");
    }
    data_channel = atoi(argv[1]);
    i2s0_playback_4ch_data0_data3(AUD_SAMPRATE_48000, AUD_BITS_24);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "i2s0_play_4ch", "i2s0 playback 4 channel", do_i2s0_playback_4ch_init);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "i2s_in_i2s_out", "i2s1 input i2s0 output", do_i2s1_in_i2s0_out);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "i2s_sync", "tsf trigger i2s0 i2s1", do_i2s_sync_test);
