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
 * @date 2023.02.15         v1.0
 *
 ****************************************************************************/
#ifndef __SOUND_H__
#define __SOUND_H__

#include "SoundDef.h"
#include "SoundQueue.h"
#include "SoundSmManager.h"
#include "cmsis_os.h"

#define SOUND_VERSION_MAJOR         1
#define SOUND_VERSION_MINOR         3
#define SOUND_VERSION_BUILD         2
#define SOUND_VERSION_REVISION      52

typedef enum {
    /**
     * RAW Channel designed for custom use
     */
    TWS_CHNL_PROC_RAW = 0,

    /**
     * L & R Audio Channel switch
     */
    TWS_CHNL_PROC_AUDIO_CHNL_SWITCH,

    /**
     * L & R TWS side comfirm
     */
    TWS_CHNL_PROC_L_R_SIDE_CONFIRM,

    /**
     * TWS Mode chang sync
     */
    TWS_CHNL_PROC_MODE_SYNC,
} TwsChnlProc_t;

typedef enum {
    AUDIO_CHNL_STATE_IDLE,
    AUDIO_CHNL_STATE_START,
    AUDIO_CHNL_STATE_PS_START,
    AUDIO_CHNL_STATE_READY,
    AUDIO_CHNL_STATE_PS_READY,
} audioChnlSwitchProcState;

typedef struct {
    audioChnlSwitchProcState state;
    osTimerId timer_id;
} audioChnlSwitchProcCtl;

typedef enum {
    AUDIO_CHNL_SWITCH_REQ,
    AUDIO_CHNL_SWITCH_RSP,
} audioChnlSwitchType;

typedef struct {
    uint32_t id;
    uint32_t tick;
} audioChnlSwitchReqPkt;

typedef struct {
    uint32_t id;
    uint32_t accept;
    uint32_t exeTick;
} audioChnlSwitchRspPkt;

typedef struct {
    audioChnlSwitchType type;

    union {
        audioChnlSwitchReqPkt req;
        audioChnlSwitchRspPkt rsp;
    } pkt;

} audioChnlSwitchPkt;

typedef struct {
    SoundTWSSide reqSide;
} LRSideConfirmPkt;

typedef struct {
    SoundMode target;
} modeSyncPkt;

class AppSound : public CppObject
{
private:
    osThreadId threadID;
    osMailQId mboxID;
    SoundSmManager* pSmMgr;
    SoundQueue<SoundEvtPkt>* evtqueue;
    SoundSmType currMode = SM_MAX;
    SoundSmType lastMode = SM_MAX;
    SoundState currState = SoundDisabled;

    bool smBusy = false;

    SoundEventCallback userEventCallback;
    twsRecvDataFunc _twsRecvDataHook = nullptr;

    void showVersion();

    void btInit();

    bool twsEnabledInRecord();

    void mboxPut(SoundEvtPkt* pkt);
    osEvent mboxGet(uint32_t millisec);
    void mboxFree(SoundEvtPkt* pkt);

    bool isUserEvent(SoundEvtPkt& evtpkt);
    bool userEventCheck(SoundEvtPkt& evtpkt);
    bool isHighPriorityUsrEvent(SoundEvtPkt& evtpkt);

    void modeEventHandle(SoundEvtPkt& evtpkt);
    void smEventHandle(SoundEvtPkt& evtpkt);
    void statusEventHandle(SoundEvtPkt& evtpkt);
    void commonTaskEventHandle(SoundEvtPkt& evtpkt);
    void usrTaskEventHandle(SoundEvtPkt& evtpkt);

public:
    AppSound();
    ~AppSound();

    static void modeReadyCb(SoundSmType type);
    static void eventRunCompleteCb();

    static const char* state2str(SoundState state);
    static const char* mode2str(SoundSmType mode);
    static const char* event2str(SoundEvtPkt& event);

    void modeInit(bool initByRecord);
    void run();
    void showInfo(SoundEvtPkt &evtpkt);
    void eventHandle(SoundEvtPkt& evtpkt);
    bool eventEntry(SoundEvtPkt& evtpkt);
    bool eventEntry(SoundEvt evt);
    bool modeSwitch(SoundSmType mode);

    SoundMode getCurrMode();
    SoundBisRole getCurrBisRole();

    void cancelPage (bt_bdaddr_t *addr);
    bool getRemoteBtName(const bt_bdaddr_t *remote_addr, char *nameStr, uint8_t *nameLen);
    bool isTwsAddress(const bt_bdaddr_t *btAddr);
    bool cancelTwsConnection();
    SoundTWSNvRole currTwsNvRole();
    SoundTWSRole currTwsRole();
    bool twsRoleSwitch();
    SoundAudioChnl currAudioChannel();
    bool enableMultipoint();
    bool disableMultipoint();
    bool getPairedDeviceList(bt_bdaddr_t d_list[], uint8_t size, uint8_t *count);
    bool cleanPairedDeviceList();
    bool cleanPairedDeviceRecord(const bt_bdaddr_t *device_addr);
    bool disconnectDevice(const bt_bdaddr_t *device_addr);
    bool connectDevice(const bt_bdaddr_t *device_addr);
    bool connectTws();
    bool autoConnect();
    bool disconnectAll();
    void connectingTwsFailedHandle(uint8_t reason);

    void shutdown();

    /* TWS interactive */
    bool twsSendData(TwsChnlProc_t ch, uint8_t *dataBuf, uint16_t dataLen);

    bool twsRawProc(uint8_t *dataBuf, uint16_t dataLen);
    void twsRawProcHndl(uint8_t *dataBuf, uint16_t dataLen);

    audioChnlSwitchProcCtl _audioChnlSwitchCtl;
    void twsAudioChannelSwitchProcInit();
    void twsAudioChannelSwitch();
    bool twsAudioChannelSwitchProc();
    void twsAudioChannelSwitchProcHndl(audioChnlSwitchPkt &packet);

    bool twsLeftRightSideConfirmProc();
    void twsLeftRightSideConfirmProcHndl(LRSideConfirmPkt &packet);

    bool twsModeSyncProc(SoundMode mode);
    void twsModeSyncProcHndl(modeSyncPkt &packet);

    void regUserEventCb(SoundEventCallback eventCallback);
    void regTwsRecvDataCb(twsRecvDataFunc f);
    void btExitPairingMode();
    uint8_t btGetA2dpPlayPauseState(uint8_t device_id);
    void btGetA2dpState(bt_bdaddr_t remote_addr);
    void btGetAvrcpState(bt_bdaddr_t remote_addr);
    void btGetHfpState(bt_bdaddr_t remote_addr);
    void btGetCallState(bt_bdaddr_t remote_addr);
    void btCloseAccessMode(bool disable);
    static AppSound* getInstance()
    {
        static AppSound* ins = nullptr;
        if (ins == nullptr) {
            ins = new AppSound();
        }
        return ins;
    }
};

void soundInitUserApp();

#endif /*__SOUND_H__ */
