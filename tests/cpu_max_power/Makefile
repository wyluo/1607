cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

cpuobj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)$(CPU)/*.c $(cur_dir)$(CPU)*.S))
ifeq ($(cpuobj-y),)
$(error No CPU max power test source files for $(CPU))
endif

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y += $(cpuobj-y)
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Itests/hwtest -Iutils/hwtimer_list

ifeq ($(FORCE_TEST_FREQ),1)
ccflags-y += -DFORCE_TEST_FREQ
endif

ifeq ($(MAX_POWER_ONLY),1)
ccflags-y += -DMAX_POWER_ONLY
NUMBER_OF_RUNS ?= -1UL
endif

TEST_FREQ_MHZ ?= 26
ccflags-y += -DTEST_FREQ_MHZ=$(TEST_FREQ_MHZ)

TEST_LOOPS ?= 2
ccflags-y += -DTEST_LOOPS=$(TEST_LOOPS)

NUMBER_OF_RUNS ?= 5
ccflags-y += -DNUMBER_OF_RUNS=$(NUMBER_OF_RUNS)
