cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(RTOS),1)
ccflags-y += -DRTOS
endif

ccflags-y +=  \
    -Iapps/audioplayers \
    -Iapps/battery \
    -Iapps/common \
    -Iapps/main \
    -Iapps/factory \
    -Iapps/pwl \
    -Iapps/key \
    -Iutils/boot_struct \
    -Iutils/list \
    -Iutils/crc \
    -Iservices/bt_app \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/audio_bt \
    -Iservices/resources \
    -Iservices/overlay \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/norflash \
    -Iplatform/hal/best1400 \
    -Iplatform/drivers/ana \
    -Iutils/heap \
    -Itests/hwtest

ifneq ($(DEBUG_PORT),)
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_reliability_test_main.o += -D__AUDIO_RESAMPLE__
endif
ifeq ($(SW_CAPTURE_RESAMPLE),1)
CFLAGS_reliability_test_main.o += -DSW_CAPTURE_RESAMPLE
endif

ifeq ($(GPIO_TEST),1)
CFLAGS_reliability_test_main.o += -DGPIO_TEST
endif

ifeq ($(RF_TEST),1)
CFLAGS_reliability_test_main.o += -DRF_TEST
ifeq ($(RF_TEST_LONG),1)
CFLAGS_reliability_test_main.o += -DRF_TEST_LONG
endif
ifeq ($(RF_TEST_ONCE),1)
CFLAGS_reliability_test_main.o += -DRF_TEST_ONCE
endif
endif

ifeq ($(SENSOR_HUB_TEST),1)
ccflags-y += -Iplatform/drivers/sensor_hub
CFLAGS_reliability_test_main.o += -DSENSOR_HUB_TEST
endif

ifeq ($(I2S_TEST),1)
CFLAGS_reliability_test_main.o += -DI2S_TEST
endif

ifeq ($(TDM_TEST),1)
CFLAGS_reliability_test_main.o += -DTDM_TEST
endif

ifeq ($(BT_SRAM_TEST),1)
CFLAGS_reliability_test_main.o += -DBT_SRAM_TEST
endif

ifeq ($(GPADC_TEST),1)
CFLAGS_reliability_test_main.o += -DGPADC_TEST
endif
