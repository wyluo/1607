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

PROJECT_BUILD_PARAMETERS="chip=best1605 tgt=best1605_ibrt bthmain=1 decoder=cp_decode lea=1 bis=1 mcpp_enable=1 compressed_ota=1 single_wire_upgrade=1 aac=1 enc=1mic"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1605 tgt=best1605_ibrt bthmain=1 decoder=cp_decode lea=1 bis=1 mcpp_enable=1 compressed_ota=1 single_wire_upgrade=1 aac=1 enc=1mic -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1605 tgt=best1605_ibrt bthmain=1 decoder=cp_decode lea=1 bis=1 mcpp_enable=1 compressed_ota=1 single_wire_upgrade=1 aac=1 enc=1mic"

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
    printf_align "decoder=xxx",                 "build with decoder=[ ]"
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
        anc=1)
        ANC_APP="ANC_APP=1"
        ;;
        anc_assist_enable=1)
        ANC_ASSIST_ENABLED="ANC_ASSIST_ENABLED=1"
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
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1 BT_TPORTS_IOMUX_INDEX=60"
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
        micrec=*)
        CFG_MICREC_ENABLE="${arg#*=}"
        ;;
        tota=*)
        CFG_TOTA_ENABLE="${arg#*=}"
        ;;
        fir_lms=*)
        FIR_LMS_ENABLE="${arg#*=}"
        ;;
        spp_trace=1)
        SPP_TRACE_CFG="SPP_TRACE=1 TRACE_BUF_SIZE=16*1024"
        ;;
        hifi_algo=*)
        HIFI_ALGO_ENABLE="${arg#*=}"
        ;;
        vpu_wsd_standalone=HIFI)
        BTH_VPU_WSD_STANDALONE="VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED=1 VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI ANC_ASSIST_VPU=MIC"
        HIFI_VPU_WSD_STANDALONE="ANC_ASSIST_VPU=MIC VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI NOAPP=0 VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED=1"
        HIFI_DSP_CFG="DSP_HIFI4=1 DSP_COMBINE_BIN=1 BTH_AS_MAIN_MCU=1 DSP_HIFI4_TRC_TO_MCU=1 VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI"
        ;;
        all_tcm_on=*)
        ALL_TCM_ON_XX="${arg#*=}"
        ;;
        u55=1)
        U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 ETHOSU_PLATFORM_TEST=1 TFLITE_IF_TEST=1 TFLITE_IF_TEST_MODEL=ethos-u55-256/model_10k NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
        ;;
        bthmain=1)
        BTH_AS_MAIN_MCU=1
        CHIP_SUBSYS=BTH
        M55_SYS_CFG="NOSTD=0 DSP_M55_TRC_TO_MCU=1 BTH_AS_MAIN_MCU=1"
        BTH_SYS_CFG="DSP_M55_TRC_TO_MCU=1  BTH_AS_MAIN_MCU=1 BTH_USE_SYS_PERIPH=1 HOST_GEN_ECDH_KEY=1 BT_RF_PREFER=2M OS_TASKCNT=27"
        ;;
        gg_feat=1)
        GG_FEAT=1
        ;;
        gemeni=1)
        GG_FEAT=1
        GEMENI_FEAT=1
        ;;
        mcpp_enable=1)
        MCPP_ENABLE=1
        ;;
        psap=1)
        PSAP_SW_APP=1
        ;;
        speech_tuning=1)
        SPEECH_TUNING_CFG="SPEECH_TUNING=1 AUDIO_SECTION_ENABLE=1"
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
        drc=*)
        CFG_DRC_CUSTOMER="${arg#*=}"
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
    echo "m55_decode or cp_decode "
    exit
}

echo "INPUT: $@"
echo "UPPER: $INPUT_CMD"

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

# parallel jobs for all make stages (all cores by default; cap via env if needed, e.g. BUILD_JOBS=16 ./this.sh ...)
BUILD_JOBS=${BUILD_JOBS:-$(nproc)}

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
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000"
BTH_OTA_CFG="BES_OTA=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 COMBO_CUSBIN_IN_FLASH=0 OTA_OVER_TOTA_ENABLED=0 OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE}"

if [[ "${CFG_OTA_COMPRESS_ENABLE}" == 1 ]]; then
SINGLE_WIRE_UART_PORT=1
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=0"
else
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=1"
fi

if [[ "${CFG_SINGLE_WIRE_UPGRADE_ENABLE}" == 1 ]]; then
SINGLE_WIRE_UART_PORT=2
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PMU=1"
BTH_OTA_CFG="${BTH_OTA_CFG} SINGLE_WIRE_UART_PMU=1"
fi

OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"
fi

if [ "${CFG_BLE_ENABLE}" == 1 ] || [ "${CFG_LEA_ENABLE}" == 1 ] || [ "${CFG_CTKD_ENABLE}" == 1 ] || [ "${CFG_LE_LOW_LATENCY_ENABLE}" == 1 ]; then
CFG_BLE="BLE=1 BLE_CONNECTION_MAX=${BLE_CONNECTION_MAX}"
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


if [ ! -z "$ALL_TCM_ON_XX" ];then
M55_SYS_CFG="${M55_SYS_CFG} ${ALL_TCM_ON_XX}=1 "
BTH_SYS_CFG="${BTH_SYS_CFG} ${ALL_TCM_ON_XX}=1 "
fi

BTH_CUSTOMER_CFG="BT_DIP_SUPPORT=1 AUDIO_BUFFER_SIZE=120*1024 \
                POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
                IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
                APP_UI_TEST_MODE_ENABLE=1 \
                TRACE_BUF_SIZE=20*1024 ${BTH_OTA_CFG}"

if [ "$TARGET_CUSTOMER" == "cp_decode" ];then
    BTH_DECODE_CP_DECODER_CFG="A2DP_CP_ACCEL=1 CHIP_HAS_CP=1 AOB_CODEC_CP=1 CP_FLASH_ACCESS=1 FAST_RAM_RUN_LC3_CODEC=1 "
    BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} AUDIO_BUFFER_SIZE=120*1024 FAST_XRAM_SECTION_SIZE=0x1A000 A2DP_SBC_PLC_ENABLED=1 A2DP_AAC_PLC_ENABLED=1 A2DP_LDAC_PLC_ENABLED=1 "
fi

if [ "$TARGET_CUSTOMER" == "m55_decode" ];then
    M55_DECODE_M55_DECODER_CFG="DSP_M55=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
    A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 "

    BTH_DECODE_M55_DECODER_CFG="DSP_M55=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
    A2DP_CP_ACCEL=0 SCO_CP_ACCEL=0 CHIP_HAS_CP=0 A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 "

    BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} FAST_XRAM_SECTION_SIZE=0x12000"

fi

if [ ! -z "$PSAP_SW_APP" ];then
M55_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"
BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=M55"
fi

if [ ! -z "$MCPP_ENABLE" ];then
M55_ALGO_MCPP="AUDIO_DSP_ACCEL_USE_M55=1 SPEECH_ALGO_DSP=thirdparty "
## m55 ##
BTH_ALGO_MCPP="DSP_M55=1 AUDIO_DSP_ACCEL=M55 SPEECH_ALGO_DSP=M55 "

    if [ ! -z "$HIFI_ALGO_ENABLE" ];then
    ## hifi ## pls note need M55_ALL_TCM_TEST=0(bth/m55 sides)
    BTH_ALGO_MCPP="AUDIO_DSP_ACCEL=HIFI SPEECH_ALGO_DSP=HIFI DSP_HIFI4=1 APP_RPC_ENABLE=1 APP_RPC_BTH_DSP_EN=1 "
    fi
fi

if [ ! -z "$GG_FEAT" ];then
BTH_GOOGLE_FEATURE_CFG="BLE=1 GFPS_ENABLE=1 SASS_ENABLE=1 SPOT_ENABLE=1 HOST_GEN_ECDH_KEY=1 BLE_BATT=1 APP_BLE_DEMO_APP_ENABLED=0 \
IS_CTKD_OVER_BR_EDR_ENABLED=0 "
fi

if [ ! -z "$GEMENI_FEAT" ];then
BTH_GOOGLE_FEATURE_CFG="${BTH_GOOGLE_FEATURE_CFG} BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 MODEL_FILE_EMBEDED=1 "
    if [ "$TARGET_CUSTOMER" == "cp_decode" ];then
    BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} FAST_XRAM_SECTION_SIZE=0x19000 "
    BTH_DECODE_CP_DECODER_CFG="${BTH_DECODE_CP_DECODER_CFG} GSOUND_HOTWORD_EXTERNAL_M55=0 GSOUND_USE_X_MODEL=0 "

    elif [ "$TARGET_CUSTOMER" == "m55_decode" ];then
    M55_DECODE_M55_DECODER_CFG="${M55_DECODE_M55_DECODER_CFG} GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_EXTERNAL_M55=1 GSOUND_USE_X_MODEL=0 "
    BTH_DECODE_M55_DECODER_CFG="${BTH_DECODE_M55_DECODER_CFG} GSOUND_HOTWORD_EXTERNAL_M55=1 GSOUND_USE_X_MODEL=0 "
    fi
fi

if [ ! -z "$FIR_LMS_ENABLE" ];then
ANC_ASSIST_SUPPORT_FOUR_REF=0

M55_SPEECH_LIB_CFG="T=noapp_test CHIP=${CHIPID} RTOS=0 COMPILE_ONLY=1 DSP_LIB=1 SPEECH_LIB=1 multimedia/algorithms/src/speech/src TOOLCHAIN=armclang ALLOW_WARNING=1 ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF AUDIO_ANC_FIR_HW=1 SPEECH_ARMCC_LIB=1 VOICE_ASSIST_FIR_LMS_ENABLED=1"

FIR_LMS_BTH_ANC_CFG="VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=M55 ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF"

FIR_LMS_M55_ANC_CFG="VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=M55 SPEECH_ARMCC_LIB=1 CMSIS_M55_LIB=1 DSP_LIB=0 FIR_LMS_AEC_ENABLED=1 ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF"
fi

if [ ! -z "$HIFI_ALGO_ENABLE" ];then
    hifi_build_cmd="T=best1605_dsp RMT_TRACE=1 M55C1_AS_MAIN_MCU=1 CHIP_SUBSYS_M55C1=1 CHIP_DMA_CFG_IDX=1 ${HIFI_VPU_WSD_STANDALONE} MM_ENABLED=1 MM_PLATFORM=hifi4 SPEECH_ALGO=1 SPEECH_LIB=1"
fi

bootloader_build_cmd="T=prod_test/ota_copy DEBUG=1 CHIP=${CHIPID} ${OTA_COPY_OFFSET_CFG}"

if [ "$TARGET_CUSTOMER" == "cp_decode" ];then
LOW_PWR_CFG="CHIP_HAS_CP=1 A2DP_CP_ACCEL=1 AFH_ASSESS=0"
fi

BUILD_MAIN_CMD_CFG="${LOW_PWR_CFG} ${BTH_DECODE_CP_DECODER_CFG} ${BTH_DECODE_M55_DECODER_CFG} ${BTH_ALGO_MCPP} ${CFG_BLE} \
                    ${CAPSENSOR_ENABLE} ${ANC_APP} ${ANC_ASSIST_ENABLED} ${AUDIO_ANC_TT_HW} ${FIR_LMS_BTH_ANC_CFG} ${BTH_PSAP_SW_CFG}"

speech_lib_build_cmd="${M55_SPEECH_LIB_CFG}"

m55_build_cmd="T=dsp_m55 CHIP=${CHIPID} ${M55_SYS_CFG} ${M55_DECODE_M55_DECODER_CFG} ${CFG_A2DP_PROTOCOL} \
${M55_ALGO_MCPP} ${FIR_LMS_M55_ANC_CFG} ${M55_PSAP_SW_CFG} ${U55_CFG} RMT_TRC_IN_MSG_CHAN=1"

bth_build_cmd="T=${TARGET_LIST} CHIP=${CHIPID} ${BTH_SYS_CFG} ${BTH_CUSTOMER_CFG} ${CFG_A2DP_PROTOCOL} ${BTH_GOOGLE_FEATURE_CFG} ${SPP_TRACE_CFG} ${SPEECH_TUNING_CFG} \
              ${BUILD_MAIN_CMD_CFG} ${BT_TPORTS_CFG} ${BTH_VPU_WSD_STANDALONE} ${HIFI_DSP_CFG} ${CFG_ENC} ${CFG_DRC}"

if [ -n "$CFG_CLEAN" ]; then
bootloader_build_cmd="$bootloader_build_cmd ${CFG_CLEAN}"
fi
if [ -n "$CFG_ALLCLEAN" ]; then
bootloader_build_cmd="$bootloader_build_cmd ${CFG_ALLCLEAN}"
fi
if [ -n "$CFG_LST" ]; then
bootloader_build_cmd="$bootloader_build_cmd ${CFG_LST}"
fi
if [ -n "$GEN_LIB" ]; then
bootloader_build_cmd="$bootloader_build_cmd ${GEN_LIB}"
fi
if [ ! -z "$LIB_DIR_CFG" ]; then
bootloader_build_cmd="$bootloader_build_cmd ${LIB_DIR_CFG}"
fi
bootloader_build_cmd="$bootloader_build_cmd -j${BUILD_JOBS}"

if [ -n "$CFG_CLEAN" ]; then
speech_lib_build_cmd="$speech_lib_build_cmd ${CFG_CLEAN}"
fi
if [ -n "$CFG_ALLCLEAN" ]; then
speech_lib_build_cmd="$speech_lib_build_cmd ${CFG_ALLCLEAN}"
fi
if [ -n "$CFG_LST" ]; then
speech_lib_build_cmd="$speech_lib_build_cmd ${CFG_LST}"
fi
if [ -n "$GEN_LIB" ]; then
speech_lib_build_cmd="$speech_lib_build_cmd ${GEN_LIB}"
fi
if [ ! -z "$LIB_DIR_CFG" ]; then
speech_lib_build_cmd="$speech_lib_build_cmd ${LIB_DIR_CFG}"
fi
speech_lib_build_cmd="$speech_lib_build_cmd -j${BUILD_JOBS}"

if [ -n "$CFG_CLEAN" ]; then
m55_build_cmd="$m55_build_cmd ${CFG_CLEAN}"
fi
if [ -n "$CFG_ALLCLEAN" ]; then
m55_build_cmd="$m55_build_cmd ${CFG_ALLCLEAN}"
fi
if [ -n "$CFG_LST" ]; then
m55_build_cmd="$m55_build_cmd ${CFG_LST}"
fi
if [ -n "$GEN_LIB" ]; then
m55_build_cmd="$m55_build_cmd ${GEN_LIB}"
fi
if [ ! -z "$LIB_DIR_CFG" ]; then
m55_build_cmd="$m55_build_cmd ${LIB_DIR_CFG}"
fi
m55_build_cmd="$m55_build_cmd -j${BUILD_JOBS}"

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

source "$(dirname "$0")/lib_check.sh"
if [ ! -z $HIFI_ALGO_ENABLE ];then
bes_lib_check "hifi_build_cmd" "${hifi_build_cmd}"
fi
bes_lib_check "bootloader_build_cmd" "${bootloader_build_cmd}"
bes_lib_check "speech_lib_build_cmd" "${speech_lib_build_cmd}"
bes_lib_check "m55_build_cmd" "${m55_build_cmd}"
bes_lib_check "bth_build_cmd" "${bth_build_cmd}"
bes_lib_check_finish

if [ ! -z "$HIFI_ALGO_ENABLE" ];then
    cd hifi/
    make $hifi_build_cmd
    cd ../
    mkdir -p out/hifi4/
    cp hifi/out/best1605_dsp/best1605_dsp.bin out/hifi4/hifi4.bin
fi

make $bootloader_build_cmd
make $speech_lib_build_cmd
make $m55_build_cmd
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

echo "---------------------------------"
if [ ! -z $HIFI_ALGO_ENABLE ];then
echo "hifi_build_cmd:"
echo "make ${hifi_build_cmd}"
fi
echo "bootloader_build_cmd:"
echo "make ${bootloader_build_cmd}"
echo ""
echo "speech_lib_build_cmd:"
echo "make ${speech_lib_build_cmd}"
echo ""
echo "m55_build_cmd:"
echo "make ${m55_build_cmd}"
echo ""
echo "bth_build_cmd:"
echo "make ${bth_build_cmd}"
echo "---------------------------------"
