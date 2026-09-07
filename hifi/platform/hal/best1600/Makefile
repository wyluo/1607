cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := hal_cmu_best1600.o \
	hal_iomux_best1600.o hal_ipc_bt2sys_best1600.o \
	hal_ipc_mcu2sys_best1600.o hal_psc_best1600.o \
	hal_maincmu_best1600.o hal_sys2bth_best1600.o \
	hal_rmt_ipc_best1600.o hal_mcu2dsp_best1600.o \
	hal_ipc_notify_api.o hal_sys2btc.o

ifneq ($(MCU2DSP_CHAN_MSG_CNT),)
CFLAGS_hal_mcu2dsp_$(CHIP).o += -DMCU2DSP_CHAN_MSG_CNT=$(MCU2DSP_CHAN_MSG_CNT)
endif

ifneq ($(SYS2BTH_CHAN_MSG_CNT),)
CFLAGS_hal_sys2bth_$(CHIP).o += -DSYS2BTH_CHAN_MSG_CNT=$(SYS2BTH_CHAN_MSG_CNT)
endif

ifneq ($(SYS2SENS_CHAN_MSG_CNT),)
CFLAGS_hal_sys2sens.o += -DSYS2SENS_CHAN_MSG_CNT=$(SYS2SENS_CHAN_MSG_CNT)
endif

ifeq ($(I2S0_VOLTAGE_VMEM),1)
IOMUX_CFG_FLAGS += -DI2S0_VOLTAGE_VMEM
endif

ifeq ($(I2S1_VOLTAGE_VMEM),1)
IOMUX_CFG_FLAGS += -DI2S1_VOLTAGE_VMEM
endif

ifeq ($(DMA_APPLIED_ON_HIFI),1)
CFLAGS_hal_cmu_best1600.o += -DDMA_APPLIED_ON_HIFI
endif

CFLAGS_hal_cmu_$(CHIP).o += $(CMU_CFG_FLAGS)
CFLAGS_hal_senscmu_$(CHIP).o += $(CMU_CFG_FLAGS)
CFLAGS_hal_bthcmu_$(CHIP).o += $(CMU_CFG_FLAGS)
CFLAGS_hal_maincmu_$(CHIP).o += $(CMU_CFG_FLAGS)
