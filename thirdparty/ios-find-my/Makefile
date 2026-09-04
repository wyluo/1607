
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy_config.cpp))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)findmy_api/*.c))

obj_lib_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy.cpp))
obj_lib_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy_crypto.cpp))
obj_lib_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy_config_ctrl_point.cpp))
obj_lib_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy_debug_ctrl_point.cpp))
obj_lib_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy_non_owner_ctrl_point.cpp))
obj_lib_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy_pair_ctrl_point.cpp))
obj_lib_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/findmy_paired_owner_ctrl_point.cpp))

libfindmy_crypto-y := $(obj_lib_c:.c=.o) $(obj_lib_cpp:.cpp=.o)
obj-y := libfindmy_crypto.a
obj-y += $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BT_SERVICE_UX_INCLUDES) \
    -I$(BLE_STACK_DIR_PATH)/inc \
    -I$(BLE_STACK_DIR_PATH)/inc/l2cap \
    -I$(BLE_STACK_DIR_PATH)/inc/gap \
    -I$(BLE_STACK_DIR_PATH)/inc/gatt \
    -I$(BLUETOOTH_STACK_DIR_PATH)/ble_stack_new/inc \
    -I$(BT_PROFILES_DIR_PATH)/inc \
    -I$(BLE_PROFILES_DIR_PATH)/inc \
    -I$(BT_APP_DIR_PATH)/inc \
    -I$(BT_APP_DIR_PATH)/inc/a2dp_codecs \
    -I$(BT_IF_DIR_PATH)/inc \
    -I$(BLE_APP_DIR_PATH)/inc \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/adapter_service \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/bt/common \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/bt \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble/common \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble/gap \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble/gatt \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble/aob \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble/gfps \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble/dp \
    -I$(BLUETOOTH_ADAPTER_DIR_PATH)/inc/ble/ai \
    -I$(BT_AUD_FOCUS_DIR_PATH) \
    -Ithirdparty/ios-find-my/inc \
    -Ithirdparty/ios-find-my/findmy_api \
    -Iutils/cqueue \
    -Iutils/encrypt \
    -Imultimedia/inc/audio/codec/sbc/inc \
    -Iplatform/drivers/bt \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/earbuds/conn \
    -Iapps/battery \
    -Iservices/audio_manager \
    -Iservices/audio_bt \
    -Iutils/kfifo \
    -Iutils/hwtimer_list \
    -Iplatform/drivers/ana \
    -Iservices/norflash_api \
    -Iservices/nv_section/factory_section \
    -Iutils/heap \
    -Iutils/mbedtls/include/ \
    -Iutils/mbedtls/include/mbedtls \
    -Iutils/mbedtls/library \
    -Iutils/mbedtls/include/psa \
    -Iutils/hsm

