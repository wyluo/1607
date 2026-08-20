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
#ifndef __SOUND_DEF_H__
#define __SOUND_DEF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#include "bt_common_define.h"

/// sound event mask
#define SOUND_EVENT_TYPE_MASK               0xF000

/// invalid event type
#define SOUND_EVENT_TYPE_NONE               0
/// for mode control
#define SOUND_EVENT_TYPE_MODE_CTL           0x1000
/// for state machine control
#define SOUND_EVEVT_TYPE_SM_CTL             0x2000
/// for status indicate
#define SOUND_EVEVT_TYPE_STATUS             0x3000
/// common task
#define SOUND_EVEVT_TYPE_COMMON_TASK        0x4000
/// usr task
#define SOUND_EVENT_TYPE_USR_TASK           0x5000

/// max bluetooth length define
#define BT_NAME_MAX_LEN 32

/// BIS sync policy bits
#define SOUND_BIS_SYNC_POLICY_BCAST_ID      (1<<0)
#define SOUND_BIS_SYNC_POLICY_BCAST_NAME    (1<<1)
#define SOUND_BIS_SYNC_POLICY_COMPANY_ID    (1<<2)

/**
 * @brief Sound SM Type
 */
typedef enum {
    SM_Freeman,         /*!< Freeman mode */
    SM_TWS,             /*!< TWS mode */
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
    SM_BIS,             /*!< BIS mode */
#endif
    SM_MAX,             /*!< Invalid mode */
} SoundSmType;

/**
 * @brief Sound Mode Type
 */
typedef enum {
    MODE_FREEMAN = SM_Freeman,      /*!< Freeman mode */
    MODE_TWS = SM_TWS,              /*!< TWS mode */
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
    MODE_BIS = SM_BIS,              /*!< BIS mode */
#endif
    MODE_UNKNOWN = SM_MAX,          /*!< Invalid mode */
} SoundMode;

/**
 * @brief BIS Role Type
 */
typedef enum {
    BIS_ROLE_SRCE,      /*!< Source: Send audio data adv */
    BIS_ROLE_SINK,      /*!< Sink: Scan audio data adv   */
    BIS_ROLE_UNKNOWN,   /*!< Invalid: Not in BIS mode    */
} SoundBisRole;


/**
 * @brief Sound State
 */
typedef enum {
    SoundEnabled,       /*!< Enabled state */
    SoundPairing,       /*!< Pairing state */
    SoundDisabled,      /*!< Disabled state */
    SoundStateMax,      /*!< Invalid state */
} SoundState;


/**
 * @brief Sound Event Define
 */
typedef enum {
    SoundEvNone,

    /* mode control */
    SoundEvModeSwitch = SOUND_EVENT_TYPE_MODE_CTL,
    SoundEvModeReady,

    /* state machine control */
    SoundEvSmCancle = SOUND_EVEVT_TYPE_SM_CTL,
    SoundEvSmComplete,
    SoundEvSmSubComplete,

    /* some status */
    SoundEvStaPairingEnter = SOUND_EVEVT_TYPE_STATUS,
    SoundEvStaPairingExit,
    SoundEvStaA2dpStream,
    SoundEvStaA2dpClosed,
    SoundEvStaStreamStart,
    SoundEvStaSrcStreamStop,
    SoundEvStaSinkStreamStop,
    SoundEvStaA2dpClosedAudio,
    SoundEvStaLineinStart,
    SoundEvStaLineinStop,
    SoundEvStaSmfStart,
    SoundEvStaSmfPause,
    SoundEvStaSmfStop,
    SoundEvStaUsbAudioStart,
    SoundEvStaUsbAudioStop,

    /* common task */
    SoundEvBtNameSet = SOUND_EVEVT_TYPE_COMMON_TASK,

    /* usr task */
    SoundEvShutdown = SOUND_EVENT_TYPE_USR_TASK,
    SoundEvBtEnable,
    SoundEvBtPairing,
    SoundEvBtDiscAll,
    SoundEvBtDisable,
    SoundEvBtKeepOnlyMob,
} SoundEvt;

typedef enum {
    SmfStreamPlay,
    SmfStreamPause,
    SmfStreamStop,
} SmfStreamState;

/**
 * @brief Sound NV Role Define
 *
 * @note Role will be valid only in TWS mode
 */
typedef enum {
    NvMaster,           /*!< NV Master    */
    NvSlave,            /*!< NV Slave     */
    NvUnknow = 0xFF,  /*!< Role Invalid */
} SoundTWSNvRole;


/**
 * @brief Sound Role Define
 *
 * @note Role will be valid when TWS conencted
 */
typedef enum {
    RoleMaster,         /*!< Role Master  */
    RoleSlave,          /*!< Role Slave   */
    RoleUnknow = 0xFF,  /*!< Role Invalid */
} SoundTWSRole;

/**
 * @brief Sound TWS Side Define
 *
 * @note Left or right side will be valid when in TWS mode
 */
typedef enum {
    SideRight,
    SideLeft,
    SideUnknown = 0xFF,
} SoundTWSSide;

typedef struct
{
    uint8_t AudioType;
    bool LineinState;
    bool UsbState;
    bool SmfState;
    bool A2dpState;
} SoundInputAudioType;

/**
 * @brief Audio channel(Stereo/LRMerge/Left/Right channel)
 */
typedef enum {
    AUDIO_CHANNEL_STEREO,   /*!< stereo channel     */
    AUDIO_CHANNEL_LRMERGE,  /*!< L&R merge channel  */
    AUDIO_CHANNEL_LEFT,     /*!< left channel       */
    AUDIO_CHANNEL_RIGHT,    /*!< right channel      */
} SoundAudioChnl;


/**
 * @brief TWS info
 */
typedef struct
{
    bt_bdaddr_t btaddr;               /*!< Peer bt address */
    SoundTWSRole role;                /*!< Master/Slave */
    SoundTWSSide side;                /*!< Right/Left side */
    uint8_t nameStr[BT_NAME_MAX_LEN]; /*!< TWS name string */
    uint8_t nameLen;                  /*!< TWS name length */
} SoundTWSInfo;


/**
 * @brief Sound event packet
 */
typedef struct
{
    SoundEvt evt;
    union {
        SoundSmType     mode;
        SoundTWSInfo twsInfo;
        SoundEvt      extEvt;
    } data;

} SoundEvtPkt;

/**
 * @brief Sound Bis mode param custom config
 */
typedef struct
{
    uint8_t broadcast_id[3];
    uint8_t encrypt_enable;
    uint8_t encrypt_key[16];
    uint8_t adv_mfrs_data_len;
    uint8_t *adv_mfrs_data;
    uint8_t sync_policy;
    uint16_t company_id;
    const char* bcast_name;
} SoundBisParam;

typedef struct
{
    void (*modeReadyFunc)(SoundMode mode);
    void (*evtRunCompleteFunc)(SoundEvtPkt *evt);
    void (*bisSetParamFunc)(SoundBisParam *param);
    void (*bisStreamStateChangeFunc)(bool state, uint8_t role);
    void (*bisSinkReceiveMfrsDataFunc)(uint8_t *data, uint8_t len);
    void (*bisSinkReceivePerMfrsDataFunc)(uint8_t *data, uint8_t len);
    uint8_t (*bisGetInputMediaTypeFunc)(void);
}SoundEventCallback;


typedef void (*reportFunc)(void *obj, int ID);

typedef void (*twsRecvDataFunc)(uint8_t *, uint16_t);

typedef void (*sound_init_user_handler_t)();

const char *soundMode2str(SoundMode mode);
const char *soundBisRole2str(SoundBisRole role);
const char *soundState2str(SoundState state);
const char *soundEvt2str(SoundEvt evt);
const char *soundRole2str(SoundTWSRole role);
const char *soundSide2str(SoundTWSSide side);
uint32_t soundEvtMask(SoundEvt evt);

extern uint32_t __sound_init_table_start[];
extern uint32_t __sound_init_table_end[];

#define INIT_APP_SOUND_EXPORT(fn) \
    static const sound_init_user_handler_t fn##_entry __attribute__((used, section(".sound_init_table"))) = (fn);

#ifdef __cplusplus
}
#endif

#endif /*__SOUND_DEF_H__ */
