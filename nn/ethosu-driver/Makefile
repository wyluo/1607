cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_files := \
	src/ethosu_driver.c \
	src/ethosu_driver_bes.c \
	src/ethosu_pmu.c

ifeq ($(ETHOSU_ARCH),u85)
src_files += src/ethosu_device_u85.c
else ifeq ($(ETHOSU_ARCH),u55)
src_files += src/ethosu_device_u55_u65.c
else ifeq ($(ETHOSU_ARCH),u65)
src_files += src/ethosu_device_u55_u65.c
else
$(error Invalid NPU configuration $(ETHOSU_ARCH))
endif

ifneq ($(ETHOSU_CONFIG),1)
ifeq ($(CHIP),best1605)
subdir-ccflags-y += -DNPU_QCONFIG=1 -DNPU_REGIONCFG_0=1
endif

# Can add more chips' default configuration
endif

# $(info src_files: $(src_files))

obj-y := $(src_files:.c=.o)

LIC_FILE_PATTERN := NOTICE

ccflags-y := \
	$(NN_INCLUDES) \
	-Iplatform/cmsis/inc \
	-Inn/ethosu-driver/include
