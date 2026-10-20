cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
ifneq ($(UTILS_ESHELL_EN),1)
obj-y := $(filter-out eshell_iperf.c ,$(obj-y))
endif

obj-y := $(obj-y:.c=.o)

ccflags-y += -DWIFI_IPERF_SUPPORT

ifneq ($(IPERF_PRIORITY), )
subdir-ccflags-y += -DIPERF_TASK_PRI=osPriority$(IPERF_PRIORITY)
else
subdir-ccflags-y += -DIPERF_TASK_PRI=osPriorityHigh
endif
