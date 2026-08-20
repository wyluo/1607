#ifndef __APP_BIXBY_THIRDPART_H
#define __APP_BIXBY_THIRDPART_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __BIXBY_VOICE__

#define APP_BIXBY_TWS_ROLE_SWITCH_PREPARE_TIMEOUT_VALUE          (800)

typedef enum
{
    BIXBY_SHARE_INFO_TRIGGER_REASON_TWS_SWITCH = 0x00,
    BIXBY_SHARE_INFO_TRIGGER_REASON_SYNC = 0x01,
} BIXBY_SHARE_INFO_TRIGGER_REASON_E;

typedef struct
{
    uint8_t     channel_connected;
    uint8_t     hotword_detected;
    bool        bixby_enable;
    bool        bixby_need_resume_after_roleswitch;
    uint32_t    bixby_upstream_read_offset;
    uint32_t    bixby_hotword_encode_queue_offset;
} __attribute__ ((__packed__))BIXBY_VOICE_INFO_T;

/*****************************************************************************
 Prototype    : app_bixby_on
 Description  : enable bixby function. After open bixby, then it starts to detect hibixby hotword.
                Customer UI calls it, Need call it at both earbuds side. For two scenario, customer ui will call it:
                scenario#1: when wearable rfcomm connected, if previous bixby is enalbe, call it in spp connected event.
                scenario#2: user open bixby button in wearable app, then call it.
 Input        : role_switch_flag - check whether it is role switch procedure.
                                    false: user control to open bixby funciton, it is passed by external customer UI.
                                    true:  role switch cause to switch on bixby internally, it is passed by BES internal SDK.
 Output       : None
 Return Value : true - success; false - failure.
 Calls        :
 Called By    :

 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
bool app_bixby_on(bool role_switch_flag);

/*****************************************************************************
 Prototype    : app_bixby_off
 Description  : disable bixby function. After disalbe bixby, it will trigger to stop mic capture streaming.
                Customer UI calls it, Need call it at both earbuds side. For two scenario, customer ui will call it:
                scenario#1: user close bixby button in wearable app, then call it.
                scenario#2: buds control spp disconnected, just call it.
 Input        : role_switch_flag - check whether it is role switch procedure.
                                    false: user control to close bixby funciton, it is passed by external customer UI.
                                    true:  role switch cause to switch on bixby internally, it is passed by BES internal SDK.
 Output       : None
 Return Value : true - success; false - failure.
 Calls        :
 Called By    :

 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
bool app_bixby_off(bool role_switch_flag);

/*****************************************************************************
 Prototype    : app_bixby_set_language
 Description  : set bixby languange model for detecting algorithm. After update it, Need close bixby and open bixby 
                agian, it will take effect.
 Input        : lang - language mode index.
                        0: BIXBY_MODEL_DEFAULT;
                        1: BIXBY_MODEL_DE_DE;
                        2: BIXBY_MODEL_EN_GB;
                        3: BIXBY_MODEL_EN_US;
                        4: BIXBY_MODEL_ES_ES;
                        5: BIXBY_MODEL_FR_FR;
                        6: BIXBY_MODEL_IT_IT;
                        7: BIXBY_MODEL_KO_KR;
                        8: BIXBY_MODEL_PT_BR;
                        9: BIXBY_MODEL_ZH_CN;
 Output       : None
 Return Value : true - success; false - failure.
 Calls        :
 Called By    :
 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
bool app_bixby_set_language(int lang);


/*****************************************************************************
 Prototype    : TwaAudioBixbyWakeup
 Description  : It is implemented by customer UI, add here just in order to pass compile.
 Input        : None
 Output       : None
 Return Value : zero - success; no-zero - failure.
 Calls        :
 Called By    :
 History        :
 Date         : 2021/03/28
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
int TwaAudioBixbyWakeup(void);
#endif

//BES sdk internal interface
void app_bixby_voice_env_init(void);
void app_bixby_hotword_detect_value_set(bool enable);
bool app_bixby_hotword_detect_value_get(void);
void app_bixby_voice_channel_connect_state_set(bool enable);
bool app_bixby_voice_channel_connect_state_get(void);
void app_bixby_voice_upstream_read_offset_set(uint32_t read_offset);
uint32_t app_bixby_voice_upstream_read_offset_get(void);
void app_bixby_hotword_detect_encode_offset_set(uint32_t encode_read_offset);
uint32_t app_bixby_hotword_detect_encode_offset_get(void);
bool app_bixby_start_role_switch_handle(uint32_t *wait_ms);
void app_bixby_role_switch_done_handle(void);
void app_ibrt_bixby_status_send(uint8_t trigger_reason);
void app_ibrt_bixby_status_send_handle(uint8_t *p_buff, uint16_t length);
void app_ibrt_bixby_status_send_rsp_timeout_handle(uint8_t *p_buff, uint16_t length);
void app_ibrt_bixby_status_send_rsp_handle(uint8_t *p_buff, uint16_t length);
void app_bixby_on_resume_handle(void);
void app_bixby_on_suspend_handle(void);
void app_bixby_resume_flag_set(uint8_t resume_flag);
bool app_bixby_enable_status_get(void);
void app_bixby_set_active_device_id(uint8_t device_id);

#ifdef __cplusplus
}
#endif

#endif
