
#!/bin/bash
export CROSS_COMPILE="ccache arm-none-eabi-"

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
PROJECT_LIB_ALIAS_NAME="" # Specify your library alias here. If none is provided, it will be extracted from the current shell file.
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

TARGET_NAME="ohos_best1700"
TARGET_NAME2="prod_test/ota_copy"
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`
CHIPID=best1700
TARGET_LIST=ohos_best1700

PROJECT_BUILD_PARAMETERS="m55c1_decode=1 enc=1mic anc=1 usbaudio=1 ota=1 compress_ota=1"
PROJECT_SDK_BUILD_PARAMETERS="m55c1_decode=1 enc=1mic anc=1 usbaudio=1 ota=1 compress_ota=1 -r"
PROJECT_CUSTOM_BUILD_PARAMETERS="m55c1_decode=1 enc=1mic anc=1 usbaudio=1 ota=1 compress_ota=1 sdk=1"

[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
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
    printf_align "evb=hp-y9",       "if build 2800hp-y9 (default); evb support(bp, bp1.1, hp, hp-y9/a9) "evb=bp1.1" if build 2800BP compatible with v1.1 old evb"
    printf_align "conn=1",          "build with wifi connectivity image"
    printf_align "bthmain=1",       "build with bth as main cpu"
    printf_align "eshell=1",        "build with eshell supported"
    printf_align "coex=1",          "build with wifi bt coex supported"
    printf_align "bt_native=1",     "build with bt supported"
    printf_align "p2p=1",           "build with p2p supported"
    printf_align "ap=1",            "build with ap supported"
    printf_align "lowpwr=1",        "build with wifi low tx output power"
    printf_align "sleep=1",         "build with wifi sleep function"
    printf_align "pdsleep=1",       "build with wifi pdsleep function"
    printf_align "xplay=1",         "build with wifi audio xplay"
    printf_align "xplay=v2",        "build with wifi audio xplay version2"
    printf_align "xplay_dongle=1",  "build with wifi audio xplay usb dongle"
    printf_align "anc=1",           "build with anc enable"
    printf_align "enc=3mic",        "build with enc=1mic/2mic/3mic/, enable enc 1/2/3mic algo,"
    printf_align "msd=1",           "build with usb msd funtion enable test"
    printf_align "eqdiv=1",         "build with EQ frequency division enable"
    printf_align "i2s=1",           "build with i2s enable"
    printf_align "adc_i2s=1",       "build with I2S_PLAYBACK_USE_ADCX, DAC MIX->ADC->I2S Out, mutually exclusive with i2s=1"
    printf_align "capsensor=1",     "build with capsensor enable"
    printf_align "ota=1",           "build with bes ota function enable"
    printf_align "ldhc=1",          "build with LDHC enable"
    printf_align "m55c1_decode=1",  "build with m55 c1 a2dp/lc3 decode"
    printf_align "hifi_decode=1",   "build with hifi4 a2dp/lc3 decode"
    printf_align "-r",              "build with release"
    printf_align "sdk=1",           "build with customer only"
    printf_align "clean",           "build with clean"
    printf_align "lst=1",           "build with all lst"
    printf_align "sign=1"           "build with enable secure boot"
    printf_align "lea=1"            "build with le audio"
    printf_align "psap=1"           "build with psap enable"
    printf_align "usbaudio=1"       "build with usbaudio enable"
    printf_align "hwencrypt=1"      "build witch hardware encryption,use shanghai hw encryption"
    printf_align "bthcore=1"        "build with bthc0 enable"
    printf_align "blewifi=1"        "build with ble wifi config enable"
    printf_align ""
    printf_align " ************ Start ************ "
    printf_align "FREEMAN_ENABLED_STERO=1 in target.mk if wanna enable stereo"
    printf_align " ************ End   ************ "
    printf_align "**************    end    **************"
    printf_align ""

    exit
}
# build param:
# default settings:
# evb (bp, bp1.1, hp, hp_y9, hp_a9)
EVB=hp_a9
# conn=0
CONN=0
# bthmain=0
BTH_AS_MAIN_MCU=0
CHIP_SUBSYS=
# eshell=1
UTILS_ESHELL_EN=1
# p2p=0
P2P_MODE_SUPPORT=0
# ap=1
AP_MODE_SUPPORT=1
# coex=1
WIFI_BT_COEX_SUPPORT=1
# bt_native=1
BT_NATIVE_SUPPORT=1
UTILS_ESHELL_BT_TEST=1
# lowpwr=0
WIFI_LOWER_POWER_MODE=0
# sleep=0, pdsleep=0
WIFI_SLEEP_ENABLE=0
WIFI_PD_SLEEP=0
# MBEDTLS
NET_MBEDTLS_SUPPORT=1;
# ble wifi config
BLE_WIFI=0
BLE_WIFI_SRV_ENABLED=0
# wifi bt coex version
WIFI_BT_COEX_VER=2
# wifi srrc
WIFI_SRRC_EN=1


GEN_LIB=0
SDK=0
ANC_APP=0
NET=1
I2S_CFG="AF_DEVICE_I2S=0 PLAYBACK_USE_I2S=0 CAPTURE_USE_I2S=0"
FLASH_SIZE=0x800000
SECURE_BOOT=0
MIC_NUM=1
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
XPLAY_FRAMEWORK=1
XPLAY_ADHOC_SUPPORT=1
USB_AUDIO_SUPPORT=1

# upper parmaters will build in , easy to input some cmd
input_param_check() {
    param="$1"
    first_letter="${param:0:1}"
    if [[ $first_letter =~ [A-Z] ]]; then
        INPUT_CMD="$INPUT_CMD $1"
    fi
}

for arg in $*
do
    if [ $arg == "evb=bp" ];then
        EVB=bp
    fi
    if [ $arg == "evb=bp1.1" ];then
        EVB=bp1.1
    fi
    if [ $arg == "evb=hp" ];then
        EVB=hp
    fi
    if [ $arg == "evb=hp_y9" ];then
        EVB=hp_y9
    fi
    if [ $arg == "conn=1" ];then
        CONN=1
    fi
    if [ $arg == "bthmain=1" ];then
        BTH_AS_MAIN_MCU=1
        CHIP_SUBSYS=BTH
    fi
    if [ $arg == "eshell=0" ];then
        UTILS_ESHELL_EN=0
    fi
    if [ $arg == "coex=0" ];then
        WIFI_BT_COEX_SUPPORT=0
    fi
    if [ $arg == "bt=0" ];then
        BT_NATIVE_SUPPORT=0
        WIFI_BT_COEX_SUPPORT=0
        UTILS_ESHELL_BT_TEST=0
    fi
    if [ $arg == "p2p=1" ];then
        P2P_MODE_SUPPORT=1
        AP_MODE_SUPPORT=1
    fi
    if [ $arg == "ap=1" ];then
        AP_MODE_SUPPORT=1
    fi
    if [ $arg == "lowpwr=0" ];then
        WIFI_LOWER_POWER_MODE=0
    fi
    if [ $arg == "sleep=1" ];then
        WIFI_SLEEP_ENABLE=1
    fi
    if [ $arg == "pdsleep=1" ];then
        WIFI_SLEEP_ENABLE=1
        WIFI_PD_SLEEP=1
    fi
    if [ $arg == "capsensor=1" ];then
        CAPSENSOR_ENABLE=1
    fi
    if [ $arg == "msd=1" ];then
        USB_MSD=1
    fi
    if [ $arg == "mtp=1" ];then
        USB_MTP=1
    fi
    if [ $arg == "xplay=1" ];then
        XPLAY_SUPPORT=1
    fi
    if [ $arg == "xplay=v2" ];then
        XPLAY_SUPPORT=1
        XPLAY_VERSION=v2
    fi
    if [ $arg == "xplay_dongle=1" ];then
        XPLAY_DONGLE=1
    fi
    if [ $arg == "xplay_framework=0" ];then
        XPLAY_FRAMEWORK=0
    fi
    if [ $arg == "xplay_adhoc=1" ];then
        XPLAY_ADHOC_SUPPORT=1
    fi
    if [ $arg == "airplay=1" ];then
        AIRPLAY_SUPPORT=1
    fi
    if [ $arg == "anc=1" ];then
        ANC_APP=1
    fi
    if [ $arg == "enc=1mic" ];then
        ENC_ALGO_SYS="SPEECH_TX_1MIC_NS=1"
        ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=1 SPEECH_TX_3MIC_NS=0"
        MIC_NUM=1
    fi
    if [ $arg == "enc=2mic" ];then
        ENC_ALGO_SYS="SPEECH_TX_2MIC_NS8=1"
        ENC_ALGO_M55C1="SPEECH_TX_2MIC_NS8=1 SPEECH_TX_3MIC_NS=0"
        MIC_NUM=2
    fi
    if [ $arg == "enc=3mic" ];then
        ENC_ALGO_SYS="SPEECH_TX_3MIC_NS=1"
        ENC_ALGO_M55C1="SPEECH_TX_3MIC_NS=1"
        MIC_NUM=3
    fi
    if [ $arg == "eqdiv=1" ];then
        EQ_DIV="IIR_EQ_PROCESS_LR_2CH=1"
    fi
    if [ $arg == "i2s=1" ];then
        I2S_CFG="AF_DEVICE_I2S=1 PLAYBACK_USE_I2S=1 CAPTURE_USE_I2S=1"
    fi
    if [ $arg == "adc_i2s=1" ];then
        I2S_CFG="I2S_PLAYBACK_USE_ADCX=ADC3 AF_DEVICE_I2S=1 PLAYBACK_USE_I2S=0 CAPTURE_USE_I2S=0 I2S0_IOMUX_INDEX=45"
    fi
    if [ $arg == "bttest=1" ];then
        CFG_BTRXCMD="AUDIO_DEBUG_CMD=1 APP_TRACE_RX_ENABLE=1 BT_DEBUG_TPORTS=0xb1b1"
    fi
    if [ $arg == "ota=1" ];then
        BES_OTA=1
    fi
    if [ $arg == "compress_ota=1" ];then
        COMPRESS_OTA=1
    fi
    if [ $arg == "wifiota=ab" ];then
        BES_OTA_WIFI=AB
    fi
    if [ $arg == "wifiota=mainmini" ];then
        BES_OTA_WIFI=MAINMINI
    fi
    if [ $arg == "net=0" ];then
        NET=0
    fi
    if [ $arg == "lhdc=1" ];then
        CFG_LHDC="A2DP_LHDC_ON=1 A2DP_LHDC_V3=1 A2DP_LHDCV5_ON=1"
    fi
    if [ $arg == "ldac=1" ];then
        CFG_LDAC="A2DP_LDAC_ON=1"
    fi
    if [ $arg == "m55c1_decode=1" ];then
        M55C1_DECODE=1
        # BECO_CFG_SYS=""
    fi
    if [ $arg == "hifi_decode=1" ];then
        HIFI_DECODE=1
        CFG_LEA_HIFI="BLE_AUDIO_ENABLED=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_HIFI=1 GAF_ENCODER_CROSS_CORE_USE_HIFI=1"
    fi
    if [ $arg == "lea=1" ];then
        CFG_ENABLE_LEA="BLE_AUDIO_ENABLED=1 REPORT_EVENT_TO_CUSTOMIZED_UX=1 APP_BLE_BIS_DELEG_ENABLE=1 BLE_AUDIO_TEST_ENABLED=0"
        CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
    fi
    if [ $arg == "rec=1" ];then
        CFG_DUAL_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1"
    fi
    if [ $arg == "usbaudio=1" ];then
        USB_AUDIO_CFG="BTUSB_DUAL_MODE_SUPPORT=1 USB_AUDIO_DYN_CFG=1 USB_AUDIO_48K=1 USB_AUDIO_24BIT=1 USB_AUDIO_SEND_24BIT=1 USB_AUDIO_96K=1 USB_AUDIO_CDC_COMPOSITE=0"
    fi
    if [ $arg == "hwencrypt=1" ];then
        HW_ENCRY_CFG="SHANHAI_MBEDTLS_SUPPORT=1 MBEDTLS_CONFIG_FILE=config-shanhai-net.h SHANHAI_WAIT_SEM=1 NET_MBEDTLS_SUPPORT=0"
        NET_MBEDTLS_SUPPORT=0
    fi
    if [ $arg == "bthcore=1" ];then
        BTHCORE_CFG="BT_HOST=1 BTH_TRC_TO_SYS=1"
        BTHCORE=1
    fi
    if [ $arg == "blewifi=1" ];then
        BLE_WIFI=1
        BLE_WIFI_SRV_ENABLED=1
    fi
    if [ $arg == "coex=1" ];then
        WIFI_BT_COEX_VER=1
    fi
    if [ $arg == "-r" ];then
        RELEASE=1
        GEN_LIB=1
    fi
    if [ $arg == "clean" ];then
        BUILD_CLEAN=1
    fi
    if [ $arg == "sdk=1" ];then
        SDK=1
    fi
    if [ $arg == "lst=1" ];then
        CFG_LST="all lst"
    fi
    if [ $arg == "sign=1" ];then
        SECURE_BOOT=1
    fi
    if [ $arg == "psap=1" ];then
        PSAP_SW_APP=1
    fi
    if [ $arg == "malinker=1" ];then
        MALINKER_ENABLE=1
        M55C1_DECODE=1
        USB_MSD=1
    fi
    if [ $arg == "user=1" ];then
        USER_ENABLE=1
    fi
    input_param_check "$arg"
done

echo "INPUT: $@"
echo "UPPER: $INPUT_CMD"

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/${CHIPID}/${PROJECT_LIB_ALIAS_NAME}"

if [ $EVB == bp ];then
    CFG_EVB="WIFI_ANA_YB_CFG=0 WIFI_RF_SW_IO_SELECT=2"
fi
if [ $EVB == bp1.1 ];then
    CFG_EVB="WIFI_ANA_YB_CFG=0 WIFI_RF_SW_IO_SELECT=2 WIFI_ANA_BP_CFG=1"
fi
if [ $EVB == hp ] || [ $EVB == yp ];then
    CFG_EVB="WIFI_ANA_YB_CFG=1 WIFI_RF_SW_IO_SELECT=1"
fi
if [ $EVB == hp_y9 ] || [ $EVB == hp_a9 ];then
    CFG_EVB="WIFI_ANA_YB_CFG=1 WIFI_RF_SW_IO_SELECT=1"
fi
if [ $EVB == hp_a9 ];then
    FLASH_SIZE=0x1000000
fi

# WIFI
if [ $NET == 1 ];then
    CFG_WIFI="FW_LOG_DISABLE=0 RF_DIG_GAIN_USED=1 WIFI_RAND_MAC=0 WIFI_HIGH_PERFORMANCE_MODE=0
    WIFI_SLEEP_ENABLE=$WIFI_SLEEP_ENABLE WIFI_PD_SLEEP=$WIFI_PD_SLEEP WIFI_LOWER_POWER_MODE=$WIFI_LOWER_POWER_MODE
    AP_MODE_SUPPORT=$AP_MODE_SUPPORT P2P_MODE_SUPPORT=$P2P_MODE_SUPPORT WIFI_COUNTRY_CODE=WW WIFI_DIAG=1 BLE_WIFI=$BLE_WIFI BLE_WIFI_SRV_ENABLED=$BLE_WIFI_SRV_ENABLED
    WIFI_SRRC_EN=$WIFI_SRRC_EN"
else
    CFG_WIFI="NET=0"
    WIFI_BT_COEX_SUPPORT=0
fi

if [ ! -z $M55C1_DECODE ];then
    SYS_CFG_M55C1_DECODE="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 SPEECH_ALGO_DSP=CP_SUBSYS"
    M55C1_CFG_DECODE="A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 A2DP_AAC_ON=1 $CFG_LDAC $CFG_LHDC BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1
    APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=bes APP_MCPP_M55_CP_SUBSYS=1 SPEECH_ALGO_DSP=thirdparty SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$MIC_NUM $ENC_ALGO_M55C1"
fi

if [ ! -z $PSAP_SW_APP ];then
    SYS_PSAP_SW_CFG="PSAP_SW_APP=1 CHIP_DMA_CFG_IDX=3 BTH_AS_MAIN_MCU=0 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP"
    M55C1_CFG_PSAP="PSAP_SW_APP=1 CHIP_DMA_CFG_IDX=3 BTH_AS_MAIN_MCU=0 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=CP"
fi

if [ ! -z $M55C1_DECODE ] || [ ! -z $PSAP_SW_APP ];then
    SYS_BUILD_M55C1_CFG="CHIP_HAS_CP=1 CROSS_CORE_HEAP_SIZE=0x21000 CP_SUBSYS_TRC_TO_MCU=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1
    APP_CUST_IPC=1 $SYS_CFG_M55C1_DECODE $SYS_PSAP_SW_CFG CROSS_CORE_CP_SUBSYS=1"
    M55C1_CMD_CFG="USE_MEM_CFG=1 CHIP=best1700 NOAPP=0 NOSTD=0 CP_SUBSYS_TRC_TO_MCU=1 TRACE_CPU_IDLE_OUTPUT=1 APP_RPC_MCU_CP_EN=1
    APP_RPC_BTH_M55_EN=1 APP_CUST_IPC=1 ${CFG_LST} GEN_LIB=$GEN_LIB $M55C1_CFG_PSAP ${LIB_DIR_CFG}"
    BUILD_M55C1_CMD="make -j8 T=cp_subsys $M55C1_CMD_CFG $M55C1_CFG_DECODE"
fi

if [ ! -z $BTHCORE ];then
    BUILD_BTHCORE_CMD="make -j8 T=bth_core CHIP=best1700 BTH_TRC_TO_SYS=1 NOSTD=0 NOAPP=1"
fi

if [ ! -z $HIFI_DECODE ];then
    CFG_HIFI_DECODE="DSP_HIFI4=1 A2DP_DECODER_CROSS_CORE_USE_HIFI=1 A2DP_DECODER_CROSS_CORE=1 A2DP_AAC_ON=1
    HOST_GEN_ECDH_KEY=1 CROSS_CORE_HEAP_SIZE=0xF000 CP_SUBSYS_TRC_TO_MCU=1 GAF_CODEC_CROSS_CORE=1
    GAF_DECODER_CROSS_CORE_USE_HIFI=1 GAF_ENCODER_CROSS_CORE_USE_HIFI=1 BLE=1 BLE_AUDIO_ENABLED=1 APP_RPC_M55_DSP_EN=1 APP_RPC_ENABLE=1"
    BUILD_HIFI_CMD="make -j8 T=best1700_dsp DEBUG=1 BTH_AS_MAIN_MCU=0 MM_ENABLED=1 APP_RPC_ENABLE=1 ${CFG_LST}
    A2DP_DECODER_CROSS_CORE_USE_HIFI=1 A2DP_DECODER_CROSS_CORE=1 AUDIO_BUFFER_SIZE=200*1024 MM_AUDIO_ENABLED=1
    HIFI_DSP_LIB=0 GAF_CODEC_CROSS_CORE=1 TRACE_BAUD_RATE=1152000 HIFI_ON_RC07=1 GAF_DECODER_CROSS_CORE_USE_HIFI=1
    GAF_ENCODER_CROSS_CORE_USE_HIFI=1 A2DP_AAC_ON=1 GEN_LIB=$GEN_LIB MM_PROJECT=local_playlist MM_PLATFORM=hifi4 MM_CORE=hifi4 SMF=1 AAC_MCP1_ONLY=1 ${LIB_DIR_CFG}"
fi

# BT
if [ $BT_NATIVE_SUPPORT == 1 ];then
    CFG_BT="BT_NATIVE_SUPPORT=$BT_NATIVE_SUPPORT BT_DAC_WORKAROUND=1 IBRT=1 IBRT_UI=1 POWER_ON_OPEN_BOX_ENABLED=0
    POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 IBRT_UI_MASTER_ON_TWS_DISCONNECTED=0
    UTILS_ESHELL_BT_TEST=$UTILS_ESHELL_BT_TEST BLE=1 CTKD_ENABLE=1 IS_CTKD_OVER_BR_EDR_ENABLED=1 GATT_OVER_BR_EDR=1 BT_WATCH_APP=0 ANC_APP=$ANC_APP
    CUSTOMER_DEFINE_ADV_DATA=1"
fi

# WIFI BT coexist
if [ $WIFI_BT_COEX_SUPPORT == 1 ];then
    CFG_WIFI_BT_COEX="WIFI_BT_COEX_SUPPORT=$WIFI_BT_COEX_SUPPORT WIFI_BT_COEX_SUPPORT=1 WIFI_BT_COEX_SERVICE_CONN=$CONN BT_VPA_CFG_TYPE=3 WIFI_BT_COEX_VER=$WIFI_BT_COEX_VER"
else
    CFG_WIFI_BT_COEX="WIFI_BT_COEX_SUPPORT=$WIFI_BT_COEX_SUPPORT"
fi

# AUDIO
CFG_AUDIO="AF_EN=1 MULTIMEDIA=1 AF_DEVICE_INT_CODEC=1 AUDIO_OUTPUT_DAC2=1 AUDIO_OUTPUT_DAC3=1 $EQ_DIV $I2S_CFG $CFG_LHDC $CFG_LDAC
    FDKAAC_SUPPORT_ADTS=1 AUDIO_RESAMPLE=1 AUDIO_ADC_DC_AUTO_CALIB=1 AUDIO_OUTPUT_DC_AUTO_CALIB=1 VOICE_PROMPT=1 AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED=1"

# ENC
if [ ! -z $ENC_ALGO_SYS ];then
    CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi

# XPLAY
if [ ! -z $XPLAY_SUPPORT ] && [ $XPLAY_VERSION == "v2" ];then
    CFG_XPLAY_NET_MUSIC="NET_MUSIC_SUPPORT=1 NET_MUSIC_BASE_SUPPORT=1 NM_BASE_SINK_VERSION=v2 NET_MUSIC_APP_SUPPORT=1 APP_NET_MUSIC_XPLAY_SUPPORT=0"
    CFG_XPLAY_FLASH="XPLAY_INFO_IN_FLASH=1 WIFI_USERDATA_SECTION_SIZE=0x1000 WIFI_SECTION_ENABLED=1"
    CFG_XPLAY_AUDIO="AF_DEVICE_INT_CODEC=1 AUDIO_OUTPUT_DAC2=1 AUD_PLL_DOUBLE=1
    AUDIO_ADC_DC_AUTO_CALIB=1 AUDIO_OUTPUT_DC_AUTO_CALIB=1"
    # XPLAY_DONGLE
    if [ ! -z $XPLAY_DONGLE ];then
        CFG_XPLAY_DONGLE="XPLAY_MASTER_SUPPORT=1 ANC_APP=1 XPLAY_CCA_FULL_CH_SCAN_SUPPORT=0 XPLAY_DFS_SUPPORT=0"
        CFG_XPLAY_USB_AUDIO="XPLAY_USB_SRC_SUPPORT=1 WIFI_USB_AUDIO_SUPPORT=1"
    fi
    # XPLAY_ADHOC
    if [ ! -z $XPLAY_ADHOC_SUPPORT ];then
        CFG_XPLAY_ADHOC+=" WIFI_STACK_EXCESSIVE_LOG=0"
        CFG_XPLAY_ADHOC+=" WIFI_FAST_CALI_AFTER_CSA=1"
        CFG_XPLAY_ADHOC+=" WIFI_SOFTAP_RECOVERY_SUPPORT=0"
        CFG_XPLAY_ADHOC+=" WIFI_TX_PKTLOSS_IND=1"
        CFG_XPLAY_ADHOC+=" KERNEL=FREERTOS OS_DYNAMIC_MEM_SIZE=0x175000 OS_HEAP_SIZE=0x160000 TRACE_BAUD_RATE=1500000
        ADVANCED_CSA_SUPPORT=1 ADHOC_SW_CH_SUPPORT=1 ADHOC_MODE_SUPPORT=1 WIFI_RM_EXTEND_SUPPORT=1 RPJ=1 WIFI_BCN_IND=1 XPLAY_ADHOC_SUPPORT=1 XPLAY_LOW_LATENCY=1 WIFI_NAV_AND_HSTF_RECONFIG=1
        NET_MUSIC_SINK_INTERVAL=2 XPLAY_ABR_SUPPORT=1"
    fi
    NET_XPLAY_TEST=1
    APPS_XPLAY_TEST=0
    if [ "$RELEASE" = "1" ] || [ "$SDK" = "1" ]; then
        NET_XPLAY_TEST=0
        APPS_XPLAY_TEST=1
    fi
    CFG_XPLAY="XPLAY_SUPPORT=1 XPLAY_SLAVE_SUPPORT=1 XPLAY_VERSION=v2 XPLAY_STREAMER_SUPPORT=1 $CFG_XPLAY_NET_MUSIC $CFG_XPLAY_FLASH $CFG_XPLAY_AUDIO $CFG_XPLAY_DONGLE $CFG_XPLAY_ADHOC
                NET_XPLAY_TEST=$NET_XPLAY_TEST APPS_XPLAY_TEST=$APPS_XPLAY_TEST"
elif [ ! -z $XPLAY_SUPPORT ];then
    CFG_XPLAY_RELEASE="XPLAY_FRAMEWORK=$XPLAY_FRAMEWORK"
    CFG_XPLAY_ERPC="NET_ERPC_SUPPORT=0 XPLAY_ERPC_SUPPORT=0"
    CFG_XPLAY_NET_MUSIC="NET_MUSIC_SUPPORT=1 NET_MUSIC_BASE_SUPPORT=1 NM_BASE_SINK_VERSION=v1 NET_MUSIC_SINK_TRIGGER_SUPPORT=1 NET_MUSIC_SINK_TRIGGER_P2P_SUPPORT=1"
    CFG_XPLAY_FLASH="XPLAY_INFO_IN_FLASH=1 WIFI_USERDATA_SECTION_SIZE=0x1000 WIFI_SECTION_ENABLED=1"
    CFG_XPLAY_AUDIO="AUD_PLL_DOUBLE=0 AF_DEVICE_I2S=0 I2S0_IOMUX_INDEX=45 AUDIO_RESAMPLE=1 XPLAY_DECODER_SUPPORT=1 XPLAY_DECODER_AAC_SUPPORT=1"
    CFG_XPLAY="XPLAY_SUPPORT=1 XPLAY_STREAMER_SUPPORT=1 XPLAY_ALLOCATOR_MULTI_HEAP_SUPPORT=1 $CFG_XPLAY_NET_MUSIC $CFG_XPLAY_FLASH $CFG_XPLAY_AUDIO $CFG_XPLAY_ERPC $CFG_XPLAY_RELEASE"
fi

# UAC
if [ ! -z $USB_AUDIO_SUPPORT ];then
    USB_AUDIO_CFG="BTUSB_DUAL_MODE_SUPPORT=1 BT_USB_AUDIO_DUAL_MODE=1 BTUSB_AUDIO_MODE=0 USB_AUDIO_APP=0
    USB_AUDIO_DYN_CFG=0 USB_AUDIO_48K=1 USB_AUDIO_16BIT=1 USB_AUDIO_24BIT=0 USB_PLUGOUT_DET=1
    USB_AUDIO_RECV_ENABLE=1 USB_AUDIO_RECV_CHAN=2 USB_AUDIO_SEND_CHAN=1 USB_AUDIO_SEND_24BIT=0
    USB_AUDIO_CDC_COMPOSITE=0 USB_I2S_APP=0 USB_I2S_ID=0 USB_HIGH_SPEED=1 USB_AUDIO_96K=0"
fi

# AirPlay
if [ ! -z $AIRPLAY_SUPPORT ];then
    CFG_AIRPLAY="NET_LWIP_IPV6_SUPPORT=0 LWIP_COMPAT_SOCKETS=2 LWIP_HOOK_SOCKET=1 LWIP_NETBUF_RECVINFO=1
    LWIP_LOOPBACK_SOCK_FLOW_CTRL=0 FDKAAC_SUPPORT_ADTS=1 AUDIO_RESAMPLE=1 NET_MUSIC_SUPPORT=1 NET_MUSIC_BASE_SUPPORT=1
    ALLOW_WARNING=1 NET_MUSIC_FDKAAC_DEC_SUPPORT=1 MDNS_SUPPORT=1 MDNS_VERSION=mdns AIRPLAY_SUPPORT=1
    MFI_I2C_PORT=0 LIBMBEDTLS=1 SHANHAI_MBEDTLS_SUPPORT=1 MBEDTLS_CONFIG_FILE=config-shanhai.h SHANHAI_WAIT_SEM=1
    NET_MUSIC_CJSON_SUPPORT=1 AIRPLAY_TRIGGER_SUPPORT=0 AIRPLAY_MONITOR_DEV_DETECT_SUPPORT=0 AAC_FULL_ENABLE=1 AIRPLAY_SDK_IPV6_SUPPORT=0
    PTP_TSF_SUPPORT=0 ptp_tsf_support=0 AIRPLAY_SDK_VERSION=airplay2.7 KERNEL=RTX5 OS_DYNAMIC_MEM_SIZE=0x2A0000 OS_HEAP_SIZE=0x2A0000
    AIRPLAY_AUDIO_MEMORY_SUPPORT=1"
fi

# OTA
if [ ! -z $BES_OTA ];then
    CFG_OTA_SYS="OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000 BES_OTA=1"
    CFG_OTA_COPY="OTA_BOOT_INFO_OFFSET=0x18000 OTA_REBOOT_FLASH_REMAP=0 FLASH_REMAP=0 OTA_BIN_COMPRESSED=${COMPRESS_OTA} -j8"
    if [ $EVB == hp_a9 ];then
        CFG_SINGLE_WRITE="SINGLE_WIRE_UART_PMU=1 UTILS_ESHELL_OTA_TEST=1 SINGLE_WIRE_UART_PORT=1 SINGLE_WIRE_UART_TEST=1"
    else
        CFG_SINGLE_WRITE="BT_HOST=1 BTH_TRC_TO_SYS=0 SINGLE_WIRE_UART_PMU=1 FORCE_FLASH1_SLEEP=0 UTILS_ESHELL_OTA_TEST=1"
    fi
    if [ ! -z $COMPRESS_OTA ];
    then
    CFG_OTA_SYS="${CFG_OTA_SYS} OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=0 OTA_BIN_COMPRESSED=${COMPRESS_OTA}"
    else
    CFG_OTA_SYS="${CFG_OTA_SYS} OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 COMBO_CUSBIN_IN_FLASH=0 TOTA_v2=1 FLASH_REMAP=1"
    fi
fi

#WIFI_OTA_AB
if [[ $BES_OTA_WIFI == "AB" ]];then
    # flash map: FLASH_SIZE=0x800000 OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000
    # OTA_REMAP_OFFSET=0x3E0000
    # OTA_REMAP_OFFSET=��$(FLASH_SIZE) - $(OTA_CODE_OFFSET) - (| ...user_data,reserved,factroy... |)��/ 2
    #  | boot | bootinfo | operating area/rtosA/main system  | backup area/rtosB/main system | ...user_data,reserved,factroy... |
    #       18000      20000                               3E0000(TBD)

    CFG_OTA_COPY="OTA_BOOT_SIZE=0x10000 OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000 \
                  FLASH_REMAP=1 OTA_REMAP_OFFSET=0x3E0000 OTA_REBOOT_FLASH_REMAP=1"
    CFG_MAIN_OTA="BES_OTA=1 OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000 OTA_BOOT_OFFSET=0X20000 \
                  BES_OTA_WIFI=1 OTA_WIFI_ABEQUAL=1 NET_LIBCURL_SUPPORT=1 FLASH_REMAP=1 OTA_REMAP_OFFSET=0x3E0000"
fi
#WIFI_OTA_MAIN/MINI
if [[ $BES_OTA_WIFI == "MAINMINI" ]];then
    # flash map: FLASH_SIZE=0x800000 OTA_BOOT_INFO_OFFSET=0x18000
    # boot_copy: OTA_CODE_OFFSET = main OTA_CODE_OFFSET
    #            OTA_CODE_OFFSET_MINI = mini OTA_CODE_OFFSET
    # main: OTA_CODE_OFFSET = 0x20000
    #       NEW_IMAGE_FLASH_OFFSET = mini OTA_CODE_OFFSET
    # mini: OTA_CODE_OFFSET = 0x3E0000
    #       ORIGIN_IMAGE_FLASH_OFFSET = main OTA_CODE_OFFSET
    #  | boot | bootinfo | operating area/rtosA/main system  | backup area/rtosB/mini system | ...user_data,reserved,factroy... |
    #       18000      20000                               3E0000(TBD)

    CFG_OTA_COPY="OTA_BOOT_SIZE=0x10000 OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000 OTA_CODE_OFFSET_MINI=0x3E0000 \
                  FLASH_REMAP=0 OTA_REBOOT_FLASH_REMAP=0"
    CFG_MAIN_OTA="BES_OTA=1 OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000 OTA_BOOT_OFFSET=0X20000 NEW_IMAGE_FLASH_OFFSET=0x3E0000 \
                  BES_OTA_WIFI=1 OTA_WIFI_SUBSYSTEM=1 NET_LIBCURL_SUPPORT=1 FLASH_REMAP=0"
    CFG_MINI_OTA="BES_OTA=1 OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x3E0000 OTA_BOOT_OFFSET=0x3E0000 ORIGIN_IMAGE_FLASH_OFFSET=0x20000 \
                  BES_OTA_WIFI=1 OTA_WIFI_SUBSYSTEM=1 NET_LIBCURL_SUPPORT=1 FLASH_REMAP=0 OTA_SUBSYSTEM_USER=1"
    CFG_MINI_BT="BT_NATIVE_SUPPORT=1 BLE_ONLY_ENABLED=1 BLE=1 IBRT=0 IBRT_UI=0 BLE_AUDIO_ENABLED=0"
    CFG_MINI_AUDIO="AF_EN=1 AF_DEVICE_INT_CODEC=1 AUDIO_OUTPUT_DAC2=1 AUDIO_OUTPUT_DAC3=1 AUDIO_OUTPUT_DC_AUTO_CALIB=0 VOICE_PROMPT=1"
fi
# SYSTEM
CFG_SYSTEM="KERNEL=FREERTOS OS_DYNAMIC_MEM_SIZE=0xD0000 OS_HEAP_SIZE=0xD0000 OS_TASKCNT=50"
# USB EMMC
if [ ! -z $USB_MSD ];then
    CFG_USB_EMMC="MTP_ENABLE=0 USB_TEST_ENABLE=1 SDMMC0_PULLUP_ENABLE=1 AOS_FS_ENABLE=1"
    # NET
    CFG_NET="LWIP_COMPAT_SOCKETS=1 NET_LIBCURL_SUPPORT=1 NET_MBEDTLS_SUPPORT=$NET_MBEDTLS_SUPPORT"
elif [ ! -z $USB_MTP ];then
    CFG_USB_EMMC="MTP_ENABLE=1 USB_TEST_ENABLE=1 SDMMC0_PULLUP_ENABLE=1 SDMMC_ENABLE=1 AOS_FS_ENABLE=1 LD_NOSYS_SPEC=1"
    CFG_NET="LWIP_COMPAT_SOCKETS=1 NET_LIBCURL_SUPPORT=1 NET_MBEDTLS_SUPPORT=$NET_MBEDTLS_SUPPORT"
fi
# Capsensor
if [ ! -z $CAPSENSOR_ENABLE ];then
    CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=0 CAPSENSOR_TOUCH=1 PRESSURE_ENABLE=0 CAPSENSOR_WEAR_USE_ONE_PAD=0"
fi

# musicAPP linker
if [ ! -z $MALINKER_ENABLE ];then
    NET_OPT="NET_MBEDTLS_SUPPORT=1 LWIP_COMPAT_SOCKETS=1 LWIP_POSIX_SOCKETS_IO_NAMES=1 LWIP_MEM_SIZE=0x30000 NETBUF_RX_THRESHOLD=0x2A000"
    NM_COMMON_OPT="NET_MUSIC_SUPPORT=1 NET_MUSIC_BASE_SUPPORT=1"
    WEBSVR_OPT="NET_WEBSVR_SUPPORT=1 WEBSVR_VERSION=v2 WEBSVR_FILE_SYS_SUPPORT=1"
    PLAYER_OPT="OS_HEAP_SIZE=0x89000 APP_AUDIO_THREAD_STACK_SIZE=8192 SMF=1 MM_PROJECT=smf_local_playback MM_LOCAL_PLAYER=1 USB_HIGH_SPEED=1 LOCAL_AUDIO_EARBUDS_SUPPORT=1 MSD_ENABLE=1"
    WIFI_SECTION_OPT="WIFI_SECTION_ENABLED=1 MALINKER_INFO_IN_FLASH=1 WIFI_USERDATA_SECTION_SIZE=0x1000"
    CFG_MALINKER="$NET_OPT $NM_COMMON_OPT $WEBSVR_OPT $PLAYER_OPT $WIFI_SECTION_OPT MALINKER_SUPPORT=1"
fi

# user cfg
if [ ! -z $USER_ENABLE ];then
    CFG_USER="WIFI_LOWER_POWER_MODE=0 WIFI_5G_RF_USE_EXTLNA=1 WIFI_DRV_BOARD_CFG=2"
fi

echo CFG_EVB=$CFG_EVB
echo CFG_WIFI=$CFG_WIFI
echo CFG_BT=$CFG_BT
echo CFG_WIFI_BT_COEX=$CFG_WIFI_BT_COEX
echo CFG_AUDIO=$CFG_AUDIO
echo CFG_ENC=$CFG_ENC
echo CFG_XPLAY=$CFG_XPLAY
echo CFG_AIRPLAY=$CFG_AIRPLAY
echo CFG_OTA_SYS=$CFG_OTA_SYS
echo BES_OTA_WIFI=$BES_OTA_WIFI
echo CFG_OTA_COPY=$CFG_OTA_COPY
echo CFG_MAIN_OTA=$CFG_MAIN_OTA
echo CFG_MINI_OTA=$CFG_MINI_OTA
echo CFG_SINGLE_WRITE=$CFG_SINGLE_WRITE
echo CFG_SYSTEM=$CFG_SYSTEM
echo CFG_USB_EMMC=$CFGCFG_USB_EMMC_OTA
echo CFG_NET=$CFG_NET
echo CFG_CAPSENSOR=$CFG_CAPSENSOR
echo SYS_BUILD_M55C1_CFG=$SYS_BUILD_M55C1_CFG
echo CFG_HIFI_DECODE=$CFG_HIFI_DECODE
echo USB_AUDIO_CFG=$USB_AUDIO_CFG
echo HW_ENCRY_CFG=$HW_ENCRY_CFG
echo CFG_MALINKER=$CFG_MALINKER
echo CFG_USER=$CFG_USER

# build MAIN BIN
if [ ! -z $RELEASE ];then
    # rm libs
    # rm -rf lib/bes/
    # rm -rf multimedia/lib/
    rm -rf out/${TARGET_NAME}
    # CP BUILD:
    make -j16 T=cp_subsys allclean
    make -j16 T=cp_subsys $M55C1_CMD_CFG $M55C1_CFG_DECODE
    make -j16 T=$TARGET_NAME allclean
fi

if [ ! -z $RELEASE ] || [ ! -z $BUILD_CLEAN ];then
    make -j8 T=$TARGET_NAME allclean
    make -j8 T=cp_subsys allclean
    if [ $SDK == "0" ];then
        make -j8 T=$TARGET_NAME2 allclean
    fi
    if [ -d out/${TARGET_NAME}_mini ];then
        rm -rf out/${TARGET_NAME}_mini
    fi
    if [ ! -z $BUILD_CLEAN ];then
        exit
    fi
fi

BUILD_COMMON_CMD="BTH_AS_MAIN_MCU=$BTH_AS_MAIN_MCU CHIP_SUBSYS=$CHIP_SUBSYS FLASH_SIZE=$FLASH_SIZE
    USE_MEM_CFG=1 DEBUG_PORT=1 UART0_IOMUX_INDEX=4 TRACE_BAUD_RATE=1152000 TRACE_BUF_SIZE=32*1024 AUDIO_BUFFER_SIZE=130*1024 SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$MIC_NUM
    LIBMBEDTLS=1 HW_CHECKSUM_EN=0 NO_PWRKEY=0 AIOT_FACTORY_EN=1 GPIO_WAKEUP_ENABLE=1 UTILS_ESHELL_EN=$UTILS_ESHELL_EN
    IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 GEN_LIB=$GEN_LIB SDK=$SDK SECURE_BOOT=$SECURE_BOOT BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET FREEMAN_ENABLED_STERO=1 ${BTH_OTA_CFG} ${LIB_DIR_CFG}"

BUILD_MAIN_CMD="$BUILD_COMMON_CMD
    $CFG_EVB
    $CFG_SYSTEM
    $CFG_WIFI
    $CFG_BT
    $CFG_WIFI_BT_COEX
    $CFG_AUDIO
    $CFG_ENC
    $CFG_XPLAY
    $CFG_AIRPLAY
    $CFG_OTA_SYS
    $CFG_MAIN_OTA
    $CFG_NET
    $CFG_SINGLE_WRITE
    $CFG_CAPSENSOR
    $CFG_USB_EMMC
    $CFG_BTRXCMD
    $CFG_ENABLE_LEA
    $CFG_DUAL_MIC_REC
    $USB_AUDIO_CFG
    $HW_ENCRY_CFG
    $CFG_MALINKER
    $CFG_USER
    $INPUT_CMD
    $BTHCORE_CFG
    $CFG_LST -j16"

BUID_MINI_CMD="make T=$TARGET_NAME
    $BUILD_COMMON_CMD
    $CFG_EVB
    $CFG_SYSTEM
    $CFG_WIFI
    $CFG_MINI_BT
    $CFG_WIFI_BT_COEX
    $CFG_MINI_AUDIO
    $EQ_DIV
    $I2S_CFG
    $CFG_MINI_OTA
    $CFG_NET
    $CFG_SINGLE_WRITE
    $INPUT_CMD
    $CFG_LST -j16"

# start build fw
if [ ! -z $BES_OTA ];then
    BUILD_OTACOPY_CMD="CHIP=best1700 -j8 DEBUG=1 DEBUG_PORT=1 BTH_AS_MAIN_MCU=$BTH_AS_MAIN_MCU CHIP_SUBSYS=$CHIP_SUBSYS \
        $CFG_OTA_COPY FLASH_SIZE=$FLASH_SIZE OTA_BOOT_TO_DUAL_CHIP=0 OTA_BARE_BOOT=0 SECURE_BOOT=$SECURE_BOOT \
        SINGLE_WIRE_DOWNLOAD=1 SINGLE_WIRE_UART_PORT=1 SYS_AS_MAIN=1 SUBSYS_FLASH_BOOT=1 SINGLE_WIRE_UART_PMU=1 ${CFG_LST} GEN_LIB=$GEN_LIB ${LIB_DIR_CFG}"

    echo make T=$TARGET_NAME2 $BUILD_OTACOPY_CMD
    make T=$TARGET_NAME2 $BUILD_OTACOPY_CMD
    # secure
    # make T=$TARGET_NAME2 -j8 CHIP=ohos_best1700 OTA_REBOOT_FLASH_REMAP=1 FLASH_REMAP=1 \
    #     FLASH_SIZE=$FLASH_SIZE SECURE_BOOT=1 USER_SECURE_BOOT=1 FLASH_SECURITY_REGISTER=1 GEN_LIB=1
fi

if [ ! -z $M55C1_DECODE ] || [ ! -z $PSAP_SW_APP ];then
    $BUILD_M55C1_CMD
fi

if [ ! -z $BTHCORE ];then
    $BUILD_BTHCORE_CMD
fi

if [ ! -z $HIFI_DECODE ];then
    cd hifi4/
    $BUILD_HIFI_CMD
    cd ../
    mkdir -p out/hifi4/
    cp hifi4/out/best1700_dsp/best1700_dsp.bin out/hifi4/hifi4.bin
fi

# WIFI OTA MAIN/MINI, build MINI BIN
if [[ $BES_OTA_WIFI == "MAINMINI" ]];then
    mkdir -p out/${TARGET_NAME}_mini
    # build MINI BIN
    $BUID_MINI_CMD
    mv out/${TARGET_NAME}/${TARGET_NAME}.bin out/${TARGET_NAME}_mini/${TARGET_NAME}_mini.bin
    mv out/${TARGET_NAME}/${TARGET_NAME}.elf out/${TARGET_NAME}_mini/${TARGET_NAME}_mini.elf
    mv out/${TARGET_NAME}/${TARGET_NAME}.map out/${TARGET_NAME}_mini/${TARGET_NAME}_mini.map
    rm -rf out/${TARGET_NAME}
fi

BUILD_MAIN_CMD_FINAL="make T=$TARGET_NAME $BUILD_MAIN_CMD $SYS_BUILD_M55C1_CFG $CFG_HIFI_DECODE $USB_AUDIO_CFG $CFG_XPLAY_USB_AUDIO"
$BUILD_MAIN_CMD_FINAL
# end build fw

echo "---------------------------------"
if [ ! -z $BES_OTA ];then
echo $BUILD_OTACOPY_CMD
fi
echo ""
if [ ! -z $M55C1_DECODE ] || [ ! -z $PSAP_SW_APP ];then
echo $BUILD_M55C1_CMD
fi
echo ""
if [ ! -z $BTHCORE ];then
echo $BUILD_BTHCORE_CMD
fi
echo ""
if [ ! -z $HIFI_DECODE ];then
echo $BUILD_HIFI_CMD
fi
echo ""
echo $BUILD_MAIN_CMD_FINAL
echo "---------------------------------"

if [ ! -z $COMPRESS_OTA ] && [ -z $RELEASE ]; then
./tools/build_compressed_ota.sh out/${TARGET_LIST}/${TARGET_LIST}.bin out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
python ./tools/generate_crc32_of_image.py ./out/${TARGET_LIST}/${TARGET_LIST}_compress.bin
rm crc.bin
rm magic.bin
fi

# <?xml version="1.0" encoding="UTF-8"?>
# <manifest>
#   <remote name="ai" fetch="../../ai" alias="origin" review="ssh://172.16.40.40:29418/ai"/>
#   <remote name="hifi4" fetch="../../hifi4" review="ssh://172.16.40.40:29418/hifi4"/>
#   <remote name="origin" fetch="../../bes-aos" review="ssh://172.16.40.40:29418/bes-aos"/>
#   <remote name="wifi" fetch="../../wifi" alias="origin" review="ssh://172.16.40.40:29418/wifi"/>
  
#   <default remote="origin" revision="rel/base_rc07_03" sync-j="4"/>
  
#   <project name="CMSIS-DSP" path="platform/cmsis/DSP_Lib" remote="ai" revision="613092a41398ed1813f39d3c2167572b0216352d" upstream="rel/base_rc07_03" dest-branch="rel/base_rc07_03"/>
#   <project name="CMSIS-NN" path="nn/cmsis-nn" remote="ai" revision="c68cd9abc65acfa18eb5e07d40c7bd3e46cb90b0" upstream="ai-v7.0.0" dest-branch="ai-v7.0.0"/>
#   <project name="algorithms-src" path="multimedia/algorithms" revision="ba63a5a7ebf604d82b53898a9ae9ecdbf6da144c" upstream="ep_lite_v1.0" dest-branch="ep_lite_v1.0">
#     <linkfile src="." dest="hifi/multimedia/algorithms"/>
#   </project>
#   <project name="aos-docs" path="docs" revision="c33d4daca8895ca295ad4d74d6c57a60c53731bb" upstream="rel/base_rc07_03" dest-branch="rel/base_rc07_03"/>
#   <project name="apps/aiot" path="apps/aiot_generic/prj" remote="wifi" revision="47893062103791ccd8ba81f7e325493490a5eaa6" upstream="rc07" dest-branch="rc07"/>
#   <project name="bes-nn" path="nn" remote="ai" revision="f4b8378806e07c2df34f897e55941ae4a2459998" upstream="master" dest-branch="master"/>
#   <project name="bes-nn-libs" path="hifi/nn/hifi4" remote="ai" revision="1ad0eca940ea4c813902c8aa43d799d2e4a31ad1" upstream="hifi4" dest-branch="hifi4"/>
#   <project name="bes-nn-libs" path="hifi/nn/hifi5" remote="ai" revision="acd68985eae09c0c673eef672299475d63793225" upstream="hifi5" dest-branch="hifi5"/>
#   <project name="bsp-src" path="." revision="5badc0a2cf89f73f2186f3eff596ab508dbfb74e" upstream="rc07" dest-branch="rc07">
#     <linkfile src="services/mcpp" dest="hifi/services/mcpp"/>
#     <linkfile src="apps/mcpp_algo" dest="hifi/services/mcpp_algo"/>
#   </project>
#   <project name="bthost-src" path="bthost" revision="ec0f892fd965da0dae55687ed95b6ee2ad674e3b" upstream="bth_v1.0" dest-branch="bth_v1.0"/>
#   <project name="ethos-u-core-driver" path="hifi/nn/ethosu-driver" remote="ai" revision="bc5b15643ca74a8faf0d59b786ba08001c3b2da1" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="ethos-u-core-driver" path="nn/ethosu-driver" remote="ai" revision="bc5b15643ca74a8faf0d59b786ba08001c3b2da1" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="ethos-u-core-platform" path="nn/ethosu-platform" remote="ai" revision="238d943e645e76ceea6bf64d35cb49bbace571b3" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="ethos-u-core-software" path="nn/ethosu-software" remote="ai" revision="815c06514f53ca7c9e95214694f6ed3e37ba920f" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="hifi4" path="hifi" remote="hifi4" revision="537f15e0f8ed37eef304d18636c81f99c7f37c39" upstream="tp/feat-rc07" dest-branch="tp/feat-rc07"/>
#   <project name="hifi4-mm-lib" path="multimedia/libs/mm-lib" remote="hifi4" revision="00ecd94c76b1f2b557ebed5f3afead7198c60d70" upstream="rc07" dest-branch="rc07"/>
#   <project name="hifi4-mm-lib" path="hifi/multimedia/libs/mm-lib" remote="hifi4" revision="00ecd94c76b1f2b557ebed5f3afead7198c60d70" upstream="rc07" dest-branch="rc07" clone-depth="1"/>
#   <project name="libc_adapter" remote="wifi" revision="3fce998f6ff68120d45fbb03f39b170aa24693ce" upstream="rc07" dest-branch="rc07"/>
#   <project name="multimedia-src" path="multimedia" revision="4fa684b72552eac7e48c77a7cccf79e562d01d37" upstream="rc07" dest-branch="rc07"/>
#   <project name="net" remote="wifi" revision="92fa2059dc92cc7d163e11e80708e8294347402d" upstream="rc07" dest-branch="rc07"/>
#   <project name="services/aiot" remote="wifi" revision="b58eedab3907e63dc984611a6577c2b32f8cf1e9" upstream="rc07" dest-branch="rc07"/>
#   <project name="shared-apps" path="shared_apps" revision="99a7740ef695451a3db5fcc01ab8b6c082d6d72d" upstream="rel/base_rc07_03" dest-branch="rel/base_rc07_03"/>
#   <project name="smf-lib" path="multimedia/smf" revision="5c35b0d0351dc6d24cbdd050974d5dbf6a0738c5" upstream="rc07" dest-branch="rc07"/>
#   <project name="tflite-micro" path="nn/tflite-micro" remote="ai" revision="9d197ccce72d9e79f48c19d7053524c0d07872ed" upstream="ai-v1.0" dest-branch="ai-v1.0"/>
#   <project name="thirdparty-lib" path="thirdparty" revision="d7581be19f3d4f18181d4f01cf49661bf7ea86e6" upstream="rc07" dest-branch="rc07"/>
# </manifest>
