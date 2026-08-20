cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ifneq ($(HOST_CFG_FLAGS),)
ccflags-y += $(HOST_CFG_FLAGS)
endif

ccflags-y += \
	-I$(HOST_TOPDIR)/inc \
	-I$(HOST_TOPDIR)/audio \
	-I$(HOST_TOPDIR)/cmd \
	-I$(HOST_TOPDIR)/host \
	-I$(HOST_TOPDIR)/device \
	-I$(HOST_TOPDIR)/device/inc \
	-I$(HOST_TOPDIR)/device/$(DEVICE_NAME_STR) \
	-I$(HOST_TOPDIR)/term \
	-I$(HOST_TOPDIR)/test \
	-I$(HOST_TOPDIR)/transport \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/codec \
	-Iservices/audioflinger \

ifeq ($(HOST_TRANSPORT),spi)
ccflags-y += -DHOST_TRANS_SPI
else ifeq ($(HOST_TRANSPORT),i2c)
ccflags-y += -DHOST_TRANS_I2C
else ifeq ($(HOST_TRANSPORT),all)
ccflags-y += -DHOST_TRANS_I2C -DHOST_TRANS_SPI
else
$(error invalid HOST_TRANSPORT=$(HOST_TRANSPORT))
endif

ifeq ($(HOST_TRANS_DEBUG),1)
ccflags-y += -DHOST_TRANS_DEBUG
endif

ifeq ($(MST_SPI_DEBUG),1)
ccflags-y += -DMST_SPI_DEBUG
endif

ifeq ($(MST_I2C_DEBUG),1)
ccflags-y += -DMST_I2C_DEBUG
endif

ifneq ($(MST_SPI_SPEED_HZ),)
ccflags-y += -DMST_SPI_SPEED_HZ=$(MST_SPI_SPEED_HZ)
endif

ifneq ($(MST_I2C_SPEED_HZ),)
ccflags-y += -DMST_I2C_SPEED_HZ=$(MST_I2C_SPEED_HZ)
endif
