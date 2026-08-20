cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
#app_bap
obj_bap_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_bap/*.c))

ifeq ($(CFG_BAP_BC), 0)
obj_c += $(filter-out $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_bap/app_bap_bc*.c)), $(obj_bap_c))
else
obj_c += $(obj_bap_c)
endif

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_arc/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_acc/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_cap/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_hap/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_atc/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_tmap/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_gmap/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_shp/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_tm/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_vap/*.c))

obj-y := $(obj_c:.c=.o)

ccflags-y += -DBLUETOOTH_BLE_IMPL
subdir-ccflags-y += -DMODULE=SERVICE

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(SMF_DEFINES) \
    -I$(LEA_PLAYER_PATH)/inc/ \
    -Iservices/bt_app \
    -Iutils/cqueue \
    -Iutils/list \
    -Iapps/bt_sync \
    -Iapps/common \
    -Iservices/audio_dump/include \
    -Iutils/hwtimer_list \
    -Iutils/lockcqueue \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/heap \
    -Iapps/key \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iapps/main \
    -Iservices/resources \
    -Iapps/audioplayers \
    -Iapps/audioplayers/a2dp_decoder \
    -Iutils/cfifo/ \
    -Iservices/bridge
