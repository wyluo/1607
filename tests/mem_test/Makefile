cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)skeleton/*.c $(cur_dir)skeleton/*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)cases/*.c $(cur_dir)cases/*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)port/*.c $(cur_dir)port/*.S))

ifneq ($(PROGRAMMER),1)
obj-y += ../../platform/main/startup_main.S
endif

obj-y += ../../platform/drivers/norflash/ \
	../../platform/drivers/ana/ \
	../../utils/hwtimer_list/ \
	../../utils/heap/ \
	../../utils/crc/ \

ifeq ($(CHIP_HAS_PSRAM),1)
obj-y += ../../platform/drivers/psram/
endif

ifeq ($(CHIP_HAS_DDR),1)
obj-y += ../../platform/drivers/ddr/
endif

ccflags-y += -Iutils/boot_struct \
	-Iutils/hwtimer_list \
	-Iutils/heap \
	-Iutils/crc \
	-Iplatform/drivers/norflash \
	-Iplatform/drivers/ana \
	-Itests/mem_test/inc \
	-Itests/mem_test/skeleton \
	-Itests/mem_test/cases \


AUDIO_SERVICES_SRCS ?= 0

ifeq ($(AUDIO_OUTPUT_DC_PROD_TEST),1)
AUDIO_SERVICES_SRCS := 1
ccflags-y += -DAUDIO_OUTPUT_DC_PROD_TEST -Iutils/codec_calib
ifneq ($(DC_TST_VCORE_DCDC_VOLT_MV),)
ccflags-y += -DDC_TST_VCORE_DCDC_VOLT_MV=$(subst V,,$(DC_TST_VCORE_DCDC_VOLT_MV))
endif
ifneq ($(DC_TST_VCORE_LOGIC_VOLT_MV),)
ccflags-y += -DDC_TST_VCORE_LOGIC_VOLT_MV=$(subst V,,$(DC_TST_VCORE_LOGIC_VOLT_MV))
endif
ifneq ($(DC_TST_VCORE_LDO_VOLT_MV),)
ccflags-y += -DDC_TST_VCORE_LDO_VOLT_MV=$(subst V,,$(DC_TST_VCORE_LDO_VOLT_MV))
endif
ifeq ($(AUD_DMA_CLK_GATE_TEST),1)
ccflags-y += -DAUD_DMA_CLK_GATE_TEST
endif
endif

ifeq ($(AUDIO_OUTPUT_DC_AUTO_CALIB),1)
AUDIO_SERVICES_SRCS := 1
obj-y += ../../utils/codec_calib/
ccflags-y += -Iutils/codec_calib
endif

ifeq ($(MTEST_AUD_TEST),1)
AUDIO_SERVICES_SRCS := 1
obj-y += \
	../../services/nv_section/ \
	../../services/audio_process/ \
	../../platform/drivers/codec_dsp/ \
	../../multimedia/ \
	../../multimedia/algorithms/ \

ccflags-y += -DMTEST_AUD_TEST \
	-Itests/anc_usb \
	-Iutils/codec_calib \
	-Iutils/hexdump \
	-Iplatform/drivers/usb/usb_dev/inc  \
	-Iplatform/drivers/ana \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	$(CODEC_DSP_INCLUDES) \
	-Iservices/audio_dump/include \
	-Iservices/audio_process \
	-Iservices/nv_section/aud_section \
	-Iservices/nv_section/include   \

ifeq ($(CLOCK_BBPLL_CALIB),1)
#obj-y += ../../platform/drivers/bt/
ccflags-y += -DCLOCK_TEST -DCLOCK_BBPLL_CALIB -Itests/hwtest \
			 -Iplatform/drivers/bt \
			 -Iplatform/hal/best1501
endif

ifeq ($(MTEST_AUD_I2S_ITF),1)
obj-y += ../../tests/codec_vad/i2s_audio/
ccflags-y += -DMTEST_AUD_I2S_ITF -Itests/codec_vad/i2s_audio
ifeq ($(MTEST_I2S_AUD_CALL_STREAM),1)
ccflags-y += -DMTEST_I2S_AUD_CALL_STREAM
endif
endif #MTEST_AUD_I2S_ITF

ifeq ($(MTEST_AUD_ADDA_TOOL),1)
obj-y += ../../tests/codec_vad/i2s_audio/
ccflags-y += -DMTEST_AUD_ADDA_TOOL -Itests/codec_vad/i2s_audio
ccflags-y += $(CMSIS_DSP_INCLUDE)
ifeq ($(ADDA_TOOL_PLAY_ADC_DATA),1)
ccflags-y +=-DADDA_TOOL_PLAY_ADC_DATA
endif
ifeq ($(ADDA_TOOL_PRINT_ADC_DATA),1)
ccflags-y +=-DADDA_TOOL_PRINT_ADC_DATA
endif
ifeq ($(ADDA_TOOL_PRINT_DAC_DATA),1)
ccflags-y +=-DADDA_TOOL_PRINT_DAC_DATA
endif
ifeq ($(ADDA_TOOL_DUMP_FFT_DATA),1)
ccflags-y +=-DADDA_TOOL_DUMP_FFT_DATA
endif
endif #MTEST_AUD_ADDA_TOOL

ifeq ($(MTEST_AUD_ADDA_LOOP),1)
ccflags-y += -DMTEST_AUD_ADDA_LOOP
ifneq ($(MTEST_AUD_ADDA_LOOP_MIC),)
ccflags-y += -DAUD_ADDA_LOOP_MIC$(MTEST_AUD_ADDA_LOOP_MIC)
endif
endif

ifeq ($(MTEST_AUD_ADDA_LOOP2),1)
ccflags-y += -DMTEST_AUD_ADDA_LOOP2 -DSENSOR_HUB_TEST \
	-Itests/hwtest \
	-Iplatform/drivers/sensor_hub \
	-Itests/sensor_hub/inc \
	-Itests/sensor_hub/core \

ifeq ($(VAD_CODEC_LOOP),1)
ccflags-y += -DVAD_CODEC_LOOP
endif
ifeq ($(VAD_CODEC_TEST),1)
ccflags-y += -DVAD_CODEC_TEST
endif

obj-y += \
	../../platform/drivers/sensor_hub/ \
	../../tests/hwtest/sensor_hub_test.c  \

endif #MTEST_AUD_ADDA_LOOP2

ifeq ($(HW_FIR_EQ_PROCESS),1)
ccflags-y += -D__HW_FIR_EQ_PROCESS__
endif
endif #MTEST_AUD_TEST

ifeq ($(PSRAM_PROD_TEST),1)
ccflags-y += -DPSRAM_PROD_TEST
ifeq ($(PSRAM_PROD_FULL),1)
ccflags-y += -DPSRAM_PROD_FULL
endif
ifeq ($(PSRAM_PROD_CACHE),1)
ccflags-y += -DPSRAM_PROD_CACHE
endif
endif

ifeq ($(PSRAM_WINDOW_TEST_FT),1)
ccflags-y += -DPSRAM_WINDOW_TEST_FT
endif

ifeq ($(AUDIO_SERVICES_SRCS),1)
obj-y += ../../services/audioflinger/ \
	../../platform/drivers/codec/ \

ccflags-y += -Iservices/audioflinger
endif

ifeq ($(IQ_CALI_TEST),1)
ccflags-y += -DIQ_CALI_TEST
ifeq ($(filter-out best1600 best1603,$(CHIP)),)
BTH_BT_TEST := 1
else
export IQ_CALI_TEST       ?= 1
export IQ_CALI_ADDATA_LOG ?= 1
export TX_IQ_CAL          ?= 1
export RX_IQ_CAL          ?= 1
export BT_ECC_CONFIG_BLK  ?= 2
obj-y += ../../platform/drivers/bt/

ifeq ($(CHIP),best2300a)
obj-y += ../../tests/ramrun_test/testcases/iq_cali_test.c
endif
ccflags-y += -Iservices/bt_if/inc -Iplatform/drivers/bt
subdir-ccflags-y += -DNEW_NV_RECORD_ENABLED
ifeq ($(IQ_CALI_ADDATA_LOG),1)
ccflags-y += -DIQ_CALI_ADDATA_LOG
endif
endif
endif # IQ_CALI_TEST

ifeq ($(BTHCI_TEST),1)
KBUILD_CFLAGS += -DBTHCI_TEST
ifeq ($(filter-out best1600 best1603,$(CHIP)),)
BTH_BT_TEST := 1
else
obj-y += ../../platform/drivers/bt/
ccflags-y += -Iplatform/drivers/bt
KBUILD_CFLAGS += -DBT_ADDR_OUTPUT_PRINT_NUM=6
endif
endif

ifeq ($(BTH_BT_TEST),1)
ifeq ($(filter-out best1600 best1603,$(CHIP)),)
ifneq ($(MULTI_CORE_TEST),1)
obj-y += \
	../../tests/hwtest/bt_host_test.c \
	../../platform/drivers/bt_host/
endif

ccflags-y += -DBTH_BT_TEST -DBT_HOST_TEST -Itests/hwtest -Iplatform/drivers/bt_host
ifeq ($(BTH_MEM_TEST),1)
ccflags-y += -DBTH_MEM_TEST
endif
ifeq ($(BTH_TRC_TO_SYS),1)
RMT_TRACE := 1
endif
endif
endif

ifeq ($(MULTI_CORE_TEST),1)
obj-y += ../../tests/mem_test/cases/pt_app/
ccflags-y += -DMULTI_CORE_TEST -Itests/mem_test/cases/pt_app
ifeq ($(PT_CLI_SENS),1)
ccflags-y += -DPT_CLI_SENS
endif
ifeq ($(PT_CLI_BTH),1)
ccflags-y += -DPT_CLI_BTH
endif
ifeq ($(PT_CLI_DSP),1)
ccflags-y += -DPT_CLI_DSP
endif
MULTI_CORE_TEST_WITH_CPU ?= 1
MULTI_CORE_TEST_WITH_DMA ?= 1
MULTI_CORE_TEST_WITH_FLASH ?= 1
ifeq ($(MULTI_CORE_TEST_WITH_CPU),1)
ccflags-y += -DMULTI_CORE_TEST_WITH_CPU
endif
ifeq ($(MULTI_CORE_TEST_WITH_DMA),1)
ccflags-y += -DMULTI_CORE_TEST_WITH_DMA
endif
ifeq ($(MULTI_CORE_TEST_WITH_FLASH),1)
ccflags-y += -DMULTI_CORE_TEST_WITH_FLASH
endif
endif

ifeq ($(RMT_TRACE),1)
obj-y += ../../platform/drivers/rmt_trace/
endif

ifeq ($(GRAPHIC_TEST),1)
obj-y += ../../tests/hwtest/graphic/test_cases.c \
	../../platform/drivers/graphic/ \

ccflags-y += -DGRAPHIC_TEST \
	-DFB_GRAPHIC_TEST \
	-Itests/hwtest \
	-Iplatform/drivers/graphic/fb
endif

ifeq ($(MTEST_UNIQUE),1)
obj-y += $(CHIP)/
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(PROGRAMMER_BOOT_ENTRY_HOOK),1)
ccflags-y += -DPROGRAMMER_BOOT_ENTRY_HOOK
endif

ifneq ($(DEBUG_PORT),)
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(POWER_MODE),LDO)
ccflags-y += -DLDO_MODE
else
ifeq ($(POWER_MODE),DIG_DCDC)
ccflags-y += -DDIG_DCDC_MODE
else
ifeq ($(POWER_MODE),ANA_DCDC)
ccflags-y += -DANA_DCDC_MODE
else
ifneq ($(POWER_MODE),)
$(error Invalid POWER_MODE: $(POWER_MODE))
endif
endif
endif
endif

ifeq ($(CPU_TEST),1)
ccflags-y += -DCPU_TEST
endif

ifeq ($(CPU_MP_TEST),1)
ccflags-y += -DCPU_MP_TEST
endif

ifeq ($(DMA_TEST),1)
ccflags-y += -DDMA_TEST
ifneq ($(MULTI_CORE_TEST),1)
ccflags-y += -DMEM_TC
obj-y += ../../tests/mem_test/cases/pt_app/mem_tc.o
endif
endif

ifeq ($(CP_IN_SAME_EE),1)
ifeq ($(CP_TEST),1)
ccflags-y += -DCP_TEST
ifeq ($(CP_MEM_TEST),1)
ccflags-y += -DCP_MEM_TEST
endif
ifeq ($(CP_MEM_FULL),1)
ccflags-y += -DCP_MEM_FULL
endif
ifeq ($(CP_CPU_TEST),1)
ccflags-y += -DCP_CPU_TEST
endif
ifeq ($(CP_IRQ_TEST),1)
ccflags-y += -DCP_IRQ_TEST
endif
ifeq ($(CP_TICK_TEST),1)
ccflags-y += -DCP_TICK_TEST
endif
ifeq ($(CP_SLEEP_TEST),1)
ccflags-y += -DCP_SLEEP_TEST
endif
endif #CP_TEST
endif

ifeq ($(SPI_TEST),1)
ccflags-y += -DSPI_TEST
ifeq ($(SPI_IRQ_TEST),1)
ccflags-y += -DSPI_IRQ_TEST
endif
ifeq ($(PMU_ITF_TEST),1)
ccflags-y += -DPMU_ITF_TEST
endif
ifeq ($(SPI_LOOP),1)
ccflags-y += -DSPI_LOOP
endif
ifeq ($(SPI_RECV),1)
ccflags-y += -DSPI_RECV
endif
ifeq ($(SPI_SEND),1)
ccflags-y += -DSPI_SEND
endif
endif

ifeq ($(CAP_SENS_ITF_TEST),1)
ccflags-y += -DCAP_SENS_ITF_TEST
endif

ifeq ($(GPADC_TEST),1)
ccflags-y += -DGPADC_TEST
ifeq ($(PMU_IRQ_UNIFIED),1)
ccflags-y += -DPMU_IRQ_UNIFIED
endif
endif

ifeq ($(PMU_WDT_LOAD_TEST),1)
ccflags-y += -DPMU_WDT_LOAD_TEST
endif

ifeq ($(SLEEP_TEST),1)
ccflags-y += -DSLEEP_TEST
ifeq ($(SLEEP_PIN_PWRKEY),1)
ccflags-y += -DSLEEP_PIN_PWRKEY
endif
ifeq ($(SLEEP_TEST_WITH_PSRAM),1)
ccflags-y += -DSLEEP_TEST_WITH_PSRAM
endif
ifneq ($(SLEEP_PIN_NUM),)
ccflags-y += -DSLEEP_PIN_NUM=$(SLEEP_PIN_NUM)
endif
ifeq ($(SLEEP_PIN_INIT_HIGH),1)
ccflags-y += -DSLEEP_PIN_INIT_HIGH
endif
ifeq ($(SLEEP_BY_DEFAULT),1)
ccflags-y += -DSLEEP_BY_DEFAULT
endif
ifeq ($(SLEEP_TEST_NO_CLKOUT),1)
ccflags-y += -DSLEEP_TEST_NO_CLKOUT
endif
ifeq ($(MULTI_CORE_SLEEP),1)
obj-y += ../../platform/drivers/bt_host/
obj-y += ../../platform/drivers/sensor_hub/
ccflags-y += -DMULTI_CORE_SLEEP \
	-Iplatform/drivers/bt_host \
	-Iplatform/drivers/sensor_hub \
	-Itests/bt_host \
	-Itests/sensor_hub/core \

endif
endif

ifeq ($(NORFLASH_TEST),1)
ccflags-y += -DNORFLASH_TEST
ccflags-y += -DCHIP_FLASH_CTRL_VER=$(CHIP_FLASH_CTRL_VER)
ccflags-y += -DFLASH_DEV_QTY=$(FLASH_DEV_QTY)
ifeq ($(HW_SCRTST_ERASE_CHECK_SCRATCH_PAGE),1)
ccflags-y += -DHW_SCRTST_ERASE_CHECK_SCRATCH_PAGE
endif
ifeq ($(NORFLASH_DUAL_DEVICE),1)
ccflags-y += -DNORFLASH_DUAL_DEVICE
endif
ifeq ($(NORFLASH_SIMPLE_TEST),1)
ccflags-y += -DNORFLASH_SIMPLE_TEST
endif
ifeq ($(NORFLASH_SCRATCH_TEST),1)
ccflags-y += -DNORFLASH_SCRATCH_TEST
endif
ifeq ($(NORFLASH_FULL_CHIP_SCRATCH_TEST),1)
ccflags-y += -DNORFLASH_FULL_CHIP_SCRATCH_TEST
endif
ifeq ($(NORFLASH_FULL_CHIP_SW_SCRATCH_TEST),1)
ccflags-y += -DNORFLASH_FULL_CHIP_SW_SCRATCH_TEST
endif
ifeq ($(NORFLASH_CHIP_ERASE_TEST),1)
ccflags-y += -DNORFLASH_CHIP_ERASE_TEST
endif
ifeq ($(NORFLASH_CHIP_ERASE_PART_READ_TEST),1)
ccflags-y += -DNORFLASH_CHIP_ERASE_PART_READ_TEST
NORFLASH_PART_READ_MODE ?= 1
ifneq ($(filter-out 1 2 3 4 5 6 7 8,$(NORFLASH_PART_READ_MODE)),)
$(error Invalid NORFLASH_PART_READ_MODE=$(NORFLASH_PART_READ_MODE))
else
ccflags-y += -DNORFLASH_PART_READ_MODE=$(NORFLASH_PART_READ_MODE)
endif
endif #NORFLASH_CHIP_ERASE_PART_READ_TEST
ifeq ($(NORFLASH_NO_CHIP_ERASE),1)
ccflags-y += -DNORFLASH_NO_CHIP_ERASE
endif
ifeq ($(NORFLASH_SK_FORCE_CE),1)
ccflags-y += -DNORFLASH_SK_FORCE_CE
endif
ifeq ($(NORFLASH_RAND_ACCESS_TEST),1)
ccflags-y += -DNORFLASH_RAND_ACCESS_TEST
ifneq ($(NORFLASH_RAND_ACCESS_MODE),)
ccflags-y += -DNORFLASH_RAND_ACCESS_MODE=$(NORFLASH_RAND_ACCESS_MODE)
endif #NORFLASH_RAND_ACCESS_MODE
endif #NORFLASH_RAND_ACCESS_TEST
endif #NORFLASH_TEST

ifeq ($(MTEST_MEM),1)
ccflags-y += -DMTEST_MEM
endif

ifneq ($(MTEST_CLK_MHZ),)
ccflags-y += -DMTEST_CLK_MHZ=$(MTEST_CLK_MHZ)
endif

ifeq ($(MTEST_DYN_VOLT),1)
ccflags-y += -DMTEST_DYN_VOLT
ifneq ($(MTEST_PLL_VCORE),)
ccflags-y += -DMTEST_PLL_VCORE=$(subst V,,$(MTEST_PLL_VCORE))
endif
ifneq ($(MTEST_PLL_LOGIC_VCORE),)
ccflags-y += -DMTEST_PLL_LOGIC_VCORE=$(subst V,,$(MTEST_PLL_LOGIC_VCORE))
endif
ifneq ($(MTEST_PLL_LDO_VCORE),)
ccflags-y += -DMTEST_PLL_LDO_VCORE=$(subst V,,$(MTEST_PLL_LDO_VCORE))
endif

ifeq ($(MTEST_DYN_VOLT_OSC_X2), 1)
ccflags-y += -DMTEST_DYN_VOLT_OSC_X2
ifneq ($(MTEST_OSC_X2_VCORE),)
ccflags-y += -DMTEST_OSC_X2_VCORE=$(subst V,,$(MTEST_OSC_X2_VCORE))
endif
ifneq ($(MTEST_OSC_X2_LOGIC_VCORE),)
ccflags-y += -DMTEST_OSC_X2_LOGIC_VCORE=$(subst V,,$(MTEST_OSC_X2_LOGIC_VCORE))
endif
ifneq ($(MTEST_OSC_X2_LDO),)
ccflags-y += -DMTEST_OSC_X2_LDO=$(subst V,,$(MTEST_OSC_X2_LDO))
endif
endif

endif

ifneq ($(MTEST_VOLT),)
ccflags-y += -DMTEST_VOLT=$(subst V,,$(MTEST_VOLT))
endif

ifneq ($(MTEST_LOGIC_VCORE),)
ccflags-y += -DMTEST_LOGIC_VCORE=$(subst V,,$(MTEST_LOGIC_VCORE))
endif

ifneq ($(MTEST_LDO_VCORE),)
ccflags-y += -DMTEST_LDO_VCORE=$(subst V,,$(MTEST_LDO_VCORE))
endif

ifeq ($(MTEST_VCORE_L_SPLIT),1)
ccflags-y += -DMTEST_VCORE_L_SPLIT
endif

ifeq ($(MTEST_NO_TRACE),1)
ccflags-y += -DMTEST_NO_TRACE
endif

ifeq ($(MTEST_WAIT_PWRKEY),1)
ccflags-y += -DMTEST_WAIT_PWRKEY
endif

ifeq ($(MTEST_OPEN_I2C_ONLY),1)
ccflags-y += -DMTEST_OPEN_I2C_ONLY
endif

ifeq ($(MTEST_BOOT_BIN),1)
ccflags-y += -DMTEST_BOOT_BIN
endif

ifeq ($(MTEST_APP_BIN),1)
ccflags-y += -DMTEST_APP_BIN
endif

ifeq ($(MTEST_DUMMY_APP),1)
ccflags-y += -DMTEST_DUMMY_APP
endif

ifeq ($(MTEST_FULL),1)
ccflags-y += -DMTEST_FULL
ifeq ($(MTEST_FULL_DYN_OFF),1)
ccflags-y += -DMTEST_FULL_DYN_OFF
endif
ifeq ($(MTEST_NO_BIT_SCAN),1)
ccflags-y += -DMTEST_NO_BIT_SCAN
endif
endif

ifeq ($(MTEST_LOOP),1)
ccflags-y += -DMTEST_LOOP
ifneq ($(MTEST_EXTRA_TIMES),)
ccflags-y += -DMTEST_EXTRA_TIMES=$(MTEST_EXTRA_TIMES)
endif

endif

ifeq ($(MTEST_DELAY),1)
ccflags-y += -DMTEST_DELAY
endif

ifeq ($(MTEST_CLK_OUT),1)
ccflags-y += -DMTEST_CLK_OUT
endif

ifeq ($(MTEST_DYN_CLK),1)
ifneq ($(MTEST_LOOP),1)
$(error MTEST_LOOP should be enabled for dynamic clock setting !)
endif
ifneq ($(filter-out 1 2 3 4 5 6,$(MTEST_CLK_MODE)),)
$(error Invalid MTEST_CLK_MODE=$(MTEST_CLK_MODE))
endif
ifeq ($(DSI_PLL_TEST),1)
ccflags-y += -DDSI_PLL_TEST
endif
ccflags-y += -DMTEST_DYN_CLK -DMTEST_CLK_MODE=$(MTEST_CLK_MODE)
endif # MTEST_DYN_CLK

ifneq ($(MTEST_VERBOSE),)
ccflags-y += -DMTEST_VERBOSE=$(MTEST_VERBOSE)
endif

ifeq ($(MTEST_UNIQUE),1)
ccflags-y += -DMTEST_UNIQUE
endif

ifeq ($(MTEST_FAST_RW32),1)
ccflags-y += -DMTEST_FAST_RW32
endif

ifeq ($(MTEST_FAST_RW16),1)
ccflags-y += -DMTEST_FAST_RW16
endif

ifeq ($(MTEST_FAST_RW8),1)
ccflags-y += -DMTEST_FAST_RW8
endif

ifeq ($(SHM_TEST),1)
ifeq ($(SHM_TEST_NO_WTH_MAX),1)
ccflags-y += -DSHM_TEST_NO_WTH_MAX
endif
ifeq ($(SHM_TEST_NO_TWS_BTC),1)
ccflags-y += -DSHM_TEST_NO_TWS_BTC
endif
ifeq ($(SHM_TEST_NO_TWS_BTH),1)
ccflags-y += -DSHM_TEST_NO_TWS_BTH
endif
ccflags-y += -DSHM_TEST -DSHM_CNTL
endif

ifeq ($(SINGLE_UART_TEST),1)
ifeq ($(TEST_UART_PORT),)
$(error need to specify TEST_UART_PORT, available value is 1,2,3,4)
endif
ccflags-y += -DSINGLE_UART_TEST -DTEST_UART_PORT=$(TEST_UART_PORT)
ifeq ($(filter-out best1600 best1603,$(CHIP)),)
BTH_SINGLE_UART_TEST ?= 1
endif
ifeq ($(BTH_SINGLE_UART_TEST),1)
obj-y += ../../platform/drivers/bt_host/
ccflags-y += -Iplatform/drivers/bt_host
ccflags-y += -DBTH_SINGLE_UART_TEST
endif
endif

ifeq ($(MTEST_BUILTIN),1)
#if the mem_test is builtin application, it must be reboot the system
#after memory test
ccflags-y += -DMTEST_REBOOT
endif

ifeq ($(MTEST_LOAD_FLASH_BIN),1)
obj-y += ../../tests/mem_test/cases/load_flash/
ccflags-y += -DMTEST_LOAD_FLASH_BIN
endif
