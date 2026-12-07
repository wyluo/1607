#!/bin/bash
# ============================================================================
# build_1702_cmd_19.sh : E26Lite style feature-set build for best1702_ibrt
# 基于	build_1702_cmd_base.sh，显式传参风格：所有功能默认关闭，开启什么必须在命令行传入：
#   1. 基础 TWS(IBRT) + 蓝牙 1 拖 2 (固定 BT_DEVICE_NUM=3)
#   2. BLE / SPP / BT GATT (BLE=1, GATT_OVER_BR_EDR=1, SPP 栈默认编入)
#   3. 通话算法 mic 可配置 (enc=1mic / enc=2mic，不传不开 ENC)
#   4. 基础 ANC (anc_open / anc_fir_open，不传不开 ANC)
#   5. 内置触摸 + 佩戴检测 (capsensor=1)
#   6. Opus 开关 (opus=1/0 控制 SMF_OPUS_ENABLE，参考 cmd_01)
#   7. 第二颗 8MB flash (外挂片接在 FLASH1 控制器) littlefs 文件系统 (multi_flash=1)
#
#
# USAGE:
#   ./tools/cust/build_1702_cmd_19.sh best1702 best1702_ibrt cp_decode_customer
#       anc_open enc=2mic opus=1 capsensor=1 ota=1 compressed_ota=1
#       [release|clean] [lst=1]
# ============================================================================
[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/cust/build_1702_cmd_19.sh best1702 best1702_ibrt cp_decode_customer anc_open enc=2mic opus=1 capsensor=1 ota=1 compressed_ota=1

    echo ""
    echo "**************    release     **************"
    echo ""
    echo ./tools/cust/build_1702_cmd_19.sh best1702 best1702_ibrt cp_decode_customer anc_open enc=2mic opus=1 capsensor=1 ota=1 compressed_ota=1 release

    echo ""
    echo "**************    opt start    **************"
    echo [1]:"best1702" , is the "<Chip>"
    echo [2]:"best1702_ibrt" , is the "<Target>"
    echo [3]:"hifi_decode_customer/m55c0_decode_customer/m55c1_decode_customer/cp_decode_customer" , is the "<decoder selection>"
    echo "[anc_open/anc_fir_open]"   , "ANC on (basic ANC / FIR adaptive ANC), off if not passed"
    echo "[enc=1mic/2mic]"             , "speech algo mic selection (SPEECH_TX_1MIC_NS / SPEECH_TX_2MIC_NS8), off if not passed"
    echo "[micrec=1]"                  , "1-single device recording, 2-dual mic recording (DUAL_MIC_RECORDING), off if not passed"
    echo "[opus=1]"                    , "build with SMF opus enabled (SMF_OPUS_ENABLE=1, cmd_01 style)"
    echo "[opus=0]"                    , "build with SMF opus disabled (SMF_OPUS_ENABLE=0)"

    echo "[capsensor=1]"               , "enable built-in touch + wear detect, off if not passed"
    echo "[multi_flash=1]"             , "enable second 8MB norflash on FLASH1 controller with littlefs (/dev/nor1), off if not passed"
    echo "[eshell=1]"                  , "enable eshell command port (UTILS_ESHELL_EN, UART1@1152000, fs df/mount/ls), off if not passed"
    echo "[ota=1]"                    , "build with ota offset config (default 1, 0 to disable)"
    echo "[compressed_ota=1]"         , "compressed ota with FLASH_REMAP=0 (default 1); 0 = non-compressed FLASH_REMAP=1"
    echo "[release] [clean]"           , "release / clean lib"
    echo "[lst=1]"                     , "build with all lst"

    echo ""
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
RELEASE=$5
[ -z "$RELEASE" ] && RELEASE=null

# 1拖2: connect up to 2 mobile phones
BT_DEVICE_NUM=3
# speech algo mic selection: enc=1mic / enc=2mic
CFG_ENC_MIC_NUM=1
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
# opus recording: 0=off by default, must pass micrec=1/2 to enable
CFG_MICREC_ENABLE=0
# opus switch: opus=1/0 controls SMF_OPUS_ENABLE (cmd_01 style, smf lib chain)
OPUS_CFG=""
# capsensor touch + wear, off by default, enable with capsensor=1
CFG_CAPSENSOR_ENABLE=0
# multi flash (FLASH1 littlefs data disk), off by default, enable with multi_flash=1
CFG_MULTI_FLASH=0
# eshell command port, off by default (best1702_ibrt chain has no default-on), enable with eshell=1
CFG_ESHELL_ENABLE=0
# ota: 1=apply ota offset cfg; compressed_ota: 1=compressed ota (FLASH_REMAP=0)
CFG_OTA_ENABLE=1
CFG_OTA_COMPRESS_ENABLE=1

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
    if [ $arg == "clean=1" ];then
        CFG_CLEAN="clean"
    fi
    if [ $arg == "allclean=1" ];then
        CFG_ALLCLEAN="allclean"
    fi
    if [ "$arg" == "enc=1mic" ];then
        ENC_ALGO_SYS="SPEECH_TX_1MIC_NS=1"
        ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=1 SPEECH_TX_3MIC_NS=0"
        CFG_ENC_MIC_NUM=1
    fi
    if [ "$arg" == "enc=2mic" ];then
        ENC_ALGO_SYS="SPEECH_TX_2MIC_NS8=1"
        ENC_ALGO_M55C1="SPEECH_TX_2MIC_NS8=1 SPEECH_TX_3MIC_NS=0"
        CFG_ENC_MIC_NUM=2
    fi
    if [ "${arg:0:7}" == "micrec=" ];then
        CFG_MICREC_ENABLE="${arg#*=}"
    fi
    if [ "${arg:0:5}" == "opus=" ];then
        OPUS_VAL="${arg#*=}"
        if [ "$OPUS_VAL" == "1" ];then
            OPUS_CFG="SMF_OPUS_ENABLE=1"
        elif [ "$OPUS_VAL" == "0" ];then
            OPUS_CFG="SMF_OPUS_ENABLE=0"
        fi
    fi
    if [ "${arg:0:10}" == "capsensor=" ];then
        CFG_CAPSENSOR_ENABLE="${arg#*=}"
    fi
    if [ "${arg:0:4}" == "ota=" ];then
        CFG_OTA_ENABLE="${arg#*=}"
    fi
    if [ "${arg:0:7}" == "eshell=" ];then
        CFG_ESHELL_ENABLE="${arg#*=}"
    fi
    if [ "${arg:0:12}" == "multi_flash=" ];then
        CFG_MULTI_FLASH="${arg#*=}"
    fi
    if [ "${arg:0:15}" == "compressed_ota=" ];then
        CFG_OTA_COMPRESS_ENABLE="${arg#*=}"
    fi
    if [ $arg == "release" ];then
        RELEASE="release"
    fi
    if [ $arg == "clean" ];then
        RELEASE="clean"
    fi
done

# ANC: off by default, must pass anc_open / anc_fir_open explicitly

#hifi test
# ./tools/cust/build_1702_cmd_19.sh best1702 best1702_ibrt cp_decode_customer null hifi=1

#bes lib dir (independent lib dir for cmd19, do not share with other cmd scripts)
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1702_19"

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST TARGET_CUSTOMER=$TARGET_CUSTOMER ANC_OPEN=$ANC_OPEN RELEASE=$RELEASE"
echo "BT_DEVICE_NUM=$BT_DEVICE_NUM MIC_NUM=$CFG_ENC_MIC_NUM MICREC=$CFG_MICREC_ENABLE OPUS_CFG=\"$OPUS_CFG\" CAPSENSOR=$CFG_CAPSENSOR_ENABLE"

# parallel jobs for all make stages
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
    rm -rf lib/bes/$CHIPID/1702_19
    rm out -rf
    exit;
elif [[ $RELEASE == "release" ]];
then
    echo -e "release"
    gen_lib="GEN_LIB=1"
    rm -rf lib/bes/$CHIPID/1702_19
    # rm out -rf
fi

# ota config: compressed (FLASH_REMAP=0) or non-compressed (FLASH_REMAP=1), refer to cmd_08
if [[ ${CFG_OTA_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_SIZE=0x20000 OTA_BOOT_INFO_OFFSET=0x20000"
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_SIZE=0x20000 OTA_BOOT_INFO_OFFSET=0x20000 DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 SINGLE_WIRE_UART_PORT=1 \
OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="${BTH_OTA_CFG} OTA_BIN_COMPRESSED=1 FLASH_REMAP=0"
else
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=1"
echo "WARNING: compressed_ota=0 needs OTA_REMAP_OFFSET (32K aligned) per flash layout, not configured yet"
fi
fi

for arg in $*
do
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

BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=0 BLE_CONNECTION_MAX=3"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

BTH_ANC_CFG="ANC_APP=1"

BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

# ---- feature: speech algo mic num selection (enc=1mic / enc=2mic) ----
# ENC off by default, must pass enc=1mic / enc=2mic explicitly
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
if [ -z "$ENC_ALGO_SYS" ];then
CFG_ENC="$BECO_CFG_SYS"
else
CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi

# ---- feature: 1 drag 2 / BLE / GATT ----
# BT_DEVICE_NUM=3  : multipoint (1 drag 2), BT_DEVICE_NUM passed in customer cfg
# BLE=1            : BLE enabled (SPP/BT profiles default in stack)
# GATT_OVER_BR_EDR : BT GATT over BR/EDR support
CFG_MULTIPOINT="BT_DEVICE_NUM=${BT_DEVICE_NUM} GATT_OVER_BR_EDR=1"

# ---- feature: capsensor touch + wear detect ----
if [ "$CFG_CAPSENSOR_ENABLE" == 1 ];then
CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=1 CAPSENSOR_TOUCH=1 CAPSENSOR_SLIDE=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

# ---- feature: second nor flash (FLASH1) with littlefs ----
# FLASH1_SIZE enables hal_trace/hal_cmu FLASH1 address range branches,
# NORFLASH1_FS_* registers FLASH1 as MTD /dev/nor1 with 4 x 2MB partitions,
# AOS_FS_ENABLE compiles in services/fs (littlefs mount),
# FLASH1_FS_INIT_ENABLE enables ext-flash open + mount in apps/main
# (apps/main/flash1_fs.c probes FLASH1 first, FLASH2 fallback)
# NOTE: the external die is physically wired to the FLASH1 controller
# (probe result: flash1 id 85-60-17, flash2 id FF-FF-FF), and
# USE_MULTI_FLASH must NOT be passed (it moves system data sections
# to FLASH1 in lds and bricks boot)
if [ "$CFG_MULTI_FLASH" == 1 ];then
BTH_FLASH1_CFG="FLASH1_SIZE=0x800000 NORFLASH1_FS_SIZE=0x800000 NORFLASH1_FS_ADDR=0x34000000 AOS_FS_ENABLE=1 FLASH1_FS_INIT_ENABLE=1"
fi

# ---- feature: eshell command port (UART1@1152000, fs df/mount/ls) ----
# NOTE: config/bt_common/dual_mode_bt.mk (UTILS_ESHELL_EN ?= 1) is only included
# by best1607_tws; best1702_ibrt has no default, must pass explicitly
if [ "$CFG_ESHELL_ENABLE" == 1 ];then
BTH_ESHELL_CFG="UTILS_ESHELL_EN=1 ESHELL_LOCAL_UART=1"
fi

# ---- feature: opus switch (SMF_OPUS_ENABLE, cmd_01 style) ----
# opus=1/0 only drives SMF_OPUS_ENABLE
if [ "$CFG_MICREC_ENABLE" == 1 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 SINGLE_DEVICE_REC=1 RECORDING_USE_OPUS=1"
elif [ "$CFG_MICREC_ENABLE" == 2 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 SINGLE_DEVICE_REC=0 RECORDING_USE_OPUS=1"
else
CFG_MIC_REC=""
fi

#lhdc v5 192k need CROSS_CORE_HEAP_SIZE=0x41000 or if crash
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 CROSS_CORE_HEAP_SIZE=0x41000 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
NO_WDT=1 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
${CFG_MULTIPOINT} ${CFG_CAPSENSOR} ${CFG_MIC_REC} ${OPUS_CFG} ${BTH_ESHELL_CFG} \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG} ${BTH_HIFI} ${BTH_FLASH1_CFG}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy  DEBUG=1 -j${BUILD_JOBS} CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} $gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=DSP"

# GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

CODEC_TYPE_CFG="A2DP_AAC_ON=1 A2DP_SCALABLE_ON=0 A2DP_LDAC_ON=1 A2DP_LHDC_ON=1 A2DP_LHDCV5_ON=1 A2DP_LC3_ON=0 CROSS_CORE_HEAP_SIZE=0x41000"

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
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j${BUILD_JOBS} \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${CODEC_TYPE_CFG} \
SPEECH_LIB=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM $ENC_ALGO_M55C1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} \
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
${CFG_ENABLE_LEA_BTH} \
${CFG_ENC} SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM"

ENABLE_288M_FREQ=""
MEM_SET_CFG=""
if [[ $STEREO_OPEN == "stereo_open" ]];
then
MEM_SET_CFG="${MEM_SET_CFG} VOICE_ASSIST_FIR_LMS_STEREO_TEST=1"
ENABLE_288M_FREQ="${ENABLE_288M_FREQ} AUD_PLL_DOUBLE=1 OSC_26M_X8_ENABLE=1 BBPLL_MHZ=288"
cp_subsys_build="${cp_subsys_build} ${MEM_SET_CFG} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET"
# fir anc on c2
FREEMAN_ENABLED_STERO=1
ANC_ASSIST_SUPPORT_FOUR_REF=1
ANC_ASSIST_SAMPLE_RATE_MAX=32000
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

echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

################################### end of build  start ###################################

if [ "${CFG_OTA_COMPRESS_ENABLE}" == 1 ] && [ "$RELEASE" == "null" ]; then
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
tools/cust/build_1702_cmd_19.sh
EOF
`
"

. `dirname $0`/../release/relsw_ibrt_common
fi
################################### end of release script ###################################
