
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
CFLAGS_csp_subsys.o += -Iutils/boot_struct

ifeq ($(NOAPP),1)
CFLAGS_csp_subsys_msg_test.o += -DNOAPP
endif

ifeq ($(NO_CSP_SUBSYS_IPC_WHEN_OPEN),1)
CFLAGS_csp_subsys.o += -DNO_CSP_SUBSYS_IPC_WHEN_OPEN
endif

ifeq ($(CSP_SUBSYS_TRC_TO_MCU),1)
CFLAGS_rx_csp_subsys_trc.o += -DCSP_SUBSYS_TRC_TO_MCU -Iplatform/drivers/rmt_trace
CFLAGS_csp_subsys.o += -DCSP_SUBSYS_TRC_TO_MCU
endif

ifeq ($(CSP_SUBSYS_FLASH_BOOT),1)
CFLAGS_csp_subsys.o += -DCSP_SUBSYS_FLASH_BOOT
INCLUDE_CSP_SUBSYS_BIN := 0
else ifneq ($(CSP_SUBSYS_LOAD_FLASH_ADDR),)
CFLAGS_csp_subsys.o += \
	-DCSP_SUBSYS_LOAD_FLASH_ADDR=$(CSP_SUBSYS_LOAD_FLASH_ADDR) \
	-DCSP_SUBSYS_LOAD_FLASH_SIZE=$(CSP_SUBSYS_LOAD_FLASH_SIZE)
INCLUDE_CSP_SUBSYS_BIN := 0
endif
INCLUDE_CSP_SUBSYS_BIN ?= 1

ifeq ($(INCLUDE_CSP_SUBSYS_BIN),1)
CSP_SUBSYS_TGT ?= csp_subsys
$(obj)/csp_subsys_bin.o : out/$(CSP_SUBSYS_TGT)/$(CSP_SUBSYS_TGT).bin
AFLAGS_csp_subsys_bin.o += -DCSP_SUBSYS_BIN_NAME=$(CSP_SUBSYS_TGT).bin -Wa,-Iout/$(CSP_SUBSYS_TGT)
else
obj-y := $(filter-out csp_subsys_bin.o,$(obj-y))
endif
