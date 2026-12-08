
#!/bin/bash
TARGET_NAME="best1607_tws"
TARGET_NAME_OTA="prod_test/ota_copy"
TARGET_NAME_M55C2="cp_subsys1"
CUST_LIB_DIR="1607_13"
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`
CHIP=best1607

[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/cust/build_1607_cmd_13.sh evb=yp1.0 ap=1 websvr=1 blewifi=1 wifi_band=2 sleep=1 ota=1 opus=1 m55c1_decode=1 u55=1 -g
    echo ""
    echo "**************    release     **************"
    echo ""
    echo ./tools/cust/build_1607_cmd_13.sh evb=yp1.0 ap=1 websvr=1 blewifi=1 wifi_band=2 sleep=1 ota=1 opus=1 m55c1_decode=1 u55=1 release=1
    echo "**************    customer build     **************"
    echo ""
    echo ./tools/cust/build_1607_cmd_13.sh evb=yp1.0 ap=1 websvr=1 blewifi=1 wifi_band=2 sleep=1 ota=1 opus=1 m55c1_decode=1 u55=1 sdk=1

    echo ""
    echo "**************    opt start    **************"
    echo "evb=yp1.0",       "if build 27200yp (evb=yp1.0 for yp v1.0, evb=vv or evb=w...)"
    echo "conn=1",          build with wifi connectivity image
    echo "bthmain=1",       build with bth as main cpu
    echo "eshell=1",        build with eshell supported
    echo "coex=1",          build with wifi bt coex supported
    echo "bt_native=1",     build with bt supported
    echo "p2p=1",           build with p2p supported
    echo "ap=1",            build with ap supported
    echo "lowpwr=1",        build with wifi low tx output power
    echo "sleep=1",         build with wifi sleep function
    echo "pdsleep=1",       build with wifi pdsleep function
    echo "xplay=1",         build with wifi audio xplay
    echo "xplay=v2",        build with wifi audio xplay version2
    echo "xplay_dongle=1",  build with wifi audio xplay usb dongle
    echo "anc=1",           build with anc enable
    echo "enc=3mic",        build with enc=1mic/2mic/3mic/, enable enc 1/2/3mic algo,
    echo "msd=1",           build with usb msd funtion enable test
    echo "eqdiv=1",         build with EQ frequency division enable
    echo "i2s=1",           build with i2s enable
    echo "adc_i2s=1",       build with I2S_PLAYBACK_USE_ADCX, DAC MIX->ADC->I2S Out, mutually exclusive with i2s=1
    echo "capsensor=1",     build with capsensor enable
    echo "rec=1",           build with dual mic recording enable
    echo "ota=1",           build with bes ota function enable
    echo "ldhc=1",          build with LDHC enable
    echo "m55c1_decode=1",  "build with m55 c1 mcpp algo service(a2dp/lc3 decode removed for box)"
    echo "release=1",       build with release
    echo "sdk=1",           build with customer only
    echo "clean",           build with clean
    echo "lst=1",           build with all lst
    echo "sign=1"           build with enable secure boot
    echo "lea=1"            build with le audio
    echo "psap=1"           build with psap enable
    echo "psap_on_m55c2=1"  build with psap on subsys1 enable
    echo "uac=1"            build with usbaudio enable
    echo "hwencrypt=1"      build witch hardware encryption,use shanghai hw encryption
    echo "blewifi=1"        build with ble wifi config enable
    echo "multilink=3"      build with bt support 3 links enable
    echo "m55c2=1"          "build with m55c2 enable (2720HP box: c2 not used, do not enable)"
    echo "u55=1"            build with u55 npu enable
    echo "u55_test=1"       build with u55 npu test enable
    echo "adhoc=1"          build with wifi adhoc enable
    echo "rws=1"            build with librws enable for websocket
    echo "websvr=1"         build with websvr enable
    echo "emmc=1"           build with emmc enable
    echo "btsrc=1"          "build with bt source(a2dp src/hfp ag) enable"
    echo "wifi_band=2"      build with wifi 2.4g+5g dual band
    echo "wifi_band=1"      build with wifi 2.4g single band
    echo "opus=1"           build with recording use opus
    echo "opus=0"           build with recording opus disabled
    echo "opus=lb"          build with recording use opus low bandwidth
    echo "psram=1"          build with sip psram enable
    echo ""
}
# build param:
# default settings:
# evb (YP EVB_V_1.1)
# evb (W for 1607w) 2720W charging case
EVB=w
# conn=0
CONN=0
# bthmain=0
BTH_AS_MAIN_MCU=0
CHIP_SUBSYS=
# eshell=1
UTILS_ESHELL_EN=1
# p2p=0
P2P_MODE_SUPPORT=0
# ap=0
AP_MODE_SUPPORT=0
# coex=1
WIFI_BT_COEX_SUPPORT=1
# bt_native=1
BT_NATIVE_SUPPORT=1
UTILS_ESHELL_BT_TEST=1
# bt source: a2dp source / hfp ag
BT_SOURCE=0
BT_A2DP_SRC_ROLE=0
BT_HFP_AG_ROLE=0
# lowpwr=1
WIFI_LOWER_POWER_MODE=1
# sleep=1, pdsleep=0
WIFI_SLEEP_ENABLE=1
WIFI_PD_SLEEP=0
# MBEDTLS
NET_MBEDTLS_SUPPORT=1
# ble wifi config
BLE_WIFI=0
BLE_WIFI_SRV_ENABLED=0
# default bt device:2 , use multilink=? to set other.
BT_DEVICE_NUM=2

GEN_LIB=0
SDK=0
ANC_APP=0
NET=1
I2S_CFG="AF_DEVICE_I2S=0 PLAYBACK_USE_I2S=0 CAPTURE_USE_I2S=0"
FLASH_SIZE=0x800000
WIFI_BAND=2
SECURE_BOOT=0
MIC_NUM=1
OPUS_CFG=""
ENC_ALGO_M55C1="SPEECH_TX_1MIC_NS=0 SPEECH_TX_2MIC_NS8=0 SPEECH_TX_3MIC_NS=0 SPEECH_TX_EQ=0 SPEECH_TX_DC_FILTER=0 SPEECH_RX_EQ=0 SPEECH_RX_NS2FLOAT=0 SPEECH_RX_POST_GAIN=0"
BECO_CFG_SYS="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1"
XPLAY_FRAMEWORK=1
LIBRWS_CFG=""
# websvr=0
WEBSVR=0
# emmc=0
EMMC=0
# psram=0
APSRAM_ENABLE=0
APSRAM_SPEED=400
MEM_USE_BBPLL=0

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
    if [ $arg == "conn=1" ];then
        CONN=1
    fi
    if [ $arg == "evb=vv" ];then
        EVB=vv
    fi
    if [ $arg == "evb=w" ];then
        EVB=w
    fi
    if [ $arg == "evb=yp1.0" ];then
        EVB=yp1_0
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
    if [ $arg == "adhoc=1" ];then
        ADHOC_SUPPORT=1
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
    if [ $arg == "m55c1_decode=1" ];then
        M55C1_DECODE=1
        # BECO_CFG_SYS=""
    fi
    if [ $arg == "lea=1" ];then
        CFG_ENABLE_LEA="BLE_AUDIO_ENABLED=1 REPORT_EVENT_TO_CUSTOMIZED_UX=1 APP_BLE_BIS_DELEG_ENABLE=1 BLE_AUDIO_TEST_ENABLED=0"
        CFG_LEA_CP="GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1"
    fi
    if [ $arg == "rec=1" ];then
        CFG_DUAL_MIC_REC="DUAL_MIC_RECORDING=1 RECORDING_USE_OPUS=1"
    fi
    if [ $arg == "uac=1" ];then
        USB_AUDIO_CFG="BTUSB_DUAL_MODE_SUPPORT=1 USB_AUDIO_DYN_CFG=1 USB_AUDIO_48K=1 USB_AUDIO_24BIT=1 USB_AUDIO_SEND_24BIT=1 USB_AUDIO_96K=1 USB_AUDIO_CDC_COMPOSITE=0"
    fi
    if [ $arg == "hwencrypt=1" ];then
        HW_ENCRY_CFG="SHANHAI_MBEDTLS_SUPPORT=1 MBEDTLS_CONFIG_FILE=config-shanhai-net.h SHANHAI_WAIT_SEM=1 NET_MBEDTLS_SUPPORT=0"
        NET_MBEDTLS_SUPPORT=0
    fi
    if [ $arg == "blewifi=1" ];then
        BLE_WIFI=1
        BLE_WIFI_SRV_ENABLED=1
    fi
    if [ $arg == "release=1" ];then
        RELEASE=1
        GEN_LIB=1
    fi
    if [ $arg == "-g" ];then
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
    if [ $arg == "multilink=3" ];then
        BT_DEVICE_NUM=3
    fi
    if [ $arg == "m55c2=1" ];then
        M55C2_ENABLE=1
    fi
    if [ $arg == "fir_lms=c2" ];then
        FIR_BUILD_ON_C2=1
    fi
    if [ $arg == "u55=1" ];then
        U55_CFG="NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
    fi
    if [ $arg == "u55_test=1" ];then
        # u55 test on m55c0 main core: ETHOSU_TEST enables nn/test/ethosu + audio_test ethosu cmd,
        # TFLITE_IF_TEST picks the tflite-micro inference test, TFLITE_IF_TEST_MODEL selects the model
        U55_CFG="$U55_CFG ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 TFLITE_IF_TEST_MODEL=ethos-u55-128/conv_1_4_256k"
    fi
    if [ $arg == "spp_trace=1" ];then
        SPP_TRACE_CFG="SPP_TRACE=1 TRACE_BUF_SIZE=16*1024"
    fi
    if [ $arg == "speech_tuning=1" ];then
        SPEECH_TUNING_CFG="SPEECH_TUNING=1 AUDIO_SECTION_ENABLE=1"
    fi
    if [ $arg == "rws=1" ];then
        LIBRWS_CFG="NET_LIBRWS_SUPPORT=1 NET_MBEDTLS_SUPPORT=1 NET_MBEDTLS_CLIENT_SUPPORT=1"
    fi
    if [ $arg == "websvr=1" ];then
        WEBSVR=1
    fi
    if [ $arg == "emmc=1" ];then
        EMMC=1
    fi
    if [ $arg == "psram=1" ];then
        APSRAM_ENABLE=1
        BOOT_CODE_IN_RAM=0
        MEM_USE_BBPLL=1
    fi
    if [ ! -z $(echo $arg | grep '^apsram_speed=') ];then
        APSRAM_SPEED=$(echo $arg | cut -d= -f2)
    fi
    if [ $arg == "evb=yp" ];then
        EVB=yp
    fi
    if [ $arg == "btsrc=1" ];then
        BT_SOURCE=1
        BT_A2DP_SRC_ROLE=1
        BT_HFP_AG_ROLE=1
    fi
    if [ $arg == "wifi_band=2" ];then
        WIFI_BAND=2
    fi
    if [ $arg == "wifi_band=1" ];then
        WIFI_BAND=1
    fi
    if [ $arg == "opus=1" ];then
        OPUS_CFG="RECORDING_USE_OPUS=1"
    fi
    if [ $arg == "opus=0" ];then
        OPUS_CFG="RECORDING_USE_OPUS=0"
    fi
    if [ $arg == "opus=lb" ];then
        OPUS_CFG="RECORDING_USE_OPUS=1 RECORDING_USE_OPUS_LOWER_BANDWIDTH=1"
    fi

    input_param_check "$arg"
done

echo "INPUT: $@"
echo "UPPER: $INPUT_CMD"

if [ "$EVB" == "yp" ];then
    CFG_EVB="WIFI_RF_SW_IO_SELECT=4 RF_HIGH_PERF=0 WIFI_RF_CAP_SET=0 BT_VPA_CFG_TYPE=3"
    CFG_PMU="COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1"
fi
if [ "$EVB" == "yp1_0" ];then
    CFG_EVB="WIFI_RF_SW_IO_SELECT=1 RF_HIGH_PERF=0 WIFI_RF_CAP_SET=0 BT_VPA_CFG_TYPE=3"
    CFG_PMU="COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1"
fi
if [ "$EVB" == "vv" ];then
    CFG_EVB="WIFI_RF_SW_IO_SELECT=3 RF_HIGH_PERF=0 WIFI_RF_CAP_SET=0 BT_VPA_CFG_TYPE=3"
    CFG_PMU="COMPAT_ALL_EXT_PMU=0 COMPAT_1813=1"
fi
if [ "$EVB" == "w" ];then
    FLASH_SIZE=0x1000000
    CFG_EVB="WIFI_RF_SW_IO_SELECT=2 WIFI_RF_CAP_SET=1 VANA_VOLT=1.1V BT_VPA_CFG_TYPE=4"
    CFG_PMU="COMPAT_ALL_EXT_PMU=0 COMPAT_1806P=1"
fi

# WIFI
if [ "$NET" == "1" ];then
    CFG_WIFI="FW_LOG_DISABLE=0 RF_DIG_GAIN_USED=1 WIFI_RAND_MAC=0 WIFI_HIGH_PERFORMANCE_MODE=0
    WIFI_SLEEP_ENABLE=$WIFI_SLEEP_ENABLE WIFI_PD_SLEEP=$WIFI_PD_SLEEP WIFI_LOWER_POWER_MODE=$WIFI_LOWER_POWER_MODE
    WIFI_STACK_IN_RAM=1 LWIP_IN_RAM=0 WPA3_SUPPORT=0 USE_NTS_HEAP=1
    AP_MODE_SUPPORT=$AP_MODE_SUPPORT P2P_MODE_SUPPORT=$P2P_MODE_SUPPORT WIFI_COUNTRY_CODE=EU WIFI_DIAG=1 BLE_WIFI=$BLE_WIFI BLE_WIFI_SRV_ENABLED=$BLE_WIFI_SRV_ENABLED WIFI_BAND=$WIFI_BAND"

    if [ "$ADHOC_SUPPORT" == "1" ];then
        CFG_ADHOC="ADHOC_MODE_SUPPORT=1 WIFI_FAST_CALI_AFTER_CSA=1 WIFI_TX_PKTLOSS_IND=1 WIFI_ACK_6MBPS_ENABLE=1 WIFI_TX_PKTLOSS_LIMIT=25
            WIFI_SOFTAP_RECOVERY_SUPPORT=0 MEM_USE_BBPLL=1 WIFI_BCN_IND=1 WIFI_NAV_AND_HSTF_RECONFIG=1 WIFI_RM_EXTEND_SUPPORT=1
            WIFI_TX_BREAK_CCA_DETECT=1 WIFI_TX_IN_BCN_Q_ENABLE=1 WIFI_RM_EXTEND_AFH_SUPPORT=0 WIFI_APB_WRITE_RF_IF_EN=0
            ADVANCED_CSA_SUPPORT=1 ADHOC_SW_CH_SUPPORT=1"
    fi
    CFG_WIFI="$CFG_WIFI $CFG_ADHOC"
else
    CFG_WIFI="NET=0"
    WIFI_BT_COEX_SUPPORT=0
fi

if [ ! -z $M55C1_DECODE ];then
    # box role: m55c1 as mcpp algo service only, a2dp/lc3 decode offload removed
    SYS_CFG_M55C1_DECODE="APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS=1 SPEECH_ALGO_DSP=CP_SUBSYS"
    M55C1_CFG_DECODE="BECO=1 ENABLE_CALCU_CPU_FREQ_LOG=1
    APP_MCPP_CLI=CP_SUBSYS APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS=1 SPEECH_ALGO_DSP=bes SPEECH_CODEC_CAPTURE_CHANNEL_NUM=$MIC_NUM $ENC_ALGO_M55C1 CHIP_SUBSYS_M55C1=1"
fi

if [ ! -z $PSAP_SW_APP ];then
    SYS_PSAP_SW_CFG="PSAP_SW_APP=1 CHIP_DMA_CFG_IDX=3 BTH_AS_MAIN_MCU=0 PSAP_SW_ALGO=bes DMA_RPC_SVR_CORE=CP"
    M55C1_CFG_PSAP="PSAP_SW_APP=1 CHIP_DMA_CFG_IDX=3 BTH_AS_MAIN_MCU=0 PSAP_SW_ALGO=bes DMA_RPC_SVR_CORE=CP"
fi

if [ ! -z $FIR_BUILD_ON_C2 ];then
    SYS_FIR_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 ANC_ASSIST_SAMPLE_RATE_MAX=32000 ANC_ASSIST_ENABLED=1 FREEMAN_ENABLED_STERO=0 VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=BTH FIR_ADAPT_ANC_DSP=CP_SUBSYS1 M55C2_MAIN_RAM_USE_SYS_RAM=1 ANC_APP=1"
    M55C2_CFG_FIR="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1 FREEMAN_ENABLED_STERO=0 VOICE_ASSIST_FIR_LMS_ENABLED=1 APP_RPC_M55_CP_SUBSYS1_EN=1"
    M55C2_CMD_CFG="CHIP_SUBSYS_M55C2=1 CP1_SUBSYS_TRC_TO_MCU=1 USE_MEM_CFG=1 M55C2_MAIN_RAM_USE_SYS_RAM=1 WIFI_TWS=1 NOAPP=0 NOSTD=0"
    BUILD_M55C2_CMD="make T=cp_subsys1 CHIP=best1607 -j $M55C2_CMD_CFG $M55C2_CFG_FIR"
fi

if [ ! -z $M55C1_DECODE ] || [ ! -z $PSAP_SW_APP ];then
    SYS_BUILD_M55C1_CFG="CHIP_HAS_CP=1 CROSS_CORE_HEAP_SIZE=0x1E000 CP_SUBSYS_TRC_TO_MCU=1 APP_DSP_M55=1 APP_RPC_ENABLE=1 APP_RPC_BTH_M55_EN=1
    APP_CUST_IPC=1 $SYS_CFG_M55C1_DECODE $SYS_PSAP_SW_CFG CROSS_CORE_CP_SUBSYS=1"
    M55C1_CMD_CFG="USE_MEM_CFG=1 CHIP=best1607 NOAPP=0 NOSTD=0 CP_SUBSYS_TRC_TO_MCU=1 APP_RPC_MCU_CP_EN=1
    APP_RPC_BTH_M55_EN=1 APP_CUST_IPC=1 all lst GEN_LIB=$GEN_LIB $CFG_LHDC $M55C1_CFG_PSAP WIFI_TWS=1"
    BUILD_M55C1_CMD="make -j8 T=cp_subsys $M55C1_CMD_CFG $M55C1_CFG_DECODE BES_LIB_DIR=lib/bes/$CHIP/$CUST_LIB_DIR/cp_subsys/"
fi

if [ ! -z $FIR_BUILD_ON_C2 ];then
    SYS_FIR_CFG="CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1 APP_MCPP_CLI=M55 APP_MCPP_M55_CP_SUBSYS1=1 ANC_ASSIST_SAMPLE_RATE_MAX=32000 ANC_ASSIST_ENABLED=1 FREEMAN_ENABLED_STERO=0 VOICE_ASSIST_FIR_LMS_ENABLED=1 VOICE_ASSIST_ANC=BTH FIR_ADAPT_ANC_DSP=CP_SUBSYS1 M55C2_MAIN_RAM_USE_SYS_RAM=1 ANC_APP=1"
    M55C2_CFG_FIR="APP_MCPP_CLI=CP_SUBSYS1 APP_MCPP_SRV=1 APP_MCPP_M55_CP_SUBSYS1=1 FIR_ADAPT_ANC_DSP=CP_SUBSYS1 FREEMAN_ENABLED_STERO=0 VOICE_ASSIST_FIR_LMS_ENABLED=1 APP_RPC_M55_CP_SUBSYS1_EN=1"
fi

if [ ! -z $M55C2_ENABLE ];then
    M55C2_SYS_CFG="M55C2_MAIN_RAM_USE_SYS_RAM=1 CP_SUBSYS1_TEST=1 CP_SUBSYS1_TRC_TO_MCU=1"
    M55C2_SUBSYS_CFG="M55C2_MAIN_RAM_USE_SYS_RAM=1 CP_SUBSYS1_TRC_TO_MCU=1 CHIP_SUBSYS_M55C2=1 USE_MEM_CFG=1 WIFI_TWS=1 NOAPP=0 NOSTD=0"
    BUILD_M55C2_CMD="make -j8 T=$TARGET_NAME_M55C2 CHIP=$CHIP $M55C2_SUBSYS_CFG $SUBSYS1_PSAP_CFG $M55C2_CFG_FIR $CFG_LST"
fi

# BT
if [ "$BT_NATIVE_SUPPORT" == "1" ];then
    CFG_BT="BT_NATIVE_SUPPORT=$BT_NATIVE_SUPPORT IBRT=1 IBRT_UI=1 POWER_ON_OPEN_BOX_ENABLED=1
    POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 IBRT_UI_MASTER_ON_TWS_DISCONNECTED=0
    UTILS_ESHELL_BT_TEST=$UTILS_ESHELL_BT_TEST BLE=1 BT_WATCH_APP=0 ANC_APP=$ANC_APP
    CUSTOMER_DEFINE_ADV_DATA=0 CTKD_ENABLE=1 HFP_SUPPORT_LC3_SWB=0 BT_SOURCE=$BT_SOURCE BT_A2DP_SRC_ROLE=$BT_A2DP_SRC_ROLE BT_HFP_AG_ROLE=$BT_HFP_AG_ROLE "
fi

# WIFI BT coexist
if [ "$WIFI_BT_COEX_SUPPORT" == "1" ];then
    CFG_WIFI_BT_COEX="WIFI_BT_COEX_SUPPORT=$WIFI_BT_COEX_SUPPORT WIFI_BT_COEX_SERVICE_CONN=$CONN"
else
    CFG_WIFI_BT_COEX="WIFI_BT_COEX_SUPPORT=$WIFI_BT_COEX_SUPPORT"
fi
# AUDIO
CFG_AUDIO="AF_EN=1 MULTIMEDIA=1 AF_DEVICE_INT_CODEC=1 AUDIO_OUTPUT_DAC2=1 AUDIO_OUTPUT_DAC3=1 $EQ_DIV $I2S_CFG $CFG_LHDC
    FDKAAC_SUPPORT_ADTS=1 AUDIO_RESAMPLE=1 AUDIO_ADC_DC_AUTO_CALIB=0 AUDIO_OUTPUT_DC_AUTO_CALIB=1 VOICE_PROMPT=1 AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED=1"
# ENC
if [ ! -z $ENC_ALGO_SYS ];then
    CFG_ENC="$ENC_ALGO_SYS $BECO_CFG_SYS"
fi
# XPLAY
if [ ! -z $XPLAY_SUPPORT ] && [ $XPLAY_VERSION == "v2" ];then
    CFG_XPLAY_NET_MUSIC="NET_MUSIC_SUPPORT=1 NET_MUSIC_BASE_SUPPORT=1 NM_BASE_SINK_VERSION=v2 NET_MUSIC_APP_SUPPORT=1 APP_NET_MUSIC_XPLAY_SUPPORT=1"
    CFG_XPLAY_FLASH="XPLAY_INFO_IN_FLASH=1 WIFI_USERDATA_SECTION_SIZE=0x1000 WIFI_SECTION_ENABLED=1"
    CFG_XPLAY_AUDIO="AUD_PLL_DOUBLE=0 AF_DEVICE_I2S=1 I2S0_IOMUX_INDEX=45 AUDIO_RESAMPLE=1"
    if [ ! -z $XPLAY_DONGLE ];then
        CFG_XPLAY_USB_AUDIO="XPLAY_USB_SRC_SUPPORT=1 WIFI_USB_AUDIO_SUPPORT=1 USB_AUDIO_DYN_CFG=0 USB_AUDIO_48K=1 USB_AUDIO_16BIT=1 USB_AUDIO_24BIT=0 USB_AUDIO_SEND_24BIT=0 USB_PLUGOUT_DET=1 USB_AUDIO_RECV_ENABLE=1 USB_AUDIO_RECV_CHAN=2 USB_AUDIO_SEND_CHAN=1 USB_AUDIO_CDC_COMPOSITE=0 USB_I2S_APP=0 USB_I2S_ID=0 USB_HIGH_SPEED=1 USB_AUDIO_96K=0"
    fi
    CFG_XPLAY="XPLAY_SUPPORT=1 XPLAY_MASTER_SUPPORT=1 XPLAY_VERSION=v2 XPLAY_ADHOC_SUPPORT=0 XPLAY_MASTER_RX_SUPPORT=1 XPLAY_STREAMER_SUPPORT=1 $CFG_XPLAY_NET_MUSIC $CFG_XPLAY_FLASH $CFG_XPLAY_AUDIO $CFG_XPLAY_USB_AUDIO"
elif [ ! -z $XPLAY_SUPPORT ];then
    CFG_XPLAY_RELEASE="XPLAY_FRAMEWORK=$XPLAY_FRAMEWORK"
    CFG_XPLAY_ERPC="NET_ERPC_SUPPORT=0 XPLAY_ERPC_SUPPORT=0"
    CFG_XPLAY_NET_MUSIC="NET_MUSIC_SUPPORT=1 NET_MUSIC_BASE_SUPPORT=1 NM_BASE_SINK_VERSION=v2 NET_MUSIC_SINK_TRIGGER_SUPPORT=1 NET_MUSIC_SINK_TRIGGER_P2P_SUPPORT=1 HTTPD_THREAD_STACK_SIZE=0x1000 CPTHREAD_STACK_MIN=0x1000"
    CFG_XPLAY_FLASH="XPLAY_INFO_IN_FLASH=1 WIFI_USERDATA_SECTION_SIZE=0x1000 WIFI_SECTION_ENABLED=1"
    CFG_XPLAY_AUDIO="AUD_PLL_DOUBLE=0 AF_DEVICE_I2S=0 I2S0_IOMUX_INDEX=45 AUDIO_RESAMPLE=1 XPLAY_DECODER_SUPPORT=1 XPLAY_DECODER_AAC_SUPPORT=1"
    CFG_XPLAY="XPLAY_SUPPORT=1 XPLAY_STREAMER_SUPPORT=1 XPLAY_ALLOCATOR_MULTI_HEAP_SUPPORT=0 $CFG_XPLAY_NET_MUSIC $CFG_XPLAY_FLASH $CFG_XPLAY_AUDIO $CFG_XPLAY_ERPC $CFG_XPLAY_RELEASE"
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
    CFG_OTA_COPY="OTA_BOOT_INFO_OFFSET=0x18000 OTA_REBOOT_FLASH_REMAP=0 FLASH_REMAP=0 -j8"
    CFG_SINGLE_WIRE="SINGLE_WIRE_UART_PMU=1 UTILS_ESHELL_OTA_TEST=1 SINGLE_WIRE_UART_PORT=3 SINGLE_WIRE_UART_TEST=1"
fi
#WIFI_OTA_AB
if [[ $BES_OTA_WIFI == "AB" ]];then
    # flash map: FLASH_SIZE=0x800000 OTA_BOOT_INFO_OFFSET=0x18000 OTA_CODE_OFFSET=0x20000
    # OTA_REMAP_OFFSET=0x3E0000
    # OTA_REMAP_OFFSET=（$(FLASH_SIZE) - $(OTA_CODE_OFFSET) - (| ...user_data,reserved,factroy... |)）/ 2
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
CFG_SYSTEM="KERNEL=FREERTOS OS_DYNAMIC_MEM_SIZE=0xE0000 OS_HEAP_SIZE=0xD0000 OS_TASKCNT=50"
# USB EMMC
if [ ! -z $USB_MSD ];then
    CFG_USB_EMMC="MTP_ENABLE=0 USB_TEST_ENABLE=1 SDMMC0_PULLUP_ENABLE=1 AOS_FS_ENABLE=1"
    # NET
    CFG_NET="LWIP_COMPAT_SOCKETS=1 NET_LIBCURL_SUPPORT=1 NET_MBEDTLS_SUPPORT=$NET_MBEDTLS_SUPPORT"
elif [ ! -z $USB_MTP ];then
    CFG_USB_EMMC="MTP_ENABLE=1 USB_TEST_ENABLE=1 SDMMC0_PULLUP_ENABLE=1 SDMMC_ENABLE=1 AOS_FS_ENABLE=1 LD_NOSYS_SPEC=1"
    CFG_NET="LWIP_COMPAT_SOCKETS=1 NET_LIBCURL_SUPPORT=1 NET_MBEDTLS_SUPPORT=$NET_MBEDTLS_SUPPORT"
fi
# LIBRWS
if [ -n "$LIBRWS_CFG" ];then
    CFG_NET="$CFG_NET $LIBRWS_CFG"
fi
# Capsensor
if [ ! -z $CAPSENSOR_ENABLE ];then
    CFG_CAPSENSOR="CAPSENSOR_ENABLE=1 CAPSENSOR_WEAR=1 CAPSENSOR_TOUCH=1  CAPSENSOR_SLIDE=0 CAPSENSOR_SPP_SERVER=1 CAPSENSOR_TRACE_DEBUG=0"
fi

# websvr
if [ "$WEBSVR" == "1" ];then
    # CONFIG_FS_TMPFS=1 AOS_FS_ENABLE=1 # LWIP_MEM_SIZE=0x30000 NETBUF_RX_THRESHOLD=0x2A000  # uncomment to use tmpfs to verify websvr file upload/download (RAM fs, lost on reboot)
    # AUDIO_BUFFER_SIZE=61440 # Limit audio dynamic memory allocation to prevent heap overflow when tmpfs is enabled
    # OS_HEAP_SIZE=0x98000 # shrink OS heap 832K->608K to enlarge syspool, enable websvr+rec coexistence
    # AUDIO_BUFFER_SIZE=32768 # use default 32K playback buffer instead of 100K to save syspool
    CFG_WEBSVR="NET_WEBSVR_SUPPORT=1 WEBSVR_VERSION=v2 WEBSVR_FILE_SYS_SUPPORT=1 AOS_FS_ENABLE=1 
    OS_HEAP_SIZE=0x98000 AUDIO_BUFFER_SIZE=32768
    LWIP_MEM_SIZE=0x30000 NETBUF_RX_THRESHOLD=0x2A000
    NET_MUSIC_SUPPORT=1 NET_MUSIC_BASE_SUPPORT=1"


fi
# EMMC
if [ "$EMMC" == "1" ];then
    CFG_EMMC="EMMC_ENABLE=1 AOS_FS_ENABLE=1"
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
echo CFG_SINGLE_WIRE=$CFG_SINGLE_WIRE
echo CFG_SYSTEM=$CFG_SYSTEM
echo CFG_USB_EMMC=$CFG_USB_EMMC
echo CFG_NET=$CFG_NET
echo CFG_CAPSENSOR=$CFG_CAPSENSOR
echo SYS_BUILD_M55C1_CFG=$SYS_BUILD_M55C1_CFG
echo USB_AUDIO_CFG=$USB_AUDIO_CFG
echo HW_ENCRY_CFG=$HW_ENCRY_CFG
echo CFG_MALINKER=$CFG_MALINKER
echo CFG_WEBSVR=$CFG_WEBSVR
echo CFG_EMMC=$CFG_EMMC
echo APSRAM_ENABLE=$APSRAM_ENABLE
echo APSRAM_SPEED=$APSRAM_SPEED
echo MEM_USE_BBPLL=$MEM_USE_BBPLL
echo CFG_PMU=$CFG_PMU
echo M55C2_SYS_CFG=$M55C2_SYS_CFG
echo SYS_FIR_CFG=$SYS_FIR_CFG
echo M55C2_CFG_FIR=$M55C2_CFG_FIR
echo M55C2_CMD_CFG=$M55C2_CMD_CFG
echo U55_CFG=$U55_CFG
echo CUST_LIB_DIR=$CUST_LIB_DIR CHIP=$CHIP

if [ ! -z $RELEASE ] || [ ! -z $BUILD_CLEAN ];then
    make -j8 T=$TARGET_NAME allclean
    make -j8 T=cp_subsys allclean
    if [ $SDK == "0" ];then
        make -j8 T=$TARGET_NAME_OTA allclean
    fi
    if [ -d out/${TARGET_NAME}_mini ];then
        rm -rf out/${TARGET_NAME}_mini
    fi
    if [ ! -z $BUILD_CLEAN ];then
        exit
    fi
fi

BUILD_COMMON_CMD="BTH_AS_MAIN_MCU=$BTH_AS_MAIN_MCU CHIP_SUBSYS=$CHIP_SUBSYS FLASH_SIZE=$FLASH_SIZE
    USE_MEM_CFG=1 DEBUG_PORT=1 UART0_IOMUX_INDEX=4 TRACE_BAUD_RATE=2000000 TRACE_BUF_SIZE=32768
    LIBMBEDTLS=1 HW_CHECKSUM_EN=0 NO_PWRKEY=0 AIOT_FACTORY_EN=1 GPIO_WAKEUP_ENABLE=1 UTILS_ESHELL_EN=$UTILS_ESHELL_EN
    APSRAM_ENABLE=$APSRAM_ENABLE BOOT_CODE_IN_RAM=$BOOT_CODE_IN_RAM APSRAM_SPEED=$APSRAM_SPEED MEM_USE_BBPLL=$MEM_USE_BBPLL
    IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 GEN_LIB=$GEN_LIB SDK=$SDK SECURE_BOOT=$SECURE_BOOT WIFI_TWS=1 RTOS_IN_RAM=1
    BES_LIB_DIR=lib/bes/$CHIP/$CUST_LIB_DIR/m55c0/"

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
    $CFG_SINGLE_WIRE
    $CFG_CAPSENSOR
    $CFG_USB_EMMC
    $CFG_BTRXCMD
    $CFG_ENABLE_LEA
    $CFG_DUAL_MIC_REC
    $OPUS_CFG
    $USB_AUDIO_CFG
    $HW_ENCRY_CFG
    $CFG_MALINKER
    $CFG_WEBSVR
    $CFG_EMMC
    $CFG_PMU
    $M55C2_SYS_CFG
    $U55_CFG
    $SPP_TRACE_CFG
    $SPEECH_TUNING_CFG
    $SYS_FIR_CFG
    $INPUT_CMD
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
    $CFG_SINGLE_WIRE
    $CFG_PMU
    $INPUT_CMD
    $CFG_LST -j16"

# start build fw
if [ ! -z $BES_OTA ] || [ ! -z $RELEASE ];then
    BUILD_OTACOPY_CMD="make T=$TARGET_NAME_OTA CHIP=best1607 -j8 DEBUG=1 DEBUG_PORT=1 BTH_AS_MAIN_MCU=$BTH_AS_MAIN_MCU CHIP_SUBSYS=$CHIP_SUBSYS $CFG_PMU \
        $CFG_OTA_COPY FLASH_SIZE=$FLASH_SIZE OTA_BOOT_TO_DUAL_CHIP=0 OTA_BARE_BOOT=0 SECURE_BOOT=$SECURE_BOOT GEN_LIB=$GEN_LIB OTA_BIN_COMPRESSED=0 \
        SINGLE_WIRE_DOWNLOAD=1 SINGLE_WIRE_UART_PORT=3 SYS_AS_MAIN=1 SUBSYS_FLASH_BOOT=1 SINGLE_WIRE_UART_PMU=1 PROGRAMMER_HAL_FULL_INIT=1 \
        BES_LIB_DIR=lib/bes/$CHIP/$CUST_LIB_DIR/ota_copy/ all lst"

    echo $BUILD_OTACOPY_CMD

    # secure
    # make T=$TARGET_NAME_OTA -j8 CHIP=ohos_best1607 OTA_REBOOT_FLASH_REMAP=1 FLASH_REMAP=1 \
    #     FLASH_SIZE=$FLASH_SIZE SECURE_BOOT=1 USER_SECURE_BOOT=1 FLASH_SECURITY_REGISTER=1 GEN_LIB=1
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

# build MAIN Parameters
BUILD_MAIN_CMD_FINAL="make T=$TARGET_NAME $BUILD_MAIN_CMD $SYS_BUILD_M55C1_CFG $USB_AUDIO_CFG $CFG_XPLAY_USB_AUDIO $SYS_FIR_CFG"

if [ ! -z $RELEASE ];then
    # rm libs
    rm -rf lib/bes/*.a
    rm -rf multimedia/lib/*.a
    rm -rf out/${TARGET_NAME}
    # build boot
    $BUILD_OTACOPY_CMD
    # CP BUILD:
    make -j16 T=cp_subsys allclean
    $BUILD_M55C1_CMD
    make -j16 T=$TARGET_NAME allclean
else
    # build boot
    if [ ! -z $BES_OTA ] || [ ! -z $RELEASE ];then
        $BUILD_OTACOPY_CMD
    fi
    # build cp
    if [ ! -z $M55C1_DECODE ] || [ ! -z $PSAP_SW_APP ];then
        $BUILD_M55C1_CMD
    fi
    if [ ! -z $M55C2_ENABLE ];then
        $BUILD_M55C2_CMD
    fi
fi

# build MAIN BIN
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
if [ ! -z $M55C2_ENABLE ];then
echo $M55C2_ENABLE
fi
if [ ! -z $M55C1_DECODE ] || [ ! -z $PSAP_SW_APP ];then
echo $BUILD_M55C2_CMD
fi
echo ""
echo $BUILD_MAIN_CMD_FINAL
echo "---------------------------------"

if [ ! -z $RELEASE ];then
    CHIPID=$CHIP
    TARGET_LIST=$TARGET_NAME
    EXPORT_FILE_DIR="tools/cust/$(basename "$0")"
    . `dirname $0`/../relsw_best1607_tws $TARGET_NAME"_"$DATE"_"$commitid WORKING
    . `dirname $0`/../release/relsw_ibrt_common
fi
