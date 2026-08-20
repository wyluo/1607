cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(PSRAM_1V2_ENABLE),1)
PMU_CFG_FLAGS += -DPSRAM_1V2_ENABLE
endif

ifeq ($(FLASH_1V2_ENABLE),1)
PMU_CFG_FLAGS += -DFLASH_1V2_ENABLE
endif

ifeq ($(PMU_FORCE_FAST_WAKEUP),1)
PMU_CFG_FLAGS += -DPMU_FORCE_FAST_WAKEUP
endif

ifeq ($(POWER_OFF_KEEP_EXT32_CLKOUT),1)
PMU_CFG_FLAGS += -DPOWER_OFF_KEEP_EXT32_CLKOUT
endif

ifeq ($(VSENSOR_SLEEP_OFF),1)
PMU_CFG_FLAGS += -DVSENSOR_SLEEP_OFF
endif

ifeq ($(VUSB_SLEEP_OFF),1)
PMU_CFG_FLAGS += -DVUSB_SLEEP_OFF
endif

ifeq ($(VIO_SLEEP_OFF),1)
PMU_CFG_FLAGS += -DVIO_SLEEP_OFF
endif

CFLAGS_pmu_best1806p.o += $(PMU_CFG_FLAGS)
