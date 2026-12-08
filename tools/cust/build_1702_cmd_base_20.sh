#!/bin/bash
[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/cust/build_1702_cmd_base.sh best1702 best1702_ibrt cp_decode_customer anc_fir_open stereo_open null null null compress_ota  c0_as_main=1 lea=1

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/cust/build_1702_cmd_base.sh best1702 best1702_ibrt cp_decode_customer anc_fir_open stereo_open null release null compress_ota  c0_as_main=1 lea=1

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo [1]:"best1702" , is the "<Chip>"
    echo [2]:"best1702_ibrt" , is the "<Target>"
    echo [3]:"hifi_decode_customer/m55c0_decode_customer/m55c1_decode_customer/cp_decode_customer" , is the "<decoder selection>"
    echo [4]:"anc_open" , with param , is the "<anc open or not>"
    echo [5]:"stereo_open" , with param , is the "<stereo open or not>"
    echo [6]:"null" , with param , is the "default or include_findmy"
    echo [7]:"release ", with param ,  is the "<anc open or not>"
    echo [8]:"auto_test", with param ,  is the "<auto test or not>"
    echo [9]:"compress_ota", with param ,  is the "<compress ota or not>"
    echo [10]:"u55_open/u55_subsys_open" , is the "<u55 cfg>"
    echo "lst=1",           build with all lst
    echo "lea=1"            build with le audio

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

#hifi test
# ./tools/cust/build_1702_cmd_base.sh best1702 best1702_ibrt cp_decode_customer null stereo_open null null null compress_ota c0_as_main=1 hifi=1

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1702_20"

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST TARGET_CUSTOMER=$TARGET_CUSTOMER ANC_OPEN=$ANC_OPEN STEREO_OPEN=$STEREO_OPEN INCLUDE_FINDMY=$INCLUDE_FINDMY RELEASE=$RELEASE AUTO_TEST=$AUTO_TEST COMPRESS_OTA=$COMPRESS_OTA U55_OPEN=$U55_OPEN"

# parallel jobs for all make stages (all cores by default; cap via env if needed, e.g. BUILD_JOBS=16 ./this.sh ...)
BUILD_JOBS=${BUILD_JOBS:-$(nproc)}

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

gen_lib=""
target_info=""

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

OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_SIZE=0x20000 OTA_BOOT_INFO_OFFSET=0x20000"
if [[ $COMPRESS_OTA == "compress_ota" ]];
then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_SIZE=0x20000 OTA_BOOT_INFO_OFFSET=0x20000 DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 SINGLE_WIRE_UART_PORT=1 \
OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000" #OTA_OVER_TOTA_ENABLED=1 
else
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
fi

for arg in $*
do
    if [ $arg == "lst=1" ];then
        CFG_LST="all lst"
    fi
    if [ $arg == "i2c_debug=1" ];then
        CFG_I2C_DEBUG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20"
    fi
    if [ $arg == "relay=1" ];then
        IBRT_RELAY_CFG="IBRT_RELAY_ENABLED=1 BT_RAMRUN_NEW=1"
    fi
    if [ $arg == "tports=1" ];then
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1"
    fi
    if [ $arg == "tports=c9" ];then
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xc9c9"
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
    if [ $arg == "lea=1" ];then
        CFG_ENABLE_LEA_BTH="BLE_AUDIO_ENABLED=1 GAF_CODEC_CROSS_CORE=1 BIS_SELFSCAN_ENABLED=1  GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
        CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
    fi
    if [ $arg == "hifi=1" ];then
        BTH_HIFI="DSP_HIFI4=1 DSP_COMBINE_BIN=1 DSP_HIFI4_TRC_TO_MCU=1 APP_MCPP_CLI=M55 APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1"
        CFG_HIFI=1
        CP_HIFI="MCPP_HIFI_TEST=1"
    fi
done

if ((CFG_C0_AS_MAIN == 1)); then
    CP0_DEFAULT_CFG="CHIP_SUBSYS_M55C1=1"
    CP1_DEFAULT_CFG=" "
    CP2_DEFAULT_CFG=" "
    BTH_DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"
    HIFI__DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"
else
    CP0_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C0=1"
    CP1_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    CP2_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    BTH_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1  CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1"
    HIFI__DEFAULT_CFG="M55C1_AS_MAIN_MCU=1  CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1"
fi

if ((CFG_HIFI == 1)); then
    HIFI4_DIR=$(cd "$(dirname "$0")/../.."; pwd)/hifi4
    echo "enter hifi4 dir: ${HIFI4_DIR}"
    pushd "${HIFI4_DIR}" > /dev/null
    hifi_build_cmd="T=best1702_dsp RMT_TRACE=1 APP_MCPP_CLI=HIFI APP_MCPP_SRV=thirdparty APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1 ${HIFI__DEFAULT_CFG} -j"
    make $hifi_build_cmd
    mkdir -p ../out/hifi4
    cp out/best1702_dsp/best1702_dsp.bin ../out/hifi4/hifi4.bin
    echo "copy hifi4.bin to ../out/hifi4/hifi4.bin done"
    popd > /dev/null
fi

# MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"
# MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS1=1"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"


# CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

# CP2_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

# BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP2"

BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=0 BLE_CONNECTION_MAX=3"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

BTH_ANC_CFG="ANC_APP=1"

#BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

#U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

#lhdc v5 192k need CROSS_CORE_HEAP_SIZE=0x41000 or if crash
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 CROSS_CORE_HEAP_SIZE=0x41000 \
IS_AUTOPOWEROFF_ENABLED=0 \
APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG} ${BTH_HIFI}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy  DEBUG=1 -j${BUILD_JOBS} CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} $gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=DSP"

# GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

CODEC_TYPE_CFG="A2DP_AAC_ON=1 A2DP_SCALABLE_ON=0 A2DP_LDAC_ON=0 A2DP_LHDC_ON=1 A2DP_LHDCV5_ON=1 A2DP_LC3_ON=0 CROSS_CORE_HEAP_SIZE=0x41000"

# USB HID only: disable USB audio interfaces (Audio Control / Audio Streaming
# and ISO endpoints are compiled out by usb_audio.c/uac1_cfg_desc.h), keep the
# HID interface (Consumer Control + vendor 0xFF07) for the PWR key demo.
USB_CFG="BT_USB_AUDIO_DUAL_MODE=1 USB_AUDIO_PLAY_CHAN=2 \
BTUSB_DUAL_MODE_SUPPORT=1 USB_HID_COMMAND_ENABLE=1 USB_HID_ZOOM_TEST=0 \
USB_AUDIO_RECV_ENABLE=0 USB_AUDIO_SEND_ENABLE=0 USB_AUDIO_UAC2=0 " 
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
#GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1
CP_DECODE_DECODER_CFG=" \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

#GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1
BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1  APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j${BUILD_JOBS} \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${CODEC_TYPE_CFG} \
SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}\
${LIB_DIR_CFG} \
${CFG_LEA_CP} \
${CP_HIFI}"
# cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 ${CP1_DEFAULT_CFG} NOSTD=0 NOAPP=0 USE_MEM_CFG=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} -j${BUILD_JOBS}"

CP2_CUSTOMER_CFG="${CP2_PSAP_SW_CFG}"
cp_subsys2_build="T=cp_subsys2 CHIP=$CHIPID NOSTD=0 NO_OVERLAY=1 -j${BUILD_JOBS} \
${CP2_CUSTOMER_CFG} \
${CP1_DEFAULT_CFG} M55C3_MAIN_RAM_USE_SYS_RAM=1 CHIP_SUBSYS_M55C3=1 CP_SUBSYS2_TRC_TO_MCU=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}"


bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_CUSTOMER_CFG} \
${GEMINI_CFG} \
${BTH_DEFAULT_CFG} -j${BUILD_JOBS} \
${BTH_BLE_PRF_CFG} \
${IBRT_RELAY_CFG} \
${BT_TPORTS_CFG} \
${CFG_ENABLE_LEA_BTH}"

ENABLE_288M_FREQ=""
MEM_SET_CFG=""
if [[ $STEREO_OPEN == "stereo_open" ]];
then
MEM_SET_CFG="${MEM_SET_CFG} " #VOICE_ASSIST_FIR_LMS_STEREO_TEST=1
#ENABLE_288M_FREQ="${ENABLE_288M_FREQ} AUD_PLL_DOUBLE=1 OSC_26M_X8_ENABLE=1 BBPLL_MHZ=288"
cp_subsys_build="${cp_subsys_build} ${MEM_SET_CFG} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET" #VOICE_ASSIST_STEREO=1 
# fir anc on c2
FREEMAN_ENABLED_STERO=1
# ANC_ASSIST_SUPPORT_FOUR_REF=1
# ANC_ASSIST_SAMPLE_RATE_MAX=32000
bth_build_cmd="${bth_build_cmd} ${MEM_SET_CFG} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET"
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
CHIP_CFG="CHIP_SUBSYS_M55C2=1"
MCPP_SUBSYS_CFG="CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 \
                CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
cp_subsys1_build="T=cp_subsys1 CHIP=best1702 NOAPP=0 NOSTD=0  \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=32000 \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=M55 CMSIS_M55_LIB=1 DSP_LIB=0 \
    $CHIP_CFG \
    ${CP1_DEFAULT_CFG} \
    ${MCPP_SUBSYS_CFG} \
    ${LIB_DIR_CFG} \
    ${ENABLE_288M_FREQ} \
    ${MEM_SET_CFG} "
#bth
BTH_FIR_ANC_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 DEFAULT_USE_DIGMIC=1 \
    $MCPP_BTH_CFG \
    $BTH_CP_SUBSYS1_CFG \
    AUDIO_DEBUG_CMD=1 \
    AUDIO_ANC_TT_HW=1 VOICE_ASSIST_ANC=M55 \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=32000 \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    AUDIO_DEBUG=0 AUDIO_DEBUG_CMD=1 TRACE_BAUD_RATE=1152000 \
    TRACE_BUF_SIZE=50*1024 AUDIO_BUFFER_SIZE=155*124 \
    ${ENABLE_288M_FREQ} "
fi

if [[ $U55_OPEN == "u55_open" ]];
then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ $U55_OPEN == "u55_subsys_open" ]];
then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi

bth_build_cmd="${bth_build_cmd} \
${U55_CFG} \
${MCPP_BTH_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GFPS_CFG} \
${CODEC_TYPE_CFG} \
${USB_CFG} \
${BTH_FIR_ANC_CFG} \
${WSD_CFG} \
${PMU_CFG} \
${REPO_CFG} \
CP_SUBSYS1_TRC_TO_MCU=1 SPEECH_TX_THIRDPARTY=1 -j${BUILD_JOBS} \
${CFG_I2C_DEBUG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${I2C_DEBUG_CFG} ${LIB_DIR_CFG}"

}

if [[ $AUTO_TEST == "auto_test" ]];
then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

function release()
{
bootloader_build="$bootloader_build GEN_LIB=1 -j${BUILD_JOBS}"
cp_subsys_build="$cp_subsys_build  GEN_LIB=1 -j${BUILD_JOBS}"
cp_subsys1_build="$cp_subsys1_build GEN_LIB=1 -j${BUILD_JOBS}"
# make $cp_subsys2_build GEN_LIB=1 -j${BUILD_JOBS}
bth_build_cmd="$bth_build_cmd GEN_LIB=1 -j${BUILD_JOBS}"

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

make $bootloader_build
make $cp_subsys_build
make $cp_subsys1_build
# make $cp_subsys2_build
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

# echo "cp_subsys2_build: "
# echo "make $cp_subsys2_build"
# echo ""

# echo "cp_subsys2_build: "
# echo "make $cp_subsys2_build"
# echo ""

echo "hifi_build_cmd: "
echo "make $hifi_build_cmd"
echo ""

echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

################################### end of build  start ###################################

if [ $COMPRESS_OTA == "compress_ota" ] && [ $RELEASE == "null" ]; then
./tools/build_compressed_ota.sh out/${TARGET_LIST}/${TARGET_LIST}.bin out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
python ./tools/generate_crc32_of_image.py ./out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
rm crc.bin
rm magic.bin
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
tools/cust/build_1702_cmd_base.sh
EOF
`
"

. `dirname $0`/../release/relsw_ibrt_common
fi
################################### end of release script ###################################
