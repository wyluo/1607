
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
// #include "hwtest.h"
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_usb.h"
#include "usb_cdc.h"
#include "usb_audio.h"
#include "hwtimer_list.h"
#include "apps.h"
#ifdef LOCAL_AUDIO_EARBUDS_SUPPORT
#include "cmsis.h"
#include "cmsis_os.h"
#include "eshell.h"
#include "stdlib.h"
#include "string.h"
#include "hal_usb.h"
#include "usb_host.h"
#include "hal_usbhost.h"
#include "usb_utils.h"
#include "hal_timer.h"
#include "fs/fs.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_sysfreq.h"
#include "pmu.h"
#ifdef MSD_ENABLE
#include "usb_msd.h"
#endif
#include "hal_timer.h"
#include "msd.h"
#include "hal_bootmode.h"
#include "app_local_audio_stream_handler.h"
#include "smf_local_playback.h"
#include "audio_process.h"

POSSIBLY_UNUSED static void usb_dev_env_init(void)
{
#ifdef USB_TEST_PMU_CFG
    pmu_open();
    pmu_usb_config(PMU_USB_CONFIG_TYPE_DEVICE);
#endif
#ifdef ROM_BUILD
    enum HAL_CMU_USB_CLOCK_SEL_T src;
#ifdef USB_HIGH_SPEED
    src = HAL_CMU_USB_CLOCK_SEL_PLL;
#else
#ifdef USB_CLK_SRC_24M_X2
    src = HAL_CMU_USB_CLOCK_SEL_24M_X2;
#elif defined(USB_CLK_SRC_48M)
    src = HAL_CMU_USB_CLOCK_SEL_48M;
#elif defined(USB_CLK_SRC_26M_X2)
    src = HAL_CMU_USB_CLOCK_SEL_26M_X2;
#elif defined(USB_CLK_SRC_26M_X4)
    src = HAL_CMU_USB_CLOCK_SEL_26M_X4;
#else
    src = HAL_CMU_USB_CLOCK_SEL_PLL;
#endif
#endif
    hal_cmu_usb_rom_set_clock_source(src);
#endif
}

#ifdef MSD_ENABLE
static bool app_usb_msd_handler_pin_status_check(uint32_t status)
{
    TRACE(1, "%s:%d ", __func__, status);
    hal_usb_close();
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_USB_MSD_OPERATION);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_USB_MSD_OPERATION);
//    pmu_reboot();
    app_reset();
    return 0;
}

static APP_USB_MSD_OP_HANDLER_T app_usb_msd_handler = 
{
    .pin_status_callback = app_usb_msd_handler_pin_status_check,
};
#endif

#ifndef SDMMC_ENABLE
#define SDMMC_ENABLE
#endif
/**********************usb msd start*********************************/
#ifdef EMMC_ENABLE
static msd_block_operations_t block_ops = {
    .open = msd_emmc_card_open,
    .close = msd_emmc_card_close,
    .read = msd_emmc_read,
    .write = msd_emmc_write,
    .get_info = msd_emmc_get_info,
};
#elif defined(SDMMC_ENABLE)
static msd_block_operations_t block_ops = {
    .open = sdmmc_card_open,
    .close = sdmmc_card_close,
    .read = sdmmc_read,
    .write = sdmmc_write,
    .get_info = sdmmc_get_info,
};
#else
#error "EMMC or SDMMC should be enabled for USB MSD!"
#endif

static void emmc_3p3_enable(bool en)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_gpio;
    cfg_hw_gpio.pin = HAL_IOMUX_PIN_P9_2;
    cfg_hw_gpio.function = HAL_IOMUX_FUNC_AS_GPIO;
    cfg_hw_gpio.volt = HAL_IOMUX_PIN_VOLTAGE_VIO;
    cfg_hw_gpio.pull_sel = HAL_IOMUX_PIN_NOPULL;
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&cfg_hw_gpio, 1);

    if (en) {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, 1);
    }
    else
    {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, 0);
    }
}

POSSIBLY_UNUSED static void local_music_fs_mount(void)
{
    int ret = 0;
    static uint8_t first_en = 1;
#if defined (AOS_SDMMC_PART_NUM) && (AOS_SDMMC_PART_NUM == 2)
    if (first_en) {
        ret = mount( "/dev/emmc0_1", "/data/emmc0", "fatfs", 0, "autoformat");
        if (ret != 0) {
            eshell_putstring("/data/emmc0 mount failed\r\n");
            return;
        }
        ret = mount( "/dev/emmc0_2", "/data/emmc1", "fatfs", 0, "autoformat");
        if (ret != 0) {
            eshell_putstring("/data/emmc1 mount failed\r\n");
            return;
        }
        first_en = 0;
    }
#else
    if (first_en) {
        ret = mount("/dev/emmc0",  "/data/emmc0", "fatfs", 0, "autoformat");
        if (ret != 0) {
            eshell_putstring("/data/emmc0 mount failed\r\n");
        }
        first_en = 0;
    }
#endif
}

void local_music_init(void)
{
    /*
        local mass storage init
    */
    int ret = 0;
    TRACE(0, "[%s:%d] ", __func__, __LINE__);
    #ifdef MSD_ENABLE
    uint32_t boot = hal_sw_bootmode_get();
    TRACE(0, "[%s:%d],boot:0x%08x ", __func__, __LINE__, boot);
    if(boot & HAL_SW_BOOTMODE_USB_MSD_OPERATION)
    {
        hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
        emmc_3p3_enable(true);
        ret = msd_block_ops_register(&block_ops);
        if (ret != 0) {
            TR_ERROR(0, "%s: msd blk_ops register err %d\n", __func__, ret);
        }
        usb_msd_init();
    }else
    #endif
    {
        local_music_fs_mount();
        #ifdef MSD_ENABLE
        usb_msd_raw_open(USB_MSD_API_NONBLOCKING, &app_usb_msd_handler);
        usb_msd_start();
        #endif
        app_local_audio_obj_init();
    }
}

#if defined(UTILS_ESHELL_EN) && defined(LOCAL_AUDIO_SUPPORT)

#define SMF_AF_PLAY

#ifdef SMF_CB_PLAY
static bool pb_dec_callback(void* priv, struct smf_frame_t* frm){
    TRACE(1, "[%u]%u,%p,%u", frm->index, frm->timestamp, (char*)frm->buff + frm->offset, frm->size);
    //
    frm->size = 0;
    return true;
}
#endif

static bool local_music_get_playlist(void* priv, uint32_t index, const char* filename)
{
    TRACE(0,"[%u]%s",index, filename);
    return true;
}

#ifdef SMF_AF_PLAY
static bool pb_algoStart(void* priv,void* object, smf_media_def_t* media) {
	//audio_process_open((enum AUD_SAMPRATE_T)48000,(enum AUD_BITS_T)24,(enum AUD_CHANNEL_NUM_T)2,(enum AUD_CHANNEL_NUM_T)2, 2048, NULL, 0);
	return true;
}
static bool pb_algoStop(void* priv) {
    //audio_process_close();
	return true;
}
static bool pb_algoProcess(void* priv,void* data, uint32_t size) {
	//  audio_process_run((uint8_t*)odata, cp_size);
	return true;
}
#endif

static bool mediaSupport(smf_media_t* media) {
	if(media->audio._channels > 2) return false;
#if 0
	switch (media->head._codec) {
    case FCC3('m', 'p', '3'):{
        if(media->audio._rate > 48000){
            TRACE(1,"[%s][%d]mp3 skip rate %d",__func__, __LINE__, media->audio._rate);
            return false;
        }
		break;
    }
    case FCC4('f', 'l', 'a', 'c'):{
        if( (media->audio._rate > 96000) || (media->flac._sampleBits > 24) ){
            TRACE(1,"[%s][%d]flac skip rate %d, bits %d",__func__, __LINE__, media->audio._rate, media->flac._sampleBits);
            return false;
        }
		break;
    }
    case FCC3('p', 'c', 'm'):{
        if( (media->audio._rate > 96000) || (media->pcm._sampleBits > 24) ){
            TRACE(1,"[%s][%d]wav skip rate %d, bits %d",__func__, __LINE__, media->audio._rate, media->pcm._sampleBits);
            return false;
        }
		break;
    }
	case FCC3('a', 'a', 'c'):{
		// if(media->aac._aot != SMF_AAC_AOT_LC)return false;
        if(media->audio._rate > 48000){
            TRACE(1,"[%s][%d]aac skip rate %d",__func__, __LINE__, media->audio._rate);
            return false;
        }
		break;
    }
    case FCC4('a', 'l', 'a', 'c'):{
        if( (media->audio._rate > 96000) || (media->alac._sampleBits > 24) ){
            TRACE(1,"[%s][%d]alac skip rate %d, bits %d",__func__, __LINE__, media->audio._rate, media->alac._sampleBits);
            return false;
        }
		break;
    }
    case FCC3('a', 'p', 'e'):{
		if( (media->audio._rate > 48000) || (media->ape._compressiontype > 2000) || (media->ape._sampleBits > 16) ){
            TRACE(1, "[%s][%d]ape skip rate %d, compressiontype %d, bits %d", __func__, __LINE__, media->audio._rate, media->ape._compressiontype, media->ape._sampleBits);
            return false;
        }
        break;
    }
    case FCC6('v', 'o', 'r', 'b', 'i', 's'):{
		if( media->audio._rate > 48000 ){
            TRACE(1, "[%s][%d]ogg skip rate %d", __func__, __LINE__, media->audio._rate);
            return false;
        }
        break;
    }
	default:
		TRACE(1,"codec type %s", (char*)&media->head._codec);
		return false;
	}
#endif
	return true;
}

static bool checkMedia(smf_media_def_t* media_) {
	smf_media_t* media = (smf_media_t*)media_;
	if(!media){
        TRACE(1,"[%s][%d]media is null",__func__, __LINE__);
        return false;
    }
    TRACE(1,"[%s][%d]codec type %s",__func__, __LINE__, (char*)&media->head._codec);
	if ( !mediaSupport(media)){ //sset song playback restrictions
		TRACE(1,"codec type %s", (char*)&media->head._codec);
		media->head._mflags |= SMF_MEDIA_IS_Error;  //skip this song
		return false;
	}
	return true;
}

static void pb_callback(void* priv, smf_local_playback_info_t*info) {
	//TRACE(1,"[%u,%u]%u/%u", info->evt, info->mode, info->index, info->count);
	switch (info->evt) {
	case eSmfLocalPlayerEventMusicStart:
		//TRACE(1,"start[%u]%u/%u,%s", info->mode, info->index, info->count, info->meta.url);
		break;
	case eSmfLocalPlayerEventMusicStop:
		//TRACE(1,"stop[%u]%u/%u,%s", info->mode, info->index, info->count, info->meta.url);
		break;
	case eSmfLocalPlayerEventUpdateMedia:
        TRACE(1,"eSmfLocalPlayerEventUpdateMedia");
		checkMedia(info->meta.media);
		break;
	case eSmfLocalPlayerEventUpdateMeta:
		TRACE(1,"meta[%u]%u/%u", info->mode, info->index, info->count);
		if (info->meta.title.data)TRACE(1,"title:%s",(char*)info->meta.title.data);
		if (info->meta.artist.data)TRACE(1,"artist:%s",(char*)info->meta.artist.data);
		if (info->meta.album.data)TRACE(1,"album:%s",(char*)info->meta.album.data);
		break;
	case eSmfLocalPlayerEventUpdateProgress:
        if(info->count){
            TRACE(1,"progress[%u]%u/%u/%u,/%u/%u,%u/%u"
                , info->mode, info->fileIndex, info->index, info->count
                , (info->meta.timepoint ? info->meta.timepoint->current : 0), (info->meta.timepoint ? info->meta.timepoint->end : 0)
                , (info->meta.frameindex ? info->meta.frameindex->current : 0), (info->meta.frameindex ? info->meta.frameindex->end : 0)
            );
        }
		break;
	default:
		TRACE(1,"%u[%u]%u/%u", info->evt, info->mode, info->index, info->count);
		break;
	}
}

static bool local_music_smf_playback_open(){
    static smf_local_playback_open_t pb_para;
    memset(&pb_para, 0, sizeof(pb_para));
    pb_para.config = "/data/emmc0/music.cfg";  //Record the current playback information and save it periodically
    pb_para.exts = "mp3-m4a-ogg-flac-aac-ape-wav"; //Song suffix filtering
    pb_para.mode = eSmfLocalPlayerModeSequence;  //Song playlist playback mode
    pb_para.volume = 32768;		//Default volume
    pb_para.flags = eSmfLocalPlayerFlags_Invoke;

    smf_local_playback_cb_notify_t notify;
	memset(&notify, 0, sizeof(notify));
	notify.cb = &pb_callback;
	notify.priv = 0;
	notify.cycle = 1000;
    pb_para.notify = &notify;

#ifdef SMF_AF_PLAY
    pb_para.script = 
        "overlay,overlay,0,aac=#4,mp3=#6,opus=#7,vorbis=#8,alac=#9,flac=#10;"
        "pbsvc,svc-pb,0,cfg=$0,exts=$1,mode=$2,volume=$3,flagsExtSet=$5,notify=$6,params=$7"
            ",script=[pl,pl{"
                "dem,dem,0,url=$0,startMs=$1,vol=$2,mute=$3,meta=$4,scan=#0,thread=#1,stackSize=#8192,omax=#20480,oLogTimestamp=#0;"
                "dec,dec,dem;"
                "fmt,fmt-pcm,dec,rate=$6,ch=$7,bits=$8;"
                "fbuf,buffer-frm,fmt,omax=$9;"
                "algo,filter-cb,fbuf,cb=$5;"
                "buff,buffer-frm,algo,omax=#7680;"
                "vol,filter-volume,buff,imax=#7680,omax=#7680;"
                "af,sink-af,vol,dms=#200,devid=#2"
                "},sts=#2"
        "]"
        ",sts=#1";
    smf_local_playback_params_t paras;
	memset(&paras, 0, sizeof(paras));
	smf_local_playback_cb_t algo;
	memset(&algo, 0, sizeof(algo));
	//
    pb_para.params = &paras;
	paras.cb = &algo;
	paras.params[0] = 48000;    //6
	paras.params[1] = 2;        //7
	paras.params[2] = 32;       //8
    paras.params[3] = 8192;     //9 algo input size
  
    algo.priv = 0;
	algo.start = &pb_algoStart;
	algo.stop = &pb_algoStop;
	algo.proc = &pb_algoProcess;
#endif
#ifdef SMF_CB_PLAY
    pb_para.script = 
        "overlay,overlay,0,mp3=#6;"
        "pbsvc,svc-pb,0,cfg=$0,exts=$1,mode=$2,volume=$3,flagsExtSet=$5,notify=$6,params=$7"
			",script=[pl,pl{"
				"dem,dem,0,url=$0,startMs=$1,vol=$2,mute=$3,meta=$4,scan=#0,thread=#1,stackSize=#8192,omax=#20480,oLogTimestamp=#0;"
				"dec,dec,dem;"
				"fmt,fmt-pcm,dec,rate=$6,ch=$7,bits=$8;"
                "fbuf,buffer-frm,fmt,omax=$9;"
				"sink,sink-cb,fbuf,cb=$5;"
				"},sts=#2]"
        ",sts=#1";
    smf_local_playback_params_t paras;
	memset(&paras, 0, sizeof(paras));
	smf_local_playback_cb_t output;
	memset(&output, 0, sizeof(output));
    pb_para.params = &paras;
	paras.cb = &output;
	paras.params[0] = 48000;    //6
	paras.params[1] = 2;        //7
	paras.params[2] = 32;       //8
    paras.params[3] = 4096;     //9 //output size

    output.priv = 0;//set customer callback priv data
	output.output = &pb_dec_callback;

#endif
    bool pbret = smf_local_playback_open(&pb_para);
    if(!pbret){
        TR_ERROR(0, "smf_local_playback_open error\n");
        return false;
    }
    //
#if 1
    //1 use patch and scan_folder
    const char* music_path = "/data/emmc0/";
    pbret = smf_local_playback_folder_scan(music_path, false); //if or not recursion
    if(!pbret){
        TR_ERROR(0, "smf_local_playback_scan_folder error\n");
        return false;
    }
#endif
#if 0
    //2 use playlist buffer
    char* playlist = 
        "/data/emmc0\n"
		"48000x2.aac\n"
		"Dream_It_Possible.mp3\n"
		"313113.ogg\n"
        ;
    pbret = smf_local_playback_load_playlist(playlist);
    if(!pbret){
        TR_ERROR(0, "smf_local_playback_load_playlist error\n");
        return false;
    }
#endif
#if 0
    //3 use playback.lst file
    char playlist_file = "/data/emmc0/playback.lst";
	pbret = smf_local_playback_load_playlist_file(playlist_file);
    if(!pbret){
        TR_ERROR(0, "smf_local_playback_load_playlist_file error\n");
        return false;
    }
#endif
    return true;
}

static void local_music(int argc, char *argv[])
{
    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("   local_music start/stop\r\n");
        return;
    }
    TRACE(0, "[%s:%d],cmd:%s ", __func__, __LINE__, argv[1]);
    if (strncmp(argv[1], "enter_local", strlen("enter_local")) == 0) {
        app_local_audio_enter_local_mode();
        local_music_smf_playback_open();
    } else if(strncmp(argv[1], "exit_local", strlen("exit_local")) == 0) {
        app_local_audio_exit_local_mode();
        smf_local_playback_close();
    } else if(strncmp(argv[1], "start", strlen("start")) == 0) {
        app_local_audio_play_song();
    } else if(strncmp(argv[1], "pause_no_exit", strlen("pause_no_exit")) == 0) {
        app_local_audio_pause_song_without_exit_local_mode();
    } else if(strncmp(argv[1], "stop_no_exit", strlen("stop_no_exit")) == 0) {
        app_local_audio_stop_song_without_exit_local_mode();
    } else if(strncmp(argv[1], "next", strlen("next")) == 0) {
        app_local_audio_play_next_song();
    } else if(strncmp(argv[1], "prev", strlen("prev")) == 0) {
        app_local_audio_play_prev_song();
    } else if(strncmp(argv[1], "pause_exit", strlen("pause_exit")) == 0) {
        app_local_audio_request_to_pause_and_exit_local_mode();
        smf_local_playback_close();
    } else if(strncmp(argv[1], "stop_exit", strlen("stop_exit")) == 0) {
        app_local_audio_request_to_stop_and_exit_local_mode();
        osDelay(100);
        smf_local_playback_close();
    } else if(strncmp(argv[1], "set_mode", strlen("set_mode")) == 0) {
        if(argv[2])smf_local_playback_set_mode(atoi(argv[2]));
    } else if(strncmp(argv[1], "set_vol", strlen("set_vol")) == 0) {
        smf_local_playback_set_volume(atoi(argv[2])); //0-32768
    } else if(strncmp(argv[1], "get_list", strlen("get_list")) == 0) {
        smf_local_playlist_cb_t cb;
        cb.priv = 0;
        cb.cb = &local_music_get_playlist;
        smf_local_playback_get_playlist_with_callback(&cb);
    }else if(strncmp(argv[1], "switch", strlen("switch")) == 0) {
        smf_local_playback_switch_to_index(atoi(argv[2]));
    }
    
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_UNIT_TEST, "local_music", "the local music test",
                   local_music);
#endif

#endif
