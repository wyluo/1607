#!/bin/bash

export CROSS_COMPILE="ccache arm-none-eabi-"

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
PROJECT_LIB_ALIAS_NAME="" # Specify your library alias here. If none is provided, it will be extracted from the current shell file.
BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_EARBUDS"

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

PROJECT_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic ctkd=1 lea=1 aac=1 ldac=1 compressed_ota=1 drc=hw_drc kws=1"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic ctkd=1 lea=1 aac=1 ldac=1 compressed_ota=1 drc=hw_drc kws=1 -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic ctkd=1 lea=1 aac=1 ldac=1 compressed_ota=1 drc=hw_drc kws=1"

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
    printf_align "stereo_open",                 "build with the stereo or TWS default"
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
    printf_align "micrec=xxx"                   "build with micrec=[ 1 | 2 ], 1-single mic recording, 2-dual mic recording"
    printf_align ""
    printf_align "**************    opt end      **************"
    printf_align ""

    exit
}

# init INPUT_CMD
INPUT_CMD=""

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

SINGLE_WIRE_UART_PORT=1
BLE_CONNECTION_MAX=3
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
BT_DEVICE_NUM=2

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
        ota=*)
        CFG_OTA_ENABLE="${arg#*=}"
        ;;
        compressed_ota=*)
        CFG_OTA_ENABLE=1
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
        stereo_open)
        STEREO_OPEN="stereo_open"
        BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_HEADSET"
        ;;
        findmy)
        INCLUDE_FINDMY="findmy"
        ;;
        auto_test)
        AUTO_TEST="AUTO_TEST=1"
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
        multilink=*)
        BT_DEVICE_NUM="${arg#*=}"
        ;;
        ble=1)
        CFG_BLE_ENABLE=1
        ;;
        ble_cnt=*)
        BLE_CONNECTION_MAX="${arg#*=}"
        ;;
        ctkd=*)
        CFG_CTKD_ENABLE="${arg#*=}"
        ;;
        lea=*)
        CFG_LEA_ENABLE="${arg#*=}"
        ;;
        le_low_latency=*)
        CFG_LE_LOW_LATENCY_ENABLE="${arg#*=}"
        ;;
        kws=1)
        CFG_KWS="NN_KWS=1"
        # CFG_KWS="${CFG_KWS} AUDIO_DEBUG=1"
        CFG_KWS="${CFG_KWS} SMART_VOICE=1"
        CFG_KWS="${CFG_KWS} USE_THIRDPARTY=1"
        CFG_KWS="${CFG_KWS} SMART_VOICE_KWS_AQE=1"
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
        tota=*)
        CFG_TOTA_ENABLE="${arg#*=}"
        ;;
        btramrun=1)
        CFG_BTRAMRUN="BT_RAMRUN_NEW=1"
        ;;
        bis=*)
        CFG_BIS_ENABLE="${arg#*=}"
        ;;
        becon=*)
        CFG_BECO_ENABLE="${arg#*=}"
        ;;
        build_jobs=*)
        BUILD_JOBS="${arg#*=}"
        ;;
        trace_buf_size=*)
        TRACE_BUF_SIZE="${arg#*=}"
        ;;
        audio_buf_size=*)
        AUDIO_BUFFER_SIZE="${arg#*=}"
        ;;
        drc=*)
        CFG_DRC_CUSTOMER="${arg#*=}"
        ;;
        gerrit_pick=*)      GERRIT_PICK="${arg#*=}" ;;
        gerrit_revert=*)    GERRIT_REVERT="${arg#*=}" ;;
        gerrit_pick_and_revert=*) GERRIT_PICK_REVERT="${arg#*=}" ;;
        *)
        echo -e "\nInvalid Parameter!!! -> ${arg}\n"
        continue
        ;;
    esac

    input_param_check "${arg}"
done

############################ Gerrit build-time cherry-pick (gerrit_pick.sh) start ############################
# Cherry-pick the gerrit changes listed below before the build, and revert them
# automatically when the build ends (including failure or INT/TERM interruption).
# The pick/revert/repo-locate logic lives in gerrit_pick.sh next to this script
# (generic tool); this script only passes the change URLs.
# Switches (environment variables, or GERRIT_* args anywhere on the command line):
#   GERRIT_PICK=0        do not pick before build (forced pick when GERRIT_PICK_REVERT=1, highest priority)
#   GERRIT_REVERT=0      do not revert after build, keep picks in the working tree (state file is kept;
#                        leftovers are reverted automatically before the next pick; manual revert also works)
#   GERRIT_PICK_REVERT=1   validate the pick+revert loop only, no build
# Combination semantics:
#   PICK=1 REVERT=1 (default)  pick -> build -> revert
#   PICK=1 REVERT=0            pick -> build -> keep
#   PICK=0 REVERT=1            no pick; clean leftover picks before build (idempotent, no-op if none)
#   PICK=0 REVERT=0            do not touch gerrit, plain build
GERRIT_PICK_URLS=(
    "https://partner-gerrit.bestechnic.com/c/p-rc-sdk/bes-rc-sdk/+/26106"
)
GERRIT_PICK=${GERRIT_PICK:-0}
GERRIT_REVERT=${GERRIT_REVERT:-0}
GERRIT_PICK_REVERT=${GERRIT_PICK_REVERT:-0}

# this script lives in tools/cust/, so the repo root is three levels up
PROJ_ROOT=$(cd "$SH_DIRECTORY/../.." && pwd)
GERRIT_PICK_TOOL=${GERRIT_PICK_TOOL:-"$SH_DIRECTORY/gerrit_pick.sh"}

GERRIT_PICK_EFF=$GERRIT_PICK
[ "$GERRIT_PICK_REVERT" = "1" ] && GERRIT_PICK_EFF=1

if [ "$GERRIT_PICK_EFF" = "1" ]; then
    # with revert enabled (or TEST mode) install traps: build end/failure/interrupt all revert;
    # with GERRIT_REVERT=0 no trap is installed and picks stay in the working tree;
    # save $? first so a revert failure does not mask the original build exit code
    if [ "$GERRIT_PICK_REVERT" = "1" ] || [ "$GERRIT_REVERT" = "1" ]; then
        trap 'rc=$?; bash "$GERRIT_PICK_TOOL" revert --root "$PROJ_ROOT"; exit $rc' EXIT
        trap 'exit 130' INT
        trap 'exit 143' TERM
    fi
    if ! bash "$GERRIT_PICK_TOOL" pick "${GERRIT_PICK_URLS[@]}" --root "$PROJ_ROOT"; then
        echo "#######################################"
        echo "######## gerrit cherry-pick failed! build skipped #########"
        echo "#######################################"
        exit 1
    fi
    echo ""
    echo "===== gerrit-pick: all changes applied, start build ====="
    if [ "$GERRIT_PICK_REVERT" = "1" ]; then
        echo "[gerrit-pick] GERRIT_PICK_REVERT=1 -> skip build and revert now"
        exit 0
    fi
else
    if [ "$GERRIT_REVERT" = "1" ]; then
        echo "[gerrit-pick] GERRIT_PICK=0, GERRIT_REVERT=1 -> clean leftover picks before build"
        bash "$GERRIT_PICK_TOOL" revert --root "$PROJ_ROOT" \
            || echo "[gerrit-pick] WARNING: revert had failures, build continues with current tree"
    else
        echo "[gerrit-pick] GERRIT_PICK=0 GERRIT_REVERT=0 -> skip gerrit pick/revert"
    fi
fi
############################ Gerrit build-time cherry-pick end ############################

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

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

# parallel jobs for all make stages (all cores by default; cap via env if needed, e.g. BUILD_JOBS=16 ./this.sh ...)
BUILD_JOBS=${BUILD_JOBS:-$(nproc)}

TRACE_BUF_SIZE=${TRACE_BUF_SIZE:-"30*1024"}

AUDIO_BUFFER_SIZE=${AUDIO_BUFFER_SIZE:-"80*1024"}

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

if [ ! -z "$GEN_LIB" ] || [ ! -z "$CFG_CLEAN" ] || [ ! -z "$CFG_ALLCLEAN" ]; then
    echo -e "rm old lib"
    if [ ! -z $LIB_DIR_CFG ]; then
    rm -rf $LIB_DIR_CFG
    fi
    rm -rf out
fi

if [[ "${CFG_OTA_ENABLE}" == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_BOOT_SIZE=0x20000 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
BTH_OTA_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000 OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0"

if [[ "${CFG_OTA_COMPRESS_ENABLE}" == 1 ]]; then
SINGLE_WIRE_UART_PORT=1
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 FLASH_REMAP=0 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=0"
else
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=1"
fi

if [[ "${CFG_SINGLE_WIRE_UPGRADE_ENABLE}" == 1 ]]; then
SINGLE_WIRE_UART_PORT=3
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PMU=1"
BTH_OTA_CFG="${BTH_OTA_CFG} SINGLE_WIRE_UART_PMU=1"
fi

BTH_OTA_CFG="${BTH_OTA_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE}"
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"
fi

if [ "${CFG_BLE_ENABLE}" == 1 ] || [ "${CFG_LEA_ENABLE}" == 1 ] || [ "${CFG_CTKD_ENABLE}" == 1 ] || [ "${CFG_LE_LOW_LATENCY_ENABLE}" == 1 ]; then
CFG_BLE="BLE=1 GATT_OVER_BR_EDR=1 BLE_CONNECTION_MAX=${BLE_CONNECTION_MAX}"
fi

if [ "${CFG_LEA_ENABLE}" == 1 ]; then
CFG_BLE="${CFG_BLE} BLE_AUDIO_ENABLED=1"
CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
fi

if [ "${CFG_CTKD_ENABLE}" == 1 ]; then
CFG_BLE="${CFG_BLE} CTKD_ENABLE=1 IS_CTKD_OVER_BR_EDR_ENABLED=1"
fi

if [ "${CFG_LE_LOW_LATENCY_ENABLE}" == 1 ]; then
CFG_BLE="${CFG_BLE} AOB_LOW_LATENCY_MODE=1 AOB_MOBILE_ENABLED=1"
fi

if [ "${CFG_BIS_ENABLE}" == 1 ]; then
CFG_BLE="${CFG_BLE} BIS_SELFSCAN_ENABLED=1"
fi

if [ "{$CFG_BECO_ENABLE}" == 1 ];then
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
else
BECO_CFG_SYS="BECO=0"
fi

# ENC
if [ ! -z "{$ENC_ALGO_SYS}" ];then
CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi

CFG_A2DP_PROTOCOL="A2DP_SCALABLE_ON=0 A2DP_LC3_ON=0"
if [ "${CFG_AAC_ENABLE}" == 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_AAC_ON=1"
fi

if [ "${CFG_LHDC_ENABLE}" == 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_LHDC_ON=1 A2DP_LHDC_V3=1 A2DP_LHDCV5_ON=1"
fi

if [ "${CFG_LDAC_ENABLE}" == 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_LDAC_ON=1"
fi

# Capsensor
if [ "${CFG_CAPSENSOR_ENABLE}" == 1 ];then
CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=0 CAPSENSOR_TOUCH=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

if [ "${CFG_MICREC_ENABLE}" == 1 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1 SINGLE_DEVICE_REC=1"
elif [ "${CFG_MICREC_ENABLE}" == 2 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1 SINGLE_DEVICE_REC=0"
fi

if [ "${CFG_DRC_CUSTOMER}" == "hw_drc" ];then
CFG_DRC="HW_DAC_IIR_EQ_PROCESS=1 SW_IIR_EQ_PROCESS=0 HW_DAC_DRC=1 HW_DAC_IIR_LIMITER=1"
fi

if [ "${CFG_GFPS_ENABLE}" == 1 ];then
GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"
fi

if [ "${CFG_TOTA_ENABLE}" == 1 ];then
TOTA_CFG="TOTA_v2=1"
fi

# MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"
# MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS1=1"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"

CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

BTH_ANC_CFG="ANC_APP=1"

BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 U55_SRAM_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC TFLITE_IF_TEST_MODEL=ethos-u55-128/conv_1_4_256k"

U55_CFG_APSRAM="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 U55_APSRAM_TEST=1 MEM_USE_BBPLL=1 APSRAM_ENABLE=1 APSRAM_SPEED=400 NN_DATA_RAM_LOC=PSRAM_DATA_LOC NN_MODEL_RAM_LOC=PSRAM_DATA_LOC TFLITE_IF_TEST_MODEL=ethos-u55-128/conv_1_4_256k"

BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG} BTC_ROM_RAM_SIZE=0"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy DEBUG=1 USE_MEM_CFG=1 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${CFG_CLEAN} ${CFG_ALLCLEAN}"

# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=MAIN"

function cp_decode_customer()
{
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 CHIP_SUBSYS_M55C1=1 CHIP_DMA_CFG_IDX=1 \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${CFG_A2DP_PROTOCOL} \
${GEMINI_CFG} \
SPEECH_LIB=1"

cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 NOSTD=0 NOAPP=0 USE_MEM_CFG=1"

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID ${BTH_DECODE_CP_DECODER_CFG} ${CFG_A2DP_PROTOCOL} ${CFG_BLE} ${BTH_CUSTOMER_CFG} ${MCPP_BTH_CFG} ${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} ${BTH_CP_SUBSYS1_CFG} ${GEMINI_CFG} ${GFPS_CFG} ${CFG_BTRAMRUN} ${CFG_I2C_DEBUG} ${BTH_BLE_PRF_CFG} ${CFG_CLEAN} \
${CFG_ALLCLEAN} ${IBRT_RELAY_CFG} ${BT_TPORTS_CFG} ${CFG_DRC} ${TOTA_CFG} \
CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 ${CFG_KWS}"

if [[ "$STEREO_OPEN" == "stereo_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1"
cp_subsys1_build="${cp_subsys1_build} FREEMAN_ENABLED_STERO=1"
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1"
fi

if [[ "$ANC_OPEN" == "anc_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} ${BTH_ANC_ASSIST_CFG} VOICE_ASSIST_ANC=M55 "
fi

if [[ "$U55_OPEN" == "u55_open" ]];
then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ "$U55_OPEN" == "u55_subsys_open" ]];
then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi
}

function main_mcu_decode_customer()
{
    bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID ${BTH_OTA_CFG} ${BTH_SYS_CFG} ${CFG_BLE} ${CFG_DRC} \
        CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 \
        IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
        IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
        POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=0 \
        SUPPORT_SIRI=0 BLE_AUDIO_ENABLED=0 \
        NO_WDT=1 \
        NO_CP=1 \
        BLE=1 ${CFG_KWS}" 
}

if [ ! -z "$AUTO_TEST" ]; then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

if [[ "$TARGET_CUSTOMER" == "cp_decode_customer" ]];
then
cp_decode_customer;
elif [[ "$TARGET_CUSTOMER" == "main_core_decoder" ]];
then
main_mcu_decode_customer;
fi

if [ -n "$CFG_CLEAN" ]; then
bootloader_build="$bootloader_build ${CFG_CLEAN}"
fi
if [ -n "$CFG_ALLCLEAN" ]; then
bootloader_build="$bootloader_build ${CFG_ALLCLEAN}"
fi
if [ -n "$CFG_LST" ]; then
bootloader_build="$bootloader_build ${CFG_LST}"
fi
if [ -n "$GEN_LIB" ]; then
bootloader_build="$bootloader_build ${GEN_LIB}"
fi
if [ ! -z "$LIB_DIR_CFG" ]; then
bootloader_build="$bootloader_build ${LIB_DIR_CFG}"
fi
bootloader_build="$bootloader_build -j${BUILD_JOBS}"

if [ -n "$CFG_CLEAN" ]; then
cp_subsys_build="$cp_subsys_build ${CFG_CLEAN}"
fi
if [ -n "$CFG_ALLCLEAN" ]; then
cp_subsys_build="$cp_subsys_build ${CFG_ALLCLEAN}"
fi
if [ -n "$CFG_LST" ]; then
cp_subsys_build="$cp_subsys_build ${CFG_LST}"
fi
if [ -n "$GEN_LIB" ]; then
cp_subsys_build="$cp_subsys_build ${GEN_LIB}"
fi
if [ ! -z "$LIB_DIR_CFG" ]; then
cp_subsys_build="$cp_subsys_build ${LIB_DIR_CFG}"
fi
cp_subsys_build="$cp_subsys_build -j${BUILD_JOBS}"

if [ -n "$CFG_CLEAN" ]; then
cp_subsys1_build="$cp_subsys1_build ${CFG_CLEAN}"
fi
if [ -n "$CFG_ALLCLEAN" ]; then
cp_subsys1_build="$cp_subsys1_build ${CFG_ALLCLEAN}"
fi
if [ -n "$CFG_LST" ]; then
cp_subsys1_build="$cp_subsys1_build ${CFG_LST}"
fi
if [ -n "$GEN_LIB" ]; then
cp_subsys1_build="$cp_subsys1_build ${GEN_LIB}"
fi
if [ ! -z "$LIB_DIR_CFG" ]; then
cp_subsys1_build="$cp_subsys1_build ${LIB_DIR_CFG}"
fi
cp_subsys1_build="$cp_subsys1_build -j${BUILD_JOBS}"

bth_build_cmd="${bth_build_cmd} TRACE_BUF_SIZE=${TRACE_BUF_SIZE} AUDIO_BUFFER_SIZE=${AUDIO_BUFFER_SIZE}"
if [ -n "$CFG_CLEAN" ]; then
bth_build_cmd="$bth_build_cmd ${CFG_CLEAN}"
fi
if [ -n "$CFG_ALLCLEAN" ]; then
bth_build_cmd="$bth_build_cmd ${CFG_ALLCLEAN}"
fi
if [ -n "$CFG_LST" ]; then
bth_build_cmd="$bth_build_cmd ${CFG_LST}"
fi
if [ -n "$GEN_LIB" ]; then
bth_build_cmd="$bth_build_cmd ${GEN_LIB}"
fi
if [ ! -z "$LIB_DIR_CFG" ]; then
bth_build_cmd="$bth_build_cmd ${LIB_DIR_CFG}"
fi
bth_build_cmd="$bth_build_cmd -j${BUILD_JOBS}"

##################################### prebuilt libs pre-check (common) #####################################
source "$(dirname "$0")/lib_check.sh"
bes_lib_check "bootloader" "${bootloader_build}"
bes_lib_check "cp_subsys" "${cp_subsys_build}"
bes_lib_check "cp_subsys1" "${cp_subsys1_build}"
bes_lib_check "bth" "${bth_build_cmd}"
bes_lib_check_finish

make $bootloader_build
make $cp_subsys_build
make $cp_subsys1_build
make $bth_build_cmd

if [ "${CFG_OTA_COMPRESS_ENABLE}" == 1 ] && [ -z "${GEN_LIB}" ]; then
BUILD_BINARY_FILE="out/${TARGET_LIST}/${TARGET_LIST}.bin"
if [ -f "${BUILD_BINARY_FILE}" ]; then
./tools/build_compressed_ota.sh ${BUILD_BINARY_FILE} out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
python ./tools/generate_crc32_of_image.py ./out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
if [ -f crc.bin ]; then
    rm crc.bin
fi

if [ -f magic.bin ]; then
    rm magic.bin
fi
rm -f *.bin.converted.bin 2>/dev/null
fi
fi

echo ""
echo "target_info:"
echo "$TARGET_CUSTOMER"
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

# <?xml version="1.0" encoding="UTF-8"?>
# <manifest>
#   <remote name="ai" fetch="../../ai" alias="origin" review="ssh://172.16.40.40:29418/ai"/>
#   <remote name="hifi4" fetch="../../hifi4" review="ssh://172.16.40.40:29418/hifi4"/>
#   <remote name="origin" fetch="../../bes-aos" review="ssh://172.16.40.40:29418/bes-aos"/>
#   <remote name="wifi" fetch="../../wifi" alias="origin" review="ssh://172.16.40.40:29418/wifi"/>
  
#   <default remote="origin" revision="rel/base_rc07_03" sync-j="4"/>
  
#   <project name="CMSIS-DSP" path="platform/cmsis/DSP_Lib" remote="ai" revision="613092a41398ed1813f39d3c2167572b0216352d" upstream="rel/base_rc07_03" dest-branch="rel/base_rc07_03"/>
#   <project name="CMSIS-NN" path="nn/cmsis-nn" remote="ai" revision="c68cd9abc65acfa18eb5e07d40c7bd3e46cb90b0" upstream="ai-v7.0.0" dest-branch="ai-v7.0.0"/>
#   <project name="algorithms-src" path="multimedia/algorithms" revision="ba63a5a7ebf604d82b53898a9ae9ecdbf6da144c" upstream="ep_lite_v1.0" dest-branch="ep_lite_v1.0">
#     <linkfile src="." dest="hifi/multimedia/algorithms"/>
#   </project>
#   <project name="aos-docs" path="docs" revision="c33d4daca8895ca295ad4d74d6c57a60c53731bb" upstream="rel/base_rc07_03" dest-branch="rel/base_rc07_03"/>
#   <project name="apps/aiot" path="apps/aiot_generic/prj" remote="wifi" revision="47893062103791ccd8ba81f7e325493490a5eaa6" upstream="rc07" dest-branch="rc07"/>
#   <project name="bes-nn" path="nn" remote="ai" revision="f4b8378806e07c2df34f897e55941ae4a2459998" upstream="master" dest-branch="master"/>
#   <project name="bes-nn-libs" path="hifi/nn/hifi4" remote="ai" revision="1ad0eca940ea4c813902c8aa43d799d2e4a31ad1" upstream="hifi4" dest-branch="hifi4"/>
#   <project name="bes-nn-libs" path="hifi/nn/hifi5" remote="ai" revision="acd68985eae09c0c673eef672299475d63793225" upstream="hifi5" dest-branch="hifi5"/>
#   <project name="bsp-src" path="." revision="5badc0a2cf89f73f2186f3eff596ab508dbfb74e" upstream="rc07" dest-branch="rc07">
#     <linkfile src="services/mcpp" dest="hifi/services/mcpp"/>
#     <linkfile src="apps/mcpp_algo" dest="hifi/services/mcpp_algo"/>
#   </project>
#   <project name="bthost-src" path="bthost" revision="ec0f892fd965da0dae55687ed95b6ee2ad674e3b" upstream="bth_v1.0" dest-branch="bth_v1.0"/>
#   <project name="ethos-u-core-driver" path="hifi/nn/ethosu-driver" remote="ai" revision="bc5b15643ca74a8faf0d59b786ba08001c3b2da1" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="ethos-u-core-driver" path="nn/ethosu-driver" remote="ai" revision="bc5b15643ca74a8faf0d59b786ba08001c3b2da1" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="ethos-u-core-platform" path="nn/ethosu-platform" remote="ai" revision="238d943e645e76ceea6bf64d35cb49bbace571b3" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="ethos-u-core-software" path="nn/ethosu-software" remote="ai" revision="815c06514f53ca7c9e95214694f6ed3e37ba920f" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="hifi4" path="hifi" remote="hifi4" revision="537f15e0f8ed37eef304d18636c81f99c7f37c39" upstream="tp/feat-rc07" dest-branch="tp/feat-rc07"/>
#   <project name="hifi4-mm-lib" path="multimedia/libs/mm-lib" remote="hifi4" revision="00ecd94c76b1f2b557ebed5f3afead7198c60d70" upstream="rc07" dest-branch="rc07"/>
#   <project name="hifi4-mm-lib" path="hifi/multimedia/libs/mm-lib" remote="hifi4" revision="00ecd94c76b1f2b557ebed5f3afead7198c60d70" upstream="rc07" dest-branch="rc07" clone-depth="1"/>
#   <project name="libc_adapter" remote="wifi" revision="3fce998f6ff68120d45fbb03f39b170aa24693ce" upstream="rc07" dest-branch="rc07"/>
#   <project name="multimedia-src" path="multimedia" revision="4fa684b72552eac7e48c77a7cccf79e562d01d37" upstream="rc07" dest-branch="rc07"/>
#   <project name="net" remote="wifi" revision="92fa2059dc92cc7d163e11e80708e8294347402d" upstream="rc07" dest-branch="rc07"/>
#   <project name="services/aiot" remote="wifi" revision="b58eedab3907e63dc984611a6577c2b32f8cf1e9" upstream="rc07" dest-branch="rc07"/>
#   <project name="shared-apps" path="shared_apps" revision="99a7740ef695451a3db5fcc01ab8b6c082d6d72d" upstream="rel/base_rc07_03" dest-branch="rel/base_rc07_03"/>
#   <project name="smf-lib" path="multimedia/smf" revision="5c35b0d0351dc6d24cbdd050974d5dbf6a0738c5" upstream="rc07" dest-branch="rc07"/>
#   <project name="tflite-micro" path="nn/tflite-micro" remote="ai" revision="9d197ccce72d9e79f48c19d7053524c0d07872ed" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="thirdparty-lib" path="thirdparty" revision="d7581be19f3d4f18181d4f01cf49661bf7ea86e6" upstream="rc07" dest-branch="rc07"/>
# </manifest>
