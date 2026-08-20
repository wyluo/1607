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
 * @author wangzhuli
 * @date 2023.02.20         v1.0
 *
 ****************************************************************************/
#ifndef __SOUND_ADAPTOR_H__
#define __SOUND_ADAPTOR_H__

#include "SoundDef.h"

uint32_t saBtTwsTicks();
bool saBtIsTwsAddress(const bt_bdaddr_t *btAddr);
bool saTwsEnabledInRecord();
bool saTwsIsConnected();
bool saTwsIsNvMaster();
bool saTwsIsNvSlave();
bool saTwsIsMaster();
bool saTwsIsSlave();
bool saTwsRoleSwitch();
uint32_t saAudioChannelGet();
void saTwsAudioChnlSwitch();
SoundTWSSide saTwsCurrSide();
void saTwsSideConfig(SoundTWSSide side);
void saRegisterTwsRecvDataCallback(void (*fn)(uint8_t *, uint16_t));
bool saTwsSendData(uint8_t *data_buf, uint16_t data_len);
void saBtInit();
void saBtSettingLoad();
void saBtEnable();
void saBtPairing();
void saBtExitPairing();
void saBtKeepOnlyMobileLink();
void saBtDisable();
void saBtCancelPage(bt_bdaddr_t *addr);
bool saBtStashAccessMode();
void saBtPopAccessMode();
bool saAudioIsStreaming();
bool saBtGetRemoteName(const bt_bdaddr_t *remote_addr, char *nameStr, uint8_t *nameLen);
bool saBtSupportMultipoint();
bool saBtEnableMultipoint();
bool saBtDisableMultipoint();
bool saBtGetPairedDeviceList(bt_bdaddr_t d_list[], uint8_t size, uint8_t* count);
bool saBtCleanPairedDeviceList();
bool saBtCleanPairedDeviceRecord(const bt_bdaddr_t *device_addr);
bool saBtDisconnectDevice(const bt_bdaddr_t *device_addr);
bool saBtConnectDevice(const bt_bdaddr_t *device_addr);
bool saBtConnectTws();
bool saBtAutoConnect();
bool saBtDisconnectAll();
void saBtShutdown();
void saBtLoadDeviceFromRecord();

bt_bdaddr_t* saBtGetPeerTwsDeviceAddress();
void saBtCancelALLConnectingDevices();
bool saBtUpdateTwsInfo(bt_bdaddr_t* peerAddr, SoundTWSRole role, SoundTWSSide side, uint8_t* nameStr, uint8_t nameLen);
bool saBtResetOrigin();

void saStashRecord();
void saPopRecord();

void saDeleteTwsConnRecord();
void saUpdateFreemanMaskFromRecord();
uint8_t saGetA2dpPlayPauseState(uint8_t device_id);
void saGetA2dpState(bt_bdaddr_t remote_addr);
void saGetAvrcpState(bt_bdaddr_t remote_addr);
void saGetHfpState(bt_bdaddr_t remote_addr);
void saGetCallState(bt_bdaddr_t remote_addr);


void saBtCloseAccessMode(bool disable);
#endif /*__SOUND_ADAPTOR_H__ */
