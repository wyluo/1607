/*******************************************************************************
 * @file  knowles_vs.c
 *
 * @brief This file contains IA61x vs releated functions
 *
 * @see also knowles_uart.h
 *
 * @copyright
 * Copyright  Knowles Corporation. All rights reserved.
 *
 ******************************************************************************/
#include "knowles_smart_mic.h"
#include "knowles_uart.h"
#include "knowles_vs.h"

/* this is for getting the file data from the memory */
uint8 *file_read;

static int8 iacore_vs_write_keywords();
static int8 iacore_wakeup();
static void iacore_poweroff_chip();
static void uint8_array_to_uint32(uint8* b8,uint32* b32);


#define IA_DBG_RDB_ID           13
#define IA_READ_DATA_BLOCK                 0x802E0000

//#define FW_CRASH_DUMP

#ifdef FW_CRASH_DUMP
/* Sends RDB ID to fw and gets data block size from the response */
int iacore_get_rdb_size(int id)
{
    int rc;
    int size;
    uint32_t resp;
    uint32_t cmd = IA_READ_DATA_BLOCK | (id & 0xFFFF);

    rc = iacore_uart_cmd(cmd, &resp);
    KNOWLES_SMART_MIC_DEBUG("%s(): rdb cmd:0x%x resp:0x%x\n", __func__, cmd, resp);
    if (rc < 0) {
        KNOWLES_SMART_MIC_DEBUG("%s(): failed rc = %d",__func__);
        return rc;
    }

    if ((resp & 0xFFFF0000) != IA_READ_DATA_BLOCK) {
        KNOWLES_SMART_MIC_DEBUG("Invalid response received: 0x%08x", resp);
        return -1;
    }

    size = resp & 0xFFFF;
    if (size == 0 || size % 4 != 0) {
        KNOWLES_SMART_MIC_DEBUG("Read Data Block with invalid size:%d", size);
        return -1;
    }

    return size;
}

int iacore_datablock_read(void *buf, uint32_t len)
{
    int rc;

    rc = iacore_uart_read(buf, len);
    if (rc < 0) {
        KNOWLES_SMART_MIC_DEBUG("%s() failed! %d",__func__, rc);
        return rc;
    }

    return len;
}


static void iacore_rdb()
{
    int rdb_size= 0,i=0;
    uint8 buf[8];
    
    KNOWLES_SMART_MIC_DEBUG("\n\n\nDEBUG_INFO\n\n\n");

    rdb_size = iacore_get_rdb_size(IA_DBG_RDB_ID); 

    for(i=0;i<rdb_size;i=i+8)
    {
        iacore_datablock_read(buf,8);
        KNOWLES_SMART_MIC_DEBUG("%d %x %x %x %x   %x %x %x %x\n",i,buf[0],buf[1],buf[2],buf[3],buf[4],buf[5],buf[6],buf[7]);
    }

    KNOWLES_SMART_MIC_DEBUG("\n\n\nDEBUG_INFO_END\n\n\n");

}
#endif
int8 iacore_get_power_state()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    return iacore->fw_state;
}
int8 iacore_uart_cmd(uint32 cmd, uint32 *resp)
{
    uint8 command[4],response[4];
    int8 retry = IA_MAX_RETRIES + 1,err = 0;
    bool sr;

    sr = ((cmd & IA_NONRESPONSE_CMD) != 0)? TRUE : FALSE;

    *resp = 0;
    uint32_to_uint8_array(cmd,command);
    err = iacore_uart_write(command, sizeof(command));
    if (err || sr)
        goto cmd_exit;

    do {
        msleep(5);
        err = iacore_uart_read(response, sizeof(response));
        uint8_array_to_uint32(response,resp);
        if (err) {
            KNOWLES_SMART_MIC_DEBUG("%s: uart_read() fail %d\n", __func__, err);
        } else if ((*resp & IA_ILLEGAL_CMD) == IA_ILLEGAL_CMD) {
            KNOWLES_SMART_MIC_DEBUG("%s: illegal command 0x%08lx\n",
                __func__, cmd);
            err = -EINVAL;
#ifdef FW_CRASH_DUMP
            iacore_rdb();
#endif
            /* Calibrate the UART if host receives some unexpected
             * response from the chip */
            goto cmd_exit;
        } else if (*resp == IA_NOT_READY) {
            KNOWLES_SMART_MIC_DEBUG("%s: iacore_uart_read() not ready\n", __func__);
            err = -EBUSY;
        } else {
            goto cmd_exit;
        }
        --retry;
    } while (retry != 0);

#ifdef FW_CRASH_DUMP
    iacore_rdb();
#endif

cmd_exit:
    KNOWLES_SMART_MIC_DEBUG("%s: cmd=0x%08lx resp=0x%08lx sr=%d\n", __func__, cmd, *resp, sr);
    return err;
}

void uint32_to_uint8_array(uint32 b32,uint8* b8)
{
    b8[0] = b32 >> 24 & 0xFF;
    b8[1] = b32 >> 16 & 0xFF;
    b8[2]=  b32 >> 8 & 0xFF;
    b8[3] = b32 &0xFF;
}

static void uint8_array_to_uint32(uint8* b8,uint32* b32)
{
    (*b32) = b8[0];
    (*b32) = ((*b32) << 8) | b8[1];
    (*b32) = ((*b32) << 8) | b8[2];
    (*b32) = ((*b32) << 8) | b8[3];
}

static void iacore_poweroff_chip()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();

    iacore_power_ctrl(IA_POWER_OFF);
    iacore->fw_state = POWER_OFF;
}
static int8 iacore_configure_uart()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_uart_device *iacore_uart = iacore->dev_data;
    uint8 retry = IACORE_UART_SBL_SYNC_WRITE_RETRY;
    uint8 sbl_sync_cmd[2] = {IACORE_SBL_SYNC_CMD};
    uint8 sbl_auto_det_cmd = IACORE_SBL_AUTO_DET_CMD;
    uint8 msg[4] = {0};
    int8 rc;
    uint32 POSSIBLY_UNUSED cmd = 0, rsp = 0;

    /* set Host UART speed to bootloader baud */
    iacore_configure_uart_dev(iacore_uart->baudrate_sbl, (unsigned char)UART_VM_STOP_BITS);

    iacore_uart_discard_rxbytes();

    /* write SBL SYNC BYTES 0x0000 */
    KNOWLES_SMART_MIC_DEBUG("write IACORE_SBL_SYNC_CMD = 0x%x 0x%x\n", sbl_sync_cmd[0],sbl_sync_cmd[1]);
    iacore_uart_write(sbl_sync_cmd, sizeof(sbl_sync_cmd));

    /* TODO fix the sleep */
    msleep(20);
    iacore_uart_discard_rxbytes();

    /* write SBL AUTODET BYTE 0xB7 */
    KNOWLES_SMART_MIC_DEBUG("write IACORE_SBL_AUTO_DET_CMD = 0x%02x\n", sbl_auto_det_cmd);
    rc = iacore_uart_write( &sbl_auto_det_cmd, sizeof(sbl_auto_det_cmd) );
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed sbl auto detect write %d\n", rc);
        rc = -EIO;
        goto iacore_configure_failed;
    }

    /* SBL AUTODET BYTE ACK 0xB7 */
    /* TODO fix the sleep */
    msleep(60);
    memset(msg, 0, sizeof(msg));
    retry = IACORE_UART_SBL_BOOT_ACK_RETRY;

    do {
        rc = iacore_uart_read(msg, sizeof(char));
    } while (rc && retry--);

    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed AUTO DET ack %d\n", rc);
        goto iacore_configure_failed;
    }

    KNOWLES_SMART_MIC_DEBUG("sbl auto det ack = 0x%02x", (unsigned char)msg[0]);//0xb7

    if ((unsigned char )msg[0] != IACORE_SBL_AUTO_DET_ACK) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed boot ack pattern\n");
        rc = -EIO;
        goto iacore_configure_failed;
    }

#ifdef KNOWLES_I2S_INTERFACE
    cmd = IA_I2S_AUD_DATA_PORT_CMD;
    rc = iacore_uart_cmd(cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s(): Set audio port cmd failed %d\n", __func__, rc);
    }
#endif

iacore_configure_failed:
    return rc;
}


static int8 iacore_set_active_route(bool ll_route, uint32 route)
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    uint32 cmd, rsp;
    int8 rc;

    /* set active route */
    route = route & 0xffff;
    if (ll_route == TRUE) {
        cmd = IA_SET_LL_ROUTE;
        cmd = cmd << 16 | route;
    } else {
        cmd = IA_SET_ROUTE;
        cmd = cmd << 16 | route;
    }
    rc = iacore_uart_cmd( cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("set route fail %d", rc);
    } else {
        if(ll_route == TRUE)
            iacore->low_latency_route_set = TRUE;
        iacore->active_route_set = TRUE;
    }
    return rc;
}



static int8 iacore_vs_route_preset()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_voice_sense *voice_sense = iacore->voice_sense;
    uint32 cmd, rsp, route;
    int8 rc = 0;

    if (!voice_sense) {
        KNOWLES_SMART_MIC_DEBUG("%s(): invalid private pointer\n", __func__);
        rc = -EINVAL;
        goto route_error;
    }

    cmd = IA_SET_SAMPLE_RATE;
    cmd = cmd << 16 | voice_sense->params.rate;
    rc = iacore_uart_cmd( cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s(): Set rate cmd failed %d\n", __func__, rc);
        goto route_error;
    }
    if (voice_sense->params.mode == IA_CVQ_MODE) {
#if defined (VOICEWAKE_ALGO_ID_AE)
        cmd = IA_SET_SAMPLES_PER_FRAME;
        cmd = cmd << 16 | voice_sense->params.no_of_samples_per_frame;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set frame size cmd failed %d\n", __func__, rc);
            goto route_error;
        }
#else
        cmd = IA_SET_FRAME_SIZE;
        cmd = cmd << 16 | (voice_sense->params.no_of_samples_per_frame / 16);
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set frame size cmd failed %d\n", __func__, rc);
            goto route_error;
        }
#endif
    }
    cmd = IA_SET_BUFFERED_DATA_FORMAT;
    cmd = cmd << 16 | voice_sense->params.format;
    rc = iacore_uart_cmd( cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s(): Set buffer format cmd failed %d\n", __func__, rc);
        goto route_error;
    }

    if (voice_sense->params.vad == IA_MIC_VAD) {
        route = IA_2CH_VQ_BUFFERED_PDM_IN;
    } else {
        /* No vad */
        route = IA_1CH_VQ_PDM_IN0;
    }

    rc = iacore_set_active_route(FALSE,route);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG( "%s(): Set route  %08lx failed %i\n",
            __func__, route, rc);
    }

route_error:
    return rc;
}

static int8 iacore_stop_active_route()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    uint32 cmd, rsp;
    int8 rc;

    if (iacore->active_route_set == FALSE)
        return 0;

    msleep(100);
    /* For low latency routes, just send wakeup byte to stop the route */
    if (iacore->low_latency_route_set == TRUE) {
        rc = iacore_wakeup(iacore);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("wakeup failed rc = %d\n",rc);
        }
        iacore->low_latency_route_set = FALSE;
        iacore->active_route_set      = FALSE;
        return rc;
    }

    /* stop any active route */
    cmd = IA_SET_STOP_ROUTE;
    cmd = cmd << 16 | IA_STOP_ROUTE_VALUE;
    rc = iacore_uart_cmd( cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("stop route fail %d\n", rc);
    } else {
        iacore->active_route_set = FALSE;
    }

    return rc;
}


static int8 POSSIBLY_UNUSED iacore_vs_set_algo_params(bool set)
{
    uint32 cmd, rsp;
    int8 rc = 0;

    if (set) {
        cmd = IA_SET_ALGO_PARAM_ID;
        cmd = cmd << 16 | IA_VS_PROCESSING_MODE;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param VS processing cmd fail %d\n", __func__, rc);
            goto vs_algo_param_err;
        }
        cmd = IA_SET_ALGO_PARAM;
        cmd = cmd << 16 | IA_VS_DETECT_KEYWORD;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param keyword detect cmd fail %d\n", __func__, rc);
            goto vs_algo_param_err;
        }
    } else {
        cmd = IA_SET_ALGO_PARAM_ID;
        cmd = cmd << 16 | IA_VS_ALGO_MEM_RESET;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param VS processing cmd fail %d\n",
            __func__, rc);
            goto vs_algo_param_err;
        }
        cmd = IA_SET_ALGO_PARAM;
        cmd = cmd << 16 | IA_VS_MEM_PERFORM_RESET;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param keyword detect cmd fail %d\n",
            __func__, rc);
            goto vs_algo_param_err;
        }
    }

vs_algo_param_err:
    return rc;
}


static int8 iacore_vs_configure()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_voice_sense *voice_sense = iacore->voice_sense;
    uint32 cmd, rsp;
    int8 rc;

    if (!voice_sense->kw_model_loaded) {
        if (!voice_sense->kw) {
            KNOWLES_SMART_MIC_DEBUG("%s(): no keyword stored\n", __func__);
            rc = -EINVAL;
            goto vs_config_err;
        }

#if defined (VOICEWAKE_ALGO_ID_A5)
        cmd = IA_ALGO_RESET; //algo reset command for algo ID AE
        cmd = cmd << 16 | IA_ALGO_ID_A5;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param ID cmd fail %d\n", __func__, rc);
            goto vs_config_err;
         }
#elif defined (VOICEWAKE_ALGO_ID_AE)
        cmd = IA_ALGO_RESET; //algo reset command for algo ID AE
        cmd = cmd << 16 | IA_ALGO_ID_AE;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param ID cmd fail %d\n", __func__, rc);
            goto vs_config_err;
         }
#else
        /* reset algo memory */
        rc = iacore_vs_set_algo_params(IA_ALGO_MEM_RESET);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): set algo params fail %d\n", __func__, rc);
            goto vs_config_err;
        }
#endif

        /* TODO fix the sleep */
        msleep(10);
        /* write background model and keywords files */
        rc = iacore_vs_write_keywords();
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): datablock write fail rc = %d\n", __func__, rc);
            goto vs_config_err;
        }
        voice_sense->kw_model_loaded = TRUE;

        cmd = IA_EVENT_RESPONSE_CMD;
        cmd = cmd << 16 | IA_LEVEL_TRIGGER_LOW;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param ID cmd fail %d\n", __func__, rc);
            goto vs_config_err;
        }
#if defined (VOICEWAKE_ALGO_ID_AE)
        /* Talisker Gain Commands */
        cmd = 0x803D0980;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Pre Gain cmd 0x803D0980 fail %d\n", __func__, rc);
            goto vs_config_err;
        }

        cmd = 0x803D0408; //+6dB
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Pre Gain cmd 0x803D0408 fail %d\n", __func__, rc);
            goto vs_config_err;
        }
#elif defined (VOICEWAKE_ALGO_ID_A5)
        /* Talisker Gain Commands */
        cmd = 0x803D0980;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Pre Gain cmd 0x803D0980 fail %d\n", __func__, rc);
            goto vs_config_err;
        }

        cmd = 0x803D020F; //+15dB
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Pre Gain cmd 0x803D020F fail %d\n", __func__, rc);
            goto vs_config_err;
        }

        cmd = 0x803D0408; //+6dB
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set Pre Gain cmd 0x803D0408 fail %d\n", __func__, rc);
            goto vs_config_err;
        }
#endif
#if 1
        //UART_FLOW_CONTROL
        cmd = 0x80460000; //disable headers
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Flow control enable fail %d\n", __func__, rc);
            goto vs_config_err;
        }
        
        cmd = 0x80450001; //enable flow control
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Flow control enable fail %d\n", __func__, rc);
            goto vs_config_err;
        }
#endif

    }

    /* TODO fix the Sleep */
    msleep(15);

    if(iacore->use_preset) {
        rc = iacore_stop_active_route();
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s: failed to stop active route = %d\n",
                __func__, rc);
            goto vs_config_err;
        }
        msleep(30);
        cmd = IA_SET_PRESET;
        if (voice_sense->params.mode == IA_VQ_MODE) {
            if(voice_sense->params.vad == IA_MIC_VAD)
                cmd = cmd << 16 | PRESET_VAD_ON_VQ_NO_BUFFERING;
            else
                cmd = cmd << 16 | PRESET_VAD_OFF_VQ_NO_BUFFERING;
        } else { /*CVQ MODE*/
            if(voice_sense->params.kw_preserve == IA_PRESERVE_KW) {
                if(voice_sense->params.vad == IA_MIC_VAD)
                    cmd = cmd << 16 | PRESET_VAD_ON_CVQ_KW_PRSRV;
                else
                    cmd = cmd << 16 | PRESET_VAD_OFF_CVQ_KW_PRSRV;
            } else {
                if(voice_sense->params.vad == IA_MIC_VAD)
                    cmd = cmd << 16 | PRESET_VAD_ON_CVQ_NO_KW_PRSRV;
                else
                    cmd = cmd << 16 | PRESET_VAD_OFF_CVQ_NO_KW_PRSRV;
            }
        }
        /* set preset */
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("Set Preset failed %d",rc);
            goto vs_config_err;
        } else {
            iacore->active_route_set = TRUE;
        }
    }else {
        /* Disabled buffering command as the CVQ buffer is removed from the sysconfig
         * Enable this command if we are using CVQ buffer enabled sysconfig */
        if (voice_sense->params.mode == IA_VQ_MODE) {
            cmd = IA_KW_PRESERVATION;
            cmd = cmd << 16 | IA_DISABLE_BUFFERING;
        }
        else if (voice_sense->params.kw_preserve == IA_PRESERVE_KW) {
            cmd = IA_KW_PRESERVATION;
            cmd = cmd << 16 | IA_ENABLE_PRESERVATION;
        } else {
            cmd = IA_KW_PRESERVATION;
            cmd = cmd << 16 | IA_DISABLE_PRESERVATION;
        }
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): Set keyword preserve cmd failed %d\n", __func__, rc);
            goto vs_config_err;
        }

        /* TODO fix the sleep */
        msleep(10);
        rc = iacore_vs_route_preset();
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): vs route preset fail %d\n", __func__, rc);
            goto vs_config_err;
        }

#if defined (VOICEWAKE_ALGO_ID_A5) || defined (VOICEWAKE_ALGO_ID_AE)
        //Don't Send any Algo commands
#else
        rc = iacore_vs_set_algo_params( IA_ALGO_MEM_SET);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s(): set algo params fail %d\n",
                __func__, rc);
            goto vs_config_err;
        }
#endif
     }  

    /* Set the amount of  pre roll*/
    cmd = IA_SET_PREROLL;
    cmd = cmd << 16 | ((IA_PREROLL_ENABLE << 8 ) | (( (IA_PREROLL_IN_SAMPLES + voice_sense->params.no_of_samples_per_frame -1)/ voice_sense->params.no_of_samples_per_frame) + 1)); //one frame extra as we are discarding one frame to get keyword marker
    rc = iacore_uart_cmd(cmd, &rsp);
    if (rc)
    {
        KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param VS processing cmd fail %d\n", __func__, rc);
        goto vs_config_err;
    }

#if defined (VOICEWAKE_ALGO_ID_A5) || defined (VOICEWAKE_ALGO_ID_AE)
    //Don't Send any Algo commands
#else
    cmd = IA_SET_ALGO_PARAM_ID;
    cmd = cmd << 16 | IA_OEM_SENSITIVITY;
    rc = iacore_uart_cmd(cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param VS processing cmd fail %d\n",
            __func__, rc);
        goto vs_config_err;
    }
    cmd = IA_SET_ALGO_PARAM;
    cmd = cmd << 16 | voice_sense->oem_sensitivity;;
    rc = iacore_uart_cmd(cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s(): Set Algo Param keyword detect cmd fail %d\n",
            __func__, rc);
        goto vs_config_err;
    }
#endif
vs_config_err:
    return rc;
}

static void iacore_get_algo_parameters()
{
    struct iacore_priv* POSSIBLY_UNUSED iacore = iacore_get_priv_struc();
    uint32 cmd=0, resp=0;
    int8_t rc;
    uint8 POSSIBLY_UNUSED sensitivity, gain;

    cmd = IA_GET_DIGITAL_GAIN;
    cmd = cmd << 16  | IA_ENDPOINT_ID;
    rc = iacore_uart_cmd(cmd, &resp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("get digital gain cmd failed- %d\n", rc);
        return;
    }
    gain = resp & 0x0000FFFF;

#if defined (VOICEWAKE_ALGO_ID_A5) || defined (VOICEWAKE_ALGO_ID_AE)

#else
    cmd = IA_GET_ALGO_PARAM;
    cmd = cmd << 16  | IA_OEM_SENSITIVITY;
    rc = iacore_uart_cmd(cmd, &resp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("get oem sensitivity cmd failed- %d\n", rc);
        return;
    }
    sensitivity = resp & 0x0000FFFF;
#endif
    KNOWLES_SMART_MIC_DEBUG("\n\n/*************************** Algo Params ********************************/\n");
    KNOWLES_SMART_MIC_DEBUG("VAD Status     :   %d\n", iacore->voice_sense->params.vad);
    KNOWLES_SMART_MIC_DEBUG("Digital Gain   :   %d  dB\n", gain);
#if defined (VOICEWAKE_ALGO_ID_A5)
    KNOWLES_SMART_MIC_DEBUG("no sensitivity available for VOICEWAKE_ALGO_ID_A5 algo\n");
#elif defined (VOICEWAKE_ALGO_ID_AE)
KNOWLES_SMART_MIC_DEBUG("no sensitivity available for VOICEWAKE_ALGO_ID_AE algo\n");
#else
    KNOWLES_SMART_MIC_DEBUG("OEM Sensitivity:   %d\n", sensitivity);
#endif
    KNOWLES_SMART_MIC_DEBUG("/*************************************************************************/\n\n");

}

#define VERSION_BFF_SIZE 50
static void iacore_get_fw_version()
{
    uint32 resp;
    uint8 i = 0;
    int8_t rc;
    uint8 ver_buffer[VERSION_BFF_SIZE];
    uint8 buffer_size = VERSION_BFF_SIZE;

    if((ver_buffer == NULL) || (buffer_size <= 0))
        KNOWLES_SMART_MIC_DEBUG("%s failed, Invalid buffer\n",__func__);

    memset(ver_buffer, 0, buffer_size);

    rc = iacore_uart_cmd(IA_GET_BUILDLABLE_FIRST_CHAR_CMD,&resp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("fw version first char read cmd failed- %d\n", rc);
        return;
    }

    ver_buffer[i++] = (uint8_t)resp;
    buffer_size--;

    do {
        rc = iacore_uart_cmd(IA_GET_BUILDLABLE_NEXT_CHAR_CMD,&resp);
        ver_buffer[i++] = (uint8_t)resp;
        buffer_size--;
    } while ( ((resp & 0x0000FFFF) != 0) && (rc == 0) && (buffer_size > 0) );

    /* Ensure last character in buffer is null terminator (in case buffer was smaller than version string) */
    if (buffer_size == 0) {
        i--;
        ver_buffer[i] = 0;
    }

#if defined (VOICEWAKE_ALGO_ID_A5)
    KNOWLES_SMART_MIC_DEBUG("\n\n/*************************** VOICEWAKE_ALGO_ID_A5 ********************************/\n");
#elif defined (VOICEWAKE_ALGO_ID_AE)
    KNOWLES_SMART_MIC_DEBUG("\n\n/*************************** VOICEWAKE_ALGO_ID_AE ********************************/\n");
#else
    KNOWLES_SMART_MIC_DEBUG("\n\n/*************************** KNOWLES ALGO ********************************/\n");
#endif
    KNOWLES_SMART_MIC_DEBUG("/*************************** FW Version ********************************/\n");
    KNOWLES_SMART_MIC_DEBUG("%s\n", ver_buffer);
    KNOWLES_SMART_MIC_DEBUG("/*************************************************************************/\n\n");
}

static int8 iacore_set_chip_sleep()
{
    uint32 cmd, rsp;
    int8 rc = 0;

    cmd = IA_SET_POWER_STATE;
    cmd = (cmd << 16) | IA_SET_CHIP_SLEEP;
    rc = iacore_uart_cmd( cmd, &rsp);
    if (rc)
        KNOWLES_SMART_MIC_DEBUG("%s(): Set chip sleep cmd fail %d\n", __func__, rc);

    return rc;
}

static int8 iacore_set_vs_sleep()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_voice_sense * voice_sense = iacore->voice_sense;
    uint32 cmd, rsp;
    int8 rc = 0;
    static  bool first_boot = true;

    if(!voice_sense) {
        KNOWLES_SMART_MIC_DEBUG("%s(): invalid private pointer\n",
            __func__);
        return -EINVAL;
    }

    /* print FW version and algio parameters on first boot */
    if(first_boot) {
        iacore_get_fw_version();
        iacore_get_algo_parameters();
        first_boot = false;
    }

    if(voice_sense->params.vad == IA_MIC_VAD) {
        cmd = IA_SET_POWER_STATE;
        cmd = (cmd << 16) | IA_SET_CHIP_SLEEP;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc)
            KNOWLES_SMART_MIC_DEBUG("%s(): Set chip sleep cmd fail %d\n",
                    __func__, rc);
    } else {
        /* set the chip to no vad */
        cmd = IA_SET_POWER_STATE;
        cmd = (cmd << 16) | IA_SET_LOWPOWER;
        rc = iacore_uart_cmd(cmd, &rsp);
        if(rc)
            KNOWLES_SMART_MIC_DEBUG("%s(): Setting chip to low power failed %d\n",
                    __func__, rc);
    }
    if(rc==0)
        KNOWLES_SMART_MIC_DEBUG("iacore_set_vs_sleep SUCCESS!!!");

    return rc;
}


static int8 iacore_uart_wakeup()
{
    uint8 wakeup_byte = 0x00;
    int8 ret = 0;

    ret = iacore_uart_write( &wakeup_byte, 1);
    if (ret < 0) {
        KNOWLES_SMART_MIC_DEBUG("%s() UART wakeup failed:%d\n",
                __func__, ret);
        goto iacore_uart_wakeup_exit;
    }

    iacore_uart_discard_rxbytes();

    /* TODO fix the sleep */
    msleep(50);

iacore_uart_wakeup_exit:
    return ret;
}


static int8 iacore_wakeup()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    uint32 cmd, rsp;
    int8 rc = 0, retry = 10;
    uint8 current_state;

    /* SHP-4573/SHP-4598: chip wakeup immediately after sleep fails */
    msleep(30);

    do {
        current_state = iacore_get_power_state();
        if (iacore->low_latency_route_set == TRUE)
            goto skip_state_check;
        if (current_state != FW_HW_BYPASS &&
            current_state != VS_SLEEP &&
            current_state != HW_BYPASS &&
            current_state != FW_SLEEP) {
            KNOWLES_SMART_MIC_DEBUG("%s firmware is not in sleep\n", __func__);
            break;
        }

        /* Bus specific callback is called, if any callback is
         * registered. */
skip_state_check:
        rc = iacore_uart_wakeup();
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("%s() Wakeup failed rc = %d\n", __func__, rc);
            goto iacore_wakeup_exit;
        }
        msleep(30);
        /* Send sync command to verify device is active */
        /* stop active route */
        cmd = IA_SET_STOP_ROUTE_NO_RESP;
        cmd = cmd << 16 | IA_STOP_ROUTE_VALUE;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc < 0) {
            KNOWLES_SMART_MIC_DEBUG("%s(): failed sync cmd resume %d\n",
                    __func__, rc);
        }
#if 0
        /* Response will not be same as command if the chip is in SBL */
        if (cmd != (rsp & (0xFFFF0000))) {
            KNOWLES_SMART_MIC_DEBUG("%s(): failed sync rsp resume %d\n",
                    __func__, rc);
            rc = -EIO;
        }
#endif
    } while (rc && --retry);

iacore_wakeup_exit:
    return rc;
}

static int8 ia6xx_set_streaming_burst(int value)
{
    uint32 resp = 0, cmd, resp_req;
    uint8 res8[4],cmd8[4];
    int8 rc;

    /* retry reason is explained below */
    int retry;
    struct iacore_priv* POSSIBLY_UNUSED iacore = iacore_get_priv_struc();

    if (value == IACORE_STREAM_ENABLE) {
        rc = iacore_uart_cmd(IACORE_SET_START_STREAM_BURST_CMD | value, &resp);

        msleep (5);
        /*Get first chunk of burst data*/
        cmd = IA_GET_NEXTCHUNK_CMD;
        cmd = cmd << 16 | ( iacore->voice_sense->params.no_of_samples_per_frame * 2 );
        rc = iacore_uart_cmd(cmd, &resp);
        if (rc < 0) {
            KNOWLES_SMART_MIC_DEBUG("%s(): get next chunk failed %d\n",
                    __func__, rc);
        }
        msleep (15);
        iacore_uart_discard_rxbytes();

        
    } else {
        /* On sending stop streaming command during the streaming,
         * The response of the command will be consumed by the
         * streaming_producer thread, so using iacore_cmd_nopm will
         * trigger the firmware recovery if the response is not
         * received */

        //Stop Bursting command sent in DMA now reconfigure UART to command mode
        //iacore_configure_uart_dev(iacore->dev_data->baudrate_vs, (unsigned char)UART_VM_STOP_BITS);

        cmd = IACORE_SET_STOP_STREAM_BURST_CMD | value;
        resp_req = !(cmd & (0x10000000));

        uint32_to_uint8_array(cmd,(uint8 *)cmd8);
        rc = iacore_uart_write(cmd8,(int)sizeof(cmd8));

        /* TODO Fix this sleep */
        msleep(30);

        iacore_uart_discard_rxbytes();

         //use discard instead
        //iacore_configure_uart_dev(iacore->dev_data->baudrate_vs, (unsigned char)UART_VM_STOP_BITS);

        /* Need to read all stream data from IA6xx to clean up the
         * buffers. Firmware Tx buffer depends on various factors and
         * the max number of 32 bit words in Tx buffer could be FIFO
         * depth(16) + buffer size(32) = 48 words or 192 bytes.
         */
        retry = IA_STOP_STRM_CMD_RETRY;

        if (resp_req) {
            do {
                uint32_to_uint8_array(resp,(uint8 *)res8);
                rc = iacore_uart_read( res8,(int)sizeof(res8));
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: resp read failed, error=%d\n",
                        __func__, rc);
                }
                if (resp == cmd)
                    break;
                msleep(5);
            } while (retry--);


            if (retry == 0) {
                KNOWLES_SMART_MIC_DEBUG("%s: stop streaming response retry failed\n",
                    __func__);
                return -EIO;
            }

            /* Sending SYNC command */
            cmd = IA_SYNC_CMD;
            rc = iacore_uart_cmd( (cmd << 16) | IA_SYNC_POLLING, &resp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s: Failed to send SYNC cmd, error %d\n",
                    __func__, rc);
                return rc;
            }
        }

    }
    return rc;
}


static int iacore_set_iostreaming(int value)
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_voice_sense * voice_sense = iacore->voice_sense;
    uint32 cmd, rsp;
    int rc = 0;


    if (value == IACORE_IOSTREAM_ENABLE) {

        if(iacore->use_preset) {
            cmd = IA_SET_LL_PRESET;
            cmd = cmd << 16 | PRESET_IO_STREAMING_16K;
            rc = iacore_uart_cmd( cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s(): Set Start Stream Preset failed %d\n", __func__, rc);
                goto iostream_error;
            }

        } else {
#if 0       // IO STREAMING used if we use without flow control bursting
            cmd = 0x9030;
            cmd = cmd << 16 | voice_sense->params.rate;
            rc = iacore_uart_cmd( cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s(): Set rate cmd failed %d\n", __func__, rc);
                goto iostream_error;
            }

            cmd = 0x904F;
            cmd = cmd << 16 | voice_sense->params.no_of_samples_per_frame;
            rc = iacore_uart_cmd( cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s(): Set frame size cmd failed %d\n", __func__, rc);
                goto iostream_error;
            }

            cmd = 0x9034;
            cmd = cmd << 16 | voice_sense->params.format;
            rc = iacore_uart_cmd( cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s(): Set buffer format cmd failed %d\n", __func__, rc);
                goto iostream_error;
            }

            cmd =IA_SET_LL_ROUTE;
            cmd = cmd << 16 | IA_1CH_VQ_PDM_IN0;
            rc = iacore_uart_cmd(cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG( "%s() Set Route failed %d\n",
                    __func__, rc);
                goto iostream_error;
            }

            cmd = IA_SELECT_STREAMING;
            cmd = cmd << 16 | (IA_RX_ENDPOINT | (IACORE_IOSTREAM_ENABLE << 15));
            rc = iacore_uart_cmd(cmd, &rsp);
            if (rc) {
            KNOWLES_SMART_MIC_DEBUG( "%s() Select Streaming Endpoint failed %d\n",
                __func__, rc);
                goto iostream_error;
            }

            cmd = IA_SET_IOSTREAMING;
            cmd = cmd << 16 | IACORE_IOSTREAM_ENABLE;
            rc = iacore_uart_cmd(cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG( "%s() Start IO Streaming failed %d\n",
                __func__, rc);
                goto iostream_error;
            }
#else       //DYNAMIC streaming used if we use UART flow control for CVQ bursting
            cmd = 0x9030;
            cmd = cmd << 16 | voice_sense->params.rate;
            rc = iacore_uart_cmd( cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s(): Set rate cmd failed %d\n", __func__, rc);
                goto iostream_error;
            }

            cmd = 0x904F;
            cmd = cmd << 16 | voice_sense->params.no_of_samples_per_frame;
            rc = iacore_uart_cmd( cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s(): Set frame size cmd failed %d\n", __func__, rc);
                goto iostream_error;
            }

            cmd = 0x9034;
            cmd = cmd << 16 | voice_sense->params.format;
            rc = iacore_uart_cmd( cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG("%s(): Set buffer format cmd failed %d\n", __func__, rc);
                goto iostream_error;
            }

            cmd =IA_SET_LL_ROUTE;
            cmd = cmd << 16 | IA_1CH_VQ_PDM_IN0;
            rc = iacore_uart_cmd(cmd, &rsp);
            if (rc) {
                KNOWLES_SMART_MIC_DEBUG( "%s() Set Route failed %d\n",
                    __func__, rc);
                goto iostream_error;
            }

            
            cmd = 0x903B0001;
            rc = iacore_uart_cmd(cmd, &rsp);
            if (rc) {
            KNOWLES_SMART_MIC_DEBUG( "%s() Select Streaming Endpoint failed %d\n",
                __func__, rc);
                goto iostream_error;
            }

            cmd = 0x90260001;
            rc = iacore_uart_cmd(cmd, &rsp);
            if (rc) {
            KNOWLES_SMART_MIC_DEBUG( "%s() Select Streaming Endpoint failed %d\n",
                __func__, rc);
                goto iostream_error;
            }
#endif

        }


    }else if (value == IACORE_IOSTREAM_DISABLE) {
        /* response for the disable iostream might be consumed by the
         * streaming producer thread, hence disable recovery */
#if 0   // IO STREAMING used if we use without flow control bursting
        cmd = IA_SET_IOSTREAMING;
        cmd = cmd << 16 | IACORE_IOSTREAM_DISABLE;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG( "%s() IO Streaming stop failed %d\n",
                __func__, rc);
            rc = 0;
            goto iostream_error;
        }

        cmd = IA_SELECT_STREAMING;
        cmd = cmd << 16 | (IA_RX_ENDPOINT | (IACORE_IOSTREAM_DISABLE << 15));
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG( "%s() IO Streaming Disable Endpoint failed %d\n",
                __func__, rc);
            rc = 0;
            goto iostream_error;
        }
#else   //DYNAMIC streaming used if we use UART flow control for CVQ bursting
        cmd = 0x90260000;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
        KNOWLES_SMART_MIC_DEBUG( "%s() Select Streaming Endpoint failed %d\n",
            __func__, rc);
            goto iostream_error;
        }
        

        cmd = 0x903B0000;
        rc = iacore_uart_cmd(cmd, &rsp);
        if (rc) {
        KNOWLES_SMART_MIC_DEBUG( "%s() Select Streaming Endpoint failed %d\n",
            __func__, rc);
            goto iostream_error;
        }

        msleep (30);
        iacore_uart_discard_rxbytes();
#endif

    } else {
        KNOWLES_SMART_MIC_DEBUG( "%s() invalid option\n", __func__);
        rc = -EINVAL;
    }

iostream_error:
    return rc;
}



static int8 set_sbl_baud_rate(uint32 sbl_rate)
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_uart_device *iacore_uart = iacore->dev_data;
    uint32 sbl_rate_req_cmd = IACORE_SBL_SET_RATE_REQ_CMD,baudrate_change_resp;
    int8 retry = IACORE_UART_SBL_SYNC_WRITE_RETRY, bytes_to_read;
    uint8 msg[4] = {0};
    uint8 *buf = NULL;
    int8 rc;

    sbl_rate_req_cmd = sbl_rate_req_cmd << 16;
    sbl_rate_req_cmd |= iacore_uart->baudrate_vs_cmd;

    /* Get Baud rate value for the request SBL rate */
    KNOWLES_SMART_MIC_DEBUG("Setting uart baud rate %08lx\n", sbl_rate_req_cmd);

    uint32_to_uint8_array(sbl_rate_req_cmd,msg);
    rc = iacore_uart_write( msg, sizeof(msg) );
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("Baud rate setting for UART fail %d\n", rc);
        rc = -EIO;
        return rc;
    }

    msleep(30);
    /* Configure the host side UART speed */
    iacore_configure_uart_dev(sbl_rate, (unsigned char)UART_VM_STOP_BITS);
    iacore_uart_discard_rxbytes();

    baudrate_change_resp = 0;
    /* Once UART rate request command is sent, SBL will switch to rate
     * calibration mode and will be waiting for 00 over UART with the new
     * baud rate. */

    memset(msg, 0, sizeof(msg));
    do {
        rc = iacore_uart_write( msg, sizeof(msg) );
    } while (rc && retry--);

    if (rc) {
        rc = -EIO;
        return rc;
    }

    /* SHP-1964: firmware take ~28ms to send the response for set baud rate
     * command */
    msleep(10);
    /* Sometimes an extra byte (0x00) is received over UART
     * which should be discarded.
     */
    bytes_to_read = sizeof(msg);

    rc = iacore_uart_read( msg, sizeof(char) );
    if (rc < 0) {
        KNOWLES_SMART_MIC_DEBUG("Set Rate Request read rc = %d\n", rc);
        return rc;
    }

    if (msg[0] == 0) {
        /* Discard this byte */
        KNOWLES_SMART_MIC_DEBUG("Received extra zero\n");
        buf = &msg[0];
    } else {
        /* 1st byte was valid, now read only remaining bytes */
        bytes_to_read -= sizeof(char);
        buf = &msg[1];
    }

    rc = iacore_uart_read( buf, bytes_to_read );
    if (rc < 0) {
        KNOWLES_SMART_MIC_DEBUG("Set Rate Request read rc = %d\n", rc);
        return rc;
    }
    uint8_array_to_uint32( (uint8 *)msg,&baudrate_change_resp );

    if (baudrate_change_resp != sbl_rate_req_cmd) {
        KNOWLES_SMART_MIC_DEBUG("Invalid response to Rate Request :0x%08lx, 0x%08lx\n",
                baudrate_change_resp, sbl_rate_req_cmd);
        return -EINVAL;
    }

    return rc;
}


/* SBL Bypass mode is supported only in PDM bus combination */
static int8 iacore_uart_sbl_bypass_setup()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_uart_device *iacore_uart = iacore->dev_data;
    uint8 retry = IACORE_UART_SBL_SYNC_WRITE_RETRY, sbl_sync_cmd = IACORE_SBL_SYNC_CMD, sbl_auto_det_cmd = IACORE_SBL_AUTO_DET_CMD;
    uint8 msg[4] = {0};
    int8 rc;

    KNOWLES_SMART_MIC_DEBUG("prepare for SBL bypass\n");

    /* set Host UART speed to bootloader baud */
    iacore_configure_uart_dev(iacore_uart->baudrate_sbl,(unsigned char)UART_VM_STOP_BITS);

    iacore_uart_discard_rxbytes();

    /* SBL SYNC BYTES 0x0000 */
    KNOWLES_SMART_MIC_DEBUG("write IACORE_SBL_SYNC_CMD = 0x%02x\n", sbl_sync_cmd);
    memcpy(msg, (char *)&sbl_sync_cmd, sizeof(sbl_sync_cmd));
    do {
        rc = iacore_uart_write( msg, 2);
    } while (rc && retry--);

    if (rc) {
        rc = -EIO;
        goto iacore_sbl_bypass_failed;
    }

    msleep(20);

    /* SBL AUTODET BYTE 0xB7 */
    KNOWLES_SMART_MIC_DEBUG("write IACORE_SBL_AUTO_DET_CMD = 0x%02x\n", sbl_auto_det_cmd);
    rc = iacore_uart_write( &sbl_auto_det_cmd, sizeof(sbl_auto_det_cmd));
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed sbl auto detect write %d\n", rc);
        rc = -EIO;
        goto iacore_sbl_bypass_failed;
    }

    /* SBL AUTODET BYTE ACK 0xB7 */
    msleep(60);
    memset(msg, 0, sizeof(msg));
    retry = IACORE_UART_SBL_BOOT_ACK_RETRY;
    do {
        rc = iacore_uart_read( msg, 1);
    } while (rc && retry--);

    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed AUTO DET ack %d\n",  rc);
        goto iacore_sbl_bypass_failed;
    }
    KNOWLES_SMART_MIC_DEBUG("sbl auto det ack = 0x%02x\n", msg[0]);

    if (msg[0] != IACORE_SBL_AUTO_DET_ACK) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed boot ack pattern\n");
        rc = -EIO;
    }

iacore_sbl_bypass_failed:
    return rc;
}

static int8 iacore_set_sw_bypass()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    uint32 cmd, rsp;
    int8 rc;

    if(iacore->use_preset) {
        cmd = IA_SET_LL_PRESET;

#ifdef KNOWLES_I2S_INTERFACE
        cmd = cmd << 16 | PRESET_I2S_RECORDING_16K;
#else
        if(iacore->multimic == COMBINED_TWO_MIC) {
            cmd = cmd << 16 | PRESET_SPECIAL_PDM_16K_ROUTE_43;
        } else {
            cmd = cmd << 16 | PRESET_SPECIAL_PDM_16K_ROUTE_41;
        }
#endif
        /* set IA6xx sampling rate req */
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("I2S BYPASS mode Set sample rate cmd fail %d",rc);
            goto sw_bypass_err;
        }
        iacore->active_route_set = TRUE;
        iacore->low_latency_route_set = TRUE;
    }  else {
        cmd = IA_SET_SAMPLE_RATE;
        cmd = cmd << 16 | IA_SAMPLE_RATE_16KHZ;
        /* set IA6xx sampling rate req */
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("I2S BYPASS mode Set sample rate cmd fail %d",rc);
            goto sw_bypass_err;
        }

#ifdef KNOWLES_I2S_INTERFACE
        /* set IA6xx Internal Mic Clock to 512Khz */
        cmd = IA_SET_DEVICE_PARAMID;
        cmd = cmd << 16 | 0x1002;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("I2S BYPASS mode Set sample rate cmd fail %d",rc);
            KNOWLES_SMART_MIC_DEBUG("set param command failed - %d", rc);
            goto sw_bypass_err;
        }

        cmd = IA_SET_DEVICE_PARAM;
        cmd = cmd << 16 | 0x0000;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("set param value failed - %d", rc);
            goto sw_bypass_err;
        }

        /*word length to 16bit*/
        cmd = IA_SET_DEVICE_PARAMID;
        cmd = cmd << 16 | 0x0A00;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("set param command failed - %d", rc);
            goto sw_bypass_err;
        }

        cmd = IA_SET_DEVICE_PARAM;
        cmd = cmd << 16 | 0x000F;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("set param value failed - %d", rc);
            goto sw_bypass_err;
        }

        /* set IA6xx port clock frequency 512kHz*/
        cmd = IA_SET_AUD_PORT_CLK_FREQ;
        cmd = cmd << 16 | 0x0000;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("I2S BYPASS mode aud port clk freq cmd fail %d", rc);
            goto sw_bypass_err;
        }

        iacore_set_active_route( TRUE, IA_1CH_PDM_IN0_PCM_OUT0_LL);
#else
        /* set IA6xx Internal Mic Clock to 1.024 MHz */
        cmd = IA_SET_DEVICE_PARAMID;
        cmd = cmd << 16 | 0x1002;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("set param command failed - %d", rc);
            goto sw_bypass_err;
        }

        cmd = IA_SET_DEVICE_PARAM;
        cmd = cmd << 16 | 0x0002;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("set param value failed - %d", rc);
            goto sw_bypass_err;
        }

        /* set IA6xx PDMOUT0 Clock to 1.024 MHz */
        cmd = IA_SET_DEVICE_PARAMID;
        cmd = cmd << 16 | 0x1402;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("set param command failed - %d", rc);
            goto sw_bypass_err;
        }

        cmd =IA_SET_DEVICE_PARAM;
        cmd = cmd << 16 | 0x0002;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("set param value failed - %d", rc);
            goto sw_bypass_err;
        }
        msleep(10);

        /* set IA6xx port clock frequency */
        cmd = IA_SET_AUD_PORT_CLK_FREQ;
        cmd = cmd << 16 | 0x0002;
        rc = iacore_uart_cmd( cmd, &rsp);
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("I2S BYPASS mode aud port clk freq cmd fail %d", rc);
            goto sw_bypass_err;
        }
        if(iacore->multimic == COMBINED_TWO_MIC) {
            iacore_set_active_route( TRUE, IA_2CH_PDM_IN_PDM_OUT_LL);
        } else {
            iacore_set_active_route( TRUE, IA_1CH_PDM_IN0_PDM_OUT0_LL);
        }
#endif
    }
sw_bypass_err:
    return rc;
}

static int8 iacore_set_bypass()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    uint32 cmd, rsp = 0;
    int8 rc = 0;

    if (iacore->fw_state == SBL) {
        /* send some bus related activity */
        rc = iacore_uart_sbl_bypass_setup();
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("SBL Sleep setup fails %d\n", rc);
            goto sbl_bypass_err;
        }
    } else if (iacore->fw_state == FW_LOADED) {
        /* Do nothing */
    } else {
        KNOWLES_SMART_MIC_DEBUG("%s: firmware is not in required power state: %d\n",
            __func__, iacore->fw_state);
        rc = -EINVAL;
        goto sbl_bypass_err;
    }

    msleep(60);
    cmd = IA_SET_BYPASS_MODE;
    cmd = cmd << 16 | IA_BYPASS_ON;
    rc = iacore_uart_cmd(cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("Set BYPASS MODE cmd ON fail %d\n", rc);
        goto sbl_bypass_err;
    }

    /* Put the chip in to sleep */
    msleep(5);

    cmd = IA_SET_POWER_STATE;
    cmd = cmd << 16 | IA_SET_CHIP_SLEEP;
    rc = iacore_uart_cmd( cmd, &rsp);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("Set SBL Sleep Power State cmd fail %d\n", rc);
        goto sbl_bypass_err;
    }

sbl_bypass_err:
    return rc;
}

static int8  iacore_stop_sbl_bypass()
{
    uint32 cmd, rsp;
    int8  rc;

    /* wake up the chip */
    rc = iacore_wakeup();
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s() wakeup failed rc = %d\n",
                __func__, rc);
        return rc;
    }

    /* Disable PDM Bypass mode */
    cmd = IA_SET_BYPASS_MODE;
    cmd = cmd << 16 | IA_BYPASS_MODE_OFF;
    rc = iacore_uart_cmd(cmd, &rsp);
    if (rc)
        KNOWLES_SMART_MIC_DEBUG("Set BYPASS MODE cmd OFF fail %d\n", rc);

    return rc;
}


static int8  iacore_uart_boot_setup( bool bootsetup)
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_uart_device *iacore_uart = iacore->dev_data;
    uint8 retry = IACORE_UART_SBL_SYNC_WRITE_RETRY;
    uint8 sbl_boot_cmd = IACORE_SBL_BOOT_CMD;
    uint8  msg[4] = {0};
    int8  rc = 0;

    if (bootsetup) {
        rc = iacore_configure_uart(iacore);
        if (rc < 0) {
            KNOWLES_SMART_MIC_DEBUG("failed to configure uart for bootup %d\n", rc);
            goto iacore_bootup_failed;
        }

        KNOWLES_SMART_MIC_DEBUG("iacore_configure_uart done\n");

        /* TODO fix the sleep */
        msleep(10);
        rc = set_sbl_baud_rate(iacore_uart->baudrate_vs);
        if (rc < 0) {
            KNOWLES_SMART_MIC_DEBUG("set_sbl_baud_rate fail %d\n", rc);
            goto iacore_bootup_failed;
        }

        /* TODO fix the sleep */
        msleep(20);
    }

    /* SBL BOOT BYTE 0x01 */
    memset(msg, 0, sizeof(msg));
    KNOWLES_SMART_MIC_DEBUG("write IACORE_SBL_BOOT_CMD = 0x%02x\n",  sbl_boot_cmd);
    memcpy(msg, (char *)&sbl_boot_cmd, 1);
    rc = iacore_uart_write( msg, 1 );
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed sbl boot write %d\n", rc);
        rc = -EIO;
        goto iacore_bootup_failed;
    }

    /* SBL BOOT BYTE ACK 0x01 */
    msleep(20);
    memset(msg, 0, sizeof(msg));
    retry = IACORE_UART_SBL_BOOT_ACK_RETRY;
    do {
        rc = iacore_uart_read( msg, 1 );
    } while (rc && retry--);

    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed boot ack %d\n", rc);
        goto iacore_bootup_failed;
    }
    KNOWLES_SMART_MIC_DEBUG("sbl boot ack = 0x%02x\n", msg[0]);

    if (msg[0] != IACORE_SBL_BOOT_ACK) {
        KNOWLES_SMART_MIC_DEBUG("firmware load failed boot ack pattern\n");
        rc = -EIO;
        goto iacore_bootup_failed;
    }
    rc = 0;

iacore_bootup_failed:
    return rc;
}

static int8 iacore_uart_boot_finish()
{
    int8 rc;
    uint32 sync_cmd = IA_SYNC_CMD, sync_ack;
    int8 sync_retry = IA_SYNC_MAX_RETRY;

    /* Use Polling method if gpio-a is not defined */
    /*
     * Give the chip some time to become ready after firmware
     * download. (FW is still transferring)
     */
    msleep(35);//35

    /* now switch to firmware baud to talk to chip */
    /*iacore_configure_uart_dev(iacore_uart->baudrate_vs, UART_VM_STOP_BITS);*/

    /* sometimes ia6xx chip sends success in second sync command */
    do {
        /* Discard extra bytes from iacore after firmware load.
         * Host gets extra bytes after VS firmware download.
         */
        iacore_uart_discard_rxbytes();

        KNOWLES_SMART_MIC_DEBUG("write IA_SYNC_CMD = 0x%08lx\n", sync_cmd);
        rc = iacore_uart_cmd( sync_cmd, &sync_ack );
        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("fw load failed in write sync cmd - %d\n", rc);
            continue;
        }
        KNOWLES_SMART_MIC_DEBUG("sync_ack = 0x%08lx\n", sync_ack);
        if (sync_ack != IA_SYNC_ACK) {
            KNOWLES_SMART_MIC_DEBUG("fw load failed sync ack pattern=0x%08lx\n",
                sync_ack);
            rc = -EIO;
        } else {
            KNOWLES_SMART_MIC_DEBUG("firmware load success\n");
            break;
        }
    } while (sync_retry--);

    return rc;
}

static int8 iacore_vs_write_keywords()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    uint32 wdb_cmd, offset_addr=0, fileSize = 0,currChunkSize;
    uint16 i;
    uint8 POSSIBLY_UNUSED chunk_header[4],val[4],kw_id = 1;
    int8 rc = 0;

    /* Loop for kw_count(number keywords models to be loaded) */
    for(i=0; i<iacore->voice_sense->kw_count; i++) {

        fileSize=0;
        currChunkSize=0;
        offset_addr=0;
        memset(chunk_header,0,sizeof(chunk_header));
        memset(val,0,sizeof(val));
        
        if(get_firmware_data(iacore->voice_sense->kw[i],file_read,0,0, &fileSize)) {
            rc = -1;
            return rc;
        } else {
            KNOWLES_SMART_MIC_DEBUG("file_size=%d, %08x\n",fileSize,fileSize);
        }

        KNOWLES_SMART_MIC_DEBUG("downloading [%s]\n",iacore->voice_sense->kw[i]);

        /* WDB command with firmware file size*/
        wdb_cmd = IA_WRITE_DATA_BLOCK;
        wdb_cmd = ( (wdb_cmd << 16) | (fileSize) );
        uint32_to_uint8_array(wdb_cmd, val);
        iacore_uart_write((char *)val, 4);

         msleep(10);

        /*copy the header*/
        get_firmware_data(iacore->voice_sense->kw[i],chunk_header,0,sizeof(chunk_header), NULL);

        offset_addr+=sizeof(chunk_header);
        fileSize-=sizeof(chunk_header);

#if defined (VOICEWAKE_ALGO_ID_A5) || defined (VOICEWAKE_ALGO_ID_AE)
        //Don't Update Keyword ID for Sensory Algo
#else
        /*update the keyword id in chunk header*/
        chunk_header[2] = (chunk_header[2] & 0x0F) | (kw_id<<4);
        kw_id++;
#endif

        while(fileSize > 0) {
            /*get the chunk size*/
            if(fileSize >= (IA6XX_WDB_BLOCK_SIZE - sizeof(chunk_header))) {
                currChunkSize = ( IA6XX_WDB_BLOCK_SIZE - sizeof(chunk_header) );
            } else {
                currChunkSize = fileSize;
            }
            /*write 4 byte header*/
            iacore_uart_write((char *)chunk_header, sizeof(chunk_header));
            /*write remaining packet length*/
            get_firmware_data(iacore->voice_sense->kw[i],file_read,offset_addr,currChunkSize, NULL);            
            offset_addr+=currChunkSize;
            fileSize-=currChunkSize;
             if(iacore_uart_write(file_read,currChunkSize))
                   return -EIO;

            /* write extra zeros to fill last block size */
            while(currChunkSize <  ( IA6XX_WDB_BLOCK_SIZE - sizeof(chunk_header) )) {
                memset(chunk_header, 0, sizeof(chunk_header));
                iacore_uart_write(chunk_header, sizeof(chunk_header));
                currChunkSize = currChunkSize + sizeof(chunk_header);
            }
            /* update packet counter in chunk header */
            if(fileSize > ( IA6XX_WDB_BLOCK_SIZE - sizeof(chunk_header) ))
                chunk_header[3]++;
            else
                chunk_header[3] = 0xFF;
        }
        /*get the WDB response*/
        iacore_uart_read((char *)&val, sizeof(val));
        if( (val[2] != 0) || (val[3] != 0) )
            rc = -1;
        KNOWLES_SMART_MIC_DEBUG("iacore_vs_write_keywords [%s] Done !!!!!\n",iacore->voice_sense->kw[i]);
    }
    return rc;
}


static int8 iacore_write_firmware(char *filename)
{
    int8 rc = 0;
    uint32 fileSize,currChunkSize;
    uint32 offset_addr=0;
    KNOWLES_SMART_MIC_DEBUG("READ FILE!!!,file name=%s",filename);
    if(get_firmware_data(filename,file_read,0,0, &fileSize)) {
        rc = -1;
        return rc;
    } else {
        KNOWLES_SMART_MIC_DEBUG("file_size=%d",fileSize);
    }

    while(fileSize > 0) {
       if(fileSize >= IA6XX_WDB_BLOCK_SIZE) {
          currChunkSize = IA6XX_WDB_BLOCK_SIZE;
       } else {
          currChunkSize = fileSize;
       }
       get_firmware_data(filename,file_read,offset_addr,currChunkSize, NULL);

       if(iacore_uart_write(file_read,currChunkSize))
            return -EIO;

       offset_addr+=currChunkSize;
       fileSize-=currChunkSize;
    }
    KNOWLES_SMART_MIC_DEBUG("ia61x_load_binary  [%s]Done !!!!!\n",filename);

    return rc;
}

static int8 iacore_vs_load()
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    struct iacore_voice_sense *voice_sense = iacore->voice_sense;
    int8 rc = 0;

    rc = iacore_uart_boot_setup(IA_BOOT_SETUP_REQ);

    if (rc) {
        KNOWLES_SMART_MIC_DEBUG( "%s(): fw download start error %d\n", __func__, rc);
        goto iacore_vs_fw_download_failed;
    }

    rc = iacore_write_firmware(voice_sense->hw);

    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s(): vs firmware image write error %d\n", __func__, rc);
        rc = -EIO;
        goto iacore_vs_fw_download_failed;
    }

    rc = iacore_uart_boot_setup( IA_BOOT_SETUP_NREQ);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s(): fw download start error %d\n", __func__, rc);
        goto iacore_vs_fw_download_failed;
    }

    rc = iacore_write_firmware( voice_sense->vs);
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG( "%s(): vs firmware image write error %d\n", __func__, rc);
        rc = -EIO;
        goto iacore_vs_fw_download_failed;
    }

    /* boot_ops.finish is required only in the case of POLL mode
     * command completion*/
    rc = iacore_uart_boot_finish();
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("%s() vs fw download finish error %d\n", __func__, rc);
        goto iacore_vs_fw_download_failed;
    }

    KNOWLES_SMART_MIC_DEBUG("%s(): fw download done\n", __func__);

iacore_vs_fw_download_failed:

    return rc;

}

int8 firmware_state_machine(uint8 new_state)
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    int8 rc = 0;

    KNOWLES_SMART_MIC_DEBUG("%s %d %d", __func__, iacore->fw_state, new_state);
    if (new_state == POWER_OFF)
        iacore_poweroff_chip();

    if (new_state == SBL) {
        iacore_poweroff_chip();
        iacore_power_ctrl(IA_POWER_ON);
        iacore->fw_state = SBL;
    }

    while (iacore->fw_state != new_state) {
        switch (iacore->fw_state) {
        case POWER_OFF:// first
            switch (new_state) {
            case FW_LOADED:
            case HW_BYPASS:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case VS_MODE:
            case VS_SLEEP:
            case FW_SLEEP:
            case IO_STREAMING:
                iacore_power_ctrl(IA_POWER_OFF);
                msleep(30);
                iacore_power_ctrl(IA_POWER_ON);
                msleep(30);
                iacore->fw_state = SBL;
                break;
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n", __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;
        case SBL://second
            switch (new_state) {
            case FW_SLEEP:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case VS_MODE:
            case VS_SLEEP:
            case FW_LOADED:
            case IO_STREAMING:
                rc = iacore_vs_load();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s() VS FW load failed rc = %d\n", __func__, rc);
                    //iacore_power_ctrl(IA_POWER_OFF);
                    iacore->fw_state = POWER_OFF;
                    goto error;
                }
                iacore->fw_state = FW_LOADED;
                break;

            case HW_BYPASS:
                rc = iacore_set_bypass();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s() failed to set chip to hw bypass mode rc = %d\n", __func__, rc);
                    goto error;
                }
                iacore->fw_state = HW_BYPASS;
                break;

            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n", __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        case FW_LOADED:// third  set bypass second
            switch (new_state) {
            case FW_HW_BYPASS:
                rc = iacore_set_bypass();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s() failed to set chip to bypass mode rc = %d\n", __func__, rc);
                    goto error;
                } else {
                    KNOWLES_SMART_MIC_DEBUG("iacore_set_bypass SUCCESS!!!!!,START TALKING");
                }
                iacore->fw_state = FW_HW_BYPASS;
                break;
            case SW_BYPASS:
                rc = iacore_set_sw_bypass();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s() failed to set chip to sw bypass mode rc = %d\n", __func__, rc);
                    goto error;
                }
                KNOWLES_SMART_MIC_DEBUG("nothing to do, caller has to setup the pt route %d\n",rc);
                iacore->fw_state = SW_BYPASS;
                break;
            case VS_MODE:
            case VS_SLEEP://write keyword
                rc = iacore_vs_configure();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to enable voice sense mode = %d\n", __func__, rc);
                    goto error;
                }
                iacore->fw_state = VS_MODE;
                break;
            case FW_SLEEP:
                rc = iacore_set_chip_sleep();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to put the chip to sleep = %d\n",
                        __func__, rc);
                    goto error;
                }
                iacore->fw_state = FW_SLEEP;
                break;
            case IO_STREAMING:
                rc = iacore_set_iostreaming(IACORE_IOSTREAM_ENABLE);
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to start iostream = %d\n",
                        __func__, rc);
                    goto error;
                }
                iacore->fw_state = IO_STREAMING;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n", __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        case HW_BYPASS:
            switch (new_state) {
            case SBL:
            case FW_LOADED:
            case FW_HW_BYPASS:
            case VS_MODE:
            case VS_SLEEP:
            case FW_SLEEP:
                /* wakeup the chip */
                rc = iacore_stop_sbl_bypass();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to stop hw bypass = %d\n",
                        __func__, rc);
                    goto error;
                }
                iacore->fw_state = SBL;
                break;
            case SW_BYPASS:
            case IO_STREAMING:
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        case FW_HW_BYPASS:
            switch (new_state) {
            case FW_LOADED:
            case VS_MODE:
            case VS_SLEEP:
            case FW_SLEEP:
            case IO_STREAMING:
                rc = iacore_stop_sbl_bypass();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to stop hw bypass = %d\n",
                        __func__, rc);
                    goto error;
                }
                iacore->fw_state = FW_LOADED;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case SW_BYPASS:
            //case IO_STREAMING:
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        case SW_BYPASS:
            switch (new_state) {
            case FW_LOADED:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case VS_MODE:
            case VS_SLEEP:
            case FW_SLEEP:
                rc = iacore_stop_active_route();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to put the chip to sleep = %d\n",
                        __func__, rc);
                    goto error;
                }
                iacore->fw_state = FW_LOADED;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case IO_STREAMING:
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;
        case IO_STREAMING:
            switch (new_state) {
            case FW_LOADED:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case VS_MODE:
            case VS_SLEEP:
            case FW_SLEEP:
                rc = iacore_set_iostreaming(IACORE_IOSTREAM_DISABLE);
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to stop iostreaming = %d\n",
                        __func__, rc);
                    goto error;
                }
                iacore->fw_state = VS_MODE;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        case VS_MODE://fourth
            switch (new_state) {
            case VS_SLEEP:
                rc = iacore_set_vs_sleep();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to put the chip to sleep = %d\n", __func__, rc);
                    goto error;
                }
                iacore->fw_state = VS_SLEEP;
                break;
            case FW_LOADED:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case FW_SLEEP:
                rc = iacore_stop_active_route();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s: failed to put the chip to sleep = %d\n",
                        __func__, rc);
                    goto error;
                }
                iacore->fw_state = FW_LOADED;
                break;
            case VS_BURSTING:
                /* Busting is possible only from VS mode */
                rc = ia6xx_set_streaming_burst(IACORE_STREAM_ENABLE);
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("failed to start streaming %d\n",rc);
                    rc = -EBUSY;
                    goto error;
                }
                iacore->fw_state = VS_BURSTING;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case IO_STREAMING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        case VS_SLEEP:
            switch (new_state) {
            case IO_STREAMING:
            case FW_LOADED:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case FW_SLEEP:
                /* wake up the chip from voice sense sleep */
                rc = iacore_wakeup();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s() wakeup failed rc = %d\n",
                            __func__, rc);
                    goto error;
                }
                iacore->fw_state = FW_LOADED;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case VS_MODE:
            //case IO_STREAMING:
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        case VS_BURSTING:
            switch (new_state) {
            case FW_LOADED:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case VS_MODE:
            case VS_SLEEP:
            case FW_SLEEP:
                rc = ia6xx_set_streaming_burst(IACORE_STREAM_DISABLE);
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s(): failed to turn off streaming: %d\n",
                        __func__, rc);
                    rc = -EIO;
                    goto error;
                }
                iacore->fw_state = VS_MODE;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case IO_STREAMING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;
        case FW_SLEEP:
            switch (new_state) {
            case FW_LOADED:
            case FW_HW_BYPASS:
            case SW_BYPASS:
            case VS_MODE:
            case VS_SLEEP:
            case IO_STREAMING:
                /* wake up the chip */
                rc = iacore_wakeup();
                if (rc) {
                    KNOWLES_SMART_MIC_DEBUG("%s() wakeup failed rc = %d\n",
                            __func__, rc);
                    goto error;
                }
                iacore->fw_state = FW_LOADED;
                break;
            case HW_BYPASS:
                KNOWLES_SMART_MIC_DEBUG("%s: May not be valid state, bypass is possible from firmware load state\n",
                     __func__);
            case VS_BURSTING:
            default:
                KNOWLES_SMART_MIC_DEBUG("%s() Invalid transition requested = %d\n",
                            __func__, new_state);
                rc = -EINVAL;
                break;
            }
            break;

        default:
            KNOWLES_SMART_MIC_DEBUG("%s current mode is invalid = %d\n",
                __func__, iacore->fw_state);

            rc = -EINVAL;
            goto error;
            break;
        }

        if (rc) {
            KNOWLES_SMART_MIC_DEBUG("Error changing the power state:%d from %d to %d\n",
                rc, iacore->fw_state, new_state);
            break;
        }
    }
    error:
    return rc;
}

struct iacore_voice_sense * iacore_vs_init()
{
    struct iacore_voice_sense *voice_sense = NULL;

    voice_sense = (struct iacore_voice_sense *)app_smart_mic_mempool_malloc(sizeof(struct iacore_voice_sense));
    if (NULL == voice_sense) {
        KNOWLES_SMART_MIC_DEBUG("[%s] Creating voice sense private structure has failed\n\r", __func__);
        return NULL;
    } else {
        KNOWLES_SMART_MIC_DEBUG("[%s] voice_sense_addr=%x  malloc_len=%d",__func__, voice_sense,sizeof(struct iacore_voice_sense));
    }

    /* Initialize variables */
#if defined (VOICEWAKE_ALGO_ID_A5)
    voice_sense->hw = "knowles_firmware/sensory_algo/sysConfig.bin";
    voice_sense->vs = "knowles_firmware/sensory_algo/boskoApp.bin";
#elif defined (VOICEWAKE_ALGO_ID_AE)
    voice_sense->hw = "knowles_firmware/retune_algo/sysConfig.bin";
    voice_sense->vs = "knowles_firmware/retune_algo/boskoApp.bin";
#else
    voice_sense->hw = "knowles_firmware/knowles_algo/sysConfig.bin";
    voice_sense->vs = "knowles_firmware/knowles_algo/boskoApp.bin";
#endif

    voice_sense->kw_model_loaded = FALSE;
    voice_sense->params.rate = IA_16KHZ;
    voice_sense->params.mode = IA_CVQ_MODE;
    voice_sense->params.format = IA_FORMAT_Q15;
#if defined (VOICEWAKE_ALGO_ID_A5)
    voice_sense->params.no_of_samples_per_frame = IA_15MS_FRAME;
#elif defined (VOICEWAKE_ALGO_ID_AE)
    voice_sense->params.no_of_samples_per_frame = IA_12P5MS_FRAME;
#else
    voice_sense->params.no_of_samples_per_frame = IA_16MS_FRAME;
#endif
    voice_sense->params.kw_preserve = IA_PRESERVE_KW;
    voice_sense->params.vad = IA_NO_VAD;
    voice_sense->oem_sensitivity = IA_OEM_SENSITIVITY_VALUE;

    file_read = (unsigned char *)app_smart_mic_mempool_malloc(IA6XX_WDB_BLOCK_SIZE);

    return voice_sense;
}


void iacore_vs_exit(struct iacore_voice_sense *voice_sense)
{
    int8 i;
    KNOWLES_SMART_MIC_DEBUG("[%s]\n", __func__);

    if(voice_sense->kw) {
        for(i=0; i<voice_sense->kw_count; i++)
            voice_sense->kw[i] = NULL;

        voice_sense->kw_model_loaded = FALSE;
    }
    if (voice_sense->vs) {
        voice_sense->vs = NULL;
    }
    if (voice_sense->hw) {
        voice_sense->hw = NULL;
    }

    app_smart_mic_mempool_free( voice_sense, sizeof(voice_sense) );
    app_smart_mic_mempool_free( file_read, sizeof(file_read) );
    
}

