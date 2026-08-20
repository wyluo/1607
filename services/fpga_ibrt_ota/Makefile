cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += -Iplatform/drivers/ana \
					-Iplatform/hal \
					-Iservices/bluedroid/adapter/src \
					-Iapps/key \
					-Iservices/audio_eq \
					$(BLUETOOTH_ADAPTER_INCLUDES) \
					-Iservices/overlay \
					-Iservices/nv_section/factory_section \
					-Iservices/resources \
                    -Iservices/audio_manager/inc \
					-Iplatform/drivers/uarthci \
					-Iplatform/drivers/ana \
					-Iplatform/drivers/bt \
					-Iplatform/drivers/main \
					-Iutils/cqueue \
					-Iutils/heap \
					-Iutils/retention_ram \
					-Iservices/audioflinger \
					-Iutils/lockcqueue \
					-Iutils/hwtimer_list/ \
					-Iutils/hci_transport_itf \
					-Iutils/boot_struct \
					-Iapps/main \
					-Iapps/common \
					-Iapps/audioplayers \
					-Iapps/factory \
					-Iapps/ota \
					-Iservices/bridge/ \
					-Iservices/bt_app \
					-Iservices/bt_app/a2dp_codecs/include \
					-Iservices/anc_spp_tool \
					-Iutils/crc \
					-Ithirdparty/userapi \
					-Iservices/norflash_api \
					-Iservices/bt_app
