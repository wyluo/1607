cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(filter-out hal_mcu2cp.c, $(obj-y))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

obj-y += dsp/
obj-y += $(CHIP)/

# CMU settings
export CMU_CFG_FLAGS :=

PSRAM_CFG_FLAGS :=

#ccflags-y += -Iplatform/hal/$(CHIP)/ -Iplatform/hal/dsp/
ccflags-y += -Iplatform/hal/dsp
subdir-asflags-y += -Iplatform/main
#subdir-ccflags-y += -Iplatform/drivers/ana

ifeq ($(OSC_26M_X4_AUD2BB),1)
subdir-ccflags-y += -DOSC_26M_X4_AUD2BB
endif

ifneq ($(PERIPH_PLL_FREQ),)
ccflags-y += -DPERIPH_PLL_FREQ=$(PERIPH_PLL_FREQ)
endif

ifeq ($(NO_CMU_INIT),1)
CMU_CFG_FLAGS += -DNO_CMU_INIT
ifeq ($(RAM_RET_MASK_INIT),1)
CMU_CFG_FLAGS += -DRAM_RET_MASK_INIT
endif
CFLAGS_hal_sysfreq.o += -DNO_CMU_INIT
CFLAGS_hal_timer.o += -DNO_CMU_INIT
endif

ifeq ($(CHIP_HAS_PSC),1)
CFLAGS_hal_cmu_common.o += -DCHIP_HAS_PSC
endif
ifeq ($(JTAG_ENABLE),1)
CFLAGS_hal_cmu_common.o += -DJTAG_ENABLE
endif
ifneq ($(CLOCK_OUT_ID),)
CFLAGS_hal_cmu_common.o += -DCLOCK_OUT_ID=$(CLOCK_OUT_ID)
endif

ifeq ($(NO_LPU_26M),1)
CFLAGS_hal_cmu_common.o += -DNO_LPU_26M
endif

ifeq ($(MCU_HIGH_PERFORMANCE_MODE),1)
CFLAGS_hal_cmu_common.o += -DMCU_HIGH_PERFORMANCE_MODE
endif

ifeq ($(ULTRA_LOW_POWER),1)
CFLAGS_hal_cmu_common.o += -DULTRA_LOW_POWER
CFLAGS_hal_sysfreq.o += -DULTRA_LOW_POWER
endif

ifeq ($(DMA_DEBUG),1)
CFLAGS_hal_dma.o += -DDMA_DEBUG
endif

ifneq ($(CHIP_DMA_CFG_IDX),)
CFLAGS_hal_dma.o += -DCHIP_DMA_CFG_IDX=$(CHIP_DMA_CFG_IDX)
endif

CHIP_GPIO_VER ?= 1
CFLAGS_hal_gpio_v1.o += -DCHIP_GPIO_VER=$(CHIP_GPIO_VER)
CFLAGS_hal_gpio_v2.o += -DCHIP_GPIO_VER=$(CHIP_GPIO_VER)
ifeq ($(PSC_GPIO_IRQ_CTRL),1)
CFLAGS_hal_gpio_v2.o += -DPSC_GPIO_IRQ_CTRL
endif
ifeq ($(GPIO_FIRST_EDGE_IRQ_WORKAROUND),1)
CFLAGS_hal_gpio_v2.o += -DGPIO_FIRST_EDGE_IRQ_WORKAROUND
endif
ifeq ($(GPIO_BOTH_EDGE_IRQ),1)
CFLAGS_hal_gpio_v2.o += -DGPIO_BOTH_EDGE_IRQ
endif

ifeq ($(I2S_MCLK_FROM_SPDIF),1)
CFLAGS_hal_i2s.o += -DI2S_MCLK_FROM_SPDIF
ifneq ($(I2S_MCLK_DIV),)
CFLAGS_hal_i2s.o += -DI2S_MCLK_DIV=$(I2S_MCLK_DIV)
endif
endif
ifeq ($(I2S_MCLK_FROM_I2S),1)
CFLAGS_hal_i2s.o += -DI2S_MCLK_FROM_I2S
endif
ifeq ($(I2S_MCLK_PIN),1)
CFLAGS_hal_i2s.o += -DI2S_MCLK_PIN
endif
ifeq ($(I2S_RESAMPLE),1)
CFLAGS_hal_i2s.o += -DI2S_RESAMPLE
endif
ifeq ($(I2S_MCLK_IN),1)
CFLAGS_hal_i2s.o += -DI2S_MCLK_IN
endif
ifeq ($(WIFITSF_TRIGGER),1)
CFLAGS_hal_i2s.o += -DWIFITSF_TRIGGER
endif

ifneq ($(SPDIF_CLK_STRICT_WORKAROUND),)
CFLAGS_hal_spdif.o += -DSPDIF_CLK_STRICT_WORKAROUND
endif

CFLAGS_hal_key.o += -Iutils/hwtimer_list

ifeq ($(PMU_GPIO_KEY),1)
CFLAGS_hal_key.o += -DPMU_GPIO_KEY
endif
ifeq ($(NO_PWRKEY),1)
CFLAGS_hal_key.o += -DNO_PWRKEY
endif
ifeq ($(NO_GPIOKEY),1)
CFLAGS_hal_key.o += -DNO_GPIOKEY
endif
ifeq ($(NO_ADCKEY),1)
CFLAGS_hal_key.o += -DNO_ADCKEY
endif
ifeq ($(NO_GROUPKEY),1)
CFLAGS_hal_key.o += -DNO_GROUPKEY
endif
ifeq ($(KEY_DEBUG),1)
CFLAGS_hal_key.o += -DKEY_DEBUG
endif

ifeq ($(CHIP_HAS_EXT_PMU),1)
CFLAGS_hal_key.o += -DCHIP_HAS_EXT_PMU
endif

ifneq ($(MCU2CP_CHAN_MSG_CNT),)
MCU2CP_FLAGS += -DMCU2CP_CHAN_MSG_CNT=$(MCU2CP_CHAN_MSG_CNT)
CFLAGS_hal_mcu2cp_subsys.o += $(MCU2CP_FLAGS)
endif

ifeq ($(CP_IN_SAME_EE),1)
obj-y += hal_mcu2cp_mcu.o hal_mcu2cp_cp.o

$(obj)/hal_mcu2cp_mcu.o $(obj)/hal_mcu2cp_cp.o: $(src)/hal_mcu2cp.c FORCE
	$(call if_changed_rule,cc_o_c)

CFLAGS_hal_mcu2cp_mcu.o += -DMCU_API $(MCU2CP_FLAGS)
CFLAGS_hal_mcu2cp_cp.o += -DCP_API $(MCU2CP_FLAGS)
endif

ifneq ($(MCU2SENS_CHAN_MSG_CNT),)
CFLAGS_hal_mcu2sens.o += -DMCU2SENS_CHAN_MSG_CNT=$(MCU2SENS_CHAN_MSG_CNT)
endif

CFLAGS_hal_norflash.o += -Iplatform/drivers/norflash -Iutils/boot_struct

ifneq ($(FLASH_SRC_FREQ_MHZ),)
CFLAGS_hal_norflash.o += -DFLASH_SRC_FREQ_MHZ=$(FLASH_SRC_FREQ_MHZ)
endif
ifneq ($(FLASH_SPEED_MHZ),)
CFLAGS_hal_norflash.o += -DFLASH_SPEED_MHZ=$(FLASH_SPEED_MHZ)
endif
ifeq ($(FLASH_ULTRA_LOW_SPEED),1)
CFLAGS_hal_norflash.o += -DFLASH_ULTRA_LOW_SPEED
endif
ifeq ($(FLASH_LOW_SPEED),1)
CFLAGS_hal_norflash.o += -DFLASH_LOW_SPEED
endif
ifeq ($(FLASH_HIGH_SPEED),1)
CFLAGS_hal_norflash.o += -DFLASH_HIGH_SPEED
endif
ifeq ($(FLASH_CLK_DIV_1),1)
CFLAGS_hal_norflash.o += -DFLASH_CLK_DIV_1
endif
ifeq ($(FLASH_DEEP_SLEEP),1)
CFLAGS_hal_norflash.o += -DFLASH_DEEP_SLEEP
endif
ifeq ($(FLASH_UNIQUE_ID),1)
CFLAGS_hal_norflash.o += -DFLASH_UNIQUE_ID
CFLAGS_hal_norflash_se.o += -DFLASH_UNIQUE_ID
CFLAGS_hal_spi_norflash.o += -DFLASH_UNIQUE_ID
endif
ifeq ($(FLASH_LARGE_BLOCK),1)
CFLAGS_hal_norflash.o += -DFLASH_LARGE_BLOCK
endif
ifeq ($(FLASH_DUAL_CHIP_INIT_ON),1)
CFLAGS_hal_norflash.o += -DFLASH_DUAL_CHIP_INIT_ON
endif
ifeq ($(FLASH_SUSPEND),1)
CFLAGS_hal_norflash.o += -DFLASH_SUSPEND
endif
ifeq ($(FLASH_CALIB_MAGIC_WORD),1)
CFLAGS_hal_norflash.o += -DFLASH_CALIB_MAGIC_WORD
ifeq ($(FLASH_INIT_CALIB_MAGIC_WORD),1)
CFLAGS_hal_norflash.o += -DFLASH_INIT_CALIB_MAGIC_WORD
endif
endif
ifeq ($(FLASH_CALIB_SEQ_PATTERN),1)
CFLAGS_hal_norflash.o += -DFLASH_CALIB_SEQ_PATTERN
ifeq ($(FLASH_INIT_CALIB_SEQ_PATTERN),1)
CFLAGS_hal_norflash.o += -DFLASH_INIT_CALIB_SEQ_PATTERN
endif
endif
ifeq ($(FLASH_RX_CLOCK_DELAY),1)
CFLAGS_hal_norflash.o += -DFLASH_RX_CLOCK_DELAY
endif
ifeq ($(FLASH_DTR),1)
CFLAGS_hal_norflash.o += -DFLASH_DTR
endif
ifeq ($(FLASH_SECURITY_REGISTER),1)
CFLAGS_hal_norflash.o += -DFLASH_SECURITY_REGISTER
CFLAGS_hal_norflash_se.o += -DFLASH_SECURITY_REGISTER
ifeq ($(FLASH_SEC_REG_DUAL_CHIP),1)
CFLAGS_hal_norflash.o += -DFLASH_SEC_REG_DUAL_CHIP
CFLAGS_hal_norflash_se.o += -DFLASH_SEC_REG_DUAL_CHIP
endif
endif
ifeq ($(FLASH_SEC_REG_FIFO_READ),1)
CFLAGS_hal_norflash.o += -DFLASH_SEC_REG_FIFO_READ
endif
ifeq ($(FLASH_SEC_REG_PP_1024),1)
CFLAGS_hal_norflash.o += -DFLASH_SEC_REG_PP_1024
endif
ifeq ($(OTA_PROGRAMMER),1)
CFLAGS_hal_norflash.o += -DOTA_PROGRAMMER
endif
ifeq ($(FLASH_PROTECTION),1)
CFLAGS_hal_norflash.o += -DFLASH_PROTECTION
endif
ifeq ($(FLASH_LOCK_MEM_READ),1)
CFLAGS_hal_norflash.o += -DFLASH_LOCK_MEM_READ
endif
ifeq ($(FLASH_REMAP_CHECK_FLASH_SIZE),1)
CFLAGS_hal_norflash.o += -DFLASH_REMAP_CHECK_FLASH_SIZE
endif
ifeq ($(PUYA_FLASH_ERASE_PAGE_ENABLE),1)
CFLAGS_hal_norflash.o += -DPUYA_FLASH_ERASE_PAGE_ENABLE
endif
ifeq ($(FLASH_PAGE_MPM_ENABLE),1)
CFLAGS_hal_norflash.o += -DFLASH_PAGE_MPM_ENABLE
CFLAGS_hal_spi_norflash.o += -DFLASH_PAGE_MPM_ENABLE
endif
ifeq ($(FLASH_CALIB_DEBUG),1)
CFLAGS_hal_norflash.o += -DFLASH_CALIB_DEBUG
endif
ifneq ($(FLASH_SELECT_SPI_MODE),)
CFLAGS_hal_norflash.o += -DFLASH_SELECT_SPI_MODE=$(FLASH_SELECT_SPI_MODE)
endif
ifeq ($(FLASH_DEC_INIT_ON),1)
CFLAGS_hal_norflash.o += -DFLASH_DEC_INIT_ON
endif
ifeq ($(FLASH_DEC_ENABLE),1)
CFLAGS_hal_norflash.o += -DFLASH_DEC_ENABLE
CFLAGS_hal_norflash_se.o += -DFLASH_DEC_ENABLE
endif
ifneq ($(FLASH_DEC_OFFSET),)
CFLAGS_hal_norflash.o += -DFLASH_DEC_OFFSET=$(FLASH_DEC_OFFSET)
endif
ifneq ($(FLASH_DEC_SIZE),)
CFLAGS_hal_norflash.o += -DFLASH_DEC_SIZE=$(FLASH_DEC_SIZE)
endif
ifeq ($(FLASH_DEC_ENABLE),1)
ifeq ($(FLASH_DEC_OFFSET),)
$(error FLASH_DEC_OFFSET should be set along with FLASH_DEC_ENABLE)
endif
ifeq ($(FLASH_DEC_SIZE),)
$(error FLASH_DEC_SIZE should be set along with FLASH_DEC_ENABLE)
endif
endif
ifeq ($(FLASH_CRYPTO_ENABLE),1)
CFLAGS_hal_norflash.o += -DFLASH_CRYPTO_ENABLE
CFLAGS_hal_norflash_se.o += -DFLASH_CRYPTO_ENABLE
ifeq ($(FLASH_CRYPTO_INIT_ON),1)
CFLAGS_hal_norflash.o += -DFLASH_CRYPTO_INIT_ON
endif
ifneq ($(FLASH_CRYPTO_SECTOR_SIZE),)
CFLAGS_hal_norflash.o += -DFLASH_CRYPTO_SECTOR_SIZE=$(FLASH_CRYPTO_SECTOR_SIZE)
endif
ifneq ($(FLASH_CRYPTO_ADDR0),)
CFLAGS_hal_norflash.o += -DFLASH_CRYPTO_ADDR0=$(FLASH_CRYPTO_ADDR0)
endif
ifneq ($(FLASH_CRYPTO_SIZE0),)
CFLAGS_hal_norflash.o += -DFLASH_CRYPTO_SIZE0=$(FLASH_CRYPTO_SIZE0)
endif
endif # FLASH_CRYPTO_ENABLE

FLASH_CFG_FLAGS += -DCHIP_FLASH_CTRL_VER=$(CHIP_FLASH_CTRL_VER)

CFLAGS_hal_nandflash.o += $(FLASH_CFG_FLAGS)
CFLAGS_hal_norflash.o += $(FLASH_CFG_FLAGS)
CFLAGS_hal_norflaship_v1.o += -Itests/programmer/inc $(FLASH_CFG_FLAGS)
CFLAGS_hal_norflaship_v2.o += -Itests/programmer/inc $(FLASH_CFG_FLAGS)

ifeq ($(PHYIF_ALWAYS_SET_CS),1)
CFLAGS_hal_phyif.o += -DPHYIF_ALWAYS_SET_CS
endif

ifeq ($(PWM_TRY_SLOW_CLOCK),1)
CFLAGS_hal_pwm.o += -DPWM_TRY_SLOW_CLOCK
endif

ifeq ($(CHIP_HAS_APSRAM),1)
APSRAM_CFG_FLAGS += -DCHIP_HAS_APSRAM

ifeq ($(APSRAM_ENABLE),1)
APSRAM_CFG_FLAGS += -DCHIP_APSRAM_CTRL_VER=$(CHIP_APSRAM_CTRL_VER)
APSRAM_CFG_FLAGS += -DPSRAM_SPEED=$(PSRAM_SPEED)
ifeq ($(APSRAM_DEBUG),1)
APSRAM_CFG_FLAGS += -DAPSRAM_DEBUG
endif
endif # APSRAM_ENABLE

CFLAGS_hal_apsram_v1.o += $(APSRAM_CFG_FLAGS)
endif # CHIP_HAS_APSRAM

ifeq ($(CHIP_HAS_PSRAM),1)
PSRAM_CFG_FLAGS += -DCHIP_HAS_PSRAM

ifeq ($(PSRAM_ENABLE),1)
KBUILD_CPPFLAGS += -DPSRAM_ENABLE
CHIP_PSRAM_PHY_VER ?= 0
PSRAM_CFG_FLAGS += -DCHIP_PSRAM_CTRL_VER=$(CHIP_PSRAM_CTRL_VER)
PSRAM_CFG_FLAGS += -DCHIP_PSRAM_PHY_VER=$(CHIP_PSRAM_PHY_VER)

ifeq ($(CHIP_PSRAM_CTRL_VER),6)
PSRAM_CFG_FLAGS += -Iplatform/drivers/psram/psram_best1700/inc
else ifeq ($(filter 1 2 3 4 5 7 8,$(CHIP_PSRAM_CTRL_VER)),)
PSRAM_CFG_FLAGS += -Iplatform/drivers/psram/psram/inc
endif

PSRAM_CFG_FLAGS += -DPSRAM_SPEED=$(PSRAM_SPEED)

ifneq ($(PSRAM_CFG_SPEED),)
PSRAM_CFG_FLAGS += -DPSRAM_CFG_SPEED=$(PSRAM_CFG_SPEED)
endif
ifneq ($(PSRAM_PAGE_SIZE),)
PSRAM_CFG_FLAGS += -DPSRAM_PAGE_SIZE=$(PSRAM_PAGE_SIZE)
endif
ifeq ($(PSRAM_LOW_SPEED),1)
PSRAM_CFG_FLAGS += -DPSRAM_LOW_SPEED
endif
ifeq ($(PSRAM_DUAL_8BIT),1)
CFLAGS_hal_psram_v2.o += -DPSRAM_DUAL_8BIT
endif
ifeq ($(CHIP_PSRAM_SQPI_MODE),1)
PSRAM_CFG_FLAGS += -DCHIP_PSRAM_SQPI_MODE
endif
ifeq ($(PSRAM_XCCELA_MODE),1)
PSRAM_CFG_FLAGS += -DPSRAM_XCCELA_MODE
endif
ifeq ($(PSRAM_HYPERBUS_MODE),1)
PSRAM_CFG_FLAGS += -DPSRAM_HYPERBUS_MODE
endif
ifeq ($(PSRAM_APS3208K),1)
PSRAM_CFG_FLAGS += -DPSRAM_APS3208K
endif
ifeq ($(PSRAM_DEBUG),1)
PSRAM_CFG_FLAGS += -DPSRAM_DEBUG
endif
ifeq ($(PSRAM_WINDOW_TEST),1)
PSRAM_CFG_FLAGS += -DPSRAM_WINDOW_TEST
endif
ifeq ($(PSRAM_CALIB_ON_1D),1)
PSRAM_CFG_FLAGS += -DPSRAM_CALIB_ON_1D
endif
ifeq ($(PSRAM_DUAL_8BIT),1)
PSRAM_CFG_FLAGS += -DPSRAM_DUAL_8BIT
endif
ifeq ($(PSRAM_X16_MODE),1)
PSRAM_CFG_FLAGS += -DPSRAM_X16_MODE
endif
ifeq ($(PSRAM_X8_MODE),1)
PSRAM_CFG_FLAGS += -DPSRAM_X8_MODE
endif
ifeq ($(PSRAMPHY_DUAL_8BIT),1)
PSRAM_CFG_FLAGS += -DPSRAMPHY_DUAL_8BIT
endif
ifeq ($(PSRAM_1V2_ENABLE),1)
PSRAM_CFG_FLAGS += -DPSRAM_1V2_ENABLE
endif
ifeq ($(PSRAM_POLLING),1)
PSRAM_CFG_FLAGS += -DPSRAM_POLLING
endif
endif # PSRAM_ENABLE

CFLAGS_hal_cache.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_intersys.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_overlay.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psram_v1.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psram_v2.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psram_v4.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psram_v6.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psram_v10.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psram_v11.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psram_common.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psramphy_v6.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psramphy_v10.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psramphy_v11.o += $(PSRAM_CFG_FLAGS)
CFLAGS_hal_psramphy_v12.o += $(PSRAM_CFG_FLAGS)
endif # CHIP_HAS_PSRAM

ifneq ($(RMT_IPC_DEBUG),)
CFLAGS_hal_rmt_ipc_common.o += -DRMT_IPC_DEBUG=$(RMT_IPC_DEBUG)
endif

ifeq ($(NO_SLEEP),1)
CFLAGS_hal_sleep.o += -DNO_SLEEP
endif
ifeq ($(NO_LIGHT_SLEEP),1)
CFLAGS_hal_sleep.o += -DNO_LIGHT_SLEEP
endif
ifeq ($(call value_zero,$(SLEEP_MIN_SYS_FREQ_MHZ)),n)
CFLAGS_hal_sleep.o += -DSLEEP_MIN_SYS_FREQ_MHZ=$(SLEEP_MIN_SYS_FREQ_MHZ)
CMU_CFG_FLAGS += -DSLEEP_MIN_SYS_FREQ_MHZ=$(SLEEP_MIN_SYS_FREQ_MHZ)
endif

DEEP_SLEEP_NO_SYSFREQ_CHECK ?= 1
ifeq ($(DEEP_SLEEP_NO_SYSFREQ_CHECK),1)
CFLAGS_hal_sleep.o += -DDEEP_SLEEP_NO_SYSFREQ_CHECK
endif

SLEEP_STATS_TRACE ?= 1
ifeq ($(SLEEP_STATS_TRACE),1)
CFLAGS_hal_sleep.o += -DSLEEP_STATS_TRACE
endif
ifeq ($(DEBUG_SLEEP_USER),1)
CFLAGS_hal_sleep.o += -DDEBUG_SLEEP_USER
endif
ifeq ($(WAKEUP_SRC_STATS),1)
CFLAGS_hal_sleep.o += -DWAKEUP_SRC_STATS
endif
ifeq ($(CACHE_STATS),1)
CFLAGS_hal_sleep.o += -DCACHE_STATS
endif
ifeq ($(SYSFREQ_STATS),1)
CFLAGS_hal_sleep.o += -DSYSFREQ_STATS
CFLAGS_hal_sysfreq.o += -DSYSFREQ_STATS
endif

ifeq ($(FAST_TIMER_COMPENSATE),1)
CFLAGS_hal_sleep.o += -DFAST_TIMER_COMPENSATE
CFLAGS_hal_timer.o += -DFAST_TIMER_COMPENSATE
endif

ifeq ($(CALIB_SLOW_TIMER),1)
subdir-ccflags-y += -DCALIB_SLOW_TIMER
endif

ifeq ($(CPU_PD_SUBSYS_PU),1)
CFLAGS_hal_sleep.o += -DCPU_PD_SUBSYS_PU
endif

ifeq ($(PARTIAL_WAKEUP),1)
CFLAGS_hal_sleep.o += -DPARTIAL_WAKEUP
endif

ifeq ($(DSP_DEEP_SLEEP),1)
CFLAGS_hal_sleep.o += -DDSP_DEEP_SLEEP
endif

ifneq ($(PM_NOTIF_HDLR_CNT),)
CFLAGS_hal_sleep.o += -DPM_NOTIF_HDLR_CNT=$(PM_NOTIF_HDLR_CNT)
endif

ifeq ($(POWER_DOWN_VIA_DEEP_SLEEP),1)
AFLAGS_hal_sleep_core_pd.o += -DPOWER_DOWN_VIA_DEEP_SLEEP
endif
ifeq ($(CPU_PC_DUMP),1)
AFLAGS_hal_sleep_core_pd.o += -DCPU_PC_DUMP
endif

ifneq ($(SPDIF_CLK_STRICT_WORKAROUND),)
CFLAGS_hal_spdif.o += -DSPDIF_CLK_STRICT_WORKAROUND
endif

CFLAGS_hal_spi.o += -DCHIP_SPI_VER=$(CHIP_SPI_VER)

ifeq ($(SPI_ROM_ONLY),1)
CFLAGS_hal_spi.o += -DSPI_ROM_ONLY
endif
ifeq ($(SPI_SLAVE_ENABLE),1)
CFLAGS_hal_spi.o += -DSPI_SLAVE_ENABLE
endif

ifeq ($(ULTRA_LOW_POWER),1)
CFLAGS_hal_sysfreq.o += -DULTRA_LOW_POWER
endif

ifneq ($(HAL_CMU_FREQ_MAX),)
CFLAGS_hal_sysfreq.o += -DHAL_CMU_FREQ_MAX=$(HAL_CMU_FREQ_MAX)
endif
ifneq ($(HAL_CMU_FREQ_FIXED),)
CFLAGS_hal_sysfreq.o += -DHAL_CMU_FREQ_FIXED=$(HAL_CMU_FREQ_FIXED)
endif
ifeq ($(SUBSYS_RMT_SYSFREQ_REQ),1)
CFLAGS_hal_sysfreq.o += -DSUBSYS_RMT_SYSFREQ_REQ
endif

ifeq ($(TIMER_USE_FPU),1)
CFLAGS_hal_timer.o += -DTIMER_USE_FPU
endif
ifeq ($(LOW_SYS_FREQ),1)
CFLAGS_hal_timer.o += -DLOW_SYS_FREQ
ifeq ($(LOW_SYS_FREQ_6P5M),1)
CFLAGS_hal_timer.o += -DLOW_SYS_FREQ_6P5M
endif
endif
ifeq ($(OSTICK_USE_FAST_TIMER),1)
CFLAGS_hal_timer.o += -DOSTICK_USE_FAST_TIMER
endif

ifeq ($(TRACE_CPU_IDLE_OUTPUT),1)
CFLAGS_hal_trace.o += -DTRACE_CPU_IDLE_OUTPUT
endif
ifeq ($(TRACE_CPU_IMM_OUTPUT),1)
CFLAGS_hal_trace.o += -DTRACE_CPU_IMM_OUTPUT
endif
ifeq ($(TRACE_ON_USB),1)
CFLAGS_hal_trace.o += -DTRACE_ON_USB -Iplatform/drivers/usb/usb_dev/inc
endif
ifneq ($(TRACE_MODULE_LEVEL),)
CFLAGS_hal_trace.o += -DTRACE_MODULE_LEVEL=$(TRACE_MODULE_LEVEL)
endif

ifneq ($(TRACE_BAUD_RATE),)
CFLAGS_hal_trace.o += -DTRACE_BAUD_RATE=$(TRACE_BAUD_RATE)
CFLAGS_hal_uart.o += -DTRACE_BAUD_RATE=$(TRACE_BAUD_RATE)
endif
ifneq ($(TRACE_PRINTF_LEN),)
CFLAGS_hal_trace.o += -DTRACE_PRINTF_LEN=$(TRACE_PRINTF_LEN)
CFLAGS_hal_uart.o += -DTRACE_PRINTF_LEN=$(TRACE_PRINTF_LEN)
endif
ifneq ($(TRACE_DUMP_LEN),)
CFLAGS_hal_trace.o += -DTRACE_DUMP_LEN=$(TRACE_DUMP_LEN)
endif
ifneq ($(TRACE_BUF_SIZE),)
CFLAGS_hal_trace.o += -DTRACE_BUF_SIZE=$(TRACE_BUF_SIZE)
endif
ifneq ($(TRACE_STACK_DUMP_PREV_WORD),)
CFLAGS_hal_trace.o += -DTRACE_STACK_DUMP_PREV_WORD=$(TRACE_STACK_DUMP_PREV_WORD)
endif
ifneq ($(TRACE_STACK_DUMP_WORD),)
CFLAGS_hal_trace.o += -DTRACE_STACK_DUMP_WORD=$(TRACE_STACK_DUMP_WORD)
endif
ifneq ($(TRACE_BACKTRACE_NUM),)
CFLAGS_hal_trace.o += -DTRACE_BACKTRACE_NUM=$(TRACE_BACKTRACE_NUM)
endif
ifneq ($(TRACE_BACKTRACE_SEARCH_WORD),)
CFLAGS_hal_trace.o += -DTRACE_BACKTRACE_SEARCH_WORD=$(TRACE_BACKTRACE_SEARCH_WORD)
endif
ifeq ($(SHOW_TIME_AT_TRACE_OPEN),1)
CFLAGS_hal_trace.o += -DSHOW_TIME_AT_TRACE_OPEN
endif
ifeq ($(TRACE_TO_APP),1)
CFLAGS_hal_trace.o += -DTRACE_TO_APP
ifeq ($(TRACE_TO_APP_INIT_ON),1)
CFLAGS_hal_trace.o += -DTRACE_TO_APP_INIT_ON
endif
endif
ifeq ($(FAULT_DUMP),1)
CFLAGS_hal_trace.o += -DFAULT_DUMP
endif
ifeq ($(CRASH_REBOOT),1)
CFLAGS_hal_trace.o += -DCRASH_REBOOT
endif
ifeq ($(FORCE_TRACE_UART1),1)
CFLAGS_hal_trace.o += -DFORCE_TRACE_UART1
endif
ifeq ($(NO_TRACE_TIME_STAMP),1)
CFLAGS_hal_trace.o += -DNO_TRACE_TIME_STAMP
endif
ifeq ($(TRACE_ACCURATE_TIME),1)
CFLAGS_hal_trace.o += -DTRACE_ACCURATE_TIME
endif
ifneq ($(TRACE_CUST_GET_CUR_TIME),)
CFLAGS_hal_trace.o += -DTRACE_CUST_GET_CUR_TIME=$(TRACE_CUST_GET_CUR_TIME)
endif
ifeq ($(TRACE_GLOBAL_TAG),1)
CFLAGS_hal_trace.o += -DTRACE_GLOBAL_TAG
ifneq ($(TRACE_MAX_TAG_CB),)
CFLAGS_hal_trace.o += -DTRACE_MAX_TAG_CB=$(TRACE_MAX_TAG_CB)
endif
endif
ifeq ($(CORE_DUMP),1)
CFLAGS_hal_trace.o += -Iutils/crash_catcher/include -DCORE_DUMP
endif
ifeq ($(TRACE_CRLF),1)
CFLAGS_hal_trace.o += -DTRACE_CRLF
CFLAGS_hal_uart.o += -DTRACE_CRLF
endif
ifeq ($(DUMP_SECURE_STACK),1)
CFLAGS_hal_trace.o += -DDUMP_SECURE_STACK
endif
ifeq ($(NO_MPU_DEFAULT_MAP),1)
CFLAGS_hal_trace.o += -DNO_MPU_DEFAULT_MAP
endif
ifeq ($(CPU_PC_DUMP),1)
CFLAGS_hal_trace.o += -DCPU_PC_DUMP
ifeq ($(CP_CPU_PC_DUMP),1)
CFLAGS_hal_trace.o += -DCP_CPU_PC_DUMP
endif
endif
ifeq ($(REPO_USED),1)
CFLAGS_hal_trace.o += -DREPO_USED
ifeq ($(TRACE_REPO_REVISION),1)
CFLAGS_hal_trace.o += -DTRACE_REPO_REVISION
endif
endif

ifeq ($(DYN_LIB_LOADER_ENABLE),1)
CFLAGS_hal_trace.o += -I$(DYN_LIB_LOADER_PATH)
CFLAGS_hal_trace.o += -DDYN_LIB_LOADER_ENABLE
endif

AFLAGS_hal_trace_assert_dump.o += -mno-text-section-literals

ifneq ($(DEBUG_PORT),)
CFLAGS_hal_uart.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif
ifneq ($(NO_UART_DMA),)
CFLAGS_hal_uart.o += -DNO_UART_DMA
endif
ifneq ($(UART_PRINTF_ID),)
CFLAGS_hal_uart.o += -DUART_PRINTF_ID=$(UART_PRINTF_ID)
endif

ifeq ($(ANA_26M_X4_ENABLE),1)
CMU_CFG_FLAGS += -DANA_26M_X4_ENABLE
endif

ifeq ($(DIG_OSC_X2_ENABLE),1)
CMU_CFG_FLAGS += -DDIG_OSC_X2_ENABLE
endif

ifeq ($(DIG_OSC_X4_ENABLE),1)
CMU_CFG_FLAGS += -DDIG_OSC_X4_ENABLE
endif

ifeq ($(LOW_SYS_FREQ),1)
CMU_CFG_FLAGS += -DLOW_SYS_FREQ
ifeq ($(LOW_SYS_FREQ_6P5M),1)
CMU_CFG_FLAGS += -DLOW_SYS_FREQ_6P5M
endif
ifeq ($(LOW_SYS_FREQ_3P25M),1)
CMU_CFG_FLAGS += -DLOW_SYS_FREQ_3P25M
endif
endif

ifneq ($(CHIP_DMA_CFG_IDX),)
CMU_CFG_FLAGS += -DCHIP_DMA_CFG_IDX=$(CHIP_DMA_CFG_IDX)
endif

CFLAGS_hal_cmu_common.o += $(CMU_CFG_FLAGS)
