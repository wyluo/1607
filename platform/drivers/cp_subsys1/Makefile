
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(NOAPP),1)
CFLAGS_cp_subsys1_msg_test.o += -DNOAPP
endif

ifeq ($(NO_CP_SUBSYS1_IPC_WHEN_OPEN),1)
CFLAGS_cp_subsys1.o += -DNO_CP_SUBSYS1_IPC_WHEN_OPEN
endif

ifeq ($(CP_SUBSYS1_TRC_TO_MCU),1)
TRC_FLAGS := -DCP_SUBSYS1_TRC_TO_MCU
ifeq ($(CP_SUBSYS1_RMT_TRC_IN_MSG_CHAN),1)
TRC_FLAGS += -DCP_SUBSYS1_RMT_TRC_IN_MSG_CHAN
endif
ifneq ($(CP_SUBSYS1_RMT_TRC_TAG),)
TRC_FLAGS += -DCP_SUBSYS1_RMT_TRC_TAG=\"$(CP_SUBSYS1_RMT_TRC_TAG)\"
endif
CFLAGS_rx_cp_subsys1_trc.o += $(TRC_FLAGS) -Iplatform/drivers/rmt_trace
CFLAGS_cp_subsys1.o += $(TRC_FLAGS)
endif

ifeq ($(CP_SUBSYS1_FLASH_BOOT),1)
CFLAGS_cp_subsys1.o += -DCP_SUBSYS1_FLASH_BOOT
INCLUDE_CP_SUBSYS1_BIN := 0
ifneq ($(CP_SUBSYS1_FLASH_BOOT_STRUCT_ADDR),)
CFLAGS_cp_subsys1.o += -DCP_SUBSYS1_FLASH_BOOT_STRUCT_ADDR=$(CP_SUBSYS1_FLASH_BOOT_STRUCT_ADDR)
endif
else ifneq ($(CP_SUBSYS1_LOAD_FLASH_ADDR),)
CFLAGS_cp_subsys1.o += \
	-DCP_SUBSYS1_LOAD_FLASH_ADDR=$(CP_SUBSYS1_LOAD_FLASH_ADDR) \
	-DCP_SUBSYS1_LOAD_FLASH_SIZE=$(CP_SUBSYS1_LOAD_FLASH_SIZE)
INCLUDE_CP_SUBSYS1_BIN := 0
endif
INCLUDE_CP_SUBSYS1_BIN ?= 1

ifeq ($(INCLUDE_CP_SUBSYS1_BIN),1)
CP_SUBSYS1_TGT ?= cp_subsys1

ifneq ($(MULTI_BIN_SUPPORT), )
$(info "MULTI_BIN_SUPPORT must >= 2")
ccflags-y += -DMULTI_BIN_SUPPORT=$(MULTI_BIN_SUPPORT)

ID_LIST := $(shell seq 0 $(shell echo $$(($(MULTI_BIN_SUPPORT)-1))))
$(foreach id,$(ID_LIST), \
    $(eval ccflags-y += -DCP_SUBSYS1_ID$(id)=1) \
    $(eval $(obj)/cp_subsys1_bin.o : out/$(CP_SUBSYS1_TGT)/$(CP_SUBSYS1_TGT)_id$(id).bin) \
    $(eval AFLAGS_cp_subsys1_bin.o += -DCP_SUBSYS1_ID$(id)_BIN_NAME=$(CP_SUBSYS1_TGT)_id$(id).bin \
    -DMULTI_BIN_SUPPORT -Wa,-Iout/$(CP_SUBSYS1_TGT)))
else # end MULTI_BIN_SUPPORT
$(obj)/cp_subsys1_bin.o : out/$(CP_SUBSYS1_TGT)/$(CP_SUBSYS1_TGT).bin
AFLAGS_cp_subsys1_bin.o += -DCP_SUBSYS1_BIN_NAME=$(CP_SUBSYS1_TGT).bin -Wa,-Iout/$(CP_SUBSYS1_TGT)
endif
else
obj-y := $(filter-out cp_subsys1_bin.o,$(obj-y))
endif
