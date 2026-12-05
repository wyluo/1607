target=customer/best1605_ibrt_01

#===== SDK 根目录定位(脚本位于 tools/cust/ 下, 需上溯两级) =====
SDK_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
# 后续 make/patch/mv 等相对路径操作均基于 SDK_ROOT 执行
cd "$SDK_ROOT" || exit 1

# rm -rf out/$target
# rm -rf out/prod_test
# rm -rf out/noapp_test
# rm -rf out/dsp_m55
# rm -rf out/hifi4
# rm -rf hifi/out
# rm -rf lib/bes

for arg in $*
do
    if [ $arg == "-r" ];then
        RELEASE=1
        GEN_LIB="GEN_LIB=1"
    fi
done

#===== 检测 customer 目标配置目录 =====
# 若 config/customer/best1605_ibrt_01 不存在, 则从 gerrit 远端 clone 并切换到 rel/base_rc07_03 分支
if [ ! -d "$SDK_ROOT/config/customer/best1605_ibrt_01" ]; then
    git clone "ssh://gerrit-vdi.bestechnic.com:29418/bes-aos/customer-target" config/customer
    cd config/customer
    git checkout -b rel/base_rc07_03 origin/rel/base_rc07_03
    cd "$SDK_ROOT"
fi

#===========================================
#===== 客制化 diff 补丁应用 (执行 make 前按仓库分别打补丁) =====
# best1605_ibrt_01.diff 内含五个仓库的补丁函数, 需在各自仓库目录内应用:
#   mcu_patch()       -> mcu 主仓库(路径相对 SDK 根目录, 即本脚本所在 tools/cust/ 的上两级目录)
#   bthost_patch()    -> bthost 子仓库(路径相对 bthost/)
#   hifi_patch()      -> hifi 子仓库(路径相对 hifi/; 无 hifi 环境时自动跳过)
#   algorithm_patch() -> algorithm 子仓库(路径相对 multimedia/algorithms/; 目录不存在时自动跳过)
#   shared_apps_patch()  -> shared_apps 子仓库(路径相对 shared_apps/)
CUSTOMER_DIFF="$SDK_ROOT/config/customer/best1605_ibrt_01/best1605_ibrt_01.diff"
apply_patch_in_repo()
{
    local repo_dir="$1"
    local patch_func="$2"

    if ! declare -F "$patch_func" >/dev/null 2>&1; then
        echo "[patch][ERROR] 补丁函数 $patch_func 未定义, 请检查 diff 文件"
        return 1
    fi

    if [ ! -d "$SDK_ROOT/$repo_dir" ]; then
        echo "[patch] 跳过 $repo_dir 仓库补丁(目录不存在)"
        return 0
    fi

    pushd "$SDK_ROOT/$repo_dir" >/dev/null || return 1
    echo "[patch] 检查 $repo_dir 仓库补丁: $patch_func ..."
    if $patch_func | tr -d '\r' | patch -p1 --dry-run -N -f -s >/dev/null 2>&1; then
        # 正向 dry-run 成功 => 补丁尚未应用, 直接打上
        $patch_func | tr -d '\r' | patch -p1 -N -f -s
        echo "[patch] $repo_dir 仓库补丁应用成功"
        popd >/dev/null
        return 0
    fi

    # 反向 dry-run 成功 => 补丁之前已经应用过, 幂等跳过
    # (-f 强制非交互, 避免已应用/冲突时 patch 卡在交互提示)
    if $patch_func | tr -d '\r' | patch -p1 --dry-run -R -N -f -s >/dev/null 2>&1; then
        echo "[patch] $repo_dir 仓库补丁已应用，跳过"
        popd >/dev/null
        return 0
    fi

    # 正向/反向均失败 => 源码被改动导致冲突, 打印详情
    echo "[patch][ERROR] $repo_dir 仓库补丁与当前源码冲突, 详情如下:"
    $patch_func | tr -d '\r' | patch -p1 --dry-run -N
    popd >/dev/null
    return 1
}

apply_customer_diff_patch()
{
    if [ ! -f "$CUSTOMER_DIFF" ]; then
        echo "[patch][ERROR] 未找到客制化 diff 文件: $CUSTOMER_DIFF"
        return 1
    fi

    if ! command -v patch >/dev/null 2>&1; then
        echo "[patch][ERROR] 未找到 patch 命令, 无法应用客制化补丁"
        return 1
    fi

    # 加载 diff 脚本中定义的 mcu_patch/bthost_patch/hifi_patch/algorithm_patch/shared_apps_patch 五个函数
    # 先去除 CR 再 source, 避免 Windows CRLF 行尾导致 bash 解析报错
    . <(tr -d '\r' < "$CUSTOMER_DIFF") || return 1

    apply_patch_in_repo "."      mcu_patch    || return 1
    apply_patch_in_repo "bthost" bthost_patch || return 1
    apply_patch_in_repo "hifi"   hifi_patch   || return 1
    apply_patch_in_repo "multimedia/algorithms" algorithm_patch || return 1
    apply_patch_in_repo "shared_apps" shared_apps_patch  || return 1
    return 0
}

#===== 先应用客制化 diff 补丁(不同仓库补丁在对应仓库目录内应用), 失败则中止编译 =====
apply_customer_diff_patch || exit 1

#===== 基础系统配置(系统启动/任务/调试/校准) =====
base_cfg="DSP_M55_TRC_TO_MCU=1 BTH_AS_MAIN_MCU=1 BTH_USE_SYS_PERIPH=1 OS_TASKCNT=30 IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 AUDIO_DEBUG_CMD=1 APP_TRACE_RX_ENABLE=1 APP_UI_TEST_MODE_ENABLE=1 CALIB_SLOW_TIMER=1 TRACE_GLOBAL_TAG=1"

#===== 经典蓝牙(BT/BR-EDR: 射频/DIP/AFH/CTKD/GATT) =====
bt_cfg="BT_RF_PREFER=2M BT_DIP_SUPPORT=1 AFH_ASSESS=0 GATT_OVER_BR_EDR=1 IS_CTKD_OVER_BR_EDR_ENABLED=1 CTKD_ENABLE=1"

#===== BLE低功耗蓝牙(BLE开关/电池/音频/legacy) =====
ble_cfg="BLE=1 BLE_BATT_ENABLE=1 APP_BLE_DEMO_APP_ENABLED=0 BLE_AUDIO_ENABLED=1 BLE_LEGACY_APP_ENABLED=1"

#===== 蓝牙协议特性(GFPS快速配对/SASS/SPOT) =====
gfps_on_cfg="GFPS_ENABLE=1 SASS_ENABLE=0 SPOT_ENABLE=0"
gfps_off_cfg="GFPS_ENABLE=0 SASS_ENABLE=0 SPOT_ENABLE=0"

#===== A2DP音频编解码(AAC/SBC-PLC/LHDC) =====
codec_cfg="A2DP_AAC_ON=1 A2DP_SBC_PLC_ENABLED=1 A2DP_AAC_PLC_ENABLED=1 A2DP_LHDC_ON=0 A2DP_LHDC_V3=0 A2DP_LHDCV5_ON=1"

#===== DSP/M55协处理器(音频加速/语音算法/RPC) =====
m33_control_m55_cfg="DSP_M55=1 SPEECH_ALGO_DSP=M55"

#===== m33核内CP核加速(CP编解码/Flash访问/SCO/A2DP/LC3) =====
m33_cp_cfg="AOB_CODEC_CP=1 CP_FLASH_ACCESS=1 SCO_CP_ACCEL=1 A2DP_CP_ACCEL=1 CHIP_HAS_CP=1 FAST_RAM_RUN_LC3_CODEC=0 LC3_CODEC_IN_SPEECH_OVERLAY=1"

#===== 音频算法与处理(AGC/EQ/mHDT) =====
audio_algo_cfg="AUDIO_DYNAMIC_EQ=1 MHDT_SWAGC=1 mHDT_SUPPORT=1"

#===== 音频提示音与调试 =====
prompt_cfg="VOICE_PROMPT=1 PROMPT_USE_AAC=0 AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED=1"

#===== PSAP软件助听 =====
psap_cfg="PSAP_SW_APP=1 PSAP_SW_ALGO=thirdparty"

#===== U55核启动 =====
#  仅保留 NPU 驱动能力(ethosu-driver/), 关闭 TFLite 框架与 U55 自测:
#   - ETHOSU_DRIVER_TEST=1 使 nn/Makefile 的默认分支不成立, 不导出 TFLITE_MICRO_ENABLE,
#     tflite-micro/ 与 test/ 不参与编译; ethosu_driver_test.cpp 因无人调用被链接器 GC,
#     合计省 ≈157KB RAM(RAMX .text 112.7KB + RAM rodata/bss 22KB + RAM_EXTRA0 模型数据 22.2KB)
#     与 ≈135KB FLASH
#   - dsp_m55_main.c 中 ETHOSU_TEST/TFLITE_IF_TEST 的测试调用分支随宏定义消失
#   - NN_DATA_RAM_LOC 必须保留: 驱动测试代码/模型数据依赖该宏选段(RAM_EXTRA0_DATA_LOC
#     -> hal_location.h 的 section(".ram_extra0_data") 属性), 防止测试数据落入普通 .data/.rodata
# 日后需验证 U55 硬件时改回:
#   U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 TFLITE_IF_TEST_MODEL=ethos-u55-256/model_10k NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
#   (注意: 默认模型 conv_1_4_500k 约 537KB 放不进 RAM_EXTRA0, 恢复时必须显式指定小模型 model_10k ~12KB)
U55_CFG="ETHOSU_ARCH=u55 ETHOSU_DRIVER_TEST=1 NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"

#===== ANC主动降噪 =====
FIR_LMS_BTH_ANC_CFG="ANC_APP=1 ANC_ASSIST_ENABLED=1 VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=M55 ANC_ASSIST_SUPPORT_FOUR_REF=0 FIR_LMS_ADAPT_HT_ENABLED=1 \
VOICE_ASSIST_CUSTOM_LEAK_DETECT_ENABLED=1 VOICE_ASSIST_PSAP_SW_ENABLED=0 VOICE_ASSIST_PSAP_ENABLED=0 VOICE_ASSIST_ULTRASOUND_ENABLED=0 VOICE_ASSIST_AUTO_EQ_SELECTION_ENABLED=0 VOICE_ASSIST_RECORD_ENABLED=0 AUDIO_DEBUG_CMD=1 APP_TRACE_RX_ENABLE=1 VOICE_ASSIST_ASC_ENABLED=1 VOICE_ASSIST_ASC_DSP=M55 VOICE_ASSIST_LL=1 VOICE_ASSIST_LL_HOWLING=1 DMA_AUDIO=1 DMA_RPC_SVR_CORE=M55 \
VOICE_ASSIST_USE_ADCX=1 ANC_IIR_DYNAMIC_RAMP_TIME=1 ANC_SET_GAIN_DELAY_LONG_MS=100 ANC_ASSIST_VPU=MIC DISABLE_OPTIMAL_TF=0 ENABLE_ADAPTIVE_FF_IIR=1 ENABLE_EVENT_DETECTION_VPU_AEC=1"
FIR_LMS_M55_ANC_CFG="VOICE_ASSIST_FIR_LMS_ENABLED=1 FIR_ADAPT_ANC_DSP=M55 SPEECH_ARMCC_LIB=1 FIR_LMS_AEC_ENABLED=1 ANC_ASSIST_SUPPORT_FOUR_REF=0 VOICE_ASSIST_ASC_ENABLED=1 VOICE_ASSIST_ASC_DSP=M55 VOICE_ASSIST_LL=1 VOICE_ASSIST_LL_HOWLING=1 SUBSYS_CACHE_ENABLE=1 \
NN_LIB=1 DSP_LIB=1 CMSIS_M55_LIB=0 CMSIS_NN_M55_LIB=0 ANC_ASSIST_VPU=1 DISABLE_OPTIMAL_TF=0 ENABLE_ADAPTIVE_FF_IIR=1 USE_CMSIS_FFT_LEN_1024=1 ENABLE_EVENT_DETECTION_VPU_AEC=1"
ANC_TARGET_CFG_CUSTOM="ANC_TARGET_CMD_01=1 ENABLE_FIR_HEAP_FROM_AXIRAM=1 ANC_FIR_ZERO_CROSS=0"

#===== 对话感知语音助手(VAD/AIVAD) =====
BTH_VPU_WSD_STANDALONE="VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED=1 VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI ANC_ASSIST_VPU=MIC \
DSP_HIFI4=1 DSP_COMBINE_BIN=1 BTH_AS_MAIN_MCU=1 DSP_HIFI4_TRC_TO_MCU=1 VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI DSP_BOOT_FROM_SRAM=1"
# HIFI_VPU_WSD_STANDALONE="ANC_ASSIST_VPU=MIC VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI NOAPP=0 VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED=1"

#===== Capsensor电容传感器(触摸/佩戴/滑动/FP/SPP) =====
cap_cfg="CAPSENSOR_ENABLE=1 CAPSENSOR_AT_MCU=1 CAPSENSOR_TOUCH=1 CAPSENSOR_WEAR=1 CAPSENSOR_SLIDE=1 CAPSENSOR_TRACE_DEBUG=0 CAPSENSOR_FP_MODE=1 CAPSENSOR_READ_DATA_POLLING=0 CAPSENSOR_SPP_SERVER=1"

#===== OTA升级(偏移/压缩/Flash重映射) =====
ota_cfg="BES_OTA=0 OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x16000 OTA_BIN_COMPRESSED=1 OTA_BOOT_REMAP_SWAP=0 FLASH_REMAP=0 OTA_REBOOT_FLASH_REMAP=0"

#===== bthost 日志控制 =====
bthost_stack_Log_level="BTHOST_LOGGER_STACK_LEVEL=LOGGER_LEVEL_ERROR"

#===== 通話下行配置 =====
speech_cfg="SPEECH_CODEC_CAPTURE_CHANNEL_NUM=4 SPEECH_TX_THIRDPARTY=1 SPEECH_TX_AEC_CODEC_REF=1 SPEECH_PROCESS_FRAME_MS=15 CALL_BYPASS_SLAVE_TX_PROCESS=1"

#===== ADC DAC调试 =====
ADC_DAC_CFG="AUDIO_ADC_DC_AUTO_CALIB=1 ADC_DC_CALIB_USE_FIXED_DC=1 AUDIO_ADC_DIG_DC_CALIB=1 AUDIO_OUTPUT_DC_AUTO_CALIB=1"

#===== GEMINI功能 =====
GEMINI_CFG="BISTO_ENABLE=1 GSOUND_HOTWORD_ENABLE=1 GSOUND_HOTWORD_EXTERNAL=1 GSOUND_USE_X_MODEL=0 GSOUND_HOTWORD_ON_CORE=MAIN \
VOICE_ASSIST_AI_VOICE_ENABLED=1 VOICE_ASSIST_AI_KWS_ENABLED=1 CHIP_CORE_IS_MAIN=1 CHIP_CORE_RUN_HOTWORD=1 CHIP_CORE_RUN_HOTWORD_IS_M55=0 \
NN_LIB=0 CMSIS_NN_M55_LIB=0"

#===== 内存控制(Trace/Audio/XRAM/动态内存) =====
buff_cfg="TRACE_BUF_SIZE=28*1024 TRACE_BAUD_RATE=2000000 AUDIO_BUFFER_SIZE=130*1024 FAST_XRAM_SECTION_SIZE=0x1A000 OS_DYNAMIC_MEM_SIZE=0xC000 \
RAMCPX_BASE=0x007E0000 RAMCPX_SIZE=0x20000 RAMCP_BASE=0x20740000 RAMCP_SIZE=0x60000 AON_RAM_SIZE=0"

#---------------------------------------------------------------------------------------------------------------------------------------------------#
#===========================================
#ota bin
bootloader_build_cmd="make T=prod_test/ota_copy -j64 GEN_LIB=1 OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x16000 OTA_BOOT_INFO_OFFSET=0x16000 CHIP=best1605 OTA_BIN_COMPRESSED=1 SINGLE_WIRE_DOWNLOAD=1 SINGLE_WIRE_UART_PMU=1 SINGLE_WIRE_UART_PORT=2 PROGRAMMER_HAL_FULL_INIT=1 FLASH_SIZE=0x800000 DEBUG=1 DEBUG_PORT=1 OTA_BOOT_REMAP_SWAP=0 FLASH_REMAP=0 OTA_REBOOT_FLASH_REMAP=0 \
MEMMAP_CMD_01=1"

#===========================================
#speech_lib库编译
speech_lib_build_cmd="make T=noapp_test -j64 CHIP=best1605 RTOS=0 COMPILE_ONLY=1 GEN_LIB=1 DSP_LIB=1 SPEECH_LIB=1 multimedia/algorithms/src/speech/src TOOLCHAIN=armclang ALLOW_WARNING=1 ANC_ASSIST_SUPPORT_FOUR_REF=0 AUDIO_ANC_FIR_HW=1 SPEECH_ARMCC_LIB=1 VOICE_ASSIST_FIR_LMS_ENABLED=1 ANC_ASSIST_VPU=1 DISABLE_OPTIMAL_TF=0 ENABLE_ADAPTIVE_FF_IIR=1 ENABLE_EVENT_DETECTION_VPU_AEC=1"

#===========================================
#m55核编译
m55_build_cmd="make T=dsp_m55 -j64 GEN_LIB=1 CHIP=best1605 NOSTD=0 DSP_M55_TRC_TO_MCU=1 BTH_AS_MAIN_MCU=1 SPEECH_ALGO_DSP=thirdparty RMT_TRC_IN_MSG_CHAN=1 MEMMAP_CMD_01=1 ANC_ASSIST_VPU=1 \
$FIR_LMS_M55_ANC_CFG $U55_CFG $ANC_TARGET_CFG_CUSTOM"

#===========================================
#hifi核编译
HIFI_VPU_WSD_STANDALONE=(
    ANC_ASSIST_VPU=MIC
    VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI
    NOAPP=0
    VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED=1
)

build_hifi4()
{
    cd "$SDK_ROOT/hifi" || return 1
    make T=best1605_dsp \
        RMT_TRACE=1 \
        M55C1_AS_MAIN_MCU=1 \
        CHIP_SUBSYS_M55C1=1 \
        CHIP_DMA_CFG_IDX=1 \
        "${HIFI_VPU_WSD_STANDALONE[@]}" \
        MM_ENABLED=1 \
        MM_PLATFORM=hifi4 \
        SPEECH_ALGO=1 \
        SPEECH_LIB=1 \
        PSRAM_ENABLE=1 \
        MEMMAP_CMD_01=1 \
        VAD_NN_DATA_NO_COPY=1 \
        configTOTAL_HEAP_SIZE=12*1024 \
        OPT_LEVEL=s \
        all lst \
        -j8
    cd "$SDK_ROOT"
    mkdir -p out/hifi4
    cp hifi/out/best1605_dsp/best1605_dsp.bin out/hifi4/hifi4.bin
}

hifi_build_cmd="make T=best1605_dsp RMT_TRACE=1 -j64 M55C1_AS_MAIN_MCU=1 CHIP_SUBSYS_M55C1=1 CHIP_DMA_CFG_IDX=1 \
ANC_ASSIST_VPU=MIC VOICE_ASSIST_VPU_WSD_STANDALONE=HIFI NOAPP=0 VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED=1 \
MM_ENABLED=1 MM_PLATFORM=hifi4 SPEECH_ALGO=1 SPEECH_LIB=1 PSRAM_ENABLE=1 MEMMAP_CMD_01=1 VAD_NN_DATA_NO_COPY=1 OPT_LEVEL=s all lst"

#===========================================
#m33核/bth核编译
#项目需要两套不同的库:1外銷版本带GEMINI、GFPS 2内銷版本不带GEMINI、GFPS
bth_build_cmd="make T=$target CHIP=best1605 -j64 GEN_LIB=1 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 CUSTOMER_ADAPTER_OPPO_SUPPORT=1 OPT_LEVEL=s MEMMAP_CMD_01=1 UNIFY_HEAP_ENABLED=1 \
$base_cfg $bthost_stack_Log_level $bt_cfg $ble_cfg $gfps_off_cfg $codec_cfg $m33_control_m55_cfg $m33_cp_cfg $audio_algo_cfg $prompt_cfg $cap_cfg $ota_cfg $buff_cfg $speech_cfg \
$FIR_LMS_BTH_ANC_CFG $ADC_DAC_CFG $ANC_TARGET_CFG_CUSTOM $BTH_VPU_WSD_STANDALONE"

bth_build_cmd_gemini="make T=$target CHIP=best1605 -j64 GEN_LIB=1 POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 CUSTOMER_ADAPTER_OPPO_SUPPORT=1 OPT_LEVEL=s MEMMAP_CMD_01=1 UNIFY_HEAP_ENABLED=1 \
$base_cfg $bthost_stack_Log_level $bt_cfg $ble_cfg $gfps_on_cfg $codec_cfg $m33_control_m55_cfg $m33_cp_cfg $audio_algo_cfg $prompt_cfg $cap_cfg $ota_cfg $buff_cfg $speech_cfg \
$FIR_LMS_BTH_ANC_CFG $ADC_DAC_CFG $ANC_TARGET_CFG_CUSTOM $BTH_VPU_WSD_STANDALONE $GEMINI_CFG"

#===========================================
#add USE_TRACE_ID=1
# bootloader_build_cmd_trace_id="$bootloader_build_cmd USE_TRACE_ID=1"
# speech_lib_build_cmd_trace_id="$speech_lib_build_cmd USE_TRACE_ID=1"
# m55_build_cmd_trace_id="$m55_build_cmd USE_TRACE_ID=1"
bth_build_cmd_trace_id="$bth_build_cmd USE_TRACE_ID=1"
bth_build_cmd_gemini_trace_id="$bth_build_cmd_gemini USE_TRACE_ID=1"

#===========================================
#clean libs
rm -rf lib

mkdir -p lib/bth_build_cmd
mkdir -p lib/bth_build_cmd_gemini
mkdir -p lib/bth_build_cmd_trace_id
mkdir -p lib/bth_build_cmd_gemini_trace_id

#build here:
#=====debug version=====
$bootloader_build_cmd
$speech_lib_build_cmd
# 编译hifi4(没环境的可以注释掉:$BTH_VPU_WSD_STANDALONE 和 build_hifi4)
build_hifi4
$m55_build_cmd
cp -a ./lib/bes/* ./lib/bth_build_cmd
cp -a ./lib/bes/* ./lib/bth_build_cmd_gemini
cp -a ./lib/bes/* ./lib/bth_build_cmd_trace_id
cp -a ./lib/bes/* ./lib/bth_build_cmd_gemini_trace_id

$bth_build_cmd
mv ./out/$target/best1605_ibrt_01.bin ./out/$target/best1605_ibrt_01_debug.bin
cp -a ./lib/bes/* ./lib/bth_build_cmd
rm -rf ./lib/bes

$bth_build_cmd_gemini
mv ./out/$target/best1605_ibrt_01.bin ./out/$target/best1605_ibrt_01_gemini_debug.bin
cp -a ./lib/bes/* ./lib/bth_build_cmd_gemini
rm -rf ./lib/bes

#=====trace_id version=====
# $bootloader_build_cmd_trace_id
# $m55_build_cmd_trace_id
# 编译hifi4(没环境的可以注释掉:$BTH_VPU_WSD_STANDALONE 和 build_hifi4)
# build_hifi4
$bth_build_cmd_trace_id
mv ./out/$target/best1605_ibrt_01.bin ./out/$target/bth_build_cmd_trace_id.bin
cp -a ./lib/bes/* ./lib/bth_build_cmd_trace_id
rm -rf ./lib/bes

$bth_build_cmd_gemini_trace_id
mv ./out/$target/best1605_ibrt_01.bin ./out/$target/best1605_ibrt_01_trace_id.bin
cp -a ./lib/bes/* ./lib/bth_build_cmd_gemini_trace_id
rm -rf ./lib/bes

echo "---------------------------------"
echo "=====debug version====="
echo "hifi_build_cmd:"
echo ${hifi_build_cmd}
echo ""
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
echo ""
echo "bth_build_cmd_gemini:"
echo ${bth_build_cmd_gemini}
echo "---------------------------------"

echo "---------------------------------"
echo "=====trace_id version====="
# echo "hifi_build_cmd:"
# echo ${hifi_build_cmd}
# echo ""
# echo "bootloader_build_cmd_trace_id:"
# echo ${bootloader_build_cmd_trace_id}
# echo ""
# echo "speech_lib_build_cmd_trace_id:"
# echo ${speech_lib_build_cmd_trace_id}
# echo ""
# echo "m55_build_cmd_trace_id:"
# echo ${m55_build_cmd_trace_id}
# echo ""
echo "bth_build_cmd_trace_id:"
echo ${bth_build_cmd_trace_id}
echo ""
echo "bth_build_cmd_gemini_trace_id:"
echo ${bth_build_cmd_gemini_trace_id}
echo "---------------------------------"


################################### release script ###################################
if [ ! -z $RELEASE ];then

. "$SDK_ROOT/tools/relsw_ibrt_1605_01.sh"

fi
################################### end of release script ###################################
