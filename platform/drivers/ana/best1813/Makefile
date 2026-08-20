cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(BUCK_OSCP_ENABLE),1)
PMU_CFG_FLAGS += -DBUCK_OSCP_ENABLE
endif

ifeq ($(PMU_BUCK2_VREF_SEL_0P3),1)
PMU_CFG_FLAGS += -DPMU_BUCK2_VREF_SEL_0P3
endif

CFLAGS_pmu_best1813.o += $(PMU_CFG_FLAGS)

CFLAGS_analog_best1813.o += $(ANA_CFG_FLAGS)

ifeq ($(CAPSENSOR_ENABLE),1)
ccflags-y += -Iplatform/drivers/capsensor/
endif
