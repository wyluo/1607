#!/bin/bash

[ -z "$1" ] &&{
    echo USAGE:
    echo e.g :
    echo "**************    build     **************"
    echo ./tools/build_dsp_script.sh [CHIP_ID] [TARGET_ID]

    echo ""
    echo "**************    release     **************"
    echo ""

    echo ./tools/build_dsp_script.sh [CHIP_ID] [TARGET_ID] [release]

    echo ""
    echo "**************    opt start    **************"
    echo ""
    echo [1]:"[CHIP_ID]" , is the "<Chip>, e.g : best1600/best1700"
    echo [2]:"[TARGET_ID]" , is the "<build target>, e.g : best1600_dsp/best1700_dsp"
    echo [3]:"[release]" , with param to decide whether release sdk

    echo ""
    echo "**************    end    **************"
    echo ""

    exit
}

[ -z "$2" ] &&{
    echo The Target is Null !!!
    exit
}


CHIPID=$1
TARGET_LIST=$2
RELEASE=$3

echo "param opt:"
echo "CHIPID=$CHIPID TARGET_LIST=$TARGET_LIST RELEASE=$RELEASE "

TARGET_DIR="config/"$TARGET_LIST
TARGET_NAME="$TARGET_LIST"

#git clean -d -fx
DATE=`date +%F | sed 's/-//g'`
commitid=`git rev-parse --short HEAD`

gen_lib=""
target_info=""

if [[ $RELEASE == "release" ]];
then
    echo ""
    echo -e "rm old lib"
    LIB_DIR=lib/bes/
    rm build_err.log
    rm -rf $LIB_DIR
    rm out -rf
    echo ""
    echo -e "release"
    gen_lib="GEN_LIB=1"
    ./tools/relsw_hifi4
fi

BTH_HIFI_BASIC_CFG="BTH_AS_MAIN_MCU=1 RMT_TRACE=1  RTOS=1 APP_RPC_ENABLE=1 SPEECH_ALGO_DSP=thirdparty "

BTH_HIFI_AON_RAM_CFG="M55C1_AON_RAM_SIZE=0x00009000 HIFI4C0_AON_RAM_SIZE=0x0000B000 "

BTH_HIFI_MCPP_CFG="SPEECH_ALGO_DSP=thirdparty APP_MCPP_BTH_HIFI=1 AUDIO_DSP_ACCEL_USE_HIFI=1 "

BTH_HIFI_CODEC_CFG="A2DP_DECODER_CROSS_CORE_USE_HIFI=1 A2DP_DECODER_CROSS_CORE=1 A2DP_AAC_ON=1 HIFI_DSP_LIB=0 \
MM_AUDIO_ENABLED=1 MM_ENABLED=1 \
AUDIO_BUFFER_SIZE=300*1024 TRACE_BAUD_RATE=1152000 \
GAF_CODEC_CROSS_CORE=1 GAF_DECODER_CROSS_CORE_USE_HIFI=1 GAF_ENCODER_CROSS_CORE_USE_HIFI=1 LC3_CODEC_ON=1 "

# BTH_HIFI_CUSTOMER_CFG="${BTH_HIFI_CODEC_CFG}"

build_cmd="make T=${TARGET_LIST} CHIP=${CHIPID} \
${BTH_HIFI_AON_RAM_CFG} \
${BTH_HIFI_BASIC_CFG} ${BTH_HIFI_MCPP_CFG} ${BTH_HIFI_CUSTOMER_CFG} -j8  "

$build_cmd
echo ""
echo "build_cmd:"
echo "$build_cmd"


