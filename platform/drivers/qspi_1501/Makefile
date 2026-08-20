cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y := -DCHIP_FLASH_CTRL_VER=$(CHIP_FLASH_CTRL_VER)

ifeq ($(QSPI_DMA_LINKLIST), 1)
ccflags-y += -DQSPI_DMA_LINKLIST
endif

ifeq ($(QSPI_SBO), 1)
ccflags-y += -DSWAP_BYTE_ORDER
endif

ifeq ($(OSC_26M_X4_AUD2BB),1)
ccflags-y += -DOSC_26M_X4_AUD2BB
ifeq ($(FREQ_78M_USE_PLL),1)
ccflags-y += -DFREQ_78M_USE_PLL
endif
endif
