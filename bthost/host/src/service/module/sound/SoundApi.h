/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author      wangzhu.li
 * @date        2023.02.20
 * @version     1.0.0.1
 *
 ****************************************************************************/
#ifndef __SOUND_API_H__
#define __SOUND_API_H__

#include "SoundDef.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Sound application init initialize
 *
 * @param initByRecord          - True to load mode by NV record,
 *                                False to enter freeman mode
 * @details
 *      1. Initialize bluetooth, ibrt module.
 *      2. Malloc memory for cplusplus object.
 *      3. Create {Freeman, TWS, BIS ...} object.
 *      4. Create and start sound application thread.
 *      5. Enter Freeman or TWS mode up to nv record.
 */
void soundInit(bool initByRecord);

/**
 * @brief Turn on the sound
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Enable will only be performed when sound is disabled.
 */
bool soundBtEnable();

/**
 * @brief Enter pairing(Sound will be discoverable and connectable)
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Enter pairing will only be performed when sound is enabled.
 */
bool soundBtPairing();

/**
 * @brief Exit pairing(Sound will be not discoverable and connectable)
 *
 */
void soundBtExitPairing();

/**
 * @brief Turn off the sound
 *
 * @details
 *      1. Will be non-discoverable and non-connectable.
 *      2. Will disconnect all bt connections.
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Disable will only be performed when sound is enabled.
 */
bool soundBtDisable();

/**
 * @brief Get remote device bt name
 *
 * @param remote_addr           - [in]  Remote device BT address
 * @param nameStr               - [out] name string pointer
 * @param nameLen               - [out] name length pointer
 *
 * @return true         - Success
 * @return false        - Failed
 */
bool soundGetRemoteBtName(const bt_bdaddr_t *remote_addr, char *nameStr, uint8_t *nameLen);

/**
 * @brief Enable BT multipoint connection
 *
 * @return true         - Success
 * @return false        - Failed
 */
bool soundEnableMultipoint();

/**
 * @brief Disable BT multipoint connection
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Will keep the high priority device and disconnect the other.
 */
bool soundDisableMultipoint();

/**
 * @brief Get paired device from record
 *
 * @param d_list                - [out] device list
 * @param size                  - [in]  List size
 * @param count                 - [out] record count
 *
 * @return true         - Success
 * @return false        - Failed
 */
bool soundBtGetPairedDeviceList(bt_bdaddr_t d_list[], uint8_t size, uint8_t *count);

/**
 * @brief Clean paired device record
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Any BR/EDR connection is not allowed when clean the record list
 */
bool soundBtCleanPairedDeviceList();

/**
 * @brief Clean paired device record
 *
 * @param device_addr           - [in]  Remote device BT address
 *
 * @return true         - Success
 * @return false        - Failed
 */
bool soundBtCleanPairedDeviceRecord(const bt_bdaddr_t *device_addr);

/**
 * @brief Disconnect BR/EDR connection with the device
 *
 * @param device_addr           - [in]  Remote device BT address
 *
 * @return true         - Success
 * @return false        - Failed
 */
bool soundBtDisconnectDevice(const bt_bdaddr_t *device_addr);

/**
 * @brief Start BR/EDR connection to the device
 *
 * @param device_addr           - [in]  Remote device BT address
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note The device should be in paired record list
 */
bool soundBtConnectDevice(const bt_bdaddr_t *device_addr);

/**
 * @brief Auto reconnect TWS or remote devices
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Will try to connect TWS first if in TWS mode and then try to
 * connect the remote device loaded from NV record.
 */
bool soundBtAutoConnect();

/**
 * @brief Start TWS connection
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note If Tws connect success, will auto establish IBRT link for any
 * BR/EDR ACL connections.
 */
bool soundBtConnectTws();

/**
 * @brief Disconnect all BT conenctions
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Disconnect IBRT first then TWS. Disconnect ACL connections at last.
 */
bool soundBtDisconnectAll();

/**
 * @brief Shutdown system
 *
 * @note Will do ibrt switch first if ibrt conected then disconnect acl links
 * include BR/EDR and BLE connections, final disconnect TWS link and call system
 * shutdown HAL API.
 */
void soundShutdown();

/**
 * @brief Enter Freeman mode
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Enter Freeman will only be performed when sound is not in Freeman mode.
 */
bool soundEnterFreeman();

/**
 * @brief Enter TWS mode
 *
 * @param info          - tws pair info @see SoundTWSInfo
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Enter TWS will only be performed when sound is not in TWS mode.
 */
bool soundEnterTws(SoundTWSInfo *info);

/**
 * @brief Enter BIS mode
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note Enter TWS will only be performed when sound is not in TWS mode.
 */
bool soundEnterBis();

/**
 * @brief Get Current Mode
 *
 * @return SoundMode    - sound Mode @see SoundMode
 */
SoundMode soundGetCurrMode();

/**
 * @brief Get Current Bis Role
 *
 * @return SoundBisRole - Bis Role @see SoundBisRole
 */
SoundBisRole soundGetCurrBisRole();

/**
 * @brief Cancel TWS connection if TWS page ongoing
 *
 * @return true         - Success
 * @return false        - Failed
 */
bool soundTwsCancelConnection();

/**
 * @brief Get TWS NV Role
 *
 * @return NV_Role      - NV Role @see SoundTWSNvRole
 *
 * @note If in TWS mode, NV Role must be valid, TWS mode will use NV Master
 * bluetooth address. Nv Role is defined once enter TWS mode and never changed
 * during the whole TWS life cycle.
 */
SoundTWSNvRole soundTwsNvRoleGet();

/**
 * @brief Get TWS Role
 *
 * @return TWS_Role     - TWS Role @see SoundTWSRole
 *
 * @note TWS Role is valid if TWS link is connected in TWS mode. TWS Role Master
 * will control page/ipscan for TWS.
 */
SoundTWSRole soundTwsRoleGet();

/**
 * @brief Start TWS role switch
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note IBRT role will follow TWS role.
 */
bool soundTwsRoleSwitch();

/**
 * @brief Get current audio channel.
 *
 * @return Audio Chnl   - TWS Role @see SoundAudioChnl
 */
SoundAudioChnl soundAudioChannelGet();

/**
 * @brief Start TWS (Left/Right) audio channel switch
 *
 * @return true         - Success
 * @return false        - Failed
 */
bool soundTwsAudioChannelSwitch();

/**
 * @brief Register TWS data recv callback
 *
 * @param fn            - callback function @see twsRecvDataFunc
 *
 * @note The callback will be called when peer side send data by soundTwsSendData
 */
void soundTwsRegisterRecvDataCallback(twsRecvDataFunc fn);

/**
 * @brief Send data throuth TWS link.
 *
 * @return true         - Success
 * @return false        - Failed
 *
 * @note The max dataLen is determined by APP_TWS_MTU_SIZE(672 or 348 bytes)
 */
bool soundTwsSendData(uint8_t *dataBuf, uint16_t dataLen);

/**
 * @brief Determine the type of input bt address
 *
 * @param btAddr        - input bt address
 *
 * @return true         - the input address is tws address
 * @return false        - the input address is not tws address
 */
bool soundIsTwsAddress(const bt_bdaddr_t *btAddr);

/**
 * @brief Register event callback
 *
 */
void soundRegisterEvtCallback(SoundEventCallback eventCallback);

/**
 * @brief Get a2dp play pause contrl status of mobile device_id
 *
 * @param device        - input mobile bt address
 *
 * @return 0         - the device_id is pause contrl state
 * @return 1         - the device_id is play contrl state
 */
uint8_t soundBtGetA2dpPlayPauseState(uint8_t device_id);

/**
 * @brief Get a2dp state
 */
void soundBtGetA2dpState(bt_bdaddr_t remote_addr);

/**
 * @brief Get avrcp state
 */
void soundBtGetAvrcpState(bt_bdaddr_t remote_addr);

/**
 * @brief Get hfp state
 */
void soundBtGetHfpState(bt_bdaddr_t remote_addr);

/**
 * @brief Get call state
 */
void soundBtGetCallState(bt_bdaddr_t remote_addr);


/**
 * @brief Set access mode
 *
 * @param disable        - input disable state
 *
 * @return 0         - set access mode is 2
 * @return 1         - set access mode is 0
 */
void soundBtCloseAccessMode(bool disable);
#ifdef __cplusplus
}
#endif

#endif /*__SOUND_API_H__ */
