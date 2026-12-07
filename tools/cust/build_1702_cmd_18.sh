#!/bin/bash
[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/cust/build_1702_cmd_18.sh best1702 best1702_ibrt cp_decode_customer null null null null null compress_ota c0_as_main=1 lea=1

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/cust/build_1702_cmd_18.sh best1702 best1702_ibrt cp_decode_customer null null null release null compress_ota c0_as_main=1 lea=1

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo [1]:"best1702" , is the "<Chip>"
    echo [2]:"best1702_ibrt" , is the "<Target>"
    echo [3]:"hifi_decode_customer/m55c0_decode_customer/m55c1_decode_customer/cp_decode_customer" , is the "<decoder selection>"
    echo [4]:"anc_open" , with param , is the "<anc open or not>"
    echo [5]:"stereo_open" , with param , is the "<stereo open or not, null is TWS default>"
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
# ./tools/cust/build_1702_cmd_17.sh best1702 best1702_ibrt cp_decode_customer null null null null null compress_ota c0_as_main=1 hifi=1

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1702_18"

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST TARGET_CUSTOMER=$TARGET_CUSTOMER ANC_OPEN=$ANC_OPEN STEREO_OPEN=$STEREO_OPEN INCLUDE_FINDMY=$INCLUDE_FINDMY RELEASE=$RELEASE AUTO_TEST=$AUTO_TEST COMPRESS_OTA=$COMPRESS_OTA U55_OPEN=$U55_OPEN"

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
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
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

##################################### built-in mem_cfg patch (client-only) #####################################
# - 跳过本 patch：SKIP_PATCH=1 ./build_1702_cmd_18.sh ...
REPO_ROOT=$(git -C "$(dirname "$0")/../.." rev-parse --show-toplevel)
PATCH_SKIP=${PATCH_SKIP:-${SKIP_PATCH:-0}}
MEMCFG_PATCH_FILE="$(mktemp "${TMPDIR:-/tmp}/bes_memcfg_XXXXXX.diff")"
MEMCFG_PATCH_APPLIED=0

cat > "${MEMCFG_PATCH_FILE}" <<'PATCH_EOF'
diff --git a/config/best1702/mem_cfg.mk b/config/best1702/mem_cfg.mk
--- a/config/best1702/mem_cfg.mk
+++ b/config/best1702/mem_cfg.mk
@@ -186,9 +186,9 @@ KBUILD_CPPFLAGS += \
                         -DSYS_M55C0_DTCM_BASE=0x21000000 \
                         -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                         -DSYS_M55C1_ITCM_BASE=0x01900000 \
-                        -DSYS_M55C1_ITCM_SIZE=0x00040000 \
+                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                         -DSYS_M55C1_DTCM_BASE=0x218E0000 \
-                        -DSYS_M55C1_DTCM_SIZE=0x000E0000 \
+                        -DSYS_M55C1_DTCM_SIZE=0x000C0000 \
                         -DSYS_M55C2_ITCM_BASE=0x01E20000 \
                         -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                         -DSYS_M55C2_DTCM_BASE=0x21CA0000 \
diff --git a/hifi/config/best1702/mem_cfg.mk b/hifi/config/best1702/mem_cfg.mk
--- a/hifi/config/best1702/mem_cfg.mk
+++ b/hifi/config/best1702/mem_cfg.mk
@@ -75,9 +75,9 @@ KBUILD_CPPFLAGS += \
                         -DSYS_M55C0_DTCM_BASE=0x21000000 \
                         -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                         -DSYS_M55C1_ITCM_BASE=0x01900000 \
-                        -DSYS_M55C1_ITCM_SIZE=0x00040000 \
+                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                         -DSYS_M55C1_DTCM_BASE=0x218E0000 \
-                        -DSYS_M55C1_DTCM_SIZE=0x000E0000 \
+                        -DSYS_M55C1_DTCM_SIZE=0x000C0000 \
                         -DSYS_M55C2_ITCM_BASE=0x01E20000 \
                         -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                         -DSYS_M55C2_DTCM_BASE=0x21CA0000 \
PATCH_EOF

restore_memcfg_patch()
{
    if [[ "${MEMCFG_PATCH_APPLIED}" == "1" ]] && [[ -f "${MEMCFG_PATCH_FILE}" ]]; then
        if git -C "${REPO_ROOT}" apply --check --reverse "${MEMCFG_PATCH_FILE}" >/dev/null 2>&1; then
            git -C "${REPO_ROOT}" apply --reverse "${MEMCFG_PATCH_FILE}" \
                && echo "[patch] mem-cfg: restored"
        fi
        rm -f "${MEMCFG_PATCH_FILE}"
    fi
}

if [[ "${PATCH_SKIP}" != "1" ]]; then
    if git -C "${REPO_ROOT}" apply --check --reverse "${MEMCFG_PATCH_FILE}" >/dev/null 2>&1; then
        echo "[patch] mem-cfg: already applied, leave as-is"
        rm -f "${MEMCFG_PATCH_FILE}"
    elif git -C "${REPO_ROOT}" apply --check "${MEMCFG_PATCH_FILE}" >/dev/null 2>&1; then
        git -C "${REPO_ROOT}" apply "${MEMCFG_PATCH_FILE}" || { echo "[patch] mem-cfg: apply FAILED, abort"; rm -f "${MEMCFG_PATCH_FILE}"; exit 1; }
        MEMCFG_PATCH_APPLIED=1
        trap restore_memcfg_patch EXIT
        echo "[patch] mem-cfg: applied"
    else
        echo "[patch] mem-cfg: check FAILED (context mismatch), abort"
        rm -f "${MEMCFG_PATCH_FILE}"
        exit 1
    fi
fi

if ((CFG_HIFI == 1)); then
    HIFI4_DIR=$(cd "$(dirname "$0")/../.."; pwd)/hifi
    echo "enter hifi dir: ${HIFI4_DIR}"
    pushd "${HIFI4_DIR}" > /dev/null || exit 1
    hifi_build_cmd="T=best1702_dsp RMT_TRACE=1 APP_MCPP_CLI=HIFI APP_MCPP_SRV=thirdparty APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1 ${HIFI__DEFAULT_CFG} -j"
    make $hifi_build_cmd || { echo "ERROR: hifi5s build failed"; popd > /dev/null; exit 1; }
    mkdir -p ../out/hifi5s
    cp out/best1702_dsp/best1702_dsp.bin ../out/hifi5s/hifi5s.bin || { echo "ERROR: hifi5s.bin not generated"; popd > /dev/null; exit 1; }
    echo "copy hifi5s.bin to ../out/hifi5s/hifi5s.bin done"
    popd > /dev/null
fi

#MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS=1"
#MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=thirdparty APP_MCPP_M55_CP_SUBSYS1=1"
# MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 APP_MCPP_M55_CP_SUBSYS1=1"


# CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

# CP2_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

# BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP2"

BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=0 BLE_CONNECTION_MAX=3"

BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

BTH_ANC_CFG="ANC_APP=1"

BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

U55_CFG="U55_TEST=1 U55_FRAMEWORK_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

#lhdc v5 192k need CROSS_CORE_HEAP_SIZE=0x41000 or if crash
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 CROSS_CORE_HEAP_SIZE=0x41000 \
IS_AUTOPOWEROFF_ENABLED=0 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 \
NO_WDT=1 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
BT_PAN_SUPPORT=1 UTILS_ESHELL_EN=0 BQB_PROFILE_TEST=1 \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG} ${BTH_HIFI}"

# BT_SOURCE compiles bt_source service (AG app glue e.g. app_hfp_ag_event_callback), BT_HFP_AG_ROLE enables HFP AG role
BTH_HFP_AG_CFG="BT_SOURCE=1 BT_HFP_AG_ROLE=1 BT_A2DP_SINK_SOURCE_BOTH_SUPPORT=1"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

bootloader_build="T=prod_test/ota_copy  DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} $gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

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
BTH_BIS_CFG="APP_BLE_BIS_SRC_ENABLE=1 APP_BLE_BIS_SINK_ENABLE=1 BT_SVC_MODULE_LEA_BC_SRC_ENABLED=1 BT_SVC_LEA_BC_SRC_INPUT_BT=1 AUDIO_OUTPUT_ROUTE_SELECT=1"


function cp_decode_customer()
{
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${CODEC_TYPE_CFG} \
SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}\
${LIB_DIR_CFG} \
${CFG_LEA_CP} \
${CP_HIFI}"
# cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 ${CP1_DEFAULT_CFG} NOSTD=0 NOAPP=0 USE_MEM_CFG=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} -j8"

CP2_CUSTOMER_CFG="${CP2_PSAP_SW_CFG}"
cp_subsys2_build="T=cp_subsys2 CHIP=$CHIPID NOSTD=0 NO_OVERLAY=1 -j8 \
${CP2_CUSTOMER_CFG} \
${CP1_DEFAULT_CFG} M55C3_MAIN_RAM_USE_SYS_RAM=1 CHIP_SUBSYS_M55C3=1 CP_SUBSYS2_TRC_TO_MCU=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}"


bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${BTH_LEA_ENABLE_CFG} \
${BTH_CUSTOMER_CFG} \
${GEMINI_CFG} \
${BTH_DEFAULT_CFG} -j8 \
${BTH_BLE_PRF_CFG} \
${IBRT_RELAY_CFG} \
${BT_TPORTS_CFG} \
${BTH_BIS_CFG} \
${CFG_ENABLE_LEA_BTH}"

ENABLE_288M_FREQ=""
MEM_SET_CFG=""
if [[ $STEREO_OPEN == "stereo_open" ]];
then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET"
FREEMAN_ENABLED_STERO=1
bth_build_cmd="${bth_build_cmd} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET"
else
# TWS (earbuds) product default, refer to the tws cfg of other build scripts
cp_subsys_build="${cp_subsys_build} BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_EARBUDS"
bth_build_cmd="${bth_build_cmd} BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_EARBUDS"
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
${BTH_HFP_AG_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GFPS_CFG} \
${CODEC_TYPE_CFG} \
${USB_CFG} \
${BTH_FIR_ANC_CFG} \
${WSD_CFG} \
${PMU_CFG} \
${REPO_CFG} \
CP_SUBSYS1_TRC_TO_MCU=1 SPEECH_TX_THIRDPARTY=1 -j8 \
${CFG_I2C_DEBUG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${I2C_DEBUG_CFG} ${LIB_DIR_CFG}"

}

if [[ $AUTO_TEST == "auto_test" ]];
then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

function release()
{
bootloader_build="$bootloader_build GEN_LIB=1 -j8"
cp_subsys_build="$cp_subsys_build  GEN_LIB=1 -j8"
cp_subsys1_build="$cp_subsys1_build GEN_LIB=1 -j8"
# make $cp_subsys2_build GEN_LIB=1 -j8
bth_build_cmd="$bth_build_cmd GEN_LIB=1 -j8"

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
