#!/bin/bash
[ -z "$1" ] && {
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo tws bt case ./tools/build_1505_tws.sh chip=best1505 tgt=best1505_ibrt cp_decode=1 ota=1 lea=1
    echo dongle case ./tools/build_1505_tws.sh chip=best1505 tgt=best1505_ibrt cp_decode=1 ota=1 lea=1 hdt=1 headset=1 interval=5000

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/build_1505_tws.sh chip=best1505 tgt=best1505_ibrt cp_decode=1 ota=1 release=1

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo "chip=xxx",                    build with CHIP=xxx
    echo "tgt=xxx",                     build with T=xxx
    echo "ota=1",                       build with bes ota function enable
    echo "anc=1",                       build with anc enable
    echo "psap=1",                      build with psap enable
    echo "mcpp=1",                      build with mcpp enable
    echo "lhdc=1",                      build with LHDC enable
    echo "ldac=1",                      build with LDAC enable
    echo "gfps=1",                      build with google feature enable
    echo "cp_decode=1",                 build with cp a2dp/lc3 decode
    echo "lea=1",                       build with le audio
    echo "bleonly=1",                   build with ble without bt
    echo "lst=1",                       build with all lst
    echo "release=1",                   build with release
    echo ""

    exit
}

#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

# build param:
# default settings:

BTH_CUSTOMER_CFG="POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 BT_PATCH_USE_SRAM=1 TWS_MEM_CFG=1 \
IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 APP_TRACE_RX_ENABLE=1 NO_WDT=1"

CTKD_CFG="CTKD_ENABLE=0 POWER_ON_ENTER_BOTH_SCAN_MODE=1 IS_CTKD_OVER_BR_EDR_ENABLED=0"

for arg in "$@"
do
    case "$arg" in
        # check param starts with "chip="
        "chip="*)
            # get right value of "chip="
            CHIPID="${arg#chip=}"
            ;;
        # check param starts with "tgt="
        "tgt="*)
            # get right value of "tgt="
            TARGET_LIST="${arg#tgt=}"
            ;;
        "lst=1")
            CFG_LST="all lst"
            ;;
        "i2c_debug=1")
            CFG_I2C_DEBUG="DEBUG_PORT=2"
            ;;
        "tports=1")
            BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1"
            ;;
        "tports=c9")
            BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xc9c9"
            ;;
        "clean=1")
            CFG_CLEAN="clean"
            ;;
        "allclean=1")
            CFG_ALLCLEAN="allclean"
            ;;
        "release=1")
            RELEASE=1
            GEN_LIB="GEN_LIB=1"
            ;;
        "ota=1")
            OTA=1
            BES_OTA="BES_OTA=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"
            ;;
        "anc=1")
            BTH_ANC_CFG="ANC_APP=1"
            ;;
        "psap=1")
            BTH_PSAP_CFG="PSAP_SW_APP=1"
            ;;
        "mcpp=1")
            #todo
            BTH_MCPP_CFG=" "
            ;;
        "cp_decode=1")
            BTH_DECODE_CP_DECODER_CFG="CHIP_HAS_CP=1 AOB_CODEC_CP=1 CP_FLASH_ACCESS=1 LC3_IN_ROM_V2=1"
            ;;
        "gfps=1")
            GFPS_CFG="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"
            ;;
        "gemini=1")
            GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_ON_CORE=MAIN"
            ;;
        "lea=1")
            BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1"
            ;;
        "bleonly=1")
            BTH_BLE_ONLY_CFG="BLE_ONLY_ENABLED=1"
            ;;
        "lhdc=1")
            CFG_LHDC="A2DP_LHDC_ON=1 A2DP_LHDC_V3=1 A2DP_LHDCV5_ON=1"
            ;;
        "ldac=1")
            CFG_LDAC="A2DP_LDAC_ON=1"
            ;;
        interval=*)
            CFG_DONGLE_INTERVAL="${arg#*=}"
            ;;
        "delay_test=1")
            DELAY_TEST_CFG="ENABLE_ISO_TIME_CHECK=1"
            ;;
        "hdt=1")
            HDT_CFG="HDT_SUPPORT=1 HDT_LE_SUPPORT=1 HDT_HW_AGC=0 BT_LOG_POWEROFF=0 HDTP_LE_SUPPORT=1"
            ;;
        "5g=1")
            CFG_5G_ENABLE=1
            ;;
        "5g=1")
            CFG_5G_ENABLE=1
            ;;
        "headset=1")
            CFG_LEA_CHANNEL="BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=1 BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_HEADSET FREEMAN_ENABLED_STERO=1 \
            BLE_USB_AUDIO_IS_HEADSET_ROLE=1 FAST_XRAM_SECTION_SIZE=0x12000 LEA_MEM_CFG=1 BLE_AUDIO_IS_USE_24_BIT_DEPTH=1 BLE_AUDIO_SPEECH_ALGORITHM_SUPPORT=0"
            ;;
        *)
            # 默认分支：捕获未识别的参数
            echo "unknown arg: $arg"
            exit 1
            ;;
    esac
done

[ -z "$CHIPID" ] && {
    echo "chip= is required";
    exit 1;
}

[ -z "$TARGET_LIST" ] && {
    echo "tgt= is required";
    exit 1;
}

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1505_01"

if [ ! -z "${CFG_DONGLE_INTERVAL}" ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} DONGLE_INTERVAL_US=${CFG_DONGLE_INTERVAL}"
if [ "${CFG_DONGLE_INTERVAL}" -eq 2500 ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AOB_LOW_LATENCY_2_5_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
elif [ "${CFG_DONGLE_INTERVAL}" -eq 5000 ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} LC3PLUS_SUPPORT=1 AOB_LOW_LATENCY_MODE=1 AF_DELAY_HANDLE_DMA_IRQ_SUPPORT=1"
elif [ "${CFG_DONGLE_INTERVAL}" -eq 7500 ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} BLE_AUDIO_FRAME_DUR_7_5MS=1"
fi
fi

if [ ! -z "${CFG_5G_ENABLE}" ]; then
HDT_CFG="${HDT_CFG} HDTP_LE_SUPPORT=1 TX_IQ_CAL_5G=1"
BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xd8d8"
fi

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

if [ -n "$RELEASE" ] || [ -n "$CFG_ALLCLEAN" ];then
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    [ -n "$LIB_DIR" ] && rm -rf "$LIB_DIR"
    rm -rf out
fi

bootloader_build_cmd="T=prod_test/ota_copy -j8 OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1 \
CHIP=${CHIPID} ${SECURE_BOOT_FLAGS} ${TZ_BOOT_FLAGS} ${OTA_TZ_FLAGS} ${OTA_BIN_COMPRESSED} ${GEN_LIB} ${LIB_DIR_CFG}"

bth_build_cmd="T=${TARGET_LIST} CHIP=${CHIPID} ${BTH_CUSTOMER_CFG} -j8 CP_AS_SUBSYS=0 DAC_DRE_ENABLE=0 AUDIO_RESAMPLE=1 AUDIO_OUTPUT_DC_AUTO_CALIB=0 \
${BTH_ANC_CFG} ${BTH_PSAP_CFG} ${BTH_MCPP_CFG} ${BTH_DECODE_CP_DECODER_CFG} \
${GFPS_CFG} ${GEMINI_CFG} ${BTH_LEA_ENABLE_CFG} ${BTH_BLE_ONLY_CFG} ${CTKD_CFG} \
${CFG_LHDC} ${CFG_LDAC} ${BES_OTA} ${CFG_ISO_INTERVAL} \
${CFG_LST} ${CFG_I2C_DEBUG} ${BT_TPORTS_CFG} ${LOW_LATENCY_CFG} ${DELAY_TEST_CFG} \
${CFG_CLEAN} ${CFG_ALLCLEAN} ${CFG_LEA_CHANNEL} ${HDT_CFG} ${GEN_LIB} ${LIB_DIR_CFG}"

if [ -n "$OTA" ];then
    make $bootloader_build_cmd || exit $?
fi
make $bth_build_cmd || exit $?
if [ -n "$OTA" ];then
    echo "bootloader_build_cmd: "
    echo "make $bootloader_build_cmd"
fi
echo "bth_build_cmd: "
echo "make $bth_build_cmd"
echo ""

################################### end of build  start ###################################

################################### release script ###################################
if [ -n "$RELEASE" ];then
    . `dirname $0`/release/relsw_ibrt_common
fi
################################### end of release script ###################################
