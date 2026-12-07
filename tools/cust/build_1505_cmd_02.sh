#!/bin/bash
[ -z "$1" ] && {
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/cust/build_1505_cmd_02.sh chip=best1505 tgt=best1505_ibrt ota=1

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/cust/build_1505_cmd_02.sh chip=best1505 tgt=best1505_ibrt ota=1 release=1

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo "chip=xxx",                    build with CHIP=xxx
    echo "tgt=xxx",                     build with T=xxx
    echo "ota=1",                       build with bes ota function enable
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

BTH_CUSTOMER_CFG="NO_CP=1 A2DP_CP_ACCEL=0 SCO_CP_ACCEL=0 APP_TRACE_RX_ENABLE=1 TRACE_BUF_SIZE=20*1024 AUDIO_BUFFER_SIZE=32*1024 \
IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 BLE=1 BLE_AUDIO_ENABLED=1 DEBUG_PORT=1 NO_WDT=1 AUDIO_OUTPUT_DC_AUTO_CALIB=0 BT_LOG_POWEROFF=0 \
POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 OS_DYNAMIC_MEM_SIZE=0x8000 FAST_XRAM_SECTION_SIZE=0xF000 CHIP_HAS_USB=1 \
SPLIT_CORE_M_CORE_L=0 BT_PATCH_USE_SRAM=1 BTC_PLAYTIME_CAP0_IOMUX_INDEX=02 RM_CTRL_ENABLE=1 "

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
            BES_OTA="BES_OTA=1 TOTA_v2=1 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 \
                USB_HID_DIRECT_HEADSET_OTA_ENABLE=1 USB_OTA_ENABLE=1 USB_AUDIO_HID_OTA_ENABLE=1 BT_USB_AUDIO_DUAL_MODE=1 FREEMAN_OTA_ENABLE=1"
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

# bes lib output dir (used by GEN_LIB=1 when release=1)
LIB_DIR="lib/bes/${CHIPID}/1505_02"
LIB_DIR_CFG="BES_LIB_DIR=${LIB_DIR}"

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

if [ -n "$RELEASE" ] || [ -n "$CFG_ALLCLEAN" ];then
    echo -e "rm old lib: ${LIB_DIR}"
    [ -n "$LIB_DIR" ] && rm -rf "$LIB_DIR"
    rm -rf out
fi

bootloader_build_cmd="T=prod_test/ota_copy -j8 OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1 OTA_BIN_COMPRESSED=1 \
OTA_REBOOT_FLASH_REMAP=0 USE_MEM_CFG=1 CHIP=${CHIPID} ${GEN_LIB} ${LIB_DIR_CFG}"

bth_build_cmd="T=${TARGET_LIST} CHIP=${CHIPID} -j8 ${BTH_CUSTOMER_CFG} \
${BES_OTA} ${CFG_LST} ${CFG_I2C_DEBUG} ${BT_TPORTS_CFG} \
${CFG_CLEAN} ${CFG_ALLCLEAN} ${GEN_LIB} ${LIB_DIR_CFG}"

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

    EXPORT_FILE_DIR="$EXPORT_FILE_DIR
    `cat <<-EOF
    tools/build_1505_sony_sdk.sh
    tools/generate_multi_ota_image_info.py
    `
    "
    . `dirname $0`/relsw_ibrt_common.sh
fi
################################### end of release script ###################################
