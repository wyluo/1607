cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(BT_SERVICE_ENABLE),1)
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_bt_api.cpp))

obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_a2dp_sink.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_a2dp_src.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_avrcp.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_dip.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_hfp_ag.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_hfp_hf.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_spp.cpp))
endif

obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_ble_api.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_lea_api.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_gatt_api.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_iap2_api.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_pan_api.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_hid_device_api.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bta_hid_host_api.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iapps/key \
    -Iapps/earbuds/app_ibrt/inc \
    -Iplatform/drivers/bt \
    -Ibthost/host/src/pts \
    -Ibthost/host/src/service/module/config \
    -Ibthost/host/inc/bta/bt \
    -Ibthost/host/inc/service/le \
    -Ibthost/host/inc/service/lea \
    -Ibthost/host/inc/service/iap2 \
    -Ibthost/host/inc/service/am \
    -Iservices/audio_bt \
    -Iutils/hsm \
    -Iservices/audio_manager/inc

ifeq ($(ENHANCED_TWS_UI_ENABLED), 1)
subdir-ccflags-y += \
    -Ibthost/host/src/bta/tws/enhanced/tws_ui
endif
