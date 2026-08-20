/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
 ****************************************************************************/
#ifndef __AMSC_H__
#define __AMSC_H__

#ifdef __cplusplus
extern "C" {
#endif

/*
 * DEFINES
 ****************************************************************************************
 */

#define AMS_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS

#define AMS_NTF_EN                            (0x01)
#define AMS_IND_EN                            (0x02)

#define AMS_SERVICE_UUID                 {0xdc, 0xf8, 0x55, 0xad, 0x02, 0xc5, 0xf4, 0x8e, 0x3a, 0x43, 0x36, 0x0f, 0x2b, 0x50, 0xd3, 0x89}
#define AMS_CHAR_RMT_CMD_UUID            {0xc2, 0x51, 0xca, 0xf7, 0x56, 0x0e, 0xdf, 0xb8, 0x8a, 0x4a, 0xb1, 0x57, 0xd8, 0x81, 0x3c, 0x9b}
#define AMS_CHAR_ENTITY_UPDATE_UUID      {0x02, 0xc1, 0x96, 0xba, 0x92, 0xbb, 0x0c, 0x9a, 0x1f, 0x41, 0x8d, 0x80, 0xce, 0xab, 0x7c, 0x2f}
#define AMS_CHAR_ENTITY_ATT_UUID         {0xd7, 0xd5, 0xbb, 0x70, 0xa8, 0xa3, 0xab, 0xa6, 0xd8, 0x46, 0xab, 0x23, 0x8c, 0xf3, 0xb2, 0xc6}

typedef enum
{
    /// Remote Command
    AMS_CHAR_REMOTE_CMD_ID = 0,
    /// Entity Update
    AMS_CHAR_ENTITY_UPDATE_ID,
    /// Entity Update - Client Characteristic Configuration
    AMS_CHAR_ENTITY_UPDATE_CCCD_ID,
    /// Entity Attribute
    AMS_CHAR_ENTITY_ATTRIBUTE_ID,

    AMS_CHAR_MAX,
} AMSC_CHAR_ID;

typedef enum
{
    AMSC_RMT_CMD_Play_ID                           = 0,
    AMSC_RMT_CMD_Pause_ID                          = 1,
    AMSC_RMT_CMD_TogglePlayPause_ID                = 2,
    AMSC_RMT_CMD_NextTrack_ID                      = 3,
    AMSC_RMT_CMD_PreviousTrack_ID                  = 4,
    AMSC_RMT_CMD_VolumeUp_ID                       = 5,
    AMSC_RMT_CMD_VolumeDown_ID                     = 6,
    AMSC_RMT_CMD_AdvanceRepeatMode_ID              = 7,
    AMSC_RMT_CMD_AdvanceShuffleMode_ID             = 8,
    AMSC_RMT_CMD_SkipForward_ID                    = 9,
    AMSC_RMT_CMD_SkipBackward_ID                   = 10,
    AMSC_RMT_CMD_LikeTrack_ID                      = 11,
    AMSC_RMT_CMD_DislikeTrack_ID                   = 12,
    AMSC_RMT_CMD_BookmarkTrack_ID                  = 13,
    AMSC_RMT_CMD_Reserved_ID                       = 14,

    AMSC_RMT_CMD_MAX_ID,
} AMSC_MEDIA_CONTROL_CMD_ID;

enum amsc_entity_id
{
    EntityIDPlayer        = 0,
    EntityIDQueue         = 1,
    EntityIDTrack         = 2,
    EntityIDReserved      = 3,
};

enum amsc_play_attribute_id
{
    PlayerAttributeIDName            = 0,
    PlayerAttributeIDPlaybackInfo    = 1,
    PlayerAttributeIDVolume          = 2,
    PlayerAttributeReserved          = 3,
};

enum amsc_queue_attribute_id
{
    QueueAttributeIDIndex            = 0,
    QueueAttributeIDCount            = 1,
    QueueAttributeIDShuffleMode      = 2,
    QueueAttributeIDRepeatMode       = 3,
    QueueAttributeReserved           = 4,
};

enum amsc_track_attribute_id
{
    TrackAttributeIDArtist       = 0,
    TrackAttributeIDAlbum        = 1,
    TrackAttributeIDTitle        = 2,
    TrackAttributeIDDuration     = 3,
    TrackReserved                = 4,
};

typedef struct {
    uint8_t entityid;
    uint8_t attributeid;
}amsc_entity_attribute;

typedef struct {
    uint8_t entityid;
    uint8_t attributeid;
    uint8_t entityupdateflags;
    uint8_t value[0];
}amsc_entity_info;

typedef struct {
    uint8_t entityid;
    uint8_t attributeid[3];
}amsc_entity_player_cmd;

typedef struct {
    uint8_t entityid;
    uint8_t attributeid[4];
}amsc_entity_queue_cmd;

typedef struct {
    uint8_t entityid;
    uint8_t attributeid[4];
}amsc_entity_track_cmd;

/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

void ams_client_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void ams_client_auto_connect(void);

void ams_client_disconnect(uint16_t conn_id);

void ams_client_read(uint16_t conn_id, uint16_t hdl);

void ams_client_discover(uint16_t conn_id);

void ams_client_enable_ntf(uint16_t conn_id);

void ams_client_send_control_cmd(uint16_t conn_id, uint8_t cmd_id);

void ams_client_update_entity(uint8_t conn_id);
/**
 ****************************************************************************************
 * @brief Inialize application and enable ble_amsc profile.
 *
 ****************************************************************************************
 */
bool ams_client_init(bt_instance_t* inst);

#ifdef __cplusplus
    }
#endif
/// @} AMSC

#endif  /* __AMSC_H__ */
