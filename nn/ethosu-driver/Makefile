cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_c := \
	src/ethosu_driver.c \
	src/ethosu_driver_bes.c \
	src/ethosu_pmu.c

ifeq ($(ETHOSU_ARCH),u85)
subdir-ccflags-y += -DETHOSU85
src_c += src/ethosu_device_u85.c
else ifeq ($(ETHOSU_ARCH),u55)
subdir-ccflags-y += -DETHOSU55
src_c += src/ethosu_device_u55_u65.c
else ifeq ($(ETHOSU_ARCH),u65)
subdir-ccflags-y += -DETHOSU65
src_c += src/ethosu_device_u55_u65.c
else
$(error Invalid NPU configuration $(ETHOSU_ARCH))
endif

ifneq ($(ETHOSU_CONFIG),1)
ifeq ($(CHIP),best1605)
subdir-ccflags-y += -DNPU_QCONFIG=1 -DNPU_REGIONCFG_0=1
endif

# Can add more chips' default configuration
endif

# $(info src_c: $(src_c))

obj-y := $(src_c:.c=.o)

ifeq ($(ETHOSU_DRIVER_TEST), 1)
src_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)test/*.cpp))
obj-y += $(src_cpp:.cpp=.o)

ifeq ($(ETHOSU_DRIVER_TEST_LITE),1)
subdir-ccflags-y += -DETHOSU_DRIVER_TEST_LITE
endif
endif

LIC_FILE_PATTERN := NOTICE

ccflags-y := \
	$(NN_INCLUDES) \
	-Iplatform/cmsis/inc \
	-Inn/ethosu-driver/include

ifneq ($(ETHOSU_LOG_SEVERITY),)
subdir-ccflags-y += -DETHOSU_LOG_SEVERITY=$(ETHOSU_LOG_SEVERITY)
endif
