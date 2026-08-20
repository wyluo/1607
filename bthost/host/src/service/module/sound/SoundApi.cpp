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

#include "Sound.h"

constexpr size_t cpp_heap_size = 1024 * 3;
static uint8_t cpp_heap_buffer[cpp_heap_size];

#ifdef __cplusplus
extern "C" {
#endif

void soundInit(bool initByRecord)
{
    static bool init_done = false;

    if (init_done) {
        return;
    }
    init_done = true;
    LOG_I("********** SOUND Init Begin **********");
    CppObject::register_pool_buffer(cpp_heap_buffer, cpp_heap_size);
    AppSound *psound = AppSound::getInstance();
    soundInitUserApp();
    psound->modeInit(initByRecord);
    LOG_D("---------- SOUND Init End   ----------");
}

void soundRegisterEvtCallback(SoundEventCallback eventCallback)
{
    AppSound *psound = AppSound::getInstance();
    psound->regUserEventCb(eventCallback);
}

bool soundBtEnable()
{
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvBtEnable;
    return psound->eventEntry(evtPkt);
}

bool soundBtPairing()
{
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvBtPairing;
    return psound->eventEntry(evtPkt);
}

void soundBtExitPairing()
{
    AppSound *psound = AppSound::getInstance();
    psound->btExitPairingMode();
}

bool soundBtDisable()
{
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvBtDisable;
    return psound->eventEntry(evtPkt);
}

bool soundGetRemoteBtName(const bt_bdaddr_t *remote_addr, char *nameStr, uint8_t *nameLen)
{
    AppSound *psound = AppSound::getInstance();

    return psound->getRemoteBtName(remote_addr, nameStr, nameLen);
}

bool soundEnterFreeman()
{
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvModeSwitch;
    evtPkt.data.mode = SM_Freeman;

    if (psound->getCurrMode() == MODE_TWS) {
        psound->twsModeSyncProc(MODE_FREEMAN);
    }

    return psound->eventEntry(evtPkt);
}

bool soundEnterTws(SoundTWSInfo *info)
{
    AppSound *psound = AppSound::getInstance();
    SoundSm::updateTwsInfo(info);
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvModeSwitch;
    evtPkt.data.mode = SM_TWS;
    return psound->eventEntry(evtPkt);
}

bool soundEnterBis()
{
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvModeSwitch;
    evtPkt.data.mode = SM_BIS;
    return psound->eventEntry(evtPkt);
#else
    LOG_D("Warning:Don't support Bis,please check");
    return false;
#endif
}

SoundMode soundGetCurrMode()
{
    AppSound *psound = AppSound::getInstance();
    return psound->getCurrMode();
}

SoundBisRole soundGetCurrBisRole()
{
    AppSound *psound = AppSound::getInstance();
    return psound->getCurrBisRole();
}

bool soundIsBisMode()
{
    if (soundGetCurrBisRole() == BIS_ROLE_UNKNOWN) {
        LOG_D("SOUND: BIS mode close");
        return false;
    } else {
        LOG_D("SOUND: BIS mode open");
        return true;
    }
}

bool soundTwsCancelConnection()
{
    AppSound *psound = AppSound::getInstance();
    return psound->cancelTwsConnection();
}

SoundTWSNvRole soundTwsNvRoleGet()
{
    AppSound *psound = AppSound::getInstance();
    return psound->currTwsNvRole();
}

SoundTWSRole soundTwsRoleGet()
{
    AppSound *psound = AppSound::getInstance();
    return psound->currTwsRole();
}

bool soundTwsRoleSwitch()
{
    AppSound *psound = AppSound::getInstance();
    return psound->twsRoleSwitch();
}

SoundAudioChnl soundAudioChannelGet()
{
    AppSound *psound = AppSound::getInstance();
    return psound->currAudioChannel();
}

bool soundTwsAudioChannelSwitch()
{
    AppSound *psound = AppSound::getInstance();
    return psound->twsAudioChannelSwitchProc();
}

void soundTwsRegisterRecvDataCallback(twsRecvDataFunc fn)
{
    AppSound *psound = AppSound::getInstance();
    psound->regTwsRecvDataCb(fn);
}

bool soundTwsSendData(uint8_t *dataBuf, uint16_t dataLen)
{
    AppSound *psound = AppSound::getInstance();
    return psound->twsRawProc(dataBuf, dataLen);
}

bool soundIsTwsAddress(const bt_bdaddr_t *btAddr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->isTwsAddress(btAddr);
}

bool soundEnableMultipoint()
{
    AppSound *psound = AppSound::getInstance();
    return psound->enableMultipoint();
}

bool soundDisableMultipoint()
{
    AppSound *psound = AppSound::getInstance();
    return psound->disableMultipoint();
}

bool soundBtGetPairedDeviceList(bt_bdaddr_t d_list[], uint8_t size, uint8_t *count)
{
    AppSound *psound = AppSound::getInstance();
    return psound->getPairedDeviceList(d_list, size, count);
}

bool soundBtCleanPairedDeviceList()
{
    AppSound *psound = AppSound::getInstance();
    return psound->cleanPairedDeviceList();
}

bool soundBtCleanPairedDeviceRecord(const bt_bdaddr_t* device_addr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->cleanPairedDeviceRecord(device_addr);
}

bool soundBtDisconnectDevice(const bt_bdaddr_t *device_addr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->disconnectDevice(device_addr);
}

bool soundBtConnectDevice(const bt_bdaddr_t *device_addr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->connectDevice(device_addr);
}

bool soundBtAutoConnect()
{
    AppSound *psound = AppSound::getInstance();
    return psound->autoConnect();
}

bool soundBtConnectTws()
{
    AppSound *psound = AppSound::getInstance();
    return psound->connectTws();
}

bool soundBtDisconnectAll()
{
    AppSound *psound = AppSound::getInstance();
    return psound->disconnectAll();
}

void soundShutdown()
{
    AppSound *psound = AppSound::getInstance();
    psound->shutdown();
}

/// inner use
bool soundEventEntry(SoundEvt evt)
{
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = evt;
    return psound->eventEntry(evtPkt);
}

bool soundSubComplete(SoundEvt extEvt)
{
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvSmSubComplete;
    evtPkt.data.extEvt = extEvt;
    return psound->eventEntry(evtPkt);
}

bool soundComplete(SoundEvt extEvt)
{
    AppSound *psound = AppSound::getInstance();
    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvSmComplete;
    evtPkt.data.extEvt = extEvt;
    return psound->eventEntry(evtPkt);
}

bool soundTwsLeftRightSideConfirm()
{
    AppSound *psound = AppSound::getInstance();
    return psound->twsLeftRightSideConfirmProc();
}

void soundTwsConnectingFailedHandle(uint8_t reason)
{
    AppSound *psound = AppSound::getInstance();
    psound->connectingTwsFailedHandle(reason);
}

uint8_t soundBtGetA2dpPlayPauseState(uint8_t device_id)
{
    AppSound *psound = AppSound::getInstance();
    return psound->btGetA2dpPlayPauseState(device_id);
}

void soundBtGetA2dpState(bt_bdaddr_t remote_addr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->btGetA2dpState(remote_addr);
}

void soundBtGetAvrcpState(bt_bdaddr_t remote_addr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->btGetAvrcpState(remote_addr);
}

void soundBtGetHfpState(bt_bdaddr_t remote_addr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->btGetHfpState(remote_addr);
}

void soundBtGetCallState(bt_bdaddr_t remote_addr)
{
    AppSound *psound = AppSound::getInstance();
    return psound->btGetCallState(remote_addr);
}

void soundBtCloseAccessMode(bool disable)
{
    AppSound *psound = AppSound::getInstance();
    psound->btCloseAccessMode(disable);
}

#ifdef __cplusplus
}
#endif
