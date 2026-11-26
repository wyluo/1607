#!/bin/bash
#dongle 盒子
# ./tools/cust/build_1702_cmd_01.sh best1702 best1702_ibrt cp_decode_customer null null null null auto_test compress_ota dongle fs=1 interval=7.5
#tws耳机
# ./tools/cust/build_1702_cmd_01.sh best1702 best1702_ibrt cp_decode_customer null  null null null null compress_ota fs=1 interval=7.5
[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/cust/build_1702_cmd_01.sh best1702 best1702_ibrt cp_decode_customer null  null findmy null interval=7.5

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/cust/build_1702_cmd_01.sh best1702 best1702_ibrt cp_decode_customer null null findmy release interval=7.5

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo [1]:"best1702" , is the "<Chip>"
    echo [2]:"best1702_ibrt" , is the "<Target>"
    echo [3]:"hifi_decode_customer/m55c0_decode_customer/m55c1_decode_customer/cp_decode_customer" , is the "<decoder selection>"
    echo [4]:"anc_open" , with param , is the "<anc open or not>"
    echo [5]:"stereo_open" , with param , is the "<stereo open or not>"
    echo [6]:"null" , with param , is the "default or include_findmy"
    echo [7]:"release "  , with param ,  is the "<anc open or not>"
    echo "lst=1",           build with all lst
    echo "SKIP_PATCH=1",    "skip applying built-in patches (env: SKIP_PATCH=1 ./xxx, or arg: ./xxx ... SKIP_PATCH=1)"

    echo ""
    echo ""
    echo " ************ Start ************ "
    echo " ************ End   ************ "
    echo "**************    end    **************"
    echo ""

    exit
}

[ -z "$2" ] &&{
    echo The Target is Null !!!
    exit
}

[ -z "$3" ] &&{
    echo "The Target_Customer is Null !!! \n"
    echo "hifi_decode_customer or m55c0_decode_customer or m55c1_decode_customer or cp_decode_customer "
    exit
}

CHIPID=$1
TARGET_LIST=$2
TARGET_CUSTOMER=$3
ANC_OPEN=$4
STEREO_OPEN=$5
INCLUDE_FINDMY=$6
RELEASE=$7
AUTO_TEST=$8
COMPRESS_OTA=$9
ROLE=${10}

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST TARGET_CUSTOMER=$TARGET_CUSTOMER ANC_OPEN=$ANC_OPEN STEREO_OPEN=$STEREO_OPEN INCLUDE_FINDMY=$INCLUDE_FINDMY RELEASE=$RELEASE AUTO_TEST=$AUTO_TEST COMPRESS_OTA=$COMPRESS_OTA ROLE=$ROLE"

# parallel jobs for all make stages (all cores by default; cap via env if needed, e.g. BUILD_JOBS=16 ./this.sh ...)
BUILD_JOBS=${BUILD_JOBS:-$(nproc)}

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

CP_PREFIX="out/${TARGET_LIST}/${TARGET_LIST}"
#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`
#bes lib dir
if [[ $ROLE == "dongle" ]];
then
BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1 IS_CTKD_OVER_BR_EDR_ENABLED=0 CTKD_ENABLE=0 BLE_CONNECTION_MAX=3"
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1702_02"
ALIAS_NAME="box"
CP_PREFIX="out/${TARGET_LIST}/${TARGET_LIST}_dongle"
else
BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1 IS_CTKD_OVER_BR_EDR_ENABLED=0 CTKD_ENABLE=1 BLE_CONNECTION_MAX=3"
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1702_01"
ALIAS_NAME="tws"
fi

gen_lib=""
target_info=""

if [[ $RELEASE == "clean" ]];
then
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    rm build_err.log
    rm -rf $LIB_DIR
    rm out -rf
    exit;
elif [[ $RELEASE == "release" ]];
then
    echo -e "release"
    gen_lib="GEN_LIB=1"
    LIB_DIR=lib/bes/
    rm build_err.log
    # rm out -rf
fi


OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1"
if [[ $COMPRESS_OTA == "compress_ota" ]];
then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 SINGLE_WIRE_UART_PORT=1 \
OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0 BES_OTA=1"
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 CFG_APP_OTAC=0 USB_OTA_ENABLE=1 USB_AUDIO_HID_OTA_ENABLE=1"
else
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 CFG_APP_OTAC=0 USB_OTA_ENABLE=1 USB_AUDIO_HID_OTA_ENABLE=1"
fi

for arg in $*
do
    if [ $arg == "lst=1" ];then
        CFG_LST="all lst"
    fi
    if [ $arg == "SKIP_PATCH=1" ];then
        PATCH_SKIP=1
    fi
    if [ $arg == "i2c_debug=1" ];then
        CFG_I2C_DEBUG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20"
    fi
    if [ $arg == "relay=1" ];then
        IBRT_RELAY_CFG="IBRT_RELAY_ENABLED=1 BT_RAMRUN_NEW=1 IBRT_RELAY_A2DP_ENABLED=1 IBRT_RELAY_SCO_ENABLE=1 IBRT_RELAY_TWS_ENABLE=1"
    fi
    if [ $arg == "tports=1" ];then
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1"
    fi
    if [ $arg == "tports=c9" ];then
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xc9c9"
    fi
    if [ $arg == "powersave=1" ];then
        BT_POWER_SAVE_CFG="BT_POWER_SAVE=1"
    fi
    if [ $arg == "clean=1" ];then
        CFG_CLEAN="clean"
    fi
    if [ $arg == "allclean=1" ];then
        CFG_ALLCLEAN="allclean"
    fi
    if [ $arg == "BLE_PRF=1" ];then
        BTH_BLE_PRF_CFG="BLE_PRF_BATT=1 BLE_PRF_HID=1 BLE_PRF_ANCC=1 BLE_HRPS_ENABLE=1 BLE_HRPC_ENABLE=1"
    fi
    if [ $arg == "c0_as_main=1" ];then
        CFG_C0_AS_MAIN=1
    fi
    if [ $arg == "fs=1" ];then
       FS_CFG="AOS_FS_ENABLE=1 LD_NOSYS_SPEC=1 FS_DEMO=1" #EMMC_ENABLE=1
    fi
    if [ $arg == "rap=client" ];then
        BLE_RAP_CLIENT_ENABLED=1
        BLE_RAP_SERVER_ENABLED=0
        ALIAS_NAME=c
    fi
    if [ $arg == "rap=server" ];then
        BLE_RAP_CLIENT_ENABLED=0
        BLE_RAP_SERVER_ENABLED=1
        ALIAS_NAME=s
    fi
    if [ $arg == "rap=both" ];then
        BLE_RAP_CLIENT_ENABLED=1
        BLE_RAP_SERVER_ENABLED=1
        ALIAS_NAME=b
    fi
    if [ $arg == "iap2=1" ];then
        IAP2_CFG="IOS_IAP2_BLUETOOTH=1 IOS_IAP2_BES_OTA_SUPPORT=1"
        if [[ $COMPRESS_OTA == "compress_ota" ]];then
           BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
        else
           BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
        fi
    fi
    if [ $arg == "hdt=1" ];then
        CFG_HDT="HDT_SUPPORT=1 HDT_LE_SUPPORT=1 HDT_HW_AGC=1 BT_RAMRUN_NEW=1 BT_LOG_POWEROFF=0"
    fi
    if [ $arg == "interval=5" ];then
        CFG_ISO_INTERVAL="LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
    elif [ $arg == "interval=7.5" ];then
        CFG_ISO_INTERVAL="BLE_AUDIO_FRAME_DUR_7_5MS=1"
    elif [ $arg == "interval=2.5" ];then
        CFG_ISO_INTERVAL="LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AOB_LOW_LATENCY_2_5_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
    fi
    if [ $arg == "delay_test=1" ];then
        CFG_LANTENCY="ENABLE_ISO_TMIE_CHECK=1"
    fi
    if [ $arg == "sdk=1" ];then
        CFG_TAR="YES"
    fi
    if [ $arg == "hifi=1" ];then
        BTH_HIFI="MCX_ENABLE=1 MCX_TARGET_NODE=M55 DSP_HIFI4=1 DSP_COMBINE_BIN=1 DSP_HIFI4_TRC_TO_MCU=1 APP_MCPP_CLI=M55 APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1"
        CFG_HIFI=1
        CP_HIFI="MCX_ENABLE=1 MCX_TARGET_NODE=HIFI RMT_TRACE=1 APP_MCPP_SRV=1 APP_MCPP_CLI=HIFI APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1 APP_MCPP_SRV=thirdparty"
    fi
done

if ((CFG_C0_AS_MAIN == 1)); then
    CP0_DEFAULT_CFG="CHIP_SUBSYS_M55C1=1"
    CP1_DEFAULT_CFG=" "
    CP2_DEFAULT_CFG=" "
    BTH_DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"
else
    CP0_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C0=1"
    CP1_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    CP2_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    BTH_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1  CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1"
    HIFI__DEFAULT_CFG="M55C1_AS_MAIN_MCU=1"
fi

MCX_CP_CFG="MCX_ENABLE=1"
MCX_CP1_CFG="MCX_ENABLE=1"
MCX_CP2_CFG="MCX_ENABLE=1"
MCX_BTH_CFG="MCX_ENABLE=1 MCX_TARGET_NODE=M55 MCX_M55_CP_SUBSYS=1 MCX_M55_CP_SUBSYS1=1 MCX_M55_CP_SUBSYS2=1"

# HIFI_BTH_CFG="DSP_HIFI4=1 DSP_COMBINE_BIN=1 DSP_HIFI4_TRC_TO_MCU=1 APP_MCPP_CLI=M55 APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1"

MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS=1 ${MCX_CP_CFG}"
MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS1=1 ${MCX_CP1_CFG}"
MCPP_CP2_CFG="APP_MCPP_CLI=CP_SUBSYS2 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS2=1 ${MCX_CP2_CFG}"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1 APP_MCPP_M55_CP_SUBSYS2=1 ${MCX_BTH_CFG} ${HIFI_BTH_CFG}"
# Fix CP->BTH MCX assert: CP核带MCX_ENABLE启动demo type-alloc,以cmdcode 0xC8经corebridge发往主核,
# 主核未编MCX时命令表查不到0xC8会ASSERT(app_dsp_m55_bridge_get_task_cmd_entry invalid cmdcode=c8).
# 注意不能带MCX_M55_CP_SUBSYS2=1: 它会导出APP_RPC_M55_CP_SUBSYS2_EN并引用_c2后缀桥接函数,
# 而app_dsp_m55c2.o仅CP2_AS_SUBSYS=1时编译,TWS/dongle主核构建都没开→链接错误(undefined ref _c2).
# 且cp_subsys2固件本身未带MCX_ENABLE(见cp_subsys2_build),M55<->CP_SUBSYS2链路无需启用:
MCPP_BTH_CFG="MCX_ENABLE=1 MCX_TARGET_NODE=M55 MCX_M55_CP_SUBSYS=1 MCX_M55_CP_SUBSYS1=1"
# CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

# CP2_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

# BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP2"

# BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1 IS_CTKD_OVER_BR_EDR_ENABLED=0 CTKD_ENABLE=0"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30 OS_DYNAMIC_MEM_SIZE=0xa000"

# BTH_ANC_CFG="ANC_APP=1"

# BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

# Enable CONFIG_HAVE_CXX=1 in bsp, or build error : "undefined reference to `operator delete(void*, unsigned int)'"
U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

#speech cfg
# SPEECH_CFG="SPEECH_TX_DC_FILTER=1 SPEECH_TX_3MIC_NS2=1 SPEECH_TX_3MIC_PREAF=1"
SPEECH_CFG="SPEECH_TX_THIRDPARTY=1 A2DP_VIRTUAL_SURROUND_STEREO=0 AUDIO_DYNAMIC_BOOST=0 AUDIO_DYNAMIC_EQ=1 AUDIO_BASS_ENHANCER=1 AUDIO_LIMITER=1 AUDIO_DRC=1 SW_IIR_EQ_PROCESS=1"
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
SMF_OPUS_ENABLE=1 \
${BTH_HIFI} \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

BTH_CP_SUBSYS2_CFG="CP2_AS_SUBSYS=1 CP_SUBSYS2_TRC_TO_MCU=1 M55C3_MAIN_RAM_USE_SYS_RAM=1 CROSS_CORE_CP_SUBSYS2=1"

bootloader_build="T=prod_test/ota_copy  DEBUG=1 -j${BUILD_JOBS} CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} $gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=DSP"

# GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

# CS_RAP_CFG="BLE_CS_ENABLED=1 \
# BLE_RAP_CLIENT_ENABLED=$BLE_RAP_CLIENT_ENABLED BLE_RAP_SERVER_ENABLED=$BLE_RAP_SERVER_ENABLED \
# CS_ALGO_ENABLED=1 CS_HEAP_DEBUG=0 "

if [[ $ROLE == "dongle" ]];
then
ISO_INTERSYS_CFG="ULL_AUDIO_GPIO_TEST=0 ISO_USE_INTERSYS2=1 NEW_LEA_PLAYER=1"
else
ISO_INTERSYS_CFG="ULL_AUDIO_GPIO_TEST=0 ISO_USE_INTERSYS2=0 NEW_LEA_PLAYER=1"
fi

function cp_decode_customer()
{
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC=1 APP_RPC_BTH_M55_EN=1 LC3_OPT=1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j${BUILD_JOBS} \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${ISO_INTERSYS_CFG} \
${LIB_DIR_CFG} \
SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}"

cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 ${CP1_DEFAULT_CFG} NOSTD=0 NOAPP=0 USE_MEM_CFG=1 \
${LIB_DIR_CFG} \
${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} -j${BUILD_JOBS}"

CP2_CUSTOMER_CFG="${CP2_PSAP_SW_CFG}"
CP2_COREBRIDGE_CFG="NOAPP=0 CROSS_CORE_CP_SUBSYS2=1 ${MCPP_CP2_CFG}"
cp_subsys2_build="T=cp_subsys2 CHIP=$CHIPID NOSTD=0 NO_OVERLAY=1 -j${BUILD_JOBS} \
${CP2_CUSTOMER_CFG} \
${LIB_DIR_CFG} \
${CP1_DEFAULT_CFG} M55C3_MAIN_RAM_USE_SYS_RAM=1 CHIP_SUBSYS_M55C3=1 CP_SUBSYS2_TRC_TO_MCU=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}"


bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_CUSTOMER_CFG} \
${CS_RAP_CFG} \
${MCPP_BTH_CFG} \
${BTH_ANC_ASSIST_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${GEMINI_CFG} \
${GFPS_CFG} \
${BTH_DEFAULT_CFG} -j${BUILD_JOBS} \
${CFG_I2C_DEBUG} \
${CFG_LST} \
${BTH_BLE_PRF_CFG} \
${CFG_CLEAN} \
${CFG_ALLCLEAN} \
${IBRT_RELAY_CFG} \
${FS_CFG} \
${IAP2_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${BT_TPORTS_CFG} \
${LIB_DIR_CFG} \
${BT_POWER_SAVE_CFG}\
${SPEECH_CFG}"

if [[ $ROLE == "dongle" ]];
then

bth_build_cmd="T=best1702_ibrt IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_ANC_ASSIST_CFG} \
${ISO_INTERSYS_CFG} \
${BTH_DEFAULT_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${BT_TPORTS_CFG} \
${CFG_LANTENCY} \
${MCPP_BTH_CFG} \
${LIB_DIR_CFG} \
${FS_CFG} \
${IAP2_CFG} \
SMF_OPUS_ENABLE=1 \
POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=0 HOST_GEN_ECDH_KEY=1 \
OS_TASKCNT=30 AOB_MOBILE_ENABLED=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_DONGLE IBRT=1 IBRT_UI=1 BT_SOURCE=1 \
A2DP_DECODER_CROSS_CORE=0 ANC_APP=1 BLE_USB_AUDIO_SUPPORT=1 USB_AUDIO_DYN_CFG=0 BLE_AUDIO_CENTRAL_APP_ENABLED=1 \
BLE_AUDIO_ENABLED=1 BT_HFP_AG_ROLE=1 BT_A2DP_SRC_ROLE=1 APP_USB_A2DP_SOURCE=1 AOB_MOBILE_ENABLED=1 USB_AUDIO_48K=1 FREEMAN_ENABLED_STERO=1 \
USB_AUDIO_44_1K=0 USB_AUDIO_16K=0 BLE_AUDIO_24BIT=0 USB_AUDIO_16BIT=1 USB_AUDIO_32BIT=0 USB_AUDIO_24BIT=0 AUDIO_PLAYBACK_24BIT=0 \
USB_AS_DONGLE=1 LEA_LHDC=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=0 NO_OVERLAY=0 LIST_NUM=30 HW_AGC=0 NEW_SWAGC_MODE=0 \
TRACE_BUF_SIZE=40*1024 BLE_USB_AUDIO_IS_DONGLE_ROLE=1 AUDIO_RESAMPLE=0 ULL_AUDIO_DUMP=0 AUDIO_DEBUG=0 \
OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 CFG_APP_OTAC=1 USB_OTA_ENABLE=1 USB_AUDIO_HID_OTA_ENABLE=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=0 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 LC3_OPT=1 DMA_RPC_SVR_CORE=CP2 \
M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1 A2DP_DECODER_CROSS_CORE=0 INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 \
GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 AUDIO_BUFFER_SIZE=90*1024 -j${BUILD_JOBS}"
fi

if [[ $ROLE == "headset" ]];
then
bth_build_cmd="T=best1702_ibrt IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_ANC_ASSIST_CFG} \
${ISO_INTERSYS_CFG} \
${BTH_DEFAULT_CFG} \
${CFG_ISO_INTERVAL} \
${LIB_DIR_CFG} \
${CFG_HDT} \
POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=1 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=1 NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 HOST_GEN_ECDH_KEY=1 \
OS_TASKCNT=30 BLE_AUDIO_ENABLED=1 LEA_LHDC=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=0 NO_OVERLAY=0 LIST_NUM=30 HW_AGC=0 NEW_SWAGC_MODE=0 TRACE_BUF_SIZE=40*1024 \
BLE_USB_AUDIO_IS_HEADSET_ROLE=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET FREEMAN_ENABLED_STERO=1 \
AUDIO_RESAMPLE=0 INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 LC3_OPT=1 -j${BUILD_JOBS}"
fi

if [[ $INCLUDE_FINDMY == "findmy" ]];
then
FINDMY_FEATURE="FINDMY_ENABLE=1"
bth_build_cmd="${bth_build_cmd} ${FINDMY_FEATURE}"
fi

if [[ $STEREO_OPEN == "stereo_open" ]];
then
cp_subsys_build="${cp_subsys_build} FREEMAN_ENABLED_STERO=1"
bth_build_cmd="${bth_build_cmd} FREEMAN_ENABLED_STERO=1"
fi

if [[ $ANC_OPEN == "anc_open" ]];
then
echo "Build Speech LIB"
make T=noapp_test CHIP=best1702 RTOS=0 COMPILE_ONLY=1 GEN_LIB=1 DSP_LIB=1 SPEECH_LIB=1 multimedia/algorithms/src/speech/src TOOLCHAIN=armclang ALLOW_WARNING=1 -j ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF AUDIO_ANC_FIR_HW=1 SPEECH_ARMCC_LIB=1 VOICE_ASSIST_FIR_LMS_ENABLED=1 FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS ${MCPP_CP_CFG} SPEECH_ARMCC_LIB=1 CMSIS_M55_LIB=1 DSP_LIB=0 FIR_LMS_AEC_ENABLED=1"
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} VOICE_ASSIST_ANC=M55 AUDIO_ANC_TT_HW=1 VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS AUDIO_ANC_FIR_HW=1 \
ANC_FF1_ENABLED=1 ANC_FF2_ENABLED=1 ANC_FF3_ENABLED=1 ANC_FB1_ENABLED=1"
fi
}

if [[ $AUTO_TEST == "auto_test" ]];
then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

##################################### built-in patches (apply before build) #####################################
# Embedded-patch mechanism: before compiling, apply the diff(s) defined below as heredocs
# to the local code, so local-only modifications are always restored before each build.
# - If a patch is already applied, it is detected via `git apply --check --reverse` and skipped.
# - If a patch cannot be applied (context mismatch/conflict), the build aborts.
# - To skip all built-in patches: SKIP_PATCH=1 ./build_1702_cmd_01.sh ...
# - To add another patch: copy one apply_builtin_patch "name" <<'PATCH_EOF' ... PATCH_EOF block.
# NOTE: run this script from the repo root (same cwd as `make`), git apply paths are repo-relative.
PATCH_SKIP=${PATCH_SKIP:-${SKIP_PATCH:-0}}

apply_builtin_patch()
{
    local name="$1"
    local patch_file
    patch_file="$(mktemp "${TMPDIR:-/tmp}/bes_patch_XXXXXX.diff")"

    # dump the heredoc (quoted delimiter: no variable expansion) into a temp file
    cat > "${patch_file}" <<'PATCH_EOF'
diff --git a/utils/build_info/build_info.c b/utils/build_info/build_info.c
index 614ae65d4..4d27d3010 100644
--- a/utils/build_info/build_info.c
+++ b/utils/build_info/build_info.c
@@ -15,6 +15,8 @@
  ****************************************************************************/
 #include "plat_addr_map.h"

+/* [PATCH-DEMO] auto-applied by build_1702_cmd_01.sh - demo only, remove me */
+
 #define BUILD_INFO_LOCATION             __attribute__((section(".build_info")))

 #define TO_STR_A(s)                     # s
PATCH_EOF

    # already applied? (reverse check succeeds => patch is present in the tree)
    if git apply --check --reverse "${patch_file}" >/dev/null 2>&1; then
        echo "[patch] ${name}: already applied, skip"
        rm -f "${patch_file}"
        return 0
    fi

    # not applied yet, verify the patch still matches the current context
    if ! git apply --check "${patch_file}" >/dev/null 2>&1; then
        echo "[patch] ${name}: check FAILED (context mismatch or conflict), abort build"
        rm -f "${patch_file}"
        exit 1
    fi

    echo "[patch] ${name}: applying ..."
    git apply "${patch_file}" || {
        echo "[patch] ${name}: apply FAILED, abort build"
        rm -f "${patch_file}"
        exit 1
    }
    rm -f "${patch_file}"
    echo "[patch] ${name}: applied"
}

# if [[ "${PATCH_SKIP}" != "1" ]]; then
#     apply_builtin_patch "demo-build-info-comment"
# fi

if ((CFG_HIFI == 1)); then
    HIFI_DIR=$(cd "$(dirname "$0")/../.."; pwd)/hifi
    echo "enter hifi dir: ${HIFI_DIR}"
    pushd "${HIFI_DIR}" > /dev/null
    hifi_build_cmd="T=best1702_dsp ${CP_HIFI} ${HIFI__DEFAULT_CFG} -j"
    make $hifi_build_cmd
    mkdir -p ../out/hifi5s
    cp out/best1702_dsp/best1702_dsp.bin ../out/hifi5s/hifi5s.bin
    echo "copy best1702_dsp.bin to ../out/hifi5s/hifi5s.bin done"
    popd > /dev/null
fi

function release()
{
make $cp_subsys_build GEN_LIB=1 -j${BUILD_JOBS}
make $cp_subsys1_build GEN_LIB=1 -j${BUILD_JOBS}
make $cp_subsys2_build GEN_LIB=1 -j${BUILD_JOBS}
make $bth_build_cmd GEN_LIB=1 -j${BUILD_JOBS}

if [[ $CHIPID == "best1702" ]];
then
TARGET_LIST="best1702_ibrt"
fi

}

if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]];
then
target_info="cp_decode_customer "
cp_decode_customer;
fi

if [[ $RELEASE == "release" ]];
then
target_info="release "
release
fi

##################################### prebuilt libs pre-check (common) #####################################
source "$(dirname "$0")/lib_check.sh"
bes_lib_check "bootloader" "${bootloader_build}"
bes_lib_check "cp_subsys" "${cp_subsys_build}"
bes_lib_check "cp_subsys1" "${cp_subsys1_build}"
bes_lib_check "cp_subsys2" "${cp_subsys2_build}"
bes_lib_check "bth" "${bth_build_cmd}"
bes_lib_check_finish

make $bootloader_build
make $cp_subsys_build
make $cp_subsys1_build
make $cp_subsys2_build
make $bth_build_cmd

echo ""
echo "bootloader:"
echo "make $bootloader_build"
echo ""

echo "target_info: "
echo "$target_info"
echo ""

echo "cp_subsys_build:"
echo "make $cp_subsys_build"
echo ""

echo "cp_subsys1_build: "
echo "make $cp_subsys1_build"
echo ""

echo "cp_subsys2_build: "
echo "make $cp_subsys2_build"
echo ""

echo "hifi_build_cmd: "
echo "make $hifi_build_cmd"
echo ""

echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

cp -v ${CP_PREFIX}.bin ${CP_PREFIX}_${ALIAS_NAME}.bin;
cp -v out/prod_test/ota_copy/ota_copy.bin  out/prod_test/ota_copy/ota_copy_${ALIAS_NAME}.bin;
################################### end of build  start ###################################

################################### release script ###################################
if [[ $CFG_TAR == "YES" ]];
then
. `dirname $0`/../release/relsw_ibrt_common
fi
################################### end of release script ###################################
