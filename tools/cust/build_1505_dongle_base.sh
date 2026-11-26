#!/bin/bash
[ -z "$1" ] && {
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/build_1505_dongle.sh chip=best1505 tgt=best1505_ibrt ota=1 lea=1 uac=1 hdt=1 headset_dongle interval=5000 dongle_tx_bitrate=64 dongle_rx_bitrate=64 cp_decode=1

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/build_1505_dongle.sh chip=best1505 tgt=best1505_ibrt ota=1 lea=1 uac=1 hdt=1 headset_dongle interval=5000 dongle_tx_bitrate=64 dongle_rx_bitrate=64 release=1

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo "chip=xxx",                    build with CHIP=xxx
    echo "tgt=xxx",                     build with T=xxx
    echo "ota=1",                       build with bes ota function enable
    echo "mcpp=1",                      build with mcpp enable
    echo "cp_decode=1",                 build with cp a2dp/lc3 decode
    echo "lea=1",                       build with le audio
    echo "bleonly=1",                   build with ble without bt
    echo "uac=1",                       build with usb audio
    echo "le_dongle=1",                 build with le dongle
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

BTH_CUSTOMER_CFG="POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=1 BT_PATCH_USE_SRAM=1 \
IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
TRACE_BUF_SIZE=30*1024"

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
            BES_OTA="BES_OTA=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 TOTA_v2=1 OTA_OVER_TOTA_ENABLED=0 OTA_ENABLE=1 BES_OTA=1 FREEMAN_OTA_ENABLE=1 CFG_APP_DATAPATH_CLIENT=1 \
            CFG_APP_DATAPATH_SERVER=1 TOTA_CROSS_CHIP_OTA=1 TOTA_CROSS_CHIP_OTA_ROLE_IS_DONGLE=1 USB_OTA_ENABLE=1"
            ;;
        "mcpp=1")
            #todo
            BTH_MCPP_CFG=" "
            ;;
        "lea=1")
            BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1 GAF_MUSIC_PLC_ON=0 CHIP_HAS_CP=0 AOB_CODEC_CP=0 FAST_XRAM_SECTION_SIZE=0x9000 AUDIO_BUFFER_SIZE=90*1024 LEA_MEM_CFG=1"
            ;;
        "cp_decode=1")
            BTH_DECODE_CP_DECODER_CFG="A2DP_CP_ACCEL=1 CHIP_HAS_CP=1 AOB_CODEC_CP=1 CP_FLASH_ACCESS=1 ISO_USE_INTERSYS2=1 CP_BTRAM_ACCESS=1"
            BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} A2DP_SBC_PLC_ENABLED=1 A2DP_AAC_PLC_ENABLED=1 A2DP_LDAC_PLC_ENABLED=1 A2DP_AAC_ON=0"
            ;;
        "bleonly=1")
            BTH_BLE_ONLY_CFG="BLE_ONLY_ENABLED=1"
            ;;
        "uac=1")
            USB_AUDIO_CFG="USB_AUDIO_DYN_CFG=0 USB_AUDIO_48K=1 USB_AUDIO_UAC2=0 FREEMAN_ENABLED_STERO=1 USB_AUDIO_RECV_CHAN=2 USB_AUDIO_SEND_CHAN=1 USB_AUDIO_44_1K=0 USB_AUDIO_16K=0 BLE_AUDIO_24BIT=0 USB_AUDIO_16BIT=1 USB_AUDIO_32BIT=0 USB_AUDIO_24BIT=0 AUDIO_PLAYBACK_24BIT=0"
            ;;
        dongle_tx_bitrate=*)
            CFG_DONGLE_TX_BITRATE="${arg#*=}"
            ;;
        dongle_rx_bitrate=*)
            CFG_DONGLE_RX_BITRATE="${arg#*=}"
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
        "headset_dongle")
            LEA_DONGLE_CFG="APP_USB_A2DP_SOURCE=1 AOB_MOBILE_ENABLED=1 LC3PLUS_SUPPORT=1 BLE_USB_AUDIO_IS_DONGLE_ROLE=1 \
            BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_DONGLE IBRT=1 IBRT_UI=1 BT_SOURCE=1 BLE_USB_AUDIO_SUPPORT=1 BLE_AUDIO_CENTRAL_APP_ENABLED=1 \
            BT_HFP_AG_ROLE=1 BT_A2DP_SRC_ROLE=1 APP_USB_A2DP_SOURCE=1 USB_AUDIO_48K=1 FREEMAN_ENABLED_STERO=1 BLE_AUDIO_24BIT=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=0 \
            INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 LIST_NUM=30 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=1 BT_PATCH_USE_SRAM=1 LC3_IN_ROM_V2=1"
            ;;
        "tws_dongle")
            LEA_DONGLE_CFG="APP_USB_A2DP_SOURCE=1 AOB_MOBILE_ENABLED=1 LC3PLUS_SUPPORT=1 BLE_USB_AUDIO_IS_DONGLE_ROLE=1 \
            BT_SVC_FW_PRODUCT=BT_SVC_FW_PRODUCT_DONGLE IBRT=1 IBRT_UI=1 BT_SOURCE=1 BLE_USB_AUDIO_SUPPORT=1 BLE_AUDIO_CENTRAL_APP_ENABLED=1 \
            BT_HFP_AG_ROLE=1 BT_A2DP_SRC_ROLE=1 APP_USB_A2DP_SOURCE=1 USB_AUDIO_48K=1 FREEMAN_ENABLED_STERO=1 BLE_AUDIO_24BIT=0 BLE_AUDIO_IS_USE_24_BIT_DEPTH=0 \
            INTERSYS_RX_DMA_SPEEDUP=1 RTOS_IN_RAM=1 LIST_NUM=30 BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT=0 BT_PATCH_USE_SRAM=1 LC3_IN_ROM_V2=1"
            ;;
        *)
            # 默认分支：捕获未识别的参数
            echo "unknown arg: $arg"
            exit 1
            ;;
    esac
done

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$CHIPID/1505_d01"

if [ ! -z "${CFG_DONGLE_TX_BITRATE}" ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} DONGLE_TX_BITRATE_KBPS=${CFG_DONGLE_TX_BITRATE}"
fi
if [ ! -z "${CFG_DONGLE_RX_BITRATE}" ]; then
CFG_ISO_INTERVAL="${CFG_ISO_INTERVAL} DONGLE_RX_BITRATE_KBPS=${CFG_DONGLE_RX_BITRATE}"
fi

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

[ -z "$CHIPID" ] && {
    echo "chip= is required";
    exit 1;
}

[ -z "$TARGET_LIST" ] && {
    echo "tgt= is required";
    exit 1;
}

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

bth_build_cmd="T=${TARGET_LIST} CHIP=${CHIPID} ${BTH_CUSTOMER_CFG} -j16 CP_AS_SUBSYS=0 \
${BTH_MCPP_CFG} ${BTH_LEA_ENABLE_CFG} ${BTH_BLE_ONLY_CFG} ${BTH_DECODE_CP_DECODER_CFG} ${CFG_ISO_INTERVAL} \
${BES_OTA} ${CFG_LST} ${CFG_I2C_DEBUG} ${BT_TPORTS_CFG} ${LOW_LATENCY_CFG} ${DELAY_TEST_CFG} \
${CFG_CLEAN} ${CFG_ALLCLEAN} ${USB_AUDIO_CFG} ${LEA_DONGLE_CFG} ${HDT_CFG} ${GEN_LIB} ${LIB_DIR_CFG}"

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
