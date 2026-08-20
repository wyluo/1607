cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(CHIP_SUBSYS),sensor_hub)
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
CFLAGS_app_sensor_hub.o += -DCHIP_SUBSYS_SENSORHUB
else
obj-y := app_sensor_hub.cpp
ifeq ($(CHIP_ROLE_CP),1)
CFLAGS_app_sensor_hub.o += -DCHIP_SUBSYS_SENSORHUB
else
obj-y += mcu_sensor_hub_app.cpp
CFLAGS_app_sensor_hub.o += -DCHIP_SUBSYS_MCU
endif
ifeq ($(VAD_IF_TEST),1)
obj-y += mcu_sensor_hub_vad_app.cpp mcu_sensor_hub_app_ai.cpp mcu_sensor_hub_app_ai_ota.cpp
endif
endif

ifeq ($(VAD_IF_TEST),1)
ccflags-y += -DVAD_IF_TEST
endif

ifeq ($(POWER_TEST),1)
ccflags-y += -DPOWER_TEST
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP
endif

ifeq ($(MCU_SENSOR_HUB_WATCH_DOG_INIT_OFF),1)
ccflags-y += -DMCU_SENSOR_HUB_WATCH_DOG_INIT_OFF
endif

ifeq ($(CORE_BRIDGE_DEMO_MSG),1)
CFLAGS_mcu_sensor_hub_app.o += -DCORE_BRIDGE_DEMO_MSG
endif

ifneq ($(APP_CORE_BRIDGE_MAX_DATA_PACKET_SIZE),)
CFLAGS_app_sensor_hub.o += -DAPP_CORE_BRIDGE_MAX_DATA_PACKET_SIZE=$(APP_CORE_BRIDGE_MAX_DATA_PACKET_SIZE)
endif

ifneq ($(APP_CORE_BRIDGE_RX_BUFF_SIZE),)
CFLAGS_app_sensor_hub.o += -DAPP_CORE_BRIDGE_RX_BUFF_SIZE=$(APP_CORE_BRIDGE_RX_BUFF_SIZE)
endif

ifneq ($(APP_CORE_BRIDGE_MAX_XFER_DATA_SIZE),)
CFLAGS_app_sensor_hub.o += -DAPP_CORE_BRIDGE_MAX_XFER_DATA_SIZE=$(APP_CORE_BRIDGE_MAX_XFER_DATA_SIZE)
endif

ifneq ($(APP_CORE_BRIDGE_RX_THREAD_TMP_BUF_SIZE),)
CFLAGS_app_sensor_hub.o += -DAPP_CORE_BRIDGE_RX_THREAD_TMP_BUF_SIZE=$(APP_CORE_BRIDGE_RX_THREAD_TMP_BUF_SIZE)
endif

ifneq ($(APP_CORE_BRIDGE_TX_THREAD_STACK_SIZE),)
CFLAGS_app_sensor_hub.o += -DAPP_CORE_BRIDGE_TX_THREAD_STACK_SIZE=$(APP_CORE_BRIDGE_TX_THREAD_STACK_SIZE)
endif

ifneq ($(APP_CORE_BRIDGE_RX_THREAD_STACK_SIZE),)
CFLAGS_app_sensor_hub.o += -DAPP_CORE_BRIDGE_RX_THREAD_STACK_SIZE=$(APP_CORE_BRIDGE_RX_THREAD_STACK_SIZE)
endif

ifneq ($(SENSOR_HUB_BSP_TEST),)
ccflags-y += -DSENSOR_HUB_BSP_TEST
endif

ifeq ($(VPU_CFG_ON_SENSOR_HUB),1)
CFLAGS_mcu_sensor_hub_app.o += -DVPU_CFG_ON_SENSOR_HUB
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iplatform/drivers/sensor_hub \
	-Iutils/crc \
	-Iutils/cqueue \
	-Iutils/heap \
	-Iplatform/hal \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/sensor_hub \
	-Itests/sensor_hub/inc \
	-Itests/sensor_hub/sensor_hub_ai \
	-Iapps/common \
	-Iapps/key \
	-Iapps/sensorhub \
	-Iservices/audioflinger \
	-Iservices/dma_audio/app \
	-Iservices/dma_audio/common \
	-Iservices/audio_manager/inc
	
ifeq ($(CP_AS_SUBSYS),1)
ccflags-y += \
	-Iplatform/drivers/cp_subsys
endif
