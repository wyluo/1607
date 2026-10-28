rm -rf out/best1607_ibrt
rm -rf out/prod_test
rm -rf out/cp_subsys1
# rm -rf lib/bes

#!/bin/bash
# =====================================================================================
#
# usage:
#   build:      ./tools/cust/build_1702_cmd_09.sh best1702 best1702_ibrt build compress_ota hifi=1 u55_enable=main
#   clean:      ./tools/cust/build_1702_cmd_09.sh best1702 best1702_ibrt clean null
#   release:    ./tools/cust/build_1702_cmd_09.sh best1702 best1702_ibrt release compress_ota hifi=1 u55_enable=main
#
# =====================================================================================

[ -z "$1" ] &&{
    echo USAGE:
    echo "e.g :"
    echo "./tools/build_1607_02_cmd.sh best1607 best1607_ibrt build compress_ota "
    echo ""
    echo "[1]: <Chip>    best1607"
    echo "[2]: <Target>  best1607_ibrt"
    echo "[3]: <Mode>    build / clean / release"
    echo "[4]: <OTA>     compress_ota / null"
    echo "opt: anc_fir_open=1 clean=1 allclean=1 lst=1 tports=1 i2c_debug=1"
    exit
}

[ -z "$2" ] &&{
    echo "The Target is Null !!!"
    exit
}

CHIPID=$1
TARGET_LIST=$2
MODE=$3
COMPRESS_OTA=$4

# parallel jobs for all make stages (all cores by default; cap via env if needed)
BUILD_JOBS=${BUILD_JOBS:-$(nproc)}

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST MODE=$MODE COMPRESS_OTA=$COMPRESS_OTA"

# ------------------------------------------------------------------
CFG_LST=""
CFG_CLEAN=""
CFG_ALLCLEAN=""
CFG_I2C_DEBUG=""
BT_TPORTS_CFG=""

for arg in $*
do
    if [ $arg == "lst=1" ];then
    CFG_LST="all lst"
    fi
    if [ $arg == "i2c_debug=1" ];then
    CFG_I2C_DEBUG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20"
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
    if [ "$arg" == "anc_fir_open=1" ];then
    ANC_FIR_OPEN=1
    fi
    if [ "$arg" == "anc_fir_open=0" ];then
    ANC_FIR_OPEN=0
    fi
done

# ------------------------------------------------------------------
gen_lib=""

if [[ $MODE == "clean" ]];
then
    echo -e "rm old lib"
    rm -rf lib/bes
    rm -rf out
    rm -rf hifi/out
    exit;
elif [[ $MODE == "release" ]];
then
    echo -e "release"
    gen_lib="GEN_LIB=1"
    rm -rf lib/bes
fi

# --------------------------------- OTA ---------------------------------
if [[ $COMPRESS_OTA == "compress_ota" ]];
then
OTA_COPY_OFFSET_CFG="OTA_BOOT_INFO_OFFSET=0x18000 OTA_REBOOT_FLASH_REMAP=0 \
FLASH_REMAP=0 FLASH_SIZE=0x800000 OTA_BOOT_TO_DUAL_CHIP=0 OTA_BIN_COMPRESSED=1 \
SINGLE_WIRE_DOWNLOAD=0 SINGLE_WIRE_UART_PORT=3 \
SYS_AS_MAIN=1 SUBSYS_FLASH_BOOT=1 SINGLE_WIRE_UART_PMU=0 PROGRAMMER_HAL_FULL_INIT=1 "
BTH_OTA_CFG="OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000 BES_OTA=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 "
else
OTA_COPY_OFFSET_CFG="OTA_BOOT_INFO_OFFSET=0x18000 OTA_REBOOT_FLASH_REMAP=0 \
FLASH_REMAP=0 FLASH_SIZE=0x800000 OTA_BOOT_TO_DUAL_CHIP=0 OTA_BIN_COMPRESSED=0 \
SINGLE_WIRE_DOWNLOAD=0 SINGLE_WIRE_UART_PORT=3 \
SYS_AS_MAIN=1 SUBSYS_FLASH_BOOT=1 SINGLE_WIRE_UART_PMU=0 PROGRAMMER_HAL_FULL_INIT=1 "
BTH_OTA_CFG="OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000 BES_OTA=1 OTA_BIN_COMPRESSED=0 FLASH_REMAP=0 "
fi


# ================================ anc_fir_open================================
if ((ANC_FIR_OPEN == 1)); then
#CP1
CP1_MCPP_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS1=1 "
CP1_FIR_ANC_CFG="FIR_ADAPT_ANC_DSP=CP_SUBSYS1 VOICE_ASSIST_FIR_LMS_ENABLED=1 "
CP1_MCX_CFG="MCX_THREAD_STACK_SIZE=4*1024 "
#BTH
BTH_MCPP_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 "
BTH_FIR_ANC_CFG="FIR_ADAPT_ANC_DSP=CP_SUBSYS1 VOICE_ASSIST_FIR_LMS_ENABLED=1 "
else
#CP1
CP1_MCPP_CFG=""
CP1_FIR_ANC_CFG=""
CP1_MCX_CFG=""
#BTH
BTH_MCPP_CFG=""
BTH_FIR_ANC_CFG=""
fi


# ================================build================================

# ota
bootloader_build_cmd="make T=prod_test/ota_copy CHIP=$CHIPID 
${OTA_COPY_OFFSET_CFG}
DEBUG=1 -j40  DEBUG_PORT=1 USE_MEM_CFG=1 MEMMAP_CMD_02=1 BTH_AS_MAIN_MCU=0 COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1 \
$gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN} "



# C2:
CP1_DECODE_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 "
CP1_U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC "

cp_subsys1_build_cmd="make T=cp_subsys1 CHIP=$CHIPID NOAPP=0 NOSTD=0 -j40 \
${CP1_DECODE_CFG} \
${CP1_FIR_ANC_CFG} \
${CP1_MCX_CFG} \
${CP1_MCPP_CFG} \
${CP1_U55_CFG} \
CONFIG_HAVE_CXX=1 VOICE_ASSIST_ANC=M55 FLASH_SIZE=0x400000 USE_MEM_CFG=1 MEMMAP_CMD_02=1 \
${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${gen_lib} "



# C0
BTH_DECODE_CFG="CP_SUBSYS_FLASH_BOOT=1 CP_SUBSYS1_TEST=1 CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1 \
AUDIO_BUFFER_SIZE=130*1024 A2DP_AAC_ON=1 A2DP_LHDC_ON=1 A2DP_LHDC_V3=1 A2DP_LHDCV5_ON=1 "
BTH_BT_CFG="BT_DEVICE_NUM=3 "
BTH_BLE_CFG="BLE=1 HOST_GEN_ECDH_KEY=1 GFPS_ENABLE=1 SWIFT_ENABLE=1 CTKD_ENABLE=1 SPOT_ENABLE=1 "
BTH_DEFAULT_CFG="FLASH_SIZE=0x800000 UTILS_ESHELL_EN=0 SDK=0 SECURE_BOOT=0 BTH_AS_MAIN_MCU=0 NO_PWRKEY=0 \
IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
IBRT_UI_MASTER_ON_TWS_DISCONNECTED=0 POWER_ON_OPEN_BOX_ENABLED=1 FREE_TWS_PAIRING_ENABLED=0 COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1 "
BTH_CUSTOMER_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 VOICE_ASSIST_ANC=M55 NN_KWS=1 SW_IIR_EQ_PROCESS=1 AUDIO_DYNAMIC_EQ=1 \
HW_DAC_DRC=1 HW_DAC_IIR_LIMITER=1 HW_DAC_IIR_EQ_PROCESS=1 SPEECH_RX_NS2FLOAT=1 SPEECH_RX_EQ=1 SPEECH_RX_COMPEXP=1  \
SPEECH_TX_2MIC_PREAF=1 SPEECH_TX_2MIC_NS8=1 BT_HID_DEVICE=1 BT_DIP_SUPPORT=1 SPEECH_TX_THIRDPARTY=1 "
BTH_LEA_CFG="BLE_AUDIO_ENABLED=1 REPORT_EVENT_TO_CUSTOMIZED_UX=1 APP_BLE_BIS_DELEG_ENABLE=1 BLE_AUDIO_TEST_ENABLED=0 "
BTH_CAP_CFG="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=1 CAPSENSOR_SLIDE=1 "

bth_build_cmd="make T=$TARGET_LIST CHIP=$CHIPID -j40 \
${BTH_DECODE_CFG} \
${BTH_BT_CFG} \
${BTH_BLE_CFG} \
${BTH_CAP_CFG} \
${BTH_MCPP_CFG} \
${BTH_LEA_CFG} \
${BTH_CUSTOMER_CFG} \
${BTH_DEFAULT_CFG} \
${BTH_FIR_ANC_CFG} \
AUDIO_DEBUG=0 AUDIO_DEBUG_CMD=0 USE_MEM_CFG=1 MEMMAP_CMD_02=1 HW_AGC=1 \
${BT_TPORTS_CFG} ${CFG_I2C_DEBUG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${gen_lib} "



$bootloader_build_cmd
$cp_subsys1_build_cmd
$bth_build_cmd
echo "---------------------------------"
echo "bootloader_build_cmd:"
echo ${bootloader_build_cmd}
echo ""
echo "cp_subsys1_build_cmd:"
echo ${cp_subsys1_build_cmd}
echo ""
echo "bth_build_cmd:"
echo ${bth_build_cmd}
echo "---------------------------------"

################################### compress OTA ###################################
if [ $COMPRESS_OTA == "compress_ota" ] && [ $MODE != "release" ]; then
./tools/build_compressed_ota.sh out/${TARGET_LIST}/${TARGET_LIST}.bin out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
python ./tools/generate_crc32_of_image.py ./out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
rm crc.bin
rm magic.bin
fi

################################### release ###################################
if [[ "$MODE" == "release" ]]; 
then
    TARGET_NAME="$TARGET_LIST"
    # git clean -d -fx
    DATE=`date +%F | sed 's/-//g'`
    commitid=`git rev-parse --short HEAD`
    . `dirname $0`/../release/relsw_ibrt_common
fi

################################### end of release script ###################################