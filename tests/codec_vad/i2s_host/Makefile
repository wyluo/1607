export HOST_CMD			?= 1
export HOST_TEST		?= 0
export HOST_TRANSPORT	?= all
export TERM_DEVICE		?= 1

COMPILE_CRC_SRCS ?= 1

export HOST_TOPDIR ?=tests/codec_vad/i2s_host

ifeq ($(I2S_DEVICE)-$(MEM_DEVICE),1-1)
$(error both I2S_DEVICE and MEM_DEVICE are selected !)
endif

ifeq ($(I2S_DEVICE),1)
COMPILE_AUD_SRCS ?= 1
COMPILE_DEV_SRCS ?= 1
export DEVICE_NAME_STR	?= codec3003
export HOST_AUDIO		?= 1
export HOST_AUDIO_TEST	?= 0
export HOST_AUDIO_MST	?= 1
export HOST_AUDIO_SKIP_AF_OPEN ?= 0
export AF_DEVICE_I2S	?= 1
export AF_DEVICE_TDM	?= 1
export I2S_AUDIO_ITF	?= I2S0
export MST_SPI_DEBUG    ?= 0
export MST_SPI_SPEED_HZ ?= 10000000
export MST_I2C_DEBUG    ?= 0
export MST_I2C_SPEED_HZ ?= 380000
else ifeq ($(MEM_DEVICE),1)
COMPILE_DEV_SRCS ?= 1
export DEVICE_NAME_STR	?= mdev
export MST_SPI_SPEED_HZ ?= 10000000
endif

HOST_CFG_FLAGS :=

ifeq ($(HOST_AUDIO),1)
HOST_CFG_FLAGS += -DHOST_AUDIO
endif

ifeq ($(HOST_CMD),1)
HOST_CFG_FLAGS += -DHOST_CMD
endif

ifeq ($(I2S_DEVICE),1)
HOST_CFG_FLAGS += -DI2S_DEVICE
endif

ifeq ($(MEM_DEVICE),1)
HOST_CFG_FLAGS += -DMEM_DEVICE
endif

ifeq ($(TERM_DEVICE),1)
HOST_CFG_FLAGS += -DTERM_DEVICE
endif

ifneq ($(HOST_TRANSPORT),)
HOST_CFG_FLAGS += -DHOST_TRANSPORT
endif

ifeq ($(AUD_DEVICE_USE_I2C_TRANSPORT),1)
HOST_CFG_FLAGS += -DAUD_DEVICE_USE_I2C_TRANSPORT
endif

ifeq ($(CONFIG_BOARD_SB45),1)
HOST_CFG_FLAGS += -DCONFIG_BOARD_SB45
endif

ifeq ($(HOST_MCLK_ENABLE),1)
HOST_CFG_FLAGS += -DHOST_MCLK_ENABLE
endif

ifeq ($(DEVICE_PWRON_ENABLE),1)
HOST_CFG_FLAGS += -DDEVICE_PWRON_ENABLE
endif

ifneq ($(I2S_MCLK_IOMUX_INDEX),)
HOST_CFG_FLAGS += -DI2S_MCLK_IOMUX_INDEX=$(I2S_MCLK_IOMUX_INDEX)
endif

export HOST_CFG_FLAGS

ifeq ($(COMPILE_CRC_SRCS),1)
obj-y += ../../../utils/crc/
endif

ifeq ($(COMPILE_AUD_SRCS),1)
obj-y += \
	../../../platform/drivers/codec/ \
	../../../services/audioflinger/ \

endif

obj-y += host/

ifeq ($(COMPILE_DEV_SRCS),1)
obj-y += device/
endif

ifeq ($(HOST_AUDIO),1)
obj-y += audio/
endif

ifeq ($(HOST_CMD),1)
obj-y += cmd/
endif

ifeq ($(TERM_DEVICE),1)
obj-y += term/
endif

ifeq ($(HOST_TEST),1)
obj-y += test/
endif

ifneq ($(HOST_TRANSPORT),)
obj-y += transport/
endif

