cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*/*.cpp))

RAMRUN_FLASH_TEST_LIB_NAME := libramrun_flash_test

$(RAMRUN_FLASH_TEST_LIB_NAME)-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += $(RAMRUN_FLASH_TEST_LIB_NAME).a

obj-y += ../../utils/hexdump/ ../../utils/hwtimer_list/ ../../utils/crc/

obj-y += ../../platform/drivers/norflash/ ../../platform/drivers/ana/

ifeq ($(CHIP_HAS_USB),1)
obj-y += ../../platform/drivers/usb/usb_dev/
CFLAGS_ramrun_flash_test.o += -Iplatform/drivers/usb/usb_dev/inc
endif

ifeq ($(EFUSE_PGM),1)
obj-y += ../../tests/programmer_ext/efuse/
endif

#ccflags-y += -I$(obj)/../../utils/hexdump -I$(obj)/../../utils/boot_struct -I$(obj)/../../utils/rom_utils
ccflags-y += -Itests/programmer/inc -Iutils/hexdump -Iutils/hwtimer_list -Iutils/boot_struct -Iutils/rom_utils -Iutils/crc
ccflags-y += -Itests/ramrun_flash_test/inc -Iplatform/drivers/norflash/

CFLAGS_ramrun_flash_test_puya.o += -DCHIP_FLASH_CTRL_VER=$(CHIP_FLASH_CTRL_VER)

CFLAGS_ramrun_flash_test.o += -Iplatform/drivers/ana

ifneq ($(DEBUG_PORT),)
CFLAGS_ramrun_flash_test.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif
ifneq ($(DOWNLOAD_UART),)
CFLAGS_ramrun_flash_test.o += -DDOWNLOAD_UART=$(DOWNLOAD_UART)
endif

ifeq ($(PROGRAMMER_WATCHDOG),1)
CFLAGS_ramrun_flash_test.o += -DPROGRAMMER_WATCHDOG
endif

ifeq ($(FLASH_ULTRA_LOW_SPEED),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_ULTRA_LOW_SPEED
endif
ifeq ($(FLASH_LOW_SPEED),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_LOW_SPEED
endif
ifeq ($(OSC_26M_X4_AUD2BB),1)
CFLAGS_ramrun_flash_test.o += -DOSC_26M_X4_AUD2BB
endif
ifeq ($(FLASH_DTR),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_DTR
endif

ifeq ($(FLASH_UNIQUE_ID),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_UNIQUE_ID
endif

ifeq ($(FLASH_SECURITY_REGISTER),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_SECURITY_REGISTER
endif

ifeq ($(FLASH_REMAP),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_REMAP
endif

ifeq ($(PROGRAMMER_LOAD_SIMU),1)
CFLAGS_ramrun_flash_test.o += -DPROGRAMMER_LOAD_SIMU
endif

ifeq ($(PROGRAMMER_ERROR_ASSERT),1)
CFLAGS_ramrun_flash_test.o += -DPROGRAMMER_ERROR_ASSERT
endif

ifeq ($(JTAG_ENABLE),1)
CFLAGS_ramrun_flash_test.o += -DJTAG_ENABLE
endif

ifeq ($(NO_UART_IOMUX),1)
CFLAGS_ramrun_flash_test.o += -DNO_UART_IOMUX
endif

ifeq ($(FORCE_ANALOG_I2C),1)
CFLAGS_ramrun_flash_test.o += -DFORCE_ANALOG_I2C
endif

ifeq ($(PROGRAMMER_EXTRA_TASK),1)
CFLAGS_ramrun_flash_test.o += -DPROGRAMMER_EXTRA_TASK
MAX_TASK_NUM ?= 3
endif

ifneq ($(MAX_TASK_NUM),)
CFLAGS_task_schedule.o += -DMAX_TASK_NUM=$(MAX_TASK_NUM)
endif

ifeq ($(FLASH_CALIB_SEQ_PATTERN),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_CALIB_SEQ_PATTERN
endif
ifneq ($(FLASH0_CALIB_SEQ_ADDR),)
CFLAGS_ramrun_flash_test.o += -DFLASH0_CALIB_SEQ_ADDR=$(FLASH0_CALIB_SEQ_ADDR)
endif
ifneq ($(FLASH1_CALIB_SEQ_ADDR),)
CFLAGS_ramrun_flash_test.o += -DFLASH1_CALIB_SEQ_ADDR=$(FLASH1_CALIB_SEQ_ADDR)
endif
ifneq ($(FLASH2_CALIB_SEQ_ADDR),)
CFLAGS_ramrun_flash_test.o += -DFLASH2_CALIB_SEQ_ADDR=$(FLASH2_CALIB_SEQ_ADDR)
endif

ifeq ($(FLASH_CURRENT_TEST),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_CURRENT_TEST
endif

ifeq ($(FLASH_VERIFY),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_VERIFY
endif

ifeq ($(FLASH_CHIP_ERASE),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_CHIP_ERASE
endif

export READ_LOOP_COUNT ?= 20
ifneq ($(READ_LOOP_COUNT),)
CFLAGS_ramrun_flash_test.o += -DREAD_LOOP_COUNT=${READ_LOOP_COUNT}
endif

ifeq ($(FLASH_READ_PATTERN),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_READ_PATTERN
endif

ifeq ($(FLASH_WRITE_PATTERN),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_WRITE_PATTERN
endif

ifeq ($(FLASH_PATTERN_00FF),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_PATTERN_00FF
endif

ifeq ($(FLASH_PATTERN_FF00),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_PATTERN_FF00
endif

ifeq ($(FLASH_PATTERN_55AA),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_PATTERN_55AA
endif

ifeq ($(FLASH_PATTERN_AA55),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_PATTERN_AA55
endif

ifeq ($(FLASH_PATTERN_0001),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_PATTERN_0001
endif

ifeq ($(FLASH_PATTERN_0100),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_PATTERN_0100
endif

ifeq ($(FLASH_SFDP_TEST),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_SFDP_TEST
endif

ifeq ($(FLASH_ERASE_PROGRAM),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_ERASE_PROGRAM
endif

ifeq ($(FLASH_WRITE_PATTERN_SEQ),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_WRITE_PATTERN_SEQ
endif

ifeq ($(FLASH_READ_PATTERN_SEQ),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_READ_PATTERN_SEQ
endif

ifeq ($(FLASH_TEST_SCAN_ALL),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_SCAN_ALL
endif

ifeq ($(FLASH_UART0),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_UART0
endif

ifeq ($(FLASH_USED_QSPI),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_USED_QSPI
endif

ifeq ($(FLASH_CUSTOMIZED_1),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_CUSTOMIZED_1
endif

ifeq ($(FLASH_CUSTOMIZED_2),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_CUSTOMIZED_2
endif

ifeq ($(FLASH_TEST_DUMP),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_DUMP
endif

ifeq ($(CLOCK_OUT_MCU_FLASH),1)
CFLAGS_ramrun_flash_test.o += -DCLOCK_OUT_MCU_FLASH
endif

ifeq ($(FLASH_TEST_BL_STRESS),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_BL_STRESS
endif

ifeq ($(FLASH_TEST_SCRATCH),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_SCRATCH
endif

ifeq ($(FLASH_TEST_PUYA_VT_SCAN),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_PUYA_VT_SCAN
endif

ifneq ($(PUYA_VT_SCAN_START_OFFSET),)
CFLAGS_ramrun_flash_test_puya.o += -DPUYA_VT_SCAN_START_OFFSET=$(PUYA_VT_SCAN_START_OFFSET)
endif

ifneq ($(PUYA_VT_SCAN_TEST_LEN),)
CFLAGS_ramrun_flash_test_puya.o += -DPUYA_VT_SCAN_TEST_LEN=$(PUYA_VT_SCAN_TEST_LEN)
endif

ifneq ($(VT_SCAN_TOTAL_NUMBER),)
CFLAGS_ramrun_flash_test_puya.o += -DVT_SCAN_TOTAL_NUMBER=$(VT_SCAN_TOTAL_NUMBER)
endif

ifeq ($(VT_TEST_REBUILD_PATTERN),1)
CFLAGS_ramrun_flash_test_puya.o += -DVT_TEST_REBUILD_PATTERN
endif

ifeq ($(VT_TEST_SAVE_SECTOR_CRC),1)
CFLAGS_ramrun_flash_test_puya.o += -DVT_TEST_SAVE_SECTOR_CRC
endif

ifeq ($(FLASH_TEST_PERFORMANCE),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_PERFORMANCE
endif

export FLASH_TEST_SIZE  ?= 0
ifneq ($(FLASH_TEST_SIZE),0)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_SIZE=$(FLASH_TEST_SIZE)
CFLAGS_ramrun_flash_test_performance.o += -DFLASH_TEST_SIZE=$(FLASH_TEST_SIZE)
endif

export FLASH_TEST_BUFF_SIZE ?= 0x1000
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_BUFF_SIZE=$(FLASH_TEST_BUFF_SIZE)

ifeq ($(FLASH_DUAL_CHIP),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_DUAL_CHIP
CFLAGS_ramrun_flash_test_puya.o += -DFLASH_DUAL_CHIP
endif

ifneq ($(TEST_MODE_DMA),)
CFLAGS_ramrun_flash_test_puya.o += -DTEST_MODE_DMA=$(TEST_MODE_DMA)
endif

ifeq ($(FLASH_TEST_READ_SR),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_TEST_READ_SR
endif

ifeq ($(FLASH_SECURITY_REGISTER),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_SECURITY_REGISTER
CFLAGS_ramrun_flash_test_sec.o += -DFLASH_SECURITY_REGISTER
endif

ifeq ($(FLASH_SECURITY_REGISTER_TEST),1)
CFLAGS_ramrun_flash_test.o += -DFLASH_SECURITY_REGISTER_TEST
CFLAGS_ramrun_flash_test_sec.o += -DFLASH_SECURITY_REGISTER_TEST
endif

