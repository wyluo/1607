#ifndef __PLATFORM_LEA_ADAPTER_H__
#define __PLATFORM_LEA_ADAPTER_H__
//#include "platform_bt_uplink_adapter.h"
#include "platform_bt_types.h"

enum ada_vc_char_type
{
    /// Volume State characteristic
    ADA_VC_CHAR_TYPE_STATE = 0,
    /// Volume Flags characteristic
    ADA_VC_CHAR_TYPE_FLAGS,

    ADA_VC_CHAR_TYPE_MAX,
};

enum ada_gaf_acc_mc_char_type
{
    /// Media Player Name characteristic
    ADA_GAF_MC_CHAR_TYPE_PLAYER_NAME = 0,
    /// Track Changed characteristic
    ADA_GAF_MC_CHAR_TYPE_TRACK_CHANGED,
    /// Track Title characteristic
    ADA_GAF_MC_CHAR_TYPE_TRACK_TITLE,
    /// Track Duration characteristic
    ADA_GAF_MC_CHAR_TYPE_TRACK_DURATION,
    /// Track Position characteristic
    ADA_GAF_MC_CHAR_TYPE_TRACK_POSITION,
    /// Playback Speed characteristic
    ADA_GAF_MC_CHAR_TYPE_PLAYBACK_SPEED,
    /// Seeking Speed characteristic
    ADA_GAF_MC_CHAR_TYPE_SEEKING_SPEED,
    /// Current Track Object ID characteristic
    ADA_GAF_MC_CHAR_TYPE_CUR_TRACK_OBJ_ID,
    /// Next Track Object ID characteristic
    ADA_GAF_MC_CHAR_TYPE_NEXT_TRACK_OBJ_ID,
    /// Current Group Object ID characteristic
    ADA_GAF_MC_CHAR_TYPE_CUR_GROUP_OBJ_ID,
    /// Parent Group Object ID characteristic
    ADA_GAF_MC_CHAR_TYPE_PARENT_GROUP_OBJ_ID,
    /// Playing Order characteristic
    ADA_GAF_MC_CHAR_TYPE_PLAYING_ORDER,
    /// Media State characteristic
    ADA_GAF_MC_CHAR_TYPE_MEDIA_STATE,
    /// Media Control Point
    ADA_GAF_MC_CHAR_TYPE_MEDIA_CP,
    /// Media Control Point Opcodes Supported
    ADA_GAF_MC_CHAR_TYPE_MEDIA_CP_OPCODES_SUPP,
    /// Search Results Object ID
    ADA_GAF_MC_CHAR_TYPE_SEARCH_RESULTS_OBJ_ID,
    /// Search Control Point
    ADA_GAF_MC_CHAR_TYPE_SEARCH_CP,

    /// All characteristics above are notification-capable
    ADA_GAF_MC_NTF_CHAR_TYPE_MAX,

    /// Current Track Segments Object ID characteristic
    ADA_GAF_MC_CHAR_TYPE_CUR_TRACK_SEG_OBJ_ID = ADA_GAF_MC_NTF_CHAR_TYPE_MAX,
    /// Media Player Icon Object ID characteristic
    ADA_GAF_MC_CHAR_TYPE_PLAYER_ICON_OBJ_ID,
    /// Media Player Icon URL characteristic
    ADA_GAF_MC_CHAR_TYPE_PLAYER_ICON_URL,
    /// Playing Order Supported characteristic
    ADA_GAF_MC_CHAR_TYPE_PLAYING_ORDER_SUPP,
    /// Content Control ID
    ADA_GAF_MC_CHAR_TYPE_CCID,

    ADA_GAF_MC_CHAR_TYPE_MAX,
};

void ada_lea_adapter_init(void);
void ada_bt_lea_micp_mics_mute_mic(bool mute);
#endif // __PLATFORM_LEA_ADAPTER_H__