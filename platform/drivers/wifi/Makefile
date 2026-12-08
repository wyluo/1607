cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

WIFI_LIB_NAME := libwifidrv

ifeq ($(USE_TRACE_ID), 1)
WIFI_LIB_NAME := $(WIFI_LIB_NAME)_log_compressed
endif

ifneq ($(SDK),1)
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)common/*.c))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S $(cur_dir)common/*.S))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp $(cur_dir)common/*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
src_obj += $(CHIP)/

$(WIFI_LIB_NAME)-y := $(src_obj)

# Set include path for assembly files that embed binary data
AFLAGS_wifi_regulatory.o += -Iplatform/drivers/wifi/common

WIFI_DRV_COMMIT_ID := $(shell git rev-parse --short HEAD)$(shell git diff --quiet || echo "-dirty")
CFLAGS_wifi_drv_info.o += -DWIFI_DRV_COMMIT_ID=\"$(WIFI_DRV_COMMIT_ID)\"

build_time_obj += wifi_drv_info.o
BUILD_TIME_PREREQ_wifi_drv_info.o := $(src_obj)
endif

obj-y := $(WIFI_LIB_NAME).a

ifeq ($(CHIP),best1700)
obj-y += $(CHIP)/wifi_rf_drv_hardware.o
subdir-ccflags-y += -Iplatform/drivers/ana/
else ifeq ($(CHIP),best1607)
obj-y += $(CHIP)/rf_drv/wifi_drv_switch.o $(CHIP)/rf_drv/wifi_drv_agc.o
subdir-ccflags-y += -Iplatform/drivers/ana/
endif

ifneq ($(WIFI_RF_SW_IO_SELECT),)
subdir-ccflags-y += -DWIFI_RF_SW_IO_SELECT=$(WIFI_RF_SW_IO_SELECT)
endif


subdir-ccflags-y += -Iplatform/drivers/wifi -Iplatform/drivers/wifi/$(CHIP) -Iplatform/drivers/wifi/common

ifneq ($(DEBUG_PORT),)
subdir-ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(WIFI_BT_COEX_SUPPORT),1)
subdir-ccflags-y += -Iplatform/drivers/coex
endif

ifeq ($(USE_FEM),1)
subdir-ccflags-y += -DUSE_FEM
endif

ifeq ($(SYS_USE_MDLL), 1)
subdir-ccflags-y += -DSYS_USE_MDLL
endif

ifeq ($(USE_OSCILLATOR), 1)
subdir-ccflags-y += -DUSE_OSCILLATOR
endif
