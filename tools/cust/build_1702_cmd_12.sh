#!/bin/bash

# -h / --help (any position) prints the usage and exits
function show_usage()
{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/cust/build_1702_cmd_12.sh best1702 best1702_ibrt cp_decode_customer anc_fir_open compress_ota c0_as_main=1 lea=1

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/cust/build_1702_cmd_12.sh best1702 best1702_ibrt cp_decode_customer anc_fir_open release compress_ota c0_as_main=1 lea=1

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo "-h / --help : show this usage"
    echo ""
    echo "[1][2][3] fixed position args:"
    echo [1]:"best1702" , is the "<Chip>"
    echo [2]:"best1702_ibrt" , is the "<Target>"
    echo [3]:"hifi_decode_customer/m55c0_decode_customer/m55c1_decode_customer/cp_decode_customer" , is the "<decoder selection>"
    echo "other options are keywords, any order, any subset:"
    echo "anc_open / anc_fir_open" , is the "<anc mode>"
    echo "stereo_open" , is the "<stereo open or not>"
    echo "findmy" , is the "<include findmy or not>"
    echo "release / rel_make / clean" , is the "<release mode>"
    echo "auto_test" , is the "<auto test or not>"
    echo "compress_ota" , is the "<compress ota or not>"
    echo "u55_open / u55_subsys2_open" , is the "<u55 cfg, u55_subsys2_open = u55 on cp_subsys2(C3)>"
    echo "gemini / gemini_enable" , is the "<gemini(gsound/bisto) config, main core only>"
    echo "lst=1",           build with all lst
    echo "lea=1"            build with le audio
    echo "c0_as_main=1"      build with c0 as main mcu
    echo "hifi=1"            build with hifi4 dsp

    echo ""
    echo ""
    echo " ************ Start ************ "
    echo " ************ End   ************ "
    echo "**************    end    **************"
    echo ""
}

if [ -z "$1" ]; then
    show_usage
    exit
fi

if [[ "$1" == "-h" || "$1" == "--help" ]] || [[ "$*" == *"--help"* ]] || [[ "$*" == *" -h "* ]] || [ "$*" == "-h" ]; then
    show_usage
    exit
fi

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

# options other than [1][2][3]: keywords / key=value pairs, any order, any subset.
# old positional style (anc_fir_open null null release null compress_ota) still works,
# the keywords are recognized wherever they appear and "null" placeholders are ignored.
ANC_OPEN=""
STEREO_OPEN=""
INCLUDE_FINDMY=""
GEMINI_ENABLE=""
RELEASE=""
AUTO_TEST=""
COMPRESS_OTA=""
U55_OPEN=""

for arg in "${@:4}"
do
    case "$arg" in
        anc_open|anc_fir_open)  ANC_OPEN="$arg" ;;
        stereo_open)            STEREO_OPEN="$arg" ;;
        findmy)                 INCLUDE_FINDMY="findmy" ;;
        release|rel_make|clean) RELEASE="$arg" ;;
        auto_test)              AUTO_TEST="auto_test" ;;
        compress_ota)           COMPRESS_OTA="compress_ota" ;;
        u55_open|u55_subsys2_open) U55_OPEN="$arg" ;;
        gemini|gemini_enable)   GEMINI_ENABLE="gemini_enable" ;;
        lst=1)                  CFG_LST="all lst" ;;
        i2c_debug=1)            CFG_I2C_DEBUG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20" ;;
        relay=1)                IBRT_RELAY_CFG="IBRT_RELAY_ENABLED=1 BT_RAMRUN_NEW=1" ;;
        tports=1)               BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1" ;;
        clean=1)                CFG_CLEAN="clean" ;;
        allclean=1)             CFG_ALLCLEAN="allclean" ;;
        ble_prf=1)              BTH_BLE_PRF_CFG="BLE_PRF_BATT=1 BLE_PRF_HID=1 BLE_PRF_ANCC=1 BLE_HRPS_ENABLE=1 BLE_HRPC_ENABLE=1" ;;
        c0_as_main=1)           CFG_C0_AS_MAIN=1 ;;
        lea=1)
            CFG_ENABLE_LEA_BTH="BLE_AUDIO_ENABLED=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
            CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
            ;;
        hifi=1)
            BTH_HIFI="DSP_HIFI4=1 DSP_COMBINE_BIN=1 DSP_HIFI4_TRC_TO_MCU=1 APP_MCPP_CLI=M55 APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1"
            CFG_HIFI=1
            CP_HIFI="MCPP_HIFI_TEST=1"
            ;;
        null)                   ;; # legacy positional placeholder, ignore
        *)                      echo "WARN: unknown arg \"$arg\", ignored" ;;
    esac
done

#hifi test
# ./tools/cust/build_1702_cmd_base.sh best1702 best1702_ibrt cp_decode_customer stereo_open compress_ota c0_as_main=1 hifi=1

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1702_12"

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST TARGET_CUSTOMER=$TARGET_CUSTOMER ANC_OPEN=$ANC_OPEN STEREO_OPEN=$STEREO_OPEN INCLUDE_FINDMY=$INCLUDE_FINDMY RELEASE=$RELEASE AUTO_TEST=$AUTO_TEST COMPRESS_OTA=$COMPRESS_OTA U55_OPEN=$U55_OPEN GEMINI_ENABLE=$GEMINI_ENABLE"

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

gen_lib=""
target_info=""

# run a make stage and stop the whole script on failure, so a broken early
# stage (bootloader/...) does not waste a full build of the later ones
function run_make()
{
    local stage="$1" cmd="$2"
    echo "======== make ${stage} ========"
    make ${cmd}
    local rc=$?
    # echo the full build command after the make output, so it stays at the
    # tail of the log and is easy to review/compare against the result
    echo "======== make ${stage} cmd ========"
    echo "make ${cmd}"
    if [ $rc -ne 0 ]; then
        echo "ERROR: make ${stage} failed (rc=$rc), abort"
        exit 1
    fi
}

if [[ $RELEASE == "clean" ]];
then
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    rm -rf $LIB_DIR
    rm out -rf
    exit;
elif [[ $RELEASE == "release" ]];
then
    echo -e "release"
    gen_lib="GEN_LIB=1"
    LIB_DIR=lib/bes/
    rm -rf $LIB_DIR
    # rm out -rf
fi

OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x18000 OTA_BOOT_SIZE=0x10000 OTA_BOOT_INFO_OFFSET=0x10000"
if [[ $COMPRESS_OTA == "compress_ota" ]];
then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 SINGLE_WIRE_UART_PORT=1 \
OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 IOS_IAP2_BES_OTA_SUPPORT=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
else
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 IOS_IAP2_BES_OTA_SUPPORT=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
fi

if ((CFG_C0_AS_MAIN == 1)); then
    MEMMAP_CMD_12_CFG="MEMMAP_CMD_12=1"
    CP0_DEFAULT_CFG="CHIP_SUBSYS_M55C1=1"
    CP1_DEFAULT_CFG="CHIP_SUBSYS_M55C2=1"
    CP2_DEFAULT_CFG="CHIP_SUBSYS_M55C3=1"
    BTH_DEFAULT_CFG="CHIP_DMA_CFG_IDX=0 CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"
    HIFI_DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"
else
    MEMMAP_CMD_12_CFG=""
    CP0_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C0=1"
    CP1_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    CP2_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    BTH_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1"
    HIFI_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1"
fi

if ((CFG_HIFI == 1)); then
    HIFI4_DIR=$(cd "$(dirname "$0")/../.."; pwd)/hifi4
    echo "enter hifi4 dir: ${HIFI4_DIR}"
    pushd "${HIFI4_DIR}" > /dev/null
    hifi_build_cmd="T=best1702_dsp RMT_TRACE=1 APP_MCPP_CLI=HIFI APP_MCPP_SRV=thirdparty APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1 ${HIFI_DEFAULT_CFG} -j"
    make $hifi_build_cmd
    if [ $? -ne 0 ]; then
        echo "ERROR: hifi4 build failed, abort"
        popd > /dev/null
        exit 1
    fi
    mkdir -p ../out/hifi4
    cp out/best1702_dsp/best1702_dsp.bin ../out/hifi4/hifi4.bin
    echo "copy hifi4.bin to ../out/hifi4/hifi4.bin done"
    popd > /dev/null
fi

# MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"
# MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS1=1"
MCPP_CP2_CFG="APP_MCPP_CLI=CP_SUBSYS2 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS2=1"
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 APP_MCPP_M55_CP_SUBSYS2=1"

BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1 BLE_LEGACY_APP_ENABLED=1 BLE_CONNECTION_MAX=3 IS_CTKD_OVER_BR_EDR_ENABLED=1"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 BT_DIP_SUPPORT=1 GATT_OVER_BR_EDR=1 CTKD_ENABLE=1 IOS_IAP2_BLUETOOTH=1 OS_TASKCNT=36 OS_DYNAMIC_MEM_SIZE=0xC000 DEFAULT_USE_DIGMIC=0"

BTH_ANC_CFG="ANC_APP=1"

BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1 ANC_ASSIST_VPU=MIC"

U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 TFLITE_IF_TEST_MODEL=ethos-u55-256/model_10k"

#lhdc v5 192k need CROSS_CORE_HEAP_SIZE=0x41000 or if crash
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 CROSS_CORE_HEAP_SIZE=0x41000 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
NO_WDT=0 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 PROMPT_USE_AAC=0 AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED=1 \
TRACE_BUF_SIZE=48*1024 TRACE_BAUD_RATE=2000000"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

BTH_CP_SUBSYS2_CFG="CP_SUBSYS2_TRC_TO_MCU=1 CP2_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS2=1 M55C3_MAIN_RAM_USE_SYS_RAM=1"

# PMU_CFG="COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1"
PMU_CFG="COMPAT_ALL_EXT_PMU=1"

bootloader_build="T=prod_test/ota_copy  DEBUG=1 -j CHIP=$CHIPID ${PMU_CFG} ${OTA_COPY_OFFSET_CFG} $gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 \
GSOUND_HOTWORD_ON_CORE=MAIN CHIP_CORE_IS_MAIN=1 CHIP_CORE_RUN_HOTWORD=1 CHIP_CORE_RUN_HOTWORD_IS_M55=1 \
    VOICE_ASSIST_AI_VOICE_ENABLED=1 VOICE_ASSIST_AI_KWS_ENABLED=1 "

GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=1"

CODEC_TYPE_CFG="A2DP_AAC_ON=1 A2DP_SCALABLE_ON=0 A2DP_LDAC_ON=0 A2DP_LHDC_ON=1 A2DP_LHDCV5_ON=1 A2DP_LC3_ON=0 CROSS_CORE_HEAP_SIZE=0x41000"

AUDIO_CFG="AUDIO_DYNAMIC_EQ=0"

SPEECH_CFG="SPEECH_TX_THIRDPARTY=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=4 \
SPEECH_ALGO_DSP=CP_SUBSYS2 SPEECH_RX_NS2FLOAT=1 SPEECH_RX_COMPEXP=1 SPEECH_RX_EQ=1"
# AUDIO_DEBUG=1 BT_SCO_CHAIN_AUDIO_DUMP=1 SPEECH_TX_24BIT=0 SPEECH_RX_24BIT=0 DEFAULT_USE_DIGMIC=1
# SPEECH_RX_NS2FLOAT=1 SPEECH_RX_COMPEXP=1 SPEECH_RX_EQ=1

AI_VAD_CFG="AUDIO_DEBUG_CMD=1 NN_VAD=1 VOICE_ASSIST_AIVAD_ENABLED=1"

CAPSENSOR_TOUCH_CFG="CAPSENSOR_ENABLE=1 CAPSENSOR_AT_MCU=1 CAPSENSOR_TOUCH=1 CAPSENSOR_WEAR=1 CAPSENSOR_SLIDE=1 \
CAPSENSOR_TRACE_DEBUG=0 CALIB_SLOW_TIMER=1 CAPSENSOR_FP_MODE=1 CAPSENSOR_READ_DATA_POLLING=0 CAPSENSOR_SPP_SERVER=1 \
CAPSENSOR_WEAR_USE_ONE_PAD=0"

HDT_CFG="HDT_SUPPORT=1 HDT_LE_SUPPORT=1 HDT_HW_AGC=1 BT_RAMRUN_NEW=1 BT_LOG_POWEROFF=0"

#repo info
if [[ $RELEASE == "rel_make" ]];
then
REPO_CFG="NO_REPO_INFO=1"
fi



function cp_decode_customer()
{
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 \
A2DP_LHDCV5_ON=1 GAF_MUSIC_PLC_ON=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 NO_OVERLAY=1 -j \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${CP0_DEFAULT_CFG} \
${MEMMAP_CMD_12_CFG} \
${CODEC_TYPE_CFG} \
SUBSYS_CACHE_ENABLE=1 \
SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}\
${LIB_DIR_CFG} \
${CFG_LEA_CP} \
${CP_HIFI} \
${PMU_CFG}"

cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} \
CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 \
${CP1_DEFAULT_CFG} ${MEMMAP_CMD_12_CFG} SUBSYS_CACHE_ENABLE=1 \
NO_OVERLAY=1 NOSTD=0 NOAPP=0 USE_MEM_CFG=1 NEW_LEA_PLAYER=1 \
${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG} -j"

CP2_CUSTOMER_CFG="${CP2_PSAP_SW_CFG}"
cp_subsys2_build="T=cp_subsys2 CHIP=$CHIPID NOSTD=0 NO_OVERLAY=1 NOAPP=0 -j \
${CP2_CUSTOMER_CFG} ${CP2_DEFAULT_CFG} ${MEMMAP_CMD_12_CFG} \
${MCPP_CP2_CFG} SPEECH_ALGO_DSP=thirdparty NEW_LEA_PLAYER=1 CONFIG_HAVE_CXX=1 \
SUBSYS_CACHE_ENABLE=1 M55C3_MAIN_RAM_USE_SYS_RAM=1 CHIP_SUBSYS_M55C3=1 CP_SUBSYS2_TRC_TO_MCU=1 \
 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"


bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_CUSTOMER_CFG} \
${BTH_DEFAULT_CFG} -j \
${BTH_BLE_PRF_CFG} \
${IBRT_RELAY_CFG} \
${BT_TPORTS_CFG} \
${CFG_ENABLE_LEA_BTH}"

ENABLE_288M_FREQ=""
MEM_SET_CFG=""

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
CHIP_CFG="CHIP_SUBSYS_M55C2=1"
MCPP_SUBSYS_CFG="CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 \
                CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID NOAPP=0 NOSTD=0 SUBSYS_CACHE_ENABLE=1 NO_OVERLAY=1 \
    ANC_ASSIST_SAMPLE_RATE_MAX=32000 ANC_ASSIST_VPU=1 \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=M55 CMSIS_M55_LIB=1 DSP_LIB=0 \
    $CHIP_CFG NEW_LEA_PLAYER=1 \
    ${MEMMAP_CMD_12_CFG} \
    ${CP1_DEFAULT_CFG} \
    ${MCPP_SUBSYS_CFG} \
    ${LIB_DIR_CFG}"
#bth
BTH_FIR_ANC_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 ANC_ASSIST_VPU=MIC \
    $MCPP_BTH_CFG \
    $BTH_CP_SUBSYS1_CFG \
    AUDIO_ANC_TT_HW=1 VOICE_ASSIST_ANC=M55 \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 \
    ANC_ASSIST_SAMPLE_RATE_MAX=32000 \
    AUDIO_DEBUG=0"
fi

if [[ $U55_OPEN == "u55_open" ]];
then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ $U55_OPEN == "u55_subsys2_open" ]];
then
cp_subsys2_build="${cp_subsys2_build} ${U55_CFG}"
fi

if [[ $GEMINI_ENABLE == "gemini_enable" ]];
then
bth_build_cmd="${bth_build_cmd} ${GEMINI_CFG}"
fi

bth_build_cmd="${bth_build_cmd} -j \
${MEMMAP_CMD_12_CFG} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${BTH_CP_SUBSYS1_CFG} \
${BTH_CP_SUBSYS2_CFG} \
${GFPS_CFG} \
${CODEC_TYPE_CFG} \
${BTH_FIR_ANC_CFG} \
${WSD_CFG} \
${PMU_CFG} \
${CAPSENSOR_TOUCH_CFG} \
${SPEECH_CFG} \
${AUDIO_CFG} \
${REPO_CFG} \
${CFG_I2C_DEBUG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${I2C_DEBUG_CFG} ${LIB_DIR_CFG}"

}

if [[ $AUTO_TEST == "auto_test" ]];
then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

function release()
{
bootloader_build="$bootloader_build GEN_LIB=1 -j"
cp_subsys_build="$cp_subsys_build  GEN_LIB=1 -j"
cp_subsys1_build="$cp_subsys1_build GEN_LIB=1 -j"
cp_subsys2_build="$cp_subsys2_build GEN_LIB=1 -j"
bth_build_cmd="$bth_build_cmd GEN_LIB=1 -j"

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
bes_lib_check "bth" "${bth_build_cmd}"
bes_lib_check_finish

echo ""
echo "target_info: "
echo "$target_info"
echo ""

run_make bootloader "${bootloader_build}"
run_make cp_subsys "${cp_subsys_build}"
run_make cp_subsys1 "${cp_subsys1_build}"
run_make cp_subsys2 "${cp_subsys2_build}"
run_make bth "${bth_build_cmd}"

################################### end of build  start ###################################

if [[ $COMPRESS_OTA == "compress_ota" && -z "$RELEASE" ]]; then
./tools/build_compressed_ota.sh out/${TARGET_LIST}/${TARGET_LIST}.bin out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
python ./tools/generate_crc32_of_image.py ./out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
rm -f crc.bin
rm -f magic.bin
fi

################################### release script ###################################
if [[ $RELEASE == "release" ]];
then
if [ -z "${BT_SVC_FW_PRODUCT}" ]; then
BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_HEADSET"
fi

# current build script file only
EXPORT_FILE_DIR="$EXPORT_FILE_DIR
`cat <<-EOF
tools/cust/build_1702_cmd_12.sh
EOF
`
"

. `dirname $0`/../release/relsw_ibrt_common
fi
################################### end of release script ###################################
