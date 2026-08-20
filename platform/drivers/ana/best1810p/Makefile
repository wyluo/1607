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

ifeq ($(NO_VAON_PULLDOWN),1)
PMU_CFG_FLAGS += -DNO_VAON_PULLDOWN
endif

ifeq ($(NO_VEXT2VSENSOR_PULLDOWN),1)
PMU_CFG_FLAGS += -DNO_VEXT2VSENSOR_PULLDOWN
endif

ifeq ($(POWER_OFF_KEEP_EXT32_CLKOUT),1)
PMU_CFG_FLAGS += -DPOWER_OFF_KEEP_EXT32_CLKOUT
endif

CFLAGS_pmu_best1810p.o += $(PMU_CFG_FLAGS)

CFLAGS_analog_best1810p.o += $(ANA_CFG_FLAGS)

ifeq ($(CAPSENSOR_ENABLE),1)
ccflags-y += -Iplatform/drivers/capsensor/
endif
