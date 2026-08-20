cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/overlay \
    -Iservices/resources \
    -Iservices/audio_bt \
    -Iservices/audioflinger \
    -Iservices/audio_process \
    -Iservices/audio_manager/inc \
    -Iapps/audioplayers \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iutils/hci_transport_itf \
    -Iapps/main \
    -Iapps/key \
    -Iapps/common \
    -Iapps/earbuds/conn \
    -Iapps/earbuds/app_ibrt/inc \
    -Iservices/bt_app/ \
    -Iservices/osif/ \
    -Iservices/ota/ \
    -Iservices/norflash_api \
    -Iplatform/drivers/cp_accel \
    -Iutils/list

ifeq ($(BES_OTA),1)
subdir-ccflags-y += \
    -Iservices/ota/bes_ota/inc
endif

#WIFI OTA
ifeq ($(BES_OTA_WIFI),1)
obj-y += ota_wifi/
endif

ifeq ($(AI_OTA),1)
subdir-ccflags-y += \
    -Iservices/ota/ai_ota
endif
