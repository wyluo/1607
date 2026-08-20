cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_target/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_target/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_assert/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_assert/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_features/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_features/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_gatt_db/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_gatt_db/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_service/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_service/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_storage/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/tile_common/tile_storage/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

LIB_BIN_DIR := thirdparty/lib/tile
obj-y += libtile.a

ifeq ($(BLE_V2),1)
subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iapps/key \
    -Iapps/main \
    -Iapps/audioplayers \
    -Iapps/battery \
    -Iplatform/drivers/bt \
    -Iplatform/hal \
	-Ithirdparty/tile/tile_target  \
	-Ithirdparty/tile/tile_common \
	-Ithirdparty/tile/tile_common/tile_assert  \
	-Ithirdparty/tile/tile_common/tile_features  \
	-Ithirdparty/tile/tile_common/tile_gatt_db  \
	-Ithirdparty/tile/tile_common/tile_service  \
	-Ithirdparty/tile/tile_common/tile_storage  \
	-Ithirdparty/tile/tile_common/tile_timer  \
	-Iservices/nv_section/customparam_section \
    -Iutils/cqueue \
    -Iservices/audio_bt \
	-Imultimedia/inc/opus121/include \
	-Imultimedia/inc/speech/application/Pcm8kCvsd/include \
	-Imultimedia/inc/speech/codec/codecs/adpcm \
	-Imultimedia/inc/speech/process/lc_mmse_ns/include \
	-Imultimedia/inc/speech/process/ns_and_ec/include \
	-Imultimedia/inc/speech/process/coherent_denoise/include \
	-Imultimedia/inc/speech/process/dual_mic_denoise/include \
	-Imultimedia/inc/speech/process/speech_drc/include \
	-Imultimedia/inc/speech/process/far_field_speech_enhancement/include \
	-Imultimedia/inc/speech/process/plc/include \
	-Imultimedia/inc/speech/process/common/include \
	-Imultimedia/inc/speech/application/Pcm8kCvsd/include \
	-Imultimedia/inc/audio/codec/sbc/inc \
    

else
subdir-ccflags-y += \
  $(BLUETOOTH_ADAPTER_INCLUDES) \
  -Iapps/audioplayers/ \
  -Iapps/common/ \
  -Iapps/battery/ \
  -Iapps/key/ \
  -Iapps/main/ \
	-Iapps/factory \
  -Iplatform/hal \
  -Iplatform/drivers/ana \
  -Iplatform/drivers/norflash \
	-Iplatform/drivers/uarthci \
	-Iplatform/drivers/bt \
  -Iservices/nvrecord \
  -Iservices/nv_section/customparam_section/ \
  -Iservices/nv_section/userdata_section/ \
	-Iservices/voicepath \
	-Iservices/voicepath/smartvoice \
  -Iservices/voicepath/gsound/gsound_target/ \
  -Iservices/resources	\
	-Iservices/bluedroid/adapter/src \
	-Iservices/audio_bt \
	-Iservices/audio_eq \
	-Iservices/overlay \
	-Iservices/audioflinger \
	-Iservices/bridge/ \
	-Imultimedia/inc/opus121/include \
	-Imultimedia/inc/speech/application/Pcm8kCvsd/include \
	-Imultimedia/inc/speech/codec/codecs/adpcm \
	-Imultimedia/inc/speech/process/lc_mmse_ns/include \
	-Imultimedia/inc/speech/process/ns_and_ec/include \
	-Imultimedia/inc/speech/process/coherent_denoise/include \
	-Imultimedia/inc/speech/process/dual_mic_denoise/include \
	-Imultimedia/inc/speech/process/speech_drc/include \
	-Imultimedia/inc/speech/process/far_field_speech_enhancement/include \
	-Imultimedia/inc/speech/process/plc/include \
	-Imultimedia/inc/speech/process/common/include \
	-Imultimedia/inc/speech/application/Pcm8kCvsd/include \
	-Iutils/cqueue \
	-Iutils/retention_ram \
	-Iutils/crc32 \
	-Iutils/crc16 \
	-Iutils/heap \
	-Iutils/lockcqueue \
	-Ithirdparty/userapi  \
	-Iservices/ble_profiles/tile  \
	-Ithirdparty/tile/tile_target  \
	-Ithirdparty/tile/tile_common \
	-Ithirdparty/tile/tile_common/tile_assert  \
	-Ithirdparty/tile/tile_common/tile_features  \
	-Ithirdparty/tile/tile_common/tile_gatt_db  \
	-Ithirdparty/tile/tile_common/tile_service  \
	-Ithirdparty/tile/tile_common/tile_storage  \
	-Ithirdparty/tile/tile_common/tile_timer  \
	-Iservices/ibrt_ui/inc \
	-Iservices/ibrt_core/inc \
	-Imultimedia/inc/audio/codec/sbc/inc 
endif	
	
