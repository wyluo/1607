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
PROJECT_LIB_ALIAS_NAME="1607_02" # Specify your library alias here. If none is provided, it will be extracted from the current shell file.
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

##############################################################################################################################################
##################################### build   ################################################################################################
#
# ./tools/cust/build_1607_cmd_base.sh chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic anc=anc_open u55=u55_open lea=1
#
##################################### release ################################################################################################
#
# ./tools/cust/build_1607_cmd_base.sh chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic anc=anc_open u55=u55_open lea=1 -r
#
##############################################################################################################################################
PROJECT_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic anc=anc_open u55=u55_open lea=1"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic anc=anc_open u55=u55_open lea=1 -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic anc=anc_open u55=u55_open lea=1"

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
CFG_LDAC_ENABLE=1
CFG_LHDC_ENABLE=0
BT_DEVICE_NUM=3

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
        m55c2=1)
        CFG_M55C2_ENABLE=1
        ;;
        sw_psap=1)
        CFG_SW_PSAP=1
        ;;
        m55_dec=1)
        CFG_M55_DEC=1
        ;;
        sign=1)
        CFG_SECURE_BOOT=1
        ;;
        fir=1)
        CFG_FIR_LMS=1
        ;;
        fir_debug=1)
        CFG_FIR_DEBUG=1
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

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"
MEMMAP_SEL="MEMMAP_CMD_02=1"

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
OTA_COPY_OFFSET_CFG="OTA_BOOT_SIZE=0x20000 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
BTH_OTA_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1" #OTA_OVER_TOTA_ENABLED=1 

if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=1
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 FLASH_REMAP=0 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=0"
else
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=1"
fi

if [[ ${CFG_SINGLE_WIRE_UPGRADE_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=3
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PMU=1"
BTH_OTA_CFG="${BTH_OTA_CFG} SINGLE_WIRE_UART_PMU=1"
fi

BTH_OTA_CFG="${BTH_OTA_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE}"
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT} "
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

# ENC
if [ ! -z $ENC_ALGO_SYS ];then
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi

CFG_A2DP_PROTOCOL="A2DP_SCALABLE_ON=0 A2DP_LC3_ON=0"
if [ "${CFG_AAC_ENABLE}" = 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_AAC_ON=1"
fi

if [ "${CFG_LHDC_ENABLE}" = 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_LHDC_ON=1 A2DP_LHDC_V3=1 A2DP_LHDCV5_ON=1"
fi

if [ "${CFG_LDAC_ENABLE}" = 1 ];then
CFG_A2DP_PROTOCOL="${CFG_A2DP_PROTOCOL} A2DP_LDAC_ON=1"
fi

# Capsensor
if [ "$CFG_CAPSENSOR_ENABLE" = 1 ];then
CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=1 CAPSENSOR_TOUCH=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

if [ "${CFG_SW_PSAP}" = 1 ];then
    CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"
    
    BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP"
fi

if [ "${CFG_SECURE_BOOT}" = 1 ];then
    CFG_SECURITY_OTPS_OTA_COPY="SECURE_BOOT=1 USER_SECURE_BOOT=1 FLASH_SECURITY_REGISTER=1 COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1 PMU_INIT=1"
    CFG_SECURITY_OTPS_APP_BIN="SECURE_BOOT=1 USER_SECURE_BOOT=0 COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1"
fi



#MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"
#MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS1=1"
if [ "${CFG_M55_DEC}" == 1 ]; then
#MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"
MCPP_BTH_CFG="MCX_ENABLE=1 MCX_TARGET_NODE=M55 MCX_M55_CP_SUBSYS=1 "
fi



BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

BTH_ANC_CFG="ANC_APP=1"

BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

U55_CFG="U55_TEST=1 U55_FRAMEWORK_TEST=1 U55_SRAM_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC ETHOSU_TEST_MODEL=ethos-u55-128/conv_1_4_256k"

U55_CFG_APSRAM="U55_TEST=1 U55_FRAMEWORK_TEST=1 U55_APSRAM_TEST=1 MEM_USE_BBPLL=1 APSRAM_ENABLE=1 APSRAM_SPEED=400 NN_DATA_RAM_LOC=PSRAM_DATA_LOC NN_MODEL_RAM_LOC=PSRAM_DATA_LOC ETHOSU_TEST_MODEL=ethos-u55-128/conv_1_4_256k"

BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
BT_VPA_CFG_TYPE=1 \
AUDIO_ADC_DC_AUTO_CALIB=1 ADC_DC_CALIB_USE_FIXED_DC=1 \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG} ${CFG_SECURITY_OTPS_APP_BIN} ${CFG_CAPSENSOR}" 

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 APP_DSP_M55=1 CROSS_CORE_CP_SUBSYS=1"

if [ "${CFG_M55C2_ENABLE}" = 1 ]; then
BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"
fi

bootloader_build="T=prod_test/ota_copy  DEBUG=1 USE_MEM_CFG=1 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${GEN_LIB} ${LIB_DIR_CFG} ${MEMMAP_SEL} ${CFG_SECURITY_OTPS_OTA_COPY} -j8"

# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=MAIN"

GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

function cp_decode_customer()
{

if [ "${CFG_FIR_LMS}" == 1 ]; then
speech_lib_build="T=noapp_test CHIP=best1607 RTOS=0 COMPILE_ONLY=1 GEN_LIB=1 DSP_LIB=1 SPEECH_LIB=1 multimedia/algorithms/src/speech/src TOOLCHAIN=armclang -j8 \
AUDIO_ANC_FIR_HW=1 SPEECH_ARMCC_LIB=1 VOICE_ASSIST_FIR_LMS_ENABLED=1 ${LIB_DIR_CFG} ${MEMMAP_SEL}"
fi

if [ "${CFG_M55_DEC}" == 1 ]; then
    CP_DECODE_DECODER_CFG=" \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC=1 APP_RPC_BTH_M55_EN=1 $CFG_A2DP_PROTOCOL" #GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1

    BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1" 
#GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1
fi



CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 CHIP_SUBSYS_M55C1=1 \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
SPEECH_LIB=1 ${CFG_CLEAN} ${CFG_ALLCLEAN} ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} ${MEMMAP_SEL} -j8"

if [ "${CFG_M55C2_ENABLE}" == 1 ]; then
cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 NOSTD=0 NOAPP=0 USE_MEM_CFG=1 ${CFG_CLEAN} ${CFG_ALLCLEAN} ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} ${MEMMAP_SEL} -j8"
fi

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${CFG_BLE} \
${BTH_CUSTOMER_CFG} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${GEMINI_CFG} \
${GFPS_CFG} \
${CFG_BTRAMRUN} \
CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 \
${CFG_I2C_DEBUG} \
${BTH_BLE_PRF_CFG} \
${CFG_CLEAN} \
${CFG_ALLCLEAN} \
${IBRT_RELAY_CFG} \
${BT_TPORTS_CFG} \
${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} ${MEMMAP_SEL} \
${CFG_A2DP_PROTOCOL} \
 -j8"

if [[ $STEREO_OPEN == "stereo_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1"
cp_subsys1_build="${cp_subsys1_build} FREEMAN_ENABLED_STERO=1"
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1"
if [ "${CFG_FIR_LMS}" == 1 ]; then
speech_lib_build="${speech_lib_build} ANC_ASSIST_SUPPORT_FOUR_REF=1 FREEMAN_ENABLED_STERO=1"
fi
fi

if [[ $ANC_OPEN == "anc_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} ${BTH_ANC_ASSIST_CFG} VOICE_ASSIST_ANC=M55 "

if [ "${CFG_FIR_LMS}" == 1 ]; then
ADAPTIVE_ANC_CFG="ENABLE_ADAPTIVE_FF_IIR=1 ENABLE_SERIES_FIR=0 ENABLE_DUAL_ADAPT_FIR=0 ENABLE_ADAPT_ANC_TEST_MODE=0"
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS ${MCPP_CP_CFG} SPEECH_ARMCC_LIB=1 CMSIS_M55_LIB=1 DSP_LIB=0 FIR_LMS_AEC_ENABLED=1 $ADAPTIVE_ANC_CFG "
if [ "${CFG_FIR_DEBUG}" == 1 ]; then
FIR_DEBUG_CFG="APP_DEBUG_TOOL=0 AUDIO_DEBUG=1 APP_TRACE_RX_HEAP_SIZE=16000"
fi
bth_build_cmd="${bth_build_cmd} OS_DYNAMIC_MEM_SIZE=0xa000 VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS AUDIO_ANC_TT_HW=1 $ADAPTIVE_ANC_CFG $FIR_DEBUG_CFG"
speech_lib_build="${speech_lib_build} $ADAPTIVE_ANC_CFG "
fi
fi

if [[ $U55_OPEN == "u55_open" ]];
then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ $U55_OPEN == "u55_subsys_open" ]];
then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi
}

function main_mcu_decode_customer()
{
    bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID \
        ${BTH_OTA_CFG} \
        ${BTH_SYS_CFG} \
        ${CFG_BLE} \
        CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 \
        IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
        IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
        POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=0 \
        SUPPORT_SIRI=0 BLE_AUDIO_ENABLED=0 \
        NO_CP=1 \
        BLE=1 \
        ${CFG_CLEAN} \
        ${CFG_ALLCLEAN} \
        ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} ${MEMMAP_SEL} -j8" 
}

if [ ! -z "$AUTO_TEST" ]; then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]];
then
cp_decode_customer;
elif [[ $TARGET_CUSTOMER == "main_core_decoder" ]];
then
main_mcu_decode_customer;
fi

make $bootloader_build

if [ "${CFG_FIR_LMS}" == 1 ]; then
make $speech_lib_build
fi

make $cp_subsys_build
make $cp_subsys1_build
make $bth_build_cmd

echo ""
echo "target_info:"
echo "$TARGET_CUSTOMER"
echo ""
echo "bootloader:"
echo "make $bootloader_build"
echo ""

if [ "${CFG_FIR_LMS}" == 1 ]; then
echo "speech_lib_build:"
echo "make $speech_lib_build"
echo ""
fi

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

if [ ! -z "${RELEASE}" ] && [ "${CHIPID}" == "best1607" ]; then
TARGET_LIST="best1607_ibrt"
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
if [ "${CFG_FIR_LMS}" == 1 ]; then
make $speech_lib_build GEN_LIB=1 -j8
fi
# current build script file only
EXPORT_FILE_DIR="$EXPORT_FILE_DIR
`cat <<-EOF
tools/cust/${SH_SELF_NAME}
EOF
`
"

. `dirname $0`/release/relsw_ibrt_common
fi
################################### end of release script ###################################
