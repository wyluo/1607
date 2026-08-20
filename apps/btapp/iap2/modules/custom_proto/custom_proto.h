#ifndef __IAP2_PROTO__
#define __IAP2_PROTO__

#ifdef __cplusplus
extern "C" {
#endif

#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "bt_common_addr.h"

#define MAX_FILE_NAME_LENGTH                    64
#define IAP2_RIGHT_EARBUD                            0xA0
#define IAP2_LEFT_EARBUD                             0xA1
// message type
typedef enum {
    IAP2_CMDTYPE_START_FILE_TRANS           = 0x201, // device send to the app start file trans
    IAP2_CMDTYPE_SEND_FILE_DATA             = 0x202, // device send file data to app
    IAP2_CMDTYPE_STOP_FILE_TRANS            = 0x203, // device send to the app to stop file trans，app send to the device to stop file trans
    IAP2_CMDTYPE_APP_NOTIFY_ACK             = 0x204, // app notify or ack
    IAP2_CMDTYPE_FILE_INDEX_LIST            = 0x205, // device send to the app to file index list，app send to the device to request the file index list
    IAP2_CMDTYPE_DELETE_FILE                = 0x206,
    IAP2_CMDTYPE_DELETE_ALL_FILE            = 0x207,
    IAP2_CMDTYPE_FORMAT_NANDFLASH           = 0x208,
    IAP2_CMDTYPE_REQ_START_FILE_TRANS       = 0x209  // app send
} Iap2MessageType;

typedef enum {
    REC_TYPE_OFFLINE_RECOREDED = 0x1,
    REC_TYPE_REAL_TIME_AUDIO_STEAM = 0x2,
    REC_TYPE_SIMULTANEOUSLY_RECORD = 0x3
} RecordingType;

// message struct

typedef struct {
    uint16_t opcode;
    uint16_t len;
} __attribute__((packed)) BTMessageHead;

typedef struct {
    uint8_t device_id;        // 0xA0: right earbud, 0xA1: left earbud
    uint8_t seq_num;          // Increment in Loop
    uint16_t cmd_id;
    uint16_t payload_length;
} __attribute__((packed)) Iap2MessageHead;

typedef struct {
    uint8_t recording_type;
    char file_name[MAX_FILE_NAME_LENGTH];
    uint32_t file_size;
    uint32_t absolute_offset;
} __attribute__((packed)) PayloadFileTrans;

typedef struct {
    uint8_t recording_type;
    uint32_t absolute_offset;
} __attribute__((packed)) PayloadSendFile;

typedef struct {
    uint16_t earbud_cmd;        // earbud original command, 0x205: file index list req
    uint8_t state;              // 0x00: success, 0x01: busy. 0x02: error
} __attribute__((packed)) PayloadNotification;

typedef struct {
    char file_name[MAX_FILE_NAME_LENGTH];
    uint32_t file_size;
} __attribute__((packed)) FileInfo;

typedef struct {
    FileInfo *file_list;
} __attribute__((packed)) PayloadFileIndexList;

typedef struct {
    FileInfo file_info;
    uint32_t absolute_offset;
} __attribute__((packed)) PayloadStartFileTransReq;

typedef struct {
    FileInfo file_info;
    uint32_t absolute_offset;
} __attribute__((packed)) PayloadDeleteFile;

uint32_t iap2_proto_transflag_get(void);
void iap2_proto_send_remain_file(bt_bdaddr_t* targetAddr);
void iap2_proto_parse_message(bt_bdaddr_t* addr, uint8_t* buffer, uint16_t payloadLen);
void iap2_proto_save_file_info(char* filename, uint32_t len, uint32_t filesize, uint8_t* file_addr);
void iap2_master_send2app(char* filename, uint32_t filesize);
void iap2_slave_send2app(void);
void iap2_slave_rs(void);
#ifdef __cplusplus
}
#endif
#endif // __IAP2_PROTO__