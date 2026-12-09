#!/bin/bash

help() {
    cat <<'EOF'
USAGE:
./tools/build_1702_ibrt_simple.sh <Chip> <Target> [clean] [release] ...

e.g build   : ./tools/build_1702_ibrt_simple.sh best1702 best1702_ibrt
e.g clean   : ./tools/build_1702_ibrt_simple.sh best1702 best1702_ibrt clean
e.g release : ./tools/build_1702_ibrt_simple.sh best1702 best1702_ibrt release

clean     - Clean the history build files
release   - Release command. Clean lib/bes and rebuild libs (GEN_LIB=1) first, then build normally

dspcore=[m55c1|m55c2|m55c3|hifi] - Select one dsp core
mcpp_enable=1                    - Enable mcpp framework
u55_enable=[main|dsp]            - Enable u55 on ONE core only (main=M55C0,dsp=the dspcore)
psap_enable=1                    - Enable PSAP: app on main + algo on the dspcore (needs dspcore=)
psap_algo=[bes|thirdparty]       - PSAP algorithm (default thirdparty; hifi supports thirdparty only)

EOF
}

clean() {
    echo "clean old build"
    rm -rf ./out ./hifi/out
}

SH_SELF_NAME=$(basename "$0")
SH_DIRECTORY=$(dirname "$0")
PROJECT_LIB_ALIAS_NAME="" # Set manually if needed; leave empty to auto-extract from filename
# Extract lib alias from filename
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

################################### Argument parsing ###################################
POSITIONAL=()
for arg in "$@"; do
    case "$arg" in
        help)        help; exit 0 ;;
        clean)       clean; exit 0 ;;
        *=*)         ;; # key=value options are parsed in the loop below
        *)           POSITIONAL+=("$arg") ;;
    esac
done

CHIPID=${POSITIONAL[0]:-}
TARGET_LIST=${POSITIONAL[1]:-}
[ -z "$CHIPID" ] && { echo "The Chip is Null !!!"; help; exit 1; }
[ -z "$TARGET_LIST" ] && { echo "The Target is Null !!!"; help; exit 1; }

LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

LEA_ENABLE=1
CFG_ENABLE_LEA=""

for arg in "$@"; do
    case "$arg" in
        release)       RELEASE="release" ;;
        mcpp_enable=1) MCPP_CFG=1 ;;
        lea=0)
            LEA_ENABLE=0
            ;;
        lea=1)
            LEA_ENABLE=1
            CFG_ENABLE_LEA="REPORT_EVENT_TO_CUSTOMIZED_UX=1 APP_BLE_BIS_DELEG_ENABLE=1 APP_BLE_BIS_SINK_ENABLE=1 BLE_AUDIO_TEST_ENABLED=0"
            #CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
            ;;
        dspcore=*)     DSP_CORE=${arg#dspcore=} ;;
        u55_enable=*)
            [ -n "$U55_CORE" ] && { echo "ERROR: u55_enable can only be set once"; exit 1; }
            U55_CORE=${arg#u55_enable=} ;;
        psap_enable=1) PSAP_CFG=1 ;;
        psap_algo=*)   PSAP_ALGO=${arg#psap_algo=} ;;
    esac
done

# validate dspcore early: an unknown value silently skips every per-core
# case below and produces a broken build
if [ -n "$DSP_CORE" ]; then
    case "$DSP_CORE" in
        m55c1|m55c2|m55c3|hifi) ;;
        *) echo "ERROR: dspcore=$DSP_CORE is not supported (m55c1|m55c2|m55c3|hifi)"; exit 1 ;;
    esac
fi

################################### Config macros ###################################
# Default multi-core config with M55C0 as the main core
BTH_DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 NO_CP=1 M55_PRIMARY_DSP_TEST=1"

# Basic OTA config
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1 \
SINGLE_WIRE_DOWNLOAD=1 SINGLE_WIRE_UART_PMU=1 SINGLE_WIRE_UART_PORT=2"

# Basic BT/LEA config
BTH_BASE_CFG="BLE=1 BLE_AUDIO_ENABLED=${LEA_ENABLE}"
if [ "$LEA_ENABLE" = "1" ]; then
    BTH_BASE_CFG="${BTH_BASE_CFG} BLE_AUDIO_IS_USE_24_BIT_DEPTH=1"
fi

# Basic system / customer config
BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30 OS_DYNAMIC_MEM_SIZE=0xa000"
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 \
POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 \
AUDIO_DEBUG_CMD=1 OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 \
OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 \
SINGLE_WIRE_DOWNLOAD=1 SINGLE_WIRE_UART_PMU=1 SINGLE_WIRE_UART_PORT=2 \
${LIB_DIR_CFG}"

# Debug CMD
DEBUG_CFG="AUDIO_DEBUG_CMD=1"

# Core bridge config, requires multi-core
COREBRIDGE_CFG="MCX_ENABLE=1 MCX_TARGET_NODE=M55"

U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
U55_DSP_CFG="${U55_CFG} FLASH_SIZE=0x400000 CONFIG_HAVE_CXX=1"
U55_HIFI_CFG="NN_ENABLE=1 NN_MODEL_RAM_LOC=RAM_EXTRA0_DATA_LOC ETHOSU_ARCH=u55 FLASH_SIZE=0x400000 \
ETHOSU_LOG_SEVERITY=ETHOSU_LOG_DEBUG TFLITE_MICRO_ENABLE=1 TFLITE_IF_TEST=1"

PSAP_SW_CFG="PSAP_SW_APP=1"

# ---- Init dsp core customer config ----
CP_SUBSYS_CUSTOMER_CFG=""
CP_SUBSYS1_CUSTOMER_CFG=""
CP_SUBSYS2_CUSTOMER_CFG=""
HIFI_CUSTOMER_CFG=""

# ---- MCPP ----
MCPP_MAIN_CFG=""
if [[ "$MCPP_CFG" == "1" ]]; then
    CP_SUBSYS_CUSTOMER_CFG="${CP_SUBSYS_CUSTOMER_CFG} APP_MCPP_SRV=1 APP_MCPP_CLI=CP_SUBSYS"
    CP_SUBSYS1_CUSTOMER_CFG="${CP_SUBSYS1_CUSTOMER_CFG} APP_MCPP_SRV=1 APP_MCPP_CLI=CP_SUBSYS1"
    CP_SUBSYS2_CUSTOMER_CFG="${CP_SUBSYS2_CUSTOMER_CFG} APP_MCPP_SRV=1 APP_MCPP_CLI=CP_SUBSYS2"
    HIFI_CUSTOMER_CFG="${HIFI_CUSTOMER_CFG} APP_MCPP_SRV=1 APP_MCPP_CLI=HIFI"
    MCPP_MAIN_CFG="APP_MCPP_CLI=M55 APP_MCPP_SRV=1"
    case "$DSP_CORE" in
        m55c1) MCPP_MAIN_CFG="${MCPP_MAIN_CFG} APP_MCPP_M55_CP_SUBSYS=1" ;;
        m55c2) MCPP_MAIN_CFG="${MCPP_MAIN_CFG} APP_MCPP_M55_CP_SUBSYS1=1" ;;
        m55c3) MCPP_MAIN_CFG="${MCPP_MAIN_CFG} APP_MCPP_M55_CP_SUBSYS2=1" ;;
        hifi)  MCPP_MAIN_CFG="${MCPP_MAIN_CFG} APP_MCPP_M55_HIFI=1" ;;
    esac
fi

################################### DSP core build commands (predefined) ################
cp_subsys_cmd="T=cp_subsys CHIP=best1702 NOAPP=0 NOSTD=0 -j8 USE_MEM_CFG=1 M55C0_AS_MAIN_MCU=1 M55_PRIMARY_DSP_TEST=1 \
    TEST_DSP_CORE=M55C1 CHIP_SUBSYS_M55C1=1 MCX_ENABLE=1 CROSS_CORE_CP_SUBSYS=1 CP_SUBSYS_TRC_TO_MCU=1 \
    ${CP_SUBSYS_CUSTOMER_CFG} ${LIB_DIR_CFG}"
cp_subsys1_cmd="T=cp_subsys1 CHIP=best1702 NOAPP=0 NOSTD=0 -j8 USE_MEM_CFG=1 M55C0_AS_MAIN_MCU=1 M55_PRIMARY_DSP_TEST=1 \
    TEST_DSP_CORE=M55C2 CHIP_SUBSYS_M55C2=1 MCX_ENABLE=1 CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 \
    ${CP_SUBSYS1_CUSTOMER_CFG} ${LIB_DIR_CFG}"
cp_subsys2_cmd="T=cp_subsys2 CHIP=best1702 NOAPP=0 NOSTD=0 -j8 USE_MEM_CFG=1 M55C0_AS_MAIN_MCU=1 M55_PRIMARY_DSP_TEST=1 \
    TEST_DSP_CORE=M55C3 CHIP_SUBSYS_M55C3=1 MCX_ENABLE=1 CROSS_CORE_CP_SUBSYS2=1 CP_SUBSYS2_TRC_TO_MCU=1 M55C3_MAIN_RAM_USE_SYS_RAM=1 \
    ${CP_SUBSYS2_CUSTOMER_CFG} ${LIB_DIR_CFG}"

# hifi build command (optional extra: release passes GEN_LIB=1)
hifi_build() {
    local extra="$1"
    cd "hifi"
    hifi_cmd="T=best1702_dsp RMT_TRACE=1 M55C0_AS_MAIN_MCU=1 -j8 MCX_ENABLE=1 M55_PRIMARY_DSP_TEST=1 TEST_DSP_CORE=HIFI \
        ${HIFI_CUSTOMER_CFG} ${LIB_DIR_CFG} ${HIFI_U55_CFG} $extra"
    make $hifi_cmd
    mkdir -p ../out/hifi5s/
    cp out/best1702_dsp/best1702_dsp.bin ../out/hifi5s/hifi5s.bin
    cd "../"
}

if [[ "$DSP_CORE" == "m55c1" ]]; then
    DSP_CFG="${COREBRIDGE_CFG} TEST_DSP_CORE=M55C1 MCX_M55_CP_SUBSYS=1 CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1 APP_DSP_M55=1 NO_CP=0"
elif [[ "$DSP_CORE" == "m55c2" ]]; then
    DSP_CFG="${COREBRIDGE_CFG} TEST_DSP_CORE=M55C2 MCX_M55_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"
elif [[ "$DSP_CORE" == "m55c3" ]]; then
    DSP_CFG="${COREBRIDGE_CFG} TEST_DSP_CORE=M55C3 MCX_M55_CP_SUBSYS2=1 CP_SUBSYS2_TRC_TO_MCU=1 CP2_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS2=1 M55C3_MAIN_RAM_USE_SYS_RAM=1"
elif [[ "$DSP_CORE" == "hifi" ]]; then
    DSP_CFG="${COREBRIDGE_CFG} TEST_DSP_CORE=HIFI MCX_M55_HIFI=1 DSP_HIFI4=1 DSP_COMBINE_BIN=1 DSP_HIFI4_TRC_TO_MCU=1"
fi

################################### Build command assembly ###################################
# Bootloader
bootloader_build="T=prod_test/ota_copy DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${LIB_DIR_CFG}"

# Main core (M55C0) build command
ibrt_cmd="T=$TARGET_LIST CHIP=$CHIPID \
${BTH_DEFAULT_CFG} \
${BTH_BASE_CFG} \
${BTH_SYS_CFG} \
${BTH_CUSTOMER_CFG} \
${DSP_CFG} \
${DEBUG_CFG} \
${MCPP_MAIN_CFG} \
${CFG_ENABLE_LEA} \
-j8"


if [ -n "$U55_CORE" ];then
    if [ "$U55_CORE" == "main" ];then
        U55_HOST_FLAG="U55_AXI_HOST=MAIN"
        ibrt_cmd="${ibrt_cmd} ${U55_CFG}"
    elif [ "$U55_CORE" == "dsp" ];then
        if [ -z "$DSP_CORE" ];then
            echo "ERROR: u55_enable=dsp needs dspcore="
            exit 1
        fi
        U55_HOST_FLAG="U55_AXI_HOST=DSP"
        case "$DSP_CORE" in
        m55c1) cp_subsys_cmd="${cp_subsys_cmd} ${U55_DSP_CFG}" ;;
        m55c2) cp_subsys1_cmd="${cp_subsys1_cmd} ${U55_DSP_CFG}" ;;
        m55c3) cp_subsys2_cmd="${cp_subsys2_cmd} ${U55_DSP_CFG} NN_DATA_RAM_LOC=" ;;
        hifi)  HIFI_CUSTOMER_CFG="${HIFI_CUSTOMER_CFG} ${U55_HIFI_CFG}" ;;
        esac
    else
        echo "ERROR: u55_enable=$U55_CORE is not supported (main/dsp)"; exit 1
    fi
    ibrt_cmd="${ibrt_cmd} ${U55_HOST_FLAG}"
    case "$DSP_CORE" in
        m55c1) cp_subsys_cmd="${cp_subsys_cmd} ${U55_HOST_FLAG}" ;;
        m55c2) cp_subsys1_cmd="${cp_subsys1_cmd} ${U55_HOST_FLAG}" ;;
        m55c3) cp_subsys2_cmd="${cp_subsys2_cmd} ${U55_HOST_FLAG}" ;;
        hifi)  HIFI_CUSTOMER_CFG="${HIFI_CUSTOMER_CFG} ${U55_HOST_FLAG}" ;;
    esac
    echo "u55 on: $U55_CORE (AXI pool -> ${U55_HOST_FLAG#U55_AXI_HOST=})"
fi

################################### PSAP ###################################
if [ -n "$PSAP_ALGO" ] && [ "$PSAP_CFG" != "1" ]; then
    echo "ERROR: psap_algo= needs psap_enable=1"
    exit 1
fi
    if [[ "$PSAP_CFG" == "1" ]]; then
    if [ -z "$DSP_CORE" ]; then
        echo "ERROR: psap_enable=1 needs dspcore= (the psap algo runs on the dsp core)"
        exit 1
    fi
    # default algo is thirdparty; override with psap_algo=bes on the m55
    # dsp cores (hifi only ships the thirdparty algo)
    [ -z "$PSAP_ALGO" ] && PSAP_ALGO="thirdparty"
    if [[ "$DSP_CORE" == "hifi" ]] && [ "$PSAP_ALGO" != "thirdparty" ]; then
        echo "ERROR: hifi only supports psap_algo=thirdparty"
        exit 1
    fi
    # PSAP_SW_ALGO must also reach the main core: apps/psap_sw needs it
    # to define PSAP_SW_THIRDPARTY (psap_sw_bth_send_cmd_to_dsp path)
    PSAP_SW_CFG="${PSAP_SW_CFG} PSAP_SW_ALGO=${PSAP_ALGO}"

    if [[ "$DSP_CORE" != "hifi" ]]; then
        PSAP_SW_CFG="${PSAP_SW_CFG} "
    fi

    PSAP_MAIN_CFG=""
    case "$DSP_CORE" in
        m55c1) PSAP_MAIN_CFG="${PSAP_SW_CFG} DMA_RPC_SVR_CORE=CP"
               cp_subsys_cmd="${cp_subsys_cmd} ${PSAP_SW_CFG}" ;;
        m55c2) PSAP_MAIN_CFG="${PSAP_SW_CFG} DMA_RPC_SVR_CORE=CP1"
               cp_subsys1_cmd="${cp_subsys1_cmd} ${PSAP_SW_CFG}" ;;
        m55c3) PSAP_MAIN_CFG="${PSAP_SW_CFG} DMA_RPC_SVR_CORE=CP2"
               cp_subsys2_cmd="${cp_subsys2_cmd} ${PSAP_SW_CFG}" ;;
        hifi)  PSAP_MAIN_CFG="${PSAP_SW_CFG} DMA_RPC_SVR_CORE=HIFI4"
               HIFI_CUSTOMER_CFG="${HIFI_CUSTOMER_CFG} ${PSAP_SW_CFG}" ;;
    esac

    ibrt_cmd="${ibrt_cmd} ${PSAP_MAIN_CFG}"
    echo "psap on: algo @ $DSP_CORE (algo -> ${PSAP_ALGO}, rpc -> ${PSAP_MAIN_CFG#*DMA_RPC_SVR_CORE=})"
fi

################################### Build execution ###################################
if [[ "$RELEASE" == "release" ]]; then
    echo "release mode: remove old lib"
    LIB_DIR=lib/bes/
    rm -rf "$LIB_DIR"

    make $bootloader_build GEN_LIB=1
    case "$DSP_CORE" in
        m55c1) make $cp_subsys_cmd GEN_LIB=1 ;;
        m55c2) make $cp_subsys1_cmd GEN_LIB=1 ;;
        m55c3) make $cp_subsys2_cmd GEN_LIB=1 ;;
        hifi)  hifi_build GEN_LIB=1 ;;
    esac
    make $ibrt_cmd GEN_LIB=1
fi

make $bootloader_build
case "$DSP_CORE" in
    m55c1) make $cp_subsys_cmd ;;
    m55c2) make $cp_subsys1_cmd ;;
    m55c3) make $cp_subsys2_cmd ;;
    hifi)  hifi_build ;;
esac
make $ibrt_cmd

echo ""
echo "=== Build commands ==="
echo "bootloader : make $bootloader_build"
echo ""
echo "ibrt       : make $ibrt_cmd"
echo ""
case "$DSP_CORE" in
    m55c1) echo "cp_subsys  : make $cp_subsys_cmd" ;;
    m55c2) echo "cp_subsys1 : make $cp_subsys1_cmd" ;;
    m55c3) echo "cp_subsys2 : make $cp_subsys2_cmd" ;;
    hifi)  echo "hifi       : make $hifi_cmd" ;;
esac
echo ""
echo "Build Done."

################################### release script ###################################
if [[ "$RELEASE" == "release" ]]; then
    # git clean -d -fx
    DATE=`date +%F | sed 's/-//g'`
    commitid=`git rev-parse --short HEAD`
    . "$(dirname "$0")/relsw_ibrt_common.sh"
fi
################################### end of release script ###################################
