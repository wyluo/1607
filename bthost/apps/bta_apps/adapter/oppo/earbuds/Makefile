cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(CUSTOMER_ADAPTER_OPPO_SUPPORT),1)
obj-y := $(src_obj)
endif

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BT_SERVICE_UX_INCLUDES) \
    -Iservices/audio_bt \
    -Iplatform/hal \
    -Ibthost/apps/bta_apps/earbuds/inc \
    -Ibthost/apps/bta_apps/adapter/oppo/earbuds/inc
