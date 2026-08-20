cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += -Iplatform/drivers/ana \
                    -Iplatform/hal \
                    -Iservices/bluedroid/adapter/src \
                    -Iapps/key \
                    -Iapps/bth_if \
                    -Iapps/bth_if/bt_if_client \
                    -Iservices/audio_bt \
                    -Iservices/audio_eq \
                    -Iservices/fs/fat \
                    -Iservices/fs/sd \
                    -Iservices/fs \
                    -Iservices/fs/fat/ChaN \
                    $(BLUETOOTH_ADAPTER_INCLUDES) \
                    -Iservices/overlay \
                    -Iservices/resources \
                    -Iservices/bt_app/a2dp_codecs/include \
                    -Iplatform/drivers/uarthci \
                    -Iplatform/drivers/ana \
                    -Iplatform/drivers/bt \
                    -Iutils/ \
                    -Iutils/cqueue \
                    -Iutils/heap \
                    -Iutils/retention_ram \
                    -Iservices/audioflinger \
                    -Iutils/lockcqueue \
                    -Iutils/boot_struct \
                    -Iutils/encrypt \
                    -Iutils/sha256 \
                    -Iutils/kfifo \
                    -Iapps/main \
                    -Iapps/common \
                    -Iapps/audioplayers \
                    -Iservices/app_ai/inc \
                    -Iapps/factory \
                    -Iservices/bridge/ \
                    -Iservices/bt_app \
                    -Iservices/anc_spp_tool \
                    -Iservices/tws/inc \
                    -Iutils/crc \
                    -Ithirdparty/userapi \
                    -Iapps/battery \
                    -Iservices/nv_section/factory_section \
                    -Iservices/ \
                    -Iservices/audio_manager \
                    -Iservices/audio_processs \
                    -Iservices/norflash_api \
                    -Iservices/ble_watch/services/ble_wifi \
                    -Iutils/eshell/ \
                    -Iapps/app_eshell/ \
                    -Inet/ \
                    -Inet/wifi/ \
                    -Inet/net_os/ \
                    -Inet/include/os/ \
                    -Inet/rndis/include


ifeq ($(TOTA_v2),1)
ccflags-y += -Iservices/tota_v2
endif

ifeq ($(WATCH_OTA),1)
ccflags-y += -Iservices/watch_ota
endif

ifeq ($(WIFI_ENABLE),1)
KBUILD_CFLAGS += -DWIFI_ENABLE
endif

