cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iapps/key \
	-Iplatform/drivers/bt \
	-Iservices/ai_voice/manager \
	-Iservices/nv_section/factory_section \
	-Iservices/ai_voice/protocol/gma/encrypt \
	-Iservices/ai_voice/protocol/gma/gma_manager \
	-Iservices/ai_voice/codec/opus121/include \
	-Iutils/cqueue \
	-Iutils/sha256 \
	-Iutils/encrypt
