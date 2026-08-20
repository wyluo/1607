
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o)
obj-y += bes/

ccflags-y := \
    -Iservices/audio_dump/include \
    -Iutils/heap
