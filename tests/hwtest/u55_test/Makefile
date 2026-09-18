cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(U55_REG_TEST),1)
ccflags-y += -DU55_REG_TEST
ifeq ($(U55_MAX_POWER_TEST),1)
ccflags-y += -DU55_MAX_POWER_TEST
endif
else
ccflags-y += -Inn/test/ethosu
endif
