#ifndef _OTA_CONTROL_H_
#define _OTA_CONTROL_H_

#include "bluetooth_ble_api.h"

#define LOG_TAG "[OTA_CONTROL] "

#define OTA_BES_CONTROL_DEBUG

#ifdef OTA_BES_CONTROL_DEBUG
#define LOG_DBG(num,str,...)   TRACE(num,LOG_TAG"" str, ##__VA_ARGS__)             // DEBUG OUTPUT
#define LOG_MSG(num,str,...)   TRACE(num,LOG_TAG"" str, ##__VA_ARGS__)             // MESSAGE OUTPUT
#define LOG_ERR(num,str,...)   TRACE(num,LOG_TAG"err:""" str, ##__VA_ARGS__)       // ERROR OUTPUT

#define LOG_FUNC_LINE()    TRACE(2,LOG_TAG"%s:%d\n", __FUNCTION__, __LINE__)
#define LOG_FUNC_IN()      TRACE(1,LOG_TAG"%s ++++\n", __FUNCTION__)
#define LOG_FUNC_OUT()     TRACE(1,LOG_TAG"%s ----\n", __FUNCTION__)

#define LOG_DUMP           DUMP8
#else
#define LOG_DBG(num,str,...)
#define LOG_MSG(num,str,...)   TRACE(num,LOG_TAG"" str, ##__VA_ARGS__)
#define LOG_ERR(num,str,...)   TRACE(num,LOG_TAG"err:""" str, ##__VA_ARGS__)

#define LOG_FUNC_LINE()
#define LOG_FUNC_IN()
#define LOG_FUNC_OUT()

#define LOG_DUMP
#endif

#define ERASE_LEN_UNIT          4096

#define OTA_SW_VERSION          1
#define OTA_HW_VERSION          1

#define DATA_PATH_BLE           1
#define DATA_PATH_SPP           2

#define BOOT_MAGIC_NUMBER       0xBE57EC1C
#define NORMAL_BOOT             BOOT_MAGIC_NUMBER
#define COPY_NEW_IMAGE          0x5a5a5a5a

#define OTA_BUF_SIZE            1024

#define OTA_WATCH_DOG_PING_TIMER_ID 0

#ifndef NEW_IMAGE_FLASH_OFFSET
#define NEW_IMAGE_FLASH_OFFSET    0x180000
#endif

#define OTA_FLASH_LOGIC_ADDR        (FLASH_NC_BASE)

#define DATA_ACK_FOR_SPP_DATAPATH_ENABLED 1
#define PUYA_FLASH_ERASE_LIMIT 0

#define OTAUPLOG_HEADSIZE (sizeof(otaUpgradeLog.randomCode) + sizeof(otaUpgradeLog.totalImageSize) + sizeof(otaUpgradeLog.crc32OfImage))
#define FLASH_SECTOR_SIZE_IN_BYTES          4096
#define OTA_OFFSET                          0x1000
#define OTA_INFO_IN_OTA_BOOT_SEC            (FLASHX_BASE+OTA_OFFSET)
#define OTA_DATA_BUFFER_SIZE_FOR_BURNING    FLASH_SECTOR_SIZE_IN_BYTES

#define BES_OTA_START_MAGIC_CODE            0x54534542  // BEST

#define BES_OTA_NAME_LENGTH                 32
#define BES_OTA_BLE_DATA_PACKET_MAX_SIZE    512
#define BES_OTA_BT_DATA_PACKET_MAX_SIZE     BT_SPP_MAX_TX_MTU

#define MAX_IMAGE_SIZE                      ((uint32_t)(NEW_IMAGE_FLASH_OFFSET - OTA_CODE_OFFSET))

#define MIN_SEG_ALIGN                       256
typedef void (*ota_transmit_data_t)(uint8_t* ptrData, uint32_t dataLen);
typedef void (*ota_transmission_done_t)(void);

//#define F_PACK                      __attribute__ ((__packed__))
#define F_PACK
#define OTA_TLV_PACKET_HEADER_LEN   (OFFSETOF(OTA_PACKET_T, payload))
#define OTA_LEGACY_PACKET_HEADER_LEN (OFFSETOF(OTA_LEGACY_PACKET_T, payload))
#define OTA_PACKET_LENGTH_FIELD_LEN sizeof(uint32_t) //!< length of length&rfu field in structure OTA_PACKET_T

#define OTA_RS_INFO_MASTER_SEND_RS_REQ_CMD   1
#define OTA_RS_INFO_MASTER_DISCONECT_CMD     2

#define OTA_VERSION_INFO_LEN        4
#define BES_OTA_USER_INDEX_INVALID  0xFF

enum
{
    BES_OTA_USER_INVALID            = 0,
    BES_OTA_USER_FIRMWARE           = 1,
    BES_OTA_USER_LANGUAGE_PACKAGE   = 2,
    BES_OTA_USER_COMBOFIRMWARE      = 3,
    BES_OTA_USER_BOOTUP_INFO        = 4,
    BES_OTA_USER_UPGRADE_LOG        = 5,

    BES_OTA_USER_NUM,
};

enum
{
    OTA_PACKET_STRUCTURE_LEGACY = 0,
    OTA_PACKET_STRUCTURE_TLV    = 1,
};

enum
{
    OTA_RESULT_ERR_RECV_SIZE = 2,
    OTA_RESULT_ERR_FLASH_OFFSET,
    OTA_RESULT_ERR_SEG_VERIFY,
    OTA_RESULT_ERR_BREAKPOINT,
    OTA_RESULT_ERR_IMAGE_SIZE,
};

typedef enum
{
    OTA_BASIC_TWS_INVALID_ROLE   = 0,
    OTA_BASIC_TWS_FREEMAN   = 1,
    OTA_BASIC_TWS_MASTER    = 2,
    OTA_BASIC_TWS_SLAVE     = 3,
    OTA_BASIC_TWS_UNKNOWN   = 4,
} OTA_BASIC_TWS_ROLE_E;

// UI master is the one that communicates with mobile,
// it doesn't matter whether TWS is connected or not
typedef uint8_t TWS_UI_ROLE_E;
#define TWS_UI_MASTER       BT_IBRT_MASTER
#define TWS_UI_SLAVE        BT_IBRT_SLAVE
#define TWS_UI_UNKNOWN      BT_IBRT_UNKNOWN

// ota data path is exclusive, anytime there is only one ota datapath available
typedef enum
{
    OTA_BASIC_NO_DATAPATH_ENALBED  = 0,
    OTA_BASIC_SPP_DATAPATH_ENABLED = 1,
    OTA_BASIC_BLE_DATAPATH_ENABLED = 2,
} OTA_BASIC_ENABLED_DATAPATH_E;

/**
 * @brief The format of the start OTA control packet
 *
 */
typedef struct
{
    uint8_t     packetType;     // should be OTA_COMMAND_START
    uint32_t    magicCode;      // should be BES_OTA_START_MAGIC_CODE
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
    uint32_t    magicCode;      // should be BES_OTA_START_MAGIC_CODE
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
    uint8_t     newBTName[BES_OTA_NAME_LENGTH];
    uint8_t     newBLEName[BES_OTA_NAME_LENGTH];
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
    uint32_t    magicCode;      // should be BES_OTA_START_MAGIC_CODE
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
    uint32_t    magicCode;      // should be BES_OTA_START_MAGIC_CODE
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

typedef struct
{
    uint8_t     packetType;     // should be
    uint32_t    magicCode;      // should be BES_OTA_START_MAGIC_CODE
} __attribute__ ((__packed__)) OTA_GET_VERSION_REQ_T;

typedef struct
{
    uint8_t packetType; // should be
    uint32_t magicCode;
    uint8_t deviceType;
    uint8_t leftVersion[4];  //or stereo version
    uint8_t rightVersion[4]; //stereo not needed
} __attribute__((__packed__)) OTA_RSP_VERSION_T;

typedef struct
{
    uint8_t     packetType;     // should be
    uint8_t    success;
} __attribute__ ((__packed__)) OTA_RSP_SELECTION_T;


typedef struct
{
    uint8_t     packetType;     // should be
    uint32_t    magicCode;      // should be BES_OTA_START_MAGIC_CODE
} __attribute__ ((__packed__)) OTA_FORCE_REBOOT_T;

typedef struct
{
    uint8_t     packetType;     // should be
    uint32_t    magicCode;      // should be BES_OTA_START_MAGIC_CODE
} __attribute__ ((__packed__)) OTA_IMAGE_APPLY_REQ_T;

typedef struct
{
    uint8_t     packetType;     // should be
       uint8_t    success;
} __attribute__ ((__packed__)) OTA_RSP_APPLY_T;

#ifdef COMBO_CUSBIN_IN_FLASH
enum combin_sub_id
{
    COMBO_SOC_FW         = 0x00000101,
    COMBO_MCU_FW         = 0x00000102,
    COMBO_SENSOR_FW_1    = 0x00000103,
};

enum combin_process_evt
{
    COMBIN_PARASE_HEADER_EVT  = 0,
    COMBIN_SET_START_ADDRESS  = 1,
    COMBIN_GET_START_ADDRESS  = 2,
};

enum
{
    SEGMENT_CRC_TYPE = 0,
    WHOLE_CRC_TYPE = 1,
};

typedef struct
{
    uint8_t  ModuleId;
    uint32_t FwId;
    uint32_t StartAddr;
    uint32_t EndAddr;
}FLASH_MODULE_INFO_T;
typedef uint8_t (*PROCESS_CB_T)(uint8_t event,uint8_t* parm0, uint32_t* parm1);
#endif

typedef void (*APPLY_CB_T)(uint32_t startAddr, uint32_t imageLen);
typedef void (*START_CB_T)(void);
typedef void (*RECEPTION_DONE_CB_T)(void);

typedef struct
{
    uint8_t user;
    uint8_t norflashId;
    uint32_t startAddr;
    uint32_t length;
    START_CB_T start;
    RECEPTION_DONE_CB_T reception_done;
    APPLY_CB_T apply;
#ifdef COMBO_CUSBIN_IN_FLASH
    PROCESS_CB_T process;
#endif
} BES_OTA_USER_INFO_T;

/**
* @brief The OTA handling data structure
*
*/
typedef struct
{
    uint8_t *dataBufferForBurning;
    uint32_t dstFlashOffsetForNewImage;
    uint32_t offsetInDataBufferForBurning;
    uint32_t offsetInFlashToProgram;
    uint32_t totalImageSize;
    uint32_t alreadyReceivedDataSizeOfImage;
    uint32_t offsetInFlashOfCurrentSegment;
    uint32_t offsetOfImageOfCurrentSegment;
    uint32_t crc32OfImage;
    uint32_t crc32OfSegment;
    uint8_t isOTAInProgress;
    uint8_t isPendingForReboot;
    uint32_t flasehOffsetOfUserDataPool;
    uint32_t flasehOffsetOfFactoryDataPool;
    OTA_FLOW_CONFIGURATION_T configuration; //!< configuration of the OTA
    uint32_t AlreadyReceivedConfigurationLength;
    uint16_t dataPacketSize;
    ota_transmit_data_t transmitHander;
    uint32_t offsetInFlashToRead;
    uint32_t leftSizeOfFlashContentToRead;
    uint8_t dataPathType;
    bool resume_at_breakpoint;
    uint32_t breakPoint;
    uint32_t i_log;
#ifdef COMBO_CUSBIN_IN_FLASH
    uint32_t lastdstFlashOffsetForNewImage;
    uint32_t currentlengthlimit;
    uint8_t  blockid;
    uint8_t  is_crossregion;
#endif
/*****************************************************************************/
//                      OTA protocol version: 0.0.0.1                        //
/*****************************************************************************/
    uint8_t packetStructureType;
    uint8_t currentUser;
    uint8_t userNum;
    BES_OTA_USER_INFO_T userInfo[BES_OTA_USER_NUM];
/*****************************************************************************/
//                      OTA protocol version: 0.0.0.1                        //
/*****************************************************************************/
} OTA_CONTROL_ENV_T;


typedef struct
{
    uint32_t magicNumber;    // NORMAL_BOOT or COPY_NEW_IMAGE
    uint32_t imageSize;
    uint32_t imageCrc;
    uint32_t newImageFlashOffset;
    uint32_t boot_word;
} FLASH_OTA_BOOT_INFO_T;


typedef struct
{
    uint8_t     randomCode[32];
    uint32_t    totalImageSize;
    uint32_t    crc32OfImage;
    uint32_t    upgradeSize[(ERASE_LEN_UNIT - 32 - 2*sizeof(uint32_t)) / 4];
}FLASH_OTA_UPGRADE_LOG_FLASH_T;

/**
 * @brief The control packet type
 *
 */
typedef enum
{
    OTA_COMMAND_START           = 0x80, //!< from central to device, to let OTA start
    OTA_RSP_START               = 0x81, //!< from device to centrl, to let it know that it has been ready for OTA
    OTA_COMMAND_SEGMENT_VERIFY  = 0x82, //!< from central to device, sent per 1% of image, inform device to do CRC check on those 1%
    OTA_RSP_SEGMENT_VERIFY      = 0x83, //!< Segment CRC verify response
    OTA_RSP_RESULT              = 0x84, //!< OTA result response
    OTA_DATA_PACKET             = 0x85, //!< Data packet
    OTA_COMMAND_CONFIG_OTA      = 0x86, //!< from central to device, to configure the following OTA flow
    OTA_RSP_CONFIG              = 0x87, //!< OTA configure response
    OTA_COMMAND_GET_OTA_RESULT  = 0x88, //!< Whole image CRC verify
    OTA_READ_FLASH_CONTENT      = 0x89, //!< Read flash content
    OTA_FLASH_CONTENT_DATA      = 0x8A, //!< Flash content response
    OTA_DATA_ACK                = 0x8B, //!< Data ack for SPP
    OTA_COMMAND_RESUME_VERIFY   = 0x8C, //!< Transmission resuming at break-point check
    OTA_RSP_RESUME_VERIFY       = 0x8D, //!< Transmission resuming at break-point verify response
    OTA_COMMAND_GET_VERSION     = 0x8E, //!< get current version
    OTA_RSP_VERSION             = 0x8F, //!< read version response
    OTA_COMMAND_SIDE_SELECTION  = 0x90, //!< Transmission side selection
    OTA_RSP_SIDE_SELECTION      = 0x91, //!< Side selection response
    OTA_COMMAND_IMAGE_APPLY     = 0x92, //!< Image overwriting confirmation
    OTA_RSP_IMAGE_APPLY         = 0x93, //!< Image overwriting response

    OTA_RSP_START_ROLE_SWITCH   = 0x95,
    OTA_RSP_ROLE_SWITCH_COMPLETE= 0x96,

    OTA_CMD_SET_USER            = 0x97, //!< set OTA user
    OTA_RSP_SET_USER            = 0x98, //!< response of set OTA user command

    OTA_CMD_GET_OTA_VERSION     = 0x99, //!< get OTA version
    OTA_RSP_GET_OTA_VERSION     = 0x9A, //!< response OTA version

} OTA_CONTROL_PACKET_TYPE_E;

typedef struct __attribute__ ((__packed__))
{
    uint8_t packetType;
    uint32_t length : 10;
    uint32_t rfu : 22;
    union {
        struct
        {
            uint8_t version[4]; //!< OTA version supported on APP
        } F_PACK cmdOtaVersion;
        struct
        {
            uint8_t version[4]; //!< OTA version supported on firmware
        } F_PACK rspOtaVersion;
        struct
        {
            uint8_t user; //!< set OTA user
        } F_PACK cmdSetUser;
        struct
        {
            uint8_t result; //!< result of set OTA user operation
        } F_PACK rspSetUser;
        struct
        {
            uint32_t magicCode;    //!< should be BES_OTA_START_MAGIC_CODE
            uint32_t imageSize;    //!< total image size
            uint32_t crc32OfImage; //!< crc32 of the whole image
        } F_PACK cmdOtaStart;
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
            uint16_t swVersion; //!< software version of current user
            uint16_t hwVersion; //!< hardware version of current user
            uint16_t MTU;       //!< MTU exchange result, central will send images in the unit of MTU
        } F_PACK rspOtaStart;
        struct
        {
            OTA_FLOW_CONFIGURATION_T config;
        } F_PACK cmdFlowControl;
        struct
        {
            uint8_t isConfigurationDone;
        } F_PACK rspFlowControl;
        struct
        {
            uint32_t magicCode;      //!< should be BES_OTA_START_MAGIC_CODE
            uint32_t crc32OfSegment; //!< crc32 of the 1% segment
        } F_PACK cmdSegmentVerify;
        struct
        {
            uint8_t isVerificationPassed;
        } F_PACK rspSegmentVerify;
        struct
        {
            uint8_t isVerificationPassed;
        } F_PACK rspOtaResult;
        struct
        {
            uint8_t isToStart; //!< true to start, false to stop
            uint32_t startAddr;
            uint32_t lengthToRead;
        } F_PACK cmdReadFlash;
        struct
        {
            uint8_t isReadingReqHandledSuccessfully;
        } F_PACK rspReadFlash;
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
            uint8_t randomCode[32];
            uint32_t segmentSize;
            uint32_t crc32; //!< CRC32 of randomCode and segment size
        } F_PACK cmdResumeBreakpoint;
        struct
        {
            uint32_t breakPoint;
            uint8_t randomCode[32];
            uint32_t crc32; //!< CRC32 of breakPoint and randomCode
        } F_PACK rspResumeBreakpoint;
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
        } F_PACK cmdGetVision;
        struct
        {
            uint32_t magicCode;
            uint8_t deviceType;
            uint8_t leftVersion[4];  //!< or stereo version
            uint8_t rightVersion[4]; //!< stereo not needed
        } F_PACK rspGetVersion;
        struct
        {
            uint8_t success;
        } F_PACK rspSideSelect;
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
        } F_PACK cmdForceReboot;
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
        } F_PACK cmdApply;
        struct
        {
            uint8_t success;
        } F_PACK rspApply;
    } payload;
} F_PACK OTA_PACKET_T;

typedef struct __attribute__ ((__packed__))
{
    uint8_t packetType;
    union {
        struct
        {
            uint8_t version[4]; //!< OTA version supported on APP
        } F_PACK cmdOtaVersion; //!< for OTA_CMD_GET_OTA_VERSION
        struct
        {
            uint8_t version[4]; //!< OTA version supported on firmware
        } F_PACK rspOtaVersion; //!< for OTA_RSP_GET_OTA_VERSION
        struct
        {
            uint8_t user;       //!< set OTA user
        } F_PACK cmdSetUser;    //!< for OTA_CMD_SET_USER
        struct
        {
            uint8_t result;     //!< result of set OTA user operation
        } F_PACK rspSetUser;    //!< OTA_RSP_SET_USER
        struct
        {
            uint32_t magicCode;     //!< should be BES_OTA_START_MAGIC_CODE
            uint32_t imageSize;     //!< total image size
            uint32_t crc32OfImage;  //!< crc32 of the whole image
        } F_PACK cmdOtaStart;       //!< for OTA_COMMAND_START
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
            uint16_t swVersion; //!< software version of current user
            uint16_t hwVersion; //!< hardware version of current user
            uint16_t MTU;       //!< MTU exchange result, central will send images in the unit of MTU
        } F_PACK rspOtaStart;   //!< for OTA_RSP_START
        struct
        {
            OTA_FLOW_CONFIGURATION_T config;
        } F_PACK cmdFlowControl;
        struct
        {
            uint8_t isConfigurationDone;
        } F_PACK rspFlowControl;
        struct
        {
            uint32_t magicCode;      //!< should be BES_OTA_START_MAGIC_CODE
            uint32_t crc32OfSegment; //!< crc32 of the 1% segment
        } F_PACK cmdSegmentVerify;
        struct
        {
            uint8_t isVerificationPassed;
        } F_PACK rspSegmentVerify;
        struct
        {
            uint8_t isVerificationPassed;
        } F_PACK rspOtaResult;  //!< for OTA_RSP_RESULT
        struct
        {
            uint8_t isToStart;  //!< true to start, false to stop
            uint32_t startAddr;
            uint32_t lengthToRead;
        } F_PACK cmdReadFlash;
        struct
        {
            uint8_t isReadingReqHandledSuccessfully;
        } F_PACK rspReadFlash;
        struct
        {
            uint32_t magicCode;         //!< should be BES_OTA_START_MAGIC_CODE
            uint8_t randomCode[32];
            uint32_t segmentSize;
            uint32_t crc32;             //!< CRC32 of randomCode and segment size
        } F_PACK cmdResumeBreakpoint;   //!< for OTA_COMMAND_RESUME_VERIFY
        struct
        {
            uint32_t breakPoint;
            uint8_t randomCode[32];
            uint32_t crc32;             //!< CRC32 of breakPoint and randomCode
        } F_PACK rspResumeBreakpoint;   //!< for OTA_RSP_RESUME_VERIFY
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
        } F_PACK cmdGetVision;  //!< for OTA_COMMAND_GET_VERSION
        struct
        {
            uint32_t magicCode;         //!< should be BES_OTA_START_MAGIC_CODE
            uint8_t deviceType;
            uint8_t leftVersion[4];     //!< or stereo version
            uint8_t rightVersion[4];    //!< stereo not needed
        } F_PACK rspGetVersion;         //!< for OTA_RSP_VERSION
        struct
        {
            uint8_t success;
        } F_PACK rspSideSelect;
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
        } F_PACK cmdForceReboot;
        struct
        {
            uint32_t magicCode; //!< should be BES_OTA_START_MAGIC_CODE
        } F_PACK cmdApply;
        struct
        {
            uint8_t success;
        } F_PACK rspApply;
    } payload;
}F_PACK OTA_LEGACY_PACKET_T;


#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Format of the data xfer handler function, to send data to central
 *
 * @param ptrData    Pointer of the data to send
 * @param dataLen     Length of the data to send
 *
 */

void ota_control_register_transmitter(ota_transmit_data_t transmit_handle);
void ota_control_update_MTU(uint16_t mtu);
void ota_check_and_reboot_to_use_new_image(void);
#if defined(IBRT_UI)
void ota_control_reset_env(bool resetUser);
#endif
void ota_execute_the_final_operation(void);
bool ota_is_in_progress(void);
void ota_control_set_datapath_type(uint8_t datapathType);
void ibrt_ota_send_start_response(bool isViaBle);
void ibrt_ota_send_configuration_response(bool isDone);
void ota_control_image_apply_rsp(uint8_t success);
void ibrt_ota_send_segment_verification_response(bool isPass);
void ibrt_ota_send_result_response(uint8_t isSuccessful);
void ota_randomCode_log(uint8_t randomCode[]);
void ota_control_send_resume_response(uint32_t breakPoint, uint8_t randomCode[]);
void ota_bes_handle_received_data(uint8_t *otaBuf, bool isViaBle,uint16_t dataLenth);
void ota_control_handle_received_data(uint8_t *otaBuf, bool isViaBle, uint16_t len);
void ota_control_side_selection_rsp(uint8_t success);
uint8_t ota_control_get_datapath_type(void);
uint32_t app_get_magic_number(void);
void ota_flash_init(void);
void Bes_exit_ota_state(void);
void ibrt_ota_send_version_rsp(void);
void ota_upgradeLog_destroy(void);
void ota_status_change(bool status);
void erase_segment(uint32_t addr, uint32_t length);
void ota_restore_offset(void);
void bes_ota_send_role_switch_req(void);
uint32_t ota_get_current_length_to_check(void);
uint32_t ota_get_current_start_addr(void);
void ibrt_ota_send_ota_version_rsp(uint8_t *buf, uint16_t len);
void ibrt_ota_send_set_user_response(uint8_t isSuccessful);
uint8_t app_get_bes_ota_state(void);
bool app_check_is_ota_role_switch_initiator(void);
void app_set_ota_role_switch_initiator(bool is_initiate);
bool ota_basic_disable_datapath_status(OTA_BASIC_ENABLED_DATAPATH_E datapath, uint8_t* macAddr);
bool ota_basic_enable_datapath_status(OTA_BASIC_ENABLED_DATAPATH_E datapath, uint8_t* macAddr);
void ota_control_send_role_switch_complete(void);
void ota_apply(void);

#ifdef __cplusplus
}
#endif

#endif
