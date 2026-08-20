
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(NOAPP),1)
CFLAGS_cp_subsys2_msg_test.o += -DNOAPP
endif

ifeq ($(NO_CP_SUBSYS2_IPC_WHEN_OPEN),1)
CFLAGS_cp_subsys2.o += -DNO_CP_SUBSYS2_IPC_WHEN_OPEN
endif

ifeq ($(CP_SUBSYS2_TRC_TO_MCU),1)
TRC_FLAGS := -DCP_SUBSYS2_TRC_TO_MCU
ifeq ($(CP_SUBSYS2_RMT_TRC_IN_MSG_CHAN),1)
TRC_FLAGS += -DCP_SUBSYS2_RMT_TRC_IN_MSG_CHAN
endif
ifneq ($(CP_SUBSYS2_RMT_TRC_TAG),)
TRC_FLAGS += -DCP_SUBSYS2_RMT_TRC_TAG=\"$(CP_SUBSYS2_RMT_TRC_TAG)\"
endif
CFLAGS_rx_cp_subsys2_trc.o += $(TRC_FLAGS) -Iplatform/drivers/rmt_trace
CFLAGS_cp_subsys2.o += $(TRC_FLAGS)
endif

ifeq ($(CP_SUBSYS2_FLASH_BOOT),1)
CFLAGS_cp_subsys2.o += -DCP_SUBSYS2_FLASH_BOOT
INCLUDE_CP_SUBSYS2_BIN := 0
ifneq ($(CP_SUBSYS2_FLASH_BOOT_STRUCT_ADDR),)
CFLAGS_cp_subsys2.o += -DCP_SUBSYS2_FLASH_BOOT_STRUCT_ADDR=$(CP_SUBSYS2_FLASH_BOOT_STRUCT_ADDR)
endif
else ifneq ($(CP_SUBSYS2_LOAD_FLASH_ADDR),)
CFLAGS_cp_subsys2.o += \
	-DCP_SUBSYS2_LOAD_FLASH_ADDR=$(CP_SUBSYS2_LOAD_FLASH_ADDR) \
	-DCP_SUBSYS2_LOAD_FLASH_SIZE=$(CP_SUBSYS2_LOAD_FLASH_SIZE)
INCLUDE_CP_SUBSYS2_BIN := 0
endif
INCLUDE_CP_SUBSYS2_BIN ?= 1

ifeq ($(INCLUDE_CP_SUBSYS2_BIN),1)
CP_SUBSYS2_TGT ?= cp_subsys2
$(obj)/cp_subsys2_bin.o : out/$(CP_SUBSYS2_TGT)/$(CP_SUBSYS2_TGT).bin
AFLAGS_cp_subsys2_bin.o += -DCP_SUBSYS2_BIN_NAME=$(CP_SUBSYS2_TGT).bin -Wa,-Iout/$(CP_SUBSYS2_TGT)
else
obj-y := $(filter-out cp_subsys2_bin.o,$(obj-y))
endif
