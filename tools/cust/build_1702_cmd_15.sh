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

# E26Lite baseline feature set, see E26Lite-能力匹配与开宏说明.md
# ldac=1 needs Sony LDAC licence (business item). Verified to build clean on this
# SDK (EXIT=0, +31KB FLASH / +9KB RAM, and a2dp_codec_ldac_elements advertises
# 44.1/48/88.2/96kHz + Mono/Dual/Stereo), so the code side is ready. Keep it OUT of
# the default set until the licence is approved; the E26Lite spec also asks for a
# separate LDAC-only firmware for Android, so enabling it per build via the command
# line is the intended usage:
#   ldac=1
# findmy is disabled for now: thirdparty/ios-find-my/src only ships findmy_config.cpp,
# the other sources listed in its Makefile (findmy.cpp / findmy_crypto.cpp / *_ctrl_point.cpp)
# are not delivered, so libfindmy_crypto.a can be neither built nor found as a prebuilt lib:
#   findmy
# tota=1 is required together with anc: anc_cfg.mk sets TOTA_v2:=1 for APP_ANC_TEST,
# and a command line TOTA_v2=0 would override it and break services/anc_spp_tool.
# anc=anc_open (not anc_fir_open): anc_cfg.mk already enables ANC_FF_ENABLED=1 +
# ANC_FB_ENABLED=1, i.e. the Hybrid FF+FB ANC the customer asks for. anc_fir_open adds
# the adaptive FIR and needs the cp_subsys1 image (CP1_AS_SUBSYS=1 + DSP_M55C1=1 +
# `make T=cp_subsys1`), which does not fit its 256KB RAM region, and without it the BTH
# link fails on cp_subsys1_*/app_dsp_m55c1_* undefined references. The anc_fir_open
# branch below is kept for the future FIR project, do not enable it as-is.
# micrec is deliberately NOT in the default set: dual-mic recording and smart voice
# currently conflict over the mic, so this is a temporary workaround, not a decision.
# With both enabled, AI_COUNT becomes 2 > 1 -> IS_MULTI_AI_ENABLED (common.mk:2205),
# and app_ai_setup_complete_handle() (ai_thread.cpp:1214) returns early because
# AI_SPEC_BES never sets currentAiSpec. That skips THIRDPARTY_HW_DETECT_START and
# app_ai_voice_stream_control(true), so the always-on KWS and mic never start. Also,
# an active AIV_USER_REC switches the capture stream to MODE_RECORD, dropping KWS.
# Re-enable when the mic conflict is fixed (micrec=1 -> single-device recording,
# micrec=2 -> two earbuds over IBRT with cross-ear sync, which E26Lite needs).
PROJECT_FEATURE_CFG="enc=2mic anc=anc_open capsensor=1 ble=1 ble_cnt=4 ctkd=1 gatt_over_er_bdr=1 kws=1 iap2=1 gfps=1 multilink=2 ota=1 compressed_ota=1 tota=1 eq=hw"
PROJECT_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=main_core_decoder ${PROJECT_FEATURE_CFG}"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=main_core_decoder ${PROJECT_FEATURE_CFG} -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=main_core_decoder ${PROJECT_FEATURE_CFG}"

# Print "<script> <params...>" wrapped into short lines joined by trailing "\",
# so that nothing sits on a terminal wrap boundary. Copying a single 200+ char
# line out of a wrapped terminal silently drops the space at the wrap point
# (e.g. "ble_cnt=4 ctkd=1" becomes "ble_cnt=4ctkd=1"), which turns two params
# into one bogus one. One token per short line avoids that entirely.
print_cmd_multiline() {
    local extra="$1"
    local toks="chip=best1702 tgt=best1702_ibrt decoder=main_core_decoder ${PROJECT_FEATURE_CFG} ${extra}"
    local line="   "
    local t

    printf_align "${SH_DIRECTORY}/${SH_SELF_NAME} \\"
    for t in $toks; do
        if [ $(( ${#line} + ${#t} + 1 )) -gt 62 ]; then
            printf_align "${line} \\"
            line="   "
        fi
        line="${line} ${t}"
    done
    printf_align "${line}"
}

[ -z "$1" ] &&{
    printf_align USAGE:
    printf_align e.g :
    printf_align "**************    build     **************"
    print_cmd_multiline ""

    printf_align ""
    printf_align "**************    release     **************"
    print_cmd_multiline "-r"

    printf_align ""
    printf_align "**************    customer build     **************"
    print_cmd_multiline ""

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
    printf_align "micrec=xxx"                   "build with micrec=[ 1 | 2 ], 1-single device recording, 2-dual device (IBRT) recording"
    printf_align "enc=xxx"                      "build with enc=[ 1mic | 2mic | 3mic | 4mic ], 4mic needs 3 analog + 1 digital mic"
    printf_align "eq=hw | eq=sw"                "build with eq=[ hw | sw ], hw is the codec DAC IIR (target default), sw is the software IIR"
    printf_align "iap2=1",                      "build with the iAP2 (iOS MFi accessory protocol)"
    printf_align "gfps=1",                      "build with the Google Fast Pair (implies ble=1)"
    printf_align "hearing=1",                   "build with hearing compensation / personalized listening test"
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

CFG_OTA_ENABLE=1
CFG_OTA_COMPRESS_ENABLE=1
CFG_SINGLE_WIRE_UPGRADE_ENABLE=0
SINGLE_WIRE_UART_PORT=1
CFG_BLE_ENABLE=0
CFG_LEA_ENABLE=0
GATT_OVER_BR_EDR=0
CFG_CTKD_ENABLE=0
CFG_LE_LOW_LATENCY_ENABLE=0
BLE_CONNECTION_MAX=3
CFG_ENC_MIC_NUM=1
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
CFG_AAC_ENABLE=1
CFG_LDAC_ENABLE=0
CFG_LHDC_ENABLE=0
BT_DEVICE_NUM=2
# E26Lite: must stay 1 while ANC is on, see PROJECT_FEATURE_CFG comment above
CFG_TOTA_ENABLE=1
IAP2_CFG=""
GFPS_CFG=""
HEARING_CFG=""
CFG_EQ_CUSTOMER=""
ILLEGAL_PARAMS=""

for arg in "$@"; do
    case "$arg" in
        chip=*)
        CHIPID="${arg#*=}"
        ;;
        tgt=*)
        TARGET_LIST="${arg#*=}"
        ;;
        -r)
        RELEASE="release"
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
        gatt_over_er_bdr=*)
        GATT_OVER_BR_EDR="${arg#*=}"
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
        enc=4mic)
        # SPEECH_TX_4MIC_NS=1 also auto-sets SPEECH_CODEC_CAPTURE_CHANNEL_NUM=4,
        # HFP_DISABLE_NREC=1, AEC_OUT_BUF_CHAN_NUM=0, USE_CMSIS_FFT_LEN_1024=1,
        # NN_LIB=1, DSP_LIB=1, LIBM_ALL_IN_RAM=1 (see config/common.mk:2791).
        # The default 4-channel capture map is DIGMIC_CH0|CH1|CH2|CH3|VMIC1, selected
        # by "SPEECH_CODEC_CAPTURE_CHANNEL_NUM == 4" in
        # config/best1702_ibrt/tgt_hardware.c:153-154. On best1702 only 3 analog ADC
        # channels exist, so the 4th mic must be a digital mic - the actual mic wiring
        # is a per-project tgt_hardware.h / tgt_hardware.c board setting.
        ENC_ALGO_SYS="SPEECH_TX_4MIC_NS=1"
        ENC_ALGO_M55C1="SPEECH_TX_4MIC_NS=1"
        CFG_ENC_MIC_NUM=4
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
        micrec=*)
        CFG_MICREC_ENABLE="${arg#*=}"
        ;;
        tota=*)
        CFG_TOTA_ENABLE="${arg#*=}"
        ;;
        iap2=1)
        IAP2_CFG="IOS_IAP2_BLUETOOTH=1 IOS_IAP2_BES_OTA_SUPPORT=1"
        ;;
        gfps=1)
        GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"
        # GFPS is a BLE based service, force BLE on
        CFG_BLE_ENABLE=1
        ;;
        # EQ path: hw = codec DAC IIR (target default), sw = software IIR.
        # Kept as two explicit cases (not "eq=*") so a typo like eq=hs falls into
        # the catch-all below and fails the build instead of being silently dropped.
        eq=hw)
        CFG_EQ_CUSTOMER="hw"
        ;;
        eq=sw)
        CFG_EQ_CUSTOMER="sw"
        ;;
        hearing=1)
        # AUDIO_HEARING_COMPSATN=1 -> target.mk sets HEARING_MOD=HWIIR (default),
        # HEARING_USE_STATIC_RAM=1 and HW_DAC_IIR_EQ_PROCESS=1; apps/Makefile also
        # pulls in apps/hearing_detec/. Override HEARING_MOD to HWFIR or SWIIR here
        # if the project picks another path.
        # NOTE: this does NOT build as-is on this SDK. apps/hearing_detec/hearing_det_stream.c:115
        # defines a local "static int32_t __SSAT(int32_t, uint32_t)" whose name collides with the
        # CMSIS function-like macro __SSAT (platform/cmsis/inc/cmsis_gcc.h:1238), so the definition
        # is macro-expanded into garbage:
        #   error: expected identifier or '(' before '__extension__'
        # Fix the SDK first (rename the local function, or #undef __SSAT before it) before using this.
        HEARING_CFG="AUDIO_HEARING_COMPSATN=1"
        ;;
        *)
        # Do NOT just warn and carry on: a dropped param still produces a
        # "successful" image that silently lacks the feature. Collect them and
        # fail the build below. Typical cause is a missing space between two
        # args, e.g. "iap2=1gfps=1" or "ble_cnt=4ctkd=1".
        ILLEGAL_PARAMS="${ILLEGAL_PARAMS} ${arg}"
        continue
        ;;
    esac

    input_param_check "${arg}"
done

# The "xxx=*" case patterns accept anything, so a missing space silently yields
# a garbage value instead of an unknown-arg hit (ble_cnt=4ctkd=1 leaves
# BLE_CONNECTION_MAX="4ctkd=1" and drops ctkd entirely). Validate the domains of
# the args that carry a default, so both misspellings are caught here.
check_bool() { case "$2" in 0|1) ;; *) ILLEGAL_PARAMS="${ILLEGAL_PARAMS} $1=${2}" ;; esac; }
check_uint() { case "$2" in ''|*[!0-9]*) ILLEGAL_PARAMS="${ILLEGAL_PARAMS} $1=${2}" ;; esac; }

check_bool gatt_over_er_bdr "${GATT_OVER_BR_EDR}"
check_bool ctkd            "${CFG_CTKD_ENABLE}"
check_bool lea             "${CFG_LEA_ENABLE}"
check_bool le_low_latency  "${CFG_LE_LOW_LATENCY_ENABLE}"
check_bool aac             "${CFG_AAC_ENABLE}"
check_bool ldac            "${CFG_LDAC_ENABLE}"
check_bool lhdc            "${CFG_LHDC_ENABLE}"
check_bool tota            "${CFG_TOTA_ENABLE}"
check_bool ota             "${CFG_OTA_ENABLE}"
check_bool compressed_ota  "${CFG_OTA_COMPRESS_ENABLE}"
check_bool single_wire_upgrade "${CFG_SINGLE_WIRE_UPGRADE_ENABLE}"
check_uint ble_cnt         "${BLE_CONNECTION_MAX}"
check_uint multilink       "${BT_DEVICE_NUM}"
check_uint enc             "${CFG_ENC_MIC_NUM}"

if [ -n "${ILLEGAL_PARAMS}" ]; then
    echo ""
    echo "Invalid Parameter(s):"
    for p in ${ILLEGAL_PARAMS}; do
        echo "  - ${p}"
    done
    echo ""
    echo "Hint: a missing space turns two params into one, e.g."
    echo "  ble_cnt=4ctkd=1   -> should be  ble_cnt=4 ctkd=1"
    echo "  iap2=1gfps=1      -> should be  iap2=1 gfps=1"
    echo "Run '${SH_DIRECTORY}/${SH_SELF_NAME}' with no arguments to see the usage."
    exit 1
fi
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

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

if [ ! -z $RELEASE ] || [ ! -z $CFG_CLEAN ];then
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    rm -rf $LIB_DIR
    rm out -rf
fi

if [[ ${CFG_OTA_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_SIZE=0x20000 OTA_BOOT_INFO_OFFSET=0x20000"
BTH_OTA_CFG="BES_OTA=1 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000 COMBO_CUSBIN_IN_FLASH=0 OTA_OVER_TOTA_ENABLED=0 OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE}"

if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=1
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=0"
else
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=1"
fi

if [[ ${CFG_SINGLE_WIRE_UPGRADE_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=2
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PMU=1"
BTH_OTA_CFG="${BTH_OTA_CFG} SINGLE_WIRE_UART_PMU=1"
fi

OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"
fi

if [ "${CFG_BLE_ENABLE}" == 1 ] || [ ${CFG_LEA_ENABLE} == 1 ] || [ ${CFG_CTKD_ENABLE} == 1 ] || [ ${CFG_LE_LOW_LATENCY_ENABLE} == 1 ]; then
CFG_BLE="BLE=1 BLE_CONNECTION_MAX=${BLE_CONNECTION_MAX}"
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

# ENC
if [ ! -z $ENC_ALGO_SYS ];then
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi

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

# Capsensor
if [ "$CFG_CAPSENSOR_ENABLE" == 1 ];then
CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=1 CAPSENSOR_TOUCH=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

if [ "$CFG_MICREC_ENABLE" == 1 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1 SINGLE_DEVICE_REC=1"
elif [ "$CFG_MICREC_ENABLE" == 2 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1 SINGLE_DEVICE_REC=0"
fi

CFG_TOTA="TOTA_v2=${CFG_TOTA_ENABLE}"

# EQ path selection, same shape as the CFG_DRC block in build_1605_cmd_04.sh:333.
# The target default is HW_DAC_IIR_EQ_PROCESS=1 + SW_IIR_EQ_PROCESS=0
# (config/best1702_ibrt/target.mk:110-120), so passing no eq= at all leaves the
# hardware codec DAC IIR path untouched - zero change to the current image.
# eq=hw spells that default out, eq=sw moves the EQ onto the software IIR.
#
# HW_DAC_DRC / HW_DAC_IIR_LIMITER belong to the hardware DAC path only, so they are
# listed on the hw branch and stay 0 on purpose - these are stages the customer can
# turn on later, shown here so the option is not implicit. HW_DAC_IIR_LIMITER=1 must
# not be raised without HW_DAC_IIR_EQ_PROCESS=1: the limiter sits inside the hardware
# DAC IIR block and services/audio_process/Makefile:127 rejects the combination.
# The sw branch carries no DAC DRC/limiter at all - the software path uses the
# separate software stages AUDIO_DRC / AUDIO_LIMITER instead (build_1702_cmd_01.sh:245).
#
# What eq=sw changes beyond the EQ itself:
# - the software preset table is audio_eq_sw_iir_cfg with .num=5
#   (config/best1702_ibrt/audio_cfg.c:46), i.e. 5 bands, while the hardware table
#   audio_eq_hw_dac_iir_cfg is 8 bands. An 8-band curve cannot go through the sw
#   path until that table and the APP protocol are extended.
# - SW_IIR_EQ_PROCESS=1 also forces A2DP_EQ_24BIT=1 (config/common.mk:699-701), so
#   the A2DP chain switches to the 24bit EQ path as a side effect.
if [ "${CFG_EQ_CUSTOMER}" == "hw" ];then
CFG_EQ="HW_DAC_IIR_EQ_PROCESS=1 SW_IIR_EQ_PROCESS=0 HW_DAC_DRC=0 HW_DAC_IIR_LIMITER=0"
elif [ "${CFG_EQ_CUSTOMER}" == "sw" ];then
CFG_EQ="HW_DAC_IIR_EQ_PROCESS=0 SW_IIR_EQ_PROCESS=1"
fi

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
fi

MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"
MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS1=1"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"

CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty CODEC_LOW_POWER_DAC=1"

# CP2_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty CODEC_LOW_POWER_DAC=1"

BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP CODEC_LOW_POWER_DAC=1"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

BTH_ANC_CFG="ANC_APP=1"

BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

U55_CFG="U55_TEST=1 U55_FRAMEWORK_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

# AUDIO_DYNAMIC_EQ=1 turns on the dynamic EQ stage in services/audio_process
# (Makefile maps it to -D__AUDIO_DYNAMIC_EQ__). Its band table is
# audio_dynamic_eq_cfg in config/best1702_ibrt/audio_cfg.c, which has eq_num=6
# (100/500/2000/4000/6000/8000 Hz, one DRC per band). MAX_DYEQ_NUM is 6 in
# multimedia/algorithms/inc/audio/process/dynamic_eq/include/dynamic_eq.h, so 6 is
# the upper bound of this block, not an arbitrary choice. Without this macro the
# audio process chain never creates/processes the dynamic EQ, i.e. the 6-band table
# is compiled but unused.
AUDIO_EQ_CFG="AUDIO_DYNAMIC_EQ=1"

BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 ANC_ASSIST_ENABLED=1 \
NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x1F000 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG} ${CFG_CAPSENSOR} BT_DEVICE_NUM=${BT_DEVICE_NUM} ${CFG_MIC_REC} ${CFG_TOTA} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT} \
GATT_OVER_BR_EDR=${GATT_OVER_BR_EDR} ${GFPS_CFG} ${IAP2_CFG} ${HEARING_CFG} ${AUDIO_EQ_CFG} ${CFG_EQ}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${GEN_LIB} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=DSP"

# GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

USB_CFG="USB_AUDIO_16K=1 USB_AUDIO_16BIT=0 USB_AUDIO_32BIT=0 USB_AUDIO_24BIT=1 AUDIO_PLAYBACK_24BIT=1  USB_AUDIO_DYN_CFG=0 USB_AUDIO_48K=1 USB_AUDIO_96K=0 BT_USB_AUDIO_DUAL_MODE=1 USB_AUDIO_PLAY_CHAN=2 \
BTUSB_DUAL_MODE_SUPPORT=1 USB_HID_COMMAND_ENABLE=1 USB_HID_ZOOM_TEST=0 "
# wsd
# WSD_CFG="ANC_ASSIST_ENABLED=1 VOICE_ASSIST_ANC=BTH VOICE_ASSIST_STERO_WSD_ENABLED=1"
#i2c debug
# I2C_DEBUG_CFG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20 MCU_I2C_SLAVE=1"
#repo info
if [[ $RELEASE == "rel_make" ]];
then
REPO_CFG="NO_REPO_INFO=1"
fi

function cp_decode_customer()
{
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC=1 APP_RPC_BTH_M55_EN=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM $ENC_ALGO_M55C1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM $ENC_ALGO_M55C1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${CFG_A2DP_PROTOCOL} \
M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}\
${LIB_DIR_CFG} ${GEN_LIB} \
${CFG_LEA_CP}"
# cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 ${CP1_DEFAULT_CFG} NOSTD=0 NOAPP=0 USE_MEM_CFG=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} -j8"

CP2_CUSTOMER_CFG="${CP2_PSAP_SW_CFG}"
cp_subsys2_build="T=cp_subsys2 CHIP=$CHIPID NOSTD=0 NO_OVERLAY=1 -j8 \
${CP2_CUSTOMER_CFG} \
${CP1_DEFAULT_CFG} M55C3_MAIN_RAM_USE_SYS_RAM=1 CHIP_SUBSYS_M55C3=1 CP_SUBSYS2_TRC_TO_MCU=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}"

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_CUSTOMER_CFG} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GEMINI_CFG} \
${GFPS_CFG} \
${BTH_DEFAULT_CFG} -j8 \
${CFG_I2C_DEBUG} \
${CFG_LST} \
${BTH_BLE_PRF_CFG} \
${CFG_CLEAN} \
${CFG_ALLCLEAN} \
${IBRT_RELAY_CFG} \
${BT_TPORTS_CFG} \
${CFG_BLE} ${CFG_ENC} SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM ${CFG_KWS}"

if [[ $STEREO_OPEN == "stereo_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT}"
# fir anc on c2
FREEMAN_ENABLED_STERO=1
ANC_ASSIST_SUPPORT_FOUR_REF=1
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT}"
fi

if [[ $INCLUDE_FINDMY == "findmy" ]];
then
FINDMY_FEATURE="FINDMY_ENABLE=1"
bth_build_cmd="${bth_build_cmd} ${FINDMY_FEATURE}"
fi

if [[ $ANC_OPEN == "anc_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} ${BTH_ANC_ASSIST_CFG} VOICE_ASSIST_ANC=M55 "
fi

if [[ $ANC_OPEN == "anc_fir_open" ]];
then
ANC_ASSIST_SAMPLE_RATE_MAX=32000
CHIP_CFG="CHIP_SUBSYS_M55C2=1"
MCPP_SUBSYS_CFG="CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
# NOTE: CP1_AS_SUBSYS=1 is intentionally NOT passed here. It makes platform/drivers/Makefile
# pull in cp_subsys1/ and demand out/cp_subsys1/cp_subsys1.bin, while a cp_subsys1 image
# with the FIR/LMS algorithms does not fit into its 256KB RAM region (604KB needed).
# ANC (incl. FIR adaptive) runs on BTH in this project, same as build_1702_cmd_13.sh.
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 \
                CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
cp_subsys1_build="T=cp_subsys1 CHIP=best1702 NOAPP=0 NOSTD=0  \
    $CHIP_CFG M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 \
    $MCPP_SUBSYS_CFG \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=$ANC_ASSIST_SAMPLE_RATE_MAX \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=BTH\
    $CHIP_CFG \
    ${CP1_DEFAULT_CFG} \
    ${MCPP_SUBSYS_CFG} \
    ${LIB_DIR_CFG} ${GEN_LIB}"
#bth
BTH_FIR_ANC_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 DEFAULT_USE_DIGMIC=1 \
    $MCPP_BTH_CFG \
    AUDIO_DEBUG_CMD=1 \
    M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1 \
    AUDIO_ANC_TT_HW=1 VOICE_ASSIST_ANC=BTH \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=$ANC_ASSIST_SAMPLE_RATE_MAX \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    AUDIO_DEBUG=0 AUDIO_DEBUG_CMD=1 TRACE_BAUD_RATE=1152000 \
    TRACE_BUF_SIZE=50*1024 AUDIO_BUFFER_SIZE=150*124"
fi

if [[ "${U55_OPEN}" == "u55_open" ]];
then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ "${U55_OPEN}" == "u55_subsys_open" ]];
then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${bth_build_cmd} \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_CUSTOMER_CFG} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GFPS_CFG} \
${CFG_A2DP_PROTOCOL} \
${USB_CFG} \
${BTH_FIR_ANC_CFG} \
${WSD_CFG} \
${PMU_CFG} \
${REPO_CFG} \
M55C1_AS_MAIN_MCU=1 CHIP_SUBSYS_M55C1=1 CHIP_DMA_CFG_IDX=1 CP_SUBSYS1_TRC_TO_MCU=1 -j8 \
${CFG_I2C_DEBUG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${I2C_DEBUG_CFG} ${LIB_DIR_CFG} ${GEN_LIB}"
}

function main_core_decode_customer()
{
cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 SPEECH_LIB=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM $ENC_ALGO_M55C1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${CP_PSAP_SW_CFG} \
${LIB_DIR_CFG} ${GEN_LIB}"

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_LEA_ENABLE_CFG} \
${BTH_CUSTOMER_CFG} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GEMINI_CFG} \
${GFPS_CFG} \
${BTH_DEFAULT_CFG} \
${CFG_I2C_DEBUG} \
${CFG_LST} \
${BTH_BLE_PRF_CFG} \
${CFG_CLEAN} \
${CFG_ALLCLEAN} \
${IBRT_RELAY_CFG} \
${BT_TPORTS_CFG} \
${CFG_BLE} ${CFG_ENC} SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM ${CFG_KWS}"

if [[ $INCLUDE_FINDMY == "findmy" ]];
then
FINDMY_FEATURE="FINDMY_ENABLE=1"
bth_build_cmd="${bth_build_cmd} ${FINDMY_FEATURE}"
fi

if [[ $STEREO_OPEN == "stereo_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT}"
FREEMAN_ENABLED_STERO=1
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT}"
fi

if [[ $ANC_OPEN == "anc_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} ${BTH_ANC_ASSIST_CFG} VOICE_ASSIST_ANC=M55 "
fi

if [[ $ANC_OPEN == "anc_fir_open" ]];
then
ANC_ASSIST_SUPPORT_FOUR_REF=1
ANC_ASSIST_SAMPLE_RATE_MAX=32000
CHIP_CFG="CHIP_SUBSYS_M55C2=1"
MCPP_SUBSYS_CFG="CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
# NOTE: CP1_AS_SUBSYS=1 is intentionally NOT passed here. It makes platform/drivers/Makefile
# pull in cp_subsys1/ and demand out/cp_subsys1/cp_subsys1.bin, while a cp_subsys1 image
# with the FIR/LMS algorithms does not fit into its 256KB RAM region (604KB needed).
# ANC (incl. FIR adaptive) runs on BTH in this project, same as build_1702_cmd_13.sh.
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 \
                CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
cp_subsys1_build="T=cp_subsys1 CHIP=best1702 NOAPP=0 NOSTD=0  \
    $CHIP_CFG M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 \
    $MCPP_SUBSYS_CFG \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=$ANC_ASSIST_SAMPLE_RATE_MAX \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=BTH\
    ${LIB_DIR_CFG} ${GEN_LIB}"
#bth
BTH_FIR_ANC_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 DEFAULT_USE_DIGMIC=1 \
    $MCPP_BTH_CFG \
    AUDIO_DEBUG_CMD=1 \
    M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1 \
    AUDIO_ANC_TT_HW=1 VOICE_ASSIST_ANC=BTH \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=$ANC_ASSIST_SAMPLE_RATE_MAX \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    AUDIO_DEBUG=0 AUDIO_DEBUG_CMD=1 TRACE_BAUD_RATE=1152000 \
    TRACE_BUF_SIZE=50*1024 AUDIO_BUFFER_SIZE=150*124"
fi

if [[ "${U55_OPEN}" == "u55_open" ]];
then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ "${U55_OPEN}" == "u55_subsys_open" ]];
then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi

bth_build_cmd="${bth_build_cmd} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GFPS_CFG} \
${CFG_A2DP_PROTOCOL} \
${BTH_FIR_ANC_CFG} \
${PMU_CFG} \
${REPO_CFG} \
M55C1_AS_MAIN_MCU=1 CHIP_SUBSYS_M55C1=1 CHIP_DMA_CFG_IDX=1 CP_SUBSYS1_TRC_TO_MCU=1 -j8 \
${CFG_I2C_DEBUG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${I2C_DEBUG_CFG} ${LIB_DIR_CFG} ${GEN_LIB}"
}

if [ ! -z "$AUTO_TEST" ]; then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]];
then
cp_decode_customer;
elif [[ $TARGET_CUSTOMER == "main_core_decoder" ]];
then
main_core_decode_customer;
fi

make $bootloader_build
make $cp_subsys_build
# cp_subsys1 (M55C2) only fits a plain subsys image; FIR ANC runs on BTH (see cmd_13)
# make $cp_subsys1_build
# make $cp_subsys2_build
make $bth_build_cmd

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

# echo "cp_subsys1_build: "
# echo "make $cp_subsys1_build"
# echo ""

# echo "cp_subsys2_build: "
# echo "make $cp_subsys2_build"
# echo ""

echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

################################### end of build  start ###################################

if [ ! -z "${RELEASE}" ] && [ "${CHIPID}" == "best1702" ]; then
TARGET_LIST="best1702_ibrt"
fi

if [ "${CFG_OTA_COMPRESS_ENABLE}" == 1 ] && [ -z "${RELEASE}" ]; then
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
if [[ "${RELEASE}" == "release" ]];
then
# current build script file only
EXPORT_FILE_DIR="$EXPORT_FILE_DIR
`cat <<-EOF
tools/cust/${SH_SELF_NAME}
EOF
`
"

. `dirname $0`/../release/relsw_ibrt_common
fi
################################### end of release script ###################################
