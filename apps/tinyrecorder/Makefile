obj-y :=
ccflags-y :=

obj-y += backend/ core/

cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y += $(obj_c:.c=.o)

export tinyrec_config_flags :=

#=========================
# tinyrec log config
#=========================
ifneq ($(TINYREC_LOG_LEVEL),)
tinyrec_config_flags += -DTINYREC_LOG_LEVEL=$(TINYREC_LOG_LEVEL)
endif

#=========================
# tinyrec test config
#=========================
TINYREC_TEST ?= 0
ifeq ($(TINYREC_TEST),1)
obj-y += test/
endif

ccflags-y += $(tinyrec_config_flags)
