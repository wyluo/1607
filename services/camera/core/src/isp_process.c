/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "plat_types.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "isp_input_api.h"
#include "isp_output_api.h"
#include "isp_spi_def.h"
#include "isp_uart_def.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "string.h"
#include "hal_sysfreq.h"
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "cqueue.h"
#include "hal_location.h"
// #include "smf_media_api.h"

// Isp mailbox
#define ISP_MAILBOX_NUM   10
osMailQDef (isp_mailbox, ISP_MAILBOX_NUM, MAIL_MESSAGE_BLOCK_T);
static osMailQId isp_mailbox = NULL;
static uint8_t isp_mailbox_cnt = 0;

// Isp cqueue
#define APP_ISP_DATA_LEN_BYTES      (4 + 8)
#define ISP_QUEUE_BUFF_SIZE         1024*50
static CQueue isp_queue;
static CQItemType isp_buffer[ISP_QUEUE_BUFF_SIZE];
static uint8_t read_buf[ISP_QUEUE_BUFF_SIZE];

// Global Variables
SRAM_BSS_LOC static char mp4_fname[128] = {0};
static uint32_t g_file_counter = 0;
static uint64_t smf_mp4_hd = 0;
static enum ISP_PROCESS_STATUS isp_current_status = ISP_PROCESS_NULL;
static uint32_t g_isp_timestamp = 0;
static ISP_WOKRMODE_T g_work_mode = ISP_WOKRMODE_PHOTO;
static uint16_t g_work_time = 0;

/*******************************************************************
** Cqueue operation
*********************************************************************/
static int isp_queue_init(uint8_t *buff, uint32_t len)
{
    return InitCQueue(&isp_queue, len, buff);
}

int32_t isp_queue_push(uint8_t *buff, uint32_t len)
{
    int status;
    uint32_t lock = int_lock();
    status = EnCQueue(&isp_queue, buff, len);
    if (status != CQ_OK) {
        TRACE(0, "%s error", __func__);
    }
    int_unlock(lock);
    return status;
}

void isp_queue_pop(uint8_t *buff, uint32_t len)
{
    unsigned char *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    int status;
    uint32_t lock = int_lock();
    status = PeekCQueue(&isp_queue, len, &e1, &len1, &e2, &len2);
    if (len==(len1 + len2)){
        memcpy(buff, e1, len1);
        memcpy(buff + len1, e2, len2);
        DeCQueue(&isp_queue, 0, len1);
        DeCQueue(&isp_queue, 0, len2);
    }else{
        memset(buff, 0x00, len);
        status = -1;
    }
    int_unlock(lock);
    return status;
}

void isp_get_frame_length(uint32_t* len, uint64_t* pts)
{
    unsigned char *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    unsigned int length = 0;
    uint8_t ptr[APP_ISP_DATA_LEN_BYTES];

    uint32_t lock = int_lock();

    PeekCQueue(&isp_queue, APP_ISP_DATA_LEN_BYTES, &e1, &len1, &e2, &len2);
    memcpy(ptr,e1,len1);
    memcpy(ptr+len1,e2,len2);
    *len = *(uint32_t*)ptr;
    *pts = *(uint64_t*)(ptr + 4);
    int_unlock(lock);

    return;
}

int32_t isp_get_queue_length(void)
{
    int32_t nRet = 0;

    uint32_t lock = int_lock();
    nRet = LengthOfCQueue(&isp_queue);
    int_unlock(lock);

    return nRet;
}

/*******************************************************************
** Mailbox operation
*********************************************************************/
static int isp_mailbox_init(void)
{
    TRACE(0,"spi_slave_mailbox_init");
    isp_mailbox = osMailCreate(osMailQ(isp_mailbox), NULL);
    if (isp_mailbox == NULL)  {
        TRACE(0, "Failed to Create spi_slave_mailbox\n");
        return -1;
    }
    return 0;
}

int isp_mailbox_put(MAIL_MESSAGE_BLOCK_T *msg_src)
{
    osStatus status;
    MAIL_MESSAGE_BLOCK_T *msg_p = NULL;

    msg_p = (MAIL_MESSAGE_BLOCK_T *)osMailAlloc(isp_mailbox, 0);
    if (!msg_p) {
        TRACE(0,"algo_mailbox Alloc fail,return!!!");
        return 0;
    }
    msg_p->cmd = msg_src->cmd;
    msg_p->param_len = msg_src->param_len;
    if (msg_src->param_len > 0) {
        memcpy(msg_p->param, msg_src->param, msg_src->param_len);
    }
    status = osMailPut(isp_mailbox, msg_p);
    if (osOK == status) {
        isp_mailbox_cnt++;
    }
    return (int)status;
}

int isp_mailbox_free(MAIL_MESSAGE_BLOCK_T* msg_p)
{
    osStatus status;
    status = osMailFree(isp_mailbox, msg_p);
    if (osOK == status)
        isp_mailbox_cnt--;
    return (int)status;
}

int isp_mailbox_get(MAIL_MESSAGE_BLOCK_T** msg_p, uint32_t timeout)
{
    osEvent evt;
    evt = osMailGet(isp_mailbox, timeout); // osWaitForever
    if (evt.status == osEventMail) {
        *msg_p = (MAIL_MESSAGE_BLOCK_T *)evt.value.p;
        return 0;
    }
    return -1;
}

/*******************************************************************
** file/mp4 stream operation
*********************************************************************/
#define ISP_TEST_DIR "/emmc1/photo.jpg"
static char photo_fname[128] = {0};
FILE *fs_fd;
void isp_close_file(void)
{
    if (fs_fd)
    {
        fclose(fs_fd);
        fs_fd = NULL;
    }
}

void isp_file_open(void)
{
    if (fs_fd == NULL)
    {
        sprintf(photo_fname, "/emmc1/photo_%d.jpg", g_file_counter++);
        fs_fd = fopen(photo_fname, "wb");
    }
}

void isp_mp4_muxer_start(void)
{
    // sprintf(mp4_fname, "/emmc1/media/isppro%d.mp4", g_file_counter++);
    // smf_audio_input_config_t mic_cfg;
    // memset(&mic_cfg, 0, sizeof(smf_audio_input_config_t));
    // mic_cfg.inputType = SMF_AUDIO_INPUT_MIC;
    // mic_cfg.inputMic.params.rate = 16000;
    // mic_cfg.inputMic.params.channel = 1;
    // mic_cfg.inputMic.params.bits = 16;
    // mic_cfg.inputMic.mic_channel_map = 1 << 12;
    // smf_audio_recorder_load_input(&mic_cfg);
    // smf_media_file_mux_param_t param0;
    // memset(&param0, 0, sizeof(smf_media_file_mux_param_t));
    // param0.type = SMF_MEDIA_MUX_STREAM_VIDEO | SMF_MEDIA_MUX_STREAM_AUDIO;
    // param0.audio.stream_type = SMF_MEDIA_MUX_AUDIO_STREAM_MIC;
    // param0.audio.mic.params.rate = 16000;
    // param0.audio.mic.params.channel = 1;
    // param0.audio.mic.params.bits = 16;
    // param0.audio.mic.codec = "aac";
    // param0.video.stream_type = SMF_MEDIA_MUX_VIDEO_STREAM_FUNC;
    // param0.video.func.params.width = 1920;
    // param0.video.func.params.height = 1080;
    // param0.video.func.codec = "h264";
    // param0.sink.filename = mp4_fname; //"/emmc1/final.mp4";
    // param0.sink.timestamp0 = (uint32_t)((FAST_TICKS_TO_US64(hal_fast_sys_timer64_get())) / 1000 - 1000);
    // if (!smf_mp4_hd) {
    //     smf_mp4_hd = smf_media_file_muxer_start("mp4", &param0);
    //     TRACE(0, "%s ", __func__);
    // }
    // g_isp_timestamp = FAST_TICKS_TO_MS(hal_fast_sys_timer_get());
	// TRACE(0, "%s timestamp %d", __func__, g_isp_timestamp);
    // isp_current_status = ISP_PROCESS_STARTED;
    // g_work_mode = ISP_WOKRMODE_VIDEO;
}

void isp_mp4_muxer_stop(void)
{
    if (smf_mp4_hd) {
        // smf_media_file_muxer_stop(smf_mp4_hd);
        smf_mp4_hd = 0;
    }
    isp_current_status = ISP_PROCESS_STOPPED;
    g_work_mode = ISP_WOKRMODE_NULL;
}

void isp_stream_start_cmd(void)
{
    MAIL_MESSAGE_BLOCK_T msg_p;

    msg_p.cmd = (uint8_t)CMD_SPI_REC_START;
    msg_p.param_len = 0;
    isp_mailbox_put(&msg_p);
}

/*******************************************************************
** uart/spi data handler operation
*********************************************************************/
extern int imu_priv_init(void);

static void isp_priv_init(void)
{

}

static void uart_data_handler(uint8_t cmd, uint8_t* data, uint32_t len)
{

}

static void spi_data_handler(uint8_t* data, uint32_t len)
{

}

/*******************************************************************
** Isp work operation
*********************************************************************/
ISP_WOKRMODE_T get_isp_workmode(void)
{
    return g_work_mode;
}

void set_isp_workmode(uint32_t mode)
{
    g_work_mode = (ISP_WOKRMODE_T)mode;
}

void set_isp_work_time(uint16_t time)
{
    g_work_time = time;
}

/*******************************************************************
** Isp task operation
*********************************************************************/
static void isp_task(void const *param)
{
    int status = -1;
    TRACE(0, "%s start");
    smf_mp4_hd = 0;

    while (1) {
        MAIL_MESSAGE_BLOCK_T *msg_p = NULL;
        if (isp_current_status != ISP_PROCESS_STARTED) {
            status = isp_mailbox_get(&msg_p, osWaitForever);
        } else {
            status = isp_mailbox_get(&msg_p, 10);
        }
        if (status == 0)
        {
            switch (msg_p->cmd) {
                case CMD_SPI_REC_START:
                    isp_queue_init(isp_buffer, ISP_QUEUE_BUFF_SIZE);
                    isp_mp4_muxer_start();
                    break;
                case CMD_SPI_REC_DATA: {
                        int32_t length = isp_get_queue_length();
                        TRACE(0, "%s, len %d",__func__, length);
                        isp_file_open();
                        if (length > 0) {
                            isp_queue_pop(read_buf, length);
                            if(fwrite(read_buf, 1, length, fs_fd) != length) {
                                TRACE(0, "[%s] %d fwrite %s fail: %s", __func__, __LINE__, ISP_TEST_DIR, strerror(errno));
                                fclose(fs_fd);
                                fs_fd = NULL;
                            }
                        }
                    }
                    break;
                #if 0 /* uart task operate */
                case CMD_SPI_REC_RETRY: {
                        TRACE_IMM(0, "uart rec data: %d", msg_p->param_len);
                        if (msg_p->param_len == 4) {
                            uint32_t retry_cnt = *(uint32_t *)msg_p->param;
                            TRACE_IMM(0, "retry_cnt: %d", retry_cnt);
                            isp_uart_notify_retry(retry_cnt);
                        }
                    }
                    break;
                #endif
                case CMD_UART_REC_DATA:
                    TRACE_IMM(0, "uart rec data: %d", msg_p->param_len);
                    DUMP8("%02x ", msg_p->param, msg_p->param_len);
                    if (msg_p->param[0] == 0xaa && msg_p->param[3] == 0x02 && msg_p->param[4] == 0xad && \
                        (msg_p->param[5] == 0x03 ||  msg_p->param[5] == 0xff)) {
                        // h264 stream end
                        isp_close_file();
                        isp_mp4_muxer_stop();
                    } else  if (msg_p->param[3] == 0x02 && msg_p->param[4] == 0xab && msg_p->param[5] == 0x00) {
                        // wake up isp
                        spi_slave_reset_wakeup();
                        isp_queue_init(isp_buffer, ISP_QUEUE_BUFF_SIZE);
                        TRACE_IMM(0, "%s g_work_mode %d time %d", __func__,  g_work_mode, g_work_time);
                        if (g_work_mode == ISP_WOKRMODE_PHOTO) {
                            isp_uart_send_start_photo();
                        } else {
                            isp_uart_send_start_video(g_work_time);
                            isp_mp4_muxer_start();
                        }
                    }
                    break;
                default:
                    break;
            }
            isp_mailbox_free(msg_p);
        }
        if ((g_work_mode == ISP_WOKRMODE_VIDEO) && (isp_current_status == ISP_PROCESS_STARTED)) {
            uint32_t frame_len = 0;
            uint64_t frame_pts = 0;
            isp_get_frame_length(&frame_len, &frame_pts);
            int32_t data_len = isp_get_queue_length();
            //TRACE(0, "%s, len %d, framelen %d",__func__, data_len, frame_len);
            if (data_len >= (frame_len + APP_ISP_DATA_LEN_BYTES)) {
                TRACE(0, "%s datalen %d, framelen %d frame_pts %d", __func__, data_len, frame_len, (uint32_t)(frame_pts/1000));
                isp_queue_pop(read_buf, (frame_len + APP_ISP_DATA_LEN_BYTES));
                //mp4 muxer
                #if 0
                SMF_MEDIA_MUX_STREAM_TYPE stream = SMF_MEDIA_MUX_STREAM_VIDEO;
                smf_media_push_frame_t frame;
                memset(&frame, 0, sizeof(frame));
                frame.buffer = (void*)&read_buf[APP_ISP_DATA_LEN_BYTES];
                frame.size = frame_len;
                frame.timestamp = (g_isp_timestamp + (uint32_t)(frame_pts/1000));
                #endif
                //TRACE(0, "%s, fsize %d, counter %d",__func__, fsize, frame_counter);
                if (smf_mp4_hd) {
                    // smf_media_file_muxer_push_frame(smf_mp4_hd, stream, &frame);
                }
            }
        }
    }
}

int isp_entry_init(void)
{
    //init isp priv env
    isp_priv_init();
    imu_priv_init();

    //init input layer modules and reigster callbacks
    isp_uart_init(uart_data_handler);
    isp_spi_init(spi_data_handler);

    //init output layer modules
    isp_ble_init();
    isp_wifi_init();

    //init cqueue/mailbox
    isp_mailbox_init();
    isp_queue_init(isp_buffer, ISP_QUEUE_BUFF_SIZE);

    //create process task
    osThreadAttr_t attr = {0};
    attr.stack_size = 8 * 1024;
    attr.priority = osPriorityNormal;
    attr.name = "isp_task";
    if (osThreadNew((osThreadFunc_t)isp_task, NULL, &attr) == NULL) {
        TRACE(0, "Failed to create isp_task\r\n");
    }
    return 0;
}
