#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "custom_proto.h"
#include "hal_trace.h"
#include "bta_iap2_api.h"
#include "bta_tws_ux_api.h"
#include "bts_tws_types.h"
#include "hal_location.h"

/*
    Peoject Name:   MS 2810zp AI earbuds
    Branch:         cust/guanxu_2810zp_ows
    Author:         changranli@bestechnic.com
    Description:    This protocol is used as a demo protocol for cust/guanxu_2810zp_ows project. It is also can be used as a prototype for internal test.
                    It needs to be used together with the Bestechnic IOS app from yufan@bestechnic.com.
*/

// define the protocol constant
#define IAP2_PROTO_OPCODE                       0x6700
#define MAX_PAYLOAD_LEN                         BT_IAP2_MAX_BUFFER_LEN
#define MAX_FILE_LENGTH_IN_PACKAGE              1000 // MAX_PAYLOAD_LEN for EDR 3M
#define CRC16_POLYNOMIAL                        0x1021
#define CRC16_INITIAL_VALUE                     0xFFFF
#define IAP2_PROTO_OK                           0
#define IAP2_PROTO_ERROR                        0xff
#define IN
#define OUT
#define MAX_FILE_NUM                            2
#define TEST_UVC_PHOTO_INDEX                    1
#ifdef IOS_IAP2_BES_OTA_SUPPORT
#define BT_IAP2_DIY_PROTOCOL_1_PROTOCOL_ID 0x02
#else
#define BT_IAP2_DIY_PROTOCOL_1_PROTOCOL_ID 0x01
#endif

static uint8_t seq_num = 0;
static uint8_t trans_file_index = 0;
static uint8_t payload_buffer[MAX_PAYLOAD_LEN];
static uint32_t iap2_proto_trans_flag = false;
static SRAM_BSS_LOC uint8_t photo_store[0x80000] = {0};
static uint8_t TestFile[16] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};
typedef struct {
    char file_name[MAX_FILE_NAME_LENGTH];
    uint32_t file_size;
    uint32_t current_offset;
    uint32_t file_addr;
    uint32_t valid;
} Iap2FileRecord;

static Iap2FileRecord file_list[MAX_FILE_NUM] = {
    {"test_file",       16,         0,          (uint32_t)TestFile,         1},
    {"test_image",      1024,       0,          0x21000000,                 0}
};

uint8_t iap2_proto_deviceId_get(void)
{
    TRACE(0, "[IAP2]%s nv role: %02x", __func__, (bta_tws_get_nv_role() == BT_IBRT_SLAVE) ? IAP2_LEFT_EARBUD : IAP2_RIGHT_EARBUD);
    if (bta_tws_get_nv_role() == BT_IBRT_SLAVE) {
        return IAP2_LEFT_EARBUD;
    } else if (bta_tws_get_nv_role() == BT_IBRT_MASTER) {
        return IAP2_RIGHT_EARBUD;
    }
    TRACE(0, "[IAP2]%s ERROR nv role: %d", __func__, bta_tws_get_nv_role());
    return 0xff;
}

uint32_t iap2_proto_transflag_get(void)
{
    return iap2_proto_trans_flag;
}

static void iap2_proto_transflag_set(uint32_t flag)
{
    iap2_proto_trans_flag = flag;
    return;
}

static uint16_t calculate_crc16(const uint8_t *data, size_t payloadLen) {
    uint16_t crc = CRC16_INITIAL_VALUE;

    for (size_t i = 0; i < payloadLen; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ CRC16_POLYNOMIAL;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

static uint32_t create_message_head(IN Iap2MessageType type, IN uint8_t deviceId, IN uint16_t payloadLen, OUT Iap2MessageHead* msgHead)
{
    if (msgHead == NULL) {
        return IAP2_PROTO_ERROR;
    }
    memset(msgHead, 0, sizeof(Iap2MessageHead));

    msgHead->device_id = deviceId;
    msgHead->seq_num = seq_num;
    msgHead->cmd_id = type;
    msgHead->payload_length = payloadLen + sizeof(uint16_t);
    return IAP2_PROTO_OK;
}

// serialize_message =  btmsghead + msgHead + payload + crc16
static uint32_t serialize_message(IN Iap2MessageHead* msgHead, IN void* payload, IN uint16_t payloadLen, OUT uint8_t* buffer)
{
    if (buffer == NULL) {
        return IAP2_PROTO_ERROR;
    }

    BTMessageHead btmsgHead;

    btmsgHead.opcode = IAP2_PROTO_OPCODE;
    btmsgHead.len = sizeof(Iap2MessageHead) + payloadLen + sizeof(uint16_t);
    memcpy(buffer, &btmsgHead, sizeof(BTMessageHead));
    memcpy(buffer + sizeof(BTMessageHead), msgHead, sizeof(Iap2MessageHead));
    if (msgHead->cmd_id == IAP2_CMDTYPE_SEND_FILE_DATA) {
        memcpy(buffer + sizeof(BTMessageHead) + sizeof(Iap2MessageHead), payload, sizeof(PayloadSendFile));
        memcpy(buffer + sizeof(BTMessageHead) + sizeof(Iap2MessageHead) + sizeof(PayloadSendFile), (uint8_t *)(file_list[trans_file_index].file_addr) + file_list[trans_file_index].current_offset, payloadLen - sizeof(PayloadSendFile));
        TRACE(0, "[IAP2]%s file len: %d", __func__, payloadLen - sizeof(PayloadSendFile));
        iap2_proto_transflag_set(true);
    } else {
        memcpy(buffer + sizeof(BTMessageHead) + sizeof(Iap2MessageHead), payload, payloadLen);
    }
    uint16_t crc16 = calculate_crc16(buffer + sizeof(BTMessageHead) + sizeof(Iap2MessageHead), payloadLen);
    memcpy(buffer + sizeof(BTMessageHead) + sizeof(Iap2MessageHead) + payloadLen, &crc16, sizeof(uint16_t));
    return IAP2_PROTO_OK;
}

void get_file_info(Iap2MessageType type, PayloadFileTrans* payload, uint16_t* len)
{
    PayloadFileTrans tmp;

    if ((payload == NULL) || (trans_file_index >= MAX_FILE_NUM)) {
        return;
    }
    memset(&tmp, 0, sizeof(tmp));
    memcpy(tmp.file_name, file_list[trans_file_index].file_name, sizeof(file_list[0].file_name));
    tmp.file_size = file_list[trans_file_index].file_size;
    tmp.recording_type = REC_TYPE_OFFLINE_RECOREDED;
    tmp.absolute_offset = file_list[trans_file_index].current_offset;

    memcpy(payload, &tmp, sizeof(PayloadFileTrans));
    *len = sizeof(PayloadFileTrans);
    return;
}

void get_file_list(PayloadFileIndexList* payload, uint16_t* len)
{
    if (payload == NULL) {
        return;
    }
    uint16_t index = 0;
    FileInfo tmplist[MAX_FILE_NUM];
    memset(tmplist, 0, sizeof(tmplist));
    for (uint32_t i = 0; i < MAX_FILE_NUM; i++) {
        if (file_list[i].valid) {
            memcpy(tmplist[index].file_name, file_list[i].file_name, sizeof(file_list[0].file_name));
            tmplist[index].file_size = file_list[i].file_size;
            index++;
        }
    }

    *len = index * sizeof(payload->file_list[0]);
    memcpy(payload, tmplist, *len);
    return;
}

void get_file(PayloadSendFile* payload, uint16_t* len)
{
    if (payload == NULL) {
        return;
    }
    payload->recording_type = REC_TYPE_OFFLINE_RECOREDED;
    payload->absolute_offset = file_list[trans_file_index].current_offset;
    uint32_t fileLenRemain = file_list[trans_file_index].file_size - file_list[trans_file_index].current_offset;
    if (fileLenRemain > MAX_FILE_LENGTH_IN_PACKAGE) {
        *len = sizeof(PayloadSendFile) + MAX_FILE_LENGTH_IN_PACKAGE;
    } else {
        *len = sizeof(PayloadSendFile) + fileLenRemain;
    }
    return;
}

void get_delete_file_info(PayloadDeleteFile* payload, uint16_t* len)
{
#if 0
    if (payload == NULL) {
        return;
    }
    *len = 0;
#endif
    TRACE(0, "[IAP2]delete cmd not supported yet!");
    return;
}

void iap2_proto_send_message(IN Iap2MessageType type, IN uint8_t deviceId, bt_bdaddr_t* targetAddr) // 必要时需要加锁
{
    uint8_t *buffer;
    void* payload = payload_buffer;
    uint16_t bufflen, payloadLen;
    uint32_t ret = 0;
    Iap2MessageHead msgHead;

    switch (type) {
        case IAP2_CMDTYPE_START_FILE_TRANS:
        case IAP2_CMDTYPE_STOP_FILE_TRANS:
            get_file_info(type, (PayloadFileTrans *)payload, &payloadLen);
            break;
        case IAP2_CMDTYPE_SEND_FILE_DATA:
            get_file((PayloadSendFile *)payload, &payloadLen);
            break;
        case IAP2_CMDTYPE_FILE_INDEX_LIST:
            get_file_list((PayloadFileIndexList *)payload, &payloadLen);
            break;
        case IAP2_CMDTYPE_DELETE_FILE:
            get_delete_file_info((PayloadDeleteFile *)payload, &payloadLen);
            break;
        default:
            payloadLen = 0;
            break;
    }

    ret = create_message_head(type, deviceId, payloadLen, &msgHead);
    if (ret != IAP2_PROTO_OK) {
        TRACE(0, "[IAP2]create_message_head failed");
        return;
    }

    bufflen = sizeof(msgHead) + payloadLen + sizeof(uint16_t) + sizeof(BTMessageHead); // add btmsgHead & crc16
    buffer = (uint8_t *)malloc(bufflen);
    ret = serialize_message(&msgHead, payload, payloadLen, buffer);
    if (ret != IAP2_PROTO_OK) {
        free(buffer);
        TRACE(0, "[IAP2]serialize_message failed");
        return;
    }

    ret = bta_iap2_service_send_ea_data(targetAddr, BT_IAP2_DIY_PROTOCOL_1_PROTOCOL_ID, 0, bufflen, buffer);
    if (ret != true) {
        free(buffer);
        TRACE(0, "[IAP2]send_ea_data failed"); // may repeat sendind ea data
        return;
    }
    free(buffer);
    // TRACE(0, "[IAP2]Sending message of payloadLen %d\n", payloadLen);
    return;
}

void iap2_proto_send_remain_file(bt_bdaddr_t* targetAddr)
{
    uint32_t fileLenRemain = file_list[trans_file_index].file_size - file_list[trans_file_index].current_offset;
    uint8_t iap2_proto_deviceId = iap2_proto_deviceId_get();
    if (fileLenRemain <= MAX_FILE_LENGTH_IN_PACKAGE) {
        file_list[trans_file_index].current_offset += fileLenRemain;
        iap2_proto_transflag_set(false);
        iap2_proto_send_message(IAP2_CMDTYPE_STOP_FILE_TRANS, iap2_proto_deviceId, targetAddr);
        return;
    }
    file_list[trans_file_index].current_offset += MAX_FILE_LENGTH_IN_PACKAGE;
    // TRACE(0, "[IAP2]%s current offset: %d", __func__, file_list[trans_file_index].current_offset);

    iap2_proto_send_message(IAP2_CMDTYPE_SEND_FILE_DATA, iap2_proto_deviceId, targetAddr);
}

// parse the recieved message
uint32_t iap2_parse_notify_msg(bt_bdaddr_t* addr, uint8_t deviceId, void* buffer, uint16_t payloadLen)
{
    if (payloadLen < sizeof(PayloadNotification)) {
        TRACE(0, "[IAP2]%s ERROR", __func__);
        return IAP2_PROTO_ERROR;
    }
    PayloadNotification* msgNotify = (PayloadNotification*)buffer;
    TRACE(0, "[IAP2]%s recv cmd 0x%02x ack, state: %d", __func__, msgNotify->earbud_cmd, msgNotify->state);
    switch (msgNotify->earbud_cmd) {
        case IAP2_CMDTYPE_FILE_INDEX_LIST:
            if (msgNotify->state == 0xff) {
                iap2_proto_send_message(IAP2_CMDTYPE_FILE_INDEX_LIST, deviceId, addr);
            }
            break;
        case IAP2_CMDTYPE_START_FILE_TRANS:
            if (msgNotify->state == 0x00) {
                iap2_proto_send_message(IAP2_CMDTYPE_SEND_FILE_DATA, deviceId, addr);
            }
            break;
        case IAP2_CMDTYPE_STOP_FILE_TRANS:
            if (msgNotify->state == 0x00) {
                TRACE(0, "[IAP2]%s file trans complete", __func__);
                // role switch
                if ((bta_tws_get_sync_state() == BTA_TWS_SYNCED) && (bta_tws_get_ui_role() == BT_IBRT_MASTER)) {
                    bta_tws_request_ui_role_switch(BT_IBRT_SLAVE); // sync iap2 info after rs
                }
            }
            break;
        default:
            break;
    }
    return IAP2_PROTO_OK;
}

uint32_t iap2_parse_start_req_msg(void* buffer, uint16_t payloadLen)
{
    if (payloadLen < sizeof(PayloadStartFileTransReq)) {
        TRACE(0, "[IAP2]%s ERROR", __func__);
        return IAP2_PROTO_ERROR;
    }
    PayloadStartFileTransReq* msg = (PayloadStartFileTransReq*)buffer;
    for (uint16_t i = 0; i < MAX_FILE_NUM; i++) {
        if ((strcmp(msg->file_info.file_name, file_list[i].file_name) == 0) && (msg->file_info.file_size == file_list[i].file_size)) {
            trans_file_index = i;
            // TRACE(0, "[IAP2]%s target file index: %d", __func__, trans_file_index);
            return IAP2_PROTO_OK;
        }
    }
    TRACE(0, "[IAP2]%s ERROR, file not in the list, filename: %s", __func__, msg->file_info.file_name);
    return IAP2_PROTO_ERROR;
}

void iap2_proto_parse_message(bt_bdaddr_t* addr, uint8_t* buffer, uint16_t payloadLen)
{
    Iap2MessageHead MsgHead;
    BTMessageHead btMsgHead;
    uint8_t *tmpBuffer = buffer;
    if (payloadLen < (sizeof(BTMessageHead) + sizeof(Iap2MessageHead))) {
        return;
    }
    memcpy(&btMsgHead, tmpBuffer, sizeof(btMsgHead));
    tmpBuffer = tmpBuffer + sizeof(btMsgHead);
    // TRACE(0, "[IAP2] %s opcode: 0x%04x, btmsgLen: %d\n",  __func__, btMsgHead.opcode, btMsgHead.len);
    if (btMsgHead.opcode != IAP2_PROTO_OPCODE) {
        return;
    }

    memcpy(&MsgHead, tmpBuffer, sizeof(Iap2MessageHead));
    tmpBuffer = tmpBuffer + sizeof(Iap2MessageHead);
    TRACE(0, "[IAP2]%s device_id: 0x%04x, msgType: 0x%04x, msgLen: %d", __func__, MsgHead.device_id, MsgHead.cmd_id, btMsgHead.len - sizeof(Iap2MessageHead));
    if (MsgHead.device_id != iap2_proto_deviceId_get()) return;

    switch (MsgHead.cmd_id) {
        case IAP2_CMDTYPE_APP_NOTIFY_ACK:
            iap2_parse_notify_msg(addr, MsgHead.device_id, (void*)tmpBuffer, btMsgHead.len - sizeof(Iap2MessageHead));
            break;
        case IAP2_CMDTYPE_REQ_START_FILE_TRANS:
            iap2_parse_start_req_msg((void*)tmpBuffer, btMsgHead.len - sizeof(Iap2MessageHead));
            iap2_proto_send_message(IAP2_CMDTYPE_START_FILE_TRANS, MsgHead.device_id, addr);
            break;
        case IAP2_CMDTYPE_STOP_FILE_TRANS:
        default:
            TRACE(0, "[IAP2]invalid msgType: 0x%04x", MsgHead.cmd_id);
            break;
    }

    return;
}

void iap2_proto_save_file_info(char* filename, uint32_t len, uint32_t filesize, uint8_t* file_addr)
{
    if (filename == NULL) return;
    memset(&(file_list[TEST_UVC_PHOTO_INDEX]), 0, sizeof(Iap2FileRecord));

    memcpy(photo_store, file_addr, filesize);
    memcpy(file_list[TEST_UVC_PHOTO_INDEX].file_name, filename, len);
    file_list[TEST_UVC_PHOTO_INDEX].file_size = filesize;
    file_list[TEST_UVC_PHOTO_INDEX].current_offset = 0;
    file_list[TEST_UVC_PHOTO_INDEX].valid = 1;
    file_list[TEST_UVC_PHOTO_INDEX].file_addr = (uint32_t)photo_store;
    trans_file_index = TEST_UVC_PHOTO_INDEX;
    TRACE(0, "[IAP2]file record %d updated! filename: %s", TEST_UVC_PHOTO_INDEX, &(file_list[TEST_UVC_PHOTO_INDEX].file_name[0]));
    return;
}
// for master earbud
void iap2_master_send2app(char* filename, uint32_t filesize)
{
    uint16_t i;
    if (filename != NULL) {
        for (i = 0; i < MAX_FILE_NUM; i++) {
            if ((strcmp(filename, file_list[i].file_name) == 0) && (filesize == file_list[i].file_size)) {
                trans_file_index = i;
                // TRACE(0, "[IAP2]%s target file index: %d", __func__, trans_file_index);
                break;
            }
        }
        if (i == MAX_FILE_NUM) {
            TRACE(0, "[IAP2]%s ERROR, file not in the list, filename: %s", __func__, filename);
            return;
        }
    }
    struct BT_DEVICE_T *curr_device = app_bt_get_device(0); // 只连一部手机，填0
    // bt_bdaddr_t* tmpaddr = &curr_device->remote;
    // TRACE(0, "[IAP2]%s check iap2 conn, addr: %02x %02x %02x", __func__, tmpaddr->address[0], tmpaddr->address[1], tmpaddr->address[2]);
    if (bta_iap2_service_is_connected(&curr_device->remote)) {
        iap2_proto_send_message(IAP2_CMDTYPE_START_FILE_TRANS, iap2_proto_deviceId_get(), &curr_device->remote);
    }
    return;
}

// for slave earbud
void iap2_slave_rs(void)
{
    if (bta_tws_get_ui_role() == BT_IBRT_MASTER) {
        bta_tws_request_ui_role_switch(BT_IBRT_SLAVE); // sync iap2 info after rs
    }
    return;
}

void iap2_slave_send2app(void)
{
    TRACE(0, "[IAP2]%s: ui role: %d nv role: %d", __func__, bta_tws_get_ui_role(), bta_tws_get_nv_role());
    if ((bta_tws_get_sync_state() == BTA_TWS_SYNCED) && (bta_tws_get_nv_role() == BT_IBRT_SLAVE) && (bta_tws_get_ui_role() == BT_IBRT_MASTER)) {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(0);
        // bt_bdaddr_t* tmpaddr = &curr_device->remote;
        // TRACE(0, "[IAP2]%s check iap2 conn, addr: %02x %02x %02x", __func__, tmpaddr->address[0], tmpaddr->address[1], tmpaddr->address[2]);
        // bta_iap2_service_reconnect(&curr_device->remote);
        iap2_proto_send_message(IAP2_CMDTYPE_START_FILE_TRANS, iap2_proto_deviceId_get(), &curr_device->remote);
        TRACE(0, "[%s] slave send image to app", __func__);

    }
    return;
}