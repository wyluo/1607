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
 * @date 2023.03.15         v1.0
 *
 ****************************************************************************/
#include "SoundDef.h"

#include "bthost_logger.h"

const char *soundMode2str(SoundMode mode)
{
    switch (mode) {
        case MODE_FREEMAN:
            return "Freeman";
        case MODE_TWS:
            return "TWS";
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
        case MODE_BIS:
            return "BIS";
#endif
        case MODE_UNKNOWN:
            return "UNKNOWN";
        default:
            return "UNDEFINE_MODE";
    }
}

const char *soundBisRole2str(SoundBisRole role)
{
    switch (role) {
        case BIS_ROLE_SRCE:
            return "SRCE";
        case BIS_ROLE_SINK:
            return "SINK";
        case BIS_ROLE_UNKNOWN:
            return "UNKNOWN";
        default:
            return "UNDEFINE_ROLE";
    }
}

const char *soundState2str(SoundState state)
{
    switch (state) {
        case SoundEnabled:
            return "Enabled";
        case SoundPairing:
            return "Pairing";
        case SoundDisabled:
            return "Disabled";
        case SoundStateMax:
            return "None";
        default:
            return "UNKNOWN_ROLE";
    }
}

const char *soundEvt2str(SoundEvt evt)
{
    switch (evt) {
        case SoundEvNone:
            return "EvNone";

        case SoundEvModeSwitch:
            return "EvModeSwitch";
        case SoundEvModeReady:
            return "EvModeReady";

        case SoundEvSmCancle:
            return "EvSmCancle";
        case SoundEvSmComplete:
            return "EvSmComplete";
        case SoundEvSmSubComplete:
            return "EvSmSubComplete";

        case SoundEvStaPairingEnter:
            return "EvStaPairingEnter";
        case SoundEvStaPairingExit:
            return "EvStaPairingExit";
        case SoundEvStaA2dpStream:
            return "EvStaA2dpStream";
        case SoundEvStaA2dpClosed:
            return "EvStaA2dpClosed";
        case SoundEvStaStreamStart:
            return "EvStaStreamStart";
        case SoundEvStaSrcStreamStop:
            return "EvStaSrcStreamStop";
        case SoundEvStaSinkStreamStop:
            return "EvStaSinkStreamStop";
        case SoundEvStaLineinStart:
            return "EvStaLineinStart";
        case SoundEvStaLineinStop:
            return "EvStaLineinStop";
        case SoundEvStaSmfStart:
            return "EvStaSmfStart";
        case SoundEvStaSmfPause:
            return "EvStasmfPause";
        case SoundEvStaSmfStop:
            return "EvStaSmfStop";
        case SoundEvStaUsbAudioStart:
            return "EvStaUsbAudioStart";
        case SoundEvStaUsbAudioStop:
            return "EvStaUsbAudioStop";
        case SoundEvBtNameSet:
            return "EvBtNameSet";

        case SoundEvShutdown:
            return "EvShutdown";
        case SoundEvBtEnable:
            return "EvBtEnable";
        case SoundEvBtPairing:
            return "EvBtPairing";
        case SoundEvBtDiscAll:
            return "EvBtDiscAll";
        case SoundEvBtDisable:
            return "EvBtDisable";
        case SoundEvBtKeepOnlyMob:
            return "EvBtKeepOnlyMob";
        default:
            return "UNKNOWN_EVT";
    }
}

const char *soundRole2str(SoundTWSRole role)
{
    switch (role) {
        case RoleMaster:
            return "M";
        case RoleSlave:
            return "S";
        case RoleUnknow:
            return "U";
        default:
            return "UNKNOWN_ROLE";
    }
}

const char *soundSide2str(SoundTWSSide side)
{
    switch (side) {
        case SideRight:
            return "R";
        case SideLeft:
            return "L";
        case SideUnknown:
            return "U";
        default:
            return "UNKNOWN_SIDE";
    }
}

uint32_t soundEvtMask(SoundEvt evt)
{
    uint32_t mask = (evt & SOUND_EVENT_TYPE_MASK);

    if (mask == SOUND_EVENT_TYPE_MODE_CTL) {
        return SOUND_EVENT_TYPE_MODE_CTL;
    }

    if (mask == SOUND_EVEVT_TYPE_SM_CTL) {
        return SOUND_EVEVT_TYPE_SM_CTL;
    }

    if (mask == SOUND_EVEVT_TYPE_STATUS) {
        return SOUND_EVEVT_TYPE_STATUS;
    }

    if (mask == SOUND_EVEVT_TYPE_COMMON_TASK) {
        return SOUND_EVEVT_TYPE_COMMON_TASK;
    }

    if (mask == SOUND_EVENT_TYPE_USR_TASK) {
        return SOUND_EVENT_TYPE_USR_TASK;
    }

    return SOUND_EVENT_TYPE_NONE;
}
