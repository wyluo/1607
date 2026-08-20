cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

EAUDIO_LIB := libeaudio

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))

$(EAUDIO_LIB)-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += $(EAUDIO_LIB).a

subdir-ccflags-y += \
    -Iservices/audio_bt \
    -Iservices/audio_process \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/overlay \
    -Iservices/resources \
    -Iplatform/drivers/uarthci \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iutils/retention_ram \
    -Iservices/audioflinger \
    -Iutils/lockcqueue \
    -Iutils/heap \
    -Iutils/crc \
    -Iapps/battery \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/audioplayers \
    -Iapps/factory \
    -Iservices/bridge/ \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iservices/bt_app \
    -Iservices/ai_voice/manager \
    -Iservices/ai_voice/transport \
    -Iservices/app_ai/inc \
    -Iservices/bt_app/a2dp_codecs/include  \
    -Ithirdparty/tile \
    -Ithirdparty/tile/tile_target \
    -Ithirdparty/tile/tile_common/tile_assert \
    -Ithirdparty/tile/tile_common/tile_features \
    -Ithirdparty/tile/tile_common/tile_gatt_db \
    -Ithirdparty/tile/tile_common/tile_player \
    -Ithirdparty/tile/tile_common/tile_service \
    -Ithirdparty/tile/tile_common/tile_storage \
    $(EAUDIO_INCLUDES)
