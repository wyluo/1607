cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

# test/ is host only
obj-y := $(patsubst $(cur_dir)%.c,%.o,$(wildcard $(cur_dir)*.c)) \
         $(patsubst $(cur_dir)%.cpp,%.o,$(wildcard $(cur_dir)*.cpp))

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iplatform/hal \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/crc \
    -Iutils/heap \
    -Iutils/list \
    -Iutils/cqueue \
    -Iutils/hwtimer_list \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/battery \
    -Iapps/factory \
    -Iapps/earbuds/conn \
    -Iservices/audioflinger \
    -Iservices/audio_bt \
    -Iservices/audio_manager/inc \
    -Iservices/norflash_api \
    -Iservices/nv_section/include \
    -Iservices/nv_section/factory_section \
    -Iservices/nv_section/userdata_section \
    -Iservices/ota \
    -Iservices/ota/bes_ota/inc \
    -Iutils/codec_calib
