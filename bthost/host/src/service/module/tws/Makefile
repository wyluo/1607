cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -I./$(LEA_PLAYER_PATH)/inc \
    -Iservices/audio_manager/inc \
    -Iservices/audio_bt \
    -Iservices/app_ai/inc \
    -Iservices/tota_v2 \
    -Iservices/bt_sync \
    -Iservices/nv_section/factory_section \
    -I./services/gfps/inc \
    -I./platform/drivers/bt \
    -I./utils/cqueue \
    -I./utils/hsm \
    -I./utils/list \
    -I./utils/cfifo \
    -Iutils/heap/ \
    -Iapps/audioplayers/a2dp_decoder \
    -Iapps/audioplayers/audio_trigger/version1 \
    -Iapps/earbuds/conn \
    -Iapps/common \
    -Iapps/bt_sync \
    -Iapps/key

ifeq ($(SPA_AUDIO_ENABLE),1)
subdir-ccflags-y += -Ithirdparty/userapi/spa_dummy_app/inc
ifeq ($(SPA_AUDIO_SEC),1)
ccflags-y += -Ithirdparty/userapi/spa_dummy_app/sec
endif
endif

ifeq ($(DUAL_MIC_RECORDING), 1)
subdir-ccflags-y += -I./services/ai_voice/manager \
                    -I./services/ai_voice/protocol/dual_mic_recording/voice_manager
endif

ifeq ($(ENHANCED_TWS_UI_ENABLED), 1)
subdir-ccflags-y += -Ibthost/host/src/bta/tws/enhanced/tws_ui
endif
