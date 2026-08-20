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
#ifndef __SOUND_SM_BIS_H__
#define __SOUND_SM_BIS_H__

#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
#include "SoundSm.h"

typedef enum
{
    // Unknow role
    SOUND_BC_ROLE_UNKNOW = 0,
    // BIS Source role
    SOUND_BC_ROLE_SRC,
    // BIS Sink role
    SOUND_BC_ROLE_SINK,
} BT_SVC_LEA_BC_ROLE_E;

typedef struct
{
    /// bis transport module state 
    uint8_t state;
    /// bis transport role
    uint8_t role;
    /// bis transport module input_type
    uint8_t input_type;
} soundSmBisBtsvcInfo;

typedef struct
{
    void (*bisStreamStateChangeFunc)(bool state, uint8_t role);
    void (*bisSetParamFunc)(SoundBisParam *param);
    void (*bisSinkReceiveMfrsDataFunc)(uint8_t *data, uint8_t len);
    uint8_t (*bisGetInputMediaTypeFunc)(void);
} soundSmBisCallback;

class SoundSmBis : public SoundSm
{
private:
    reportFunc entryDoneReport = nullptr;
    reportFunc exitDoneReport = nullptr;
    void *parent = nullptr;
    bool multipointEnabled  = true;
    bool accessModeStashed = false;

public:
    SoundSmBis();
    ~SoundSmBis();

    bool entry(SoundSmType from);
    void regEntryDoneCb(reportFunc func, void *obj);
    bool exit(SoundSmType to);
    void regExitDoneCb(reportFunc func, void *obj);
    void eventHandle(SoundEvtPkt &pkt);

    SoundBisRole getCurrRole();
};

void saRegBisUserCallback(soundSmBisCallback func);
void saBisLineinStreamOnoff(bool open);
void saBisUsbAudioStreamOnoff(bool open);

void saBisSmfStreamOnoff(SmfStreamState state);

#endif

#endif /*__SOUND_SM_BIS_H__ */
