#!/bin/bash
[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt hifi_decode_customer anc_open null
    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt m55c0_decode_customer anc_open null
    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt m55c1_decode_customer anc_open null
    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt cp_decode_customer anc_open null

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt hifi_decode_customer anc_open null release
    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt m55c0_decode_customer anc_open null release
    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt m55c1_decode_customer anc_open null release
    echo ./tools/build_1700_cmd.sh best1700 best1700_ibrt cp_decode_customer anc_open null release

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo [1]:"best1700" , is the "<Chip>"
    echo [2]:"best1700_ibrt" , is the "<Target>"
    echo [3]:"hifi_decode_customer/m55c0_decode_customer/m55c1_decode_customer/cp_decode_customer" , is the "<decoder selection>"
    echo [4]:"anc_open" , with param , is the "<anc open or not>"
    echo [4]:"null" , with param , is the "default or include_findmy"
    echo [5]:"release "  , with param ,  is the "<anc open or not>"

    echo ""
    echo ""
    echo " ************ Start ************ "
    echo "FREEMAN_ENABLED_STERO=1 in target.mk if wanna enable stereo"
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
INCLUDE_FINDMY=$5
RELEASE=$6
AUTO_TEST=$7
COMPRESS_OTA=$8

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1700_01"

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST TARGET_CUSTOMER=$TARGET_CUSTOMER ANC_OPEN=$ANC_OPEN INCLUDE_FINDMY=$INCLUDE_FINDMY RELEASE=$RELEASE AUTO_TEST=$AUTO_TEST COMPRESS_OTA=$COMPRESS_OTA"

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
    rm build_err.log
    rm -rf $LIB_DIR
    rm out -rf
    exit;
elif [[ $RELEASE == "release" ]];
then
    echo -e "release"
    gen_lib="GEN_LIB=1"
    LIB_DIR=lib/bes/
    rm build_err.log
    rm -rf $LIB_DIR
    # rm out -rf
fi

################################### var define ###################################
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x18000 OTA_BOOT_SIZE=0x10000 OTA_BOOT_INFO_OFFSET=0x10000"

BTH_CP_DECODE_CFG="A2DP_CP_ACCEL=1 SCO_CP_ACCEL=1 CP_AS_SUBSYS=0 "

CP_SUBSYS_SYS_CFG=""

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 "

M55C0_SYS_CFG="BTH_USE_SYS_PERIPH=1 NOSTD=0 DSP_M55_TRC_TO_MCU=1 BTH_AS_MAIN_MCU=1 \
A2DP_AAC_ON=1 NO_WDT=1"

M55_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=bes DMA_AUDIO_APP=1 "
# M55_PSAP_SW_CFG=""

M55C1_SYS_CFG="NOSTD=1 MCU2DSP_M55_MSG_TEST=1"

BTH_SYS_CFG="FLASH_SIZE=0x800000 DSP_M55_TRC_TO_MCU=1 BTH_AS_MAIN_MCU=1 BTH_USE_SYS_PERIPH=1 BT_RAMRUN_NEW=1 HOST_GEN_ECDH_KEY=1 A2DP_AAC_ON=1"

BTH_ANC_CFG="ANC_ASSIST_ENABLED=1 ANC_APP=1"

BTH_PSAP_SW_CFG="DSP_M55=1 PSAP_SW_APP=1 DMA_AUDIO_APP=1 "
# BTH_PSAP_SW_CFG=""

## mcpp start ##
MCPP_M55_CFG="NOSTD=0 BTH_AS_MAIN_MCU=1 DSP_M55_TRC_TO_MCU=1 RMT_TRC_IN_MSG_CHAN=0 SPEECH_ALGO_DSP=thirdparty AUDIO_DSP_ACCEL_USE_M55=1 "
# MCPP_M55_CFG=""
MCPP_BTH_M55_CFG="AUDIO_DSP_ACCEL=M55 SPEECH_ALGO_DSP=M55 "
MCPP_BTH_DSP_CFG="BTH_AS_MAIN_MCU=1 DSP_HIFI4=1 APP_RPC_ENABLE=1 APP_RPC_BTH_DSP_EN=1 AUDIO_DSP_ACCEL=HIFI SPEECH_ALGO_DSP=HIFI BTH_USE_SYS_PERIPH=1 "

MCPP_BTH_CFG="${MCPP_BTH_M55_CFG} SCO_CP_ACCEL=0 "
## mcpp end ##

BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1 BT_SERVICE_ENABLE=1 BT_RAMRUN_NEW=1 AOB_LOW_LATENCY_MODE=0 \
REPORT_EVENT_TO_CUSTOMIZED_UX=1 CTKD_ENABLE=1 IO_CAPABILITY_NO_INPUT_NO_OUTPUT_MITM_FALSE=1 \
BLE_ADV_RPA_ENABLED=1 IS_BLE_FLAGS_ADV_DATA_CONFIGURED_BY_APP_LAYER=1 BLE_AOB_VOLUME_SYNC_ENABLED=0 \
BLE_AUDIO_DOLPHIN_COMPATIBLE_SUPPORT=1 BLE_AUDIO_STARLORD_COMPATIBLE_SUPPORT=0 USE_BASIC_THREADS=0 \
AOB_MOBILE_ENABLED=0 "

GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=DSP"

GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0 IS_CTKD_OVER_BR_EDR_ENABLED=0"

FINDMY_FEATURE="FINDMY_ENABLE=1"

BTH_FLASH_SIZE_OPT_STRATEGY="PROMPT_IN_FLASH=1 USE_TRACE_ID=1 "

if [[ $COMPRESS_OTA == "compress_ota" ]];
then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 SINGLE_WIRE_UART_PORT=1 \
OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
else
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x18000"
fi

# BTH_USB_CFG="BTUSB_DUAL_MODE_SUPPORT=1 USB_AUDIO_DYN_CFG=1 USB_AUDIO_48K=1 \
# USB_AUDIO_24BIT=1 USB_AUDIO_SEND_24BIT=1 USB_AUDIO_96K=1 USB_AUDIO_CDC_COMPOSITE=0"

M55_CUSTOMER_CFG=""

BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
BT_FA_ECC=0 APP_UI_TEST_MODE_ENABLE=1 TRACE_BUF_SIZE=50*1024 \
AUDIO_BUFFER_SIZE=130*1024 CROSS_CORE_HEAP_SIZE=0xF000 NO_WDT=1 \
AUTO_ACCEPT_SECOND_SCO=1 \
BT_DEBUG_TPORTS=0xb1b1 \
${BTH_OTA_CFG} \
${BTH_PSAP_SW_CFG} \
${BTH_USB_CFG} \
AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED=1 \
AUDIO_DEBUG_CMD=1 APP_TRACE_RX_ENABLE=1"

if [[ $INCLUDE_FINDMY == "include_findmy" ]];
then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} ${FINDMY_FEATURE}"
fi

if [[ $AUTO_TEST == "auto_test" ]];
then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xC4C4 IS_CTKD_OVER_BR_EDR_ENABLED=1"
fi

################################### var define end ###################################

################################### env bin define ###################################

bootloader_build="T=prod_test/ota_copy  DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} $gen_lib ${LIB_DIR_CFG}"

sensor_hub_build="T=sensor_hub  CHIP=$CHIPID BTH_AS_MAIN_MCU=1 SENS_TRC_TO_MCU=1 DEBUG=1 VOICE_DETECTOR_EN=0 CORE_BRIDGE_DEMO_MSG=1 SENSOR_HUB_BSP_TEST=1 -j8 $gen_lib "

cp_subsys_build="T=cp_subsys CHIP=best1700 NOAPP=0 NOSTD=0 -j8 $gen_lib ${LIB_DIR_CFG}"
cp_subsys_build=""
################################### env bin define end ###################################

if [[ $CHIPID == "best1700" ]];
then
M55C0_DECODE_DECODER_CFG=""
BTH_DECODE_M55C0_DECODER_CFG=""
BTH_CAPSENSOR_CFG=""

BTH_DECODE_CP_DECODER_CFG=""
LOW_PWR_CFG=""
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG}"
fi

function m55c0_decode_customer()
{
m55c1_build_cmd=""

M55C0_DECODE_DECODER_CFG="DSP_M55=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1"

BTH_DECODE_M55C0_DECODER_CFG="A2DP_CP_ACCEL=0 SCO_CP_ACCEL=0 ${M55C0_DECODE_DECODER_CFG} AUDIO_BUFFER_SIZE=130*1024"

m55c0_build_cmd="T=dsp_m55 CHIP=$CHIPID ${M55C0_SYS_CFG} \
${M55C0_DECODE_DECODER_CFG} \
${M55_CUSTOMER_CFG} \
${LIB_DIR_CFG} \
$gen_lib -j8 "

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID ${BTH_SYS_CFG} \
${BTH_DECODE_M55C0_DECODER_CFG} \
${BTH_CUSTOMER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${LIB_DIR_CFG} \
$gen_lib -j8 "

if [[ $ANC_OPEN == "anc_open" ]];
then
m55c0_build_cmd="${m55c0_build_cmd} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} VOICE_ASSIST_ANC=M55 DSP_M55=1 "
fi
}

function m55c1_decode_customer()
{
m55c1_build_cmd="T=dsp_m55c1 CHIP=$CHIPID $M55C1_SYS_CFG $gen_lib -j8 all lst "

M55C0_DECODE_DECODER_CFG="DSP_M55=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1"

BTH_DECODE_M55C0_DECODER_CFG="A2DP_CP_ACCEL=0 SCO_CP_ACCEL=0 ${M55C0_DECODE_DECODER_CFG} AUDIO_BUFFER_SIZE=130*1024"

m55c0_build_cmd="T=dsp_m55 CHIP=$CHIPID ${M55C0_SYS_CFG} \
${M55C0_DECODE_DECODER_CFG} \
${M55_CUSTOMER_CFG} \
${LIB_DIR_CFG} \
$gen_lib -j8 all lst "

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID ${BTH_SYS_CFG} \
${BTH_DECODE_M55C0_DECODER_CFG} \
${BTH_CUSTOMER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${LIB_DIR_CFG} \
DSP_M55C1=1 \
$gen_lib -j8 all lst "

if [[ $ANC_OPEN == "anc_open" ]];
then
m55c0_build_cmd="${m55c0_build_cmd} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} VOICE_ASSIST_ANC=M55 DSP_M55=1 "
fi
}

function cp_decode_customer()
{
## m55 decode start ##
# M55C0_DECODE_DECODER_CFG="DSP_M55=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 "

# BTH_DECODE_M55C0_DECODER_CFG="${M55C0_DECODE_DECODER_CFG} "
## m55 decode end ##

## hifi decode sart ##
# BTH_DECODE_HIFI_DECODER_CFG="DSP_HIFI4=1 APP_RPC_ENABLE=1 APP_RPC_BTH_DSP_EN=1 \
# AUDIO_BUFFER_SIZE=130*1024 CROSS_CORE_HEAP_SIZE=0xF000 \
# A2DP_DECODER_CROSS_CORE_USE_HIFI=1 A2DP_DECODER_CROSS_CORE=1 \
# GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_HIFI=1 GAF_ENCODER_CROSS_CORE_USE_HIFI=1 \
# "
## hifi decode end ##

# BTH_WIDE_BAND_CFG="HFP_SUPPORT_LC3_SWB=1 SPEECH_CODEC_FIXED_SAMPLE_RATE=32000 SCO_CODEC_CP=1 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_COMPEXP=0 "

# BTH_HIFI_AON_RAM_CFG="M55C1_AON_RAM_SIZE=0x00009000 HIFI4C0_AON_RAM_SIZE=0x0000B000 "

# BTH_STEREO_CFG="FREEMAN_ENABLED_STERO=1 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=2 \
# $BTH_HIFI_AON_RAM_CFG "

M55_CUSTOMER_CFG="${MCPP_M55_CFG} ${M55_PSAP_SW_CFG} "

m55c0_build_cmd="T=dsp_m55 CHIP=$CHIPID ${M55C0_SYS_CFG} \
${M55C0_DECODE_DECODER_CFG} \
${M55_CUSTOMER_CFG} \
${LIB_DIR_CFG} \
$gen_lib -j8 all lst "

m55c1_build_cmd=""
bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID ${BTH_SYS_CFG} \
${BTH_CP_DECODE_CFG} \
${BTH_DECODE_M55C0_DECODER_CFG} \
${BTH_DECODE_HIFI_DECODER_CFG} \
${BTH_CUSTOMER_CFG} \
${MCPP_BTH_CFG} \
${BTH_STEREO_CFG} \
${BTH_WIDE_BAND_CFG} \
${BTH_LEA_ENABLE_CFG} \
${LIB_DIR_CFG} \
$gen_lib -j8 all lst "

if [[ $ANC_OPEN == "anc_open" ]];
then
m55c0_build_cmd="${m55c0_build_cmd} FIR_ADAPT_ANC_DSP=M55"
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} DSP_M55=1 FIR_ADAPT_ANC_DSP=M55 "
fi
}

function hifi_decode_customer()
{
HIFI_DECODE_DECODER_CFG="DSP_HIFI4=1 APP_RPC_ENABLE=1 APP_RPC_BTH_DSP_EN=1 \
AUDIO_BUFFER_SIZE=130*1024 CROSS_CORE_HEAP_SIZE=0xf000  \
A2DP_DECODER_CROSS_CORE_USE_HIFI=1 A2DP_DECODER_CROSS_CORE=1 A2DP_AAC_ON=1 \
GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_HIFI=1 GAF_ENCODER_CROSS_CORE_USE_HIFI=1 "

BTH_DECODE_HIFI_DECODER_CFG="${HIFI_DECODE_DECODER_CFG} "

bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID ${BTH_SYS_CFG} \
${BTH_DECODE_HIFI_DECODER_CFG} \
${BTH_CUSTOMER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${LIB_DIR_CFG} \
$gen_lib -j8 all lst "

if [[ $ANC_OPEN == "anc_open" ]];
then
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} "
fi
}

function release()
{
make $bootloader_build
make $bootloader_build OTA_BIN_COMPRESSED=1
make $cp_subsys_build
make $m55c0_build_cmd
make $m55c1_build_cmd

make $bth_build_cmd GEN_LIB=1
make $bth_build_cmd BLE_AUDIO_ENABLED=1 GEN_LIB=1
make $bth_build_cmd BLE_AUDIO_ENABLED=0 GEN_LIB=1

if [[ $CHIPID == "best1700" ]];
then
TARGET_LIST="best1700_ibrt"
fi

}

if [[ $TARGET_CUSTOMER == "hifi_decode_customer" ]];
then
target_info="hifi_decode_customer "
hifi_decode_customer;

elif [[ $TARGET_CUSTOMER == "m55c0_decode_customer" ]];
then
target_info="m55c0_decode_customer "
m55c0_decode_customer;

elif [[ $TARGET_CUSTOMER == "m55c1_decode_customer" ]];
then
target_info="m55c1_decode_customer "
m55c1_decode_customer;

elif [[ $TARGET_CUSTOMER == "cp_decode_customer" ]];
then
target_info="cp_decode_customer "
cp_decode_customer;
fi

if [[ $RELEASE == "release" ]];
then
target_info="release "
release
fi

make $bootloader_build
make $cp_subsys_build
make $m55c0_build_cmd
make $m55c1_build_cmd
make $bth_build_cmd

echo ""
echo "bootloader:"
echo "make $bootloader_build"
echo ""

echo "cp_subsys_build:"
echo "make $cp_subsys_build"
echo ""

echo "target_info: "
echo "$target_info"
echo ""

echo "m55c0_build_cmd: "
echo "make $m55c0_build_cmd"
echo ""

echo "m55c1_build_cmd: "
echo "make $m55c1_build_cmd"
echo ""

echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""


################################### end of build  start ###################################

################################### release script ###################################
if [[ $RELEASE == "release" ]];
then


. `dirname $0`/release/relsw_ibrt_common
fi
################################### end of release script ###################################
