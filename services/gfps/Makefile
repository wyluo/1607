
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/gfps.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/gfps_ble.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/gfps_rfcomm.cpp))

obj_lib_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/gfps_crypto.c))
ifeq ($(SASS_ENABLE),1)
obj_lib_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/gfps_sass.cpp))
endif

#CRYPTO_LIB_NAME := libgfps_crypto
#$(CRYPTO_LIB_NAME)-y := $(obj_c:.c=.o)

libgfps_crypto-y := $(obj_lib_c:.c=.o) $(obj_lib_cpp:.cpp=.o)
obj-y := libgfps_crypto.a
obj-y += $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/gfps/inc \
    -Iutils/cqueue \
    -Iutils/encrypt \
    -Iplatform/drivers/bt \
    -Iapps/key \
    -Iapps/main \
    -Iapps/earbuds/conn \
    -Iservices/audio_manager/inc \
    -Iservices/audio_bt \
    -Iutils/hwtimer_list \
    -Iservices/nv_section/customparam_section \
    -Iutils/hsm \
    -Iplatform/drivers/ana
