#!/bin/bash

# ============================================================================
# Build script for BES1607 Dongle project
# Usage:
#   ./tools/cust/build_1607_cmd_01.sh chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer \
#      anc=anc_open u55=u55_open interval=5000 dongle_tx_bitrate=64 evb=BES2720W
#
# Release (generate lib):
#   ./tools/cust/build_1607_cmd_01.sh chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer \
#      anc=anc_open u55=u55_open interval=5000 dongle_tx_bitrate=64 evb=BES2720W gen_lib=1
# ============================================================================

printf_align() {
    if [ $# == 1 ]; then
    printf "%s\n" "$1"
    elif [ $# == 2 ]; then
    printf "%-30s, %s\n" "$1" "$2"
    else
    printf "%s\n" "$@"
    fi
}

SH_SELF_NAME=$(basename "$0")
SH_DIRECTORY=$(dirname "$0")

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

BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_DONGLE"

# ----------------------------------------------------------------------------
# Default build parameters
# ----------------------------------------------------------------------------
PROJECT_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer anc=anc_open u55=u55_open interval=5000 dongle_tx_bitrate=64 evb=BES2720W"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer anc=anc_open u55=u55_open interval=5000 dongle_tx_bitrate=64 evb=BES2720W gen_lib=1"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer anc=anc_open u55=u55_open interval=5000 dongle_tx_bitrate=64 evb=BES2720W"

# ----------------------------------------------------------------------------
# Usage help
# ----------------------------------------------------------------------------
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
    printf_align "gen_lib=1",                    "build with GEN_LIB=1 (generate lib)"
    printf_align "-r",                          "same as gen_lib=1 (generate lib)"
    printf_align "ota=xxx"                      "build with ota=[ 1 | 0 ] enable or disable"
    printf_align "compressed_ota=xxx"           "build with compress_ota=[ 1 | 0 ] enable or disable"
    printf_align "single_wire_upgrade=xxx"      "build with single_wire_upgrade=[ 1 | 0 ] enable or disable"
    printf_align "lst=1",                       "build with all lst"
    printf_align "decoder=xxx",                 "build with decoder=[ hifi_decode_customer | m55c0_decode_customer | m55c1_decode_customer | cp_decode_customer | main_core_decoder ]"
    printf_align "anc=xxx",                     "build with the anc=[ anc_open | anc_fir_open ]"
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
    printf_align "dongle_tx_bitrate=xxx"        "dongle TX bitrate in kbps (per channel; omit = no downlink)"
    printf_align "dongle_rx_bitrate=xxx"        "dongle RX bitrate in kbps (per channel; omit = no uplink)"
    printf_align "interval=xxx"                 "dongle frame interval in us (2500/5000/7500/10000)"
    printf_align "hdt=1"                        "build with HDT support"
    printf_align "delay_test=1"                 "build with ISO time check enabled"
    printf_align "evb=xxx"                      "build with EVB type (e.g. BES2720W)"
    printf_align ""
    printf_align "**************    opt end      **************"
    printf_align ""

    exit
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

# ----------------------------------------------------------------------------
# Default config values
# Note: compressed_ota defaults to 0 due to dongle RAM limitation.
#       To enable compressed_ota=1, modify utils/lzma/bes_lzma_utils.c line 20:
#       change #if (RAM_SIZE < 0x80000) to #if (RAM_SIZE < 0x40000)
# ----------------------------------------------------------------------------
CFG_OTA_ENABLE=1
CFG_OTA_COMPRESS_ENABLE=0
CFG_SINGLE_WIRE_UPGRADE_ENABLE=1
SINGLE_WIRE_UART_PORT=1

# BLE/LE Audio: default enabled (dongle requires BLE for LE Audio)
CFG_BLE_ENABLE=1
CFG_LEA_ENABLE=1
CFG_GATT_ENABLE=0
CFG_CTKD_ENABLE=0
CFG_LE_LOW_LATENCY_ENABLE=0
BLE_CONNECTION_MAX=3

# ENC (speech encoding) defaults
CFG_ENC_MIC_NUM=1
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"

# Audio codec defaults
CFG_AAC_ENABLE=1
CFG_LDAC_ENABLE=0
CFG_LHDC_ENABLE=0

# Protocol defaults
CFG_IBRT_ENABLE=1
CFG_A2DP_SUPPORT=1
CFG_HFP_SUPPORT=1
BT_DEVICE_NUM=2

INPUT_CMD=""
for arg in "$@"; do
    case "$arg" in
        chip=*)
        CHIPID="${arg#*=}"
        ;;
        tgt=*)
        TARGET_LIST="${arg#*=}"
        ;;
        gen_lib=1)
        GEN_LIB="GEN_LIB=1"
        ;;
        -r)
        GEN_LIB="GEN_LIB=1"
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
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

ISO_INTERSYS_CFG="ULL_AUDIO_GPIO_TEST=0 ISO_USE_INTERSYS2=1"

if [[ ${CFG_OTA_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_BOOT_SIZE=0x18000 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
BTH_OTA_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1"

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

if [ "${CFG_BLE_ENABLE}" == 1 ] || [ ${CFG_LEA_ENABLE} == 1 ] || [ ${CFG_CTKD_ENABLE} == 1 ] || [ ${CFG_LE_LOW_LATENCY_ENABLE} == 1 ]; then
CFG_BLE="BLE=1 GATT_OVER_BR_EDR=1 BLE_CONNECTION_MAX=${BLE_CONNECTION_MAX}"
fi

if [ ${CFG_LEA_ENABLE} == 1 ]; then
CFG_BLE="${CFG_BLE} BLE_AUDIO_ENABLED=1"
CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
fi

if [ ${CFG_CTKD_ENABLE} == 1 ]; then
CFG_BLE="${CFG_BLE} CTKD_ENABLE=1 IS_CTKD_OVER_BR_EDR_ENABLED=1"
fi

if [ ${CFG_LE_LOW_LATENCY_ENABLE} == 1 ]; then
CFG_BLE="${CFG_BLE} AOB_LOW_LATENCY_MODE=1 AOB_MOBILE_ENABLED=1"
fi

if [ ! -z $ENC_ALGO_SYS ];then
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi

if [ ${CFG_A2DP_SUPPORT} == 1 ]; then
CFG_A2DP_PROTOCOL="A2DP_SCALABLE_ON=0 A2DP_LC3_ON=0"
if [ ${CFG_AAC_ENABLE} == 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_AAC_ON=1"
fi

if [ ${CFG_LHDC_ENABLE} == 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_LHDC_ON=1 A2DP_LHDC_V3=1 A2DP_LHDCV5_ON=1"
fi

if [ ${CFG_LDAC_ENABLE} == 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_LDAC_ON=1"
fi
fi

if [ ${CFG_IBRT_ENABLE} == 0 ]; then
IBRT_CFG="IBRT=0 IBRT_UI=0"
fi

if [ ${CFG_A2DP_SUPPORT} == 0 ]; then
A2DP_CFG="BT_AVRCP_SUPPORT=0 BT_A2DP_SUPPORT=0"
fi

if [ ${CFG_HFP_SUPPORT} == 0 ]; then
HFP_CFG="BT_HFP_SUPPORT=0"
fi

if [ "$CFG_CAPSENSOR_ENABLE" == 1 ];then
CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=0 CAPSENSOR_TOUCH=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS=1"
MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS1=1"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"

CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"
BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"
BTH_ANC_CFG="ANC_APP=1"
BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

# U55 config (from Project B: ETHOSU_ARCH=u55 TFLITE_IF_TEST=1)
U55_CFG="ETHOSU_ARCH=u55 U55_TEST=1 U55_FRAMEWORK_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"
BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${CFG_CLEAN} ${CFG_ALLCLEAN}"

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
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 LEA_LHDC=0 NEW_LEA_PLAYER=1 LC3_OPT=1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 CHIP_SUBSYS_M55C1=1 SPEECH_LIB=1 \
${CP_DECODE_DECODER_CFG} \
${ISO_INTERSYS_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}"

cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 NOSTD=0 NOAPP=0 USE_MEM_CFG=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} -j8"

bth_build_cmd="T=${TARGET_LIST} BLE=1 BLE_AUDIO_ENABLED=1 IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 NEW_LEA_PLAYER=1 \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${ISO_INTERSYS_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${CFG_BTRAMRUN} \
${CFG_LANTENCY} \
POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=0 HOST_GEN_ECDH_KEY=1 \
OS_TASKCNT=30 AOB_MOBILE_ENABLED=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT} IBRT=1 IBRT_UI=1 BT_SOURCE=1 \
A2DP_DECODER_CROSS_CORE=0 ANC_APP=1 BLE_USB_AUDIO_SUPPORT=1 USB_AUDIO_DYN_CFG=0 BLE_AUDIO_CENTRAL_APP_ENABLED=1 \
BLE_AUDIO_ENABLED=1 BT_HFP_AG_ROLE=1 BT_A2DP_SRC_ROLE=1 APP_USB_A2DP_SOURCE=1 USB_AUDIO_48K=1 FREEMAN_ENABLED_STERO=1 USB_AUDIO_RECV_CHAN=2 USB_AUDIO_SEND_CHAN=1 \
USB_AUDIO_44_1K=0 USB_AUDIO_16K=0 BLE_AUDIO_24BIT=0 USB_AUDIO_16BIT=1 USB_AUDIO_32BIT=0 USB_AUDIO_24BIT=0 AUDIO_PLAYBACK_24BIT=0 \
USB_AS_DONGLE=1 LEA_LHDC=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=0 NO_OVERLAY=0 LIST_NUM=30 INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 \
TRACE_BUF_SIZE=40*1024 BLE_USB_AUDIO_IS_DONGLE_ROLE=1 AUDIO_RESAMPLE=0 LC3_OPT=1 \
GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 AUDIO_BUFFER_SIZE=90*1024 BT_DEBUG_TPORTS=0xc9c9 -j8"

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
}

if [ ! -z "${AUTO_TEST}" ]; then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} ${AUTO_TEST}"
fi

if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]];
then
target_info="cp_decode_customer "
cp_decode_customer;
fi

if [ ! -z "${GEN_LIB}" ]; then
bootloader_build="${bootloader_build} ${GEN_LIB}"
cp_subsys_build="${cp_subsys_build} ${GEN_LIB}"
cp_subsys1_build="${cp_subsys1_build} ${GEN_LIB}"
bth_build_cmd="${bth_build_cmd} ${GEN_LIB}"
fi

bootloader_build="${bootloader_build} ${LIB_DIR_CFG}"
cp_subsys_build="${cp_subsys_build} ${LIB_DIR_CFG}"
cp_subsys1_build="${cp_subsys1_build} ${LIB_DIR_CFG}"
bth_build_cmd="${bth_build_cmd} ${LIB_DIR_CFG}"

make $bootloader_build
make $cp_subsys_build
make $cp_subsys1_build
make $bth_build_cmd

# ----------------------------------------------------------------------------
# Print build info
# ----------------------------------------------------------------------------
echo ""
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

################################### end of build ###################################
