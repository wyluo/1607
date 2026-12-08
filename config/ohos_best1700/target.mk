CHIP        ?= best1700

DEBUG       ?= 1

FPGA        ?= 0

RTOS        ?= 1

GRAPH_MODULE := 0

CP_AS_SUBSYS ?= 1

USE_MEM_CFG ?= 1

BTHC1_RAM_SIZE ?= 0
ifeq ($(USE_MEM_CFG),1)
-include $(srctree)/config/$(CHIP)/mem_cfg.mk
endif

WATCHER_DOG ?= 0

DEBUG_PORT  ?= 1
# 0: usb
# 1: uart0
# 2: uart1

FLASH_CHIP	?= ALL
# GD25Q80C
# GD25Q32C
# ALL

ifeq ($(DSP_HIFI4),1)
BTH_USE_SYS_SENS_PERIPH   ?= 1
KBUILD_CPPFLAGS += -DDSP_HIFI4
export HIFI_DISABLE_CACHE ?= 0
export DSP_COMBINE_BIN ?= 1
export DSP_HIFI4_TRC_TO_MCU ?= 1
endif

export DSP_M55C1 ?= 0
ifeq ($(DSP_M55C1),1)
export DSP_M55C1_TRC_TO_MCU ?= 1
KBUILD_CPPFLAGS += -DDSP_M55C1_TEST
endif

# CP_SUBSYS XIP
ifneq ($(CP_SUBSYS_FLASH_BOOT_STRUCT_ADDR),)
export NO_OVERLAY ?= 1
KBUILD_CPPFLAGS += -DCP_SUBSYS_FLASH_BOOT_STRUCT_ADDR=$(CP_SUBSYS_FLASH_BOOT_STRUCT_ADDR)
endif

ifeq ($(HOST_GEN_ECDH_KEY),1)
export HOST_GEN_FULL_ECDH_KEY ?= 1
ifeq ($(HOST_GEN_FULL_ECDH_KEY),1)
KBUILD_CPPFLAGS += -D__HOST_GEN_FULL_ECDH_KEY__
endif
KBUILD_CPPFLAGS += -D__HOST_GEN_ECDH_KEY__
endif

export ANC_APP ?= 0
ifeq ($(ANC_APP),1)
include config/best1700/anc_cfg.mk
endif

export ANC_ASSIST_ENABLED ?= 0
ifeq ($(ANC_ASSIST_ENABLED),1)
include config/best1700/anc_assist_cfg.mk
endif

ifeq ($(CAPSENSOR_ENABLE),1)
include config/$(CHIP)/capsensor_cfg.mk
endif


export BTH_AS_MAIN_MCU ?= 0
ifeq ($(BTH_AS_MAIN_MCU),1)
CHIP_SUBSYS ?= bth
else
ifeq ($(CHIP_SUBSYS),)
export FORCE_FLASH1_SLEEP        ?= 1
KBUILD_CPPFLAGS += -D__SYS_AS_MAIN__
# m55 c0 + c1 en/decodec config, default m55 c0 only
export APP_DSP_M55 ?= 0
endif
export BT_HOST ?= 0
ifeq ($(BT_HOST),1)
export INCLUDE_BTH_BIN ?= 1
export BTH_TRC_TO_SYS  ?= 1
endif
endif

export POWER_MODE	?= DIG_DCDC

export NO_PWRKEY ?= 0

export NOAPP ?= 0

export CORE_DUMP ?= 1

KBUILD_CPPFLAGS +=

KBUILD_CFLAGS +=

LIB_LDFLAGS += -lstdc++ -lsupc++

AUDIO_OUTPUT_MONO ?= 0

AUDIO_OUTPUT_DIFF ?= 0

HW_FIR_EQ_PROCESS ?= 0

SW_IIR_EQ_PROCESS ?= 0

SW_IIR_PROMPT_EQ_PROCESS ?= 0

HW_DAC_IIR_EQ_PROCESS ?= 1

HW_IIR_EQ_PROCESS ?= 0

IIR_EQ_PROCESS_LR_2CH ?= 0

HW_DC_FILTER_WITH_IIR ?= 0

AUDIO_DRC ?= 0

AUDIO_LIMITER ?= 0

AUDIO_HEARING_COMPSATN ?= 0
ifeq ($(AUDIO_HEARING_COMPSATN),1)
APP_TRACE_RX_ENABLE := 1
HEARING_MOD ?= HWIIR
endif
# HWFIR
# SWIIR
# HWIIR

TOTA_EQ_TUNING ?= 0

SPP_EQ_TUNING ?= 0

AUDIO_SECTION_ENABLE ?= 0

OSC_26M_X4_AUD2BB ?= 1

AUDIO_OUTPUT_VOLUME_DEFAULT ?= 16
# range:1~16

CODEC_DAC_MULTI_VOLUME_TABLE ?= 0

AUDIO_INPUT_CAPLESSMODE ?= 0

AUDIO_INPUT_LARGEGAIN ?= 0

AUDIO_CODEC_ASYNC_CLOSE ?= 0

AUDIO_SCO_BTPCM_CHANNEL ?= 1

export SCO_TRACE_CP_ACCEL ?= 0

export CVSD_BYPASS ?= 1

export LOW_DELAY_SCO ?= 0

export SPEECH_TX_24BIT ?= 0

SPEECH_BONE_SENSOR ?= 0

# VPU_NAME ?= LSM6DSV16BX

VPU_STREAM_SYNC_TUNING ?= 0

SPEECH_TX_DC_FILTER ?= 0

SPEECH_TX_AEC2FLOAT ?= 0

SPEECH_TX_NS3 ?= 0

SPEECH_TX_2MIC_NS2 ?= 0

SPEECH_TX_COMPEXP ?= 0

SPEECH_TX_EQ ?= 0

SPEECH_TX_POST_GAIN ?= 0

SPEECH_RX_NS2FLOAT ?= 0

SPEECH_RX_COMPEXP ?= 0

SPEECH_RX_EQ ?= 0

SPEECH_RX_POST_GAIN ?= 0

LARGE_RAM ?= 1

HSP_ENABLE ?= 0

SBC_FUNC_IN_ROM ?= 0

ROM_UTILS_ON ?= 0

APP_LINEIN_A2DP_SOURCE ?= 0

APP_I2S_A2DP_SOURCE ?= 0

VOICE_PROMPT ?= 1

TWS_PROMPT_SYNC ?= 1

export PROMPT_SELF_MANAGEMENT ?= 1

REPORT_CONNECTIVITY_LOG ?= 0

# TOTA1: old tota, TOTA2: new tota(debuging)
export TOTA ?= 0
export TOTA_v2 ?= 1

ifeq ($(TOTA_v2),1)
export TOTA := 0
endif

A2DP_EQ_24BIT ?= 1

A2DP_AAC_ON ?= 1

A2DP_SCALABLE_ON ?= 0

A2DP_LHDC_ON ?= 0

ifeq ($(A2DP_LHDC_ON),1)
A2DP_LHDC_V3 ?= 0
endif

A2DP_LDAC_ON ?= 0

export A2DP_LC3_ON ?= 0

export A2DP_AUDIO_STEREO_MIX_CTRL ?= 0

FACTORY_MODE ?= 1

ENGINEER_MODE ?= 1

ULTRA_LOW_POWER	?= 1

DAC_CLASSG_ENABLE ?= 0

NO_SLEEP ?= 0

CORE_DUMP ?= 0

CORE_DUMP_TO_FLASH ?= 0

export SYNC_BT_CTLR_PROFILE ?= 0

export A2DP_AVDTP_CP ?= 0

export A2DP_DECODER_VER := 2

export AUDIO_TRIGGER_VER := 1

SUPPORT_BATTERY_REPORT ?= 1

SUPPORT_HF_INDICATORS ?= 0

ifeq ($(A2DP_LHDC_ON),1)
AUDIO_BUFFER_SIZE ?= 140*1024
else
AUDIO_BUFFER_SIZE ?= 150*1024
endif

KBUILD_CPPFLAGS += \
    -DAPP_AUDIO_BUFFER_SIZE=$(AUDIO_BUFFER_SIZE) \
    -DCHARGER_PLUGINOUT_RESET=0

export AUDIO_OUTPUT_DC_AUTO_CALIB ?= 1
ifeq ($(AUDIO_OUTPUT_DC_AUTO_CALIB), 1)
export AUDIO_OUTPUT_DC_CALIB := 1
export AUDIO_OUTPUT_DC_CALIB_ANA := 0
export AUDIO_OUTPUT_DC_CALIB_DUAL_CHAN ?= 1
export AUDIO_OUTPUT_SET_LARGE_ANA_DC ?= 0
export AUDIO_OUTPUT_DIG_DC_DEEP_CALIB ?= 1
export AUDIO_OUTPUT_USE_FIXED_DC ?= 0
export DAC_DRE_ENABLE ?= 1
export AUDIO_ANA_DC_CALIB_USE_COMP ?= 0
export AUDIO_ANA_DC_CALIB_USE_SDM1B ?= 1
export CODEC_DAC_DC_NV_DATA ?= 1
export CODEC_DAC_DC_DYN_BUF ?= 1
export CODEC_DAC_DC_CHECK ?= 0
endif

ifeq ($(AUDIO_OUTPUT_DC_AUTO_CALIB),1)
KBUILD_CPPFLAGS += -DAUDIO_OUTPUT_DC_AUTO_CALIB
endif

ifeq ($(CODEC_DAC_DC_NV_DATA), 1)
KBUILD_CPPFLAGS += -DCODEC_DAC_DC_NV_DATA
endif

export AUDIO_ADC_DC_AUTO_CALIB ?= 0
ifeq ($(AUDIO_ADC_DC_AUTO_CALIB), 1)
export CODEC_ADC_DC_DYN_BUF ?= 1
export CODEC_ADC_DC_NV_DATA ?= 1
KBUILD_CPPFLAGS += -DAUDIO_ADC_DC_AUTO_CALIB
endif

ifeq ($(CODEC_ADC_DC_NV_DATA), 1)
KBUILD_CPPFLAGS += -DCODEC_ADC_DC_NV_DATA
endif

export DMA_DEBUG ?= 0
ifeq ($(DMA_DEBUG), 1)
KBUILD_CPPFLAGS += -DDMA_DEBUG
endif
export DEBUG_SLEEP_USER ?= 0
ifeq ($(DEBUG_SLEEP_USER), 1)
KBUILD_CPPFLAGS += -DDEBUG_SLEEP_USER
endif

#disable timer
export NO_TIMER	?= 0
ifeq ($(NO_TIMER),1)
KBUILD_CFLAGS += -DNO_TIMER
endif

export CALIB_SLOW_TIMER ?= 1

KBUILD_CPPFLAGS += \
    -D__APP_KEY_FN_STYLE_A__ \
    -D__EARPHONE_STAY_BOTH_SCAN__
#    -D__POWERKEY_CTRL_ONOFF_ONLY__

ifeq ($(PSAP_SW_APP),1)
export DMA_AUDIO_APP ?= 1
export DMA_AUDIO_APP_DYN_ON ?= 1
endif

ifeq ($(BTUSB_DUAL_MODE_SUPPORT),1)
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM ?= 2
# export USB_AUDIO_SEND_CHAN ?= 1
# export NO_MPU_DEFAULT_MAP := 0
export PMU_USB_PIN_CHECK := 0
export USB_AUDIO_SEND_MONO ?= 1
export AUDIO_INPUT_MONO ?= 1
export BT_USB_AUDIO_DUAL_MODE := 1
# export BTUSB_AUDIO_MODE := 1
export DELAY_STREAM_OPEN ?= 1
export USB_ISO ?= 1
endif
### USB related features cfg end ###

init-y      :=
core-y      := platform/main/ platform/drivers/random/ platform/hal/ platform/drivers/ana/ platform/drivers/norflash/ platform/cmsis/
KBUILD_CPPFLAGS += -Iplatform/cmsis/inc -Iplatform/hal -Iplatform/drivers/usb/usb_dev/inc

export DMA_AUDIO_APP ?= 0
ifeq ($(DMA_AUDIO_APP),1)
export DMA_RPC_CLI ?= 1
DMA_AUD_CFG_PATH := $(CHIP)
core-y += platform/drivers/stream_dma_rpc/
include $(srctree)/config/$(DMA_AUD_CFG_PATH)/dma_aud_cfg.mk
endif

ifeq ($(CHIP_HAS_PSRAM),1)
core-y += platform/drivers/psram/
endif

export HW_RANDOM ?= 1

export AF_DEVICE_I2S ?= 0
ifeq ($(AF_DEVICE_I2S),1)
KBUILD_CPPFLAGS += -DAF_DEVICE_I2S
endif

export AUDIO_DEMO_TEST ?= 0
ifeq ($(AUDIO_DEMO_TEST),1)
KBUILD_CPPFLAGS += -DAUDIO_DEMO_TEST
core-y += tests/audio_demo/
endif

ifneq ($(NOAPP),1)
core-y += apps/aiot_generic/
ifneq ($(TOTA_v2),1)
ifeq ($(filter 1, $(IBRT)),)
core-y += utils/kfifo/
endif
endif
core-y += utils/cqueue/ utils/list/ utils/hexdump/ utils/sha256/ utils/cfifo/
KBUILD_CPPFLAGS += -Iservices/audioflinger -Iutils/cqueue -Iservices/norflash_api
endif

# RTOS config
KERNEL      ?= RTX5
#KERNEL      ?= FREERTOS
#KERNEL      ?= RHINO
#KERNEL      ?= LITEOS_M

export BT_RF_TEST_MODULE ?= 1

export RTOS_IN_RAM ?= 1
ifeq ($(RTOS_IN_RAM), 1)
KBUILD_CPPFLAGS += -DRTOS_IN_RAM
endif
export OSTICK_USE_FAST_TIMER ?= 0
export FAST_TIMER_COMPENSATE ?= 0
export USE_OS_MAIN ?= 1

export LIBC_ADAPT_EN ?= 1
export USE_NTS_HEAP ?= 0

ifeq ($(KERNEL), RTX5)
KBUILD_CPPFLAGS += -DKERNEL_RTX5
ifeq ($(CP_ENABLE),1)
export OS_DYNAMIC_MEM_SIZE ?= 0x14000
else ifeq ($(USE_NTS_HEAP),1)
export OS_DYNAMIC_MEM_SIZE ?= 0x24000
else
export OS_DYNAMIC_MEM_SIZE ?= 0x3F000
endif
export OS_IDLESTKSIZE ?= 2048
ifeq ($(LIBC_ADAPT_EN),1)
KBUILD_CPPFLAGS += -DOS_WRAP_MALLOC
else
LDFLAGS_IMAGE += --wrap malloc --wrap calloc --wrap free --wrap realloc
LDFLAGS_IMAGE += --wrap _malloc_r --wrap _calloc_r --wrap _realloc_r --wrap _free_r --wrap _realloc_r
endif
LDFLAGS_IMAGE += --print-memory-usage
endif

ifeq ($(KERNEL), LITEOS_M)
export OSTICK_USE_FAST_TIMER := 0
export OS_HEAP_SIZE ?= 0x2C000
KBUILD_CPPFLAGS += -DKERNEL_LITEOS_M -DOS_HEAP_LINK_NAME=m_aucSysMem0 -DOS_HEAP_SIZE=${OS_HEAP_SIZE} -DOS_WRAP_MALLOC
KBUILD_CPPFLAGS += -DLOSCFG_BASE_CORE_TSK_LIMIT=64
KBUILD_CPPFLAGS += -DLOSCFG_BASE_IPC_SEM_LIMIT=128
KBUILD_CPPFLAGS += -DLOSCFG_BASE_IPC_MUX_LIMIT=128
KBUILD_CPPFLAGS += -DLOSCFG_BASE_IPC_QUEUE_LIMIT=64
KBUILD_CPPFLAGS += -DLOSCFG_BASE_CORE_SWTMR_LIMIT=128
ifneq ($(NOAPP),1)
KBUILD_CPPFLAGS += -DUSE_OS_MAIN
endif
export LIBC_INIT_AFTER_OS_INIT := 1
ifeq ($(LIBC_INIT_AFTER_OS_INIT),1)
KBUILD_CPPFLAGS += -DLIBC_INIT_AFTER_OS_INIT
endif
export BOARD_OS_WRAP_MALLOC ?= 1
ifeq ($(BOARD_OS_WRAP_MALLOC),1)
KBUILD_CPPFLAGS += -DOHOS_WRAP_MALLOC
else
LDFLAGS_IMAGE += --wrap malloc --wrap calloc --wrap free --wrap realloc
endif
export NO_LIBC ?= 0
ifeq ($(NO_LIBC),1)
KBUILD_CPPFLAGS += -DNO_LIBC -Dohos_build
endif
KBUILD_CPPFLAGS += -Irtos/liteos/liteos_m/
KBUILD_CPPFLAGS += -Irtos/liteos/liteos_m/utils/
KBUILD_CPPFLAGS += -Irtos/liteos/liteos_m/kernel/include/
endif

ifeq ($(KERNEL), FREERTOS)
export OS_HEAP_SIZE ?= 0x50000
ifeq ($(LIBC_ADAPT_EN),1)
KBUILD_CPPFLAGS += -DOS_WRAP_MALLOC
else
LDFLAGS_IMAGE += \
             --wrap _malloc_r --wrap _calloc_r --wrap _realloc_r \
             --wrap _reallocf_r --wrap _free_r
endif
KBUILD_CPPFLAGS += -DconfigTOTAL_HEAP_SIZE=$(OS_HEAP_SIZE)
endif

ifeq ($(KERNEL), RHINO)
export NO_STARTFILES ?= 1
KBUILD_CPPFLAGS += -DOS_WRAP_MALLOC
LDFLAGS_IMAGE += --wrap malloc --wrap calloc --wrap free --wrap realloc
endif

ifeq ($(NO_STARTFILES),1)
KBUILD_CPPFLAGS += -D__NO_STARTFILES__
LIB_LDFLAGS += -nostartfiles
endif

export BWIFI_RF_TEST_API ?= 0
ifeq ($(BWIFI_RF_TEST_API),1)
KBUILD_CPPFLAGS += -DBWIFI_RF_TEST_API=1
endif

# Host config
export SDIO_WIFI_HOST ?= 0
ifeq ($(SDIO_WIFI_HOST),1)
KBUILD_CPPFLAGS += -DSDIO_WIFI_HOST=1
endif

export WIFI_HOST_RPMSG ?= 0
ifeq ($(WIFI_HOST_RPMSG),1)
KBUILD_CPPFLAGS += -DWIFI_HOST_RPMSG=1
endif

ifneq ($(WIFI_REMOTE_CORE),)
KBUILD_CPPFLAGS += -DWIFI_REMOTE_CORE=$(WIFI_REMOTE_CORE)
endif

# Device config
export USB_HIGH_SPEED ?= 0
ifeq ($(USB_HIGH_SPEED),1)
KBUILD_CPPFLAGS += -DUSB_HIGH_SPEED=1
endif

export CONN_FIRMWARE ?= 0
ifeq ($(CONN_FIRMWARE), 1)
KBUILD_CPPFLAGS += -DCONN_FIRMWARE
endif

ifeq ($(SDIO_DEVICE_ENABLE),1)
KBUILD_CPPFLAGS += -DSDIO_DEVICE_ENABLE
endif

export FHOST_SDIO_DEVICE ?= 0
ifeq ($(FHOST_SDIO_DEVICE),1)
KBUILD_CPPFLAGS += -DFHOST_SDIO_DEVICE
export HW_CHECKSUM_EN := 0
export IMAGE_FILE ?= $(CHIP)_fhost_fw_sdio.elf
endif

export SDIO_DEVICE_IN_RAM ?= 0
ifeq ($(SDIO_DEVICE_IN_RAM),1)
KBUILD_CPPFLAGS += -DSDIO_DEVICE_IN_RAM
endif

export SDIO_DEVICE_TEST ?= 0
ifeq ($(SDIO_DEVICE_TEST),1)
KBUILD_CFLAGS += -DSDIO_DEVICE_TEST
endif

export SDIO_WIFI_TEST ?= 0
ifeq ($(SDIO_WIFI_TEST),1)
KBUILD_CPPFLAGS += -DSDIO_WIFI_TEST=1
endif

export USB_WIFI_TEST ?= 0
ifeq ($(USB_WIFI_TEST),1)
KBUILD_CPPFLAGS += -DUSB_WIFI_TEST=1
endif

ifeq ($(WIFI_PLAT_INIT_ONLY),1)

export WIFI_PLAT_INIT_DSPI ?= 0
ifeq ($(WIFI_PLAT_INIT_DSPI),1)
KBUILD_CPPFLAGS += -DWIFI_PLAT_INIT_DSPI
export MCU_SPI_SLAVE := 1
endif

endif

#add vowlan.mk for wifi low latency audio
export VOWLAN_SUPPORT ?= 0
ifeq ($(VOWLAN_SUPPORT), 1)
include $(srctree)/config/wifi6/vowlan.mk
endif

# BT config
export BT_RF_PHY :=
export BT_DEBUG_TPORTS ?= 0
export BT_NATIVE_SUPPORT ?= 0
ifeq ($(BT_NATIVE_SUPPORT),1)
KBUILD_CPPFLAGS += -DBT_NATIVE_SUPPORT
KBUILD_CPPFLAGS += -DINTERSYS_STACK_SIZE=2048
include $(srctree)/config/$(CHIP)/bt_config.mk
include $(srctree)/config/bt_common/dual_mode_bt.mk

HAS_BT_SYNC ?= 1
export BLE_AUDIO_ENABLED ?= 0
ifeq ($(BLE_AUDIO_ENABLED),1)
include $(srctree)/config/$(CHIP)/lea_config.mk
endif

# 2800BP, HP, WP use BT_VPA_CFG_TYPE=3, YP use BT_VPA_CFG_TYPE=1
export BT_VPA_CFG_TYPE := 3
ifeq ($(BT_RAMRUN_NEW),1)
core-y += platform/drivers/bt_controller/
endif
ifeq ($(WIFI_BT_COEX_SUPPORT),0)
export NET := 0
endif
else
AUDIO_PROCESS_ENABLE ?= 0
core-y += services/norflash_api/ services/nv_section/ utils/heap/ utils/crc/ services/audioflinger/ apps/common/
endif #BT_NATIVE_SUPPORT

ifeq ($(AF_DEVICE_INT_CODEC),1)
core-y += platform/drivers/codec/
export DRIVER_CODEC_ENABLE := 1
endif

ifeq ($(MSPI_WIFI_TEST),1)
export NET_OPENSSL_SUPPORT := 0
export WIFI_CONN := 1
export NET_LWIP_SUPPORT := 0
KBUILD_CPPFLAGS += -DMSPI_WIFI_TEST=1 -Iutils/crc
KBUILD_CPPFLAGS += -DWIFI_CONN
export MSPI_TX_ASYNC ?= 1
ifeq ($(MSPI_TX_ASYNC),1)
KBUILD_CPPFLAGS += -DMSPI_TX_ASYNC
export WIFI_RX_BURST_TIME ?= 0
else
export WIFI_RX_BURST_TIME ?= 500
endif
ifneq ($(CONN_POOL_BUF_CNT),)
KBUILD_CPPFLAGS += -DCONN_POOL_BUF_CNT=$(CONN_POOL_BUF_CNT)
endif
endif

## Net config
export REUSE_WIFI_CALI_RESULT ?= 0
export LWIP_IN_RAM ?= 1

#lwip support config
ifeq ($(LWIP_IN_RAM), 1)
KBUILD_CPPFLAGS += -DLWIP_IN_RAM
endif

export LWIP_VER ?= lwip_2.1.2
ifeq ($(LWIP_VER),lwip)
export POSIX_PATH ?= posix
else ifeq ($(LWIP_VER),lwip_2.1.2)
export POSIX_PATH ?= compat/posix
endif
export LWIP_ROOT ?= net/$(LWIP_VER)
KBUILD_CPPFLAGS += -I$(LWIP_ROOT)/src/include

export NET_LWIP_SUPPORT ?= 1
ifeq ($(NET_LWIP_SUPPORT),1)
export LWIP_COMPAT_SOCKETS ?= 2
export LWIP_AUTOIP_SUPPORT ?= 0
export LWIP_DHCP_DOES_ARP_CHECK ?= 0
export LWIP_NETBUF_RECVINFO ?= 0
export LWIP_HOOK_SOCKET ?= 0
export LWIP_MEM_LIBC_MALLOC ?= 0
export NET_LWIP_IPV6_SUPPORT ?= 0

ifeq ($(NET_LWIP_IPV6_SUPPORT),1)
KBUILD_CPPFLAGS += -DLWIP_IPV6_SUPPORT=1
core-y += services/aiot/wifi_unit_test/ipv6/
endif
# LWIP_COMPAT_SOCKETS=1 or LWIP_COMPAT_SOCKETS=2
ifneq ($(LWIP_COMPAT_SOCKETS),)
KBUILD_CPPFLAGS += -DLWIP_COMPAT_SOCKETS=$(LWIP_COMPAT_SOCKETS)
endif # LWIP_COMPAT_SOCKETS
ifeq ($(LWIP_AUTOIP_SUPPORT),1)
KBUILD_CPPFLAGS += -DCONFIG_AUTOIP
endif # LWIP_AUTOIP_SUPPORT
# LWIP_HOOK_SOCKET:BES extension to lwip function
ifeq ($(LWIP_HOOK_SOCKET),1)
KBUILD_CPPFLAGS += -DLWIP_HOOK_SOCKET
KBUILD_CPPFLAGS += -DLWIP_HOOK_SETSOCKOPT_ADD
endif # LWIP_HOOK_SOCKET
#If enable NET_LWIP_SUPPORT, we should at least be responsible for
#LWIP init and netif add, otherwise turn it off.
KBUILD_CFLAGS += -DLWIP_ETHERNETIF=1
#NET_LWIP_EXTERN indicates whether use customer's LWIP stack.
# 0: use LWIP stack in SDK
# 1: use LWIP stack from customer, not build LWIP in SDK
# 2: same as value 1, but with special Posix compatibility
export NET_LWIP_EXTERN ?= 0
ifeq ($(NET_LWIP_EXTERN),0)
KBUILD_CFLAGS += -DLWIP_SUPPORT=1
else
KBUILD_CFLAGS += -DLWIP_SUPPORT=0
endif

export LWIP_NO_TIMER ?= 0
ifeq ($(LWIP_NO_TIMER),1)
KBUILD_CFLAGS += -DCONFIG_LWIP_NO_TIMER
endif

MEM_LIBC_MALLOC ?= 0
ifeq ($(MEM_LIBC_MALLOC),1)
KBUILD_CFLAGS += -DMEM_LIBC_MALLOC=1
endif

export NET_LIBCURL_SUPPORT ?= 0
export NET_LIBRWS_SUPPORT ?= 0
export NET_MBEDTLS_SUPPORT ?= 0
export NET_MQTT_SUPPORT ?= 0
export NET_NGHTTP2_SUPPORT ?= 0
export NET_COAP_SUPPORT ?= 0
export NET_JANSSON_SUPPORT ?= 0
export NET_CJSON_SUPPORT ?= 0
export NET_FTP_CLIENT_SUPPORT ?= 0
export NET_WIFI_SOCKET_SUPPORT ?= 0
export NET_PING_SUPPORT ?= 1
export WIFI_IPERF_SUPPORT ?= 1
export NET_ICMP_REPLY_LEN_SET ?= 0
endif #NET_LWIP_SUPPORT

export BES_OTA_WIFI ?= 0
ifeq ($(BES_OTA_WIFI),1)
KBUILD_CFLAGS += -DBES_OTA_WIFI
export NET_LIBCURL_SUPPORT ?= 1
export OTA_WIFI_ABEQUAL ?= 0
ifeq ($(OTA_WIFI_ABEQUAL),1)
KBUILD_CFLAGS += -DOTA_WIFI_ABEQUAL
endif
export OTA_WIFI_SUBSYSTEM ?= 0
ifeq ($(OTA_WIFI_SUBSYSTEM),1)
KBUILD_CFLAGS += -DOTA_WIFI_SUBSYSTEM
endif
export OTA_SUBSYSTEM_USER ?= 0
ifeq ($(OTA_SUBSYSTEM_USER),1)
KBUILD_CFLAGS += -DOTA_SUBSYSTEM_USER
endif
export ORIGIN_IMAGE_FLASH_OFFSET ?= 0x20000
ifneq ($(ORIGIN_IMAGE_FLASH_OFFSET),)
KBUILD_CPPFLAGS += -DORIGIN_IMAGE_FLASH_OFFSET=$(ORIGIN_IMAGE_FLASH_OFFSET)
endif
endif #BES_OTA_WIFI

ifeq ($(NET_LIBCURL_SUPPORT),1)
KBUILD_CFLAGS += -D__NET_LIBCURL__
export CURL_USE_HAL_TIME ?= 1

#each time write 32K data to flash while ota upgrade
CURL_MAX_WRITE_SIZE ?= 16384
ifneq ($(CURL_MAX_WRITE_SIZE),16384)
KBUILD_CFLAGS += -DCURL_MAX_WRITE_SIZE=$(CURL_MAX_WRITE_SIZE)
endif
endif #NET_LIBCURL_SUPPORT

ifeq ($(NET_MBEDTLS_SUPPORT),1)
KBUILD_CFLAGS += -D__NET_MBEDTLS__ -DMBEDTLS_THREADING_ALT
export NET_MBEDTLS_AES_ALT ?= 0
ifeq ($(NET_MBEDTLS_AES_ALT),1)
KBUILD_CFLAGS += -DEN_MBEDTLS_AES_ALT
endif
export ENTROPY_HARDWARE_ALT ?= 0
ifeq ($(ENTROPY_HARDWARE_ALT),1)
KBUILD_CFLAGS += -DEN_HARDWARE_ENTROPY_ALT
KBUILD_CFLAGS += -DMBEDTLS_ENTROPY_MIN_HARDWARE=1
endif
export MBEDTLS_FS_IO ?= 0
ifeq ($(MBEDTLS_FS_IO),1)
KBUILD_CPPFLAGS += -DMBEDTLS_FS_IO
endif
export NET_MBEDTLS_TESTS_SUPPORT ?= 0
ifeq ($(NET_MBEDTLS_TESTS_SUPPORT),1)
KBUILD_CPPFLAGS += -DMBEDTLS_PLATFORM_FPRINTF_ALT
endif
endif #NET_MBEDTLS_SUPPORT

ifeq ($(SHANHAI_MBEDTLS_SUPPORT),1)
core-y += thirdparty/shanhai/
ifneq ($(MBEDTLS_CONFIG_FILE),)          #For global include file.
KBUILD_CPPFLAGS += -DMBEDTLS_CONFIG_FILE='"$(MBEDTLS_CONFIG_FILE)"'
endif
ifeq ($(SHANHAI_TEST),1)
core-y += tests/shanhai/
endif
endif # SHANHAI_MBEDTLS_SUPPORT

ifeq ($(NET_FTP_CLIENT_SUPPORT),1)
export LITTLEFS_ENABLE ?= 0
KBUILD_CPPFLAGS +=  -Inet/ftp/ftp_client -D__NET_FTP_CLIENT_SUPPORT__
endif

ifeq ($(NET_PING_SUPPORT),1)
KBUILD_CFLAGS += -DNET_PING_SUPPORT
endif

ifeq ($(NET_ICMP_REPLY_LEN_SET),1)
KBUILD_CFLAGS += -DNET_ICMP_REPLY_LEN_SET
endif

export RF_TRACE_BY_SPRINTF ?= 0
ifeq ($(RF_TRACE_BY_SPRINTF),1)
KBUILD_CFLAGS   += -D__RF_TRACE_BY_SPRINTF__
endif

ifeq ($(WIFI_CONN_NOSIGNALING_MODE),1)
KBUILD_CFLAGS   += -D__WIFI_CONN_NOSIGNALING_MODE__
endif

export RF_DIG_GAIN_USED ?= 0
ifeq ($(RF_DIG_GAIN_USED),1)
KBUILD_CFLAGS += -D__RF_DIG_GAIN_USED__
endif

export FLASH_FREQ_OFFSET_UESD ?= 1
ifeq ($(FLASH_FREQ_OFFSET_UESD),1)
KBUILD_CFLAGS += -D__FLASH_FREQ_OFFSET_UESD__
endif

export REUSE_WIFI_CALI_RESULT ?= 0
ifeq ($(CHIP),best2005)
export UART1_IOMUX_INDEX ?= 12
endif

export NET ?= 1
ifeq ($(NET),1)
core-y += net/ services/aiot/net_app/ services/aiot/factory/ platform/drivers/wifi/
KBUILD_CPPFLAGS += -DNET_EN=1
KBUILD_CPPFLAGS +=  -Inet -Inet/utils
endif

ifeq ($(USE_NTS_HEAP),1)
export NET_HEAP_SIZE ?= 0x30000
KBUILD_CPPFLAGS += -DUSE_NTS_HEAP -DNET_HEAP_SIZE=$(NET_HEAP_SIZE)
ifeq ($(NET_HEAP_IN_PSRAM),1)
KBUILD_CPPFLAGS += -DNET_HEAP_IN_PSRAM
endif
endif

# KBUILD_CPPFLAGS += -DESHELL_WAKEUP_TEST
ifneq ($(USB_TEST_ENABLE)_$(USB_TEST_ENABLE),0_0)
include config/best1700/usb_cfg.mk
endif

ifeq ($(LIBC_ADAPT_EN),1)
core-y += libc_adapter/
include $(srctree)/libc_adapter/libc_adapter.mk
endif

ifeq ($(CP_ENABLE),1)
RAMCP_SIZE := 0x2000
RAMCPX_SIZE := 0x1000
export WIFI_DRV_CP_ACCEL := 1
export A2DP_CP_ACCEL := 0
export AAC_DECODE_IN_CP := 0
export A2DP_TRACE_CP_ACCEL := 0
export SCO_CP_ACCEL := 0
export SCO_TRACE_CP_ACCEL := 0
export EQ_DRC_IN_CP := 0
else
RAMCP_SIZE := 0
RAMCPX_SIZE := 0
export A2DP_CP_ACCEL := 0
export SCO_CP_ACCEL := 0
endif

ifeq ($(WIFI_DRV_CP_ACCEL),1)
KBUILD_CPPFLAGS += -DWIFI_DRV_CP_ACCEL
endif

# service config
MULTIMEDIA ?= 1
ifeq ($(MULTIMEDIA), 1)
core-y += multimedia/ multimedia/algorithms/  platform/drivers/codec_dsp/
export AUDIO_RESAMPLE ?= 1
export RESAMPLE_ANY_SAMPLE_RATE ?= 1
export NO_MULTIMEDIA_CODEC ?= 0
export AF_STACK_SIZE ?= 10*1024

# alsa config
export ALSA_EN ?= 0
ifeq ($(ALSA_EN), 1)
KBUILD_CPPFLAGS += -D__ALSA_EN__
export ALSA_CONFIG_INDEX ?= 0
KBUILD_CPPFLAGS += -DALSA_CONFIG_INDEX=$(ALSA_CONFIG_INDEX)
endif

# lplayer config
export LPLAYER_EN ?= 0
ifeq ($(LPLAYER_EN), 1)
KBUILD_CPPFLAGS += -DLPLAYER_EN
export LPLAYER_DRIVER_EN ?= 1
export HTTP_MEDIA_SUPPORT_HTTPS ?= 1
export LPLAYER_FRAMEWORK_EN ?= 1
ifeq ($(BLE_AUDIO_ENABLED),1)
export AUDIO_SINK_SUPPORT_LE_AUDIO ?= 1
endif
ifeq ($(LPLAYER_FRAMEWORK_EN),1)
export HISTREAMER_RENDER_SUPPORT ?= 0
export LPLAYER_EFFECT_SUPPORT ?= 1
export LPLAYER_WATER_LINE_EN ?= 1
export LPLAYER_TYPE_EN ?= 1
export LPLAYER_USE_CMSIS ?= 1
export AUDIO_SINK_USE_LE_AUDIO ?= 0
export AUDIO_SINK_USE_BT_AUDIO ?= 0
ifneq ($(LPLAYER_USE_CMSIS), 1)
export OS_HAVE_POSIX ?= 1
endif
ifeq ($(LITTLEFS_PARTITION_SUPPORT), 1)
export LPLAYER_FS_EN ?= 1
endif
export LPLAYER_SUPPORT_AT_CMD ?= 1
KBUILD_CPPFLAGS += -DLPLAYER_FRAMEWORK_EN
ifeq ($(LPLAYER_SUPPORT_AT_CMD),1)
KBUILD_CPPFLAGS += -DLPLAYER_SUPPORT_AT_CMD
endif
export LPLAYER_CMD_EN ?= 1
export HTTS_MEDIA_SET_MBEDTLS_ALT ?= 1
ifeq ($(AUDIO_SINK_USE_LE_AUDIO), 1)
KBUILD_CPPFLAGS += -DAUDIO_SINK_USE_LE_AUDIO
endif
ifeq ($(AUDIO_SINK_USE_BT_AUDIO), 1)
KBUILD_CPPFLAGS += -DAUDIO_SINK_USE_BT_AUDIO
endif
else
export HISTREAMER_RENDER_SUPPORT ?= 1
export LPLAYER_EFFECT_SUPPORT ?= 0
export LPLAYER_WATER_LINE_EN ?= 0
export LPLAYER_TYPE_EN ?= 0
export HTTPS_CA_USE_FS_IO ?= 1
export HTTS_MEDIA_SET_MBEDTLS_ALT ?= 0
endif
export MP3_CODEC_USE_MINIMP3_2 ?= 1
export MINIMP4_DEMUXER_SUPPORT ?= 1
export FDKAAC_USE_MALLOC ?= 1
KBUILD_CPPFLAGS += -DFDKAAC_USE_MALLOC
endif
ifeq ($(HISTREAMER_RENDER_SUPPORT),1)
KBUILD_CPPFLAGS += -DHISTREAMER_RENDER_SUPPORT
endif
ifeq ($(LPLAYER_EFFECT_SUPPORT),1)
KBUILD_CPPFLAGS += -DLPLAYER_EFFECT_SUPPORT
endif
ifeq ($(LPLAYER_WATER_LINE_EN),1)
KBUILD_CPPFLAGS += -DLPLAYER_WATER_LINE_EN
endif
ifeq ($(LPLAYER_TYPE_EN),1)
KBUILD_CPPFLAGS += -DLPLAYER_TYPE_EN
endif

# aiot_codec config
export AIOT_CODEC_EN ?= 0

# http_media config
export HTTP_MEDIA_EN ?= 0
ifeq ($(HTTP_MEDIA_EN),1)
ifneq ($(NET), 1)
$(error "error: HTTP_MEDIA_EN depend on NET")
endif
ifneq ($(NET_LIBCURL_SUPPORT), 1)
$(error "error: HTTP_MEDIA_EN depend on NET_LIBCURL_SUPPORT")
endif
else
export LPLAYER_SOURCE_NOT_SUPPORT_WIFI := 1
endif
else
KBUILD_CPPFLAGS += -DMULTIMEDIA_DISABLE
endif #MULTIMEDIA

# bth config
export BT_RPC_EN ?= 0
ifeq ($(BT_RPC_EN),1)
core-y += platform/drivers/bt_host/ platform/drivers/dsp_m55/ apps/dsp_m55/ apps/app_rpc/
export BTH_FLASH_BOOT ?= 1
export DSP_M55_FLASH_BOOT ?= 1
export APP_RPC_BTH_M55_EN ?= 1
endif

export AUDIO_SINK_SUPPORT_A2DP_SOURCE ?= 0
ifeq ($(AUDIO_SINK_SUPPORT_A2DP_SOURCE),1)
core-y += apps/sys2bth_bt_source/
endif

export GAF_DECODER_CROSS_CORE_USE_HIFI ?=0
ifeq ($(GAF_DECODER_CROSS_CORE_USE_HIFI),1)
KBUILD_CPPFLAGS += -DGAF_DECODER_CROSS_CORE_USE_HIFI
endif

export GAF_ENCODER_CROSS_CORE_USE_HIFI ?=0
ifeq ($(GAF_ENCODER_CROSS_CORE_USE_HIFI),1)
KBUILD_CPPFLAGS += -DGAF_ENCODER_CROSS_CORE_USE_HIFI
endif

# openamp config
ifeq ($(OPENAMP_ENABLE),1)
-include $(srctree)/config/$(CHIP)/openamp_cfg.mk
endif

export RMT_TRACE ?= 1
ifeq ($(RMT_TRACE),1)
core-y += platform/drivers/rmt_trace/
endif

export BT_HOST ?= 0
ifeq ($(BT_HOST),1)
core-y += platform/drivers/bt_host/
endif

export BT_HOST_CP ?= 0
ifeq ($(BT_HOST_CP), 1)
KBUILD_CPPFLAGS += -DBT_HOST_CP
endif

ifeq ($(CHIP_HAS_CP)-$(CP_AS_SUBSYS),1-1)
core-y += platform/drivers/cp_subsys/
endif

export A2DP_DECODER_CROSS_CORE ?= 0
ifeq ($(A2DP_DECODER_CROSS_CORE),1)
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE

export A2DP_DECODER_CROSS_CORE_USE_HIFI ?= 0
export A2DP_DECODER_CROSS_CORE_USE_M55 ?= 0
ifeq ($(A2DP_DECODER_CROSS_CORE_USE_M55),1)
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE_USE_M55
else
A2DP_DECODER_CROSS_CORE_USE_HIFI := 1
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE_USE_HIFI
endif
endif

export IS_ALWAYS_KEEP_A2DP_TARGET_BUFFER_COUNT ?= 1

# ext audio config
export EXT_AUDIO_SUPPORT ?= 0
ifeq ($(EXT_AUDIO_SUPPORT),1)
core-y += apps/ext_audio_process/
endif
ifneq ($(filter 1,$(BT_RPC_EN) $(APP_RPC_ENABLE)),)
KBUILD_CPPFLAGS += -DAPP_RPC_ENABLE
endif

ifeq ($(APP_RPC_M55_DSP_EN), 1)
# core-y += apps/app_rpc/
core-y += platform/drivers/hifi4/
# # core-y += apps/app_rpc/rpc_m55_dsp/
endif

export WAKEUP_SRC_STATS ?= 0
ifeq ($(WAKEUP_SRC_STATS), 1)
KBUILD_CPPFLAGS += -DWAKEUP_SRC_STATS
endif

export TRACE_CPU_IDLE_OUTPUT ?= 0
ifeq ($(TRACE_CPU_IDLE_OUTPUT), 1)
KBUILD_CPPFLAGS += -DTRACE_CPU_IDLE_OUTPUT0
endif

export TRACE_PRINTF_LEN ?= 256

export BLE_WIFI_DUAL_CHIP_MODE ?= 0
ifeq ($(BLE_WIFI_DUAL_CHIP_MODE),1)
KBUILD_CPPFLAGS += -DBLE_WIFI_DUAL_CHIP_MODE
export DUAL_CHIP_MODE_ROLE_WIFI ?= 1
ifeq ($(DUAL_CHIP_MODE_ROLE_WIFI),1)
KBUILD_CPPFLAGS += -DDUAL_CHIP_MODE_ROLE_WIFI
endif # DUAL_CHIP_MODE_ROLE_WIFI
endif # BLE_WIFI_DUAL_CHIP_MODE

# Link script
ifeq ($(ROM_BUILD),1)
LDS_FILE	:= rom.lds
ROM_SIZE	:= 0x80000
else ifeq ($(NANDFLASH_BUILD),1)
LDS_FILE	:= best1000_nand.lds
else
LDS_FILE	:= best1000.lds
endif
LDFLAGS_IMAGE += --print-memory-usage

ifeq ($(NOSYS),0)
CFLAGS_IMAGE += -u _printf_float -u _scanf_float
endif

export FLASH_NV_FACTORY ?= 1
ifeq ($(FLASH_NV_FACTORY),1)
KBUILD_CPPFLAGS += -DFLASH_NV_FACTORY
export WIFI_FACTORY_EN ?= 1
endif

# factory backup enable
export WIFI_FACTORY_BACKUP_EN ?= 1
ifeq ($(WIFI_FACTORY_BACKUP_EN), 1)
export FACTORY_SECTION_SIZE ?= 0x2000
export FACTORY_SECTOR_OFFSET ?= 0
export FACTORY_BK_SECTOR_OFFSET ?= 0x1000
endif

KBUILD_CPPFLAGS += -DWIFI_FACTORY_RESV_DISABLE

ifeq ($(NET),1)
export WIFI_RF_TEST_MODULE ?= 1
export WIFI_BT_COEX_SUPPORT ?= 1
include $(srctree)/config/wifi6/wifi.mk
ifeq ($(WIFI_BT_COEX_SUPPORT),1)
include $(srctree)/config/wifi6/wifi_bt_coex.mk
export BT_RF_I2V_BYPASS := 0
endif
endif

export FAST_XRAM_SECTION_SIZE ?= 0x10000

ifneq ($(RAM_SIZE),)
export RAM_SIZE := $(RAM_SIZE)-$(RAMCP_SIZE)-$(RAMCPX_SIZE)-$(WFRAM_SIZE)-$(WIFI_ROM_RAM_SIZE)
KBUILD_CPPFLAGS += -DRAM_SIZE=$(RAM_SIZE)
KBUILD_CPPFLAGS += -DRAM_BASE=RAM0_BASE
KBUILD_CPPFLAGS += -DRAMCP_SIZE=$(RAMCP_SIZE) -DRAMCPX_SIZE=$(RAMCPX_SIZE)
KBUILD_CPPFLAGS += -DRAMCP_BASE=RAM0_BASE+$(RAM_SIZE)+$(RAMCPX_SIZE)
endif

ifneq ($(LWIP_COMPAT_SOCKETS), )
KBUILD_CPPFLAGS += -DLWIP_COMPAT_SOCKETS=$(LWIP_COMPAT_SOCKETS)
endif

export NANDFLASH_SUPPORT ?= 0

export AOS_FS_ENABLE ?= 0
ifeq ($(AOS_FS_ENABLE), 1)
KBUILD_CPPFLAGS += -DAOS_FS_ENABLE
export SDMMC_ENABLE ?= 0
ifeq ($(SDMMC_ENABLE), 1)
KBUILD_CPPFLAGS += -DSDMMC_ENABLE
KBUILD_CPPFLAGS += -DSDMMC0_PULLUP_ENABLE
endif
export EVB_2800HP_SDMMC_SUPPORT ?= 0
ifeq ($(EVB_2800HP_SDMMC_SUPPORT), 1)
KBUILD_CPPFLAGS += -DEVB_2800HP_SDMMC_SUPPORT
endif
export USB_MTP_TEST ?= 0
ifeq ($(USB_MTP_TEST), 1)
KBUILD_CPPFLAGS += -DUSB_MTP_TEST
endif
export MTP_ENABLE ?= 0
ifeq ($(MTP_ENABLE), 1)
KBUILD_CPPFLAGS += -DMTP_ENABLE
endif #MTP_ENABLE
export MSD_ENABLE ?= 0
ifeq ($(MSD_ENABLE), 1)
KBUILD_CPPFLAGS += -DMSD_ENABLE
endif #MTP_ENABLE
endif #AOS_FS_ENABLE

export IBRT_UI ?= 0
ifeq ($(IBRT_UI),1)
KBUILD_CPPFLAGS += -DIBRT_UI
export CPPOBJ_ENABLE ?= 1
endif

export APP_SOUND_ENABLE ?= 0
ifeq ($(APP_SOUND_ENABLE),1)
KBUILD_CPPFLAGS += -DAPP_SOUND_ENABLE
endif

export APP_SPEAKER_UI_ENABLE ?= 0
ifeq ($(APP_SPEAKER_UI_ENABLE),1)
KBUILD_CPPFLAGS += -DAPP_SPEAKER_UI_ENABLE
endif

ifeq ($(MM_LOCAL_PLAYER),1)
export MM_LOCAL_PLAYER ?= 1
endif

export LOCAL_AUDIO_EARBUDS_SUPPORT ?= 0
ifeq ($(LOCAL_AUDIO_EARBUDS_SUPPORT),1)
KBUILD_CPPFLAGS += -DLOCAL_AUDIO_EARBUDS_SUPPORT
KBUILD_CPPFLAGS += -DLOCAL_AUDIO_SUPPORT
endif

export SDEMMC_PARTITION_ENABLE ?= 0
ifeq ($(SDEMMC_PARTITION_ENABLE), 1)
KBUILD_CPPFLAGS += -DSDEMMC_PARTITION_ENABLE
export AOS_SDMMCPART1_BLOCK_NUM ?= 0x1000000
KBUILD_CPPFLAGS += -DAOS_SDMMCPART1_BLOCK_NUM=$(AOS_SDMMCPART1_BLOCK_NUM)
export AOS_SDMMCPART2_BLOCK_NUM ?= 0x1000000
KBUILD_CPPFLAGS += -DAOS_SDMMCPART2_BLOCK_NUM=$(AOS_SDMMCPART2_BLOCK_NUM)
export AOS_SDMMC_PART_NUM ?= 2
KBUILD_CPPFLAGS += -DAOS_SDMMC_PART_NUM=$(AOS_SDMMC_PART_NUM)
endif

ifeq ($(WIFI_USB_AUDIO_SUPPORT),1)
ifneq ($(VOWLAN_SUPPORT),1)
KBUILD_CPPFLAGS += -DWIFI_USB_AUDIO_SUPPORT
endif
endif

ifeq ($(NET_MUSIC_SUPPORT), 1)
KBUILD_CPPFLAGS += -DNET_MUSIC_SUPPORT
ifeq ($(NET_MUSIC_APP_SUPPORT),1)
core-y += apps/net_music/
endif

ifeq ($(XPLAY_SUPPORT), 1)
KBUILD_CPPFLAGS += -DXPLAY_SUPPORT
ifeq ($(XPLAY_ADHOC_SUPPORT), 1)
KBUILD_CPPFLAGS += -DXPLAY_ADHOC_SUPPORT
#add low_latency.mk for wifi low latency audio
export XPLAY_LOW_LATENCY ?= 0
ifeq ($(XPLAY_LOW_LATENCY), 1)
include $(srctree)/net/net_music/xplay/$(XPLAY_VERSION)/scripts/low_latency.mk
endif
endif #XPLAY_ADHOC_SUPPORT
endif #XPLAY_SUPPORT
endif #NET_MUSIC_SUPPORT

# APP_AUDIO_THREAD_STACK_SIZE
ifneq ($(APP_AUDIO_THREAD_STACK_SIZE), )
KBUILD_CPPFLAGS += -DAPP_AUDIO_THREAD_STACK_SIZE=$(APP_AUDIO_THREAD_STACK_SIZE)
endif

export AUDIO_USER_FOCUS_CTRL ?= 0
ifeq ($(AUDIO_USER_FOCUS_CTRL),1)
KBUILD_CPPFLAGS += -DAUDIO_USER_FOCUS_CTRL
endif

export WIFI_DRV_BOARD_CFG ?= 0
ifneq ($(WIFI_DRV_BOARD_CFG), 0)
KBUILD_CPPFLAGS += -DWIFI_DRV_BOARD_CFG=$(WIFI_DRV_BOARD_CFG)
endif

export MDLL_MHZ ?= 192
ifeq ($(MDLL_MHZ), 240)
export OSC_26M_X4_AUD2BB := 0
export FLASH_SRC_FREQ_MHZ := 26
export FLASH_SPEED_MHZ := 26
KBUILD_CPPFLAGS += -DMDLL_MHZ=$(MDLL_MHZ)
endif

# http download file test (eshell cmd: httpdl_url)
ifeq ($(HTTP_DOWNLOAD_TEST),1)
core-y += tests/http_download/
endif
