#!/bin/bash

#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

export CROSS_COMPILE="ccache arm-none-eabi-"

[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo "tws"
    echo ./tools/cust/build_1605_cmd_03.sh chip=best1605 tgt=best1605_ibrt build=1 bthmain=1 gg_feat=1 cp_decode=1 ldac=1 lhdc=1 lea=1 capsensor=0 mcpp_enable=1 anc=1 anc_assist_enable=1 hifi_algo=0 ota=1 psap=1
    echo ./tools/cust/build_1605_cmd_03.sh chip=best1605 tgt=best1605_ibrt build=1 bthmain=1 all_tcm_on=M55_ALL_TCM_TEST ota=1 gg_feat=1 m55_decode=1 ldac=0 lhdc=0 lea=1 capsensor=0 mcpp_enable=1 anc=1 anc_assist_enable=1 fir_lms=1

    echo "stereo"
    echo ./tools/cust/build_1605_cmd_03.sh chip=best1605 tgt=best1605_ibrt build=1 bthmain=1 gg_feat=1 cp_decode=1 mcpp_enable=1 anc=1 anc_assist_enable=1 hifi_algo=0 ota=1 stereo_enable=1

    echo "**************    release     **************"
    echo ""
    echo ./tools/cust/build_1605_cmd_03.sh chip=best1605 anc=1 anc_assist_enable=1 capsensor=1 cp_decode=1 -r

    echo ""
    echo "**************    opt start    **************"
    echo "chip=xxx",                    build with CHIP=xxx
    echo "tgt=xxx",                     build with T=xxx
    echo "all_tcm_on=xxx",              build with all_tcm_on=xxx,for example M55_ALL_TCM_TEST or DSP_ALL_TCM_TEST
    echo "bthmain=1",                   build with BTH AS MAIN SYSTEM
    echo "capsensor=1",                 build with capsensor enable
    echo "anc=1",                       build with anc enable
    echo "anc_assist_enable=1",         build with anc_assist enable
    echo "ota=1",                       build with bes ota function enable
    echo "lhdc=1",                      build with LHDC enable
    echo "ldac=1",                      build with LDAC enable
    echo "cp_decode=1",                 build with cp a2dp/lc3 decode
    echo "m55_decode=1",                build with m55 a2dp/lc3 decode
    echo "hifi_algo=1",                 build with hifi4 run mcpp algo
    echo "lea=1"                        build with le audio
    echo "psap=1"                       build with psap enable
    echo "mcpp=1"                       build with mcpp enable
    echo "gg_feat=1"                    build with google feature enable
    echo "build=1"                      build project start
    echo "-r",                          build with release
    echo "clean",                       build with clean
    echo "lst=1",                       build with all lst
    echo "tz=1"                         build with trust-zone enable
    echo "fir_lms=1"                    build with fir_lms enable
    echo ""
}

# build param:
# default settings:

#bes lib dir
LIB_DIR_CFG="BES_LIB_DIR=lib/bes/best1605/1605_03"

USB_CFG="USB_AUDIO_16K=1 USB_AUDIO_44_1K=0 USB_AUDIO_48K=1 USB_AUDIO_96K=0 \
        USB_AUDIO_16BIT=1 USB_AUDIO_24BIT=1 USB_AUDIO_32BIT=0 \
        AUDIO_PLAYBACK_24BIT=1 USB_ISO=1 \
        USB_AUDIO_DYN_CFG=1 USB_HID_COMMAND_ENABLE=1 USB_AUDIO_PLAY_CHAN=2 \
        BT_USB_AUDIO_DUAL_MODE=1 BTUSB_DUAL_MODE_SUPPORT=1 USB_HID_ZOOM_TEST=0"

BTH_CUSTOMER_CFG="BT_DIP_SUPPORT=1 AUDIO_BUFFER_SIZE=120*1024 \
                POWER_ON_ENTER_FREEMAN_PAIRING_ENABLED=1 BT_DONT_PLAY_MUTE_WHEN_A2DP_STUCK_PATCH=0 \
                IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 APP_TRACE_RX_ENABLE=1 AUDIO_DEBUG_CMD=1 \
                APP_UI_TEST_MODE_ENABLE=1 \
                TRACE_BUF_SIZE=20*1024"

OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x18000 OTA_BOOT_SIZE=0x10000 OTA_BOOT_INFO_OFFSET=0x10000"

# init INPUT_CMD
INPUT_CMD=""

input_param_check() {
    local param="$1"
    local first_letter="${param:0:1}"

    # check parap eq zero
    if [[ -z "$param" ]]; then
        return 1  # param eq zero return err_num
    fi

    # check first letter whether eq upper case
    if [[ $first_letter =~ [A-Z] ]]; then
        # delete extra space
        if [[ -z "$INPUT_CMD" ]]; then
            INPUT_CMD="$param"
        else
            INPUT_CMD="$INPUT_CMD $param"
        fi
        return 0  # param added success,return success
    else
        return 1  # first letter neq upper-case return err_num
    fi
}

for arg in $*
do
    # check param starts with "chip="
    if [[ $arg == chip=* ]]; then
        # get right value of "chip="
        CHIPID="${arg#chip=}"
    fi

    # check param starts with "tgt="
    if [[ $arg == tgt=* ]]; then
        # get right value of "tgt="
        TARGET_LIST="${arg#tgt=}"
    fi

    # check param starts with "all_tcm_on="
    if [[ $arg == all_tcm_on=* ]]; then
        # get right value of "all_tcm_on="
        ALL_TCM_ON_XX="${arg#all_tcm_on=}"
    fi

    if [ $arg == "build=1" ];then
        BUILD_SDK=1
    fi
    if [ $arg == "u55=1" ];then
        U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 ETHOSU_PLATFORM_TEST=1 TFLITE_IF_TEST=1 TFLITE_IF_TEST_MODEL=ethos-u55-256/model_10k NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
    fi
    if [ $arg == "bthmain=1" ];then
        BTH_AS_MAIN_MCU=1
        CHIP_SUBSYS=BTH
        M55_SYS_CFG="NOSTD=0 DSP_M55_TRC_TO_MCU=1 BTH_AS_MAIN_MCU=1 A2DP_AAC_ON=1"
        BTH_SYS_CFG="DSP_M55_TRC_TO_MCU=1  BTH_AS_MAIN_MCU=1 BTH_USE_SYS_PERIPH=1 HOST_GEN_ECDH_KEY=1 BT_RF_PREFER=2M A2DP_AAC_ON=1 OS_TASKCNT=27 OS_DYNAMIC_MEM_SIZE=0xC000"
    fi
    if [ $arg == "capsensor=1" ];then
        CAPSENSOR_ENABLE="CAPSENSOR_ENABLE=1"
    fi
    if [ $arg == "anc=1" ];then
        ANC_APP="ANC_APP=1"
    fi
    if [ $arg == "anc_assist_enable=1" ];then
        ANC_ASSIST_ENABLED="ANC_ASSIST_ENABLED=1"
    fi
    if [ $arg == "ota=1" ];then
        CFG_OTA_COMPRESS_ENABLE=1
        BES_OTA="BES_OTA=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000 OTA_BIN_COMPRESSED=1 FLASH_REMAP=0"
    fi
    if [ $arg == "lhdc=1" ];then
        CFG_LHDC="A2DP_LHDC_ON=1 A2DP_LHDC_V3=1 A2DP_LHDCV5_ON=1"
    fi
    if [ $arg == "ldac=1" ];then
        CFG_LDAC="A2DP_LDAC_ON=1"
    fi
    if [ $arg == "cp_decode=1" ];then
        CP_DECODE=1
        LOW_PWR_CFG="CHIP_HAS_CP=1 A2DP_CP_ACCEL=1 AFH_ASSESS=0"
    fi
    if [ $arg == "m55_decode=1" ];then
        M55_DECODE=1
        # BECO_CFG_SYS=""
    fi
    if [ $arg == "hifi_algo=1" ];then
        HIFI_ALGO_ENABLE=1
    fi
    if [ $arg == "lea=1" ];then
        LEA_ENABLE=1
        BTH_LEA_ENABLE_CFG="BLE=1 BLE_AUDIO_ENABLED=1 "
    fi
    if [ $arg == "psap=1" ];then
        PSAP_SW_APP=1
    fi
    if [ $arg == "mcpp_enable=1" ];then
        MCPP_ENABLE=1
    fi
    if [ $arg == "gg_feat=1" ];then
        GG_FEAT=1
    fi
    if [ $arg == "gemeni=1" ];then
        GG_FEAT=1
        GEMENI_FEAT=1
    fi
    if [ $arg == "-r" ];then
        RELEASE=1
        GEN_LIB="GEN_LIB=1"
    fi
    if [ $arg == "-g" ];then
        GEN_LIB="GEN_LIB=1"
    fi
    if [ $arg == "clean" ];then
        BUILD_CLEAN=1
    fi
    if [ $arg == "lst=1" ];then
        CFG_LST="all lst"
    fi
    if [ $arg == "tz=1" ];then
        TZ_ENABLE=1
    fi
    if [ $arg == "fir_lms=1" ];then
        FIR_LMS_ENABLE=1
    fi
    if [ $arg == "tports=1" ];then
        BT_TPORTS_CFG="BT_DEBUG_TPORTS=0xb1b1 BT_TPORTS_IOMUX_INDEX=60"
    fi
    if [[ "$arg" == *"customer="* ]]; then
        BTA_CUSTOMER="${arg#*=}"
    fi
    if [ $arg == "spp_trace=1" ];then
        SPP_TRACE_CFG="SPP_TRACE=1 TRACE_BUF_SIZE=16*1024"
    fi
    if [ $arg == "speech_tuning=1" ];then
        SPEECH_TUNING_CFG="SPEECH_TUNING=1 AUDIO_SECTION_ENABLE=1"
    fi
    if [ $arg == "vpu_wsd_standalone=HIFI" ];then
        BTH_VPU_WSD_STANDALONE="VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED=1 VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI ANC_ASSIST_VPU=MIC"
        HIFI_VPU_WSD_STANDALONE="ANC_ASSIST_VPU=MIC \
        VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI NOAPP=0 \
        VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED=1"
        HIFI_DSP_CFG="DSP_HIFI4=1 DSP_COMBINE_BIN=1 \
        BTH_AS_MAIN_MCU=1 DSP_HIFI4_TRC_TO_MCU=1 VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI"
    fi
    if [ $arg == "hifi_algo=1" ];then
        HIFI_ALGO_ENABLE="1"
    fi
    if [ $arg == "stereo_enable=1" ];then
        BTH_STEREO_CFG="FREEMAN_ENABLED_STERO=1 BT_SVC_FW_PRODUCT="BT_SVC_FW_PRODUCT_HEADSET""
    fi
    if [ $arg == "kws=1" ];then
        CFG_KWS="NN_KWS=1 SMART_VOICE=1 SMART_VOICE_KWS_AQE=1 USE_THIRDPARTY=1"
    fi
    input_param_check "$arg"
done


if [  -z "$TARGET_LIST" ] || [  -z "$CHIPID" ];then
    echo "chip or tgt eq null"
    exit
fi

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

if [ ! -z "$ALL_TCM_ON_XX" ];then
M55_SYS_CFG="${M55_SYS_CFG} ${ALL_TCM_ON_XX}=1 "
BTH_SYS_CFG="${BTH_SYS_CFG} ${ALL_TCM_ON_XX}=1 "
fi

echo "INPUT: $@"
echo "UPPER: $INPUT_CMD"

if [ ! -z $CP_DECODE ];then
    BTH_DECODE_CP_DECODER_CFG="A2DP_CP_ACCEL=1 CHIP_HAS_CP=1 AOB_CODEC_CP=1 CP_FLASH_ACCESS=1 FAST_RAM_RUN_LC3_CODEC=1 "
    BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} AUDIO_BUFFER_SIZE=120*1024 FAST_XRAM_SECTION_SIZE=0x1A000 A2DP_SBC_PLC_ENABLED=1 A2DP_AAC_PLC_ENABLED=1 A2DP_LDAC_PLC_ENABLED=1 "

fi

if [ ! -z $M55_DECODE ];then
    M55_DECODE_M55_DECODER_CFG="DSP_M55=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
    A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 "

    BTH_DECODE_M55_DECODER_CFG="DSP_M55=1 GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_M55=1 GAF_ENCODER_CROSS_CORE_USE_M55=1 \
    A2DP_CP_ACCEL=0 SCO_CP_ACCEL=0 CHIP_HAS_CP=0 A2DP_DECODER_CROSS_CORE_USE_M55=1 A2DP_DECODER_CROSS_CORE=1 "

    BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} FAST_XRAM_SECTION_SIZE=0x12000"

fi

if [ ! -z $PSAP_SW_APP ];then
M55_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"
BTH_PSAP_SW_CFG="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty DMA_RPC_SVR_CORE=M55"
fi

if [ ! -z $MCPP_ENABLE ];then
M55_ALGO_MCPP="AUDIO_DSP_ACCEL_USE_M55=1 SPEECH_ALGO_DSP=thirdparty "
## m55 ##
BTH_ALGO_MCPP="DSP_M55=1 AUDIO_DSP_ACCEL=M55 SPEECH_ALGO_DSP=M55 "

    if [ ! -z $HIFI_ALGO_ENABLE ];then
    ## hifi ## pls note need M55_ALL_TCM_TEST=0(bth/m55 sides)
    BTH_ALGO_MCPP="AUDIO_DSP_ACCEL=HIFI SPEECH_ALGO_DSP=HIFI DSP_HIFI4=1 APP_RPC_ENABLE=1 APP_RPC_BTH_DSP_EN=1 "
    fi
fi

if [ ! -z $GG_FEAT ];then
BTH_GOOGLE_FEATURE_CFG="BLE=1 HOST_GEN_ECDH_KEY=1 BLE_BATT=1 APP_BLE_DEMO_APP_ENABLED=0 \
IS_CTKD_OVER_BR_EDR_ENABLED=0 "
fi

if [ ! -z $GEMENI_FEAT ];then
BTH_GOOGLE_FEATURE_CFG="${BTH_GOOGLE_FEATURE_CFG} BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 MODEL_FILE_EMBEDED=1 "
    if [ ! -z $CP_DECODE ];then
    BTH_CUSTOMER_CFG="${BTH_CUSTOMER_CFG} FAST_XRAM_SECTION_SIZE=0x19000 "
    BTH_DECODE_CP_DECODER_CFG="${BTH_DECODE_CP_DECODER_CFG} GSOUND_HOTWORD_EXTERNAL_M55=0 GSOUND_USE_X_MODEL=0 "

    elif [ ! -z $M55_DECODE ];then
    M55_DECODE_M55_DECODER_CFG="${M55_DECODE_M55_DECODER_CFG} GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_HOTWORD_EXTERNAL_M55=1 GSOUND_USE_X_MODEL=0 "
    BTH_DECODE_M55_DECODER_CFG="${BTH_DECODE_M55_DECODER_CFG} GSOUND_HOTWORD_EXTERNAL_M55=1 GSOUND_USE_X_MODEL=0 "
    fi
fi

if [ ! -z $FIR_LMS_ENABLE ];then
ANC_ASSIST_SUPPORT_FOUR_REF=0

M55_SPEECH_LIB_CFG="make T=noapp_test CHIP=${CHIPID} RTOS=0 COMPILE_ONLY=1 GEN_LIB=1 DSP_LIB=1 SPEECH_LIB=1 multimedia/algorithms/src/speech/src TOOLCHAIN=armclang ALLOW_WARNING=1 -j ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF AUDIO_ANC_FIR_HW=1 SPEECH_ARMCC_LIB=1 VOICE_ASSIST_FIR_LMS_ENABLED=1"

FIR_LMS_BTH_ANC_CFG="VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=M55 ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF"

FIR_LMS_M55_ANC_CFG="VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=M55 SPEECH_ARMCC_LIB=1 CMSIS_M55_LIB=1 DSP_LIB=0 FIR_LMS_AEC_ENABLED=1 ANC_ASSIST_SUPPORT_FOUR_REF=$ANC_ASSIST_SUPPORT_FOUR_REF"
fi

function build()
{
BUILD_MAIN_CMD_CFG=" \
                    ${LOW_PWR_CFG} ${BTH_DECODE_CP_DECODER_CFG} ${BTH_DECODE_M55_DECODER_CFG} \
                    ${BTH_ALGO_MCPP} ${BTH_LEA_ENABLE_CFG} \
                    ${CAPSENSOR_ENABLE} ${ANC_APP} ${ANC_ASSIST_ENABLED} ${AUDIO_ANC_TT_HW} \
                    ${FIR_LMS_BTH_ANC_CFG} ${BTH_PSAP_SW_CFG} ${BTH_STEREO_CFG} ${USB_CFG}"

bootloader_build_cmd="make T=prod_test/ota_copy  DEBUG=1 -j8 OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 OTA_BIN_COMPRESSED=1 OTA_REBOOT_FLASH_REMAP=0 \
                    CHIP=${CHIPID} ${SECURE_BOOT_FLAGS} ${TZ_BOOT_FLAGS} ${OTA_TZ_FLAGS} ${OTA_BIN_COMPRESSED} ${GEN_LIB} ${LIB_DIR_CFG}"

speech_lib_build_cmd="${M55_SPEECH_LIB_CFG}"

m55_build_cmd="make T=dsp_m55  CHIP=${CHIPID} ${M55_SYS_CFG}  \
${M55_DECODE_M55_DECODER_CFG} ${CFG_LDAC} ${CFG_LHDC} \
${M55_ALGO_MCPP} ${FIR_LMS_M55_ANC_CFG} \
${M55_PSAP_SW_CFG} ${U55_CFG} RMT_TRC_IN_MSG_CHAN=1 -j8 ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG}"

bth_build_cmd="make T=${TARGET_LIST} CHIP=${CHIPID} ${BTH_SYS_CFG} ${BTH_CUSTOMER_CFG}  -j8 \
            ${BES_OTA} \
            ${CFG_LDAC} ${CFG_LHDC} \
            ${BTH_GOOGLE_FEATURE_CFG} \
            ${SPP_TRACE_CFG} ${SPEECH_TUNING_CFG} ${CFG_KWS} \
            ${BUILD_MAIN_CMD_CFG} ${BT_TPORTS_CFG} ${CFG_LST} ${GEN_LIB} ${LIB_DIR_CFG} ${BTH_VPU_WSD_STANDALONE} ${HIFI_DSP_CFG}"

}

if [ ! -z $RELEASE ] || [ ! -z $BUILD_CLEAN ];then
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    rm -rf $LIB_DIR
    rm out -rf
fi

if [ ! -z $HIFI_ALGO_ENABLE ];then
    cd hifi/
    make T=best1605_dsp RMT_TRACE=1 M55C1_AS_MAIN_MCU=1 CHIP_SUBSYS_M55C1=1 CHIP_DMA_CFG_IDX=1 ${HIFI_VPU_WSD_STANDALONE} MM_ENABLED=1 MM_PLATFORM=hifi4 SPEECH_ALGO=1 SPEECH_LIB=1 -j8
    cd ../
    mkdir -p out/hifi4/
    cp hifi/out/best1605_dsp/best1605_dsp.bin out/hifi4/hifi4.bin
fi

# start to load cmd cfg  #
build
# end to load cmd cfg  #

if [ ! -z $BUILD_SDK ];then
    $bootloader_build_cmd
    $speech_lib_build_cmd
    $m55_build_cmd
    $bth_build_cmd

    echo "---------------------------------"
    echo "bootloader_build_cmd:"
    echo ${bootloader_build_cmd}
    echo ""
    echo "speech_lib_build_cmd:"
    echo ${speech_lib_build_cmd}
    echo ""
    echo "m55_build_cmd:"
    echo ${m55_build_cmd}
    echo ""
    echo "bth_build_cmd:"
    echo ${bth_build_cmd}
    echo "---------------------------------"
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


################################### release script ###################################
if [ ! -z $RELEASE ];then

. `dirname $0`/release/relsw_ibrt_common

fi
################################### end of release script ###################################
