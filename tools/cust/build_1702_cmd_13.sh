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
PROJECT_LIB_ALIAS_NAME="" # Set manually if needed; leave empty to auto-extract from filename

# Default product type (TWS also uses this; stereo_open switches to headset)
BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_EARBUDS"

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


# Default build parameters (shown when no arguments provided)
PROJECT_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=main_core_decoder enc=2mic anc=anc_open interval=5 btramrun=1 stereo_open"
PROJECT_SDK_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=main_core_decoder enc=2mic anc=anc_open interval=5 btramrun=1 stereo_open -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="chip=best1702 tgt=best1702_ibrt decoder=main_core_decoder enc=2mic anc=anc_open interval=5 btramrun=1 stereo_open"

# Show usage when no arguments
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
    printf_align "chip=xxx"                      "build with CHIP=xxx"
    printf_align "tgt=xxx"                       "build with T=xxx"
    printf_align "-r"                            "build with the SDK release"
    printf_align "ota=xxx"                       "build with ota=[ 1 | 0 ] enable or disable"
    printf_align "compressed_ota=xxx"            "build with compress_ota=[ 1 | 0 ] enable or disable"
    printf_align "single_wire_upgrade=xxx"       "build with single_wire_upgrade=[ 1 | 0 ] enable or disable"
    printf_align "lst=1"                         "build with all lst"
    printf_align "decoder=xxx"                   "build with decoder=[ hifi_decode_customer | m55c0_decode_customer | m55c1_decode_customer | cp_decode_customer | main_core_decoder ]"
    printf_align "anc=xxx"                       "build with the anc=[ anc_open | anc_fir_open ]"
    printf_align "stereo_open"                   "build with the headset (stereo) form factor, TWS default"
    printf_align "bis=xxx"                       "build with bis=[ 1 | 0 ], BIS sink (Auracast rx) + source (broadcast), default 1"
    printf_align "findmy"                        "build with the findmy"
    printf_align "auto_test"                     "build with the auto test"
    printf_align "u55=xxx"                       "build with the u55=[ u55_open | u55_subsys_open ]"
    printf_align "ble=1"                         "build with the ble (note: BLE is always enabled, kept for compatibility)"
    printf_align "ble_cnt=xxx"                   "build with the specified ble connection number"
    printf_align "lea=1"                         "build with the le audio (note: LE Audio is always enabled, kept for compatibility)"
    printf_align "ctkd=1"                        "build with the CTKD"
    printf_align "le_low_latency=1"              "build with the le low latency"
    printf_align "kws=1"                         "build with the kws"
    printf_align "capsensor=1"                   "build with capsensor enable"
    printf_align "multilink=xxx"                 "build with multilink=[ 3 | 2 | 1 ], specified the bt connection number"
    printf_align "micrec=xxx"                    "build with micrec=[ 1 | 2 ], 1-single mic recording, 2-dual mic recording"
    printf_align "enc=xxx"                       "build with enc=[ 1mic | 2mic | 3mic ]"
    printf_align "interval=xxx"                  "build with interval=[ 2.5 | 5 | 7.5 ], LE Audio frame duration"
    printf_align "btramrun=1"                    "build with BT RAM run"
    printf_align "hdt=1"                         "build with HDT support"
    printf_align "iap2=1"                        "build with iOS iAP2"
    printf_align "powersave=1"                   "build with BT power save"
    printf_align "vpu_wsd_standalone=1"          "build with VPU WSD standalone"
    printf_align "delay_test=1"                  "build with ISO time check"
    printf_align "rap=xxx"                       "build with rap=[ client | server | both ]"
    printf_align "fs=1"                          "build with file system"
    printf_align "sdk=1"                         "build with SDK tar package"
    printf_align "gen_lib"                       "build with GEN_LIB=1 (generate static libraries)"
    printf_align "aac=xxx"                       "build with aac=[ 1 | 0 ]"
    printf_align "ldac=xxx"                      "build with ldac=[ 1 | 0 ]"
    printf_align "lhdc=xxx"                      "build with lhdc=[ 1 | 0 ]"
    printf_align "tota=xxx"                      "build with tota=[ 0 | 1 ]"
    printf_align "i2c_debug=1"                   "build with i2c debug"
    printf_align "relay=1"                       "build with IBRT relay"
    printf_align "tports=xxx"                    "build with tports=[ 1 | c9 ]"
    printf_align "clean=1"                       "build with clean"
    printf_align "allclean=1"                    "build with allclean"
    printf_align "BLE_PRF=1"                     "build with BLE profiles"
    printf_align "c0_as_main=1"                  "build with M55C0 as main MCU"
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

# OTA related defaults
CFG_OTA_ENABLE=1
CFG_OTA_COMPRESS_ENABLE=1
CFG_SINGLE_WIRE_UPGRADE_ENABLE=1
SINGLE_WIRE_UART_PORT=1

# BLE / LE Audio defaults
CFG_BLE_ENABLE=1
CFG_LEA_ENABLE=1
CFG_GATT_ENABLE=0
CFG_CTKD_ENABLE=0
CFG_LE_LOW_LATENCY_ENABLE=0
BLE_CONNECTION_MAX=3
# BIS (Auracast broadcast) defaults: sink + source both enabled
CFG_BIS_ENABLE=1

# ENC speech encoding defaults
CFG_ENC_MIC_NUM=1
# Default speech algorithm config on M55C1 (all disabled)
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"

# A2DP codec protocol defaults
CFG_AAC_ENABLE=1
CFG_LDAC_ENABLE=1
CFG_LHDC_ENABLE=1

# BT device number
BT_DEVICE_NUM=2

# TOTA
CFG_TOTA_ENABLE=1


# Parameter parsing (key=value style)
for arg in "$@"; do
    case "$arg" in
        chip=*)
        CHIPID="${arg#*=}"
        ;;
        tgt=*)
        TARGET_LIST="${arg#*=}"
        ;;
        # Release mode does not generate lib; use gen_lib parameter to control separately
        -r)
        RELEASE="release"
        ;;
        gen_lib=1)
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
        bis=*)
        CFG_BIS_ENABLE="${arg#*=}"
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
        # IBRT relay
        relay=1)
        IBRT_RELAY_CFG="IBRT_RELAY_ENABLED=1 BT_RAMRUN_NEW=1 IBRT_RELAY_A2DP_ENABLED=1 IBRT_RELAY_SCO_ENABLE=1 IBRT_RELAY_TWS_ENABLE=1"
        ;;
        # BT debug test ports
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
        # BLE Profile service set
        BLE_PRF=1)
        BTH_BLE_PRF_CFG="BLE_PRF_BATT=1 BLE_PRF_HID=1 BLE_PRF_ANCC=1 BLE_HRPS_ENABLE=1 BLE_HRPC_ENABLE=1"
        ;;
        c0_as_main=1)
        CFG_C0_AS_MAIN=1
        ;;
        multilink=*)
        BT_DEVICE_NUM="${arg#*=}"
        ;;
        # Kept for compatibility, BLE is always enabled
        ble=1)
        CFG_BLE_ENABLE=1
        ;;
        ble_cnt=*)
        BLE_CONNECTION_MAX="${arg#*=}"
        ;;
        ctkd=*)
        CFG_CTKD_ENABLE="${arg#*=}"
        ;;
        # Kept for compatibility, LE Audio is always enabled
        lea=*)
        CFG_LEA_ENABLE="${arg#*=}"
        ;;
        le_low_latency=*)
        CFG_LE_LOW_LATENCY_ENABLE="${arg#*=}"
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

        # A2DP codec protocol explicit switches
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
        micrec=*)
        CFG_MICREC_ENABLE="${arg#*=}"
        ;;
        tota=*)
        CFG_TOTA_ENABLE="${arg#*=}"
        ;;

        # LE Audio frame interval
        interval=5)
        CFG_ISO_INTERVAL="LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
        ;;
        interval=7.5)
        CFG_ISO_INTERVAL="BLE_AUDIO_FRAME_DUR_7_5MS=1"
        ;;
        interval=2.5)
        CFG_ISO_INTERVAL="LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AOB_LOW_LATENCY_2_5_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
        ;;

        # BT RAM run
        btramrun=1)
        CFG_BTRAMRUN="BT_RAMRUN_NEW=1"
        ;;

        # HDT high definition audio transport, forces BT RAM run for real-time performance
        hdt=1)
        CFG_HDT="HDT_SUPPORT=1 HDT_LE_SUPPORT=1 HDT_HW_AGC=1 BT_RAMRUN_NEW=1 BT_LOG_POWEROFF=0"
        ;;

        # Latency test
        delay_test=1)
        CFG_LANTENCY="ENABLE_ISO_TIME_CHECK=1"
        ;;

        # iOS iAP2 Apple MFi certified protocol
        iap2=1)
        IAP2_CFG="IOS_IAP2_BLUETOOTH=1 IOS_IAP2_BES_OTA_SUPPORT=1"
        ;;
        powersave=1)
        BT_POWER_SAVE_CFG="BT_POWER_SAVE=1"
        ;;

        # VPU voice wake standalone mode
        vpu_wsd_standalone=1)
        BTH_VPU_WSD_STANDALONE="VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED=1 VOICE_ASSIST_VPU_WSD_STANDALONE=CP_SUBSYS2 ANC_ASSIST_VPU=MIC VOICE_ASSIST_USE_ADCX=2"
        CP2_VPU_WSD_STANDALONE="ANC_ASSIST_VPU=1 CMSIS_M55_LIB=1 CMSIS_NN_M55_LIB=1 DSP_LIB=0 NN_LIB=0 \
        VOICE_ASSIST_VPU_WSD_STANDALONE=CP_SUBSYS2 NOAPP=0 \
        VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED=1"
        ;;
        rap=client)
        BLE_RAP_CLIENT_ENABLED=1
        BLE_RAP_SERVER_ENABLED=0
        ALIAS_NAME=c
        ;;
        rap=server)
        BLE_RAP_CLIENT_ENABLED=0
        BLE_RAP_SERVER_ENABLED=1
        ALIAS_NAME=s
        ;;
        rap=both)
        BLE_RAP_CLIENT_ENABLED=1
        BLE_RAP_SERVER_ENABLED=1
        ALIAS_NAME=b
        ;;
        fs=1)
        FS_CFG="AOS_FS_ENABLE=1 LD_NOSYS_SPEC=1 FS_DEMO=1"
        ;;
        sdk=1)
        CFG_TAR="YES"
        ;;

        # Unknown parameter error
        *)
        echo -e "\nInvalid Parameter!!! -> ${arg}\n"
        continue
        ;;
    esac

    input_param_check "${arg}"
done

# Parameter validation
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
    echo "hifi_decode_customer or m55c0_decode_customer or m55c1_decode_customer or cp_decode_customer or main_core_decoder"
    exit
}

echo "INPUT: $@"
echo "UPPER: $INPUT_CMD"

LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"
CP_PREFIX="out/${TARGET_LIST}/${TARGET_LIST}"

DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

if [ ! -z $RELEASE ] || [ ! -z $CFG_CLEAN ];then
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    rm -f build_err.log
    rm -rf $LIB_DIR
    rm out -rf
fi

# OTA configuration
if [[ ${CFG_OTA_ENABLE} == 1 ]]; then
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1"
BTH_OTA_CFG="BES_OTA=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 COMBO_CUSBIN_IN_FLASH=0 OTA_OVER_TOTA_ENABLED=0 OTA_BIN_COMPRESSED=${CFG_OTA_COMPRESS_ENABLE}"

if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=1
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} DEBUG_PORT=1 OTA_BOOT_TO_DUAL_CHIP=0 OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0"
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=0"
else
BTH_OTA_CFG="${BTH_OTA_CFG} FLASH_REMAP=1"
fi

# Single wire upgrade PMU support
if [[ ${CFG_SINGLE_WIRE_UPGRADE_ENABLE} == 1 ]]; then
SINGLE_WIRE_UART_PORT=2
OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PMU=1"
BTH_OTA_CFG="${BTH_OTA_CFG} SINGLE_WIRE_UART_PMU=1"
fi

OTA_COPY_OFFSET_CFG="${OTA_COPY_OFFSET_CFG} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"
fi

# iAP2 and OTA configuration linkage
if [ ! -z "$IAP2_CFG" ]; then
    if [[ ${CFG_OTA_COMPRESS_ENABLE} == 1 ]]; then
       BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
    else
       BTH_OTA_CFG="OTA_OVER_TOTA_ENABLED=0 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
    fi
fi

# BLE / LE Audio configuration
# CIS (unicast LE Audio) is already covered by BLE_AUDIO_ENABLED=1 (ISO_BEARER_SUPPORT=1)
CFG_BLE="BLE=1 BLE_AUDIO_ENABLED=1 BLE_CONNECTION_MAX=${BLE_CONNECTION_MAX}"

# BIS (Auracast broadcast) configuration
# BIS_SELFSCAN_ENABLED=1             : BIS sink, app-layer scan/sync/receive (Auracast rx)
# BT_SVC_MODULE_LEA_BC_SRC_ENABLED=1 : BIS source, also sets APP_BLE_BIS_SRC_ENABLE=1,
#   BT service heap and ISO buffers (note: it forces PLAYBACK_FORCE_48K=1 on BTH side)
if [ ${CFG_BIS_ENABLE} == 1 ]; then
CFG_BLE="${CFG_BLE} BIS_SELFSCAN_ENABLED=1 BT_SVC_MODULE_LEA_BC_SRC_ENABLED=1"
fi

# LE Audio cross-core codec configuration
CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"

# CTKD
if [ ${CFG_CTKD_ENABLE} == 1 ]; then
CFG_BLE="${CFG_BLE} CTKD_ENABLE=1 IS_CTKD_OVER_BR_EDR_ENABLED=1"
fi

# LE low latency
if [ ${CFG_LE_LOW_LATENCY_ENABLE} == 1 ]; then
CFG_BLE="${CFG_BLE} AOB_LOW_LATENCY_MODE=1 AOB_MOBILE_ENABLED=1"
fi

# ENC speech encoding configuration
if [ ! -z $ENC_ALGO_SYS ];then
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi

# A2DP codec protocol configuration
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

# CAPSENSOR configuration
if [ "$CFG_CAPSENSOR_ENABLE" == 1 ];then
CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=0 CAPSENSOR_TOUCH=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

# Microphone recording
if [ "$CFG_MICREC_ENABLE" == 1 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1 SINGLE_DEVICE_REC=1"
elif [ "$CFG_MICREC_ENABLE" == 2 ];then
CFG_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1 SINGLE_DEVICE_REC=0"
fi

# TOTA configuration
CFG_TOTA="TOTA_v2=${CFG_TOTA_ENABLE}"

# Main MCU configuration
if ((CFG_C0_AS_MAIN == 1)); then
    CP0_DEFAULT_CFG="CHIP_SUBSYS_M55C1=1"
    CP1_DEFAULT_CFG=" "
    CP2_DEFAULT_CFG=" "
    BTH_DEFAULT_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1"
else
    CP0_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C0=1"
    CP1_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    CP2_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1"
    BTH_DEFAULT_CFG="M55C1_AS_MAIN_MCU=1  CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1"
fi

# MCX configuration
MCX_CP_CFG="MCX_ENABLE=1"
MCX_CP1_CFG="MCX_ENABLE=1"
MCX_CP2_CFG="MCX_ENABLE=1"
MCX_BTH_CFG="MCX_ENABLE=1 MCX_TARGET_NODE=M55 MCX_M55_CP_SUBSYS=1"

# MCPP configuration
MCPP_CP_CFG="APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS=1 ${MCX_CP_CFG}"
MCPP_CP1_CFG="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS1=1 ${MCX_CP1_CFG}"
MCPP_CP2_CFG="APP_MCPP_CLI=CP_SUBSYS2 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS2=1 ${MCX_CP2_CFG}"
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 ${MCX_BTH_CFG}"


# PSAP configuration
CP_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty CODEC_LOW_POWER_DAC=1"
CP2_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty CODEC_LOW_POWER_DAC=1"
BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP CODEC_LOW_POWER_DAC=1"

# BTH system configuration
BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1 OS_TASKCNT=30 OS_DYNAMIC_MEM_SIZE=0xa000"

BTH_ANC_CFG="ANC_APP=1"
BTH_ANC_ASSIST_CFG="ANC_ASSIST_ENABLED=1"

# U55 configuration
U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

# Power-on pairing mode: TWS pairing by default; freeman pairing when stereo_open (headset)
POWER_ON_PAIR_CFG="POWER_ON_ENTER_TWS_PAIRING_ENABLED=1"
if [[ $STEREO_OPEN == "stereo_open" ]]; then
POWER_ON_PAIR_CFG="POWER_ON_ENTER_TWS_PAIRING_ENABLED=0 POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=1"
fi

# BTH customer configuration
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 \
IS_AUTOPOWEROFF_ENABLED=0 ${POWER_ON_PAIR_CFG} \
NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
${BTH_PSAP_SW_CFG} ${BTH_OTA_CFG} ${BTH_VPU_WSD_STANDALONE} ${CFG_CAPSENSOR} BT_DEVICE_NUM=${BT_DEVICE_NUM} ${CFG_MIC_REC} ${CFG_TOTA} SINGLE_WIRE_UART_PORT=${SINGLE_WIRE_UART_PORT}"

BTH_CP_SUBSYS_CFG="CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1"
BTH_CP_SUBSYS1_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1"
BTH_CP_SUBSYS2_CFG="CP2_AS_SUBSYS=1 CP_SUBSYS2_TRC_TO_MCU=1 M55C3_MAIN_RAM_USE_SYS_RAM=1 CROSS_CORE_CP_SUBSYS2=1"

# Bootloader build command
bootloader_build="T=prod_test/ota_copy DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${GEN_LIB} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG}"

# Google ecosystem configuration (enabled)
# GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=DSP"
# GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"

# CS_RAP configuration
CS_RAP_CFG="BLE_CS_ENABLED=1 \
BLE_RAP_CLIENT_ENABLED=$BLE_RAP_CLIENT_ENABLED BLE_RAP_SERVER_ENABLED=$BLE_RAP_SERVER_ENABLED \
CS_HEAP_DEBUG=0 "

# ISO INTERSYS configuration
ISO_INTERSYS_CFG="ULL_AUDIO_GPIO_TEST=0 ISO_USE_INTERSYS2=0 NEW_LEA_PLAYER=1"

# Repo info configuration
if [[ $RELEASE == "rel_make" ]]; then
REPO_CFG="NO_REPO_INFO=1"
fi

# USB audio configuration
USB_CFG="USB_AUDIO_16K=1 USB_AUDIO_16BIT=0 USB_AUDIO_32BIT=0 USB_AUDIO_24BIT=1 AUDIO_PLAYBACK_24BIT=1  USB_AUDIO_DYN_CFG=0 USB_AUDIO_48K=1 USB_AUDIO_96K=0 BT_USB_AUDIO_DUAL_MODE=1 USB_AUDIO_PLAY_CHAN=2 \
BTUSB_DUAL_MODE_SUPPORT=1 USB_HID_COMMAND_ENABLE=1 USB_HID_ZOOM_TEST=0 "

# WSD configuration (commented out)
# WSD_CFG="ANC_ASSIST_ENABLED=1 VOICE_ASSIST_ANC=BTH VOICE_ASSIST_STERO_WSD_ENABLED=1"

# I2C debug configuration (commented out)
# I2C_DEBUG_CFG="DEBUG_PORT=2 UART1_IOMUX_INDEX=20 MCU_I2C_SLAVE=1"

# Auto test configuration
if [ ! -z "$AUTO_TEST" ]; then
BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} GPIO_WAKEUP_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
fi

# Decode function 1
function cp_decode_customer()
{
# Speech library standalone build
speech_lib_build="T=noapp_test CHIP=best1702 RTOS=0 COMPILE_ONLY=1 GEN_LIB=1 DSP_LIB=1 SPEECH_LIB=1 multimedia/algorithms/src/speech/src TOOLCHAIN=armclang -j AUDIO_ANC_FIR_HW=1 SPEECH_ARMCC_LIB=1 VOICE_ASSIST_FIR_LMS_ENABLED=0 ${LIB_DIR_CFG}"

# CP subsystem decoder configuration
CP_DECODE_DECODER_CFG="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
A2DP_DECODER_CROSS_CORE_USE_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 LC3_OPT=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM $ENC_ALGO_M55C1"

# BTH main core decode configuration
BTH_DECODE_CP_DECODER_CFG="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 GAF_CODEC_CROSS_CORE=1 \
GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM $ENC_ALGO_M55C1"

CP_CUSTOMER_CFG="${MCPP_CP_CFG} ${CP_PSAP_SW_CFG}"

# CP subsystem build command
cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 \
${CP_DECODE_DECODER_CFG} \
${CP_CUSTOMER_CFG} \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${ISO_INTERSYS_CFG} \
${CFG_A2DP_PROTOCOL} \
SPEECH_LIB=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} \
${LIB_DIR_CFG} ${GEN_LIB} \
${CFG_LEA_CP}"

# CP subsystem 1 build command
cp_subsys1_build="T=cp_subsys1 CHIP=$CHIPID ${MCPP_CP1_CFG} CROSS_CORE_CP_SUBSYS1=1 CHIP_SUBSYS_M55C2=1 CP_SUBSYS1_TRC_TO_MCU=1 ${CP1_DEFAULT_CFG} NOSTD=0 NOAPP=0 USE_MEM_CFG=1 \
${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${LIB_DIR_CFG} ${GEN_LIB} -j8"

# CP subsystem 2 build command
CP2_CUSTOMER_CFG="${CP2_PSAP_SW_CFG} ${CP2_VPU_WSD_STANDALONE}"
CP2_COREBRIDGE_CFG="NOAPP=0 CROSS_CORE_CP_SUBSYS2=1 ${MCPP_CP2_CFG}"
cp_subsys2_build="T=cp_subsys2 CHIP=$CHIPID NOSTD=0 NO_OVERLAY=1 -j8 \
${CP2_CUSTOMER_CFG} \
${LIB_DIR_CFG} ${GEN_LIB} \
${CP1_DEFAULT_CFG} M55C3_MAIN_RAM_USE_SYS_RAM=1 CHIP_SUBSYS_M55C3=1 CP_SUBSYS2_TRC_TO_MCU=1 ${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN}"

# BTH main build command
bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${BTH_DECODE_CP_DECODER_CFG} \
${CFG_BLE} \
${BTH_CUSTOMER_CFG} \
${CS_RAP_CFG} \
${MCPP_BTH_CFG} \
${BTH_ANC_ASSIST_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GEMINI_CFG} \
${GFPS_CFG} \
${CFG_BTRAMRUN} \
${BTH_DEFAULT_CFG} -j8 \
${CFG_I2C_DEBUG} \
${CFG_LST} \
${BTH_BLE_PRF_CFG} \
${CFG_CLEAN} \
${CFG_ALLCLEAN} \
${IBRT_RELAY_CFG} \
${FS_CFG} \
${IAP2_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${CFG_LANTENCY} \
${BT_TPORTS_CFG} \
${LIB_DIR_CFG} ${GEN_LIB} \
${BT_POWER_SAVE_CFG} \
${CFG_ENC} ${CFG_KWS} SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM"

# FindMy configuration
if [[ $INCLUDE_FINDMY == "findmy" ]]; then
FINDMY_FEATURE="FINDMY_ENABLE=1"
bth_build_cmd="${bth_build_cmd} ${FINDMY_FEATURE}"
fi

# Stereo configuration
if [[ $STEREO_OPEN == "stereo_open" ]]; then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT}"
bth_build_cmd="${bth_build_cmd} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT} BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=1"
speech_lib_build="${speech_lib_build} ANC_ASSIST_SUPPORT_FOUR_REF=1 FREEMAN_ENABLED_STERO=1"
fi

# ANC configuration
if [[ $ANC_OPEN == "anc_open" ]]; then
echo "Build Speech LIB"
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55 ${MCPP_CP_CFG} SPEECH_ARMCC_LIB=1"
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} ${BTH_ANC_ASSIST_CFG} VOICE_ASSIST_ANC=M55 "
fi

# U55 configuration
if [[ "${U55_OPEN}" == "u55_open" ]]; then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ "${U55_OPEN}" == "u55_subsys_open" ]]; then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi

# Append BTH common config (only items not already in main bth_build_cmd)
bth_build_cmd="${bth_build_cmd} \
${CFG_A2DP_PROTOCOL} \
${USB_CFG} \
${BTH_FIR_ANC_CFG} \
${WSD_CFG} \
${PMU_CFG} \
${REPO_CFG} \
SPEECH_TX_THIRDPARTY=1 -j8 \
${I2C_DEBUG_CFG} ALLOW_WARNING=1"
}

# Decode function 2
# A2DP decoder runs on main core M55C1, CP subsystem only does voice capture and PSAP
function main_core_decode_customer()
{
# CP subsystem build command (simplified: only PSAP, no speech algo or codec)
cp_subsys_build="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 \
${GEMINI_CFG} \
${CP0_DEFAULT_CFG} \
${CFG_LST} ${CFG_CLEAN} ${CFG_ALLCLEAN} ${CP_PSAP_SW_CFG} \
${LIB_DIR_CFG} ${GEN_LIB}"

# BTH main build command (decoding on main core, speech algo and codec all on BTH)
# APP_DSP_M55=1 is needed: GEMINI_CFG with GSOUND_HOTWORD_ON_CORE=DSP requires dsp_m55 cross-core functions
bth_build_cmd="T=$TARGET_LIST CHIP=$CHIPID  \
${CFG_BLE} \
${BTH_CUSTOMER_CFG} \
${CS_RAP_CFG} \
${MCPP_BTH_CFG} \
${BTH_ANC_ASSIST_CFG} \
${BTH_SYS_CFG} \
${BTH_CP_SUBSYS_CFG} \
${GEMINI_CFG} \
${GFPS_CFG} \
${CFG_BTRAMRUN} \
${BTH_DEFAULT_CFG} APP_DSP_M55=1 -j8 \
${CFG_I2C_DEBUG} \
${CFG_LST} \
${BTH_BLE_PRF_CFG} \
${CFG_CLEAN} \
${CFG_ALLCLEAN} \
${IBRT_RELAY_CFG} \
${FS_CFG} \
${IAP2_CFG} \
${CFG_ISO_INTERVAL} \
${CFG_HDT} \
${CFG_LANTENCY} \
${BT_TPORTS_CFG} \
${LIB_DIR_CFG} ${GEN_LIB} \
${BT_POWER_SAVE_CFG} \
${CFG_ENC} ${CFG_KWS} SPEECH_LIB=1 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$CFG_ENC_MIC_NUM $ENC_ALGO_M55C1"

# Stereo configuration (headset form factor)
if [[ $STEREO_OPEN == "stereo_open" ]]; then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_STEREO=1 FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT}"
FREEMAN_ENABLED_STERO=1
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_ASSIST_CFG} FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT=${BT_SVC_FW_PRODUCT} BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=1"
fi

# ANC configuration
if [[ $ANC_OPEN == "anc_open" ]]; then
cp_subsys_build="${cp_subsys_build} VOICE_ASSIST_ANC=M55 "
bth_build_cmd="${bth_build_cmd} ${BTH_ANC_CFG} ${BTH_ANC_ASSIST_CFG} VOICE_ASSIST_ANC=M55 "
fi

# ANC FIR configuration
if [[ $ANC_OPEN == "anc_fir_open" ]]; then
ANC_ASSIST_SUPPORT_FOUR_REF=1
ANC_ASSIST_SAMPLE_RATE_MAX=32000
CHIP_CFG="CHIP_SUBSYS_M55C2=1"
MCPP_SUBSYS_CFG="CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
MCPP_BTH_CFG="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 \
                CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1"
cp_subsys1_build="T=cp_subsys1 CHIP=best1702 NOAPP=0 NOSTD=0  \
    $CHIP_CFG M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 \
    $MCPP_SUBSYS_CFG \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=$ANC_ASSIST_SAMPLE_RATE_MAX \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=BTH\
    ${LIB_DIR_CFG} ${GEN_LIB}"
#bth
BTH_FIR_ANC_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 DEFAULT_USE_DIGMIC=1 \
    $MCPP_BTH_CFG \
    AUDIO_DEBUG_CMD=1 \
    M55C1_AS_MAIN_MCU=1 CHIP_DMA_CFG_IDX=1 CHIP_SUBSYS_M55C1=1 \
    AUDIO_ANC_TT_HW=1 VOICE_ASSIST_ANC=BTH \
    VOICE_ASSIST_FIR_LMS_ENABLED=1 \
    ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF \
    ANC_ASSIST_SAMPLE_RATE_MAX=$ANC_ASSIST_SAMPLE_RATE_MAX \
    FREEMAN_ENABLED_STERO=$FREEMAN_ENABLED_STERO \
    AUDIO_DEBUG=0 AUDIO_DEBUG_CMD=1 TRACE_BAUD_RATE=1152000 \
    TRACE_BUF_SIZE=50*1024 AUDIO_BUFFER_SIZE=150*124"
fi

# U55 configuration
if [[ "${U55_OPEN}" == "u55_open" ]]; then
bth_build_cmd="${bth_build_cmd} ${U55_CFG}"
fi

if [[ "${U55_OPEN}" == "u55_subsys_open" ]]; then
cp_subsys_build="${cp_subsys_build} ${U55_CFG}"
fi

# Append BTH common config (only items not already in main bth_build_cmd)
bth_build_cmd="${bth_build_cmd} \
${CFG_A2DP_PROTOCOL} \
${USB_CFG} \
${BTH_FIR_ANC_CFG} \
${WSD_CFG} \
${PMU_CFG} \
${REPO_CFG} \
SPEECH_TX_THIRDPARTY=1 -j8 \
${I2C_DEBUG_CFG} ALLOW_WARNING=1"
}

# Select decode function based on decoder parameter
if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]]; then
cp_decode_customer;
elif [[ $TARGET_CUSTOMER == "main_core_decoder" ]]; then
main_core_decode_customer;
fi

# Build execution
make $bootloader_build

# speech_lib only built in cp_decode_customer mode
if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]]; then
make $speech_lib_build
fi

make $cp_subsys_build
make $bth_build_cmd

# Build info output
echo ""
echo "target_info:"
echo "$TARGET_CUSTOMER"
echo ""
echo "bootloader:"
echo "make $bootloader_build"
echo ""

if [[ $TARGET_CUSTOMER == "cp_decode_customer" ]]; then
echo "speech_lib_build:"
echo "make $speech_lib_build"
echo ""
fi

echo "cp_subsys_build:"
echo "make $cp_subsys_build"
echo ""

echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

if [ ! -z "$ALIAS_NAME" ]; then
cp -v ${CP_PREFIX}.bin ${CP_PREFIX}_${ALIAS_NAME}.bin;
fi

# Compressed OTA post-processing (only when not release mode and compressed OTA enabled)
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

# Release packaging
if [[ "${RELEASE}" == "release" ]] || [[ "${CFG_TAR}" == "YES" ]]; then
# Add current build script to export list
EXPORT_FILE_DIR="$EXPORT_FILE_DIR
`cat <<-EOF
tools/cust/${SH_SELF_NAME}
EOF
`
"

. `dirname $0`/../release/relsw_ibrt_common
fi
# =============================================================================
# End of build script
# =============================================================================
