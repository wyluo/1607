#include "hal_iomux.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hwtimer_list.h"
#include "hal_bootmode.h"
#include "hal_norflash.h"
#include "hal_cmu.h"
#include "pmu.h"
#include "tool_msg.h"
#include "crc_c.h"
#include "nvrecord_bt.h"
#include "cmsis_nvic.h"
#include "string.h"
#include "ota_common.h"
#include "ota_control.h"
#include "ota_main.h"
#include "hal_cache.h"
#include "factory_section.h"

#define LOG_TAG                         "[OTA_CONTROL] "

#define NORFLASH_REMAP_ID               HAL_NORFLASH_REMAP_ID_0
#define NORFLASH_REMAP_SWAP_ID          (NORFLASH_REMAP_ID + 1)

#define DelayMs(a)                      hal_sys_timer_delay(MS_TO_TICKS(a))
#define DelayS(a)                       DelayMs(1000 * a)

typedef void (*FLASH_ENTRY)(void);

static OTA_CTR_T gOtaCtr;

extern uint32_t user_data_nv_flash_offset;
extern uint32_t* __userdata_start;
extern uint32_t* __factory_start;

#if DUAL_IMAGE_COPY_ENABLED
extern uint32_t new_image_copy_flash_offset;
#endif

#define MAGIC_CODE_TO_ENTER_OTA_MODE_LOW_WORD    0x45544e45
#define MAGIC_CODE_TO_ENTER_OTA_MODE_HIGH_WORD   0x41544f52

FLASH_OTA_BOOT_INFO_T otaBootInfoInFlash __attribute((section(".ota_boot_info"))) = {
    NORMAL_BOOT, 0, 0, NEW_IMAGE_FLASH_OFFSET, BOOT_WORD_A
};

extern uint32_t __ota_upgrade_log_start[];

static FLASH_OTA_UPGRADE_LOG_FLASH_T *otaUpgradeLogInFlash =
                (FLASH_OTA_UPGRADE_LOG_FLASH_T *)__ota_upgrade_log_start;

#define otaUpgradeLog   (*otaUpgradeLogInFlash)



#define FLASH_SECTOR_SIZE_IN_BYTES      4096
#define OTA_DATA_BUFFER_SIZE_FOR_BURNING    FLASH_SECTOR_SIZE_IN_BYTES

#if (OTA_SPEC_VERSION > 1)
#define OTA_START_MAGIC_CODE            0x54534542  // BEST

#define NAME_LENGTH     32
#define OTA_BLE_DATA_PACKET_MAX_SIZE    512
#define OTA_BT_DATA_PACKET_MAX_SIZE     672

/**
 * @brief The control packet type
 *
 */
typedef enum
{
    OTA_COMMAND_START = 0x80,   // from central to device, to let OTA start
    OTA_RSP_START,              // from device to centrl, to let it know that it has been ready for OTA
    OTA_COMMAND_SEGMENT_VERIFY, // from central to device, sent per 1% of image, inform device to do CRC check on those 1%
    OTA_RSP_SEGMENT_VERIFY,
    OTA_RSP_RESULT,
    OTA_DATA_PACKET,
    OTA_COMMAND_CONFIG_OTA,     // from central to device, to configure the following OTA flow
    OTA_RSP_CONFIG,
    OTA_COMMON_GET_OTA_RESULT,
    OTA_READ_FLASH_CONTENT,
    OTA_FLASH_CONTENT_DATA,
    OTA_DATA_ACK,
    OTA_COMMAND_RESUME_VERIFY,
    OTA_RSP_RESUME_VERIFY,
    OTA_COMMAND_IMAGE_APPLY = 0x92,
    OTA_RSP_IMAGE_APPLY,

} OTA_CONTROL_PACKET_TYPE_E;

/**
 * @brief The format of the start OTA control packet
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_COMMAND_START
    uint32_t    magicCode;      // should be OTA_START_MAGIC_CODE
    uint32_t    imageSize;      // total image size
    uint32_t    crc32OfImage;   // crc32 of the whole image
} __attribute__ ((__packed__)) OTA_CONTROL_START_T;

/**
 * @brief The format of the start OTA response packet
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_RSP_START
    uint32_t    magicCode;      // should be OTA_START_MAGIC_CODE
    uint16_t    swVersion;
    uint16_t    hwVersion;
    uint16_t    MTU;            // MTU exchange result, central will send images in the unit of MTU
} __attribute__ ((__packed__)) OTA_START_RSP_T;

typedef struct
{
    uint32_t    lengthOfFollowingData;
    uint32_t    startLocationToWriteImage;    // the offset of the flash to start writing the image
    uint32_t    isToClearUserData   : 1;
    uint32_t    isToRenameBT        : 1;
    uint32_t    isToRenameBLE       : 1;
    uint32_t    isToUpdateBTAddr    : 1;
    uint32_t    isToUpdateBLEAddr   : 1;
    uint32_t    reserve             : 27;
    uint8_t     newBTName[NAME_LENGTH];
    uint8_t     newBLEName[NAME_LENGTH];
    uint8_t     newBTAddr[BD_ADDR_LEN];
    uint8_t     newBLEAddr[BD_ADDR_LEN];
    uint32_t    crcOfConfiguration; // CRC of data from lengthOfFollowingData to newBLEAddr
} __attribute__ ((__packed__)) OTA_FLOW_CONFIGURATION_T;

/**
 * @brief The format of the start OTA control packet
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_COMMAND_CONFIG_OTA
    OTA_FLOW_CONFIGURATION_T config;
} __attribute__ ((__packed__)) OTA_COMMAND_CONFIG_T;

/**
 * @brief The format of the OTA configuration response packet
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_RSP_CONFIG
    uint8_t     isConfigurationDone;    // 1 if the configuration has been done successfully, otherwise, 0
} __attribute__ ((__packed__)) OTA_RSP_CONFIG_T;


/**
 * @brief The format of the segment verification request
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_COMMAND_SEGMENT_VERIFY
    uint32_t    magicCode;      // should be OTA_START_MAGIC_CODE
    uint32_t    crc32OfSegment;          // crc32 of the 1% segment
} __attribute__ ((__packed__)) OTA_CONTROL_SEGMENT_VERIFY_T;

/**
 * @brief The format of the segment verification request
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_RSP_SEGMENT_VERIFY
    uint8_t     isVerificationPassed;
} __attribute__ ((__packed__)) OTA_RSP_SEGMENT_VERIFY_T;


/**
 * @brief The format of the OTA result response
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_RSP_RESULT
    uint8_t     isVerificationPassed;
} __attribute__ ((__packed__)) OTA_RSP_OTA_RESULT_T;

/**
 * @brief The format of the OTA reading flash content command
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_READ_FLASH_CONTENT
    uint8_t     isToStart;      // true to start, false to stop
    uint32_t    startAddr;
    uint32_t    lengthToRead;
} __attribute__ ((__packed__)) OTA_READ_FLASH_CONTENT_REQ_T;

/**
 * @brief The format of the OTA reading flash content command
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_READ_FLASH_CONTENT
    uint8_t     isReadingReqHandledSuccessfully;
} __attribute__ ((__packed__)) OTA_READ_FLASH_CONTENT_RSP_T;

typedef struct
{
    uint8_t     packetType;     // should be OTA_CONTROL_RESUME_VERIFY
    uint32_t    magicCode;      // should be OTA_START_MAGIC_CODE
    uint8_t     randomCode[32];
    uint32_t    segmentSize;
    uint32_t    crc32;          // CRC32 of randomCode and segment size
} __attribute__ ((__packed__)) OTA_CONTROL_RESUME_VERIFY_T;

typedef struct
{
    uint8_t     packetType;     // should be OTA_RSP_RESUME_VERIFY
    uint32_t    breakPoint;
    uint8_t     randomCode[32];
    uint32_t    crc32;          // CRC32 of breakPoint and randomCode
} __attribute__ ((__packed__)) OTA_RSP_RESUME_VERIFY_T;


/**
 * @brief The OTA handling data structure
 *
 */
typedef struct
{
    uint8_t     dataBufferForBurning[OTA_DATA_BUFFER_SIZE_FOR_BURNING];
    uint32_t    dstFlashOffsetForNewImage;
    uint32_t    offsetInDataBufferForBurning;
    uint32_t    offsetInFlashToProgram;
    uint32_t    totalImageSize;
    uint32_t    alreadyReceivedDataSizeOfImage;
    uint32_t    offsetInFlashOfCurrentSegment;
    uint32_t    offsetOfImageOfCurrentSegment;
    uint32_t    crc32OfImage;
    uint32_t    crc32OfSegment;
    uint8_t     isOTAInProgress;
    uint8_t     isPendingForReboot;
    uint32_t    flasehOffsetOfUserDataPool;
    uint32_t    flasehOffsetOfFactoryDataPool;

    // configuration of the OTA
    OTA_FLOW_CONFIGURATION_T    configuration;
    uint32_t    AlreadyReceivedConfigurationLength;

    uint16_t     dataPacketSize;
    ota_transmit_data_t  transmitHander;
    uint8_t     isOTASuccessfulFinished;
    uint32_t    offsetInFlashToRead;
    uint32_t    leftSizeOfFlashContentToRead;
    uint8_t     bufForFlashReading[FLASH_SECTOR_SIZE_IN_BYTES];

    uint8_t     dataPathType;

    bool        resume_at_breakpoint;
    uint32_t    breakPoint;
    uint32_t    i_log;
} OTA_CONTROL_ENV_T;

static OTA_CONTROL_ENV_T ota_control_env __attribute__((aligned(4)));

static bool ota_control_check_image_crc(void);

#endif // #if (OTA_SPEC_VERSION > 1)

#if DUAL_IMAGE_COPY_ENABLED
//static void app_magic_destroy(void);
//#else
static void app_update_ota_boot_info(FLASH_OTA_BOOT_INFO_T* otaBootInfo);
#endif

//static void app_update_magic_number(uint32_t newMagicNumber);
static void app_update_magic_number_of_app_image(uint32_t newMagicNumber);

void ota_reset_10_second_counter(uint8_t timer_id);

void ota_burn_data_init(void)
{
    memset(gOtaCtr.burn_data, 0, WRITE_LEN_UNIT);
    gOtaCtr.burn_data_offset = 0;
    gOtaCtr.burn_total_len = 0;
    gOtaCtr.burn_count = 0;
    gOtaCtr.burn_addr = OTA_FLASH_ENTRY_OFFSET;
    gOtaCtr.cur_seq = 0;
}

#if (OTA_SPEC_VERSION > 1)
uint32_t app_get_boot_word(void)
{
    FLASH_OTA_BOOT_INFO_T* otaBootInfo = (FLASH_OTA_BOOT_INFO_T *)&otaBootInfoInFlash;
    TRACE(2, "%s boot word 0x%x", __func__, otaBootInfo->boot_word);

    return otaBootInfo->boot_word;
}

static void ota_update_userdata_pool(void)
{
    uint32_t lock;
    if (ota_control_env.configuration.isToClearUserData)
    {
        lock = int_lock();
        pmu_flash_write_config();
        hal_norflash_erase(HAL_FLASH_ID_0, OTA_FLASH_LOGIC_ADDR + ota_control_env.flasehOffsetOfUserDataPool,
                FLASH_SECTOR_SIZE_IN_BYTES);
        pmu_flash_read_config();
        int_unlock(lock);
    }

    if (ota_control_env.configuration.isToRenameBT || ota_control_env.configuration.isToRenameBLE ||
        ota_control_env.configuration.isToUpdateBTAddr || ota_control_env.configuration.isToUpdateBLEAddr)
    {
        factory_section_t* pOrgFactoryData, *pUpdatedFactoryData;
        pOrgFactoryData = (factory_section_t *)(OTA_FLASH_LOGIC_ADDR + ota_control_env.flasehOffsetOfFactoryDataPool);
        memcpy(ota_control_env.dataBufferForBurning, (uint8_t *)pOrgFactoryData,
            FLASH_SECTOR_SIZE_IN_BYTES);
        pUpdatedFactoryData = (factory_section_t *)&(ota_control_env.dataBufferForBurning);
        uint32_t nv_record_dev_rev = factory_section_get_version();

        if (1 == nv_record_dev_rev)
        {
            if (ota_control_env.configuration.isToRenameBT)
            {
                memset(pUpdatedFactoryData->data.device_name, 0, sizeof(pUpdatedFactoryData->data.device_name));
                memcpy(pUpdatedFactoryData->data.device_name, (uint8_t *)(ota_control_env.configuration.newBTName),
                    NAME_LENGTH);
            }

            if (ota_control_env.configuration.isToUpdateBTAddr)
            {
                memcpy(pUpdatedFactoryData->data.bt_address, (uint8_t *)(ota_control_env.configuration.newBTAddr),
                    BD_ADDR_LEN);
            }

            if (ota_control_env.configuration.isToUpdateBLEAddr)
            {
                memcpy(pUpdatedFactoryData->data.ble_address, (uint8_t *)(ota_control_env.configuration.newBLEAddr),
                    BD_ADDR_LEN);
            }

            pUpdatedFactoryData->head.crc =
                crc32_c(0,(unsigned char *)(&(pUpdatedFactoryData->head.reserved0)),
                    sizeof(factory_section_t)-2-2-4-(5+63+2+2+2+1+8)*sizeof(int));
        }
        else
        {
            if (ota_control_env.configuration.isToRenameBT) {
              memset(pUpdatedFactoryData->data.rev2_bt_name, 0,
                     sizeof(pUpdatedFactoryData->data.rev2_bt_name));
              memcpy(pUpdatedFactoryData->data.rev2_bt_name,
                     (uint8_t *) (ota_control_env.configuration.newBTName),
                     NAME_LENGTH);
            }

            if (ota_control_env.configuration.isToRenameBLE) {
                memset(pUpdatedFactoryData->data.rev2_ble_name,
                    0, sizeof(pUpdatedFactoryData->data.rev2_ble_name));
                memcpy(pUpdatedFactoryData->data.rev2_ble_name,
                    (uint8_t *)(ota_control_env.configuration.newBLEName),
                    NAME_LENGTH);
            }

            if (ota_control_env.configuration.isToUpdateBTAddr) {
              memcpy(pUpdatedFactoryData->data.rev2_bt_addr,
                     (uint8_t *) (ota_control_env.configuration.newBTAddr),
                     BD_ADDR_LEN);
            }

            if (ota_control_env.configuration.isToUpdateBLEAddr) {
              memcpy(pUpdatedFactoryData->data.rev2_ble_addr,
                     (uint8_t *) (ota_control_env.configuration.newBLEAddr),
                     BD_ADDR_LEN);
            }

             pUpdatedFactoryData->head.crc =
                crc32_c(0,(unsigned char *)(&(pUpdatedFactoryData->head.reserved0)),
                    sizeof(factory_section_t)-2-2-4-(5+63+2+2+2+1+8)*sizeof(int));
            pUpdatedFactoryData->data.rev2_crc =
                crc32_c(0,(unsigned char *)(&(pUpdatedFactoryData->data.rev2_reserved0)),
                pUpdatedFactoryData->data.rev2_data_len);
        }

        lock = int_lock();
        pmu_flash_write_config();
        hal_norflash_erase(HAL_FLASH_ID_0, OTA_FLASH_LOGIC_ADDR + ota_control_env.flasehOffsetOfFactoryDataPool,
                FLASH_SECTOR_SIZE_IN_BYTES);

        hal_norflash_write(HAL_FLASH_ID_0, OTA_FLASH_LOGIC_ADDR + ota_control_env.flasehOffsetOfFactoryDataPool,
            (uint8_t *)pUpdatedFactoryData, FLASH_SECTOR_SIZE_IN_BYTES);
        pmu_flash_read_config();
        int_unlock(lock);
    }
}

/**
 * @brief update MTU, called when the MTU exchange indication is received. The MTU exchange request is sent
 *       right after connection is created.
 *
 * @param mtu   MTU size to update
 *
 */
void ota_control_update_MTU(uint16_t mtu)
{
    // remove the 3 bytes of overhead
    ota_control_env.dataPacketSize = mtu - 3;
    TRACE(1,"updated data packet size is %d", ota_control_env.dataPacketSize);
}

/**
 * @brief Register the data transmission handler. Called from SPP or BLE layer
 *
 * @param transmit_handle   Handle of the transmission handler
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

/**
 * @brief Reset the environment of the OTA handling
 *
 */
void ota_control_reset_env(void)
{
#if !DUAL_IMAGE_COPY_ENABLED
    ota_control_env.configuration.startLocationToWriteImage = OTA_FLASH_OFFSET_OF_IMAGE;
    ota_control_env.offsetInFlashToProgram = ota_control_env.configuration.startLocationToWriteImage;
#else
    ota_control_env.configuration.startLocationToWriteImage = new_image_copy_flash_offset;
    ota_control_env.offsetInFlashToProgram = new_image_copy_flash_offset;
#endif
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
    ota_control_env.isOTASuccessfulFinished = false;
    ota_control_env.crc32OfSegment = 0;
    ota_control_env.crc32OfImage = 0;
    ota_control_env.offsetInDataBufferForBurning = 0;
    ota_control_env.alreadyReceivedDataSizeOfImage = 0;
    ota_control_env.offsetOfImageOfCurrentSegment = 0;
    ota_control_env.isOTAInProgress = false;
    ota_control_env.isPendingForReboot = false;

    ota_control_env.leftSizeOfFlashContentToRead = 0;

    if(ota_control_env.resume_at_breakpoint == false)
    {
        ota_control_env.breakPoint = 0;
        ota_control_env.i_log = -1;
    }

    ota_reset_10_second_counter(OTA_WATCH_DOG_PING_TIMER_ID);
}

/**
 * @brief Send the response to start OTA control packet
 *
 *
 */
static void ota_control_send_start_response(bool isViaBle)
{

    if (isViaBle)
    {
        ota_control_env.dataPacketSize =
            (ota_control_env.dataPacketSize >= OTA_BLE_DATA_PACKET_MAX_SIZE)?OTA_BLE_DATA_PACKET_MAX_SIZE:ota_control_env.dataPacketSize;
    }
    else
    {
        ota_control_env.dataPacketSize =
            (ota_control_env.dataPacketSize >= OTA_BT_DATA_PACKET_MAX_SIZE)?OTA_BT_DATA_PACKET_MAX_SIZE:ota_control_env.dataPacketSize;
    }

    OTA_START_RSP_T tRsp =
        {OTA_RSP_START, OTA_START_MAGIC_CODE, OTA_SW_VERSION, OTA_HW_VERSION,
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
    ota_control_env.transmitHander((uint8_t *)&packeType, sizeof(packeType));
}
#endif

/**
 * @brief Send the response to segement verification request
 *
 * @param isPass    false if failed and central will retransmit the former segment.
 *
 */
static void ota_control_send_segment_verification_response(bool isPass)
{
    TRACE(1,"Segment of image's verification pass status is %d (1:pass 0:failed)", isPass);
    OTA_RSP_SEGMENT_VERIFY_T tRsp =
        {OTA_RSP_SEGMENT_VERIFY, isPass};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}

enum
{
    OTA_RESULT_ERR_RECV_SIZE = 2,
    OTA_RESULT_ERR_FLASH_OFFSET,
    OTA_RESULT_ERR_SEG_VERIFY,
    OTA_RESULT_ERR_BREAKPOINT,
    OTA_RESULT_ERR_IMAGE_SIZE,
};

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

/*****need suport OTA_RSP_IMAGE_APPLY when app suport
static void ota_control_send_apply_response(uint8_t isApply)
{
    OTA_RSP_CONFIG_T tRsp = {OTA_RSP_IMAGE_APPLY, isApply};

    ota_control_env.transmitHander((uint8_t *)&tRsp, sizeof(tRsp));
}***/

/**
 * @brief Program the data in the data buffer to flash.
 *
 * @param ptrSource Pointer of the source data buffer to program.
 * @param lengthToBurn  Length of the data to program.
 * @param offsetInFlashToProgram    Offset in bytes in flash to program
 *
 */
static void ota_control_flush_data_to_flash(uint8_t* ptrSource, uint32_t lengthToBurn, uint32_t offsetInFlashToProgram)
{
    uint32_t lock;

    TRACE(2,"flush %d bytes to flash offset 0x%x", lengthToBurn, offsetInFlashToProgram);

    lock = int_lock();
    pmu_flash_write_config();

    uint32_t preBytes = (FLASH_SECTOR_SIZE_IN_BYTES - (offsetInFlashToProgram%FLASH_SECTOR_SIZE_IN_BYTES))%FLASH_SECTOR_SIZE_IN_BYTES;
    if (lengthToBurn < preBytes)
    {
        preBytes = lengthToBurn;
    }

    uint32_t middleBytes = 0;
    if (lengthToBurn > preBytes)
    {
       middleBytes = ((lengthToBurn - preBytes)/FLASH_SECTOR_SIZE_IN_BYTES*FLASH_SECTOR_SIZE_IN_BYTES);
    }
    uint32_t postBytes = 0;
    if (lengthToBurn > (preBytes + middleBytes))
    {
        postBytes = (offsetInFlashToProgram + lengthToBurn)%FLASH_SECTOR_SIZE_IN_BYTES;
    }

    TRACE(3,"Prebytes is %d middlebytes is %d postbytes is %d", preBytes, middleBytes, postBytes);

    if (preBytes > 0)
    {
        hal_norflash_write(HAL_FLASH_ID_0, offsetInFlashToProgram,
            ptrSource, preBytes);

#if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
        hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
            (uint32_t)(OTA_FLASH_LOGIC_ADDR + offsetInFlashToProgram),
            preBytes);
#endif

        ptrSource += preBytes;
        offsetInFlashToProgram += preBytes;
    }

    uint32_t sectorIndexInFlash = offsetInFlashToProgram/FLASH_SECTOR_SIZE_IN_BYTES;

    if (middleBytes > 0)
    {
        uint32_t sectorCntToProgram = middleBytes/FLASH_SECTOR_SIZE_IN_BYTES;
        for (uint32_t sector = 0;sector < sectorCntToProgram;sector++)
        {
            hal_norflash_erase(HAL_FLASH_ID_0, sectorIndexInFlash*FLASH_SECTOR_SIZE_IN_BYTES, FLASH_SECTOR_SIZE_IN_BYTES);
            hal_norflash_write(HAL_FLASH_ID_0, sectorIndexInFlash*FLASH_SECTOR_SIZE_IN_BYTES,
                ptrSource + sector*FLASH_SECTOR_SIZE_IN_BYTES, FLASH_SECTOR_SIZE_IN_BYTES);

#if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
            hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
                (uint32_t)(OTA_FLASH_LOGIC_ADDR + sectorIndexInFlash*FLASH_SECTOR_SIZE_IN_BYTES),
                FLASH_SECTOR_SIZE_IN_BYTES);
#endif

            sectorIndexInFlash++;
        }

        ptrSource += middleBytes;
    }

    if (postBytes > 0)
    {
        hal_norflash_erase(HAL_FLASH_ID_0, sectorIndexInFlash*FLASH_SECTOR_SIZE_IN_BYTES, FLASH_SECTOR_SIZE_IN_BYTES);
        hal_norflash_write(HAL_FLASH_ID_0, sectorIndexInFlash*FLASH_SECTOR_SIZE_IN_BYTES,
                ptrSource, postBytes);

    #if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
        hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
            (uint32_t)(OTA_FLASH_LOGIC_ADDR + sectorIndexInFlash*FLASH_SECTOR_SIZE_IN_BYTES),
            postBytes);
    #endif
    }

    pmu_flash_read_config();
    int_unlock(lock);
}

/**
 * ota_control_flush_data_to_flash() doesn't erase sector firstly on non sector boundary addresses,
 * so the erase_segment() function is supplemented.
 */
static void erase_segment(uint32_t addr)
{
    uint32_t bytes = addr & (FLASH_SECTOR_SIZE_IN_BYTES - 1);  // The number of bytes current address minus the previous sector boundary address.
    if(bytes)
    {
        uint32_t lock;
        lock = int_lock();
        pmu_flash_write_config();
        hal_norflash_read(HAL_FLASH_ID_0, addr, ota_control_env.dataBufferForBurning, bytes);
        hal_norflash_erase(HAL_FLASH_ID_0, addr, FLASH_SECTOR_SIZE_IN_BYTES);
        hal_norflash_write(HAL_FLASH_ID_0, addr, ota_control_env.dataBufferForBurning, bytes);
        pmu_flash_read_config();
        int_unlock(lock);
    }
}

#include "hal_wdt.h"

/**
 * @brief CRC check on the whole image
 *
 * @return true if the CRC check passes, otherwise, false.
 */
static bool ota_control_check_image_crc(void)
{
    uint32_t verifiedDataSize = 0;
    uint32_t crc32Value = 0;
    uint32_t verifiedBytes = 0;

    uint32_t startFlashAddr = OTA_FLASH_LOGIC_ADDR +
                              ota_control_env.dstFlashOffsetForNewImage;

    TRACE(1,"start word: 0x%x", *(uint32_t *)startFlashAddr);

    if (*(uint32_t *)startFlashAddr != NORMAL_BOOT)
    {
        return false;
    }
    else
    {
        uint32_t firstWord = 0xFFFFFFFF;
        crc32Value = crc32_c(0, (uint8_t *)&firstWord, 4);
        crc32Value = crc32_c(crc32Value,
                             (uint8_t *)(startFlashAddr + 4),
                             ota_control_env.totalImageSize - 4);

        TRACE(2,"Original CRC32 is 0x%x Confirmed CRC32 is 0x%x.", ota_control_env.crc32OfImage, crc32Value);
        if (crc32Value == ota_control_env.crc32OfImage)
        {
            return true;
        }
        else
        {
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

    TRACE(2,"Original CRC32 is 0x%x Confirmed CRC32 is 0x%x.", ota_control_env.crc32OfImage, crc32Value);
    if (crc32Value == ota_control_env.crc32OfImage)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void ota_execute_the_final_operation(void)
{
    if (ota_control_env.isPendingForReboot)
    {
        LOG_MSG(0,"upgrade successfully, systerm will reboot");

        pmu_reboot();
    }
}

void ota_check_and_reboot_to_use_new_image(void)
{
    if (ota_control_env.isPendingForReboot)
    {
        ota_execute_the_final_operation();
    }
#if IS_REBOOT_WHEN_OTA_FAILED
    else
    {
        pmu_reboot();
    }
#endif
}

bool ota_is_in_progress(void)
{
    return ota_control_env.isOTAInProgress;
}

void ota_data_transmission_done_callback(void)
{
    if (ota_control_env.leftSizeOfFlashContentToRead > 0)
    {
        uint32_t sizeToRead = (128 >
            ota_control_env.leftSizeOfFlashContentToRead)?
            ota_control_env.leftSizeOfFlashContentToRead:
            128;
        ota_control_env.bufForFlashReading[0] = OTA_FLASH_CONTENT_DATA;
        memcpy(&(ota_control_env.bufForFlashReading[1]),
            (uint8_t *)(OTA_FLASH_LOGIC_ADDR+ota_control_env.offsetInFlashToRead),
            sizeToRead);

        TRACE(2,"Send %d bytes at addr 0x%x", sizeToRead,
            ota_control_env.offsetInFlashToRead);
        ota_control_env.transmitHander(ota_control_env.bufForFlashReading,
            sizeToRead + 1);

        ota_control_env.leftSizeOfFlashContentToRead -= sizeToRead;
        ota_control_env.offsetInFlashToRead += sizeToRead;
    }
}

static void ota_control_sending_flash_content(OTA_READ_FLASH_CONTENT_REQ_T* pReq)
{
    OTA_READ_FLASH_CONTENT_RSP_T rsp = {OTA_READ_FLASH_CONTENT, true};

    if (pReq->isToStart)
    {
        TRACE(2,"Getreading flash content request start addr 0x%x size %d",
                    pReq->startAddr, pReq->lengthToRead);

        // check the sanity of the request
        if ((pReq->startAddr >= hal_norflash_get_flash_total_size(HAL_FLASH_ID_0)) ||
            ((pReq->startAddr + pReq->lengthToRead) >
            hal_norflash_get_flash_total_size(HAL_FLASH_ID_0)))
        {
            TRACE(3,"%s %d total:%d",__func__,__LINE__,hal_norflash_get_flash_total_size(HAL_FLASH_ID_0));
            rsp.isReadingReqHandledSuccessfully = false;
        }
        else
        {
            ota_control_env.offsetInFlashToRead = pReq->startAddr;
            ota_control_env.leftSizeOfFlashContentToRead = pReq->lengthToRead;
            TRACE(2,"Start sending flash content start addr 0x%x size %d",
                pReq->startAddr, pReq->lengthToRead);
        }
    }
    else
    {
        TRACE(0,"Get stop reading flash content request.");
        ota_control_env.leftSizeOfFlashContentToRead = 0;
    }
    TRACE(2,"%s %d",__func__,__LINE__);
    ota_control_env.transmitHander((uint8_t *)&rsp, sizeof(rsp));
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
    uint32_t lock;
    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_erase(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog, FLASH_SECTOR_SIZE_IN_BYTES);
    hal_norflash_write(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog, randomCode, sizeof(otaUpgradeLog.randomCode));
    pmu_flash_read_config();
    int_unlock(lock);
}

void ota_update_start_message(void)
{
    uint32_t lock;
    LOG_DBG(1,"[%s]", __func__);
    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_write(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog.totalImageSize, (uint8_t *)&ota_control_env.totalImageSize, sizeof(ota_control_env.totalImageSize));
    hal_norflash_write(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog.crc32OfImage, (uint8_t *)&ota_control_env.crc32OfImage, sizeof(ota_control_env.crc32OfImage));
    pmu_flash_read_config();
    int_unlock(lock);
}

void ota_get_start_message(void)
{
    ota_control_env.totalImageSize = otaUpgradeLog.totalImageSize;
    ota_control_env.crc32OfImage = otaUpgradeLog.crc32OfImage;
    LOG_DBG(3,"[%s] totalImageSize = 0x%x, crc32OfImage = 0x%x", __func__, ota_control_env.totalImageSize, ota_control_env.crc32OfImage);
}
void ota_upgradeSize_log(void)
{
    uint32_t lock;

    lock = int_lock();
    pmu_flash_write_config();

    if(++ota_control_env.i_log >= sizeof(otaUpgradeLog.upgradeSize)/(sizeof(uint32_t)/sizeof(uint8_t)))
    {
        ota_control_env.i_log = 0;
        hal_norflash_read(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog, ota_control_env.dataBufferForBurning, OTAUPLOG_HEADSIZE);
        hal_norflash_erase(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog, FLASH_SECTOR_SIZE_IN_BYTES);
        hal_norflash_write(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog, ota_control_env.dataBufferForBurning, OTAUPLOG_HEADSIZE);
    }

    hal_norflash_write(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog.upgradeSize[ota_control_env.i_log],
                    (uint8_t*)&ota_control_env.alreadyReceivedDataSizeOfImage, 4);

    TRACE(3,"{i_log: %d, RecSize: 0x%x, FlashWrSize: 0x%x}", ota_control_env.i_log, ota_control_env.alreadyReceivedDataSizeOfImage, otaUpgradeLog.upgradeSize[ota_control_env.i_log]);

    pmu_flash_read_config();
    int_unlock(lock);
}

void ota_upgradeLog_destroy(void)
{
    uint32_t lock;
    lock = int_lock();
    ota_control_env.resume_at_breakpoint = false;
    pmu_flash_write_config();
    hal_norflash_erase(HAL_FLASH_ID_0, (uint32_t)&otaUpgradeLog, FLASH_SECTOR_SIZE_IN_BYTES);
    pmu_flash_read_config();
    int_unlock(lock);

    TRACE(0,"Destroyed upgrade log in flash.");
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

    TRACE(1,"ota_control_env.i_log: %d", ota_control_env.i_log);
    return ota_control_env.breakPoint;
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

#define IMAGE_RECV_FLASH_CHECK       1  // It's best to turn it on durning development and not a big deal off in the release.
#if DUAL_IMAGE_COPY_ENABLED
#define MAX_IMAGE_SIZE              ((uint32_t)(NEW_IMAGE_FLASH_OFFSET - OTA_CODE_OFFSET))
#else
#define MAX_IMAGE_SIZE              ((uint32_t)(FLASH_SIZE - OTA_CODE_OFFSET))
#endif
#define MIN_SEG_ALIGN               256

void ota_handle_received_data(OtaBuffer *otaBuf, bool isViaBle)
{
    uint8_t typeCode = otaBuf->buf[0];

    switch (typeCode)
    {
        case OTA_DATA_PACKET:
        {
            if (!ota_control_env.isOTAInProgress)
            {
                ota_control_send_result_response(false);
                return;
            }

            uint8_t* rawDataPtr = &otaBuf->buf[1];

            uint32_t rawDataSize = otaBuf->count - 1;
            TRACE(1,"Received image data size %d", rawDataSize);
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
                TRACE(1,"offsetInDataBufferForBurning is %d", ota_control_env.offsetInDataBufferForBurning);
                if (OTA_DATA_BUFFER_SIZE_FOR_BURNING <= ota_control_env.offsetInDataBufferForBurning)
                {
                    TRACE(0,"Program the image to flash.");

                    #if (IMAGE_RECV_FLASH_CHECK == 1)
                    if((ota_control_env.offsetInFlashToProgram - ota_control_env.dstFlashOffsetForNewImage > ota_control_env.totalImageSize) ||
                        (ota_control_env.totalImageSize > MAX_IMAGE_SIZE) ||
                        (ota_control_env.offsetInFlashToProgram & (MIN_SEG_ALIGN - 1)))
                    {
                        TRACE(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                        TRACE(0," ota_control_env(.offsetInFlashToProgram - .dstFlashOffsetForNewImage >= .totalImageSize)");
                        TRACE(1," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                        TRACE(0," or .offsetInFlashToProgram isn't segment aligned");
                        TRACE(3,".offsetInFlashToProgram:0x%x  .dstFlashOffsetForNewImage:0x%x  .totalImageSize:%d", ota_control_env.offsetInFlashToProgram, ota_control_env.dstFlashOffsetForNewImage, ota_control_env.totalImageSize);
                        //ota_upgradeLog_destroy();  // In order to reduce unnecessary erasures and retransmissions we don't imeediately destory the log but reset ota, because a boundary check is performed before flashing and if there is really wrong we'll catch when an image CRC32 check finally.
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
            TRACE(1,"Image already received %d", ota_control_env.alreadyReceivedDataSizeOfImage);

            #if (IMAGE_RECV_FLASH_CHECK == 1)
            if((ota_control_env.alreadyReceivedDataSizeOfImage > ota_control_env.totalImageSize) ||
                (ota_control_env.totalImageSize > MAX_IMAGE_SIZE))
            {
                TRACE(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                TRACE(0," ota_control_env(.alreadyReceivedDataSizeOfImage > .totalImageSize)");
                TRACE(1," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                TRACE(2,".alreadyReceivedDataSizeOfImage:%d  .totalImageSize:%d", ota_control_env.alreadyReceivedDataSizeOfImage, ota_control_env.totalImageSize);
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
            #define MAX_SEG_VERIFY_RETEY    3
            static uint32_t seg_verify_retry = MAX_SEG_VERIFY_RETEY;

            OTA_CONTROL_SEGMENT_VERIFY_T* ptVerifyCmd = (OTA_CONTROL_SEGMENT_VERIFY_T *)(otaBuf->buf);

            if((ota_control_env.offsetInDataBufferForBurning == 0) &&
                (ota_control_env.alreadyReceivedDataSizeOfImage == ota_control_env.offsetOfImageOfCurrentSegment))
            {
                //there is no new data, it is app resend 82 cmd
                TRACE(0,"resend 82 cmd, CRC32 of the segement:0x%x, received num:0x%x",
                    ota_control_env.crc32OfSegment, ptVerifyCmd->crc32OfSegment);
                if((OTA_START_MAGIC_CODE == ptVerifyCmd->magicCode) &&
                    (ptVerifyCmd->crc32OfSegment == ota_control_env.crc32OfSegment)){
                    ota_control_send_segment_verification_response(true);
                }else{
                    ota_control_send_segment_verification_response(false);
                }
                break;
            }

            #if (IMAGE_RECV_FLASH_CHECK == 1)
            if((ota_control_env.offsetInFlashToProgram - ota_control_env.dstFlashOffsetForNewImage > ota_control_env.totalImageSize) ||
                (ota_control_env.totalImageSize > MAX_IMAGE_SIZE) ||
                (ota_control_env.offsetInFlashToProgram & (MIN_SEG_ALIGN - 1)))
            {
                TRACE(0,"ERROR: IMAGE_RECV_FLASH_CHECK");
                TRACE(0," ota_control_env(.offsetInFlashToProgram - .dstFlashOffsetForNewImage >= .totalImageSize)");
                TRACE(1," or (ota_control_env.totalImageSize > %d)", MAX_IMAGE_SIZE);
                TRACE(0," or .offsetInFlashToProgram isn't segment aligned");
                TRACE(3,".offsetInFlashToProgram:0x%x  .dstFlashOffsetForNewImage:0x%x  .totalImageSize:%d", ota_control_env.offsetInFlashToProgram, ota_control_env.dstFlashOffsetForNewImage, ota_control_env.totalImageSize);
                //ota_upgradeLog_destroy();  // In order to reduce unnecessary erasures and retransmissions we don't imeediately destory the log but reset ota, because a boundary check is performed before flashing and if there is really wrong we'll catch when an image CRC32 check finally.
                ota_control_send_result_response(OTA_RESULT_ERR_FLASH_OFFSET);
                return;
            }
            #endif

            ota_control_flush_data_to_flash(ota_control_env.dataBufferForBurning, ota_control_env.offsetInDataBufferForBurning,
                    ota_control_env.offsetInFlashToProgram);
            ota_control_env.offsetInFlashToProgram += ota_control_env.offsetInDataBufferForBurning;
            ota_control_env.offsetInDataBufferForBurning = 0;

            TRACE(0,"Calculate the crc32 of the segment.");

            uint32_t startFlashAddr = OTA_FLASH_LOGIC_ADDR +
            ota_control_env.dstFlashOffsetForNewImage + ota_control_env.offsetOfImageOfCurrentSegment;
            uint32_t lengthToDoCrcCheck = ota_control_env.alreadyReceivedDataSizeOfImage-ota_control_env.offsetOfImageOfCurrentSegment;

#if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
            hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
                (uint32_t)startFlashAddr,
                lengthToDoCrcCheck);
#endif

            ota_control_env.crc32OfSegment = crc32_c(0, (uint8_t *)(startFlashAddr), lengthToDoCrcCheck);
            TRACE(1,"CRC32 of the segement is 0x%x", ota_control_env.crc32OfSegment);

            if ((OTA_START_MAGIC_CODE == ptVerifyCmd->magicCode) &&
                (ptVerifyCmd->crc32OfSegment == ota_control_env.crc32OfSegment))
            {
                ota_control_send_segment_verification_response(true);
                ota_control_env.isOTAInProgress = true;

                ota_upgradeSize_log();
                seg_verify_retry = MAX_SEG_VERIFY_RETEY;

                // backup of the information in case the verification of current segment failed
                ota_control_env.offsetInFlashOfCurrentSegment = ota_control_env.offsetInFlashToProgram;
                ota_control_env.offsetOfImageOfCurrentSegment = ota_control_env.alreadyReceivedDataSizeOfImage;
            }
            else
            {
                if(--seg_verify_retry == 0)
                {
                    seg_verify_retry = MAX_SEG_VERIFY_RETEY;

                    TRACE(0,"ERROR: segment verification retry too much!");
                    ota_upgradeLog_destroy();  // Yes, destory it and retransmit the entire image.
                    ota_control_send_result_response(OTA_RESULT_ERR_SEG_VERIFY);
                    return;
                }

                erase_segment(startFlashAddr);

                // restore the offset
                ota_control_env.offsetInFlashToProgram = ota_control_env.offsetInFlashOfCurrentSegment;
                ota_control_env.alreadyReceivedDataSizeOfImage = ota_control_env.offsetOfImageOfCurrentSegment;
                ota_control_send_segment_verification_response(false);
            }

            // reset the CRC32 value of the segment
            ota_control_env.crc32OfSegment = 0;

            // reset the data buffer
            TRACE(2,"total size is %d already received %d", ota_control_env.totalImageSize,
                ota_control_env.alreadyReceivedDataSizeOfImage);

            break;
        }
        case OTA_COMMAND_START:
        {
            OTA_CONTROL_START_T* ptStart = (OTA_CONTROL_START_T *)(otaBuf->buf);
            if (OTA_START_MAGIC_CODE == ptStart->magicCode)
            {
                TRACE(0,"Receive command start request:");
                ota_control_reset_env();
                ota_control_env.totalImageSize = ptStart->imageSize;
                ota_control_env.crc32OfImage = ptStart->crc32OfImage;
                ota_control_env.isOTAInProgress = true;

                ota_control_env.AlreadyReceivedConfigurationLength = 0;

                TRACE(2,"Image size is 0x%x, crc32 of image is 0x%x",
                    ota_control_env.totalImageSize, ota_control_env.crc32OfImage);

            //#if !DUAL_IMAGE_COPY_ENABLED
            //if(ota_control_env.resume_at_breakpoint == false)
            //    app_magic_destroy();
            //#endif

                ota_update_start_message();
                ota_control_send_start_response(isViaBle);
            }
            break;
        }
        case OTA_COMMAND_RESUME_VERIFY:
        {
            OTA_CONTROL_RESUME_VERIFY_T* ptStart = (OTA_CONTROL_RESUME_VERIFY_T *)(otaBuf->buf);

            if (OTA_START_MAGIC_CODE == ptStart->magicCode)
            {
                uint32_t breakPoint;
                uint8_t *randomCode = ota_control_env.dataBufferForBurning;
                memset(randomCode, 0, sizeof(otaUpgradeLog.randomCode));

                TRACE(0,"Receive command resuming verification:");
                if(ptStart->crc32 != crc32_c(0, ptStart->randomCode, sizeof(ptStart->randomCode) + sizeof(ptStart->segmentSize)))
                {
                    breakPoint = -1;
                    TRACE(0,"Resuming verification crc32 check fail.");
                    goto resume_response;
                }
                TRACE(0,"Resuming verification crc32 check pass.");

                TRACE(1,"Receive segment size 0x%x.", ptStart->segmentSize);

                TRACE(0,"Receive random code:");
                DUMP8("%02x ", ptStart->randomCode, sizeof(otaUpgradeLog.randomCode));

                TRACE(0,"Device's random code:");
                DUMP8("%02x ", otaUpgradeLog.randomCode, sizeof(otaUpgradeLog.randomCode));

                breakPoint = get_upgradeSize_log();
                if(breakPoint & (MIN_SEG_ALIGN - 1))  // Minimum segment alignment.
                {
                    TRACE(1,"Breakpoint:0x%x isn't minimum segment alignment!", breakPoint);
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
                        ota_control_env.isOTAInProgress = true;
                        ota_get_start_message();
                        TRACE(1,"OTA can resume. Resuming from the breakpoint at: 0x%x.", breakPoint);
                    }
                    else
                    {
                        TRACE(1,"OTA can't resume because the randomCode is inconsistent. [breakPoint: 0x%x]", breakPoint);

                        breakPoint = ota_control_env.breakPoint = ota_control_env.resume_at_breakpoint = 0;
                    }
                }
                if(breakPoint == 0)
                {
                    TRACE(1,"OTA resume none. Generate new random code for the new transmisson now. [breakPoint: 0x%x]", breakPoint);
                    for(uint32_t i = 0; i < sizeof(otaUpgradeLog.randomCode); i++)
                    {
                        set_rand_seed(hal_sys_timer_get());
                        randomCode[i] = get_rand();
                        DelayMs(1);
                    }

                    ota_randomCode_log(randomCode);

                    TRACE(0,"New random code:");
                    DUMP8("%02x ", randomCode, sizeof(otaUpgradeLog.randomCode));
                }

            resume_response:
                ota_control_send_resume_response(breakPoint, randomCode);
            }
            break;
        }
        case OTA_COMMAND_CONFIG_OTA:
        {
            OTA_FLOW_CONFIGURATION_T* ptConfig = (OTA_FLOW_CONFIGURATION_T *)&(ota_control_env.configuration);
            memcpy((uint8_t *)ptConfig + ota_control_env.AlreadyReceivedConfigurationLength,
                &(otaBuf->buf[1]), otaBuf->count - 1);

            ota_control_env.AlreadyReceivedConfigurationLength += (otaBuf->count - 1);
            if ((ptConfig->lengthOfFollowingData + 4) <= ota_control_env.AlreadyReceivedConfigurationLength)
            {
                TRACE(1,"lengthOfFollowingData 0x%x", ptConfig->lengthOfFollowingData);
                TRACE(1,"startLocationToWriteImage 0x%x", ptConfig->startLocationToWriteImage);
                TRACE(1,"isToClearUserData %d", ptConfig->isToClearUserData);
                TRACE(1,"isToRenameBT %d", ptConfig->isToRenameBT);
                TRACE(1,"isToRenameBLE %d", ptConfig->isToRenameBLE);
                TRACE(1,"isToUpdateBTAddr %d", ptConfig->isToUpdateBTAddr);
                TRACE(1,"isToUpdateBLEAddr %d", ptConfig->isToUpdateBLEAddr);
                TRACE(0,"New BT name:");
                DUMP8("0x%02x ", ptConfig->newBTName, NAME_LENGTH);
                TRACE(0,"New BLE name:");
                DUMP8("0x%02x ", ptConfig->newBLEName, NAME_LENGTH);
                TRACE(0,"New BT addr:");
                DUMP8("0x%02x ", ptConfig->newBTAddr, BT_ADDR_OUTPUT_PRINT_NUM);
                TRACE(0,"New BLE addr:");
                DUMP8("0x%02x ", ptConfig->newBLEAddr, BT_ADDR_OUTPUT_PRINT_NUM);
                TRACE(1,"crcOfConfiguration 0x%x", ptConfig->crcOfConfiguration);

                // check CRC
                if (ptConfig->crcOfConfiguration == crc32_c(0, (uint8_t *)ptConfig, sizeof(OTA_FLOW_CONFIGURATION_T) - sizeof(uint32_t)))
                {
                    if(ota_control_env.totalImageSize > MAX_IMAGE_SIZE)
                    {
                        TRACE(2,"ImageSize 0x%x greater than 0x%x! Terminate the upgrade.", ota_control_env.totalImageSize, MAX_IMAGE_SIZE);
                        ota_control_send_result_response(OTA_RESULT_ERR_IMAGE_SIZE);
                        return;
                    }

                    if(ota_control_env.breakPoint > ota_control_env.totalImageSize)
                    {
                        ota_upgradeLog_destroy();  // Error in log, we'd better try to retransmit the entire image.
                        ota_control_send_result_response(OTA_RESULT_ERR_BREAKPOINT);
                        return;
                    }

#if !DUAL_IMAGE_COPY_ENABLED
                if(ota_control_env.configuration.startLocationToWriteImage < OTA_FLASH_OFFSET_OF_IMAGE)
                {
                    TRACE(0,"Wrong Start Location. Check OTA_FLASH_OFFSET of Update Image!");
                    TRACE(1,"startLocationToWriteImage = 0x%x", ota_control_env.configuration.startLocationToWriteImage);
                    TRACE(1,"OTA_FLASH_OFFSET_OF_IMAGE = 0x%x", OTA_FLASH_OFFSET_OF_IMAGE);
                    ota_control_send_result_response(OTA_RESULT_ERR_IMAGE_SIZE);
                    return;
                }

                    ota_control_env.offsetInFlashToProgram =
                        ota_control_env.configuration.startLocationToWriteImage;
                #else
                    ota_control_env.offsetInFlashToProgram = new_image_copy_flash_offset;
                #endif
                    ota_control_env.offsetInFlashOfCurrentSegment = ota_control_env.offsetInFlashToProgram;
                    ota_control_env.dstFlashOffsetForNewImage = ota_control_env.offsetInFlashOfCurrentSegment;

                    if(ota_control_env.resume_at_breakpoint == true)
                    {
                        ota_control_env.alreadyReceivedDataSizeOfImage = ota_control_env.breakPoint;
                        ota_control_env.offsetOfImageOfCurrentSegment = ota_control_env.alreadyReceivedDataSizeOfImage;
                        ota_control_env.offsetInFlashOfCurrentSegment = ota_control_env.dstFlashOffsetForNewImage + ota_control_env.offsetOfImageOfCurrentSegment;
                        ota_control_env.offsetInFlashToProgram = ota_control_env.offsetInFlashOfCurrentSegment;
                    }

                    TRACE(0,"OTA config pass.");

                    TRACE(1,"Start writing the received image to flash offset 0x%x", ota_control_env.offsetInFlashToProgram);

                    #if OTA_ERASE_IMAGE_FLASH_FIRST
                    // The app image flash is erased first for each non resume upgrade.
                    if(ota_control_env.resume_at_breakpoint == false)
                        erase_image_sectors(OTA_FLASH_LOGIC_ADDR + ota_control_env.offsetInFlashToProgram, ota_control_env.totalImageSize);
                    #endif

                    ota_control_send_configuration_response(true);
                }
                else
                {
                    TRACE(0,"OTA config failed.");
                    ota_control_send_configuration_response(false);
                }
            }
            break;
        }
        case OTA_COMMON_GET_OTA_RESULT:
        {
            // check whether all image data have been received
            if (ota_control_env.alreadyReceivedDataSizeOfImage == ota_control_env.totalImageSize)
            {
                TRACE(0,"The final image programming and crc32 check.");

                // flush the remaining data to flash
                ota_control_flush_data_to_flash(ota_control_env.dataBufferForBurning, ota_control_env.offsetInDataBufferForBurning,
                    ota_control_env.offsetInFlashToProgram);

                // update the magic code of the application image
                app_update_magic_number_of_app_image(NORMAL_BOOT);

                // check the crc32 of the image
                bool ret = ota_control_check_image_crc();

                if (ret)
                {
#if !DUAL_IMAGE_COPY_ENABLED
                    app_update_magic_number(NORMAL_BOOT);
                    uint32_t bootmode = hal_sw_bootmode_get();
                    if (bootmode & HAL_SW_BOOTMODE_ENTER_HIDE_BOOT)
                        hal_sw_bootmode_clear(HAL_SW_BOOTMODE_ENTER_HIDE_BOOT);
#else
                    FLASH_OTA_BOOT_INFO_T otaBootInfo = {
                             COPY_NEW_IMAGE,
                             ota_control_env.totalImageSize,
                             ota_control_env.crc32OfImage
                    };
                    app_update_ota_boot_info(&otaBootInfo);
#endif
                    ota_update_userdata_pool();
                    TRACE(0,"Whole image verification pass.");
                    ota_control_env.isPendingForReboot = true;
                    ota_reset_timer(OTA_WD_PING_PERIOD_IN_SECONDS*1000);
                    ota_control_send_result_response(ret);
                }
                else
                {
                    ota_control_send_result_response(ret);
                    TRACE(0,"Whole image verification failed.");
                    ota_control_reset_env();

                }

                ota_upgradeLog_destroy();
            }
            else
            {
                TRACE(0,"Whole image verification not ready.");
                ota_control_send_result_response(false);
            }
            break;
        }
        case OTA_READ_FLASH_CONTENT:
        {
            ota_control_sending_flash_content((OTA_READ_FLASH_CONTENT_REQ_T*)otaBuf->buf);
            break;
        }
        //case OTA_COMMAND_IMAGE_APPLY:
        //{
        //    if(ota_control_env.isPendingForReboot)
        //    {
        //        ota_reset_timer(OTA_WD_PING_PERIOD_IN_SECONDS*1000);
        //        ota_control_send_apply_response(1);
        //    }
        //    else
        //    {
        //        ota_control_send_apply_response(0);
        //    }
        //}
        default:
            break;
    }
}

#else

static void ota_rebuild_nv(void);

static uint8_t ota_chksum (uint8_t* buf, uint8_t sz)
{
    uint8_t chksum = 0;
    uint8_t i = 0;

    while (i < sz) {
        chksum ^= buf[i++];
    }

    return (uint8_t)(~chksum);
}

/*----------------------------------------------------------------------------*
 *  NAME
 *      ota_burn_prepare
 *
 *  DESCRIPTION
 *      Erase the flash defore burn
 *
 *  PARAMETERS
 *      addr: erase address
 *      len:  erase length
 *
 *  RETURNS
 *      OTA_ERR_ERASE_FLSH:  erase flash failed
 *      OTA_ERR_NONE:  erase flash successful
 *---------------------------------------------------------------------------*/
static uint8_t ota_burn_prepare(uint32_t addr, uint32_t len)
{
    uint32_t erase_len = len;
    uint32_t burn_addr = addr;
    uint8_t ret;
    uint32_t lock;

    UNUSED(ret);
    LOG_FUNC_IN();

    LOG_DBG(2,"erase addr: 0x%x, erase len: %d", burn_addr, erase_len);


    lock = int_lock();
    pmu_flash_write_config();
    ret = hal_norflash_erase(HAL_FLASH_ID_0, burn_addr, erase_len);
    LOG_DBG(1,"-> erase [%d]", ret);
    pmu_flash_read_config();
    int_unlock(lock);


    gOtaCtr.burn_addr = burn_addr;

    gOtaCtr.burn_step = OTA_BURN_DATA;

    LOG_FUNC_OUT();

    return OTA_ERR_NONE;
}

/*----------------------------------------------------------------------------*
 *  NAME
 *      ota_burn_data
 *
 *  DESCRIPTION
 *      Write the data to flash
 *
 *  PARAMETERS
 *      data: burn data
 *      len:  data length
 *
 *  RETURNS
 *      OTA_ERR_BURN_FLSH:  burn data faild
 *      OTA_ERR_NONE:  burn data successful
 *---------------------------------------------------------------------------*/
uint8_t ota_burn_data(uint8_t* data, uint32_t len)
{
    uint32_t burn_addr = gOtaCtr.burn_addr;
    uint32_t calc_crc1, calc_crc2;
    uint8_t rdata[2048] = {0,};
    uint8_t tryTimes = 3;
    uint32_t lock;

    LOG_FUNC_IN();

    LOG_MSG(2,"burn_addr: 0x%x, len: %d", burn_addr, len);

    calc_crc1 = crc32_c(0, data, len);

    LOG_DBG(3,"func: %s, len: %d, calc_crc1: %d\n", __func__, len, calc_crc1);

    do {
        lock = int_lock();
        pmu_flash_write_config();
        hal_norflash_write(HAL_FLASH_ID_0, burn_addr, data, len);
        pmu_flash_read_config();
        int_unlock(lock);
        memcpy(rdata, (uint8_t *)burn_addr, len);

        calc_crc2 = crc32_c(0, rdata, len);
        if (calc_crc2 == calc_crc1)
        {

            break;
        }

        LOG_DBG(1,"calc_crc2: %d\n", calc_crc2);

        tryTimes--;
        if (tryTimes == 0)
        {
            LOG_ERR(0,"-> burn data faild");

            return OTA_ERR_BURN_FLSH;
        }
    }while(1);

    LOG_MSG(0,"-> burn data successful");

    LOG_FUNC_OUT();

    return OTA_ERR_NONE;
}

/*----------------------------------------------------------------------------*
 *  NAME
 *      ota_handle_rx_data
 *
 *  DESCRIPTION
 *      Handle the received data, If the received queue length equal to WRITE_LEN_UNIT
 *      Start burning
 *
 *  PARAMETERS
 *      otaBuf: ota data buffer
 *
 *  RETURNS
 *      OTA_ERR_BURN_FLSH:  burn data faild
 *      OTA_ERR_NONE:  handle rx data successful
 *---------------------------------------------------------------------------*/
uint8_t ota_handle_rx_data(OtaBuffer *otaBuf)
{
    uint8_t prefix, type, cmd, ret, calc_chksum, real_chksum;
    uint32_t real_crc, calc_crc, len;
    uint16_t sz, packetSeq, packetNum;
    uint8_t* pbuf;
    uint8_t* pbufPtr;
    static uint8_t flag = 1;

    UNUSED(cmd);
    LOG_FUNC_IN();

    pbuf = otaBuf->buf;
    sz = otaBuf->count;

    if (8 == sz)
    {
        uint32_t* ptrWord = (uint32_t *)pbuf;
        if ((MAGIC_CODE_TO_ENTER_OTA_MODE_LOW_WORD == ptrWord[0]) &&
            (MAGIC_CODE_TO_ENTER_OTA_MODE_HIGH_WORD == ptrWord[1]))
        {
            return OTA_ALREADY_IN_OTA_MODE;
        }
    }

    prefix = pbuf[OTA_PREFIX_OFFSET];
    type = pbuf[OTA_TYPE_OFFSET];

    if (sz < 32)
        LOG_DUMP("%02x", pbuf, sz);
    else
        LOG_DUMP("%02x", pbuf, 32);

    LOG_DBG(3,"%s, prefix: %x, type: %x", __func__, prefix, type);

    if ((prefix != OTA_PREFIX) || (type != OTA_TYPE))
    {
        LOG_ERR(0,"check message head failed");

        return OTA_ERR_MSG_HEAD;
    }

    pbufPtr = pbuf + OTA_PAC_NUM_OFFSET;
    STREAM_TO_UINT16(packetNum, pbufPtr);

    pbufPtr = pbuf + OTA_LEN_OFFSET;
    STREAM_TO_UINT32(len, pbufPtr);

    pbufPtr = pbuf + OTA_CRC_OFFSET;
    STREAM_TO_UINT32(real_crc, pbufPtr);

    pbufPtr = pbuf + OTA_SEQ_OFFSET;
    STREAM_TO_UINT16(packetSeq, pbufPtr);


    real_chksum = pbuf[OTA_CHECK_SUM_OFFSET];

    LOG_MSG(5,"len: %d, cur_chksum: %x, real_crc: %d, packetSeq: %d, packetNum: %d", \
             len, real_chksum, real_crc, packetSeq, packetNum);

    calc_chksum = ota_chksum(pbuf, BURN_DATA_MSG_HEAD_LEN - 1);

    if (calc_chksum != real_chksum)
    {
        LOG_ERR(2,"-> check sum unmatched: %x - %x", calc_chksum, real_chksum);
        return OTA_ERR_CHECKSUM;
    }
    else
    {
        calc_crc = crc32_c(0, pbuf + BURN_DATA_MSG_HEAD_LEN, len);
        if (calc_crc != real_crc)
        {
            LOG_ERR(2,"-> CRC unmatched: %x - %x", calc_crc, real_crc);
            return OTA_ERR_DATA_CRC;
        }

        // reset everything
        if (0 == packetSeq)
        {
            gOtaCtr.cur_seq = 0;

            gOtaCtr.burn_addr = OTA_FLASH_ENTRY_OFFSET;
            gOtaCtr.burn_data_offset = 0;
            gOtaCtr.burn_total_len = 0;
            gOtaCtr.burn_count = 0;
        }

        if (gOtaCtr.cur_seq != packetSeq)
        {
            LOG_MSG(0,"Packet missing happens!");
            return OTA_ERR_PACKET_MISSING;
        }

        gOtaCtr.cur_seq = packetSeq + 1;

        memcpy(gOtaCtr.burn_data + gOtaCtr.burn_data_offset, pbuf + BURN_DATA_MSG_HEAD_LEN, len);
        gOtaCtr.burn_data_offset += len;
        gOtaCtr.burn_total_len += len;

        LOG_DBG(2,"burn_data_offset: %d, burn_total_len: %d", gOtaCtr.burn_data_offset, gOtaCtr.burn_total_len);

        /* packetSeq + 1 == packetNum means last package */

        if (gOtaCtr.burn_total_len == WRITE_LEN_UNIT || packetSeq + 1 == packetNum)
        {
            gOtaCtr.burn_count++;

            LOG_MSG(1,"burn data is ok, writing..., burn_count: %d", gOtaCtr.burn_count);

            if (flag) {
                flag = 0;
                app_magic_destroy();
            }

            if (gOtaCtr.burn_count % 2 == 1)
            {
                ret = ota_burn_prepare(gOtaCtr.burn_addr, ERACE_LEN_UNIT);
                if (ret != OTA_ERR_NONE)
                {
                    LOG_ERR(0,"ota burn prepare failed");
                    return OTA_ERR_BURN_PREPARE;
                }
            }

            ret = ota_burn_data(gOtaCtr.burn_data, WRITE_LEN_UNIT);
            if (ret == OTA_ERR_NONE)
            {
                gOtaCtr.burn_addr += WRITE_LEN_UNIT;
                LOG_MSG(1,"next burn addr: 0x%x",gOtaCtr.burn_addr);
            }
            else
            {
                LOG_ERR(0,"ota burn failed");
                return OTA_ERR_BURN_FLSH;
            }

            if (packetSeq + 1 == packetNum)
            {
                LOG_MSG(0,"-> ota burn finished");
                app_update_magic_number(NORMAL_BOOT);

                DelayS(1);
                ota_rebuild_nv();

                LOG_MSG(0,"upgrade successfully, systerm will shutdown");
                DelayS(2);

                pmu_reboot();
            }

            memset(gOtaCtr.burn_data, 0, WRITE_LEN_UNIT);
            gOtaCtr.burn_data_offset = 0;
            gOtaCtr.burn_total_len = 0;
        }
    }

    LOG_FUNC_OUT();

    return OTA_ERR_NONE;
}

static void ota_rebuild_nv(void)
{
    uint32_t lock;
    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_erase(HAL_FLASH_ID_0,(uint32_t)__userdata_start,FLASH_SECTOR_SIZE_IN_BYTES);
    int_unlock(lock);
}


#endif // #if (OTA_SPEC_VERSION > 1)

void app_update_magic_number(uint32_t newMagicNumber)
{
    uint32_t lock;

    uint32_t addr = (uint32_t)&otaBootInfoInFlash;

    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_erase(HAL_FLASH_ID_0, addr, FLASH_SECTOR_SIZE_IN_BYTES);
    hal_norflash_write(HAL_FLASH_ID_0, addr, (uint8_t*)(&newMagicNumber), 4);
    pmu_flash_read_config();
    int_unlock(lock);

#if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
        (uint32_t)addr,
        4);
#endif
}

static void app_update_magic_number_of_app_image(uint32_t newMagicNumber)
{
    uint32_t lock;

    uint32_t startFlashAddr = OTA_FLASH_LOGIC_ADDR +
            ota_control_env.dstFlashOffsetForNewImage;

    memcpy(ota_control_env.dataBufferForBurning, (uint8_t *)startFlashAddr,
        FLASH_SECTOR_SIZE_IN_BYTES);


    *(uint32_t *)ota_control_env.dataBufferForBurning = newMagicNumber;

    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_erase(HAL_FLASH_ID_0, ota_control_env.dstFlashOffsetForNewImage,
        FLASH_SECTOR_SIZE_IN_BYTES);
    hal_norflash_write(HAL_FLASH_ID_0, ota_control_env.dstFlashOffsetForNewImage,
        ota_control_env.dataBufferForBurning, FLASH_SECTOR_SIZE_IN_BYTES);
    pmu_flash_read_config();
    int_unlock(lock);

#if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
        startFlashAddr,
        FLASH_SECTOR_SIZE_IN_BYTES);
#endif
}
/*
static void app_update_magic_number_by_address(uint32_t newMagicNumber, uint32_t flash_address)
{
    uint32_t lock;

    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_write(HAL_FLASH_ID_0, flash_address, (uint8_t*)(&newMagicNumber), 4);
    pmu_flash_read_config();
    int_unlock(lock);

#if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
        (uint32_t)addr,
        4);
#endif
}
*/
#if 0
static void app_magic_destroy(void)
{
    uint32_t lock;
    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_erase(HAL_FLASH_ID_0, (uint32_t)&otaBootInfoInFlash, FLASH_SECTOR_SIZE_IN_BYTES);
    pmu_flash_read_config();
    int_unlock(lock);
}
#endif

uint32_t app_get_magic_number(void)
{
    uint32_t magic;

    magic = (uint32_t)&otaBootInfoInFlash;

    // First read (and also flush the controller prefetch buffer)
    *(volatile uint32_t *)(magic + 0x400);

    return *(volatile uint32_t *)magic;
}

uint32_t app_get_new_image_offset(void)
{
    return otaBootInfoInFlash.newImageFlashOffset;
}

uint32_t app_get_image_size(void)
{
    return otaBootInfoInFlash.imageSize;
}

#if DUAL_IMAGE_COPY_ENABLED
static void app_update_ota_boot_info(FLASH_OTA_BOOT_INFO_T* otaBootInfo)
{
    uint32_t lock;

    if (BOOT_WORD_B == otaBootInfoInFlash.boot_word)
    {
        otaBootInfo->boot_word = BOOT_WORD_A;
        otaBootInfo->newImageFlashOffset = OTA_CODE_OFFSET;
    }
    else
    {
        otaBootInfo->boot_word = BOOT_WORD_B;
        otaBootInfo->newImageFlashOffset = NEW_IMAGE_FLASH_OFFSET;
    }
    lock = int_lock();
    pmu_flash_write_config();
    hal_norflash_erase(HAL_FLASH_ID_0, (uint32_t)&(otaBootInfoInFlash), FLASH_SECTOR_SIZE_IN_BYTES);
    hal_norflash_write(HAL_FLASH_ID_0, (uint32_t)&(otaBootInfoInFlash), (uint8_t*)otaBootInfo, sizeof(FLASH_OTA_BOOT_INFO_T));
    pmu_flash_read_config();

    int_unlock(lock);
}

void app_copy_new_image(uint32_t srcFlashOffset, uint32_t dstFlashOffset)
{
    FLASH_OTA_BOOT_INFO_T otaBootInfo;
    memcpy((uint8_t *)&otaBootInfo, (uint8_t *)&otaBootInfoInFlash, sizeof(FLASH_OTA_BOOT_INFO_T));

    TRACE(0,"ota boot info is:");
    DUMP8("0x%02x ", (uint8_t *)&otaBootInfoInFlash, sizeof(FLASH_OTA_BOOT_INFO_T));

    uint32_t copiedDataSize = 0;
#ifdef __CRC16__
uint32_t crcValue = 0xFFFF;
#else
uint32_t crcValue = 0;
#endif
    uint32_t bytesToCopy = 0;
    uint32_t lock;

#ifdef __WATCHER_DOG_RESET__
    uint32_t copiedDataSizeSinceLastWdPing = 0;
    uint32_t erasedDataSizeSinceLastWdPing = 0;
#endif

    while (copiedDataSize < otaBootInfo.imageSize)
    {
        if (otaBootInfo.imageSize - copiedDataSize > OTA_DATA_BUFFER_SIZE_FOR_BURNING)
        {
            bytesToCopy = OTA_DATA_BUFFER_SIZE_FOR_BURNING;
        }
        else
        {
            bytesToCopy = otaBootInfo.imageSize - copiedDataSize;
        }

        lock = int_lock();

        pmu_flash_write_config();

        hal_norflash_read(SRC_FLASH_ID, SRC_FLASH_LOGIC_ADDR + srcFlashOffset + copiedDataSize, 
            (uint8_t *)ota_control_env.dataBufferForBurning, bytesToCopy);

        hal_norflash_erase(DST_FLASH_ID, dstFlashOffset + copiedDataSize,
            OTA_DATA_BUFFER_SIZE_FOR_BURNING);

        hal_norflash_write(DST_FLASH_ID, dstFlashOffset + copiedDataSize,
            ota_control_env.dataBufferForBurning, bytesToCopy);

#if OTA_NON_CACHE_READ_ISSUE_WORKAROUND
        hal_cache_invalidate(HAL_CACHE_ID_D_CACHE,
            DST_FLASH_LOGIC_ADDR + dstFlashOffset + copiedDataSize,
            OTA_DATA_BUFFER_SIZE_FOR_BURNING);
#endif

        memcpy((uint8_t *)ota_control_env.dataBufferForBurning, (uint8_t *)(DST_FLASH_LOGIC_ADDR +
                dstFlashOffset + copiedDataSize), bytesToCopy);

        pmu_flash_read_config();

        int_unlock(lock);

        if (0 == copiedDataSize)
        {
            *(uint32_t *)ota_control_env.dataBufferForBurning = 0xFFFFFFFF;
        }

        copiedDataSize += bytesToCopy;

#ifdef __CRC16__
        crcValue = crc16ccitt_c(crcValue, (uint8_t *)ota_control_env.dataBufferForBurning, 0,
            bytesToCopy);
#else
        crcValue = crc32_c(crcValue, (uint8_t *)ota_control_env.dataBufferForBurning,
            bytesToCopy);
#endif
    //TRACE(1,"#WDT TIME LEFT %d", hal_wdt_get_timeleft(HAL_WDT_ID_0));
    #ifdef __WATCHER_DOG_RESET__
        copiedDataSizeSinceLastWdPing += bytesToCopy;
        if (copiedDataSizeSinceLastWdPing > 20*OTA_DATA_BUFFER_SIZE_FOR_BURNING)
        {
            hal_wdt_ping(HAL_WDT_ID_0);
            //TRACE(1,"WDT TIME LEFT %d", hal_wdt_get_timeleft(HAL_WDT_ID_0));
            #ifndef CHIP_BEST2000
                pmu_wdt_feed();
            #endif
            copiedDataSizeSinceLastWdPing = 0;
        }
    #endif
    }
    TRACE(2,"Original CRC32 is 0x%x Confirmed CRC32 is 0x%x.", otaBootInfo.imageCrc, crcValue);
    if (crcValue == otaBootInfo.imageCrc)
    {
        uint32_t erasedDataSize = 0;

        while (erasedDataSize < otaBootInfo.imageSize)
        {
            lock = int_lock();
            pmu_flash_write_config();

            hal_norflash_erase(SRC_FLASH_ID, (SRC_FLASH_LOGIC_ADDR + srcFlashOffset + erasedDataSize),
                    OTA_DATA_BUFFER_SIZE_FOR_BURNING);
    
            pmu_flash_read_config();        
            int_unlock(lock);
            erasedDataSize += OTA_DATA_BUFFER_SIZE_FOR_BURNING;

    #ifdef __WATCHER_DOG_RESET__
            erasedDataSizeSinceLastWdPing += erasedDataSize;
            if (erasedDataSizeSinceLastWdPing > 20*OTA_DATA_BUFFER_SIZE_FOR_BURNING)
            {
                hal_wdt_ping(HAL_WDT_ID_0);
                #ifndef CHIP_BEST2000
                    pmu_wdt_feed();
                #endif
                erasedDataSizeSinceLastWdPing = 0;
            }
    #endif
        }
        app_update_magic_number(NORMAL_BOOT);
    }

    if (crcValue == otaBootInfo.imageCrc)
    {
        hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT);
        pmu_reboot();
        while (1) {}
    }
}
#endif

void boot_remap_b(void)
{
    const struct boot_struct_t *_boot_struct;
    FLASH_ENTRY entry;
    uint32_t magicNumber = app_get_magic_number();
    uint32_t lock = 0;

    if (COPY_NEW_IMAGE == magicNumber)
    {
        uint32_t ota_remap_offset = app_get_new_image_offset();
        uint32_t dstLogicAddr = FLASH_BASE + OTA_CODE_OFFSET;
        uint32_t len = app_get_image_size();
        int32_t offsetToRmap = ota_remap_offset;
        enum HAL_NORFLASH_RET_T ret;

        if (len == 0) {
            len = ota_remap_offset - OTA_CODE_OFFSET;
        }

        lock = int_lock();

        ret = hal_norflash_boot_config_remap(HAL_FLASH_ID_0, NORFLASH_REMAP_ID, dstLogicAddr, len, offsetToRmap);
        if (ret != HAL_NORFLASH_OK) {
            goto _err;
        }
        ret = hal_norflash_boot_enable_remap(HAL_FLASH_ID_0, NORFLASH_REMAP_ID);
        if (ret != HAL_NORFLASH_OK) {
            goto _err;
        }
#ifdef OTA_BOOT_REMAP_SWAP
        ret = hal_norflash_boot_config_remap(HAL_FLASH_ID_0, NORFLASH_REMAP_SWAP_ID, dstLogicAddr + offsetToRmap, len, -offsetToRmap);
        if (ret != HAL_NORFLASH_OK) {
            goto _err;
        }
        ret = hal_norflash_boot_enable_remap(HAL_FLASH_ID_0, NORFLASH_REMAP_SWAP_ID);
        if (ret != HAL_NORFLASH_OK) {
            goto _err;
        }
#endif

        _boot_struct = (const struct boot_struct_t *)(FLASH_NC_BASE + OTA_CODE_OFFSET);

        if (_boot_struct->hdr.magic == BOOT_MAGIC_NUMBER) {
            int_unlock(lock);
            entry = (FLASH_ENTRY)((uint32_t)(&_boot_struct->hdr + 1));
            entry = (FLASH_ENTRY)((uint32_t)entry | 1);
            //Disable all IRQs
            NVIC_DisableAllIRQs();
            entry();
        }

    }

    _err:
        int_unlock(lock);
        return;

}

