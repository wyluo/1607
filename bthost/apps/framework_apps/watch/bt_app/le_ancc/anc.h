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
#ifndef __ANC_H__
#define __ANC_H__
#include <stdint.h>
/**
 ****************************************************************************************
 * @addtogroup  ANC COMMON FILE
 * @ingroup 
 * @brief 
 *
 *
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#ifdef __cplusplus
extern "C" {
#endif
/*
 * DEFINES
 ****************************************************************************************
 */
#define ANC_SERVICE_UUID           0xD0, 0x00, 0x2D, 0x12, 0x1E, 0x4B, 0x0F, 0xA4, 0x99, 0x4E, 0xCE, 0xB5, 0x31, 0xF4, 0x05, 0x79
#define ANC_CHAR_NS_UUID           0xBD, 0x1D, 0xA2, 0x99, 0xE6, 0x25, 0x58, 0x8C, 0xD9, 0x42, 0x01, 0x63, 0x0D, 0x12, 0xBF, 0x9F
#define ANC_CHAR_DS_UUID           0xFB, 0x7B, 0x7C, 0xCE, 0x6A, 0xB3, 0x44, 0xBE, 0xB5, 0x4B, 0xD6, 0x24, 0xE9, 0xC6, 0xEA, 0x22
#define ANC_CHAR_CP_UUID           0xD9, 0xD9, 0xAA, 0xFD, 0xBD, 0x9B, 0x21, 0x98, 0xA8, 0x49, 0xE1, 0x45, 0xF3, 0xD8, 0xD1, 0x69

#define ANC_NTF_EN                            (0x01)
#define ANC_IND_EN                            (0x02)

typedef enum
{
    // Command not recognized by the NP - Protocol
    ANC_ERROR_CMD_UNKNOWN = 0xA0,
    // Command improperly formatted - Proprietary
    ANC_ERROR_CMD_INVALID,
    // One of the parameters does not refer to an existing object on the NP - Proprietary
    ANC_ERROR_PARAMS_INVALID,
    // The action was not performed
    ANC_ERROR_ACTION_FAILED,
} ANC_ERROR_CODE_E;


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// ANC Notification Source: EventID
typedef enum
{
    ANC_EVENT_ID_NTF_ADDED = 0,
    ANC_EVENT_ID_NTF_MODIFIED,
    ANC_EVENT_ID_NTF_REMOVED,
    ANC_EVENT_ID_NTF_RESERVED,
} ANC_EVENT_ID_E;

/// ANC Notification Source: EventFlag
typedef enum
{
    ANC_EVENT_FLAG_SILENT               = (1 << 0),
    ANC_EVENT_FLAG_IMPORTANT            = (1 << 1),
    ANC_EVENT_FLAG_PRE_EXISTING         = (1 << 2),
    ANC_EVENT_FLAG_POSTIVE_ACTION       = (1 << 3),
    ANC_EVENT_FLAG_NEGATIVE_ACTION      = (1 << 4),
} ANC_EVENT_FLAG_E;

/// ANC Notification Source: Category ID
typedef enum
{
    ANC_CATE_ID_OTHER                     = 0,
    ANC_CATE_ID_INCOMING_CALL             = 1,
    ANC_CATE_ID_MISSED_CALL               = 2,
    ANC_CATE_ID_VOICE_MAIL                = 3,
    ANC_CATE_ID_SOCIAL                    = 4,
    ANC_CATE_ID_SCHEDUAL                  = 5,
    ANC_CATE_ID_EMAIL                     = 6,
    ANC_CATE_ID_NEWS                      = 7,
    ANC_CATE_ID_HEALTH_AND_FITNESS        = 8,
    ANC_CATE_ID_BUSINESS_AND_FINANCE      = 9,
    ANC_CATE_ID_LOCATION                  = 10,
    ANC_CATE_ID_ENTERTAINMENT             = 11,
    ANC_CATE_ID_RESERVED                  = 12,
} ANC_CATEGORY_ID_E;

/// ANC Control Point: Command ID
typedef enum
{
    ANC_CMD_ID_GET_NTF_ATTR         = 0,
    ANC_CMD_ID_GET_APP_ATTR         = 1,
    ANC_CMD_ID_GET_PERF_NTF_ACTION  = 2,
    ANC_CMD_ID_RESERVED             = 3,
} ANC_CMD_ID_E;

/// ANC Control Point: Ntofication Attribute ID
typedef enum
{
    ANC_ATTR_ID_APPID                     = 0,
    ANC_ATTR_ID_TITLE                     = 1,  //need to be followed by a 2bytes max lengeth parameters
    ANC_ATTR_ID_SUB_TITLE                 = 2,  //need to be followed by a 2bytes max lengeth parameters
    ANC_ATTR_ID_MSG                       = 3,  //need to be followed by a 2bytes max lengeth parameters
    ANC_ATTR_ID_MSG_SIZE                  = 4,
    ANC_ATTR_ID_DATE                      = 5,
    ANC_ATTR_ID_POSITIVE_ACTION_LABEL     = 6,
    ANC_ATTR_ID_NEGATIVE_ACTION_LABEL     = 7,
    ANC_ATTR_ID_RESERVED                  = 8,
} ANC_ATTR_ID_E;

/// ANC: Action ID
typedef enum
{
    ANC_ACTION_ID_POSITIVE    = 0,
    ANC_ACTION_ID_NEGATIVE    = 1,
    ANC_ACTION_ID_RESERVED    = 2,
} ANC_ACTION_ID_E;

/// ANC: App Attribute ID
typedef enum
{
    ANC_APP_ATTR_ID_DISPLAYNAME    = 0,
    ANC_APP_ATTR_ID_RESERVED       = 1,
} ANC_APP_ATTR_ID_E;


/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

#ifdef __cplusplus
    }
#endif
/// @} ANC

#endif /* __ANC_COMMON_H__ */