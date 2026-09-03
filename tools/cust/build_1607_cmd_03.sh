#!/bin/bash

SH_SELF_NAME=$(basename "$0")
SH_DIRECTORY=$(dirname "$0")
#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

printf_align() {
    if [ $# == 1 ]; then
    printf "%s\n" "$1"
    elif [ $# == 2 ]; then
    printf "%-30s, %s\n" "$1" "$2"
    else
    printf "%s\n" "$@"
    fi
}

input_param_check() {
    local param="$1"
    local first_letter="${param:0:1}"

    if [[ -z "$param" ]]; then
        return 1
    fi

    if [[ $first_letter =~ [A-Z] ]]; then
        if [[ -z "$INPUT_CMD" ]]; then
            INPUT_CMD="$param"
        else
            INPUT_CMD="$INPUT_CMD $param"
        fi
        return 0
    else
        return 1
    fi
}

# Specify your library alias here. If none is provided, it will be extracted from the current shell file.
PROJECT_LIB_ALIAS_NAME=""
if [ -z "${PROJECT_LIB_ALIAS_NAME}" ]; then
PROJECT_LIB_ALIAS_NAME=$(echo "${SH_SELF_NAME}" | sed -n 's/^build_\([0-9]*\)_cmd_\([0-9]*\)\.sh$/\1_\2/p')
if [ -z "${PROJECT_LIB_ALIAS_NAME}" ]; then
echo "Specify your library alias first! File name pattern: [0-9]_cmd_[0-9]"
exit 1
fi
LIB_ALIAS_NAME_VALID_PATTERN="^[0-9]+_[0-9]+$"
if ! echo "${PROJECT_LIB_ALIAS_NAME}" | grep -qE "${LIB_ALIAS_NAME_VALID_PATTERN}"; then
echo "Specify your library alias first! Lib dir pattern: [0-9]_[0-9]"
exit 1
fi
fi

PROJECT_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer role=dongle u55=u55_open psap=psap_subsys_open lea=1 interval=5000 dongle_tx_bitrate=64 evb=BES2720W"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer role=dongle u55=u55_open psap=psap_subsys_open lea=1 interval=5000 dongle_tx_bitrate=64 evb=BES2720W -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer role=dongle u55=u55_open psap=psap_subsys_open lea=1 interval=5000 dongle_tx_bitrate=64 evb=BES2720W"

[ -z "$1" ] &&{
    printf_align USAGE:
    printf_align e.g :
    printf_align "**************    build     **************"
    printf_align "${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_BUILD_PARAMETERS}"

    printf_align ""
    printf_align "**************    release     **************"
    printf_align "${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_SDK_BUILD_PARAMETERS}"

    printf_align ""
    printf_align "**************    customer build     **************"
    printf_align "${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_CUSTOM_BUILD_PARAMETERS}"

    printf_align ""
    printf_align "**************    opt start    **************"
    printf_align ""
    printf_align "chip=xxx",                    "build with CHIP=xxx"
    printf_align "tgt=xxx",                     "build with T=xxx"
    printf_align "-r",                          "build with the SDK release"
    printf_align "ota=xxx"                      "build with ota=[ 1 | 0 ] enable or disable"
    printf_align "compressed_ota=xxx"           "build with compress_ota=[ 1 | 0 ] enable or disable"
    printf_align "single_wire_upgrade=xxx"      "build with single_wire_upgrade=[ 1 | 0 ] enable or disable"
    printf_align "lst=1",                       "build with all lst"
    printf_align "decoder=xxx",                 "build with decoder=[ hifi_decode_customer | m55c0_decode_customer | m55c1_decode_customer | cp_decode_customer | main_core_decoder ]"
    printf_align "anc=xxx",                     "build with the anc=[ anc_open | anc_fir_open ]"
    printf_align "role=xxx",                    "build with the role=[ headset | dongle | earbuds ]"
    printf_align "findmy",                      "build with the findmy"
    printf_align "auto_test",                   "build with the auto test"
    printf_align "u55=xxx",                     "build with the u55=[ u55_open | u55_subsys_open ]"
    printf_align "ble=1"                        "build with the ble"
    printf_align "ble_cnt=xxx"                  "build with the specified ble connection number"
    printf_align "lea=1"                        "build with the le audio"
    printf_align "ctkd=1"                       "build with the CTKD"
    printf_align "le_low_latency=1"             "build with the le low latency"
    printf_align "kws=1"                        "build with the kws"
    printf_align "capsensor=1"                  "build with capsensor enable"
    printf_align "multilink=xxx"                "build with multilink=[ 3 | 2 | 1 ], specified the bt connection number"
    printf_align "ibrt=xxx"                     "build with ibrt=[ 1 | 0 ] enable or disable"
    printf_align "a2dp=xxx"                     "build with a2dp=[ 1 | 0 ] enable or disable"
    printf_align "hfp=xxx"                      "build with hfp=[ 1 | 0 ] enable or disable"
    printf_align ""
    printf_align "**************    opt end      **************"
    printf_align ""

    exit
}

CFG_OTA_ENABLE=1
CFG_OTA_COMPRESS_ENABLE=1
CFG_SINGLE_WIRE_UPGRADE_ENABLE=1
SINGLE_WIRE_UART_PORT=1
CFG_BLE_ENABLE=0
CFG_LEA_ENABLE=0
CFG_GATT_ENABLE=0
CFG_CTKD_ENABLE=0
CFG_LE_LOW_LATENCY_ENABLE=0
BLE_CONNECTION_MAX=3
CFG_ENC_MIC_NUM=1
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
CFG_AAC_ENABLE=1
CFG_LDAC_ENABLE=0
CFG_LHDC_ENABLE=0
CFG_IBRT_ENABLE=1
CFG_A2DP_SUPPORT=1
CFG_HFP_SUPPORT=1
BT_DEVICE_NUM=2
PARALLEL_BUILD_OP="-j8"

INPUT_CMD=""
for arg in "$@"; do
    case "$arg" in
        chip=*)
        CHIPID="${arg#*=}"
        ;;
        tgt=*)
        TARGET_LIST="${arg#*=}"
        ;;
        -r)
        GEN_LIB="GEN_LIB=1"
        ;;
        jobs=*)
        PARALLEL_BUILD_OP="${arg#*=}"
        ;;
        ota=*)
        CFG_OTA_ENABLE="${arg#*=}"
        ;;
        compressed_ota=*)
        CFG_OTA_COMPRESS_ENABLE="${arg#*=}"
        ;;
        single_wire_upgrade=*)
        CFG_SINGLE_WIRE_UPGRADE_ENABLE="${arg#*=}"
        ;;
        lst=1)
        CFG_LST="all lst"
        ;;
        decoder=*)
        TARGET_CUSTOMER="${arg#*=}"
        ;;
        anc=*)
        ANC_OPEN="${arg#*=}"
        ;;
        role=*)
        PRODUCT_ROLE="${arg#*=}"
        ;;
        findmy)
        INCLUDE_FINDMY="findmy"
        ;;
        auto_test)
        AUTO_TEST="AUTO_TEST=1 GPIO_WAKEUP_ENABLE=1"
        ;;
        u55=*)
        U55_OPEN="${arg#*=}"
        ;;
        i2c_debug=1)
        CFG_I2C_DEBUG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20"
        ;;
        relay=1)
        IBRT_RELAY_CFG="IBRT_RELAY_ENABLED=1 BT_RAMRUN_NEW=1"
        ;;
        tports=1)
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1"
        ;;
        tports=c9)
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xc9c9"
        ;;
        clean=1)
        CFG_CLEAN="clean"
        ;;
        allclean=1)
        CFG_ALLCLEAN="allclean"
        ;;
        BLE_PRF=1)
        BTH_BLE_PRF_CFG="BLE_PRF_BATT=1 BLE_PRF_HID=1 BLE_PRF_ANCC=1 BLE_HRPS_ENABLE=1 BLE_HRPC_ENABLE=1"
        ;;
        c0_as_main=1)
        CFG_C0_AS_MAIN=1
        ;;
        ibrt=*)
        CFG_IBRT_ENABLE="${arg#*=}"
        ;;
        a2dp=*)
        CFG_A2DP_SUPPORT="${arg#*=}"
        ;;
        hfp=*)
        CFG_HFP_SUPPORT="${arg#*=}"
        ;;
        multilink=*)
        BT_DEVICE_NUM="${arg#*=}"
        ;;
        ble=1)
        CFG_BLE_ENABLE=1
        ;;
        ble_cnt=*)
        BLE_CONNECTION_MAX="${arg#*=}"
        ;;
        ctkd=1)
        CFG_CTKD_ENABLE=1
        ;;
        lea=1)
        CFG_LEA_ENABLE=1
        ;;
        le_low_latency=1)
        CFG_LE_LOW_LATENCY_ENABLE=1
        ;;
        kws=1)
        CFG_KWS="NN_KWS=1"
        ;;
        enc=1mic)
        ENC_ALGO_SYS="SPEECH_TX_1MIC_NS=1"
        ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=1 SPEECH_TX_3MIC_NS=0"
        CFG_ENC_MIC_NUM=1
        ;;
        enc=2mic)
        ENC_ALGO_SYS="SPEECH_TX_2MIC_NS8=1"
        ENC_ALGO_M55C1="SPEECH_TX_2MIC_NS8=1 SPEECH_TX_3MIC_NS=0"
        CFG_ENC_MIC_NUM=2
        ;;
        enc=3mic)
        ENC_ALGO_SYS="SPEECH_TX_3MIC_NS=1"
        ENC_ALGO_M55C1="SPEECH_TX_3MIC_NS=1"
        CFG_ENC_MIC_NUM=3
        ;;
        aac=*)
        CFG_AAC_ENABLE="${arg#*=}"
        ;;
        ldac=*)
        CFG_LDAC_ENABLE="${arg#*=}"
        ;;
        lhdc=*)
        CFG_LHDC_ENABLE="${arg#*=}"
        ;;
        capsensor=*)
        CFG_CAPSENSOR_ENABLE="${arg#*=}"
        ;;
        btramrun=1)
        CFG_BTRAMRUN="BT_RAMRUN_NEW=1"
        ;;
        evb=*)
        CFG_EVB_TYPE="${arg#*=}"
        ;;
        hdt=1)
        CFG_HDT="HDT_SUPPORT=1 HDT_LE_SUPPORT=1 HDT_HW_AGC=0 BT_RAMRUN_NEW=1 BT_LOG_POWEROFF=0"
        ;;
        delay_test=1)
        CFG_LANTENCY="ENABLE_ISO_TIME_CHECK=1"
        ;;
        dongle_tx_bitrate=*)
        CFG_DONGLE_TX_BITRATE="${arg#*=}"
        ;;
        dongle_rx_bitrate=*)
        CFG_DONGLE_RX_BITRATE="${arg#*=}"
        ;;
        interval=*)
        CFG_DONGLE_INTERVAL="${arg#*=}"
        ;;
        psap=*)
        PSAP_OPEN="${arg#*=}"
        ;;
        tota=*)
        CFG_TOTA_VERSION="${arg#*=}"
        ;;
        *)
        echo -e "\nInvalid Parameter!!! -> ${arg}\n"
        continue
        ;;
    esac

    input_param_check "${arg}"
done

[ -z "$CHIPID" ] &&{
    echo The Chip is Null !!!
    exit
}

[ -z "$TARGET_LIST" ] &&{
    echo The Target is Null !!!
    exit
}

[ -z "$TARGET_CUSTOMER" ] &&{
    echo -e "The Target_Customer is Null !!! \n"
    echo "hifi_decode_customer or m55c0_decode_customer or m55c1_decode_customer or cp_decode_customer "
    exit
}

echo "INPUT: $@"
echo "UPPER: $INPUT_CMD"

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"
#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

if [[ $PRODUCT_ROLE == "dongle" ]]; then
BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_DONGLE
ISO_INTERSYS_CFG="ULL_AUDIO_GPIO_TEST=0 ISO_USE_INTERSYS2=1"
elif [[ $PRODUCT_ROLE == "headset" ]]; then
BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET
ISO_INTERSYS_CFG="ULL_AUDIO_GPIO_TEST=0 ISO_USE_INTERSYS2=0"
else
BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_EARBUDS
ISO_INTERSYS_CFG="ULL_AUDIO_GPIO_TEST=0 ISO_USE_INTERSYS2=0"
fi

if [[ ${CFG_OTA_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_BOOT_SIZE=0x18000 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
BTH_OTA_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0"

if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=1
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 FLASH_REMAP=0 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=0"
else
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=1"
fi

if [[ ${CFG_SINGLE_WIRE_UPGRADE_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=3
if [ "$CFG_EVB_TYPE" == BES2720W ];then
SINGLE_WIRE_UART_PORT=4
fi
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PMU=1"
BTH_OTA_CFG="${BTH_OTA_CFG} SINGLE_WIRE_UART_PMU=1"
fi

BTH_OTA_CFG="${BTH_OTA_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE}"
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"
fi

MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS=1"
MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS1=1"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"

CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP"

BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30 TRACE_BUF_SIZE=40*1024"

BTH_ANC_CFG="ANC_APP=1"

BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

# U55_CFG="ETHOSU_ARCH=u55 U55_TEST=1 U55_FRAMEWORK_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
U55_CFG="ETHOSU_ARCH=u55 U55_TEST=1 U55_FRAMEWORK_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC U55_SRAM_TEST=0"
if [[ $U55_OPEN == "u55_open" ]]; then
U55_CFG="${U55_CFG} ETHOSU_TEST_MODEL=ethos-u55-128/conv_1_4_256k"
fi
if [[ $U55_OPEN == "u55_subsys_open" ]]; then
U55_CFG="${U55_CFG} ETHOSU_TEST_MODEL=ethos-u55-256/conv_test"
fi

BTH_CUSTOMER_CFG="NO_WDT=1 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=0 IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 \
IS_AUTOPOWEROFF_ENABLED=0 CROSS_CORE_HEAP_SIZE=0x12000 ${BTH_OTA_CFG}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy DEBUG=1 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG}"

GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=MAIN"

GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

if [ ! -z "${CFG_DONGLE_TX_BITRATE}" ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} DONGLE_TX_BITRATE_KBPS=${CFG_DONGLE_TX_BITRATE}"
fi

if [ ! -z "${CFG_DONGLE_RX_BITRATE}" ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} DONGLE_RX_BITRATE_KBPS=${CFG_DONGLE_RX_BITRATE}"
fi

if [ ! -z "${CFG_DONGLE_INTERVAL}" ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} DONGLE_INTERVAL_US=${CFG_DONGLE_INTERVAL}"
if [ "${CFG_DONGLE_INTERVAL}" -eq 2500 ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AOB_LOW_LATENCY_2_5_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
elif [ "${CFG_DONGLE_INTERVAL}" -eq 5000 ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
elif [ "${CFG_DONGLE_INTERVAL}" -eq 7500 ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} BLE_AUDIO_FRAME_DUR_7_5MS=1"
fi
fi

function cp_decode_customer()
{
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE_USE_M55=1 \
APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 LEA_LHDC=0 NEW_LEA_PLAYER=1 LC3_OPT=1"

BTH_DECODE_CP_DECODER_CFG=" GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE_USE_M55=1 \
APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 A2DP_DECODER_CROSS_CORE=1 APP_DSP_M55=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 CHIP_SUBSYS_M55C1=1 SPEECH_LIB=1 \
${CP_DECODE_DECODER_CFG} \
${ISO_INTERSYS_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG}"

cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 NOSTD=0 NOAPP=0 USE_MEM_CFG=1"

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_CUSTOMER_CFG} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${GEMINI_CFG} \
${GFPS_CFG} \
${CFG_BTRAMRUN} \
${CFG_I2C_DEBUG} \
${BTH_BLE_PRF_CFG} \
${IBRT_RELAY_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${BT_TPORTS_CFG}"

if [[ $PRODUCT_ROLE == "dongle" ]];
then
bth_build_cmd="T=${TARGET_LIST} ${BTH_LEA_ENABLE_CFG} \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${ISO_INTERSYS_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${CFG_BTRAMRUN} \
${CFG_LANTENCY} \
${BTH_SYS_CFG} \
${BTH_CUSTOMER_CFG} \
BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT} FREEMAN_ENABLED_STERO=1 \
NEW_LEA_PLAYER=1 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=0 LEA_LHDC=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=0 \
NO_OVERLAY=0 LIST_NUM=30 LC3_OPT=1 INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 AUDIO_RESAMPLE=0 \
AOB_MOBILE_ENABLED=1 IBRT=1 IBRT_UI=1 BT_SOURCE=1 \
A2DP_DECODER_CROSS_CORE=0 BLE_USB_AUDIO_SUPPORT=1 USB_AUDIO_DYN_CFG=0 BLE_AUDIO_CENTRAL_APP_ENABLED=1 \
BT_HFP_AG_ROLE=1 BT_A2DP_SRC_ROLE=1 APP_USB_A2DP_SOURCE=1 USB_AUDIO_48K=1 USB_AUDIO_RECV_CHAN=2 USB_AUDIO_SEND_CHAN=1 \
USB_AUDIO_44_1K=0 USB_AUDIO_16K=0 BLE_AUDIO_24BIT=0 USB_AUDIO_16BIT=1 USB_AUDIO_32BIT=0 USB_AUDIO_24BIT=0 AUDIO_PLAYBACK_24BIT=0 USB_AS_DONGLE=1 \
BLE_USB_AUDIO_IS_DONGLE_ROLE=1  \
GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 AUDIO_BUFFER_SIZE=90*1024"
fi

if [[ $PRODUCT_ROLE == "headset" ]]; then
bth_build_cmd="T=${TARGET_LIST} ${BTH_LEA_ENABLE_CFG} \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${ISO_INTERSYS_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${BTH_SYS_CFG} \
${BTH_CUSTOMER_CFG} \
BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT} \
NEW_LEA_PLAYER=1 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=1 LEA_LHDC=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=1 \
NO_OVERLAY=0 LIST_NUM=30 LC3_OPT=1 INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 AUDIO_RESAMPLE=0 \
BLE_USB_AUDIO_IS_HEADSET_ROLE=1"
fi

if [[ $ANC_OPEN == "anc_open" ]]; then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} ${BTH_ANC_ASSIST_CFG} VOICE_ASSIST_ANC=M55 "
fi

if [[ $U55_OPEN == "u55_open" ]]; then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ $U55_OPEN == "u55_subsys_open" ]]; then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi

if [[ $PSAP_OPEN == "psap_open" ]]; then
bth_build_cmd="${bth_build_cmd} ${BTH_PSAP_SW_CFG} "
fi

if [[ $PSAP_OPEN == "psap_subsys_open" ]]; then
cp_subsys_build="${cp_subsys_build} ${CP_PSAP_SW_CFG}"
fi
}

if [ ! -z "${AUTO_TEST}" ]; then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} ${AUTO_TEST}"
fi

if [[ $CFG_TOTA_VERSION == "v2" ]]; then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} TOTA_v2=1"
fi

if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]];
then
target_info="cp_decode_customer "
cp_decode_customer;
fi

if [[ $PRODUCT_ROLE == "headset" ]]; then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1"
cp_subsys1_build="${cp_subsys1_build} FREEMAN_ENABLED_STERO=1"
bth_build_cmd="${bth_build_cmd} FREEMAN_ENABLED_STERO=1 POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=1"
fi

if [ ! -z "${CFG_LST}" ]; then
bootloader_build="${bootloader_build} ${CFG_LST}"
cp_subsys_build="${cp_subsys_build} ${CFG_LST}"
cp_subsys1_build="${cp_subsys1_build} ${CFG_LST}"
bth_build_cmd="${bth_build_cmd} ${CFG_LST}"
fi

if [ ! -z "${CFG_CLEAN}" ]; then
bootloader_build="${bootloader_build} ${CFG_CLEAN}"
cp_subsys_build="${cp_subsys_build} ${CFG_CLEAN}"
cp_subsys1_build="${cp_subsys1_build} ${CFG_CLEAN}"
bth_build_cmd="${bth_build_cmd} ${CFG_CLEAN}"
fi

if [ ! -z "${CFG_ALLCLEAN}" ]; then
bootloader_build="${bootloader_build} ${CFG_ALLCLEAN}"
cp_subsys_build="${cp_subsys_build} ${CFG_ALLCLEAN}"
cp_subsys1_build="${cp_subsys1_build} ${CFG_ALLCLEAN}"
bth_build_cmd="${bth_build_cmd} ${CFG_ALLCLEAN}"
fi

if [ ! -z "${BT_TPORTS_CFG}" ]; then
bth_build_cmd="${bth_build_cmd} ${BT_TPORTS_CFG}"
fi

if [ ! -z "${GEN_LIB}" ]; then
bootloader_build="${bootloader_build} ${GEN_LIB}"
cp_subsys_build="${cp_subsys_build} ${GEN_LIB}"
cp_subsys1_build="${cp_subsys1_build} ${GEN_LIB}"
bth_build_cmd="${bth_build_cmd} ${GEN_LIB}"
fi

bootloader_build="${bootloader_build} ${LIB_DIR_CFG} ${PARALLEL_BUILD_OP}"
cp_subsys_build="${cp_subsys_build} ${LIB_DIR_CFG} ${PARALLEL_BUILD_OP}"
cp_subsys1_build="${cp_subsys1_build} ${LIB_DIR_CFG} ${PARALLEL_BUILD_OP}"
bth_build_cmd="${bth_build_cmd} ${LIB_DIR_CFG} ${PARALLEL_BUILD_OP}"

make $bootloader_build
make $cp_subsys_build
make $cp_subsys1_build
make $bth_build_cmd

echo "target_info: "
echo "$target_info"
echo ""

echo ""
echo "bootloader:"
echo "make $bootloader_build"
echo ""

echo "cp_subsys_build:"
echo "make $cp_subsys_build"
echo ""

echo "cp_subsys1_build: "
echo "make $cp_subsys1_build"
echo ""

echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

################################### end of build  start ###################################
