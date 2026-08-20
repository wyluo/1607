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

#include "Sound.h"
#include <cstring>

#include "SoundAdaptor.h"
#include "bthost_logger.h"
#include "SoundSmFatory.h"

/**
 * @brief SoundThread Define
 */
#ifndef APP_SOUND_THREAD_SIZE
#define APP_SOUND_THREAD_SIZE                   (2048)
#endif

static void appSoundThread(void const *arg);
osThreadDef(appSoundThread, osPriorityNormal, 1, APP_SOUND_THREAD_SIZE, "SoundThread");

/**
 * @brief SoundThread MailBox Define, for data exchange between threads.
 */
#define APP_SOUND_MBOX_MAX_SIZE 10
osMailQDef(mboxID, APP_SOUND_MBOX_MAX_SIZE, SoundEvtPkt);

static void appSoundThread(void const *arg)
{
    AppSound *sound = (AppSound *)arg;

    while (1) {
        sound->run();
    }
}

void soundTwsRecvData(uint8_t *dataBuf, uint16_t dataLen)
{
    AppSound *p = AppSound::getInstance();

    if (dataLen <= 1) {
        LOG_D("Warning:pls check data here");
        return;
    }

    uint8_t type = dataBuf[0];
    dataBuf += 1;
    dataLen -= 1;
    switch (type) {
        case TWS_CHNL_PROC_RAW: {
            p->twsRawProcHndl(dataBuf, dataLen);
            break;
        }
        case TWS_CHNL_PROC_AUDIO_CHNL_SWITCH: {
            audioChnlSwitchPkt pkt;
            memcpy(&pkt, dataBuf, dataLen);
            p->twsAudioChannelSwitchProcHndl(pkt);
            break;
        }
        case TWS_CHNL_PROC_L_R_SIDE_CONFIRM: {
            LRSideConfirmPkt pkt;
            memcpy(&pkt, dataBuf, dataLen);
            p->twsLeftRightSideConfirmProcHndl(pkt);
            break;
        }
        case TWS_CHNL_PROC_MODE_SYNC: {
            modeSyncPkt pkt;
            memcpy(&pkt, dataBuf, dataLen);
            p->twsModeSyncProcHndl(pkt);
            break;
        }
        default:
            break;
    }
}

AppSound::AppSound()
{
    showVersion();
    btInit();

    pSmMgr = new SoundSmManager();

    AppSoundSmFactory::createSm(pSmMgr, SM_Freeman);
    AppSoundSmFactory::createSm(pSmMgr, SM_TWS);
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
    AppSoundSmFactory::createSm(pSmMgr, SM_BIS);
#endif

    pSmMgr->regReadyCb(AppSound::modeReadyCb);

    evtqueue = new SoundQueue<SoundEvtPkt>;

    mboxID = osMailCreate(osMailQ(mboxID), NULL);
    RUNTIME_ASSERT(mboxID, "Create Sound Mailbox Failed");

    threadID = osThreadCreate(osThread(appSoundThread), this);
    RUNTIME_ASSERT(threadID, "Create Sound Thread Failed");

    twsAudioChannelSwitchProcInit();
}

AppSound::~AppSound()
{
}

void AppSound::modeReadyCb(SoundSmType type)
{
    LOG_I("mode=%s Ready!!!!!!", mode2str(type));
    AppSound *p = AppSound::getInstance();

    if (p->userEventCallback.modeReadyFunc) {
        p->userEventCallback.modeReadyFunc((SoundMode)type);
    }

    p->eventEntry(SoundEvModeReady);
}

void AppSound::showVersion()
{
    LOG_I("Version:%d.%d.%d.%d", SOUND_VERSION_MAJOR, SOUND_VERSION_MINOR, SOUND_VERSION_BUILD, SOUND_VERSION_REVISION);
}

void AppSound::btInit()
{
    saBtInit();

    saRegisterTwsRecvDataCallback(soundTwsRecvData);
}

bool AppSound::twsEnabledInRecord()
{
    return saTwsEnabledInRecord();
}

void AppSound::mboxPut(SoundEvtPkt *pkt)
{
    if (mboxID == nullptr) {
        return;
    }

    SoundEvtPkt *data = (SoundEvtPkt *)osMailAlloc(mboxID, 0);

    memcpy(data, pkt, sizeof(SoundEvtPkt));

    osStatus status = osMailPut(mboxID, data);

    if (status != osOK) {
        LOG_I("mboxPut Failed error=%d", status);
    } else {
        LOG_I("put evt=%s", event2str(*data));
    }
}

osEvent AppSound::mboxGet(uint32_t millisec)
{
    return osMailGet(mboxID, millisec);
}

void AppSound::mboxFree(SoundEvtPkt *pkt)
{
    osMailFree(mboxID, pkt);
}

bool AppSound::isUserEvent(SoundEvtPkt &evtpkt)
{
    if (soundEvtMask(evtpkt.evt) == SOUND_EVENT_TYPE_USR_TASK) {
        return true;
    } else {
        return false;
    }
}

bool AppSound::userEventCheck(SoundEvtPkt &evtpkt)
{
    switch (evtpkt.evt) {
        case SoundEvBtEnable:
            if (currState != SoundDisabled) {
                return false;
            }
            currState = SoundEnabled;
            break;
        case SoundEvBtPairing:
            if (currState != SoundEnabled) {
                return false;
            }
            currState = SoundPairing;
            break;
        case SoundEvBtDisable:
            if (currState == SoundDisabled) {
                return false;
            }
            currState = SoundDisabled;
            break;
        default:
            break;
    }
    return true;
}

bool AppSound::isHighPriorityUsrEvent(SoundEvtPkt& evtpkt)
{
    if (!isUserEvent(evtpkt)) {
        return false;
    }

    switch (evtpkt.evt) {
        case SoundEvShutdown:
        case SoundEvBtPairing:
        case SoundEvBtDisable:
            return true;
        default:
            break;
    }
    return false;
}

const char *AppSound::state2str(SoundState state)
{
    return soundState2str(state);
}

const char *AppSound::mode2str(SoundSmType mode)
{
    return soundMode2str((SoundMode)mode);
}

const char *AppSound::event2str(SoundEvtPkt &evtpkt)
{
    return soundEvt2str(evtpkt.evt);
}

void AppSound::modeInit(bool initByRecord)
{
    saUpdateFreemanMaskFromRecord();

    if (!initByRecord) {
        modeSwitch(SM_Freeman);
        return;
    }

    if (twsEnabledInRecord()) {
        modeSwitch(SM_TWS);
    } else {
        modeSwitch(SM_Freeman);
    }
}

void AppSound::run()
{
    osEvent event = mboxGet(osWaitForever);
    if (event.status != osEventMail) {
        LOG_I("SoundMboxGet Failed error=%d", event.status);
        return;
    }

    SoundEvtPkt *pkt = (SoundEvtPkt *)event.value.p;

    eventHandle(*pkt);

    mboxFree(pkt);
}

void AppSound::showInfo(SoundEvtPkt &evtpkt)
{
    SoundEvtPkt activeEvt;

    LOG_I("INFO:Curr=[%s], Last=[%s] state=[%s] Busy=[%d]", mode2str(currMode), mode2str(lastMode), state2str(currState), smBusy);
    LOG_I("INFO:evt=[%s]", event2str(evtpkt));
    if (evtqueue->front(activeEvt)) {
        LOG_I("INFO:cache=[%s]", event2str(activeEvt));
    }
}

void AppSound::modeEventHandle(SoundEvtPkt &evtpkt)
{
    SoundEvtPkt activeEvt;

    switch (evtpkt.evt) {
        case SoundEvModeSwitch:
            modeSwitch(evtpkt.data.mode);
            break;
        case SoundEvModeReady:
            if (evtqueue->front(activeEvt)) {
                if (evtqueue->front(activeEvt)) {
                    LOG_I("Loop evt=[%s] from queue", event2str(activeEvt));
                    smBusy = true;
                    pSmMgr->handle(activeEvt);
                }
            }
            break;
        default:
            break;
    }
}

void AppSound::smEventHandle(SoundEvtPkt &evtpkt)
{
    SoundEvtPkt activeEvt;

    switch (evtpkt.evt) {
        case SoundEvSmCancle:
            break;
        case SoundEvSmComplete:
            if (evtqueue->front(activeEvt)) {
                if (evtpkt.data.extEvt != activeEvt.evt) {
                    /**
                     * because not all event need synchronization
                     * just skip it when not match.
                    */
                    return;
                }
                LOG_I("evt=[%s] run complete", event2str(activeEvt));
                if (userEventCallback.evtRunCompleteFunc) {
                    userEventCallback.evtRunCompleteFunc(&activeEvt);
                }
                evtqueue->pop();
                if (evtqueue->front(activeEvt)) {
                    LOG_I("Loop evt=[%s] from queue", event2str(activeEvt));
                    pSmMgr->handle(activeEvt);
                } else {
                    smBusy = false;
                }
            } else {
                LOG_I("Warning, event lost");
            }
            break;
        case SoundEvSmSubComplete:
            pSmMgr->handle(evtpkt);
            break;
        default:
            break;
    }
}

void AppSound::statusEventHandle(SoundEvtPkt &evtpkt)
{
    switch (evtpkt.evt) {
        case SoundEvStaPairingEnter:
            return;
        case SoundEvStaPairingExit:
            if (currState == SoundPairing) {
                currState = SoundEnabled;
            }
            return;
        default:
            break;
    }

    pSmMgr->handle(evtpkt);
}

void AppSound::commonTaskEventHandle(SoundEvtPkt &evtpkt)
{
    switch (evtpkt.evt) {
        case SoundEvBtNameSet:
            break;
        default:
            break;
    }
}

void AppSound::usrTaskEventHandle(SoundEvtPkt &evtpkt)
{
    if (!pSmMgr->isReady(currMode) || smBusy) {
        LOG_I("SM-%s not ready, wait", mode2str(currMode));
        if (isHighPriorityUsrEvent(evtpkt)) {
            saBtCancelALLConnectingDevices();
            cancelPage(saBtGetPeerTwsDeviceAddress());
        }
        return;
    }
    smBusy = true;
    pSmMgr->handle(evtpkt);
}

void AppSound::eventHandle(SoundEvtPkt &evtpkt)
{
    uint32_t type = soundEvtMask(evtpkt.evt);

    LOG_I("type: 0x%x", type);
    showInfo(evtpkt);

    switch (type) {
        case SOUND_EVENT_TYPE_NONE:
            break;
        case SOUND_EVENT_TYPE_MODE_CTL:
            modeEventHandle(evtpkt);
            break;
        case SOUND_EVEVT_TYPE_SM_CTL:
            smEventHandle(evtpkt);
            break;
        case SOUND_EVEVT_TYPE_STATUS:
            statusEventHandle(evtpkt);
            break;
        case SOUND_EVEVT_TYPE_COMMON_TASK:
            commonTaskEventHandle(evtpkt);
            break;
        case SOUND_EVENT_TYPE_USR_TASK:
            usrTaskEventHandle(evtpkt);
            break;
        default:
            RUNTIME_ASSERT(0, "pls check input event pkt");
            break;
    }
}

bool AppSound::eventEntry(SoundEvtPkt &evtpkt)
{
    if (isUserEvent(evtpkt)) {
        if (evtqueue->full()) {
            LOG_I("event_entry:Queue full, please check");
            return false;
        }
        if (!userEventCheck(evtpkt)) {
            LOG_I("event_entry:false trigger");
            return false;
        }
        evtqueue->push(evtpkt);
    }
    mboxPut(&evtpkt);
    return true;
}

bool AppSound::eventEntry(SoundEvt evt)
{
    SoundEvtPkt evtpkt;
    evtpkt.evt = evt;
    mboxPut(&evtpkt);
    return true;
}

bool AppSound::modeSwitch(SoundSmType mode)
{
    if (pSmMgr->trans(mode)) {
        currMode = mode;
        return true;
    }
    return false;
}

SoundMode AppSound::getCurrMode()
{
    return (SoundMode)currMode;
}

SoundBisRole AppSound::getCurrBisRole()
{
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
    if (currMode != SM_BIS) {
        return BIS_ROLE_UNKNOWN;
    }
    SoundSmBis *bis = (SoundSmBis *)pSmMgr->activeSm();
    return bis->getCurrRole();
#else
    return BIS_ROLE_UNKNOWN;
#endif
}

void AppSound::regUserEventCb(SoundEventCallback eventCallback)
{
    userEventCallback = eventCallback;

#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
    soundSmBisCallback bisUserCallback = {0};

    bisUserCallback.bisStreamStateChangeFunc = eventCallback.bisStreamStateChangeFunc;
    bisUserCallback.bisSetParamFunc = eventCallback.bisSetParamFunc;
    bisUserCallback.bisGetInputMediaTypeFunc = eventCallback.bisGetInputMediaTypeFunc;
    bisUserCallback.bisSinkReceiveMfrsDataFunc = eventCallback.bisSinkReceiveMfrsDataFunc;
    saRegBisUserCallback(bisUserCallback);
#endif
}

void AppSound::cancelPage(bt_bdaddr_t *addr)
{
    saBtCancelPage(addr);
}

bool AppSound::getRemoteBtName(const bt_bdaddr_t *remote_addr, char *nameStr, uint8_t *nameLen)
{
    return saBtGetRemoteName(remote_addr, nameStr, nameLen);
}

bool AppSound::isTwsAddress(const bt_bdaddr_t *btAddr)
{
    return saBtIsTwsAddress(btAddr);
}

bool AppSound::cancelTwsConnection()
{
    if (currMode != SM_TWS) {
        LOG_W("Not in tws mode, no need to cancel");
        return false;
    }
    saBtCancelPage(saBtGetPeerTwsDeviceAddress());
    return true;
}

SoundTWSNvRole AppSound::currTwsNvRole()
{
    if (currMode != SM_TWS) {
        LOG_W("Not in tws mode, tws NV role");
        return NvUnknow;
    }

    if (saTwsIsNvMaster()) {
        return  NvMaster;
    }

    if (saTwsIsNvSlave()) {
        return NvSlave;
    }

    return NvUnknow;
}

SoundTWSRole AppSound::currTwsRole()
{
    if (saTwsIsMaster()) {
        return RoleMaster;
    }

    if (saTwsIsSlave()) {
        return RoleSlave;
    }

    return RoleUnknow;
}

bool AppSound::twsRoleSwitch()
{
    return saTwsRoleSwitch();
}

SoundAudioChnl AppSound::currAudioChannel()
{
    int chnl = saAudioChannelGet();
    return (SoundAudioChnl)chnl;
}

bool AppSound::enableMultipoint()
{
    return saBtEnableMultipoint();
}

bool AppSound::disableMultipoint()
{
    return saBtDisableMultipoint();
}

bool AppSound::getPairedDeviceList(bt_bdaddr_t d_list[], uint8_t size, uint8_t *count)
{
    return saBtGetPairedDeviceList(d_list, size, count);
}

bool AppSound::cleanPairedDeviceList()
{
    return saBtCleanPairedDeviceList();
}

bool AppSound::cleanPairedDeviceRecord(const bt_bdaddr_t *device_addr)
{
    return saBtCleanPairedDeviceRecord(device_addr);
}

bool AppSound::disconnectDevice(const bt_bdaddr_t *device_addr)
{
    return saBtDisconnectDevice(device_addr);
}

bool AppSound::connectDevice(const bt_bdaddr_t *device_addr)
{
    return saBtConnectDevice(device_addr);
}

bool AppSound::connectTws()
{
    return saBtConnectTws();
}

bool AppSound::autoConnect()
{
    return saBtAutoConnect();
}

bool AppSound::disconnectAll()
{
    return saBtDisconnectAll();
}

void AppSound::connectingTwsFailedHandle(uint8_t reason)
{
    if (reason == BTIF_BEC_PERSONAL_DEVICE) {
        LOG_I("Peer side not in TWS, degenerate to FREEMAN");
        modeSwitch(SM_Freeman);
    }
}

void AppSound::shutdown()
{
    saBtShutdown();
}

void AppSound::regTwsRecvDataCb(twsRecvDataFunc f)
{
    _twsRecvDataHook = f;
}

bool AppSound::twsSendData(TwsChnlProc_t ch, uint8_t *dataBuf, uint16_t dataLen)
{
    if (!saTwsIsConnected()) {
        LOG_D("Warning:TWS not connect in twsSendData");
        return false;
    }

    uint8_t buf[APP_TWS_CTRL_BUFFER_MAX_LEN];

    buf[0] = ch;

    memcpy(buf+1, dataBuf, dataLen);

    return saTwsSendData(buf, dataLen+1);
}

bool AppSound::twsRawProc(uint8_t *dataBuf, uint16_t dataLen)
{
    LOG_I("TWS:TX_RAW:len=%d", dataLen);
    return twsSendData(TWS_CHNL_PROC_RAW, dataBuf, dataLen);
}

void AppSound::twsRawProcHndl(uint8_t *dataBuf, uint16_t dataLen)
{
    LOG_I("TWS:RX_RAW:len=%d", dataLen);

    if (_twsRecvDataHook != nullptr) {
        _twsRecvDataHook(dataBuf, dataLen);
    }
}

static void execute_audio_chnl_switch_timeout_callback(void const *param)
{
    AppSound *p = AppSound::getInstance();

    p->twsAudioChannelSwitch();
}

osTimerDef(EXE_AUDIO_CHNL_SWITCH_TIMER, execute_audio_chnl_switch_timeout_callback);

void AppSound::twsAudioChannelSwitchProcInit()
{
    _audioChnlSwitchCtl.state = AUDIO_CHNL_STATE_IDLE;
    _audioChnlSwitchCtl.timer_id = osTimerCreate(osTimer(EXE_AUDIO_CHNL_SWITCH_TIMER), osTimerOnce, NULL);
}

void AppSound::twsAudioChannelSwitch()
{
    LOG_I("AUDIOCHNL:do switch");
    saTwsAudioChnlSwitch();
    _audioChnlSwitchCtl.state = AUDIO_CHNL_STATE_IDLE;
}

bool AppSound::twsAudioChannelSwitchProc()
{
    if (_audioChnlSwitchCtl.state != AUDIO_CHNL_STATE_IDLE) {
        LOG_W("AUDIOCHNL:already in TWS Audio Channel switch");
        return false;
    }

    audioChnlSwitchPkt packet;
    uint32_t t = saBtTwsTicks();

    packet.type = AUDIO_CHNL_SWITCH_REQ;
    packet.pkt.req.id = 0;
    packet.pkt.req.tick = t;

    if (twsSendData(TWS_CHNL_PROC_AUDIO_CHNL_SWITCH, (uint8_t *)&packet, sizeof(audioChnlSwitchPkt))) {
        _audioChnlSwitchCtl.state = AUDIO_CHNL_STATE_START;
        LOG_I("AUDIOCHNL:proc start");
        return true;
    } else {
        LOG_W("AUDIOCHNL:proc start failed");
        return false;
    }
}

void AppSound::twsAudioChannelSwitchProcHndl(audioChnlSwitchPkt &packet)
{
    uint32_t t = saBtTwsTicks();

    LOG_I("AUDIOCHNL:proc hndl packet_type=%d chnl_state=%d", packet.type, _audioChnlSwitchCtl.state);

    if (packet.type == AUDIO_CHNL_SWITCH_REQ) {
        if (_audioChnlSwitchCtl.state == AUDIO_CHNL_STATE_IDLE) {
            uint32_t dt = t - packet.pkt.req.tick;
            audioChnlSwitchPkt rspPacket;
            rspPacket.type = AUDIO_CHNL_SWITCH_RSP;
            rspPacket.pkt.rsp.id = packet.pkt.req.id;
            rspPacket.pkt.rsp.accept = 1;
            rspPacket.pkt.rsp.exeTick = t + dt;
            LOG_I("AUDIOCHNL:cur=0x%x, exe=0x%x", t, rspPacket.pkt.rsp.exeTick);
            if (twsSendData(TWS_CHNL_PROC_AUDIO_CHNL_SWITCH, (uint8_t *)&rspPacket, sizeof(audioChnlSwitchPkt))) {
                _audioChnlSwitchCtl.state = AUDIO_CHNL_STATE_PS_START;
                uint32_t dtms = (uint32_t)(dt * 0.3125);
                LOG_I("AUDIOCHNL:do in %dms later", dtms);
                if (dtms != 0) {
                    osTimerStart(_audioChnlSwitchCtl.timer_id, dtms);
                    _audioChnlSwitchCtl.state = AUDIO_CHNL_STATE_PS_READY;
                } else {
                    twsAudioChannelSwitch();
                }
            } else {
                RUNTIME_ASSERT(0, "AUDIOCHNL:why send faield");
            }
        } else {
            LOG_D("AUDIOCHNL:exception on line=%d", __LINE__);
        }
    }

    if (packet.type == AUDIO_CHNL_SWITCH_RSP) {
        if (_audioChnlSwitchCtl.state == AUDIO_CHNL_STATE_START) {
            uint32_t dt = packet.pkt.rsp.exeTick - t;
            if (dt > UINT32_MAX / 2) {
                dt = 0;
            }
            uint32_t dtms = (uint32_t)(dt * 0.3125);
            LOG_I("AUDIOCHNL:do in %dms later", dtms);
            if (dtms != 0) {
                osTimerStart(_audioChnlSwitchCtl.timer_id, dtms);
                _audioChnlSwitchCtl.state = AUDIO_CHNL_STATE_READY;
            } else {
                twsAudioChannelSwitch();
            }
        } else {
            LOG_D("AUDIOCHNL:exception on line=%d", __LINE__);
        }
    }
}

bool AppSound::twsLeftRightSideConfirmProc()
{
    LRSideConfirmPkt packet;

    if (currTwsNvRole() != NvMaster) {
        LOG_D("L&R-SIDE-CONFIRM:only nv master start confirm");
        return false;
    }

    SoundTWSSide s = saTwsCurrSide();

    if (s == SideRight) {
        packet.reqSide = SideLeft;
    }
    else if (s == SideLeft) {
        packet.reqSide = SideRight;
    }
    else {
        LOG_D("L&R-SIDE-CONFIRM:side is unknown");
        return false;
    }

    if (twsSendData(TWS_CHNL_PROC_L_R_SIDE_CONFIRM, (uint8_t *)&packet, sizeof(LRSideConfirmPkt))) {
        LOG_D("L&R-SIDE-CONFIRM:proc start");
        return true;
    } else {
        LOG_I("L&R-SIDE-CONFIRM:proc start failed");
        return false;
    }
}

void AppSound::twsLeftRightSideConfirmProcHndl(LRSideConfirmPkt &packet)
{
    SoundTWSSide s = saTwsCurrSide();

    if (s != packet.reqSide) {
        LOG_I("L&R-SIDE-CONFIRM:hndl update side info");
        saTwsSideConfig(packet.reqSide);
    } else {
        LOG_D("L&R-SIDE-CONFIRM:hndl no need update");
    }
}

bool AppSound::twsModeSyncProc(SoundMode mode)
{
    modeSyncPkt packet;

    packet.target = mode;

    if (twsSendData(TWS_CHNL_PROC_MODE_SYNC, (uint8_t *)&packet, sizeof(modeSyncPkt))) {
        LOG_D("MODE-SYNC:proc start");
        return true;
    } else {
        LOG_I("MODE-SYNC:proc start failed");
        return false;
    }
}

void AppSound::twsModeSyncProcHndl(modeSyncPkt &packet)
{
    SoundMode mode = packet.target;
    LOG_I("MODE-SYNC:hndl try to enter mode=%s.", soundMode2str(mode));

    SoundEvtPkt evtPkt;
    evtPkt.evt = SoundEvModeSwitch;
    evtPkt.data.mode = (SoundSmType)mode;
    eventEntry(evtPkt);
}

void AppSound::btExitPairingMode()
{
    saBtExitPairing();
}

uint8_t AppSound::btGetA2dpPlayPauseState(uint8_t device_id)
{
    return saGetA2dpPlayPauseState(device_id);
}

void AppSound::btGetA2dpState(bt_bdaddr_t remote_addr)
{
    return saGetA2dpState(remote_addr);
}

void AppSound::btGetAvrcpState(bt_bdaddr_t remote_addr)
{
    return saGetAvrcpState(remote_addr);
}

void AppSound::btGetHfpState(bt_bdaddr_t remote_addr)
{
    return saGetHfpState(remote_addr);
}

void AppSound::btGetCallState(bt_bdaddr_t remote_addr)
{
    return saGetCallState(remote_addr);
}

void AppSound::btCloseAccessMode(bool disable)
{
    saBtCloseAccessMode(disable);
}

void soundInitUserApp()
{
    uint32_t start = (uint32_t)__sound_init_table_start;
    uint32_t end = (uint32_t)__sound_init_table_end;
    uint32_t s = sizeof(sound_init_user_handler_t);

    for (uint32_t i = 0; i < (end - start) / s; i++) {
        sound_init_user_handler_t fn = *(sound_init_user_handler_t *)(start + i*s);
        LOG_I("Init User: %d, %p", i, fn);
        fn();
    }
}
