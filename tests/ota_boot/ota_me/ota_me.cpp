#include "cmsis_os.h"
#include "cmsis.h"
#include "tgt_hardware.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_wdt.h"
#include "hal_sleep.h"
#include "hal_bootmode.h"
#include "hal_chipid.h"
#include "hal_cache.h"
#include "hwtimer_list.h"
#include "pmu.h"
#include "analog.h"
#include "bluetooth_bt_api.h"
#include "bt_drv_interface.h"
#include "nvrecord_bt.h"
#include "nvrecord_dev.h"
#include "hal_norflash.h"
// for init
#include "apps.h"
#include "app_thread.h"
#include "app_key.h"
#include "app_pwl.h"
#include "app_overlay.h"
#include "app_battery.h"
#include "app_utils.h"

// for progress
#include "hal_uart.h"
#include "tool_msg.h"

#include "cmsis_nvic.h"

#include "ota_ble.h"

#include "ota_common.h"

#include "ota_control.h"

/*******************************************************************************/
#define ADVERTISING_INTERVAL_MIN            0x0030
#define ADVERTISING_INTERVAL_MAX            0x0030
#define ADVERTISING_TYPE                    0x00
#define OWN_ADDRESS_TYPE                    0x00
#define PEER_ADDRESS_TYPE                   0x00
#define ADVERTISING_CHANNEL_MAP             0x07
#define ADVERTISING_FILTER_POLICY           0x00

#define HOST_ACL_DATA_PACKET_LENGTH                 0x0320
#define HOST_SYNCHRONOUS_DATA_PACKET_LENGTH         0xb4
#define HOST_TOTAL_NUM_ACL_DATA_PACKETS             0x000c
#define HOST_TOTAL_NUM_SYNCHRONOUS_DATA_PACKETS     0x000c

/*******************************************************************************/
uint8_t adv_data_buf[MAXIMUM_BLE_ADV_DATA_LEN] = {BLE_ADV_DATA_LEN,
    0x02, 0x01, 0x1c,  // flags, 3 bytes
    // Ble Name + BLE BD addr, 22 bytes
    0x11, 0x09, 'O', 'T', 'A', '_',
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    // manufature data + bestechnic id 0x02B0, 4 bytes
    0x04, 0xFF, 0xB0, 0x02, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00};

uint8_t bt_name[MAXIMUM_BT_NAME_LEN] = {'B', 'E', 'S', '_', 'O', 'T', 'A', '_'};

static uint8_t btEventMask[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x3f};

static uint8_t bleEventMask[] = {0x7f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static uint16_t ControllerTOtalAclPktLen;

/********************************************************************************/
void radioHandler(uint16_t opcode, uint8_t* data, uint16_t len);

extern uint16_t getRxAclPktsNum(void);
extern void setRxAclPktsNum(uint16_t cnt);
extern uint16_t ControllerTotalAclBufNum;
extern void decreaseRxAclPktsNum(uint16_t cnt);
extern void increaseRxAclPktsNum(uint16_t cnt);

/********************************************************************************/
void changeOtaState(uint8_t state)
{
    if ((state >= OTA_STATE_IDLE) && (state <= OTA_STATE_ERR))
    {
        ota.otaState = state;
    }
}

uint8_t ota_store_link_key(void)
{
	uint32_t erase_len = ERACE_LEN_UNIT;
	uint32_t burn_addr = USER_DATA_BASE;
	uint8_t ret;
	uint32_t lock;
    uint8_t rdata[WRITE_LEN_UNIT] = {0,};
    uint8_t data[12] = {0x03,0x01,0x11,0x01,0x05,0x01,0x07,0x00,0x00,0x00,0x02,0x02};

	LOG_FUNC_IN();
    UNUSED(ret);

    memcpy(rdata, data, 12);

	LOG_DBG(2,"ota_store_link_key, erase addr: 0x%x, erase len: %d", burn_addr, erase_len);

    lock = int_lock();
	pmu_flash_write_config();
	ret = hal_norflash_erase(HAL_FLASH_ID_0, burn_addr, erase_len);
	LOG_DBG(1,"-> erase [%d]", ret);
	pmu_flash_read_config();
	int_unlock(lock);

	lock = int_lock();
	pmu_flash_write_config();
	hal_norflash_write(HAL_FLASH_ID_0, burn_addr, data, 12);
    memset(rdata, 0, WRITE_LEN_UNIT);
	pmu_flash_read_config();
	int_unlock(lock);

	memcpy(rdata, (uint8_t *)USER_DATA_BASE, 12);

    LOG_DUMP("%02x ", rdata, 12);

	LOG_FUNC_OUT();

	return OTA_ERR_NONE;
}

uint8_t ota_get_link_key(void)
{
    uint8_t rdata[WRITE_LEN_UNIT] = {0,};
    uint32_t len = WRITE_LEN_UNIT;
    LOG_FUNC_IN();

	memcpy(rdata, (uint8_t *)USER_DATA_BASE, len);

    LOG_DUMP("%02x ", rdata, 12);

	LOG_FUNC_OUT();

	return OTA_ERR_NONE;
}

void sendHostNumOfCompletedPktsCmd(void)
{
    uint8_t numHandle = 1;
    uint16_t connHandle = ota.hciHandle;

    uint8_t paramLen = 0x05;
    uint8_t* p;
    uint8_t buf[10];

    LOG_FUNC_IN();

    p = buf;

    uint16_t currentAclPktsNum = getRxAclPktsNum();
    UINT8_TO_STREAM(p, numHandle);
    UINT16_TO_STREAM(p, connHandle);
    UINT16_TO_STREAM(p, currentAclPktsNum);

    decreaseRxAclPktsNum(currentAclPktsNum);
    TRACE(2,"%s 0x%02x", __func__, connHandle);
    LOG_DUMP("%02x ", buf, paramLen);
    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_HOST_NUM_COMPLETED_PACKETS, paramLen, buf);

    LOG_FUNC_OUT();
}

void HciSendSetAdvParam(void)
{
    uint8_t peer_addr[BD_ADDR_LEN] = {0};
    uint8_t paramLen = 0x0f;
    uint8_t* param;

    LOG_FUNC_IN();

    param = ota.hciCmdPayloadBuf;

    UINT16_TO_STREAM(param, ADVERTISING_INTERVAL_MIN);
    UINT16_TO_STREAM(param, ADVERTISING_INTERVAL_MAX);

    UINT8_TO_STREAM(param, ADVERTISING_TYPE);
    UINT8_TO_STREAM(param, OWN_ADDRESS_TYPE);
    UINT8_TO_STREAM(param, PEER_ADDRESS_TYPE);

    BDADDR_TO_STREAM(param, peer_addr);
    UINT8_TO_STREAM(param, ADVERTISING_CHANNEL_MAP);
    UINT8_TO_STREAM(param, ADVERTISING_FILTER_POLICY);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_ADV_PARAMETER, paramLen, ota.hciCmdPayloadBuf);

    LOG_FUNC_OUT();
}


void HciSendSetAdvData(void)
{
    uint8_t paramLen = BLE_ADV_DATA_LEN + 6;

    LOG_FUNC_IN();

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_ADV_DATA, paramLen, adv_data_buf);

    LOG_FUNC_OUT();
}

void HciSendSetScanRspData(void)
{
    uint8_t paramLen = BLE_ADV_DATA_LEN + 6;

    LOG_FUNC_IN();

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_SCAN_RSP_DATA, paramLen, adv_data_buf);

    LOG_FUNC_OUT();
}


void HciSendReadLocalExtFeaturesCommand(uint8_t pageNum)
{
    uint8_t paramLen = 0x01;

    LOG_FUNC_IN();

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCI_READ_LOCAL_EXT_FEATURES, paramLen, &pageNum);

    LOG_FUNC_OUT();
}

void HciSendSetEventMaskCommand(void)
{
    uint8_t paramLen = 0x08;

    LOG_FUNC_IN();

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_SET_EVENT_MASK, paramLen, btEventMask);

    LOG_FUNC_OUT();
}

void HciSendSetBleEventMaskCommand(void)
{
    uint8_t paramLen = 0x08;

    LOG_FUNC_IN();

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, HCI_LE_SET_EVENT_MASK_CMD_OPCODE, paramLen, bleEventMask);

    LOG_FUNC_OUT();
}


void HciReadLocalFeaturesCommand(void)
{
    uint8_t paramLen = 0x00;

    LOG_FUNC_IN();

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCI_READ_LOCAL_SUP_FEATURES, paramLen, NULL);

    LOG_FUNC_OUT();
}

static uint8_t ble_addr_tmp_buf[7];

void HciSendWriteBleAddr(void)
{
    uint8_t paramLen = 0x07;

    LOG_FUNC_IN();

    ble_addr_tmp_buf[0] = 1;
    memcpy(&ble_addr_tmp_buf[1], ble_global_addr, 6);

    TRACE(0,"Set BLE addr:");
    DUMP8("%02x ", ble_global_addr, BT_ADDR_OUTPUT_PRINT_NUM);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, HCI_SET_BD_ADDR_CMD_OPCODE, paramLen, ble_addr_tmp_buf);
    LOG_FUNC_OUT();
}

static uint8_t bt_addr_tmp_buf[7];
void HciSendWriteBtAddr(void)
{
    uint8_t paramLen = 0x07;

    LOG_FUNC_IN();

    bt_addr_tmp_buf[0] = 0;
    memcpy(&bt_addr_tmp_buf[1], bt_global_addr, 6);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, HCI_SET_BD_ADDR_CMD_OPCODE, paramLen, bt_addr_tmp_buf);

    LOG_FUNC_OUT();
}

void HciSendHostFlowControlCommand(void)
{
    uint8_t paramLen = 0x01;
    uint8_t FlowControlEnable = 0x01;

    LOG_FUNC_IN();

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_SET_CTRLR_TO_HOST_FLOW_CTRL, paramLen, &FlowControlEnable);

    LOG_FUNC_OUT();

}

void HciSendHostBufSizeCommand(void)
{
    uint8_t paramLen = 0x07;

    LOG_FUNC_IN();

//    UINT16_TO_STREAM(param, HOST_ACL_DATA_PACKET_LENGTH);
//    UINT8_TO_STREAM(param, HOST_SYNCHRONOUS_DATA_PACKET_LENGTH);
//    UINT16_TO_STREAM(param, HOST_TOTAL_NUM_ACL_DATA_PACKETS);
//    UINT16_TO_STREAM(param, HOST_TOTAL_NUM_SYNCHRONOUS_DATA_PACKETS);
    uint8_t param[7] = {0x20, 0x03, 0xb4, 0x0c, 0x00, 0x0c, 0x00};

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_HOST_BUFFER_SIZE, paramLen, param);

    LOG_FUNC_OUT();
}

void HciSendReadBufSizeCommand(void)
{
    uint8_t parmLen;

    LOG_FUNC_IN();

    parmLen = 0;

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCI_READ_BUFFER_SIZE, parmLen, NULL);

    LOG_FUNC_OUT();
}

void HciSendResetCommand(void)
{
    uint8_t parmLen;

    LOG_FUNC_IN();

    parmLen = 0;

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_RESET, parmLen, NULL);

    LOG_FUNC_OUT();
}

void HciSendEnableAdv(BOOL listen)
{
    uint8_t parmLen;
    uint8_t enable;

    LOG_FUNC_IN();

    parmLen = 1;
    enable = listen? 1: 0;

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_ADV_ENABLE, parmLen, &enable);

    LOG_FUNC_OUT();
}

/* 01 43 0c 01 01 */
void HciSendWriteInqScanType(void)
{
    uint8_t parmLen;
    uint8_t type;

    LOG_FUNC_IN();

    parmLen = 1;
    type = 1;
    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_INQ_SCAN_TYPE, parmLen, &type);

    LOG_FUNC_OUT();
}

void HciSendWriteInqScanActivity(void)
{
    uint8_t parmLen;
    uint8_t config[4] = {0x00, 0x08, 0x80, 0x00}; // interval + window

    LOG_FUNC_IN();

    parmLen = sizeof(config);
    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY, parmLen, config);

    LOG_FUNC_OUT();
}

/* 01 47 0c 01 01 */
void HciSendWritePageScanType(void)
{
    uint8_t parmLen;
    uint8_t type;

    LOG_FUNC_IN();

    parmLen = 1;
    type = 1;
    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_PAGE_SCAN_TYPE, parmLen, &type);

    LOG_FUNC_OUT();
}

void HciSendWritePageScanActivity(void)
{
    uint8_t parmLen;
    uint8_t config[4] = {0x00, 0x08, 0x80, 0x00}; // interval + window

    LOG_FUNC_IN();

    parmLen = sizeof(config);
    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY, parmLen, config);

    LOG_FUNC_OUT();
}


/* 01:1A:0C:01:03 */
void HciSendWriteScanEnable(void)
{
    uint8_t parmLen;
    uint8_t type;

    LOG_FUNC_IN();

    parmLen = 1;
    type = 0x03;
    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_SCAN_ENABLE, parmLen, &type);

    LOG_FUNC_OUT();
}

void HciSendWriteLocalNameCommand(void)
{
    uint8_t parmLen;
    uint8_t *param;
    uint8_t *name = bt_name;

    LOG_FUNC_IN();

    parmLen = 248;
    param = (uint8_t *)&(ota.hciCmdPayloadBuf);

    memset(param, 0x00, 248);
    memcpy(param, name, sizeof(bt_name));

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_CHNG_LOCAL_NAME, parmLen, param);

    LOG_FUNC_OUT();
}

/* HCC_ACCEPT_CON_REQ: 01 09 04 07 3e 29 a4 e1 25 c8 01 */
void HciSendAcceptConReq(uint8_t *bt_addr)
{
    uint8_t param[7] = {0};
    uint8_t paramLen = 0x07;

    LOG_FUNC_IN();

    param[0] = bt_addr[5];
    param[1] = bt_addr[4];
    param[2] = bt_addr[3];
    param[3] = bt_addr[2];
    param[4] = bt_addr[1];
    param[5] = bt_addr[0];
    param[6] = ROLE_SLAVE;

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_ACCEPT_CON_REQ, paramLen, param);

    LOG_FUNC_OUT();
}

void HciSendLinkKeyReqRepy(void)
{
    uint8_t* param;
    uint8_t paramLen = 22;

    LOG_FUNC_IN();

    param = ota.hciCmdPayloadBuf;

    BDADDR_TO_STREAM(param, ota.peerAddr);
    memcpy(param, ota.record.linkKey, 16);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_LINK_KEY_REQ_REPL, paramLen, param);

    LOG_FUNC_OUT();

}

void HciSendPinCodeReqRepy(void)
{
    uint8_t* param;
    uint8_t paramLen = 0x17;
    uint8_t pinCodeLen = 4;
    uint8_t pinCode[16] = {'0','0','0','0',0x03,0x01,0x11,0x01,0x05,0x01,0x07,0x00,0x00,0x00,0x00,0x00};

    LOG_FUNC_IN();

    param = ota.hciCmdPayloadBuf;

    BDADDR_TO_STREAM(param, ota.peerAddr);
    UINT8_TO_STREAM(param, pinCodeLen);
    memcpy(param, pinCode, 16);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_PIN_CODE_REQ_REPL, paramLen, param);

    LOG_FUNC_OUT();
}

/* IO Capability Request Reply Command */
void HciSendIOCapabilityReqRepy(void)
{
    uint8_t* param;
    uint8_t paramLen = 9;

    LOG_FUNC_IN();

    param = ota.hciCmdPayloadBuf;

    BDADDR_TO_STREAM(param, ota.peerAddr);
    UINT8_TO_STREAM(param, 0x03);
    UINT8_TO_STREAM(param, 0x00);
    UINT8_TO_STREAM(param, 0x02);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_IO_CAPABILITY_RESPONSE, paramLen, param);

    LOG_FUNC_OUT();
}

/* User Confirmation Request Reply Command */
void HciSendUserConfirmReqRepy(void)
{
    uint8_t* param;
    uint8_t paramLen = 6;

    LOG_FUNC_IN();

    param = ota.hciCmdPayloadBuf;
    BDADDR_TO_STREAM(param, ota.peerAddr);
    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_USER_CONFIRM_REQ_REPL, paramLen, param);

    LOG_FUNC_OUT();

}

/* Write Simple Pairing Mode Command */
void HciSendWriteSspCommand(void)
{
    uint8_t parmLen;
    uint8_t type;

    LOG_FUNC_IN();

    parmLen = 1;
    type = OTA_SECURITY_MODE;

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_SIMPLE_PAIRING_MODE, parmLen, &type);

    LOG_FUNC_OUT();
}

void HciSendDisableAuthenticCommand(void)
{
    uint8_t parmLen;
    uint8_t type;

    LOG_FUNC_IN();

    parmLen = 1;
    type = 0;

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_AUTH_ENABLE, parmLen, &type);

    LOG_FUNC_OUT();
}


/* Write Extended Inquiry Response Command */
void HciSendWriteEIRCommand(void)
{
    uint8_t* param;
    uint8_t paramLen = 241;
    uint8_t FEC_Required = 1;
    uint8_t BT_INQ_EXT_RSP[240];

    LOG_FUNC_IN();

    param = ota.hciCmdPayloadBuf;

    UINT8_TO_STREAM(param, FEC_Required);
    memset(BT_INQ_EXT_RSP, 0, 240);

    BT_INQ_EXT_RSP[0] = strlen((char *)bt_name)+1;
    BT_INQ_EXT_RSP[1] = 0x09;
    memcpy(&BT_INQ_EXT_RSP[2], bt_name, strlen((char *)bt_name));

    memcpy(param, BT_INQ_EXT_RSP, 240);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_WRITE_EXTENDED_INQ_RESP, paramLen, param);

    LOG_FUNC_OUT();
}

/* Link Key Request Negative Reply Command */
void HciSendLinkKeyReqNegRepy(void)
{
    uint8_t* param;
    uint8_t paramLen = 6;

    LOG_FUNC_IN();

    param = ota.hciCmdPayloadBuf;
    BDADDR_TO_STREAM(param, ota.peerAddr);

    ota.tranEntry.sendHciCmd(HCI_CMD_PACKET, BTIF_HCC_LINK_KEY_REQ_NEG_REPL, paramLen, param);

    LOG_FUNC_OUT();
}

void handleBleConnParmReqEvent(uint8_t* data, uint16_t len)
{
    fillRemoteConnParam(data);
    OS_NotifyOtaSendThread();
}

void handleBleConnectionEvent(uint8_t* data, uint16_t len)
{
    uint8_t status;
    uint16_t handle;
    uint8_t role __attribute__((unused));
    uint8_t peer_addr_type;
    uint16_t conn_interval;
    uint16_t conn_latency;
    uint16_t supervision_timeout;
    uint8_t master_clock_accuracy;
    uint8_t* p;

    UNUSED(status);
    UNUSED(peer_addr_type);
    UNUSED(conn_interval);
    UNUSED(p);
    UNUSED(master_clock_accuracy);
    LOG_FUNC_IN();

    p = data;

    STREAM_TO_UINT8(status, p);
    STREAM_TO_UINT16(handle, p);
    STREAM_TO_UINT8(role, p);
    STREAM_TO_UINT8(peer_addr_type, p);
    STREAM_TO_BDADDR(ota.peerAddr, p);
    STREAM_TO_UINT16(conn_interval, p);
    STREAM_TO_UINT16(conn_latency, p);
    STREAM_TO_UINT16(supervision_timeout, p);
    STREAM_TO_UINT8(master_clock_accuracy, p);

#if (OTA_SPEC_VERSION > 1)
    ota_control_update_MTU(OTA_BLE_DEFAULT_MTU_SIZE);
    ota_control_set_datapath_type(DATA_PATH_BLE);
    ota_control_register_transmitter(sendAttNotify);
#endif

    ota.isToEnableBleAdv = false;
    ota.radioState = BLE_INIT_SET_BLE_ADV_ENABLE;
    changeOtaState(OTA_STATE_BLE_INIT);

    OS_NotifyOtaSendThread();


    ota.hciHandle = handle;

    LOG_MSG(5,"%s conn_interval: %04x, handle: %04x, supervision_timeout: %04x, conn_latency: %04x", \
    		__func__, conn_interval, handle, supervision_timeout, conn_latency);
    updateBleConnectionIntervel(OTA_BLE_CONNECTION_INTERVAL_MIN, OTA_BLE_CONNECTION_INTERVAL_MAX, OTA_BLE_CONNECTION_SUPERVISOR_TIMEOUT_IN_MS);
    LOG_FUNC_OUT();
}

void handleBleEnhancedConnectionEvent(uint8_t* data, uint16_t len)
{
    uint8_t status;
    uint16_t handle;
    uint8_t role __attribute__((unused));
    uint8_t peer_addr_type;
    uint16_t conn_interval;
    uint16_t conn_latency;
    uint16_t supervision_timeout;
    uint8_t master_clock_accuracy;
    uint8_t* p;

    UNUSED(status);
    UNUSED(peer_addr_type);
    UNUSED(conn_interval);
    UNUSED(p);
    UNUSED(master_clock_accuracy);
    LOG_FUNC_IN();

    p = data;

    STREAM_TO_UINT8(status, p);
    STREAM_TO_UINT16(handle, p);
    STREAM_TO_UINT8(role, p);
    STREAM_TO_UINT8(peer_addr_type, p);
    STREAM_TO_BDADDR(ota.peerAddr, p);
    p += 12;
    STREAM_TO_UINT16(conn_interval, p);
    STREAM_TO_UINT16(conn_latency, p);
    STREAM_TO_UINT16(supervision_timeout, p);
    STREAM_TO_UINT8(master_clock_accuracy, p);

#if (OTA_SPEC_VERSION > 1)
    ota_control_update_MTU(OTA_BLE_DEFAULT_MTU_SIZE);
    ota_control_set_datapath_type(DATA_PATH_BLE);
    ota_control_register_transmitter(sendAttNotify);
#endif

    ota.hciHandle = handle;

    LOG_MSG(5,"%s conn_interval: %04x, handle: %04x, supervision_timeout: %04x, conn_latency: %04x", \
    		__func__, conn_interval, handle, supervision_timeout, conn_latency);
    updateBleConnectionIntervel(OTA_BLE_CONNECTION_INTERVAL_MIN, OTA_BLE_CONNECTION_INTERVAL_MAX, OTA_BLE_CONNECTION_SUPERVISOR_TIMEOUT_IN_MS);
    LOG_FUNC_OUT();
}


void handleHciBleEvent(uint8_t* data, uint16_t len)
{
    uint8_t type;
    uint8_t* p;
    uint16_t payloadLen = len - sizeof(type);

    p = data;

    STREAM_TO_UINT8(type, p);
    switch (type) {
        case OTA_HCI_BLE_CONNECTION_EVENT:
            LOG_DBG(1,"%s BLE Connection Event", __func__);
            handleBleConnectionEvent(p, payloadLen);
            break;
        case OTA_HCI_BLE_ENHANCED_CONNECTION_EVENT:
            LOG_DBG(1,"%s BLE enhanced Connection Event", __func__);
            handleBleEnhancedConnectionEvent(p, payloadLen);
            break;
        case OTA_HCI_BLE_CONN_PARAM_REQ_EVENT:
            LOG_DBG(1,"%s OTA_HCI_BLE_CONN_PARAM_REQ_EVENT", __func__);
            handleBleConnParmReqEvent(p, payloadLen);
            break;
        default:
            break;
    }
}

void handleHciDisconnectionEvent(uint8_t* data, uint16_t len)
{
    uint8_t status;
    uint16_t handle;
    uint8_t reason;
    uint8_t* p;

    UNUSED(status);
    UNUSED(handle);
    UNUSED(reason);

    LOG_FUNC_IN();

    p = data;

    LOG_DUMP("%02x ", data, len);

    STREAM_TO_UINT8(status, p);
    STREAM_TO_UINT16(handle, p);
    STREAM_TO_UINT8(reason, p);

    ota.isToEnableBleAdv = true;
    ota.radioState = BLE_INIT_SET_BLE_ADV_ENABLE;
    changeOtaState(OTA_STATE_BLE_INIT);

    OS_NotifyOtaSendThread();

#if (OTA_SPEC_VERSION > 1)
    ota_check_and_reboot_to_use_new_image();
#endif

    LOG_FUNC_OUT();
}

void handleHciCmdCompleteEvent(uint8_t* data, uint16_t len)
{
    uint16_t opcode;
    uint8_t hci_nums;
    uint8_t* p;

    UNUSED(hci_nums);
    LOG_FUNC_IN();

    p = data;

    LOG_DUMP("%02x ", data, len);
    STREAM_TO_UINT8(hci_nums, p);
    STREAM_TO_UINT16(opcode, p);
    len -= 3;

    //LOG_DBG(3,"%s opcode: %04x hci_nums: %d", __func__, opcode, hci_nums);

    if (ota.radioState <= BLE_INIT_RADIO_END) {
        radioHandler(opcode, p, len);
    }

    LOG_FUNC_OUT();
}

void handleHciCompletedPktEvent(uint8_t* data, uint16_t len)
{
    uint8_t numHandle __attribute__((unused));
    uint16_t handle __attribute__((unused));
    uint16_t pkts;
    uint8_t* p = data;

    STREAM_TO_UINT8(numHandle, p);
    STREAM_TO_UINT16(handle, p);
    STREAM_TO_UINT16(pkts, p);

    TRACE(3,"%s pkts: %d  ControllerTotalAclBufNum :%d", __func__, pkts, ControllerTotalAclBufNum);

    ControllerTotalAclBufNum += pkts;
	ota.txBuffLeft+=pkts;
#if (OTA_SPEC_VERSION > 1)
    if (ota.txBuffLeft>3){
        ota_data_transmission_done_callback();
    }
#endif

    OS_NotifyOtaSendThread();
}

void handleHciPinCodeReqEvent(uint8_t* data, uint16_t len)
{
    LOG_FUNC_IN();

    LOG_DUMP("%02x ", data, len);

    /* HCC_PIN_CODE_REQ_REPL: 01 0d 04 17 3e 29 a4 e1 25 c8 04 30 30 30 30 03 01 11 01 05 01 07 00 00 00 00 00  */

    ota.otaCmdFlag = CMD_PIN_CODE_REQ_REPL;

    OS_NotifyOtaSendThread();

    LOG_FUNC_OUT();
}

void handleHciLinkKeyReqEvent(uint8_t* data, uint16_t len)
{
    struct bdaddr_t bdAddr;

    LOG_FUNC_IN();

    memcpy(bdAddr.address, data, 6);

    TRACE(0,"\n");
    ota.otaCmdFlag = CMD_LINK_KEY_REQ_NEG_REPL;
    OS_NotifyOtaSendThread();

    LOG_DUMP("%02x ", data, len);

    LOG_FUNC_OUT();
}

void handleHciLinkKeyNotifyEvent(uint8_t* data, uint16_t len)
{
    OtaBtDeviceRecord* record = &ota.record;
    bt_status_t status = BT_STS_SUCCESS;

    LOG_FUNC_IN();
    LOG_DUMP("%02x ", data, len);

    memcpy(record->bdAddr.addr, ota.peerAddr, 6);
    memcpy(record->linkKey, data+6, 16);

    LOG_DBG(0,"\n");
    LOG_DUMP("%02x ", data+6,16);
    LOG_DBG(0,"\n");
    LOG_DUMP("%02x ", record->linkKey,16);
    LOG_DBG(0,"\n");

    if (status != BT_STS_SUCCESS)
    {
        LOG_DBG(2," %s, status: %d", __func__, status);
    }

    LOG_FUNC_OUT();
}

/*
ACL Connect Request

hci data: 04 04 0a 3e 29 a4 e1 25 c8 0c 02 5a 01
    data: 3e 29 a4 e1 25 c8 0c 02 5a 01
        address: 3e 29 a4 e1 25 c8
        classOfDev: 0c 02 5a
        LinkType:   01
*/
void handleHciConnectReqEvent(uint8_t* data, uint16_t len)
{
    uint8_t bt_addr[6];
    uint8_t* p;

    LOG_FUNC_IN();

    p = data;

    LOG_DUMP("%02x ", data, len);

    STREAM_TO_BDADDR(bt_addr, p);

    /* HCC_ACCEPT_CON_REQ: 01 09 04 07 3e 29 a4 e1 25 c8 01 */

    memcpy(ota.peerAddr, bt_addr, 6);
    ota.otaCmdFlag = CMD_ACCEPT_CON_REQ;

    OS_NotifyOtaSendThread();

    LOG_FUNC_OUT();
}

/*
    ACL Connect complete event
    hci data: 04 03 0b 00 80 00 3e 29 a4 e1 25 c8 01 00
    data: 00 80 00 3e 29 a4 e1 25 c8 01 00
    len : 0b
*/
void handleHciConCompleteEvent(uint8_t* data, uint16_t len)
{
    uint8_t status __attribute__((unused));
    uint16_t conHandle;
    uint8_t linkType __attribute__((unused));
    uint8_t* p = data;

    STREAM_TO_UINT8(status, p);
    STREAM_TO_UINT16(conHandle, p);
    STREAM_TO_BDADDR(ota.peerAddr, p);
    STREAM_TO_UINT8(linkType, p);

    ota.hciHandle = conHandle;

    ota.isToEnableBleAdv = false;
    ota.radioState = BLE_INIT_SET_BLE_ADV_ENABLE;
    changeOtaState(OTA_STATE_BLE_INIT);

    OS_NotifyOtaSendThread();


#if (OTA_SPEC_VERSION > 1)
    ota_control_update_MTU(OTA_SPP_DEFAULT_MTU_SIZE);
    ota_control_set_datapath_type(DATA_PATH_SPP);
    ota_control_register_transmitter(RfcSendData);
#endif

    LOG_DBG(2,"%s, ota.hciHandle: 0x%04x", __func__, ota.hciHandle);
}

void handleHciIOCapabilityReq(uint8_t* data, uint16_t len)
{
    LOG_FUNC_IN();

    LOG_DUMP("%02x ", data, len);

    ota.otaCmdFlag = CMD_IO_CAP_REQ_REPL;

    OS_NotifyOtaSendThread();

    LOG_FUNC_OUT();
}

void handleHciUserConfirmReq(uint8_t* data, uint16_t len)
{
    LOG_FUNC_IN();

    LOG_DUMP("%02x ", data, len);

    ota.otaCmdFlag = CMD_USER_CONF_REQ_REPL;

    OS_NotifyOtaSendThread();

    LOG_FUNC_OUT();
}

void radioHandler(uint16_t opcode, uint8_t* data, uint16_t len)
{
    uint8_t status __attribute__((unused)) = 0;
    uint8_t* p = data;

    LOG_DBG(2," %s opcode:%04x", __func__, opcode);
    LOG_FUNC_IN();

    switch (opcode) {
        case BTIF_HCC_RESET:
            ota.radioState = BLE_INIT_HCI_READ_BUFFER_SIZE;
            break;
        case BTIF_HCI_READ_BUFFER_SIZE:
            uint16_t aclDataLen;
            uint8_t  scoDataLen __attribute__((unused));
            uint8_t  aclDataPktNum;
            uint16_t scoDataPktNum __attribute__((unused));

            STREAM_TO_UINT8(status, p);
            STREAM_TO_UINT16(aclDataLen, p);
            STREAM_TO_UINT8(scoDataLen, p);
            STREAM_TO_UINT16(aclDataPktNum, p);
            STREAM_TO_UINT16(scoDataPktNum, p);

            ControllerTotalAclBufNum = aclDataPktNum;
            ControllerTOtalAclPktLen = aclDataLen;
            TRACE(3,"%s ControllerTotalAclBufNum : %d aclDataLen : %d " , __func__, ControllerTotalAclBufNum, aclDataLen);

            ota.radioState = BLE_INIT_HOST_BUFFER_SIZE;
            break;
        case BTIF_HCC_HOST_BUFFER_SIZE:
            ota.radioState = BLE_INIT_HOST_FLOW_CONTROL_ENABLE;
            break;
        case BTIF_HCC_SET_CTRLR_TO_HOST_FLOW_CTRL:
            ota.radioState = BLE_INIT_WRITE_BD_ADDRESS;
            break;
        case HCI_SET_BD_ADDR_CMD_OPCODE:
            if (BLE_INIT_WRITE_BD_ADDRESS == ota.radioState)
            {
                ota.radioState = BLE_INIT_SET_BT_EVENT_MASK;
            }
            else if (BT_INIT_WRITE_BT_ADDRESS == ota.radioState)
            {
                ota.radioState = BT_INIT_WRITE_LOCAL_NAME;
            }
            break;
        case BTIF_HCC_SET_EVENT_MASK:
            ota.radioState = BLE_INIT_SET_BLE_EVENT_MASK;
            break;
        case BTIF_HCI_BLE_SET_EVENT_MASK:
            ota.radioState = BLE_INIT_READ_LOCAL_FEATURES;
            break;
        case BTIF_HCI_READ_LOCAL_SUP_FEATURES:
            ota.radioState = BLE_INIT_READ_LOCAL_EXT_FEATURES_0;
            break;
        case BTIF_HCI_READ_LOCAL_EXT_FEATURES:
            if (ota.radioState > BLE_INIT_READ_LOCAL_EXT_FEATURES_2)
            {
                 ota.radioState = BLE_INIT_SET_BLE_ADV_PARAM;
            }
            else
            {
                 ota.radioState = ota.radioState + 1;
            }
            break;
        case BTIF_HCC_WRITE_ADV_PARAMETER:
            ota.radioState = BLE_INIT_SET_BLE_ADV_DATA;
            break;
        case BTIF_HCC_WRITE_ADV_DATA:
            ota.radioState = BLE_INIT_SET_BLE_SCAN_RSP_DATA;
            break;

#if !defined(BLE_OTA_ONLY_ENABLED)
        case BTIF_HCC_WRITE_SCAN_RSP_DATA:
            ota.radioState = BT_INIT_WRITE_BT_ADDRESS;
            break;
        case BTIF_HCC_CHNG_LOCAL_NAME:
            ota.radioState = BT_INIT_DISABLE_AUTHEN;
            break;
        case BTIF_HCC_WRITE_AUTH_ENABLE:
            ota.radioState = BT_INIT_WRITE_EIR;
            break;
        case BTIF_HCC_WRITE_EXTENDED_INQ_RESP:
            ota.radioState = BT_INIT_WRITE_INQ_SCAN_TYPE;
            break;
        case BTIF_HCC_WRITE_INQ_SCAN_TYPE:
            ota.radioState = BT_INIT_WRITE_INQ_SCAN_ACTIVITY;
            break;
        case BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY:
            ota.radioState = BT_INIT_WRITE_PAGE_SCAN_TYPE;
            break;
        case BTIF_HCC_WRITE_PAGE_SCAN_TYPE:
            ota.radioState = BT_INIT_WRITE_PAGE_SCAN_ACTIVITY;
            break;
        case BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY:
            ota.radioState = BT_INIT_WRITE_SCAN_ENABLE;
            break;
        case BTIF_HCC_WRITE_SCAN_ENABLE:
            ota.radioState = BLE_INIT_SET_BLE_ADV_ENABLE;
            break;
#else
        case BTIF_HCC_WRITE_SCAN_RSP_DATA:
            ota.radioState = BLE_INIT_SET_BLE_ADV_ENABLE;
            break;
#endif
        case BTIF_HCC_WRITE_ADV_ENABLE:
            ota.radioState = BLE_INIT_RADIO_END;
            break;
        case BLE_INIT_RADIO_END:
            break;

        default:
            return;
    }

    LOG_DBG(2,"%s ble_radio_state: %d", __func__, ota.radioState);
    OS_NotifyOtaSendThread();

    LOG_FUNC_OUT();
}

bool is_bt_init_done(void)
{
    return (BLE_INIT_RADIO_END == ota.radioState);
}

