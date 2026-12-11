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
    echo "./tools/cust/build_1702_cmd_09.sh best1702 best1702_ibrt build compress_ota hifi=1 u55_enable=main"
    echo ""
    echo "[1]: <Chip>    best1702"
    echo "[2]: <Target>  best1702_ibrt"
    echo "[3]: <Mode>    build / clean / release"
    echo "[4]: <OTA>     compress_ota / null"
    echo "opt: hifi=1 u55_enable=[main|dsp|off] mcpp_enable=1 clean=1 allclean=1 lst=1 tports=1 i2c_debug=1"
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

# bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1702_09"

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
CFG_HIFI=0
U55_ENABLE="dsp"    
STEREO_OPEN=1        
ANC_FIR_OPEN=1      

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
    if [ $arg == "hifi=1" ];then
    CFG_HIFI=1
    fi
    if [ "$arg" == "u55_enable=main" ] || [ "$arg" == "u55_enable=dsp" ] || [ "$arg" == "u55_enable=off" ];then
    U55_ENABLE=${arg#u55_enable=}
    fi
    if [ $arg == "mcpp_enable=1" ];then
    MCPP_CFG=1
    fi
    if [ "$arg" == "stereo_open=1" ];then
    STEREO_OPEN=1
    fi
    if [ "$arg" == "stereo_open=0" ];then
    STEREO_OPEN=0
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

OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_SIZE=0x20000 OTA_BOOT_INFO_OFFSET=0x20000"
if [[ $COMPRESS_OTA == "compress_ota" ]];
then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x22000 OTA_BOOT_SIZE=0x20000 OTA_BOOT_INFO_OFFSET=0x20000 DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 SINGLE_WIRE_UART_PORT=1 \
OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
else
BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x22000 OTA_BOOT_INFO_OFFSET=0x20000"
fi

# ================================================================

CP0_DEFAULT_CFG="CHIP_SUBSYS_M55C1=1"
BTH_DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"

BTH_MCX_CFG="MCX_ENABLE=1 MCX_TARGET_NODE=M55 MCX_M55_CP_SUBSYS=1"
CP_MCX_CFG="MCX_ENABLE=1 CROSS_CORE_CP_SUBSYS=1 CP_SUBSYS_TRC_TO_MCU=1"

MCPP_MAIN_CFG=""
CP_MCPP_CFG=""
HIFI_MCPP_CFG=""
if [[ "$MCPP_CFG" == "1" ]];then
    MCPP_MAIN_CFG="APP_MCPP_SRV=1 APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1"
    CP_MCPP_CFG="APP_MCPP_SRV=1 APP_MCPP_CLI=CP_SUBSYS"
    HIFI_MCPP_CFG="APP_MCPP_SRV=1 APP_MCPP_CLI=HIFI"
    if ((CFG_HIFI == 1));then
        MCPP_MAIN_CFG="${MCPP_MAIN_CFG} APP_MCPP_M55_HIFI=1"
    fi
fi


# BT_DEVICE_NUM=2: 双手机连接 → 2路HFP + 2路A2DP + 2路AVRCP, SCO 语音编解码
BTH_BT_CFG="BT_DEVICE_NUM=2 \
HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30"

# ================================ BLE ================================
BTH_BLE_CFG="BLE=1 BLE_AUDIO_ENABLED=0 BLE_CONNECTION_MAX=2 \
BLE_PRF_BATT=1 BLE_PRF_HID=1 BLE_PRF_ANCC=1"

# ================================ PAN ================================
# BT_PAN_SUPPORT: 协议栈 BNEP/PAN(pan_api/bts_panu_api/app_pan)
# NET_LWIP_SUPPORT: LWIP 协议栈(net/lwip_2.1.2), BNEP→netif 桥接
BTH_PAN_CFG="BT_PAN_SUPPORT=1 NET_LWIP_SUPPORT=1"

# ================================ 编解码(C1) ================================

CODEC_TYPE_CFG="A2DP_SBC_ON=1 A2DP_AAC_ON=1 A2DP_SCALABLE_ON=0 A2DP_LDAC_ON=0 A2DP_LHDC_ON=0 A2DP_LHDCV5_ON=0 A2DP_LC3_ON=0"

CP_DECODE_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"

BTH_DECODE_CFG="A2DP_DECODER_CROSS_CORE=1 A2DP_DECODER_CROSS_CORE_USE_M55=1 \
GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1"
# ================================ Opus================================

BTH_VOICE_OPUS_CFG="RECORDING_USE_OPUS=1 SMF_OPUS_ENABLE=1"
# ================================ HiFi 5s ================================

BTH_HIFI_CFG=""
CP_HIFI_CFG=""
HIFI_HIFI_CFG=""
##################################### built-in mem_cfg patch (client-only) #####################################
# - 跳过本 patch：SKIP_PATCH=1 ./build_1702_cmd_09.sh ...
REPO_ROOT=$(git -C "$(dirname "$0")/../.." rev-parse --show-toplevel)
PATCH_SKIP=${PATCH_SKIP:-${SKIP_PATCH:-0}}
MEMCFG_PATCH_FILE="$(mktemp "${TMPDIR:-/tmp}/bes_memcfg_XXXXXX.diff")"
MEMCFG_PATCH_APPLIED=0

cat > "${MEMCFG_PATCH_FILE}" <<'PATCH_EOF'
diff --git a/config/best1702/mem_cfg.mk b/config/best1702/mem_cfg.mk
--- a/config/best1702/mem_cfg.mk
+++ b/config/best1702/mem_cfg.mk
@@ -197,8 +197,9 @@ KBUILD_CPPFLAGS += \
                         -DSYS_HIFI4C0_ITCM_SIZE=0x00020000 \
                         -DSYS_HIFI4C0_DTCM_BASE=0x20B00000 \
                         -DSYS_HIFI4C0_DTCM_SIZE=0x00080000 \
-                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
+                        -DSYS_M55C0_AXI_RAM_BASE=0x02600000 \
+                        -DSYS_M55C0_AXI_RAM_SIZE=0x00100000 \
                         -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                         -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
-                        -DSYS_M55C3_AXI_RAM_BASE=0x02600000 \
+                        -DSYS_M55C3_AXI_RAM_BASE=0x02700000 \
                         -DSYS_M55C3_AXI_RAM_SIZE=0x000C0000
diff --git a/hifi/config/best1702/mem_cfg.mk b/hifi/config/best1702/mem_cfg.mk
--- a/hifi/config/best1702/mem_cfg.mk
+++ b/hifi/config/best1702/mem_cfg.mk
@@ -86,8 +86,9 @@ KBUILD_CPPFLAGS += \
                         -DSYS_HIFI4C0_ITCM_SIZE=0x00020000 \
                         -DSYS_HIFI4C0_DTCM_BASE=0x20B00000 \
                         -DSYS_HIFI4C0_DTCM_SIZE=0x00080000 \
-                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
+                        -DSYS_M55C0_AXI_RAM_BASE=0x02600000 \
+                        -DSYS_M55C0_AXI_RAM_SIZE=0x00100000 \
                         -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                         -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
-                        -DSYS_M55C3_AXI_RAM_BASE=0x02600000 \
+                        -DSYS_M55C3_AXI_RAM_BASE=0x02700000 \
                         -DSYS_M55C3_AXI_RAM_SIZE=0x000C0000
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
    BTH_HIFI_CFG="MCX_M55_HIFI=1 DSP_HIFI4=1 DSP_COMBINE_BIN=1 DSP_HIFI4_TRC_TO_MCU=1 \
APP_MCPP_CLI=M55 APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1"
    CP_HIFI_CFG="MCPP_HIFI_TEST=1"
    HIFI_HIFI_CFG="APP_MCPP_CLI=HIFI APP_MCPP_SRV=thirdparty APP_MCPP_M55_HIFI=1 MCPP_HIFI_TEST=1"
fi


HIFI_CUSTOMER_CFG=""
hifi_build() {
    local extra="$1"
    cd "hifi"
    hifi_build_cmd="T=best1702_dsp RMT_TRACE=1 CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 -j${BUILD_JOBS} \
    MCX_ENABLE=1 ${HIFI_HIFI_CFG} ${HIFI_CUSTOMER_CFG} ${HIFI_MCPP_CFG} ${HIFI_U55_CFG} ${LIB_DIR_CFG} $extra"
    make $hifi_build_cmd || { echo "ERROR: hifi5s build failed"; cd "../"; exit 1; }
    mkdir -p ../out/hifi5s/
    cp out/best1702_dsp/best1702_dsp.bin ../out/hifi5s/hifi5s.bin || { echo "ERROR: hifi5s.bin not generated"; cd "../"; exit 1; }
    echo "copy hifi5s.bin to ../out/hifi5s/hifi5s.bin done"
    cd "../"
}

# ================================ U55 NPU================================
# u55_enable=dsp(默认): U55 AXI HOST=DSP, 挂 C1 编解码核, 固件带 U55_DSP_CFG
# u55_enable=main     : U55 AXI HOST=MAIN, 挂主核
# u55_enable=off      : 不启用
U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
U55_DSP_CFG="${U55_CFG} FLASH_SIZE=0x400000 CONFIG_HAVE_CXX=1"
U55_AXI_HOST_FLAG=""
CP_U55_CFG=""
BTH_U55_CFG=""
HIFI_U55_CFG=""
if [ "$U55_ENABLE" == "dsp" ];then
    U55_AXI_HOST_FLAG="U55_AXI_HOST=DSP"
    CP_U55_CFG="${U55_DSP_CFG} ${U55_AXI_HOST_FLAG}"
    BTH_U55_CFG="${U55_AXI_HOST_FLAG}"
elif [ "$U55_ENABLE" == "main" ];then
    U55_AXI_HOST_FLAG="U55_AXI_HOST=MAIN"
    BTH_U55_CFG="${U55_CFG} ${U55_AXI_HOST_FLAG}"
fi
echo "u55 on: $U55_ENABLE (${U55_AXI_HOST_FLAG:-disabled})"

# ================================================================

BTH_CUSTOMER_CFG="BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET \
IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 \
POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 NO_WDT=1 \
CROSS_CORE_HEAP_SIZE=0x20000 \
APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
${BTH_OTA_CFG} ${BTH_U55_CFG}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"

# ================================build================================
bootloader_build="T=prod_test/ota_copy DEBUG=1 -j${BUILD_JOBS} CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} $gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

# C1:
cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j${BUILD_JOBS} \
${CP_DECODE_CFG} \
${CP0_DEFAULT_CFG} \
${CODEC_TYPE_CFG} \
${CP_MCX_CFG} \
${CP_MCPP_CFG} \
${CP_U55_CFG} \
SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} \
${gen_lib} ${LIB_DIR_CFG}"

# C0
bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID -j${BUILD_JOBS} \
${BTH_DECODE_CFG} \
${BTH_BT_CFG} \
${BTH_BLE_CFG} \
${BTH_PAN_CFG} \
${BTH_MCX_CFG} \
${BTH_CP_SUBSYS_CFG} \
${MCPP_MAIN_CFG} \
${BTH_HIFI_CFG} \
${BTH_VOICE_OPUS_CFG} \
${BTH_CUSTOMER_CFG} \
${BTH_DEFAULT_CFG} \
${CODEC_TYPE_CFG} \
${BT_TPORTS_CFG} \
${CFG_I2C_DEBUG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${gen_lib} ${LIB_DIR_CFG}"

# ================================ stereo_open================================
ENABLE_288M_FREQ=""
MEM_SET_CFG=""
BTH_ANC_CFG="ANC_APP=1"
BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

FREEMAN_ENABLED_STERO=0
ANC_ASSIST_SUPPORT_FOUR_REF=0

if ((STEREO_OPEN == 1)); then
MEM_SET_CFG="${MEM_SET_CFG} VOICE_ASSIST_FIR_LMS_STEREO_TEST=1"
ENABLE_288M_FREQ="${ENABLE_288M_FREQ} AUD_PLL_DOUBLE=1 OSC_26M_X8_ENABLE=1 BBPLL_MHZ=288"
cp_subsys_build="${cp_subsys_build} ${MEM_SET_CFG} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET"
FREEMAN_ENABLED_STERO=1
ANC_ASSIST_SUPPORT_FOUR_REF=1
bth_build_cmd="${bth_build_cmd} ${MEM_SET_CFG} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET"
fi

# ================================ anc_fir_open================================
cp_subsys1_build=""
BTH_FIR_ANC_CFG=""
BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"

if ((ANC_FIR_OPEN == 1)); then
# C2 
CHIP_CFG="CHIP_SUBSYS_M55C2=1"
MCPP_SUBSYS_CFG="CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 \
              CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
cp_subsys1_build="T=cp_subsys1 CHIP=best1702 NOAPP=0 NOSTD=0 -j${BUILD_JOBS} \
ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
ANC_ASSIST_SAMPLE_RATE_MAX=32000 \
FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=M55 CMSIS_M55_LIB=1 DSP_LIB=0 \
$CHIP_CFG \
${MCPP_SUBSYS_CFG} \
${LIB_DIR_CFG} \
${ENABLE_288M_FREQ} \
${MEM_SET_CFG} ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${gen_lib}"

# bth 
BTH_FIR_ANC_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 DEFAULT_USE_DIGMIC=1 \
$MCPP_BTH_CFG \
$BTH_CP_SUBSYS1_CFG \
AUDIO_ANC_TT_HW=1 VOICE_ASSIST_ANC=M55 \
VOICE_ASSIST_FIR_LMS_ENABLED=1 \
ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
ANC_ASSIST_SAMPLE_RATE_MAX=32000 \
FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
AUDIO_DEBUG=0 AUDIO_DEBUG_CMD=1 TRACE_BAUD_RATE=1152000 \
TRACE_BUF_SIZE=50*1024 AUDIO_BUFFER_SIZE=155*124 \
${ENABLE_288M_FREQ} "
bth_build_cmd="${bth_build_cmd} ${BTH_FIR_ANC_CFG}"
fi

echo "stereo_open=$STEREO_OPEN anc_fir_open=$ANC_FIR_OPEN"

# ================================ lib_check ================================
if [ -e "$(dirname "$0")/lib_check.sh" ];then
    source "$(dirname "$0")/lib_check.sh"
    bes_lib_check "bootloader" "${bootloader_build}"
    bes_lib_check "cp_subsys" "${cp_subsys_build}"
    if [ -n "${cp_subsys1_build}" ];then
        bes_lib_check "cp_subsys1" "${cp_subsys1_build}"
    fi
    bes_lib_check "bth" "${bth_build_cmd}"
    bes_lib_check_finish
else
    echo "NOTE: lib_check.sh not found, skip lib pre-check (it is available in rc07_3 SDK)"
fi

# ================================================================
# 1. HiFi 5s 镜像(hifi 目录, 独立 Xtensa 工程, 仅 hifi=1 时构建)
if ((CFG_HIFI == 1)); then
    if [ ! -d "hifi" ];then
        echo "ERROR: hifi=1 but hifi dir not found"
        exit 1
    fi
    hifi_build "$gen_lib ${CFG_CLEAN} ${CFG_ALLCLEAN}"
else
    echo "hifi=1 not set, skip hifi5s build"
fi

# 2. bootloader
make $bootloader_build || { echo "ERROR: bootloader build failed"; exit 1; }

# 3. C1 
make $cp_subsys_build || { echo "ERROR: cp_subsys build failed"; exit 1; }

# 3.5 C2 FIR ANC 
if [ -n "${cp_subsys1_build}" ];then
    make $cp_subsys1_build || { echo "ERROR: cp_subsys1 build failed"; exit 1; }
fi

# 4. C0 
make $bth_build_cmd || { echo "ERROR: bth build failed"; exit 1; }

echo ""
echo "=== Build commands ==="
echo "bootloader :"
echo "make $bootloader_build"
echo ""
echo "cp_subsys(C1 codec) :"
echo "make $cp_subsys_build"
echo ""
if [ -n "${cp_subsys1_build}" ];then
echo "cp_subsys1(C2 fir_anc) :"
echo "make $cp_subsys1_build"
echo ""
fi
echo "hifi5s(CFG_HIFI=$CFG_HIFI) :"
echo "make ${hifi_build_cmd:-skipped}"
echo ""
echo "bth(C0 main) :"
echo "make $bth_build_cmd"
echo ""

################################### compress OTA ###################################
if [ $COMPRESS_OTA == "compress_ota" ] && [ $MODE != "release" ]; then
./tools/build_compressed_ota.sh out/${TARGET_LIST}/${TARGET_LIST}.bin out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
python ./tools/generate_crc32_of_image.py ./out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
rm crc.bin
rm magic.bin
fi

################################### release ###################################
if [[ $MODE == "release" ]];
then
BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_HEADSET"

EXPORT_FILE_DIR="$EXPORT_FILE_DIR
`cat <<-EOF
tools/cust/build_1702_cmd_headset_dev.sh
EOF
`
"

. `dirname $0`/../release/relsw_ibrt_common
fi
