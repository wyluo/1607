/*
 * @Description:
 * @Author: 11140687 11140687@vivo.com
 * @Version: 0.0.1
 * @LastEditors: 11140687 11140687@vivo.com
 * @LastEditTime: 2024-12-20 09:42:08
 */
#ifndef __PLATFORM_LE_PROFILE_H
#define __PLATFORM_LE_PROFILE_H

// OS调用注册函数，将service层函数注册到adapter，并在sdk中进行调用
//以下的函数参数的类型定义在vivo_base_bluetooth_types.h
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LE gap协议中  ，LE acl连接 完成， btc上报的时候，回调这个函数  【入参： 1、地址类型，分为random和public  2、与耳机连接的手机的地址】
 * @param {void} *function   举例 void svc_conn_le_acl_connected_event_report(BT_ADDR_TYPE_E addr_type, bdaddr addr)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_le_acl_connected_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LE gap协议中  ，LE acl连接 完成， btc上报的时候，回调这个函数  【入参： 1、地址类型，分为random和public  2、与耳机连接的手机的地址3、断开的原因，比如超时，手机主动断开，耳机主动断开等等】
 * @param {void} *function   举例 void svc_conn_le_acl_disconnected_event_report(BT_ADDR_TYPE_E addr_type, bdaddr addr, HCI_STATUS_E reason)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_le_acl_disconnected_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：LE gatt协议中  ，eatt连接 完成，进行上报的时候，回调这个函数 【入参： 无】
 * @param {void} *function   举例void svc_conn_le_eatt_connected_report(void)// gatt协议中的  eatt 连上
 * @参数类型解释
 * @return {*}
 */
void ada_bt_report_le_eatt_connected_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：le的smp协议，加密完成，进行上报的时候，回调这个函数   【入参： 无】
 * @param {void} *function   举例void svc_conn_le_smp_encrypted_report(void)//SMP协议中，le acl链路完成了加密
 * @参数类型解释
 * @return {*}
 */
void ada_bt_report_le_smp_encrypted_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：连接间隔被手机修改了,  进行上报的时候，回调这个函数   【入参： 1、与耳机连接的手机的地址  2、连接间隔】
 * @param {void} *function   举例void svc_conn_le_acl_connection_interval_updated_by_phone_event_report(bdaddr addr, uint32 interval)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * interval  单位ms
 * @return {*}
 */
void ada_bt_report_le_acl_connection_interval_updated_by_phone_function_register(void *function);
/**
 * @Description:  OS调用注册回调函数
 * @brief:回调函数的作用：与耳机连接的手机的LE蓝牙地址从随机地址转换为公有地址的上报   【入参：1、解析前的random地址  2、解析后的public地址】
 * @param {void} *function   举例void svc_conn_le_acl_addr_resolved_from_random_type_to_public_type_report(bdaddr unresolved_random_addr, bdaddr resolved_public_addr)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_report_le_acl_addr_resolved_from_random_type_to_public_type_function_register(void *function);
// 以下为执行 sdk的函数
/**
 * @Description: LE 设置广播相关的参数，包括广播类型、广播类容等  【入参： 1、广播相关参数，详情看结构体 BLE_ADV_PARAM_T】
 * @brief:根据参数param的成员adv_user，来确定当前这个广播设置属于什么广播类型，比如adv_user为USER_VIVO_FASTPAIR，
 * 意味着当前的广播是vfp广播，需要在SDK中新增/维护一个对应的广播实例，并填充param数据，当再调用ada_bt_le_adv_start的参数为USER_VIVO_FASTPAIR时，
 * 将此广播打开。如果再次调用此函数，当adv_user为USER_SWIFT时，需要在SDK中新增/维护一个对应的广播实例。如果也start这个广播。
 * USER_VIVO_FASTPAIR和USER_SWIFT这两个广播，需要交替同时执行。
 * @param  BLE_ADV_PARAM_T *param
 * @参数类型解释
 *
 * @return {*}
 */
void ada_bt_le_set_adv_data(BLE_ADV_PARAM_T *param);
/**
 * @Description:开启指定这一组的广播  【入参： 1、指定的一组的index】
 * @brief:根据参数adv_index，来开启这个已经set_adv_data的广播，比如adv_index为USER_VIVO_FASTPAIR，
 * 意味着当前的广播是vfp广播，需要执行开启这个广播。
 * @param  BLE_ADV_USER_E adv_index
 * @参数类型解释
 *
 * @return {*}
 */
void ada_bt_le_adv_start(BLE_ADV_USER_E adv_index);
/**
 * @Description:停止指定这一组的广播  【入参： 1、指定的一组的index】
 * @brief:根据参数adv_index，来停止这个已经set_adv_data的广播，比如adv_index为USER_VIVO_FASTPAIR，
 * 意味着当前的广播是vfp广播，需要执行停止这个广播。
 * @param  BLE_ADV_USER_E adv_index
 * @参数类型解释
 *
 * @return {*}
 */
void ada_bt_le_adv_stop(BLE_ADV_USER_E adv_index);
/**
 * @Description: 获取指定这一组的广播的状态  【入参： 1、指定的一组的adv_index 2、状态变量的指针，将状态写入这个指针对应的变量】
 * @brief:根据参数adv_index，来获取这个广播的状态，比如adv_index为USER_VIVO_FASTPAIR，
 * 意味着当前的广播是vfp广播，需要执行获取这个广播的状态。
 * @param  BLE_ADV_USER_E adv_index, LE_ADV_STATUS_E *p_adv_status
 * @参数类型解释
 *
 * @return {*}
 */
void ada_bt_le_get_adv_status(BLE_ADV_USER_E adv_index, LE_ADV_STATUS_E *p_adv_status);
/**
 * @Description: 耳机主动断开手机的LE acl链路 【入参： 1、与耳机连接的手机的地址】
 * @brief:
 * @param  bdaddr addr
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_disconnect_le_acl_by_addr(bdaddr addr);
/**
 * @Description: 获取蓝牙地址设备的LTK 【入参：1、地址类型  2、与耳机连接的手机的地址 3、加密信息变量的指针，需要填充数据进去】
 * @brief:
 * @param  uint8_t addr_type, bdaddr addr, BLE_SM_ENCRYPT_KEY_T *p_encrypt_key)
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_get_bt_encrypted_ltk_by_addr(uint8_t addr_type, bdaddr addr, BLE_SM_ENCRYPT_KEY_T *p_encrypt_key);
/**
 * @Description: 将蓝牙地址加入到白名单（用作双连接） 【入参： 1、与耳机连接的手机的地址】
 * @brief:
 * @param  bdaddr addr
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * @return {*}
 */
void ada_bt_add_le_addr_to_white_list(bdaddr addr);
/**
 * @Description: 耳机请求手机来修改连接间隔 【入参： 1、与耳机连接的手机的地址  2、连接间隔  单位 ms】
 * @brief:
 * @param  bdaddr addr, uint32 interval
 * @参数类型解释
 * typedef struct { uint32 lap; uint8 uap; uint16 nap; } bdaddr;
 * interval 单位是ms
 * @return {*}
 */
void ada_bt_le_acl_connection_interval_update_request(bdaddr addr, uint32 interval);
#endif //__PLATFORM_LE_PROFILE_H