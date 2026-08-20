obj-y :=
ccflags-y :=

cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y += $(obj_c:.c=.o)

ifneq ($(TINYREC_HEAP_SIZE),)
ccflags-y += -DTINYREC_HEAP_SIZE=$(TINYREC_HEAP_SIZE)
endif

ifneq ($(TINYREC_THREAD_STACK_SIZE),)
ccflags-y += -DTINYREC_THREAD_STACK_SIZE=$(TINYREC_THREAD_STACK_SIZE)
endif

ifneq ($(TINYREC_OUT_BUF_SIZE),)
ccflags-y += -DTINYREC_OUT_BUF_SIZE=$(TINYREC_OUT_BUF_SIZE)
endif

ifneq ($(TINYREC_RINGBUF_FRAMES),)
ccflags-y += -DTINYREC_RINGBUF_FRAMES=$(TINYREC_RINGBUF_FRAMES)
endif

ccflags-y += -Iapps/tinyrecorder \
             -Iapps/tinyrecorder/backend/device \
             -Iapps/tinyrecorder/backend/encode \
             -Iapps/tinyrecorder/backend/file \
             -Iutils/heap

ccflags-y += $(tinyrec_config_flags)
