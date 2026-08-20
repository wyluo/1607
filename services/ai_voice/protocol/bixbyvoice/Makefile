cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bixbyvoice_manager/*.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bixbyvoice_bt/*.cpp))


src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

SMARTVOICE_LIB_NAME := lib_bixbyvoice

$(SMARTVOICE_LIB_NAME)-y := $(src_obj)

obj-y :=  $(SMARTVOICE_LIB_NAME).a

ccflags-y +=  -Iapps/main \
              -Iapps/audioplayers \
              -Iapps/key \
              -Iplatform/hal \
              -Iplatform/drivers/bt \
              $(BLUETOOTH_ADAPTER_INCLUDES) \
              -Iservices/ai_voice/algorithm \
              -Iservices/ai_voice/protocol/bixbyvoice/bixbyvoice_bt \
              -Iservices/ai_voice/protocol/bixbyvoice/bixbyvoice_manager \
              -Iservices/ai_voice/audio \
              -Iservices/ai_voice/codec/compression \
              -Iservices/ai_voice/codec/opus121/include \
              -Iservices/ai_voice/transport \
              -Iservices/ai_voice/manager \
              -Iservices/app_ai/voice_sbc \
              -Iservices/app_ai/inc \
              -Iservices/resources \
              -Iservices/nv_section/factory_section \
              -Ithirdparty/userapi \
              -Iutils/cqueue \
              -Iutils/crc \
              -Iutils/heap \
              -Iapps/audioplayers \
              -Iapps/audioplayers/a2dp_decoder
