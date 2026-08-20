#include "hal_iomux.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hwtimer_list.h"
#include "hal_bootmode.h"
#include "hal_norflash.h"
#include "hal_cmu.h"
#include "pmu.h"
#include "crc_c.h"
#include "cmsis_nvic.h"
#include "string.h"
#include "ota_control.h"
#include "hal_cache.h"
#include "factory_section.h"
#include "bt_drv_interface.h"
#include "ota_spp.h"
#include "ota_bes.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "ota_ble_adapter.h"
#include "hal_wdt.h"
#include "norflash_api.h"
#include "nvrecord_bt.h"
#include "factory_section.h"
#include "apps.h"
#include "app_utils.h"
#include "hal_aud.h"
#include "bts_module_if.h"
#ifdef BT_SERVICE_ENABLE
#include "bts_bt_if.h"
#endif
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "bts_ibrt_tws_switch.h"
#endif
//

#define DelayMs(a)      hal_sys_timer_delay(MS_TO_TICKS(a))

#define OTA_CONTROL_NORFLASH_BUFFER_LEN    (FLASH_SECTOR_SIZE_IN_BYTES*2)

#if PUYA_FLASH_ERASE_LIMIT
static uint8_t upsize_segment_cnt = 0;
static uint8_t upsize_erase_cnt = 0;
#define UPSIZE_ELEMENT_LIMIT    4           //No more than UPSIZE_ELEMENT_LIMIT+1 Writes after a Erase
#define UPSIZE_WRITE_FREQ       10          //Write once every UPSIZE_WRITE_FREQ usual upgrade
#endif

extern uint32_t __ota_upgrade_log_start[];
extern OtaContext ota;
//static uint32_t new_image_copy_flash_offset;

#define LEN_OF_IMAGE_TAIL_TO_FIND_SANITY_CRC    512
static const char* image_info_sanity_crc_key_word = "CRC32_OF_IMAGE=0x";

static FLASH_OTA_UPGRADE_LOG_FLASH_T *otaUpgradeLogInFlash = (FLASH_OTA_UPGRADE_LOG_FLASH_T *)__ota_upgrade_log_start;
#define otaUpgradeLog   (*otaUpgradeLogInFlash)
static FLASH_OTA_BOOT_INFO_T otaBootInfoInFlash = { NORMAL_BOOT, 0, 0} ;

#define HW_VERSION_LENTH        4    //sizeof(FIRMWARE_REV_INFO_T)
//static uint8_t peerFwRevInfo[HW_VERSION_LENTH] = {0};

static uint8_t ibrt_tws_mode = 0;
static uint8_t isInBesOtaState = false;
static const bool norflash_api_mode_async = true;
extern "C" void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1,  uint8_t *fw_rev_2, uint8_t *fw_rev_3);
void ota_status_change(bool status);
static OTA_CONTROL_ENV_T ota_control_env __attribute__((aligned(4)));
//static uint32_t user_data_nv_flash_offset;
static bool ota_control_check_image_crc(void);
static void app_update_magic_number_of_app_image(uint32_t newMagicNumber);

static void BesOtaErase(uint32_t flashOffset);
static void BesOtaProgram(uint32_t flashOffset, uint8_t* ptr, uint32_t len);
static void BesFlushPendingFlashOp(enum NORFLASH_API_OPRATION_TYPE type);

#define OTA_BASIC_MAC_ADDRESS_LEN   6
typedef struct
{
    OTA_BASIC_ENABLED_DATAPATH_E enabledDatapath;
    uint8_t macAddress[OTA_BASIC_MAC_ADDRESS_LEN];
} OTA_BASIC_ENV_T;

#ifdef COMBO_CUSBIN_IN_FLASH
#define COMBO_BIN_HEADER_TOTAL_LEN   256
#endif
static uint8_t ota_role_switch_req_timer_num = 1;
static OTA_BASIC_ENV_T ota_basic_env;
static bool ota_role_switch_initiator = false;
static uint8_t otaVersion[OTA_VERSION_INFO_LEN] = {0,0,0,1}; //!< current OTA version is 0.0.0.1
static bool ota_get_pkt_in_role_switch = false;
static uint8_t ota_role_switch_flag = 0;
osTimerId ota_role_switch_req_timer_id = NULL;
static int app_forbidden_roleswitch_handling_timer_handler(void const *param);
osTimerDef (APP_POST_ROLESWITCH_FORRIDEN_TIMER, (void (*)(void const *))app_forbidden_roleswitch_handling_timer_handler);

static const char* ota_basic_datapath2str(OTA_BASIC_ENABLED_DATAPATH_E datapath)
{
#define CASE_DATAPATH(datapath) \
    case datapath:       \
        return "[" #datapath "]";
#define CASE_INVALID_DATAPATH() \
    default:     \
        return "[INVALID]";

    switch (datapath)
    {
        CASE_DATAPATH(OTA_BASIC_NO_DATAPATH_ENALBED)
        CASE_DATAPATH(OTA_BASIC_SPP_DATAPATH_ENABLED)
        CASE_DATAPATH(OTA_BASIC_BLE_DATAPATH_ENABLED)
        CASE_INVALID_DATAPATH()
    }
}

static const char *typeCode2Str(uint8_t typeCode) {
    #define CASE_M(s) \
        case s: return "["#s"]";

    switch(typeCode) {
    CASE_M(OTA_COMMAND_START)
    CASE_M(OTA_RSP_START)
    CASE_M(OTA_COMMAND_SEGMENT_VERIFY)
    CASE_M(OTA_RSP_SEGMENT_VERIFY)
    CASE_M(OTA_RSP_RESULT)
    CASE_M(OTA_DATA_PACKET)
    CASE_M(OTA_COMMAND_CONFIG_OTA)
    CASE_M(OTA_RSP_CONFIG)
    CASE_M(OTA_COMMAND_GET_OTA_RESULT)
    CASE_M(OTA_READ_FLASH_CONTENT)
    CASE_M(OTA_FLASH_CONTENT_DATA)
    CASE_M(OTA_DATA_ACK)
    CASE_M(OTA_COMMAND_RESUME_VERIFY)
    CASE_M(OTA_RSP_RESUME_VERIFY)
    CASE_M(OTA_COMMAND_GET_VERSION)
    CASE_M(OTA_RSP_VERSION)
    CASE_M(OTA_COMMAND_SIDE_SELECTION)
    CASE_M(OTA_RSP_SIDE_SELECTION)
    CASE_M(OTA_COMMAND_IMAGE_APPLY)
    CASE_M(OTA_RSP_IMAGE_APPLY)
    }

    return "[]";
}

#ifndef __IAG_BLE_INCLUDE__
#define VOICEPATH_COMMON_OTA_BUFF_SIZE 4096

uint8_t* ota_voicepath_get_common_ota_databuf(void)
{
    static uint8_t voicepath_common_ota_buf[VOICEPATH_COMMON_OTA_BUFF_SIZE];
    return voicepath_common_ota_buf;
}
#endif

void ota_update_userdata_pool(void)
{
    return;
}

/**
 * @brief update MTU, called when the MTU exchange indication is received. The MTU exchange request is sent
 *       right after connection is created.
 *
 * @param mtu    MTU size to update
 *
 */
void ota_control_update_MTU(uint16_t mtu)
{
    // remove the 3 bytes of overhead
    ota_control_env.dataPacketSize = mtu - 3;
    LOG_DBG(1,"updated data packet size is %d", ota_control_env.dataPacketSize);
}

/**
 * @brief Register the data transmission handler. Called from SPP or BLE layer
 *
 * @param transmit_handle    Handle of the transmission handler
 *
 */
void ota_control_register_transmitter(ota_transmit_data_t transmit_handle)
{
    ota_control_env.transmitHander = transmit_handle;
}

void ota_control_set_datapath_type(uint8_t datapathType)
{
    ota_control_env.dataPathType = datapathType;
}

uint8_t ota_control_get_datapath_type(void)
{
    return ota_control_env.dataPathType;
}


bool ota_is_in_progress(void)
{
    return ota_control_env.isOTAInProgress;
}

void ota_status_change(bool status)
{
    ota_control_env.isOTAInProgress = status;
}

static void ota_control_sending_flash_content(OTA_READ_FLASH_CONTENT_REQ_T* pReq)
{
    return;

}

static int32_t find_key_word(uint8_t* targetArray, uint32_t targetArrayLen,
    uint8_t* keyWordArray,
    uint32_t keyWordArrayLen)
{
    if ((keyWordArrayLen > 0) && (targetArrayLen >= keyWordArrayLen))
    {
        uint32_t index = 0, targetIndex = 0;
        for (targetIndex = 0;targetIndex < targetArrayLen;targetIndex++)
        {
            for (index = 0;index < keyWordArrayLen;index++)
            {
                if (targetArray[targetIndex + index] != keyWordArray[index])
                {
                    break;
                }
            }

            if (index == keyWordArrayLen)
            {
                return targetIndex;
            }
        }

        return -1;
    }
    else
    {
        return -1;
    }
}

static uint8_t asciiToHex(uint8_t asciiCode)
{
    if ((asciiCode >= '0') && (asciiCode <= '9'))
    {
        return asciiCode - '0';
    }
    else if ((asciiCode >= 'a') && (asciiCode <= 'f'))
    {
        return asciiCode - 'a' + 10;
    }
    else if ((asciiCode >= 'A') && (asciiCode <= 'F'))
    {
        return asciiCode - 'A' + 10;
    }
    else
    {
        return 0xff;
    }
}

bool ota_check_image_data_sanity_crc(void) {
#if !defined(OTA_IMAGE_SANITY_CHECK_ENABLED)
    return true;
#endif

  // find the location of the CRC key word string
  uint8_t* ptrOfTheLast4KImage = (uint8_t *)(OTA_FLASH_LOGIC_ADDR+NEW_IMAGE_FLASH_OFFSET+
    ota_control_env.totalImageSize-LEN_OF_IMAGE_TAIL_TO_FIND_SANITY_CRC);
  uint32_t sanityCrc32 = 0;

  int32_t sanity_crc_location = find_key_word(ptrOfTheLast4KImage,
    LEN_OF_IMAGE_TAIL_TO_FIND_SANITY_CRC,
    (uint8_t *)image_info_sanity_crc_key_word,
    strlen(image_info_sanity_crc_key_word));
  if (-1 == sanity_crc_location)
  {
    // if no sanity crc, the image has the old format, just ignore such a check
    return true;
  }

  TRACE(1,"sanity_crc_location is %d", sanity_crc_location);

  uint32_t crc32ImageOffset = sanity_crc_location+ota_control_env.totalImageSize-
    LEN_OF_IMAGE_TAIL_TO_FIND_SANITY_CRC+strlen(image_info_sanity_crc_key_word);
  TRACE(1,"Bytes to generate crc32 is %d", crc32ImageOffset);

  uint8_t* crcString = (uint8_t *)(OTA_FLASH_LOGIC_ADDR+NEW_IMAGE_FLASH_OFFSET+crc32ImageOffset);

  for (uint8_t index = 0;index < 8;index++)
  {
      sanityCrc32 |= (asciiToHex(crcString[index]) << (28-4*index));
  }


//  uint32_t sanityCrc32 = *(uint32_t *)(OTA_FLASH_LOGIC_ADDR+NEW_IMAGE_FLASH_OFFSET+crc32ImageOffset);

  TRACE(1,"sanityCrc32 is 0x%x", sanityCrc32);

  // generate the CRC from image data
  uint32_t calculatedCrc32 = 0;
  calculatedCrc32 = crc32_c(calculatedCrc32, (uint8_t *)(OTA_FLASH_LOGIC_ADDR+NEW_IMAGE_FLASH_OFFSET),
    crc32ImageOffset);

  TRACE(1,"calculatedCrc32 is 0x%x", calculatedCrc32);

  return (sanityCrc32 == calculatedCrc32);
}


static unsigned int seed = 1;

static void set_rand_seed(unsigned int init)
{
    seed = init;
}

static int get_rand(void)
{
    //Based on Knuth "The Art of Computer Programming"
    seed = seed * 1103515245 + 12345;
    return ( (unsigned int) (seed / 65536) % (32767+1) );
}

void ota_randomCode_log(uint8_t randomCode[])
{
    BesOtaErase((uint32_t)&otaUpgradeLog);
    BesOtaProgram((uint32_t)&otaUpgradeLog, randomCode, sizeof(otaUpgradeLog.randomCode));
}

void ota_update_start_message(void)
{
    BesOtaProgram((uint32_t)&otaUpgradeLog.totalImageSize,
        (uint8_t *)&ota_control_env.totalImageSize, sizeof(ota_control_env.totalImageSize));
    BesOtaProgram((uint32_t)&otaUpgradeLog.crc32OfImage,
        (uint8_t *)&ota_control_env.crc32OfImage, sizeof(ota_control_env.crc32OfImage));
}

void ota_get_start_message(void)
{
    ota_control_env.totalImageSize = otaUpgradeLog.totalImageSize;
    ota_control_env.crc32OfImage = otaUpgradeLog.crc32OfImage;
    LOG_DBG(3,"[%s] totalImageSize = 0x%x, crc32OfImage = 0x%x", __func__, ota_control_env.totalImageSize, ota_control_env.crc32OfImage);
}

void ota_upgradeSize_log(void)
{
#if PUYA_FLASH_ERASE_LIMIT
    if(upsize_segment_cnt < UPSIZE_WRITE_FREQ)
    {
        upsize_segment_cnt++;
        LOG_DBG(0,"PUYA upgradesize return");
        return;
    }
    else if((upsize_segment_cnt == UPSIZE_WRITE_FREQ) && (upsize_erase_cnt < UPSIZE_ELEMENT_LIMIT))
    {
        upsize_segment_cnt = 0;
        upsize_erase_cnt++;
        BesOtaProgram((uint32_t)&otaUpgradeLog.upgradeSize[++ota_control_env.i_log],
                       (uint8_t*)&ota_control_env.alreadyReceivedDataSizeOfImage, 4);
        LOG_DBG(3,"PUYA WRITE {i_log: %d, RecSize: 0x%x, FlashWrSize: 0x%x}", ota_control_env.i_log, \
                ota_control_env.alreadyReceivedDataSizeOfImage, otaUpgradeLog.upgradeSize[ota_control_env.i_log]);
    }
    else if((upsize_segment_cnt == UPSIZE_WRITE_FREQ) && (upsize_erase_cnt == UPSIZE_ELEMENT_LIMIT))
    {
        ota_control_env.i_log = 0;
        upsize_erase_cnt = 0;
        upsize_segment_cnt = 0;
        memcpy(ota_control_env.dataBufferForBurning,
            (uint8_t *)(OTA_FLASH_LOGIC_ADDR|(uint32_t)&otaUpgradeLog),
            OTAUPLOG_HEADSIZE);

        BesOtaErase((uint32_t)&otaUpgradeLog);
        BesOtaProgram((uint32_t)&otaUpgradeLog, ota_control_env.dataBufferForBurning,
            OTAUPLOG_HEADSIZE);
        BesOtaProgram((uint32_t)&otaUpgradeLog.upgradeSize[ota_control_env.i_log],
                       (uint8_t*)&ota_control_env.alreadyReceivedDataSizeOfImage, 4);
        LOG_DBG(3,"PUYA ERASE WRITE {i_log: %d, RecSize: 0x%x, FlashWrSize: 0x%x}", ota_control_env.i_log, \
                ota_control_env.alreadyReceivedDataSizeOfImage, otaUpgradeLog.upgradeSize[ota_control_env.i_log]);

    }
#else
    if(++ota_control_env.i_log >= sizeof(otaUpgradeLog.upgradeSize)/(sizeof(uint32_t)/sizeof(uint8_t)))
    {
        ota_control_env.i_log = 0;

        memcpy(ota_control_env.dataBufferForBurning,
            (uint8_t *)(OTA_FLASH_LOGIC_ADDR|(uint32_t)&otaUpgradeLog),
            OTAUPLOG_HEADSIZE);

        BesOtaErase((uint32_t)&otaUpgradeLog);
        BesOtaProgram((uint32_t)&otaUpgradeLog, ota_control_env.dataBufferForBurning,
            OTAUPLOG_HEADSIZE);

    }

    BesOtaProgram((uint32_t)&otaUpgradeLog.upgradeSize[ota_control_env.i_log],
                       (uint8_t*)&ota_control_env.alreadyReceivedDataSizeOfImage, 4);

    LOG_DBG(3,"{i_log: %d, RecSize: 0x%x, FlashWrSize: 0x%x}", ota_control_env.i_log, ota_control_env.alreadyReceivedDataSizeOfImage, otaUpgradeLog.upgradeSize[ota_control_env.i_log]);
#endif
}

void ota_upgradeLog_destroy(void)
{
    ota_control_env.resume_at_breakpoint = false;
    BesOtaErase((uint32_t)&otaUpgradeLog);
    LOG_DBG(0,"Destroyed upgrade log in flash.");

    BesFlushPendingFlashOp(NORFLASH_API_ERASING);
}

uint32_t get_upgradeSize_log(void)
{
    int32_t *p = (int32_t*)otaUpgradeLog.upgradeSize,
            left = 0, right = sizeof(otaUpgradeLog.upgradeSize)/4 - 1, mid;

    if(p[0] != -1)
    {
        while(left < right)
        {
            mid = (left + right) / 2;
            if(p[mid] == -1)
                right = mid - 1;
            else
                left = mid + 1;
        }
    }
    if(p[left]==-1)
        left--;

    ota_control_env.i_log = left;
    ota_control_env.breakPoint = left!=-1 ? p[left] : 0;
    ota_control_env.resume_at_breakpoint = ota_control_env.breakPoint?true:false;

    LOG_DBG(1,"ota_control_env.i_log: %d", ota_control_env.i_log);
    return ota_control_env.breakPoint;
}

/**
 * @brief Program the data in the data buffer to flash.
 *
 * @param ptrSource    Pointer of the source data buffer to program.
 * @param lengthToBurn    Length of the data to program.
 * @param offsetInFlashToProgram    Offset in bytes in flash to program
 *
 */
static void ota_control_flush_data_to_flash(uint8_t* ptrSource, uint32_t lengthToBurn, uint32_t offsetInFlashToProgram)
{
    return;

}

#if defined(BT_SVC_MODULE_TWS_ENABLED)
static OTA_BASIC_TWS_ROLE_E ota_basic_convert_uirole_to_ota_twsrole(uint8_t ui_role)
{
    TWS_UI_ROLE_E uiRole = (TWS_UI_ROLE_E)ui_role;

    if (TWS_UI_MASTER == uiRole)
    {
        return OTA_BASIC_TWS_MASTER;
    }
    else if (TWS_UI_SLAVE == uiRole)
    {
        return OTA_BASIC_TWS_SLAVE;
    }
    else if (TWS_UI_UNKNOWN == uiRole)
    {
        return OTA_BASIC_TWS_UNKNOWN;
    }
    else
    {
        return OTA_BASIC_TWS_INVALID_ROLE;
    }
}

OTA_BASIC_TWS_ROLE_E ota_basic_get_tws_role(void)
{
    TWS_UI_ROLE_E uiRole = bts_core_get_ui_role();
    return ota_basic_convert_uirole_to_ota_twsrole(uiRole);
}

static void _tws_get_role(void)
{
    ibrt_tws_mode = ota_basic_get_tws_role();
    LOG_DBG(0,"Role is update to %d", ibrt_tws_mode);
}

// not tws mode or is master
static bool _tws_is_master(void)
{
    return (OTA_BASIC_TWS_MASTER == ibrt_tws_mode);
}

// not tws mode or is slave
static bool _tws_is_slave(void)
{
    return (OTA_BASIC_TWS_SLAVE == ibrt_tws_mode);
}

#endif

static void ota_tws_send_handle(uint8_t typeCode, uint8_t *buff, uint16_t length, uint32_t cmd_dode)
{
    if (_tws_is_master())
    {
        LOG_DBG(0,"master wait for ota info from slave");
        ibrt_ota_cmd_type = typeCode;
    }
    else if (_tws_is_slave())
    {
        LOG_DBG(0,"slave send ota info to master");
        tws_ctrl_send_cmd(cmd_dode, (uint8_t *)buff, length);
    }
}

#if defined(IBRT_UI)
static void ota_env_var_init(void)
{
    isInBesOtaState = true;
    ota_role_switch_flag = 0;
    ota_get_pkt_in_role_switch = false;
    app_set_ota_role_switch_initiator(false);
}

uint8_t* ota_basic_get_mac_addr(void)
{
    return ota_basic_env.macAddress;
}

OTA_BASIC_ENABLED_DATAPATH_E ota_basic_get_datapath(void)
{
    return ota_basic_env.enabledDatapath;
}

// TODO: make an API decouple with IBRT version
static POSSIBLY_UNUSED void Bes_enter_ota_state(void)
{
    LOG_DBG(0,"%s state %d", __func__, isInBesOtaState);

    if (isInBesOtaState)
    {
        return;
    }

    // 1. switch to the highest freq
    app_sysfreq_req(APP_SYSFREQ_USER_OTA, APP_SYSFREQ_104M);

    // 2. exit bt sniff mode
#ifdef BT_SVC_MODULE_TWS_ENABLED
    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_OTA, true);
    bts_tws_if_tws_link_exit_sniff_mode();
    uint8_t* mobileAddr = ota_basic_get_mac_addr();
    bts_bt_if_dev_link_exit_sniff_mode((bt_bdaddr_t *)mobileAddr);

    if (OTA_BASIC_SPP_DATAPATH_ENABLED == ota_basic_get_datapath())
    {
        app_ibrt_if_prevent_sniff_set(mobileAddr, OTA_ONGOING);
    }

#else
    bes_bt_me_set_stay_active_mode(true, BT_ACTIVE_MODE_KEEP_USER_OTA, UPDATE_ACTIVE_MODE_FOR_ALL_LINKS);
#endif

#ifdef __IAG_BLE_INCLUDE__
    // 3. update BLE conn parameter
    if (DATA_PATH_BLE == ota_control_get_datapath_type())
    {
        bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_OTA, true);
    }
#endif

    ota_env_var_init();
}

void Bes_exit_ota_state(void)
{
    LOG_DBG(0,"%s state %d", __func__, isInBesOtaState);
    if (!isInBesOtaState)
    {
        return;
    }

    app_sysfreq_req(APP_SYSFREQ_USER_OTA, APP_SYSFREQ_32K);

#ifdef BT_SVC_MODULE_TWS_ENABLED
    app_ibrt_if_prevent_sniff_clear(ota_basic_get_mac_addr(), OTA_ONGOING);

    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_OTA, false);
#else
    bes_bt_me_set_stay_active_mode(false, BT_ACTIVE_MODE_KEEP_USER_OTA, UPDATE_ACTIVE_MODE_FOR_ALL_LINKS);
#endif

#ifdef __IAG_BLE_INCLUDE__
    bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_OTA, false);
    bes_ble_gap_update_conn_param_mode(BLE_CONN_PARAM_MODE_OTA_SLOWER, false);
#endif

    /// reset ota env
    ota_control_reset_env(true);

    isInBesOtaState = false;
}

static void _update_user(uint8_t user)
{
    //LOG_I("try to update user:%s->%s", _user2str(ota_control_env.currentUser), _user2str(user));
    LOG_DBG(0,"try to update user curr user=%d->user=%d\n",ota_control_env.currentUser,user);
    if (BES_OTA_USER_INVALID == ota_control_env.currentUser ||
        BES_OTA_USER_INVALID == user ||
        ota_control_env.currentUser == user)
    {
        ota_control_env.currentUser = user;
    }
    else
    {
        ASSERT(0, "Invalid user transition.");
    }
}

void ota_control_reset_env(bool resetUser)
{
    LOG_DBG(0,"%s resetUser %d", __func__, resetUser);

    ota_control_env.configuration.isToClearUserData = true;
    ota_control_env.configuration.isToRenameBLE = false;
    ota_control_env.configuration.isToRenameBT = false;
    ota_control_env.configuration.isToUpdateBLEAddr = false;
    ota_control_env.configuration.isToUpdateBTAddr = false;
    ota_control_env.configuration.lengthOfFollowingData = 0;
    ota_control_env.AlreadyReceivedConfigurationLength = 0;
    ota_control_env.crc32OfSegment = 0;
    ota_control_env.crc32OfImage = 0;
    ota_control_env.offsetInDataBufferForBurning = 0;
    ota_control_env.alreadyReceivedDataSizeOfImage = 0;
    ota_control_env.offsetOfImageOfCurrentSegment = 0;
    ota_status_change(false);
    ota_control_env.isPendingForReboot = false;
    ota_control_env.leftSizeOfFlashContentToRead = 0;

#ifdef COMBO_CUSBIN_IN_FLASH
    ota_control_env.is_crossregion = 0;
    ota_control_env.blockid = 0;
    ota_control_env.currentlengthlimit = 0;
    ota_control_env.lastdstFlashOffsetForNewImage = 0;
#endif

    if(ota_control_env.resume_at_breakpoint == false)
    {
        ota_control_env.breakPoint = 0;
        ota_control_env.i_log = -1;
    }

#ifndef __IAG_BLE_INCLUDE__
    ota_control_env.dataBufferForBurning = ota_voicepath_get_common_ota_databuf();
#endif

    if (resetUser)
    {
        ota_control_env.packetStructureType = OTA_PACKET_STRUCTURE_LEGACY;
        _update_user(BES_OTA_USER_INVALID);
    }
}

static void ota_control_send_start_response(bool isViaBle)
{
    if (isViaBle)
    {
        if (ota_control_env.dataPacketSize > BES_OTA_BLE_DATA_PACKET_MAX_SIZE)
        {
            ota_control_env.dataPacketSize = BES_OTA_BLE_DATA_PACKET_MAX_SIZE;
        }
    }
    else
    {
        ota_control_env.dataPacketSize = BES_OTA_BT_DATA_PACKET_MAX_SIZE;
    }

    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_START,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            rsp.payload.rspOtaStart.magicCode = BES_OTA_START_MAGIC_CODE;
            len += 4;

            rsp.payload.rspOtaStart.swVersion = OTA_SW_VERSION;
            len += 2;

            rsp.payload.rspOtaStart.hwVersion = OTA_HW_VERSION;
            len += 2;

            rsp.payload.rspOtaStart.MTU = ota_control_env.dataPacketSize;
            len += 2;

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);

            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_START,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            rsp.payload.rspOtaStart.magicCode = BES_OTA_START_MAGIC_CODE;
            len += 4;

            rsp.payload.rspOtaStart.swVersion = OTA_SW_VERSION;
            len += 2;

            rsp.payload.rspOtaStart.hwVersion = OTA_HW_VERSION;
            len += 2;

            rsp.payload.rspOtaStart.MTU = ota_control_env.dataPacketSize;
            len += 2;

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}

static void ota_control_send_configuration_response(bool isDone)
{
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_CONFIG,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspFlowControl.isConfigurationDone = isDone;
            len += sizeof(isDone);

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_CONFIG,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspFlowControl.isConfigurationDone = isDone;
            len += sizeof(isDone);

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}

#if DATA_ACK_FOR_SPP_DATAPATH_ENABLED
static void ota_control_send_data_ack_response(void)
{
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_DATA_ACK,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_DATA_ACK,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}
#endif

static void ota_control_send_version_rsp(void)
{
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;
        uint8_t fw_rev[4];
        system_get_info(&fw_rev[0], &fw_rev[1], &fw_rev[2], &fw_rev[3]);

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_VERSION,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            rsp.payload.rspGetVersion.magicCode = BES_OTA_START_MAGIC_CODE;
            len += 4;

            rsp.payload.rspGetVersion.deviceType = 0x00;
            len += 2;

            for (int i = 0; i < HW_VERSION_LENTH; i++)
            {
                rsp.payload.rspGetVersion.leftVersion[i] = fw_rev[i];
                rsp.payload.rspGetVersion.rightVersion[i] = 0;
            }
            len += HW_VERSION_LENTH * 2;

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_VERSION,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            rsp.payload.rspGetVersion.magicCode = BES_OTA_START_MAGIC_CODE;
            len += 4;

            rsp.payload.rspGetVersion.deviceType = 0x00;
            len += 1;

            for (int i = 0; i < HW_VERSION_LENTH; i++)
            {
                rsp.payload.rspGetVersion.leftVersion[i] = fw_rev[i];
                rsp.payload.rspGetVersion.rightVersion[i] = 0;
            }
            len += HW_VERSION_LENTH * 2;

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}

void ota_control_side_selection_rsp(uint8_t success)
{
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_SIDE_SELECTION,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspSideSelect.success = success;
            len += sizeof(success);

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_SIDE_SELECTION,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspSideSelect.success = success;
            len += sizeof(success);

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}

void ota_control_image_apply_rsp(uint8_t success)
{
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_IMAGE_APPLY,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspApply.success = success;
            len += sizeof(success);

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_IMAGE_APPLY,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspApply.success = success;
            len += sizeof(success);

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}

/**
 * @brief Send the response to segement verification request
 *
 * @param isPass    false if failed and central will retransmit the former segment.
 *
 */
static void ota_control_send_segment_verification_response(bool isPass)
{
    LOG_DBG(0,"Segment of image's verification pass status is %d (1:pass 0:failed)", isPass);

    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_SEGMENT_VERIFY,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspSegmentVerify.isVerificationPassed = isPass;
            len += sizeof(isPass);

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_SEGMENT_VERIFY,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspSegmentVerify.isVerificationPassed = isPass;
            len += sizeof(isPass);

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}

void ota_control_send_result_response(uint8_t isSuccessful)
{
#if !defined(FREEMAN_OTA_ENABLED)
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
#endif
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_RESULT,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspOtaResult.isVerificationPassed = isSuccessful;
            len += sizeof(isSuccessful);

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_RESULT,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            /// update execution result
            rsp.payload.rspOtaResult.isVerificationPassed = isSuccessful;
            len += sizeof(isSuccessful);

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
            LOG_DBG(0,"%s transmit data to APP(legacy):", __func__);
            LOG_DUMP("%x ", (uint8_t *)&rsp, len);
        }
    }
}

void ota_control_send_resume_response(uint32_t breakPoint, uint8_t randomCode[])
{
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        /// do nothing
    }
    else
    {
        uint32_t len = 0;

        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_RESUME_VERIFY,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            rsp.payload.rspResumeBreakpoint.breakPoint = breakPoint;
            len += sizeof(breakPoint);

            for(uint32_t i = 0; i < sizeof(otaUpgradeLog.randomCode); i++)
            {
                rsp.payload.rspResumeBreakpoint.randomCode[i] = randomCode[i];
            }
            len += sizeof(otaUpgradeLog.randomCode);

            rsp.payload.rspResumeBreakpoint.crc32 =
                crc32_c(0, (uint8_t *)&rsp.payload.rspResumeBreakpoint.breakPoint,
                      sizeof(rsp.payload.rspResumeBreakpoint.breakPoint) +
                          sizeof(rsp.payload.rspResumeBreakpoint.randomCode));
            len += 4;

            rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
            ota_control_env.transmitHander((uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_RESUME_VERIFY,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            rsp.payload.rspResumeBreakpoint.breakPoint = breakPoint;
            len += sizeof(breakPoint);

            for(uint32_t i = 0; i < sizeof(otaUpgradeLog.randomCode); i++)
            {
                rsp.payload.rspResumeBreakpoint.randomCode[i] = randomCode[i];
            }
            len += sizeof(otaUpgradeLog.randomCode);

            rsp.payload.rspResumeBreakpoint.crc32 =
                crc32_c(0, (uint8_t *)&rsp.payload.rspResumeBreakpoint.breakPoint,
                      sizeof(rsp.payload.rspResumeBreakpoint.breakPoint) +
                          sizeof(rsp.payload.rspResumeBreakpoint.randomCode));
            len += sizeof(rsp.payload.rspResumeBreakpoint.crc32);

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
        }
    }
}

void ibrt_tws_ota_breakPoint_resume(uint32_t breakPoint, uint8_t randomCode[])
{
    ASSERT(randomCode, "NULL pointer received in %s", __func__);
    uint32_t len = 0;

    OTA_LEGACY_PACKET_T packet = {
        .packetType = OTA_RSP_RESUME_VERIFY,
    };
    len += OTA_LEGACY_PACKET_HEADER_LEN;

    /// load breakpoint
    packet.payload.rspResumeBreakpoint.breakPoint = breakPoint;
    len += sizeof(packet.payload.rspResumeBreakpoint.breakPoint);

    /// load random code
    memcpy(packet.payload.rspResumeBreakpoint.randomCode,
           randomCode,
           sizeof(otaUpgradeLog.randomCode));
    len += ARRAY_SIZE(packet.payload.rspResumeBreakpoint.randomCode);

    /// calculate and load crc
    packet.payload.rspResumeBreakpoint.crc32 =
        crc32_c(0, (uint8_t *)&packet.payload.rspResumeBreakpoint.breakPoint,
              sizeof(packet.payload.rspResumeBreakpoint.breakPoint) +
                  sizeof(packet.payload.rspResumeBreakpoint.randomCode));
    len += sizeof(packet.payload.rspResumeBreakpoint.crc32);

    tws_ctrl_send_cmd(APP_TWS_CMD_OTA_BP_CHECK_CMD, (uint8_t*)&packet, len);
}

void tws_breakPoint_confirm(uint32_t breakPoint, uint8_t randomCode[])
{
    if (_tws_is_master())
    {
        ibrt_ota_cmd_type = OTA_RSP_RESUME_VERIFY;
        twsBreakPoint = breakPoint;
    }
    else if (_tws_is_slave())
    {
        ibrt_tws_ota_breakPoint_resume(breakPoint, randomCode);
    }
}

static void _calcute_segment_crc32(uint32_t offset)
{
}

uint8_t _get_user_index(uint8_t user)
{
    uint8_t index = BES_OTA_USER_INDEX_INVALID;

    for (uint8_t i = 0; i < ota_control_env.userNum; i++)
    {
        if (ota_control_env.userInfo[i].user == user)
        {
            index = i;
            break;
        }
    }

    return index;
}

static void _init_flash_offset(void)
{
    LOG_DBG(0,"[%s].",__func__);

    /// use firmware OTA as default user for compatibility
    if (BES_OTA_USER_INVALID == ota_control_env.currentUser)
    {
#ifdef COMBO_CUSBIN_IN_FLASH
        _update_user(BES_OTA_USER_COMBOFIRMWARE);
#else
        _update_user(BES_OTA_USER_FIRMWARE);
#endif
    }

    LOG_DBG(0,"current OTA user:%d", ota_control_env.currentUser);

    uint8_t i = _get_user_index(ota_control_env.currentUser);

    if (BES_OTA_USER_INDEX_INVALID != i)
    {
        /// set default value of flash related ota_control_env context
        ota_control_env.offsetInFlashToProgram = 0;
        ota_control_env.offsetInFlashOfCurrentSegment = 0;
        ota_control_env.dstFlashOffsetForNewImage = ota_control_env.userInfo[i].startAddr&0xFFFFFF;
    }
}

void ota_start(void)
{
    uint8_t i = _get_user_index(ota_control_env.currentUser);

    if (BES_OTA_USER_INDEX_INVALID != i && ota_control_env.userInfo[i].start)
    {
        ota_control_env.userInfo[i].start();
    }
    else
    {
        //LOG_W("START callback for %s is null",
        //      _user2str(ota_control_env.currentUser));
    }
}

static void _relay_ota_data(uint8_t *otaBuf, uint16_t len)
{
    // TODO: enable gatt over br/edr for new ble stack
#if 0
    if (bes_bt_gatt_is_enabled())
    {
    #if (BLE_APP_OTA)
        if (!bes_bt_gatt_is_connected_by_conidx(ota_ble_get_conidx()))
        {
            tws_ctrl_send_cmd(APP_TWS_CMD_OTA_IMAGE_BUFF, otaBuf, len);
        }
    #endif
    }
    else
#endif
    {
        tws_ctrl_send_cmd(APP_TWS_CMD_OTA_IMAGE_BUFF, otaBuf, len);
    }
}

void _packet_structure_convert(uint8_t *otaBuf, uint16_t *len)
{
    /// remove the length field in the packet to fit the legacy command parser
    if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
    {
        /// parse received data
        OTA_PACKET_T *packet = (OTA_PACKET_T *)otaBuf;

        /// get payload length of received packet
        uint16_t payloadLen = packet->length;

        /// remove the length field
        memmove((((uint8_t*)packet) + 1), ((uint8_t*)&packet->payload), payloadLen);

        /// update the received data length
        *len = *len - OTA_PACKET_LENGTH_FIELD_LEN;

        LOG_DBG(0,"received len:%d, data:", *len);
        LOG_DUMP("0x%02x ", otaBuf, (*len > 20 ? 20: *len));
    }
    else if (OTA_PACKET_STRUCTURE_LEGACY == ota_control_env.packetStructureType)
    {
        /// do nothing
    }
    else
    {
        /// sanity check for pacekt_structure
        ASSERT(0, "INVALID packet structure");
    }
}

void ota_data_check_image_crc_handler(bool ret)
{
    if (ret)
    {
        LOG_DBG(0,"Whole image verification pass.");
        ota_control_env.isPendingForReboot = true;

#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
        errOtaCode = ret;
        ota_tws_send_handle(OTA_RSP_RESULT, (uint8_t *)&ret, 1, APP_TWS_CMD_OTA_IMAGE_CRC_CMD);
#else
        ota_control_send_result_response(ret);
        ota_upgradeLog_destroy();
#endif

    }
    else
    {
        LOG_DBG(0,"Whole image verification failed.");
        Bes_exit_ota_state();
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
        errOtaCode = ret;
        ota_tws_send_handle(OTA_RSP_RESULT, (uint8_t *)&ret, 1, APP_TWS_CMD_OTA_IMAGE_CRC_CMD);
#else
        ota_control_send_result_response(ret);
        ota_upgradeLog_destroy();
        ota_control_reset_env(true);
#endif
    }
}

void ota_data_reception_done(void)
{
    LOG_DBG(0,"%s", __func__);

    if (BES_OTA_USER_FIRMWARE == ota_control_env.currentUser)
    {
        // flush the remaining data to flash
        if (0 != ota_control_env.offsetInDataBufferForBurning)
        {
            ota_control_flush_data_to_flash(ota_control_env.dataBufferForBurning,
                                            ota_control_env.offsetInDataBufferForBurning,
                                            ota_control_env.offsetInFlashToProgram);
        }

        bool Ret = ota_check_image_data_sanity_crc();
        if (Ret)
        {
            // update the magic code of the application image
            app_update_magic_number_of_app_image(NORMAL_BOOT);
        }
        else
        {
            LOG_DBG(0,"data sanity crc failed.");
            ota_data_check_image_crc_handler(Ret);
            return;
        }

        // check the crc32 of the image
        Ret = ota_control_check_image_crc();
        ota_data_check_image_crc_handler(Ret);
    }
    else
    {
        errOtaCode = 1;
        /// set pending for apply flag
        ota_control_env.isPendingForReboot = true;
        LOG_DBG(0,"isPendingForReboot=%d\n",ota_control_env.isPendingForReboot);
        uint8_t i = _get_user_index(ota_control_env.currentUser);
        if (BES_OTA_USER_INDEX_INVALID != i && ota_control_env.userInfo[i].reception_done)
        {
            ota_control_env.userInfo[i].reception_done();
        }
    }
}

static void _handle_received_data(uint8_t *otaBuf, bool isViaBle,uint16_t dataLenth)
{
    /// use the legacy manner parsing the received data on this layer
    OTA_LEGACY_PACKET_T *packet = (OTA_LEGACY_PACKET_T *)otaBuf;

    LOG_DBG(0,"[%s],case = 0x%x%s", __func__,
          packet->packetType,
          typeCode2Str(packet->packetType));

    switch (packet->packetType)
    {
        case OTA_DATA_PACKET:
        {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
            if (!ota_is_in_progress()
#if !defined(FREEMAN_OTA_ENABLED)
                || (OTA_BASIC_TWS_MASTER == ota_basic_get_tws_role() &&
                 !bts_tws_if_is_tws_link_connected())
#endif
                 )
#endif
            {
                ota_control_send_result_response(false);
                return;
            }

#ifdef COMBO_CUSBIN_IN_FLASH
            if (BES_OTA_USER_COMBOFIRMWARE == ota_control_env.currentUser)
            {
                _combo_bin_package_handler(otaBuf,isViaBle,dataLenth);
                return;
            }
#endif

            uint8_t* rawDataPtr = &otaBuf[1];
            uint32_t rawDataSize = dataLenth - 1;

            LOG_DBG(0,"Received image data size %d", rawDataSize);

            uint32_t leftDataSize = rawDataSize;
            uint32_t offsetInReceivedRawData = 0;
            do
            {
                uint32_t bytesToCopy;
                // copy to data buffer
                if ((ota_control_env.offsetInDataBufferForBurning + leftDataSize) >
                    OTA_DATA_BUFFER_SIZE_FOR_BURNING)
                {
                    bytesToCopy = OTA_DATA_BUFFER_SIZE_FOR_BURNING - ota_control_env.offsetInDataBufferForBurning;
                }
                else
                {
                    bytesToCopy = leftDataSize;
                }

                leftDataSize -= bytesToCopy;

                memcpy(&ota_control_env.dataBufferForBurning[ota_control_env.offsetInDataBufferForBurning],
                        &rawDataPtr[offsetInReceivedRawData], bytesToCopy);
                offsetInReceivedRawData += bytesToCopy;
                ota_control_env.offsetInDataBufferForBurning += bytesToCopy;
                LOG_DBG(0,"offsetInDataBufferForBurning is %d", ota_control_env.offsetInDataBufferForBurning);
                if (OTA_DATA_BUFFER_SIZE_FOR_BURNING <= ota_control_env.offsetInDataBufferForBurning)
                {
                    LOG_DBG(0,"Program the image to flash.");

                    #if (IMAGE_RECV_FLASH_CHECK == 1)
                    if((ota_control_env.offsetInFlashToProgram > ota_control_env.totalImageSize) ||
                        (ota_control_env.totalImageSize > MAX_IMAGE_SIZE) ||
                        (ota_control_env.offsetInFlashToProgram & (MIN_SEG_ALIGN - 1)))
                    {
                        LOG_DBG(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                        LOG_DBG(0," ota_control_env(.offsetInFlashToProgram >= .totalImageSize)");
                        LOG_DBG(0," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                        LOG_DBG(0," or .offsetInFlashToProgram isn't segment aligned");
                        LOG_DBG(0,".offsetInFlashToProgram:0x%x, .dstFlashOffsetForNewImage:0x%x, .totalImageSize:%d",
                              ota_control_env.offsetInFlashToProgram,
                              ota_control_env.dstFlashOffsetForNewImage,
                              ota_control_env.totalImageSize);

                        /// In order to reduce unnecessary erasures and retransmissions we don't imeediately destory
                        /// the log but reset ota, because a boundary check is performed before flashing and if there
                        ///  is really wrong we'll catch when an image CRC32 check finally.
                        // ota_upgradeLog_destroy();
                        ota_control_send_result_response(OTA_RESULT_ERR_FLASH_OFFSET);
                        return;
                    }
                    #endif

                    ota_control_flush_data_to_flash(ota_control_env.dataBufferForBurning,
                                                    OTA_DATA_BUFFER_SIZE_FOR_BURNING,
                                                    ota_control_env.offsetInFlashToProgram);
                    ota_control_env.offsetInFlashToProgram += OTA_DATA_BUFFER_SIZE_FOR_BURNING;
                    ota_control_env.offsetInDataBufferForBurning = 0;
                }
            } while (offsetInReceivedRawData < rawDataSize);

            ota_control_env.alreadyReceivedDataSizeOfImage += rawDataSize;
            LOG_DBG(0,"Image already received %d", ota_control_env.alreadyReceivedDataSizeOfImage);

            #if (IMAGE_RECV_FLASH_CHECK == 1)
            if((ota_control_env.alreadyReceivedDataSizeOfImage > ota_control_env.totalImageSize) ||
                (ota_control_env.totalImageSize > MAX_IMAGE_SIZE))
            {
                LOG_DBG(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                LOG_DBG(0," ota_control_env(.alreadyReceivedDataSizeOfImage > .totalImageSize)");
                LOG_DBG(0," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                LOG_DBG(0,".alreadyReceivedDataSizeOfImage:%d, .totalImageSize:%d",
                      ota_control_env.alreadyReceivedDataSizeOfImage,
                      ota_control_env.totalImageSize);

                /// In order to reduce unnecessary erasures and retransmissions we don't imeediately destory the log
                /// but reset ota, because a boundary check is performed before flashing and if there is really wrong
                /// we'll catch when an image CRC32 check finally.
                //ota_upgradeLog_destroy();
                ota_control_send_result_response(OTA_RESULT_ERR_RECV_SIZE);
                return;
            }
#endif

#if DATA_ACK_FOR_SPP_DATAPATH_ENABLED
            if (DATA_PATH_SPP == ota_control_env.dataPathType)
            {
                ota_control_send_data_ack_response();
            }
#endif
            break;
        }
        case OTA_COMMAND_SEGMENT_VERIFY:
        {
            #define MAX_SET_VERIFY_RETRY    3
            static uint32_t seg_verify_retry = MAX_SET_VERIFY_RETRY;

#if (IMAGE_RECV_FLASH_CHECK == 1)
            if((ota_control_env.offsetInFlashToProgram > ota_control_env.totalImageSize) ||
                (ota_control_env.totalImageSize > MAX_IMAGE_SIZE) ||
                (ota_control_env.offsetInFlashToProgram & (MIN_SEG_ALIGN - 1)))
            {
                LOG_DBG(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                LOG_DBG(0," ota_control_env(.offsetInFlashToProgram - .dstFlashOffsetForNewImage >= .totalImageSize)");
                LOG_DBG(0," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                LOG_DBG(0," or .offsetInFlashToProgram isn't segment aligned");
                LOG_DBG(0,".offsetInFlashToProgram:0x%x, .dstFlashOffsetForNewImage:0x%x, .totalImageSize:%d",
                      ota_control_env.offsetInFlashToProgram,
                      ota_control_env.dstFlashOffsetForNewImage,
                      ota_control_env.totalImageSize);

                /// In order to reduce unnecessary erasures and retransmissions we don't imeediately destory the log
                /// but reset ota, because a boundary check is performed before flashing and if there is really wrong
                /// we'll catch when an image CRC32 check finally.
                //ota_upgradeLog_destroy();
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                errOtaCode = OTA_RESULT_ERR_FLASH_OFFSET;
                ota_tws_send_handle(OTA_RSP_SEGMENT_VERIFY, (uint8_t *)&errOtaCode, 1, APP_TWS_CMD_OTA_SEGMENT_CRC_CMD);
#else
                ota_control_send_result_response(OTA_RESULT_ERR_FLASH_OFFSET);
#endif
                return;
            }
#endif

            ota_control_flush_data_to_flash(ota_control_env.dataBufferForBurning,
                                            ota_control_env.offsetInDataBufferForBurning,
                                            ota_control_env.offsetInFlashToProgram);
            ota_control_env.offsetInFlashToProgram += ota_control_env.offsetInDataBufferForBurning;
            ota_control_env.offsetInDataBufferForBurning = 0;
            ota_control_env.crc32OfSegment = 0;
            uint32_t lengthToDoCrcCheck = ota_control_env.alreadyReceivedDataSizeOfImage -
                                          ota_control_env.offsetOfImageOfCurrentSegment;
            uint32_t startFlashAddr = ota_control_env.dstFlashOffsetForNewImage +
                                      ota_control_env.offsetOfImageOfCurrentSegment;

            ota_control_env.crc32OfSegment = 0;
#ifdef COMBO_CUSBIN_IN_FLASH
            if(BES_OTA_USER_COMBOFIRMWARE == ota_control_env.currentUser)
            {
                _combo_bin_calc_crc32();
            }
            else
#endif
            {
                _calcute_segment_crc32(0);
            }

            LOG_DBG(0,"CRC32 of the segement:0x%x, received num:0x%x",
                  ota_control_env.crc32OfSegment,
                  packet->payload.cmdSegmentVerify.crc32OfSegment);
            if ((BES_OTA_START_MAGIC_CODE == packet->payload.cmdSegmentVerify.magicCode) &&
                (packet->payload.cmdSegmentVerify.crc32OfSegment == ota_control_env.crc32OfSegment))
            {
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                uint8_t ota_segment_crc = 1;
                errOtaCode = 1;
                ota_tws_send_handle(OTA_RSP_SEGMENT_VERIFY, (uint8_t *)&ota_segment_crc, 1, APP_TWS_CMD_OTA_SEGMENT_CRC_CMD);
#else
                ota_control_send_segment_verification_response(true);
#endif
                ota_status_change(true);

                ota_upgradeSize_log();
                seg_verify_retry = MAX_SET_VERIFY_RETRY;

                // backup of the information in case the verification of current segment failed
                ota_control_env.offsetInFlashOfCurrentSegment = ota_control_env.offsetInFlashToProgram;
                ota_control_env.offsetOfImageOfCurrentSegment = ota_control_env.alreadyReceivedDataSizeOfImage;
            }
            else
            {
                if(--seg_verify_retry == 0)
                {
                    seg_verify_retry = MAX_SET_VERIFY_RETRY;

                    LOG_DBG(0,"ERROR: segment verification retry too much!");
                    ota_upgradeLog_destroy();  // Yes, destory it and retransmit the entire image.
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                    errOtaCode = OTA_RESULT_ERR_SEG_VERIFY;
                    ota_tws_send_handle(OTA_RSP_SEGMENT_VERIFY, (uint8_t *)&errOtaCode, 1, APP_TWS_CMD_OTA_SEGMENT_CRC_CMD);
#else
                    ota_control_send_result_response(OTA_RESULT_ERR_SEG_VERIFY);
#endif
                    return;
                }

                erase_segment(startFlashAddr, lengthToDoCrcCheck);

                // restore the offset
                ota_control_env.offsetInFlashToProgram = ota_control_env.offsetInFlashOfCurrentSegment;
                ota_control_env.alreadyReceivedDataSizeOfImage = ota_control_env.offsetOfImageOfCurrentSegment;
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                uint8_t ota_segment_crc = 0;
                ota_tws_send_handle(OTA_RSP_SEGMENT_VERIFY, (uint8_t *)&ota_segment_crc, 1, APP_TWS_CMD_OTA_SEGMENT_CRC_CMD);
#else
                ota_control_send_segment_verification_response(false);
#endif
            }

            // reset the CRC32 value of the segment
            ota_control_env.crc32OfSegment = 0;

            // reset the data buffer
            LOG_DBG(0,"total size is %d already received %d",
                  ota_control_env.totalImageSize,
                  ota_control_env.alreadyReceivedDataSizeOfImage);

            break;
        }
        case OTA_COMMAND_START:
        {
            ibrt_ota_cmd_type = 0;
            if (BES_OTA_START_MAGIC_CODE == packet->payload.cmdOtaStart.magicCode)
            {
                LOG_DBG(0,"Receive command start request:");
                ota_control_reset_env(false);

                ota_control_env.totalImageSize = packet->payload.cmdOtaStart.imageSize;
                ota_control_env.crc32OfImage = packet->payload.cmdOtaStart.crc32OfImage;
                ota_status_change(true);

                ota_control_env.AlreadyReceivedConfigurationLength = 0;

                LOG_DBG(0,"Image size is 0x%x, crc32 of image is 0x%x",
                      ota_control_env.totalImageSize,
                      ota_control_env.crc32OfImage);

                ota_update_start_message();

#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                ota_tws_send_handle(OTA_RSP_START, (uint8_t *)&isViaBle, 1, APP_TWS_CMD_OTA_START_OTA_CMD);
#else
                ota_control_send_start_response(isViaBle);
#endif

                ota_start();
            }
            break;
        }
        case OTA_COMMAND_RESUME_VERIFY:
        {
            /// init flash offset to write data
            _init_flash_offset();

            if (BES_OTA_START_MAGIC_CODE == packet->payload.cmdResumeBreakpoint.magicCode)
            {
                uint32_t breakPoint;
                uint8_t *randomCode = NULL;

                if (ota_control_env.dataBufferForBurning == NULL) {
                    LOG_DBG(0,"%s:randomCode buffer is NULL,reset buffer here!", __func__);

                    ota_control_env.dataBufferForBurning = ota_voicepath_get_common_ota_databuf();
                }

                randomCode = ota_control_env.dataBufferForBurning;
                memset(randomCode, 0, sizeof(otaUpgradeLog.randomCode));

                LOG_DBG(0,"Receive command resuming verification:");
                if (packet->payload.cmdResumeBreakpoint.crc32 !=
                    crc32_c(0, packet->payload.cmdResumeBreakpoint.randomCode,
                          sizeof(packet->payload.cmdResumeBreakpoint.randomCode) +
                              sizeof(packet->payload.cmdResumeBreakpoint.segmentSize)))
                {
                    LOG_DBG(0,"Received crc32 0x%x, cal 0x%x, segSize %d",
                          packet->payload.cmdResumeBreakpoint.crc32,
                          (uint32_t)crc32_c(0, packet->payload.cmdResumeBreakpoint.randomCode,
                                            sizeof(packet->payload.cmdResumeBreakpoint.randomCode) +
                                                sizeof(packet->payload.cmdResumeBreakpoint.segmentSize)),
                          (uint32_t)packet->payload.cmdResumeBreakpoint.segmentSize);
                    breakPoint = -1;
                    LOG_DBG(0,"Resuming verification crc32 check fail.");
                    goto resume_response;
                }

                LOG_DBG(0,"Resuming verification crc32 check pass.");

                LOG_DBG(0,"Receive segment size 0x%x.", packet->payload.cmdResumeBreakpoint.segmentSize);

                LOG_DBG(0,"Receive random code:");
                LOG_DUMP("%02x ", packet->payload.cmdResumeBreakpoint.randomCode, sizeof(otaUpgradeLog.randomCode));

                LOG_DBG(0,"Device's random code:");
                LOG_DUMP("%02x ", otaUpgradeLog.randomCode, sizeof(otaUpgradeLog.randomCode));

                breakPoint = get_upgradeSize_log();

#ifdef COMBO_CUSBIN_IN_FLASH
                breakPoint = ota_bin_breakpoint_update(breakPoint);
#endif
                if(breakPoint & (MIN_SEG_ALIGN - 1))  // Minimum segment alignment.
                {
                    LOG_DBG(0,"Breakpoint:0x%x isn't minimum segment alignment!", breakPoint);
                    ota_upgradeLog_destroy();  // Error in log, we'd better try to retransmit the entire image.
                    #if 1
                    breakPoint = get_upgradeSize_log();
                    #else
                    ota_control_send_result_response(OTA_RESULT_ERR_BREAKPOINT);
                    return;
                    #endif
                }

                if (breakPoint)
                {
                    if (!memcmp(otaUpgradeLog.randomCode,
                                packet->payload.cmdResumeBreakpoint.randomCode,
                                sizeof(otaUpgradeLog.randomCode)))
                    {
                        ota_control_reset_env(false);
                        ota_status_change(true);
                        ota_get_start_message();
                        LOG_DBG(0,"OTA can resume. Resuming from the breakpoint at: 0x%x.", breakPoint);
                    }
                    else
                    {
                        LOG_DBG(0,"OTA can't resume because the randomCode is inconsistent. [breakPoint: 0x%x]", breakPoint);

                        breakPoint = ota_control_env.breakPoint = ota_control_env.resume_at_breakpoint = 0;
                    }
                }
                if (breakPoint == 0)
                {
                    // not in tws mode or is slave
                    if (_tws_is_slave())
                    {
                        LOG_DBG(0,"OTA resume none. Generate new random code for the new transmisson now. [breakPoint: 0x%x]", breakPoint);
                        for(uint32_t i = 0; i < sizeof(otaUpgradeLog.randomCode); i++)
                        {
                            set_rand_seed(hal_sys_timer_get());
                            randomCode[i] = get_rand();
                            DelayMs(1);
                        }

                        ota_randomCode_log(randomCode);

                        LOG_DBG(0,"New random code:");
                        LOG_DUMP("%02x ", randomCode, sizeof(otaUpgradeLog.randomCode));
                    }
                }

            resume_response:
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                if(breakPoint == 0)
                {
                    tws_breakPoint_confirm(breakPoint, randomCode);
                }
                else
                {
                    tws_breakPoint_confirm(breakPoint, packet->payload.cmdResumeBreakpoint.randomCode);
                }
#else
                ota_control_send_resume_response(breakPoint, randomCode);
#endif
            }
            break;
        }
        case OTA_COMMAND_CONFIG_OTA:
        {
            OTA_FLOW_CONFIGURATION_T* ptConfig = (OTA_FLOW_CONFIGURATION_T *)&(ota_control_env.configuration);
            memcpy((uint8_t *)ptConfig + ota_control_env.AlreadyReceivedConfigurationLength,
                &(otaBuf[1]), dataLenth - 1);

            /// enter OTA state to optimize the performance
            Bes_enter_ota_state();

            ota_control_env.AlreadyReceivedConfigurationLength += (dataLenth - 1);
            if ((ptConfig->lengthOfFollowingData + 4) <= ota_control_env.AlreadyReceivedConfigurationLength)
            {
                uint32_t localCrc = crc32_c(0, (uint8_t *)ptConfig, sizeof(OTA_FLOW_CONFIGURATION_T) - sizeof(uint32_t));

                LOG_DBG(0,"lengthOfFollowingData 0x%x", ptConfig->lengthOfFollowingData);
                LOG_DBG(0,"startLocationToWriteImage 0x%x", ptConfig->startLocationToWriteImage);
                LOG_DBG(0,"isToClearUserData %d", ptConfig->isToClearUserData);
                LOG_DBG(0,"isToRenameBT %d", ptConfig->isToRenameBT);
                LOG_DBG(0,"isToRenameBLE %d", ptConfig->isToRenameBLE);
                LOG_DBG(0,"isToUpdateBTAddr %d", ptConfig->isToUpdateBTAddr);
                LOG_DBG(0,"isToUpdateBLEAddr %d", ptConfig->isToUpdateBLEAddr);
                LOG_DBG(0,"New BT name:");
                LOG_DUMP("0x%02x ", ptConfig->newBTName, BES_OTA_NAME_LENGTH);
                LOG_DBG(0,"New BLE name:");
                LOG_DUMP("0x%02x ", ptConfig->newBLEName, BES_OTA_NAME_LENGTH);
                LOG_DBG(0,"New BT addr:");
                LOG_DUMP("0x%02x ", ptConfig->newBTAddr, BD_ADDR_LEN);
                LOG_DBG(0,"New BLE addr:");
                LOG_DUMP("0x%02x ", ptConfig->newBLEAddr, BD_ADDR_LEN);
                LOG_DBG(0,"crcOfConfiguration:0x%x", ptConfig->crcOfConfiguration);
                LOG_DBG(0,"local calculated crc:0x%x", localCrc);

                if(ota_control_env.configuration.startLocationToWriteImage != ota_control_env.offsetInFlashToProgram)
                {
                    LOG_DBG(0,"Wrong Start Location. Check OTA Flash Offset of Update Image!");
                    // ota_control_send_result_response(OTA_RESULT_ERR_IMAGE_SIZE);
                    // ota_control_reset_env();
                    // return;
                }

                // check CRC
                if (ptConfig->crcOfConfiguration == localCrc)
                {
                    if(ota_control_env.totalImageSize > MAX_IMAGE_SIZE)
                    {
                        LOG_DBG(0,"ImageSize 0x%x greater than 0x%x! Terminate the upgrade.",
                              ota_control_env.totalImageSize, MAX_IMAGE_SIZE);
                        // ota_control_send_result_response(OTA_RESULT_ERR_IMAGE_SIZE);
                        // uint8_t err_image_size = OTA_RESULT_ERR_IMAGE_SIZE;
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                        errOtaCode = OTA_RESULT_ERR_IMAGE_SIZE;
                        ota_tws_send_handle(OTA_RSP_CONFIG, (uint8_t *)&errOtaCode, 1, APP_TWS_CMD_OTA_OTA_CONFIG_CMD);
#else
                        ota_control_send_result_response(OTA_RESULT_ERR_IMAGE_SIZE);
#endif
                        return;
                    }

                    if(ota_control_env.breakPoint > ota_control_env.totalImageSize)
                    {
                        ota_upgradeLog_destroy(); // Error in log, we'd better try to retransmit the entire image.
                        // ota_control_send_result_response(OTA_RESULT_ERR_BREAKPOINT);
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                        errOtaCode = OTA_RESULT_ERR_BREAKPOINT;
                        ota_tws_send_handle(OTA_RSP_CONFIG, (uint8_t *)&errOtaCode, 1, APP_TWS_CMD_OTA_OTA_CONFIG_CMD);
#else
                        ota_control_send_result_response(OTA_RESULT_ERR_BREAKPOINT);
#endif
                        return;
                    }

                    if(ota_control_env.resume_at_breakpoint == true)
                    {
                        ota_control_env.alreadyReceivedDataSizeOfImage = ota_control_env.breakPoint;
                        ota_control_env.offsetOfImageOfCurrentSegment = ota_control_env.alreadyReceivedDataSizeOfImage;
                        ota_control_env.offsetInFlashOfCurrentSegment = ota_control_env.offsetOfImageOfCurrentSegment;
                        ota_control_env.offsetInFlashToProgram = ota_control_env.offsetInFlashOfCurrentSegment;
                    }

                    LOG_DBG(0,"OTA config pass.");
                    LOG_DBG(0,"Start writing the received image to flash offset 0x%x", ota_control_env.offsetInFlashToProgram);

#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                    errOtaCode = 1;
                    bool ota_config = 1;
                    ota_tws_send_handle(OTA_RSP_CONFIG, (uint8_t *)&ota_config, 1, APP_TWS_CMD_OTA_OTA_CONFIG_CMD);
#else
                    ota_control_send_configuration_response(true);
#endif
                }
                else
                {
                    LOG_DBG(0,"OTA config failed.");

                    /// inform APP OTA configure failed, APP should abort the OTA progress immediately
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                    bool ota_config = 0;
                    ota_tws_send_handle(OTA_RSP_CONFIG, (uint8_t *)&ota_config, 1, APP_TWS_CMD_OTA_OTA_CONFIG_CMD);
#else
                    ota_control_send_configuration_response(false);
#endif
                }
            }
            break;
        }
        case OTA_COMMAND_GET_OTA_RESULT:
        {
            // check whether all image data have been received
            if (ota_control_env.alreadyReceivedDataSizeOfImage == ota_control_env.totalImageSize)
            {
                ota_data_reception_done();
            }
            else
            {
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                bool whole_image_crc = 0;
                ota_tws_send_handle(OTA_RSP_RESULT, (uint8_t *)&whole_image_crc, 1, APP_TWS_CMD_OTA_IMAGE_CRC_CMD);
#else
                ota_control_send_result_response(false);
#endif
            }
            break;
        }
        case OTA_READ_FLASH_CONTENT:
        {
            ota_control_sending_flash_content((OTA_READ_FLASH_CONTENT_REQ_T*)otaBuf);
            break;
        }
        case OTA_COMMAND_GET_VERSION:
        {
            hal_norflash_disable_protection(HAL_FLASH_ID_0);

            if (BES_OTA_START_MAGIC_CODE == packet->payload.cmdGetVision.magicCode)
            {
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                uint8_t fw_rev[4];
                system_get_info(&fw_rev[0], &fw_rev[1], &fw_rev[2], &fw_rev[3]);
                ota_tws_send_handle(OTA_RSP_VERSION, fw_rev, ARRAY_SIZE(fw_rev), IBRT_OTA_TWS_GET_VERSION_CMD);
#else
                ota_control_send_version_rsp();
#endif
            }
            else
            {
                LOG_DBG(0,"invalid magic code:0x%08x", packet->payload.cmdGetVision.magicCode);
            }
            break;
        }
        case OTA_COMMAND_SIDE_SELECTION:
        {
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
            uint8_t selectSide[2] = {0x91, 0x01};
            ota_tws_send_handle(OTA_RSP_SIDE_SELECTION, selectSide, ARRAY_SIZE(selectSide), APP_TWS_CMD_OTA_SELECT_SIDE_CMD);
#else
            ota_control_side_selection_rsp(true);
#endif
            break;
        }
        case OTA_COMMAND_IMAGE_APPLY:
        {
            LOG_DBG(0,"OTA_COMMAND_IMAGE_APPLY magicCode=0x%x,isPendingForReboot=%d\n",packet->payload.cmdApply.magicCode,ota_control_env.isPendingForReboot);
            if (BES_OTA_START_MAGIC_CODE == packet->payload.cmdApply.magicCode && ota_control_env.isPendingForReboot)
            {
                ota.permissionToApply = 1;
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                bool overWrite = 1;
                errOtaCode = 1;
                ota_tws_send_handle(OTA_RSP_IMAGE_APPLY, (uint8_t *)&overWrite, 1, APP_TWS_CMD_OTA_IMAGE_OVERWRITE_CMD);
                if (_tws_is_slave())
                {
                    ota_apply();
                }
#else
                ota_apply();
                ota_control_image_apply_rsp(true);
                //Bes_exit_ota_state();
#endif
            }
            else
            {
                ota.permissionToApply = 0;
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
                bool overWrite = 0;
                ota_tws_send_handle(OTA_RSP_IMAGE_APPLY, (uint8_t *)&overWrite, 1, APP_TWS_CMD_OTA_IMAGE_OVERWRITE_CMD);
#else
                ota_control_image_apply_rsp(false);
                Bes_exit_ota_state();
#endif
            }
            break;
        }

#ifdef BT_SVC_MODULE_TWS_ENABLED
        case OTA_RSP_START_ROLE_SWITCH:
        {
            uint8_t ota_connected = ota_control_get_datapath_type();
            LOG_DBG(0,"%s ota_connected %d", __func__, ota_connected);

#ifdef __IAG_BLE_INCLUDE__
            if ((ota_connected == DATA_PATH_BLE) && _tws_is_master())
            {
            #if (BLE_APP_OTA)
                uint16_t ble_Conhandle = 0;
                ble_Conhandle = ota_ble_get_conidx();
                bt_drv_reg_op_ble_sup_timeout_set(ble_Conhandle, 15); //fix ble disconnection takes long time:connSupervisionTime=150ms
            #endif

                // disconnect ble connection if existing
                bes_ble_gap_disconnect_all();
                ota_control_set_datapath_type(0);
            }
#endif
            break;
        }
#endif /// #ifdef IBRT

        /*****************************************************************************/
        //                      OTA protocol version: 0.0.0.1                        //
        /*****************************************************************************/
        case OTA_CMD_GET_OTA_VERSION:
#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
            /// update local error code to no_error
            errOtaCode = 1;

            /// TWS sync command from phone
            ota_tws_send_handle(OTA_RSP_GET_OTA_VERSION,
                                otaVersion,
                                ARRAY_SIZE(otaVersion),
                                APP_TWS_CMD_OTA_GET_OTA_VERSION_CMD);
#else
            _send_ota_version_rsp(otaVersion, ARRAY_SIZE(otaVersion));
#endif
            break;
        case OTA_CMD_SET_USER:
            /// update OTA user
            _update_user(packet->payload.cmdSetUser.user);

#if defined(BT_SVC_MODULE_TWS_ENABLED) && !defined(FREEMAN_OTA_ENABLED)
            /// update local error code to no_error
            errOtaCode = 1;

            /// TWS sync command from phone
            ota_tws_send_handle(OTA_RSP_SET_USER,
                                &(packet->payload.cmdSetUser.user),
                                sizeof(packet->payload.cmdSetUser.user),
                                APP_TWS_CMD_OTA_SET_USER_CMD);
#else
            _send_set_user_response(true);
#endif
            break;
        /*****************************************************************************/
        //                      OTA protocol version: 0.0.0.1                        //
        /*****************************************************************************/
        default:
            break;
    }
}

void ota_control_handle_received_data(uint8_t *otaBuf, bool isViaBle, uint16_t len)
{
    uint16_t length = len;
    LOG_DBG(0,"[%s]type:0x%x, len:%d", __func__, otaBuf[0], length);

    static uint8_t stop_receive = 0;
    if(OTA_COMMAND_IMAGE_APPLY == otaBuf[0])
    {
        LOG_DBG(0,"stop_receive = 1\n");
        stop_receive = 1;
    }
    else if(stop_receive == 1)
    {
        LOG_DBG(0,"stop_receive = 0\n");
        stop_receive = 0;
        return;
    }

    /// get role for OTA progress
    _tws_get_role();

    // not tws mode or is slave
    if (_tws_is_slave())
    {
        /// NOTE: if APP support OTA_CMD_GET_OTA_VERSION, then it must use TLV packet structure
        if (OTA_CMD_GET_OTA_VERSION == otaBuf[0])
        {
            ota_control_env.packetStructureType = OTA_PACKET_STRUCTURE_TLV;
            LOG_DBG(0,"OTA packet type update to tlv");
        }
    }
    else if (_tws_is_master())
    {
#ifdef __IAG_BLE_INCLUDE__
        /// relay receviced cmd/data to peer
        if (isViaBle)
        {
            _relay_ota_data(otaBuf, len);
        }
#endif
    }

    /// convert packet type into legacy manner
    if (OTA_CMD_GET_OTA_VERSION == otaBuf[0] ||
        ota_control_env.packetStructureType == OTA_PACKET_STRUCTURE_TLV)
    {
        //_packet_structure_convert(otaBuf, &length);
    }

    /// handle the received cmd/data locally
    _handle_received_data(otaBuf, isViaBle, length);

}

#else

static void Bes_enter_ota_state(void)
{
    if (isInBesOtaState)
    {
        return;
    }

    // 1. switch to the highest freq
    app_sysfreq_req(APP_SYSFREQ_USER_OTA, APP_SYSFREQ_208M);

    // 2. exit bt sniff mode
    bes_bt_me_set_stay_active_mode(true, BT_ACTIVE_MODE_KEEP_USER_OTA, UPDATE_ACTIVE_MODE_FOR_ALL_LINKS);

    isInBesOtaState = true;
}

void Bes_exit_ota_state(void)
{
    if (!isInBesOtaState)
    {
        return;
    }

    app_sysfreq_req(APP_SYSFREQ_USER_OTA, APP_SYSFREQ_32K);

    bes_bt_me_set_stay_active_mode(false, BT_ACTIVE_MODE_KEEP_USER_OTA, UPDATE_ACTIVE_MODE_FOR_ALL_LINKS);

    isInBesOtaState = false;
}

/**
 * @brief Reset the environment of the OTA handling
 *
 */
void ota_control_reset_env(void)
{

    ota_control_env.configuration.startLocationToWriteImage = new_image_copy_flash_offset;
    ota_control_env.offsetInFlashToProgram = new_image_copy_flash_offset;

    ota_control_env.offsetInFlashOfCurrentSegment = ota_control_env.offsetInFlashToProgram;

    ota_control_env.configuration.isToClearUserData = true;
    ota_control_env.configuration.isToRenameBLE = false;
    ota_control_env.configuration.isToRenameBT = false;
    ota_control_env.configuration.isToUpdateBLEAddr = false;
    ota_control_env.configuration.isToUpdateBTAddr = false;
    ota_control_env.configuration.lengthOfFollowingData = 0;
    ota_control_env.AlreadyReceivedConfigurationLength = 0;
    ota_control_env.flasehOffsetOfUserDataPool = user_data_nv_flash_offset;
    ota_control_env.flasehOffsetOfFactoryDataPool = user_data_nv_flash_offset + FLASH_SECTOR_SIZE_IN_BYTES;
    ota_control_env.crc32OfSegment = 0;
    ota_control_env.crc32OfImage = 0;
    ota_control_env.offsetInDataBufferForBurning = 0;
    ota_control_env.alreadyReceivedDataSizeOfImage = 0;
    ota_control_env.offsetOfImageOfCurrentSegment = 0;
    ota_status_change(false);
    ota_control_env.isPendingForReboot = false;

    ota_control_env.leftSizeOfFlashContentToRead = 0;

    if(ota_control_env.resume_at_breakpoint == false)
    {
        ota_control_env.breakPoint = 0;
        ota_control_env.i_log = -1;
    }

#ifndef __IAG_BLE_INCLUDE__
    ota_control_env.dataBufferForBurning = ota_voicepath_get_common_ota_databuf();
#endif
}

static void _tws_get_role(void)
{
    ibrt_tws_mode = bts_core_get_ui_role();
    LOG_DBG(0,"Role is update to %d", ibrt_tws_mode);
}

// not tws mode or is master
static bool _tws_is_master(void)
{
    return (BT_IBRT_MASTER == ibrt_tws_mode);
}

// not tws mode or is slave
static bool _tws_is_slave(void)
{
    return (BT_IBRT_SLAVE == ibrt_tws_mode);
}

static void ota_control_send_start_response(bool isViaBle)
{
    if (isViaBle)
    {
        ota_control_env.dataPacketSize = BES_OTA_BLE_DATA_PACKET_MAX_SIZE;
    }
    else
    {
        ota_control_env.dataPacketSize = BES_OTA_BT_DATA_PACKET_MAX_SIZE;
    }
    OTA_START_RSP_T tRsp =
        {OTA_RSP_START, BES_OTA_START_MAGIC_CODE, OTA_SW_VERSION, OTA_HW_VERSION,
        ota_control_env.dataPacketSize};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

static void ota_control_send_configuration_response(bool isDone)
{
    OTA_RSP_CONFIG_T tRsp = {OTA_RSP_CONFIG, isDone};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

#if DATA_ACK_FOR_SPP_DATAPATH_ENABLED
static void ota_control_send_data_ack_response(void)
{
    uint8_t packeType = OTA_DATA_ACK;
    ota_control_env.transmitHander(&packeType, sizeof(packeType));
}
#endif

static void ota_control_send_version_rsp(void)
{
    uint8_t deviceType;
    OTA_RSP_VERSION_T tRsp =
    {OTA_RSP_VERSION, BES_OTA_START_MAGIC_CODE, };

    uint8_t fw_rev[4];
    system_get_info(&fw_rev[0], &fw_rev[1], &fw_rev[2], &fw_rev[3]);
    deviceType = 0x00;
    for(int i=0; i<HW_VERSION_LENTH; i++)
    {
        tRsp.leftVersion[i] = fw_rev[i];
        tRsp.rightVersion[i] = 0;
    }
    tRsp.deviceType = deviceType;
    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

void ota_control_side_selection_rsp(uint8_t success)
{
    OTA_RSP_SELECTION_T tRsp =
        {OTA_RSP_SIDE_SELECTION, success};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

void ota_control_image_apply_rsp(uint8_t success)
{
    OTA_RSP_APPLY_T tRsp =
        {OTA_RSP_IMAGE_APPLY, success};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

/**
 * @brief Send the response to segement verification request
 *
 * @param isPass    false if failed and central will retransmit the former segment.
 *
 */
static void ota_control_send_segment_verification_response(bool isPass)
{
    LOG_DBG(1,"Segment of image's verification pass status is %d (1:pass 0:failed)", isPass);
    OTA_RSP_SEGMENT_VERIFY_T tRsp =
        {OTA_RSP_SEGMENT_VERIFY, isPass};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

/**
 * @brief Send the response to inform central that the OTA has been successful or not
 *
 */
static void ota_control_send_result_response(uint8_t isSuccessful)
{
    OTA_RSP_OTA_RESULT_T tRsp =
        {OTA_RSP_RESULT, isSuccessful};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

void ota_control_send_resume_response(uint32_t breakPoint, uint8_t randomCode[])
{
    OTA_RSP_RESUME_VERIFY_T tRsp =
        {OTA_RSP_RESUME_VERIFY, breakPoint,};
    for(uint32_t i = 0; i < sizeof(otaUpgradeLog.randomCode); i++)
        tRsp.randomCode[i] = randomCode[i];
    tRsp.crc32 = crc32_c(0, (uint8_t*)&tRsp.breakPoint, sizeof(tRsp.breakPoint) + sizeof(tRsp.randomCode));

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

uint8_t* ibrt_tws_ota_breakPoint_resume(uint32_t breakPoint, uint8_t randomCode[])
{
    OTA_RSP_RESUME_VERIFY_T tRsp =
        {OTA_RSP_RESUME_VERIFY, breakPoint,};
    for(uint32_t i = 0; i < sizeof(otaUpgradeLog.randomCode); i++)
        tRsp.randomCode[i] = randomCode[i];
    tRsp.crc32 = crc32_c(0, (uint8_t*)&tRsp.breakPoint, sizeof(tRsp.breakPoint) + sizeof(tRsp.randomCode));
    static uint8_t* ibrt_tRsp = NULL;
    ibrt_tRsp = ((uint8_t *)&tRsp);
    return ibrt_tRsp;
}

void tws_breakPoint_confirm(uint32_t breakPoint, uint8_t randomCode[])
{
    if(_tws_is_master())
    {
        ibrt_ota_cmd_type = OTA_RSP_RESUME_VERIFY;
        twsBreakPoint = breakPoint;
    }
    else if(_tws_is_slave())
    {
        uint8_t* ibrt_slave_randomCode = ibrt_tws_ota_breakPoint_resume(breakPoint, randomCode);
        tws_ctrl_send_cmd(APP_TWS_CMD_OTA_BP_CHECK_CMD, ibrt_slave_randomCode, sizeof(OTA_RSP_RESUME_VERIFY_T));
    }
}

void ota_bes_handle_received_data(uint8_t *otaBuf, bool isViaBle,uint16_t dataLenth)
{
    uint8_t typeCode = otaBuf[0];
    LOG_DBG(3,"[%s],case = 0x%x%s",__func__, typeCode, typeCode2Str(typeCode));
    switch (typeCode)
    {
        case OTA_DATA_PACKET:
        {
            if (!ota_is_in_progress())
            {
                ota_control_send_result_response(false);
                return;
            }

            uint8_t* rawDataPtr = &otaBuf[1];

            uint32_t rawDataSize = dataLenth - 1;
            LOG_DBG(1,"Received image data size %d", rawDataSize);
            uint32_t leftDataSize = rawDataSize;
            uint32_t offsetInReceivedRawData = 0;
            do
            {
                uint32_t bytesToCopy;
                // copy to data buffer
                if ((ota_control_env.offsetInDataBufferForBurning + leftDataSize) >
                    OTA_DATA_BUFFER_SIZE_FOR_BURNING)
                {
                    bytesToCopy = OTA_DATA_BUFFER_SIZE_FOR_BURNING - ota_control_env.offsetInDataBufferForBurning;
                }
                else
                {
                    bytesToCopy = leftDataSize;
                }

                leftDataSize -= bytesToCopy;

                memcpy(&ota_control_env.dataBufferForBurning[ota_control_env.offsetInDataBufferForBurning],
                        &rawDataPtr[offsetInReceivedRawData], bytesToCopy);
                offsetInReceivedRawData += bytesToCopy;
                ota_control_env.offsetInDataBufferForBurning += bytesToCopy;
                LOG_DBG(1,"offsetInDataBufferForBurning is %d", ota_control_env.offsetInDataBufferForBurning);
                if (OTA_DATA_BUFFER_SIZE_FOR_BURNING <= ota_control_env.offsetInDataBufferForBurning)
                {
                    LOG_DBG(0,"Program the image to flash.");

                    #if (IMAGE_RECV_FLASH_CHECK == 1)
                    if((ota_control_env.offsetInFlashToProgram - ota_control_env.dstFlashOffsetForNewImage > ota_control_env.totalImageSize) ||
                        (ota_control_env.totalImageSize > MAX_IMAGE_SIZE) ||
                        (ota_control_env.offsetInFlashToProgram & (MIN_SEG_ALIGN - 1)))
                    {
                        LOG_DBG(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                        LOG_DBG(0," ota_control_env(.offsetInFlashToProgram - .dstFlashOffsetForNewImage >= .totalImageSize)");
                        LOG_DBG(1," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                        LOG_DBG(0," or .offsetInFlashToProgram isn't segment aligned");
                        LOG_DBG(3,".offsetInFlashToProgram:0x%x  .dstFlashOffsetForNewImage:0x%x  .totalImageSize:%d", ota_control_env.offsetInFlashToProgram, ota_control_env.dstFlashOffsetForNewImage, ota_control_env.totalImageSize);
                        // ota_upgradeLog_destroy();  // In order to reduce unnecessary erasures and retransmissions we don't imeediately destory the log but reset ota, because a boundary check is performed before flashing and if there is really wrong we'll catch when an image CRC32 check finally.
                        ota_control_send_result_response(OTA_RESULT_ERR_FLASH_OFFSET);
                        return;
                    }
                    #endif

                    ota_control_flush_data_to_flash(ota_control_env.dataBufferForBurning, OTA_DATA_BUFFER_SIZE_FOR_BURNING,
                        ota_control_env.offsetInFlashToProgram);
                    ota_control_env.offsetInFlashToProgram += OTA_DATA_BUFFER_SIZE_FOR_BURNING;
                    ota_control_env.offsetInDataBufferForBurning = 0;
                }
            } while (offsetInReceivedRawData < rawDataSize);

            ota_control_env.alreadyReceivedDataSizeOfImage += rawDataSize;
            LOG_DBG(1,"Image already received %d", ota_control_env.alreadyReceivedDataSizeOfImage);

            #if (IMAGE_RECV_FLASH_CHECK == 1)
            if((ota_control_env.alreadyReceivedDataSizeOfImage > ota_control_env.totalImageSize) ||
                (ota_control_env.totalImageSize > MAX_IMAGE_SIZE))
            {
                LOG_DBG(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                LOG_DBG(0," ota_control_env(.alreadyReceivedDataSizeOfImage > .totalImageSize)");
                LOG_DBG(1," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                LOG_DBG(2,".alreadyReceivedDataSizeOfImage:%d  .totalImageSize:%d", ota_control_env.alreadyReceivedDataSizeOfImage, ota_control_env.totalImageSize);
                //ota_upgradeLog_destroy();  // In order to reduce unnecessary erasures and retransmissions we don't imeediately destory the log but reset ota, because a boundary check is performed before flashing and if there is really wrong we'll catch when an image CRC32 check finally.
                ota_control_send_result_response(OTA_RESULT_ERR_RECV_SIZE);
                return;
            }
            #endif

#if DATA_ACK_FOR_SPP_DATAPATH_ENABLED
            if (DATA_PATH_SPP == ota_control_env.dataPathType)
            {
                ota_control_send_data_ack_response();
            }
#endif
            break;
        }
        case OTA_COMMAND_SEGMENT_VERIFY:
        {
            Bes_enter_ota_state();
            {
                TRACE(0,"FPGA OTA_COMMAND_SEGMENT_VERIFY\n");
                uint8_t ota_segment_crc = 1;
                errOtaCode = 1;
                ota_tws_send_handle(OTA_RSP_SEGMENT_VERIFY, (uint8_t *)&ota_segment_crc, 1, APP_TWS_CMD_OTA_SEGMENT_CRC_CMD);
                ota_status_change(true);

                ota_upgradeSize_log();
                //seg_verify_retry = MAX_SEG_VERIFY_RETEY;

                // backup of the information in case the verification of current segment failed
                ota_control_env.offsetInFlashOfCurrentSegment = ota_control_env.offsetInFlashToProgram;
                ota_control_env.offsetOfImageOfCurrentSegment = ota_control_env.alreadyReceivedDataSizeOfImage;
            }

            // reset the CRC32 value of the segment
            ota_control_env.crc32OfSegment = 0;

            // reset the data buffer
            LOG_DBG(2,"total size is %d already received %d", ota_control_env.totalImageSize,
                ota_control_env.alreadyReceivedDataSizeOfImage);

            break;
        }
        case OTA_COMMAND_START:
        {
            ibrt_ota_cmd_type = 0;
            OTA_CONTROL_START_T* ptStart = (OTA_CONTROL_START_T *)(otaBuf);
            if (BES_OTA_START_MAGIC_CODE == ptStart->magicCode)
            {
                LOG_DBG(0,"Receive command start request:");
                ota_control_reset_env();
                ota_control_env.totalImageSize = ptStart->imageSize;
                ota_control_env.crc32OfImage = ptStart->crc32OfImage;
                ota_status_change(true);

                ota_control_env.AlreadyReceivedConfigurationLength = 0;

                TRACE(2,"Image size is 0x%x, crc32 of image is 0x%x",
                    ota_control_env.totalImageSize, ota_control_env.crc32OfImage);

                ota_update_start_message();

                ota_tws_send_handle(OTA_RSP_START, (uint8_t *)&isViaBle, 1, APP_TWS_CMD_OTA_START_OTA_CMD);
            }
            break;
        }
        case OTA_COMMAND_RESUME_VERIFY:
        {
            OTA_CONTROL_RESUME_VERIFY_T* ptStart = (OTA_CONTROL_RESUME_VERIFY_T *)(otaBuf);
            _tws_get_role();
            if (BES_OTA_START_MAGIC_CODE == ptStart->magicCode)
            {
                uint32_t breakPoint;
                uint8_t *randomCode = NULL;

                if (ota_control_env.dataBufferForBurning == NULL) {
                    LOG_DBG(1,"%s:randomCode buffer is NULL,reset buffer here!", __func__);
                    ota_control_env.dataBufferForBurning = ota_voicepath_get_common_ota_databuf();
                }

                randomCode = ota_control_env.dataBufferForBurning;
                memset(randomCode, 0, sizeof(otaUpgradeLog.randomCode));

                LOG_DBG(0,"Receive command resuming verification:");
                if(ptStart->crc32 != crc32_c(0, ptStart->randomCode, sizeof(ptStart->randomCode) + sizeof(ptStart->segmentSize)))
                {
                    breakPoint = -1;
                    LOG_DBG(0,"Resuming verification crc32 check fail.");
                    goto resume_response;
                }
                LOG_DBG(0,"Resuming verification crc32 check pass.");

                LOG_DBG(1,"Receive segment size 0x%x.", ptStart->segmentSize);

                LOG_DBG(0,"Receive random code:");
                LOG_DUMP("%02x ", ptStart->randomCode, sizeof(otaUpgradeLog.randomCode));

                LOG_DBG(0,"Device's random code:");
                LOG_DUMP("%02x ", otaUpgradeLog.randomCode, sizeof(otaUpgradeLog.randomCode));

                breakPoint = get_upgradeSize_log();
                if(breakPoint & (MIN_SEG_ALIGN - 1))  // Minimum segment alignment.
                {
                    LOG_DBG(1,"Breakpoint:0x%x isn't minimum segment alignment!", breakPoint);
                    ota_upgradeLog_destroy();  // Error in log, we'd better try to retransmit the entire image.
                    #if 1
                    breakPoint = get_upgradeSize_log();
                    #else
                    ota_control_send_result_response(OTA_RESULT_ERR_BREAKPOINT);
                    return;
                    #endif
                }
                if(breakPoint)
                {
                    if(!memcmp(otaUpgradeLog.randomCode, ptStart->randomCode, sizeof(otaUpgradeLog.randomCode)))
                    {
                        ota_control_reset_env();
                        ota_status_change(true);
                        ota_get_start_message();
                        LOG_DBG(1,"OTA can resume. Resuming from the breakpoint at: 0x%x.", breakPoint);
                    }
                    else
                    {
                        LOG_DBG(1,"OTA can't resume because the randomCode is inconsistent. [breakPoint: 0x%x]", breakPoint);

                        breakPoint = ota_control_env.breakPoint = ota_control_env.resume_at_breakpoint = 0;
                    }
                }
                if(breakPoint == 0)
                {
                    if(_tws_is_slave())
                    {
                        LOG_DBG(1,"OTA resume none. Generate new random code for the new transmisson now. [breakPoint: 0x%x]", breakPoint);
                        for(uint32_t i = 0; i < sizeof(otaUpgradeLog.randomCode); i++)
                        {
                            set_rand_seed(hal_sys_timer_get());
                            randomCode[i] = get_rand();
                            DelayMs(1);
                        }

                        ota_randomCode_log(randomCode);

                        LOG_DBG(0,"New random code:");
                        LOG_DUMP("%02x ", randomCode, sizeof(otaUpgradeLog.randomCode));
                    }
                }

            resume_response:
                if(breakPoint == 0)
                {
                    tws_breakPoint_confirm(breakPoint, randomCode);
                }
                else
                {
                    tws_breakPoint_confirm(breakPoint, ptStart->randomCode);
                }
            }
            break;
        }
        case OTA_COMMAND_CONFIG_OTA:
        {
            bool ota_config = 1;
            errOtaCode = 1;
            ota_tws_send_handle(OTA_RSP_CONFIG, (uint8_t *)&ota_config, 1, APP_TWS_CMD_OTA_OTA_CONFIG_CMD);
            break;
        }
        case OTA_COMMAND_GET_OTA_RESULT:
        {
            LOG_DBG(0,"FPGA Whole image verification pass.");
            ota_control_env.isPendingForReboot = true;
            errOtaCode = 1;
            ota_tws_send_handle(OTA_RSP_RESULT, (uint8_t *)&errOtaCode, 1, APP_TWS_CMD_OTA_IMAGE_CRC_CMD);
            break;
        }
        case OTA_READ_FLASH_CONTENT:
        {
            ota_control_sending_flash_content((OTA_READ_FLASH_CONTENT_REQ_T*)otaBuf);
            break;
        }
        case OTA_COMMAND_GET_VERSION:
        {
            OTA_GET_VERSION_REQ_T* ptStart = (OTA_GET_VERSION_REQ_T *)(otaBuf);
            hal_norflash_disable_protection(HAL_FLASH_ID_0);
            _tws_get_role();
            LOG_DBG(0,"OTA_RSP_VERSION magicCode=0x%x\n",ptStart->magicCode);
            if (BES_OTA_START_MAGIC_CODE == ptStart->magicCode)
            {
                 uint8_t fw_rev[4];
                 system_get_info(&fw_rev[0], &fw_rev[1], &fw_rev[2], &fw_rev[3]);
                 ota_tws_send_handle(OTA_RSP_VERSION, fw_rev, sizeof(fw_rev)/sizeof(fw_rev[0]), APP_TWS_CMD_OTA_GET_VERSION_CMD);
            }
            break;
        }
        case OTA_COMMAND_SIDE_SELECTION:
        {
            uint8_t selectSide[2] = {0x91 , 0x01};
            ota_tws_send_handle(OTA_RSP_SIDE_SELECTION, selectSide, sizeof(selectSide)/sizeof(selectSide[0]), APP_TWS_CMD_OTA_SELECT_SIDE_CMD);
            break;
        }
        case OTA_COMMAND_IMAGE_APPLY:
        {
            Bes_exit_ota_state();
            ota.permissionToApply = 1;
            bool overWrite = 1;
            errOtaCode = 1;
            ota_tws_send_handle(OTA_RSP_IMAGE_APPLY, (uint8_t *)&overWrite, 1, APP_TWS_CMD_OTA_IMAGE_OVERWRITE_CMD);
        }
        default:
            break;
    }
}

void ota_control_handle_received_data(uint8_t *otaBuf, bool isViaBle, uint16_t len)
{
    TRACE(2,"[%s],case = 0x%x", __func__, otaBuf[0]);
    static uint8_t stop_receive = 0;
    if(otaBuf[0] == OTA_COMMAND_IMAGE_APPLY)
    {
        stop_receive = 1;
    }
    else if(stop_receive == 1)
    {
        stop_receive = 0;
        return;
    }

//    ota_tws_get_master();
    ota_bes_handle_received_data(otaBuf, isViaBle, len);
    tws_ctrl_send_cmd(APP_TWS_CMD_OTA_IMAGE_BUFF, otaBuf, len);
}

#endif


void ibrt_ota_send_start_response(bool isViaBle)
{
    ota_control_send_start_response(isViaBle);
}

void ibrt_ota_send_configuration_response(bool isDone)
{
    ota_control_send_configuration_response(isDone);
}

void ibrt_ota_send_version_rsp(void)
{
    ota_control_send_version_rsp();
}

void ibrt_ota_send_segment_verification_response(bool isPass)
{
    ota_control_send_segment_verification_response(isPass);
}


void ibrt_ota_send_result_response(uint8_t isSuccessful)
{
    ota_control_send_result_response(isSuccessful);
}

static void BesFlushPendingFlashOp(enum NORFLASH_API_OPRATION_TYPE type)
{
    return;

}

static void BesOtaErase(uint32_t flashOffset)
{
    return;

}

static void BesOtaProgram(uint32_t flashOffset, uint8_t* ptr, uint32_t len)
{
    return;

}

/**
 * ota_control_flush_data_to_flash() doesn't erase sector firstly on non sector boundary addresses,
 * so the erase_segment() function is supplemented.
 */
void erase_segment(uint32_t addr, uint32_t length)
{
    return;
}

/**
 * @brief CRC check on the whole image
 *
 * @return true if the CRC check passes, otherwise, false.
 */

bool ota_control_check_image_crc(void)
{
    uint32_t verifiedDataSize = 0;
    uint32_t crc32Value = 0;
    uint32_t verifiedBytes = 0;
    uint32_t startFlashAddr = (ota_control_env.dstFlashOffsetForNewImage+OTA_FLASH_LOGIC_ADDR);

    LOG_DBG(2,"%s:start word: 0x%x",__func__, *(uint32_t *)startFlashAddr);

    if (*((uint32_t *)startFlashAddr) != NORMAL_BOOT)
    {
    	LOG_DBG(3,"%s:%d,Wrong Boot = 0x%p.",
        		__func__,__LINE__,ota_control_env.dataBufferForBurning);

        return false;
    }
    else
    {
        uint32_t firstWord = 0xFFFFFFFF;
        crc32Value = crc32_c(0, (uint8_t *)&firstWord, 4);
        crc32Value = crc32_c(crc32Value,
            (uint8_t *)(startFlashAddr + 4), ota_control_env.totalImageSize - 4);

        LOG_DBG(2,"Original CRC32 is 0x%x Confirmed CRC32 is 0x%x.", ota_control_env.crc32OfImage, crc32Value);
        if (crc32Value == ota_control_env.crc32OfImage)
        {
            return true;
        }
        else
        {
            LOG_DBG(4,"%s:%d,crc32Value = 0x%x,crc32OfImage = 0x%x.",
                __func__,__LINE__,crc32Value,ota_control_env.crc32OfImage);
            return false;
        }
    }

    while (verifiedDataSize < ota_control_env.totalImageSize)
    {
        if (ota_control_env.totalImageSize - verifiedDataSize > OTA_DATA_BUFFER_SIZE_FOR_BURNING)
        {
            verifiedBytes = OTA_DATA_BUFFER_SIZE_FOR_BURNING;
        }
        else
        {
            verifiedBytes = ota_control_env.totalImageSize - verifiedDataSize;
        }

        memcpy(ota_control_env.dataBufferForBurning,
            (uint8_t *)(OTA_FLASH_LOGIC_ADDR+ota_control_env.dstFlashOffsetForNewImage + verifiedDataSize),
            OTA_DATA_BUFFER_SIZE_FOR_BURNING);

        if (0 == verifiedDataSize)
        {
            if (*(uint32_t *)ota_control_env.dataBufferForBurning != NORMAL_BOOT)
            {
                 LOG_DBG(3,"%s:%d,Wrong Boot = 0x%p.",
                        __func__,__LINE__,ota_control_env.dataBufferForBurning);
                return false;
            }
            else
            {
                *(uint32_t *)ota_control_env.dataBufferForBurning = 0xFFFFFFFF;
            }
        }

        verifiedDataSize += verifiedBytes;

        crc32Value = crc32_c(crc32Value, (uint8_t *)ota_control_env.dataBufferForBurning,
            verifiedBytes);

   }

    LOG_DBG(2,"Original CRC32 is 0x%x Confirmed CRC32 is 0x%x.", ota_control_env.crc32OfImage, crc32Value);
    if (crc32Value == ota_control_env.crc32OfImage)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void ota_check_and_reboot_to_use_new_image(void)
{
    if (ota.permissionToApply && ota_control_env.isPendingForReboot == true)
    {
        app_start_postponed_reset();
    }
}



void app_update_magic_number_of_app_image(uint32_t newMagicNumber)
{

    uint32_t startFlashAddr = OTA_FLASH_LOGIC_ADDR +
            ota_control_env.dstFlashOffsetForNewImage;

    memcpy(ota_control_env.dataBufferForBurning, (uint8_t *)startFlashAddr,
        FLASH_SECTOR_SIZE_IN_BYTES);


    *(uint32_t *)ota_control_env.dataBufferForBurning = newMagicNumber;

    BesOtaErase(ota_control_env.dstFlashOffsetForNewImage);
    BesOtaProgram(ota_control_env.dstFlashOffsetForNewImage,
        ota_control_env.dataBufferForBurning, FLASH_SECTOR_SIZE_IN_BYTES);

    BesFlushPendingFlashOp(NORFLASH_API_ALL);
}

uint32_t app_get_magic_number(void)
{
    // Workaround for reboot: controller in standard SPI mode while FLASH in QUAD mode
    // First read will fail when FLASH in QUAD mode, but it will make FLASH roll back to standard SPI mode
    // Second read will succeed

    uint32_t magic;

    magic = (uint32_t)(uintptr_t)&otaBootInfoInFlash;

    // First read (and also flush the controller prefetch buffer)
    *(volatile uint32_t *)(magic + 0x400);

    return *(volatile uint32_t *)magic;
}

void app_update_ota_boot_info(FLASH_OTA_BOOT_INFO_T* otaBootInfo)
{
    BesOtaErase( OTA_INFO_IN_OTA_BOOT_SEC);
    BesOtaProgram(OTA_INFO_IN_OTA_BOOT_SEC, (uint8_t*)otaBootInfo,
        sizeof(FLASH_OTA_BOOT_INFO_T));

    BesFlushPendingFlashOp(NORFLASH_API_ALL);
}

void ota_flash_init(void)
{
    return;
}

#if defined(IBRT_UI)
void ota_control_send_role_switch_complete(void)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    uint8_t ibrt_role_switch_parm = OTA_RS_INFO_MASTER_DISCONECT_CMD;

    if(!app_get_bes_ota_state())
    {
        return;
    }

    if(ota_control_get_datapath_type() == DATA_PATH_SPP)
    {
        uint32_t len = 0;
        LOG_DBG(0,"[OTA] send 0x96 cmd complete");
        if((OTA_BASIC_TWS_MASTER == ota_basic_get_tws_role()) &&
            (ota_control_env.transmitHander != NULL))
        {
            if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
            {
                OTA_PACKET_T rsp = {
                    .packetType = OTA_RSP_ROLE_SWITCH_COMPLETE,
                    .length = 0,
                    .rfu = 0,
                };
                len += OTA_TLV_PACKET_HEADER_LEN;

                ota_control_env.transmitHander((uint8_t *)&rsp, len);
            }
            else
            {
                OTA_LEGACY_PACKET_T rsp = {
                    .packetType = OTA_RSP_ROLE_SWITCH_COMPLETE,
                };
                len += OTA_LEGACY_PACKET_HEADER_LEN;

                ota_control_env.transmitHander((uint8_t *)&rsp, len);
            }
        }
        else if ((OTA_BASIC_TWS_SLAVE == ota_basic_get_tws_role()) && \
                 (bts_tws_if_is_tws_link_connected()) && \
                  ota_get_pkt_in_role_switch)
        {
            LOG_DBG(0,"[OTA]info master disconnect");
            tws_ctrl_send_cmd(APP_TWS_CMD_OTA_ROLE_SWITCH_CMD,&ibrt_role_switch_parm,1);
            ota_get_pkt_in_role_switch = false;
        }
    }
    ota_role_switch_flag = 0;
#endif
}

void ota_disconnect(void)
{
    LOG_DBG(0,"%s %d ",__func__,__LINE__);

    if (!app_is_in_ota_mode())
    {
        return;
    }

    if (ota.ota_spp_dev)
    {
        bta_spp_disconnect(ota.ota_spp_dev->rfcomm_handle, BTIF_BEC_LOCAL_TERMINATED);
    }

    return;
}

void _send_ota_version_rsp(uint8_t *buf, uint16_t length)
{
    ASSERT(OTA_VERSION_INFO_LEN == length, "INVALID OTA version info len");
    ASSERT(buf, "NULL pointer received in %s", __func__);

    ota_control_env.packetStructureType = OTA_PACKET_STRUCTURE_TLV;
    LOG_DBG(0,"OTA packet type update to tlv");

    // tws mode and isn't master
    if (!_tws_is_master())
    {
        // do nothing
    }
    else
    {
        uint32_t len = 0;
        int8_t ret = 0;

        if (buf)
        {
            ret = memcmp(otaVersion, buf, length);
        }

        OTA_PACKET_T rsp = {
            .packetType = OTA_RSP_GET_OTA_VERSION,
            .length = 0,
            .rfu = 0,
        };
        len += OTA_TLV_PACKET_HEADER_LEN;

        if (ret > 0)
        {
            memcpy(rsp.payload.rspOtaVersion.version, buf, OTA_VERSION_INFO_LEN);
        }
        else
        {
            memcpy(rsp.payload.rspOtaVersion.version, otaVersion, OTA_VERSION_INFO_LEN);
        }
        len += OTA_VERSION_INFO_LEN;

        rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
        ota_control_env.transmitHander((uint8_t *)&rsp, OTA_TLV_PACKET_HEADER_LEN + rsp.length);
        LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
        LOG_DUMP("%x ", (uint8_t *)&rsp, len);
    }
}

void ibrt_ota_send_ota_version_rsp(uint8_t *buf, uint16_t len)
{
    _send_ota_version_rsp(buf, len);
}

uint32_t ota_get_current_start_addr(void)
{
    uint32_t startFlashAddr = ota_control_env.dstFlashOffsetForNewImage +
                              ota_control_env.offsetOfImageOfCurrentSegment;

    return startFlashAddr;
}

uint32_t ota_get_current_length_to_check(void)
{
    uint32_t lengthToDoCrcCheck = ota_control_env.alreadyReceivedDataSizeOfImage -
                                  ota_control_env.offsetOfImageOfCurrentSegment;

    return lengthToDoCrcCheck;
}

uint8_t app_get_bes_ota_state(void)
{
    return isInBesOtaState;
}

bool app_check_is_ota_role_switch_initiator(void)
{
    return ota_role_switch_initiator;
}

void app_set_ota_role_switch_initiator(bool is_initiate)
{
    ota_role_switch_initiator = is_initiate;
}

void ota_control_send_start_role_switch(void)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    uint32_t len = 0;
    uint8_t ibrt_role_switch_parm = OTA_RS_INFO_MASTER_SEND_RS_REQ_CMD;

    if(!app_get_bes_ota_state())
    {
        return;
    }

    if ((OTA_BASIC_TWS_MASTER == ota_basic_get_tws_role()) &&
        (ota_control_env.transmitHander != NULL))
    {
        LOG_DBG(0,"tws cmd : send 0x95 cmd complete");
        if (OTA_PACKET_STRUCTURE_TLV == ota_control_env.packetStructureType)
        {
            OTA_PACKET_T rsp = {
                .packetType = OTA_RSP_START_ROLE_SWITCH,
                .length = 0,
                .rfu = 0,
            };
            len += OTA_TLV_PACKET_HEADER_LEN;

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
        }
        else
        {
            OTA_LEGACY_PACKET_T rsp = {
                .packetType = OTA_RSP_START_ROLE_SWITCH,
            };
            len += OTA_LEGACY_PACKET_HEADER_LEN;

            ota_control_env.transmitHander((uint8_t *)&rsp, len);
        }
    }
    else if ((OTA_BASIC_TWS_SLAVE == ota_basic_get_tws_role()) &&
        (bts_tws_if_is_tws_link_connected()))
    {
        osTimerStop(ota_role_switch_req_timer_id);
        LOG_DBG(0,"[OTA] tws cmd : info send 0x95 cmd complete");
        tws_ctrl_send_cmd(APP_TWS_CMD_OTA_ROLE_SWITCH_CMD,&ibrt_role_switch_parm,1);
    }
#endif
}

static int app_forbidden_roleswitch_handling_timer_handler(void const *param)
{
    osTimerStop(ota_role_switch_req_timer_id);
    if(ota_role_switch_req_timer_num < 2)
    {
        ota_control_send_start_role_switch();
        osTimerStart(ota_role_switch_req_timer_id,200);
        ota_role_switch_req_timer_num++;
    }
    else if (ota_role_switch_req_timer_num == 2)
    {
        app_set_ota_role_switch_initiator(false);
    }
    return 0;
}

void bes_ota_send_role_switch_req(void)
{
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    if(ota_role_switch_req_timer_id == NULL)
    {
        ota_role_switch_req_timer_id = osTimerCreate(osTimer(APP_POST_ROLESWITCH_FORRIDEN_TIMER), osTimerOnce, NULL);
    }

    if (!bts_ibrt_conn_any_role_switch_running())
    {
        osTimerStart(ota_role_switch_req_timer_id, 200);
        ota_control_send_start_role_switch();
        ota_role_switch_req_timer_num = 1;
    }
#endif
}

void ota_restore_offset(void)
{
    // restore the offset
    ota_control_env.offsetInFlashToProgram = ota_control_env.offsetInFlashOfCurrentSegment;
    ota_control_env.alreadyReceivedDataSizeOfImage = ota_control_env.offsetOfImageOfCurrentSegment;
}

void _send_set_user_response(uint8_t isSuccessful)
{
#if !defined(FREEMAN_OTA_ENABLED)
    // tws mode and isn't master
    if (!_tws_is_master())
    {
        // do nothing
    }
    else
#endif
    {
        uint32_t len = 0;

        OTA_PACKET_T rsp = {
            .packetType = OTA_RSP_SET_USER,
            .length = 0,
            .rfu = 0,
        };
        len += OTA_TLV_PACKET_HEADER_LEN;

        rsp.payload.rspSetUser.result = isSuccessful;
        len += sizeof(isSuccessful);

        rsp.length = len - OTA_TLV_PACKET_HEADER_LEN;
        ota_control_env.transmitHander((uint8_t *)&rsp, len);
        LOG_DBG(0,"%s transmit data to APP(tlv):", __func__);
        LOG_DUMP("%x ", (uint8_t *)&rsp, len);
    }
}

void ibrt_ota_send_set_user_response(uint8_t isSuccessful)
{
    _send_set_user_response(isSuccessful);
}

bool ota_basic_is_remap_enabled(void)
{
#ifdef FLASH_REMAP
    return true;
#else
    return false;
#endif

}

uint32_t ota_common_get_boot_info_flash_offset(void)
{
    FLASH_OTA_BOOT_INFO_T otaBootInfo;
    uint32_t otaBootInfoAddr = OTA_INFO_IN_OTA_BOOT_SEC;

    memcpy((uint8_t *)&otaBootInfo, (uint8_t *)otaBootInfoAddr, sizeof(FLASH_OTA_BOOT_INFO_T));
    LOG_DBG(0,"[%s],otaBootInfo.magicNumber = 0x%04X", __func__, otaBootInfo.magicNumber);
    if ((NORMAL_BOOT == otaBootInfo.magicNumber) || (COPY_NEW_IMAGE == otaBootInfo.magicNumber))
    {
        return OTA_INFO_IN_OTA_BOOT_SEC;
    }
    else
    {
        return (OTA_INFO_IN_OTA_BOOT_SEC - OTA_OFFSET/2);
    }
}

uint32_t app_get_boot_word(void)
{
    if (ota_basic_is_remap_enabled())
    {
        uint32_t otaBootInfoAddr = ota_common_get_boot_info_flash_offset();
        FLASH_OTA_BOOT_INFO_T* otaBootInfo = (FLASH_OTA_BOOT_INFO_T *)otaBootInfoAddr;
        LOG_DBG(0,"%s boot word 0x%x", __func__, otaBootInfo->boot_word);
        return otaBootInfo->boot_word;
    }
    else
    {
        return 0;
    }
}


void ota_apply(void)
{
    uint32_t _boot_word = app_get_boot_word();
    LOG_DBG(0,"[%s] _boot_word 0x%x",__func__, _boot_word);

    uint8_t i = _get_user_index(ota_control_env.currentUser);

#if defined(CHIP_BEST1501) && defined(COMBO_CUSBIN_IN_FLASH)
    if(BES_OTA_USER_COMBOFIRMWARE == ota_control_env.currentUser)
    {
        ota_control_env.dstFlashOffsetForNewImage = NEW_IMAGE_FLASH_OFFSET;
    }
#endif

    if (BES_OTA_USER_INDEX_INVALID != i && ota_control_env.userInfo[i].apply)
    {
        ota_control_env.userInfo[i].apply(ota_control_env.dstFlashOffsetForNewImage,
                                          ota_control_env.totalImageSize);
    }
    else
    {
        //LOG_DBG(0,"APPLY callback for %s is null",
        //      _user2str(ota_control_env.currentUser));
    }
}

bool ota_basic_disable_datapath_status(OTA_BASIC_ENABLED_DATAPATH_E datapath, uint8_t* macAddr)
{
    if (OTA_BASIC_NO_DATAPATH_ENALBED == ota_basic_env.enabledDatapath)
    {
        return false;
    }
    else
    {
        if (datapath == ota_basic_env.enabledDatapath)
        {
            if (!memcmp(macAddr, ota_basic_env.macAddress, OTA_BASIC_MAC_ADDRESS_LEN))
            {
                LOG_DBG(1, "OTA DATAPATH TO: OTA_BASIC_NO_DATAPATH_ENALBED");
                ota_basic_env.enabledDatapath = OTA_BASIC_NO_DATAPATH_ENALBED;
                return true;
            }
            else
            {
                return false;
            }
        }
        else
        {
            return false;
        }
    }
}

bool ota_basic_enable_datapath_status(OTA_BASIC_ENABLED_DATAPATH_E datapath, uint8_t* macAddr)
{
    if (OTA_BASIC_NO_DATAPATH_ENALBED == ota_basic_env.enabledDatapath)
    {
        LOG_DBG(1, "OTA DATAPATH TO: %s", ota_basic_datapath2str(datapath));
        LOG_DBG(1, "OTA PEER ADDR:");
        LOG_DUMP("%02x ", macAddr, OTA_BASIC_MAC_ADDRESS_LEN);

        ota_basic_env.enabledDatapath = datapath;
        memcpy(ota_basic_env.macAddress, macAddr, OTA_BASIC_MAC_ADDRESS_LEN);
        return true;
    }
    else
    {
        return false;
    }
}
#endif

