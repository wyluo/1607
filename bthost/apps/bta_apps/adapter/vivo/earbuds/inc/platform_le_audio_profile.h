#ifndef __PLATFORM_LE_AUDIO_PROFILE_H
#define __PLATFORM_LE_AUDIO_PROFILE_H

#include "platform_base_bluetooth_types.h"
//以下的函数参数的类型定义在vivo_base_bluetooth_types.h
// OS调用注册函数，将service层函数注册到adapter，并在sdk中进行调用
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LEA BAP协议中的 ascs服务 ，手机对耳机的ase进行codec config设置 【参数： 1、执行此条指令的与耳机连接的手机的地址 2、耳机执行codec config的结果，比如手机发来的参数是否合法】
 * @param {void} *function   举例 void svc_conn_lea_bap_ase_codec_configure_report(bdaddr addr, BAP_ASE_CONTROL_RESULT_E result)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_ase_codec_configure_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LEA BAP协议中的 ascs服务 ，手机对耳机的ase进行qos  config设置 【参数： 1、执行此条指令的与耳机连接的手机的地址 2、耳机执行qos config的结果，比如手机发来的参数是否合法】
 * @param {void} *function   举例 void svc_conn_lea_ase_qos_configure_report(bdaddr addr, BAP_ASE_CONTROL_RESULT_E result)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_ase_qos_configure_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LEA BAP协议中的 ascs服务 ，手机对耳机的ase进行enable设置 【参数： 1、执行此条指令的与耳机连接的手机的地址 2、耳机执行enable的结果，比如手机发来的参数是否合法】
 * @param {void} *function   举例 void svc_conn_lea_ase_enable_report(bdaddr addr, BAP_ASE_CONTROL_RESULT_E result, BAP_AUDIO_CONTEXT_E the_audio_context)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_ase_enable_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LEA BAP协议中的 ascs服务 ，手机对耳机的ase进行disable设置 【参数： 1、执行此条指令的与耳机连接的手机的地址 2、耳机执行disable的结果，比如手机发来的参数是否合法】
 * @param {void} *function   举例 void svc_conn_lea_ase_disable_report(bdaddr addr, BAP_ASE_CONTROL_RESULT_E result)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_ase_disable_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LEA BAP协议中的 cis链路 ，手机对耳机建立CIS链路 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、这条cis的相关参数，比如maxPduMtoS，isoInterval，nse，bnMtoS，ftMtoS等等】
 * @param {void} *function   举例 void svc_conn_lea_cis_established_report(bdaddr addr, BAP_CIS_ESTABLISHED_PARAM_REPORT_T *p_cis_param)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_cis_established_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用： LEA BAP协议中的 cis链路 ，手机对耳机断开CIS链路 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、cis断开的原因，比如手机主动断开、超时等等】
 * @param {void} *function   举例 void svc_conn_lea_cis_disconnected_report(bdaddr addr, uint8 disconnect_reason)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_cis_disconnected_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LEA MCP协议中的 mcs服务 ，耳机主动对手机的相关特性进行enable notify的注册，当执行这个步骤时候，需要调用这个回调函数 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、执行的这个特性的UUID  为 CHAR_MEDIA_STATE 和 CHAR_MEDIA_CONTROL_POINT】
 * @param {void} *function   举例 void svc_conn_lea_mcp_char_reg_ntf_report(bdaddr addr,CHARACTERISTIC_UUID_E char_uuid)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_mcp_char_reg_ntf_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用:LEA MCP协议中的 mcs服务 ，耳机主动对手机的相关特性进行enable notify的注册，手机会通知耳机，这个特性是否注册成功 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、执行的这个特性的UUID  为 CHAR_MEDIA_STATE 和 CHAR_MEDIA_CONTROL_POINT,3、执行结果 】
 * @param {void} *function   举例 void svc_conn_lea_mcp_char_reg_ntf_result_report(bdaddr addr,CHARACTERISTIC_UUID_E char_uuid, uint16 result)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_mcp_char_reg_ntf_result_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用:描述： LEA MCP协议中的 mcs服务 ，手机将自己的媒体播放器的播放状态，同步给耳机，通过特性CHAR_MEDIA_STATE 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、CHAR_MEDIA_STATE这个特性发给耳机的状态，例如INACTIVE /PLAYING/PAUSED/SEEKED】
 * @param {void} *function   举例 void svc_conn_lea_mcp_char_media_state_change_report(bdaddr addr,MEDIA_STATE_E state) 
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_mcp_char_media_state_change_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用: 描述： LEA TMAP协议中的 TMAS服务 ，手机来读取耳机的role  特性是CHAR_TMAP_ROLE 的时候，需要调用这个回调函数【入参： 1、执行此条指令的与耳机连接的手机的地址 2、读取结果，读取是否成功】
 * @param {void} *function   举例 void svc_conn_lea_tmap_read_audio_role_from_phone_to_tws_report(bdaddr addr,uint32 result) // TMAP协议中，手机read 耳机的 role。
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_tmap_read_audio_role_from_phone_to_tws_report_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用: 描述： LEA TMAP协议中的 TMAS服务 ，耳机来读取手机的role  特性是CHAR_TMAP_ROLE】 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、读取结果，读取是否成功？  3、读取的role值 即CHAR_TMAP_ROLE这个特性的值】
 * @param {void} *function   举例 void svc_conn_lea_tmap_read_audio_role_from_tws_to_phone_report(bdaddr addr,uint32 result,uint16 audio_role) // TMAP协议中，耳机read 手机的 role，并打印出来具体的数值。
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * audio_role   参照 TMAP_ROLE_E
 * @return {*}
 */
void ada_bt_report_lea_tmap_read_audio_role_from_tws_to_phone_report_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用: 描述： LEA bap协议中的 pacs服务 ，手机来读取耳机的sink pac  特性是sink pac 的时候，需要调用这个回调函数【入参： 1、执行此条指令的与耳机连接的手机的地址 2、读取结果，读取是否成功】
 * @param {void} *function   举例 void svc_conn_lea_pacs_read_sink_pac_from_phone_to_tws_report(bdaddr addr,uint32 result) // TMAP协议中，手机read 耳机的 sink pac
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_lea_pacs_read_sink_pac_from_phone_to_tws_report_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用: 描述： LEA vcp协议中的 vcs服务 ，手机主动对耳机的相关特性进行enable notify的注册 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、注册的特性的uuid 即CHAR_VOLUME_FLAGS /CHAR_VOLUME_STATE   3、注册的结果，耳机是否把这个特性注册enable notify成功】
 * @param {void} *function   举例 void svc_conn_lea_vcp_char_reg_ntf_by_phone_report(bdaddr addr,uint32 char_uuid, VCP_RESULT_E result) //  手机对耳机的vcp的特性 进行注册
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * char_uuid:CHAR_VOLUME_FLAGS /CHAR_VOLUME_STATE  参照CHARACTERISTIC_UUID_E
 * 
 * @return {*}
 */
void ada_bt_report_lea_vcp_char_reg_ntf_by_phone_report_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用: 描述： LEA vcp协议中的 vcs服务 ，手机设置耳机的音量，进行上报 【入参： 1、执行此条指令的与耳机连接的手机的地址 2、音量值  】
 * @param {void} *function   举例 void svc_conn_lea_vcp_set_audio_volume_from_phone_to_tws_report(bdaddr addr, uint8 volume_setting) 
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * volume_setting 参照vcs协议栈，类型是uint8，数值范围是从0到255
 * 
 * @return {*}
 */
void ada_bt_report_lea_vcp_set_audio_volume_from_phone_to_tws_report_function_register(void *function);
// 以下为执行 sdk的函数
/*
 * @Description:LEA bap协议中的 pacs服务 ，耳机在pacs的数据库中，增加耳机支持的音频能力。比如耳机可以支持基于lea的aptx编解码等 【入参： 1、编解码类型 】
 * @brief:
 * @param  codec_type
 * @参数类型解释
 * 
 * @return {*}
 */
void ada_bt_lea_pacs_add_codec(CODEC_TYPE_E codec_type);
/**
 * @Description:   LEA csip协议中的 csis服务 ，设置 sirk使用 明文还是密文  【入参： 1、加密类型  分为    ENCRYPTED_FORM,   PLAIN_TEXT_FORM   vivo项目需要使用 PLAIN_TEXT_FORM】
 * @brief:
 * @param  encrypt_type
 * @参数类型解释
 * 
 * @return {*}
 */
void ada_bt_lea_csip_set_sirk_encrypt_type(ENCRYPT_FORM_E encrypt_type);
/**
 * @Description: LEA mcp协议中的 mcs服务 ， 执行media control point 的 start操作  【入参： 1、执行此条指令的与耳机连接的手机的地址】
 * @brief:
 * @param  addr
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * 
 * @return {*}
 */
void ada_bt_lea_mcp_start(bdaddr addr);
/**
 * @Description: LEA mcp协议中的 mcs服务 ， 执行media control point 的 pause操作  【入参： 1、执行此条指令的与耳机连接的手机的地址】
 * @brief:
 * @param  addr
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * 
 * @return {*}
 */
void ada_bt_lea_mcp_pause(bdaddr addr);
/**
 * @Description: LEA mcp协议中的 mcs服务 ， 执行media control point 的 forward操作  【入参： 1、执行此条指令的与耳机连接的手机的地址】
 * @brief:
 * @param  addr
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * 
 * @return {*}
 */
void ada_bt_lea_mcp_forward(bdaddr addr);
/**
 * @Description: LEA mcp协议中的 mcs服务 ， 执行media control point 的 backward操作  【入参： 1、执行此条指令的与耳机连接的手机的地址】
 * @brief:
 * @param  addr
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * 
 * @return {*}
 */
void ada_bt_lea_mcp_backward(bdaddr addr);
/**
 * @Description:LEA TMAP协议中的 TMAS服务 ，耳机设置支持的角色role 【入参： 协议规定的role ， vivo项目中为unicast render】
 * @brief:
 * @param  audio_role
 * @参数类型解释
audio_role 参照TMAP_ROLE_E
 * 
 * @return {*}
 */
void ada_bt_lea_tmap_set_audio_role(uint16 audio_role);
/**
 * @Description: LEA vcp协议中的 vcs服务 ，耳机对手机的音量进行写入   【入参： 1、执行此条指令的与耳机连接的手机的地址 2、音量值  】
 * @brief:
 * @param  audio_role
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * volume_setting 参照vcs协议栈，类型是uint8，数值范围是从0到255
 * 
 * @return {*}
 */
void ada_bt_lea_vcp_set_audio_volume_from_tws_to_phone(bdaddr addr, uint8 volume_setting);
void platform_mono_recording_enable_mic_data_report(void);
void platform_mono_recording_disenable_mic_data_report(void);
#endif // __PLATFORM_LE_AUDIO_PROFILE_H