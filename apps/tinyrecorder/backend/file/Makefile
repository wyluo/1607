obj-y :=
ccflags-y :=

cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y += $(obj_c:.c=.o)

ccflags-y += -Iapps/tinyrecorder \
             -Iapps/tinyrecorder/core \
             -Imultimedia/smf/inc/3th/

ccflags-y += $(tinyrec_config_flags)
