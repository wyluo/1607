#!/bin/bash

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
PROJECT_LIB_ALIAS_NAME="" # Set manually if needed; leave empty to auto-extract from filename

# Default product type (headset)
BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_HEADSET"

# Extract lib alias from filename: build_1702_cmd_06.sh -> 1702_06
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

# Default build parameters (shown when no arguments provided)
PROJECT_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=cp_decode_customer anc=1 stereo=1 interval=7500 compressed_ota=1"
PROJECT_RELEASE_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=cp_decode_customer anc=1 stereo=1 interval=7500 compressed_ota=1 release=1"

# Show usage when no arguments
[ -z "$1" ] &&{
    printf_align USAGE:
    printf_align e.g :
    printf_align "**************    build     **************"
    printf_align "${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_BUILD_PARAMETERS}"

    printf_align ""
    printf_align "**************    release     **************"
    printf_align "${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_RELEASE_BUILD_PARAMETERS}"

    printf_align ""
    printf_align "**************    opt start    **************"
    printf_align ""
    printf_align "chip=xxx"                      "build with CHIP=xxx"
    printf_align "tgt=xxx"                       "build with T=xxx"
    printf_align "decoder=xxx"                   "decoder=[ cp_decode_customer ]"
    printf_align "anc=1"                         "open ANC (anc_open)"
    printf_align "stereo=1"                      "open stereo (stereo_open)"
    printf_align "interval=xxx"                  "LE Audio frame interval us (2500/5000/7500)"
    printf_align "lea=1"                         "build with the LE audio (note: LE Audio is always enabled, kept for compatibility)"
    printf_align "le_low_latency=1"              "build with the LE low latency (AOB_LOW_LATENCY_MODE=1; halves CODEC_BUFF_FRAME_NUM, default off)"
    printf_align "compressed_ota=xxx"            "build with compressed_ota=[ 1 | 0 ] enable or disable"
    printf_align "btramrun=1"                    "build with BT RAM run"
    printf_align "gen_lib=1"                     "build with GEN_LIB=1 (generate static libraries)"
    printf_align "release=1"                     "build with the SDK release"
    printf_align "findmy=1"                      "build with the findmy"
    printf_align "auto_test=1"                   "build with the auto test"
    printf_align "u55_enable=<core>"             "enable u55 on the specified core: bth/cp and only ONE core"
    printf_align "i2c_debug=1"                   "build with i2c debug"
    printf_align "relay=1"                       "build with IBRT relay"
    printf_align "tports=xxx"                    "build with tports=[ 1 | c9 ]"
    printf_align "powersave=1"                   "build with BT power save"
    printf_align "hdt=1"                         "build with HDT support"
    printf_align "delay_test=1"                  "build with ISO time check"
    printf_align "iap2=1"                        "build with iOS iAP2"
    printf_align "fs=1"                          "build with file system"
    printf_align "rap=xxx"                       "build with rap=[ client | server | both ]"
    printf_align "BLE_PRF=1"                     "build with BLE profiles"
    printf_align "c0_as_main=1"                  "build with M55C0 as main MCU"
    printf_align "rel_make=1"                    "build with NO_REPO_INFO=1"
    printf_align "lst=1"                         "build with all lst"
    printf_align "clean=1"                       "build with clean"
    printf_align "allclean=1"                    "build with allclean"
    printf_align "deepclean=1"                   "remove lib/bes and out then exit"
    printf_align ""
    printf_align "**************    opt end      **************"
    printf_align ""

    exit
}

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

# OTA related defaults
CFG_OTA_COMPRESS_ENABLE=1

# LE low latency defaults (off: keeps 2-frame jitter buffer; on: halves CODEC_BUFF_FRAME_NUM)
CFG_LE_LOW_LATENCY_ENABLE=0

# Main MCU defaults (M55C1 as main, same as project B)
CFG_C0_AS_MAIN=0

# gen_lib / release / deepclean
GEN_LIB=""
RELEASE=0
DEEP_CLEAN=0

# Parameter parsing (key=value style)
for arg in "$@"; do
    case "$arg" in
        chip=*)
        CHIPID="${arg#*=}"
        ;;
        tgt=*)
        TARGET_LIST="${arg#*=}"
        ;;
        decoder=*)
        TARGET_CUSTOMER="${arg#*=}"
        ;;
        anc=1)
        ANC_OPEN="anc_open"
        ;;
        stereo=1)
        STEREO_OPEN="stereo_open"
        ;;
        # Kept for compatibility, LE Audio is always enabled
        lea=*)
        ;;
        le_low_latency=1)
        CFG_LE_LOW_LATENCY_ENABLE=1
        ;;
        compressed_ota=*)
        CFG_OTA_COMPRESS_ENABLE="${arg#*=}"
        ;;
        interval=*)
        CFG_DONGLE_INTERVAL="${arg#*=}"
        ;;
        btramrun=1)
        CFG_BTRAMRUN="BT_RAMRUN_NEW=1"
        ;;
        # Release mode does not generate lib; use gen_lib parameter to control separately
        gen_lib=1)
        GEN_LIB="GEN_LIB=1"
        ;;
        release=1)
        RELEASE=1
        ;;
        deepclean=1)
        DEEP_CLEAN=1
        ;;
        findmy=1)
        INCLUDE_FINDMY="findmy"
        ;;
        auto_test=1)
        AUTO_TEST="auto_test"
        ;;
        u55_enable=*)
        if [ -n "$U55_CORE" ];then
            echo "ERROR: u55_enable can only be specified once (u55 runs on one core only)"
            exit 1
        fi
        U55_CORE=${arg#u55_enable=}
        ;;
        i2c_debug=1)
        CFG_I2C_DEBUG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20"
        ;;
        # IBRT relay
        relay=1)
        IBRT_RELAY_CFG="IBRT_RELAY_ENABLED=1 BT_RAMRUN_NEW=1 IBRT_RELAY_A2DP_ENABLED=1 IBRT_RELAY_SCO_ENABLE=1 IBRT_RELAY_TWS_ENABLE=1"
        ;;
        # BT debug test ports
        tports=1)
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1"
        ;;
        tports=c9)
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xc9c9"
        ;;
        powersave=1)
        BT_POWER_SAVE_CFG="BT_POWER_SAVE=1"
        ;;
        # HDT high definition audio transport, forces BT RAM run for real-time performance
        hdt=1)
        CFG_HDT="HDT_SUPPORT=1 HDT_LE_SUPPORT=1 HDT_HW_AGC=1 BT_RAMRUN_NEW=1 BT_LOG_POWEROFF=0"
        ;;
        # Latency test
        delay_test=1)
        CFG_LANTENCY="ENABLE_ISO_TIME_CHECK=1"
        ;;
        # iOS iAP2 Apple MFi certified protocol
        iap2=1)
        IAP2_CFG="IOS_IAP2_BLUETOOTH=1 IOS_IAP2_BES_OTA_SUPPORT=1"
        ;;
        rap=client)
        BLE_RAP_CLIENT_ENABLED=1
        BLE_RAP_SERVER_ENABLED=0
        ALIAS_NAME=c
        ;;
        rap=server)
        BLE_RAP_CLIENT_ENABLED=0
        BLE_RAP_SERVER_ENABLED=1
        ALIAS_NAME=s
        ;;
        rap=both)
        BLE_RAP_CLIENT_ENABLED=1
        BLE_RAP_SERVER_ENABLED=1
        ALIAS_NAME=b
        ;;
        fs=1)
        FS_CFG="AOS_FS_ENABLE=1 LD_NOSYS_SPEC=1 FS_DEMO=1"
        ;;
        # BLE Profile service set
        BLE_PRF=1)
        BTH_BLE_PRF_CFG="BLE_PRF_BATT=1 BLE_PRF_HID=1 BLE_PRF_ANCC=1 BLE_HRPS_ENABLE=1 BLE_HRPC_ENABLE=1"
        ;;
        c0_as_main=1)
        CFG_C0_AS_MAIN=1
        ;;
        # Build without repo info
        rel_make=1)
        REL_MAKE=1
        ;;
        lst=1)
        CFG_LST="all lst"
        ;;
        clean=1)
        CFG_CLEAN="clean"
        ;;
        allclean=1)
        CFG_ALLCLEAN="allclean"
        ;;
        SKIP_PATCH=1)
        PATCH_SKIP=1
        ;;
        # Unknown parameter error
        *)
        echo -e "\nInvalid Parameter!!! -> ${arg}\n"
        continue
        ;;
    esac

    input_param_check "${arg}"
done

# Parameter validation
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
    echo "cp_decode_customer "
    exit
}

if [[ $TARGET_CUSTOMER != "cp_decode_customer" ]];then
    echo "Unsupported decoder mode: $TARGET_CUSTOMER (only cp_decode_customer is supported in this script)"
    exit 1
fi

echo "INPUT: $@"
echo "UPPER: $INPUT_CMD"

# Lib directory configuration (same for inner and outer repos)
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"
CP_PREFIX="out/${TARGET_LIST}/${TARGET_LIST}"

DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

# Deep clean: remove lib and out then exit
if [[ $DEEP_CLEAN == 1 ]]; then
    echo -e "deepclean: rm old lib & out"
    rm -f build_err.log
    rm -rf lib/bes/
    rm -rf out
    exit;
fi

# Release mode: clean old lib and force GEN_LIB
if [[ $RELEASE == 1 ]]; then
    echo -e "release"
    rm -f build_err.log
    rm -rf lib/bes/
    GEN_LIB="GEN_LIB=1"
fi

# OTA configuration
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1"
if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 SINGLE_WIRE_UART_PORT=1 \
OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0 BES_OTA=1"
# OTA_BIN_COMPRESSED=1 conflicts with FLASH_REMAP=1 (checked in common.mk)
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
else
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
fi

# iAP2 and OTA configuration linkage
if [ ! -z "$IAP2_CFG" ]; then
    if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
       BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
    else
       BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
    fi
fi

# Main MCU configuration
if ((CFG_C0_AS_MAIN == 1)); then
    CP0_DEFAULT_CFG="CHIP_SUBSYS_M55C1=1"
    BTH_DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"
else
    CP0_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C0=1"
    BTH_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1  CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1"
fi

# MCPP configuration
MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"

# BLE / LE Audio configuration (always enabled; low latency is a separate switch)
# NOTE: AOB_LOW_LATENCY_MODE=1 halves CODEC_BUFF_FRAME_NUM (20 -> 10), keep off for headset
BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1"
if [ ${CFG_LE_LOW_LATENCY_ENABLE} == 1 ]; then
    BTH_LEA_ENABLE_CFG="${BTH_LEA_ENABLE_CFG} AOB_LOW_LATENCY_MODE=1 AOB_MOBILE_ENABLED=1"
fi

# ANC configuration
BTH_ANC_CFG="ANC_APP=1"
BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

# U55 configuration (the core is selected by u55_enable=<bth/cp>)
U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

# CP subsystem configuration
BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

# A2DP codec protocol configuration
CODEC_TYPE_CFG="A2DP_AAC_ON=1 A2DP_SCALABLE_ON=0 A2DP_LDAC_ON=0 A2DP_LHDC_ON=0 A2DP_LHDCV5_ON=0 A2DP_LC3_ON=0"

# BTH extra configuration
A_BTH_EXTRA_CFG="GATT_OVER_BR_EDR=1 BT_BROWSING_SUPPORT=1"

# Bootloader build command
bootloader_build="T=prod_test/ota_copy  DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${GEN_LIB} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

# Google ecosystem configuration
GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=DSP"

# LE Audio frame interval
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

# Repo info configuration
if [[ $REL_MAKE == 1 ]]; then
    REPO_CFG="NO_REPO_INFO=1"
fi

SQRT_TABLE_CFG="EXTRA_CFLAGS=-DARM_TABLE_SQRT_Q31"

# Decode function: cp_decode_customer mode
# Builds 4 targets: bootloader + speech_lib + cp_subsys + bth
function cp_decode_customer()
{
# Speech library standalone build
# NOTE: LIB_DIR_CFG must be set here too, cp_subsys/bth fetch lib_speech/lib_psap from BES_LIB_DIR
speech_lib_build="T=noapp_test CHIP=best1702 RTOS=0 COMPILE_ONLY=1 GEN_LIB=1 DSP_LIB=1 SPEECH_LIB=1 multimedia/algorithms/src/speech/src TOOLCHAIN=armclang -j AUDIO_ANC_FIR_HW=1 SPEECH_ARMCC_LIB=1 VOICE_ASSIST_FIR_LMS_ENABLED=1 ${LIB_DIR_CFG} ${SQRT_TABLE_CFG}"

# CP subsystem decoder configuration
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 LC3_OPT=1"

# BTH main core decode configuration
BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG}"

# CP subsystem build command
cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
//${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${CODEC_TYPE_CFG} \
SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} \
${LIB_DIR_CFG} ${GEN_LIB} ${SQRT_TABLE_CFG}"

# BTH main build command (headset role)
bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_CP_SUBSYS_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_ANC_ASSIST_CFG} \
${BTH_DEFAULT_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=1 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=1 NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 HOST_GEN_ECDH_KEY=1 \
OS_TASKCNT=30 BLE_AUDIO_ENABLED=1 LEA_LHDC=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=1 NO_OVERLAY=0 LIST_NUM=30 HW_AGC=0 NEW_SWAGC_MODE=0 TRACE_BUF_SIZE=40*1024 \
BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT} FREEMAN_ENABLED_STERO=1 \
AUDIO_RESAMPLE=1 INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 LC3_OPT=1 \
SPEECH_CODEC_CAPTURE_CHANNEL_NUM=2 AUDIO_INPUT_MONO=1 \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_OTA_CFG} \
${CODEC_TYPE_CFG} \
${A_BTH_EXTRA_CFG} \
SPEECH_TX_THIRDPARTY=1 \
${REPO_CFG} \
${CFG_BTRAMRUN} \
${CFG_I2C_DEBUG} \
${CFG_LST} \
${BTH_BLE_PRF_CFG} \
${CFG_CLEAN} \
${CFG_ALLCLEAN} \
${IBRT_RELAY_CFG} \
${FS_CFG} \
${IAP2_CFG} \
${CFG_LANTENCY} \
${BT_TPORTS_CFG} \
${BT_POWER_SAVE_CFG} \
${LIB_DIR_CFG} ${GEN_LIB} ${SQRT_TABLE_CFG} -j8"

# Stereo configuration
if [[ $STEREO_OPEN == "stereo_open" ]]; then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT}"
bth_build_cmd="${bth_build_cmd} FREEMAN_ENABLED_STERO=1"
speech_lib_build="${speech_lib_build} ANC_ASSIST_SUPPORT_FOUR_REF=1 FREEMAN_ENABLED_STERO=1"
fi

# ANC configuration
if [[ $ANC_OPEN == "anc_open" ]]; then
echo "Build Speech LIB"
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55"
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS ${MCPP_CP_CFG} SPEECH_ARMCC_LIB=1 CMSIS_M55_LIB=1 DSP_LIB=0 FIR_LMS_AEC_ENABLED=1"
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} VOICE_ASSIST_ANC=M55 AUDIO_ANC_TT_HW=1 VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS AUDIO_ANC_FIR_HW=1 AUDIO_DEBUG_CMD=1 \
ANC_FF1_ENABLED=1 ANC_FF2_ENABLED=1 ANC_FF3_ENABLED=1 ANC_FB1_ENABLED=1"
fi

# FindMy configuration
if [[ $INCLUDE_FINDMY == "findmy" ]]; then
bth_build_cmd="${bth_build_cmd} FINDMY_ENABLE=1"
fi

# U55 configuration (u55 runs on ONE core only: u55_enable=bth/cp)
# Should change FLASH_SIZE=0x400000 depends on your project
if [ -n "$U55_CORE" ];then
    case "$U55_CORE" in
        bth)  bth_build_cmd="${bth_build_cmd} ${U55_CFG}";;
        cp)   cp_subsys_build="${cp_subsys_build} ${U55_CFG} FLASH_SIZE=0x400000";;
        *)    echo "ERROR: u55_enable=$U55_CORE is not supported (bth/cp)"; exit 1;;
    esac
    echo "u55 enabled on core: $U55_CORE"
fi
}

# Select decode function based on decoder parameter
target_info="cp_decode_customer "
cp_decode_customer;

# Auto test configuration
if [[ $AUTO_TEST == "auto_test" ]]; then
bth_build_cmd="${bth_build_cmd} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

##################################### built-in patches (apply before build) #####################################
# Embedded-patch mechanism: before compiling, apply the diff(s) defined below as heredocs
# to the local code, so local-only modifications are always restored before each build.
# - If a patch is already applied, it is detected via `git apply --check --reverse` and skipped.
# - If a patch cannot be applied (context mismatch/conflict), the build aborts.
# - To skip all built-in patches: SKIP_PATCH=1 ./build_1702_cmd_06.sh ...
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
diff --git a/config/best1702/mem_cfg.mk b/config/best1702/mem_cfg.mk
index 619758314..7f6885f53 100644
--- a/config/best1702/mem_cfg.mk
+++ b/config/best1702/mem_cfg.mk
@@ -298,6 +298,8 @@ KBUILD_CPPFLAGS += \
                 -DSYS_HIFI4C0_AXI_RAM_BASE=0x027C0000 \
                 -DSYS_HIFI4C0_AXI_RAM_SIZE=0x0
 else
+# C1 on-chip ANC: move C2's idle shared-TCM quota (256KB ITCM + 256KB DTCM)
+# to C1 DTCM (1MB -> 1.5MB). C2 must stay disabled (no cp_subsys2 in use).
 KBUILD_CPPFLAGS += \
                         -DSYS_M55C0_ITCM_BASE=0x01100000 \
                         -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
@@ -306,11 +308,11 @@ KBUILD_CPPFLAGS += \
                         -DSYS_M55C1_ITCM_BASE=0x01900000 \
                         -DSYS_M55C1_ITCM_SIZE=0x00080000 \
                         -DSYS_M55C1_DTCM_BASE=0x21800000 \
-                        -DSYS_M55C1_DTCM_SIZE=0x00100000 \
+                        -DSYS_M55C1_DTCM_SIZE=0x00180000 \
                         -DSYS_M55C2_ITCM_BASE=0x01D80000 \
-                        -DSYS_M55C2_ITCM_SIZE=0x00040000 \
+                        -DSYS_M55C2_ITCM_SIZE=0x00000000 \
                         -DSYS_M55C2_DTCM_BASE=0x21D00000 \
-                        -DSYS_M55C2_DTCM_SIZE=0x00040000 \
+                        -DSYS_M55C2_DTCM_SIZE=0x00000000 \
                         -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                         -DSYS_HIFI4C0_DTCM_BASE=0x20b00000 \
                         -DSYS_HIFI4C0_DTCM_SIZE=0x0 \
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

if [[ "${PATCH_SKIP}" != "1" ]]; then
    apply_builtin_patch "c2-tcm-to-c1"
fi

# Remove old output bins
rm -f out/cp_subsys/cp_subsys.bin
rm -f out/best1702_ibrt/best1702_ibrt.bin

# Build execution
make $bootloader_build

# Speech library is built only when the noapp_test target exists in the repo
if [ -f config/noapp_test/target.mk ]; then
    make $speech_lib_build
fi
make $cp_subsys_build
make $bth_build_cmd

# Restore local-only patches applied before build (keep working tree clean)
if [[ "${PATCH_SKIP}" != "1" ]]; then
    git restore config/best1702/mem_cfg.mk
fi

# Build info output
echo ""
echo "target_info: "
echo "$target_info"
echo ""
echo "bootloader:"
echo "make $bootloader_build"
echo ""
echo "speech_lib_build:"
echo "make $speech_lib_build"
echo ""
echo "cp_subsys_build:"
echo "make $cp_subsys_build"
echo ""
echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

if [ ! -z "$ALIAS_NAME" ]; then
cp -v ${CP_PREFIX}.bin ${CP_PREFIX}_${ALIAS_NAME}.bin;
fi

################################### end of build  start ###################################

# Compressed OTA post-processing (only when not release mode and compressed OTA enabled)
if [ "${CFG_OTA_COMPRESS_ENABLE}" == 1 ] && [ "${RELEASE}" != 1 ]; then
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

################################### release script ###################################
# Release packaging
if [[ ${RELEASE} == 1 ]]; then
rm -rf lib/bes/

EXPORT_FILE_DIR="$EXPORT_FILE_DIR
`cat <<-EOF
tools/cust/${SH_SELF_NAME}
EOF
`
"

. `dirname $0`/../relsw_ibrt_common.sh
fi
################################### end of release script ###################################
