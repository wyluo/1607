#ifndef __APP_BIXBYCONTROL_HANDLE_H
#define __APP_BIXBYCONTROL_HANDLE_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef BIXBY_USE_BESTOOL
#define     BIXBY_COMMAND_PACKET_RESERVED_LEN               (4)
#define     BIXBY_COMMAND_PACKET_PAYLOAD_MAX_SIZE           (128)
typedef struct
{
    uint16_t     cmd_id;
    uint16_t     param_len;
    uint8_t      param[BIXBY_COMMAND_PACKET_PAYLOAD_MAX_SIZE];
} __attribute__ ((__packed__))BIXBY_COMMAND_PACKET_T;

typedef enum
{
    BIXBY_UPSTREAM_ERROR_TERMINATE = 0x00,
    BIXBY_UPSTREAM_USER_TERMINATE = 0x01,
    BIXBY_UPSTREAM_TIMEOUT_TERMINATE = 0x02,
    BIXBY_UPSTREAM_ROLE_SWITCH_TERMINATE = 0x03,
    BIXBY_UPSTREAM_SCO_TERMINATE = 0x04,
} BIXBY_UPSTREAM_TERMINATE_TYPE_E;

typedef enum
{
    BIXBY_WAKEUP_TYPE_CLICK = 0x00,
    BIXBY_WAKEUP_TYPE_HOTWORD = 0x01,
    BIXBY_WAKEUP_TYPE_PTT = 0x02,
} BIXBY_WAKEUP_TYPE_E;

typedef enum
{
    BIXBY_ENCODE_TYPE_PCM = 0x00,
    BIXBY_ENCODE_TYPE_ADPCM = 0x01,
    BIXBY_ENCODE_TYPE_OPUS = 0x02,
    BIXBY_ENCODE_TYPE_SBC = 0x03,
    BIXBY_ENCODE_TYPE_SCALABLE = 0x04,
} BIXBY_ENCODE_TYPE_E;

typedef struct
{
    uint32_t        frame_count;
    uint32_t        frame_size;
    uint32_t        pcm_consumed_size;
    uint32_t        sbc_block_size;
    uint32_t        channel_number;
    uint32_t        channel_mode;
    uint32_t        sbc_bitpool;
    uint32_t        sbc_size_per_sample;
    uint32_t        sample_rate;
    uint32_t        sbc_number_blocks;
    uint32_t        sbc_number_sub_bands;
    uint32_t        msbc_flags;
    uint32_t        sbc_alloc_method;
    uint8_t         reserved[12];
} __attribute__ ((__packed__))SBC_ENCODE_INFO_T;

typedef enum
{
    //app->earbuds
    BIXBY_CMD_ENABLE_SWITCH = 0x000A,
    BIXBY_CMD_TWS_ROLE_SWICH = 0x000B,
    BIXBY_CMD_STOP_UPSTREAM = 0x000C,
    //earbuds->app
    BIXBY_CMD_WAKEUP_NOTIFY = 0x100A,
    BIXBY_CMD_UPSTREAM_END_NOTIFY = 0x100C,
    BIXBY_CMD_COUNT,
} BIXBY_COMMAND_E;

bool app_bixby_control_connected_status_get();
uint32_t app_bixby_control_connected(void *param1, uint32_t param2, uint8_t param3);
uint32_t app_bixby_control_disconnected(void *param1, uint32_t param2, uint8_t param3);
void app_bixby_control_receive_data_handle(uint8_t *buff, uint32_t len, uint8_t device_id);
void app_bixby_control_send_done_handle(uint8_t device_id);
uint8_t app_bixby_control_notify_upstream_end_msg(uint8_t end_reason, uint8_t device_id);
uint8_t app_bixby_control_notify_wakeup_msg(uint8_t device_id);
#endif

#ifdef __cplusplus
}
#endif

#endif //end of __APP_BIXBYCONTROL_HANDLE_H
