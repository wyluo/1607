#!/bin/bash
# Usage:
#   ./tools/cust/build_1607_cmd_05.sh chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic u55=u55_open ble=1 [-r]

SH_SELF_NAME=$(basename "$0")
SH_DIRECTORY=$(dirname "$0")
PROJECT_LIB_ALIAS_NAME="1607_05" # Specify your library alias here. If none is provided, it will be extracted from the current shell file.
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

PROJECT_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic u55=u55_open ble=1"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic u55=u55_open ble=1 -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer enc=2mic u55=u55_open ble=1"

[ -z "$1" ] &&{
    echo "Usage:"
    echo "  build:    ${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_BUILD_PARAMETERS}"
    echo "  release:  ${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_SDK_BUILD_PARAMETERS}"
    echo "  customer: ${SH_DIRECTORY}/${SH_SELF_NAME} ${PROJECT_CUSTOM_BUILD_PARAMETERS}"
    echo "  options: chip tgt decoder enc u55 ble ble_cnt lea ctkd le_low_latency"
    echo "           kws capsensor multilink aac ldac lhdc ota compressed_ota"
    echo "           single_wire_upgrade lst clean allclean stereo_open findmy"
    echo "           auto_test i2c_debug relay tports btramrun -r"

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
CFG_LDAC_ENABLE=1
CFG_LHDC_ENABLE=0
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
        *)
        echo -e "\nInvalid Parameter!!! -> ${arg}\n"
        continue
        ;;
    esac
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

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

# parallel jobs for all make stages (all cores by default; cap via env if needed, e.g. BUILD_JOBS=16 ./this.sh ...)
BUILD_JOBS=${BUILD_JOBS:-$(nproc)}

if [ ! -z $RELEASE ] || [ ! -z $CFG_CLEAN ];then
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    rm -rf $LIB_DIR
    rm out -rf
fi

if [[ ${CFG_OTA_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_BOOT_SIZE=0x20000 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
BTH_OTA_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000 OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1"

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
BTH_OTA_CFG="${BTH_OTA_CFG} SINGLE_WIRE_UART_PMU=1 SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"
fi

BTH_OTA_CFG="${BTH_OTA_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE}"
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"
fi

if [ "${CFG_BLE_ENABLE}" == 1 ] || [ ${CFG_LEA_ENABLE} == 1 ] || [ ${CFG_CTKD_ENABLE} == 1 ] || [ ${CFG_LE_LOW_LATENCY_ENABLE} == 1 ]; then
CFG_BLE="BLE=1 GATT_OVER_BR_EDR=1 BLE_CONNECTION_MAX=${BLE_CONNECTION_MAX} BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH=1 BLE_SEEMLESS_ENABLED=1"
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

# ENC: thirdparty speech algo takes over the uplink
if [ ! -z $ENC_ALGO_SYS ];then
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS SPEECH_TX_THIRDPARTY=1"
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
CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=0 CAPSENSOR_TOUCH=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"
MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS1=1"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"

# Fix CP->BTH MCX assert: CP核带MCX_ENABLE启动demo type-alloc,以cmdcode 0xC8经corebridge发往主核,
# 主核未编MCX时命令表查不到0xC8会ASSERT(app_dsp_m55_bridge_get_task_cmd_entry invalid cmdcode=c8).
# CP_SUBSYS1同理派生MCX_ENABLE(发0xD1),故主核需同时开MCX_M55_CP_SUBSYS与MCX_M55_CP_SUBSYS1.
# 注意不能带MCX_M55_CP_SUBSYS2=1: 它会导出APP_RPC_M55_CP_SUBSYS2_EN并引用_c2后缀桥接函数,
# 而app_dsp_m55c2.o仅CP2_AS_SUBSYS=1时编译,主核构建未开→链接错误(undefined ref _c2).
MCPP_BTH_CFG="MCX_ENABLE=1 MCX_TARGET_NODE=M55 MCX_M55_CP_SUBSYS=1 MCX_M55_CP_SUBSYS1=1"

#CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

#BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

#BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

# Audio post-processing: virtual bass + dynamic EQ
CFG_AUDIO_EFFECT="AUDIO_BASS_ENHANCER=1 AUDIO_DYNAMIC_EQ=1 AUDIO_LIMITER=1"

# Spatial audio: A2DP virtual surround
CFG_SPA="A2DP_VIRTUAL_SURROUND=1"

U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 U55_SRAM_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC TFLITE_IF_TEST_MODEL=ethos-u55-128/conv_1_4_256k"

BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 \
NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
BT_DEVICE_NUM=${BT_DEVICE_NUM} \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy  DEBUG=1 USE_MEM_CFG=1 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${GEN_LIB} ${LIB_DIR_CFG} -j${BUILD_JOBS}"

# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=MAIN"

# GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

function cp_decode_customer()
{
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC=1 APP_RPC_BTH_M55_EN=1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

# CP核需与主核编入相同的A2DP codec解码器(主核bth_build_cmd带${CFG_A2DP_PROTOCOL}),
# 否则主核协商LDAC/LHDC后发流给CP核解码,CP核a2dp_decoder_cc_init_handler查不到
# 对应codec会ASSERT(unknow codec type:32=LDAC),INIT RSP不回→主核off core not ready→无声.
cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 CHIP_SUBSYS_M55C1=1 CHIP_DMA_CFG_IDX=1 \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${CFG_A2DP_PROTOCOL} \
${GEMINI_CFG} \
SPEECH_LIB=1 ${CFG_CLEAN} ${CFG_ALLCLEAN} ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} -j${BUILD_JOBS}"

cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 NOSTD=0 NOAPP=0 USE_MEM_CFG=1 ${CFG_CLEAN} ${CFG_ALLCLEAN} ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} -j${BUILD_JOBS}"

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${CFG_BLE} \
${CFG_SPA} \
${CFG_AUDIO_EFFECT} \
${CFG_A2DP_PROTOCOL} \
${CFG_ENC} \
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
${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} -j${BUILD_JOBS}"

if [[ $STEREO_OPEN == "stereo_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1"
cp_subsys1_build="${cp_subsys1_build} FREEMAN_ENABLED_STERO=1"
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1"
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
        ${CFG_SPA} \
        ${CFG_AUDIO_EFFECT} \
        CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 \
        IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
        IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
        POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=0 \
        SUPPORT_SIRI=0 BLE_AUDIO_ENABLED=0 \
        NO_WDT=1 \
        NO_CP=1 \
        BLE=1 \
        ${CFG_CLEAN} \
        ${CFG_ALLCLEAN} \
        ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} -j${BUILD_JOBS}"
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

# prebuilt libs pre-check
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

# release script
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
