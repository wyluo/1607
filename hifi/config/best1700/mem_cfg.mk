
#DSP_ALL_TCM_TEST start
ifeq ($(DSP_ALL_TCM_TEST),1)
KBUILD_CPPFLAGS += \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C40000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x000C0000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20AC0000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C0_ITCM_SIZE=0 \
                        -DSYS_M55C0_DTCM_SIZE=0
else ifeq ($(BTWATCH), 1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00100000 \
                        -DSYS_M55C0_DTCM_BASE=0x21100000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00200000 \
                        -DSYS_M55C1_ITCM_BASE=0x20F00000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C1_DTCM_BASE=0x21C00000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000C0000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x00080000 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02500000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x00000000 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02760000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00000000 \
                        -DSYS_HIFI4C0_AXI_RAM_BASE=0x02780000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0x00000000 \
                        -DBTHC0_RAM_BASE=0x23000000 \
                        -DBTHC0_RAM_SIZE=0x80000 \
                        -DBTHC1_RAM_BASE=0x23080000 \
                        -DBTHC1_RAM_SIZE=0x40000 \
                        -DHIFI4_PSRAM_BASE=0x19C00000 \
                        -DHIFI4_PSRAM_SIZE=0x3F4000
else ifeq ($(MAIN_RAM_USE_SYS_RAM), 1)
KBUILD_CPPFLAGS +=      -DSYS_HIFI4C0_ITCM_SIZE=0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0 \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00080000 \
                        -DSYS_M55C0_DTCM_BASE=0x21240000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00140000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0x40000

KBUILD_CPPFLAGS +=      -DMAIN_RAM_USE_SYS_RAM
else
ifeq ($(HIFI_ON_RC07), 1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21100000 \
                        -DSYS_M55C0_DTCM_SIZE=0x002C0000 \
                        -DSYS_M55C1_ITCM_BASE=0x20F00000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C1_DTCM_BASE=0x21C40000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x000C0000 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02500000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x00000000 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02760000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00000000 \
                        -DSYS_HIFI4C0_AXI_RAM_BASE=0x02780000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0x00000000 \
                        -DBTHC0_RAM_BASE=0x23000000 \
                        -DBTHC0_RAM_SIZE=0xC0000 \
                        -DBTHC1_RAM_BASE=0x230C0000
else
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21300000 \
                        -DSYS_M55C0_DTCM_SIZE=0x000C0000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x000C0000
endif
endif
#DSP_ALL_TCM_TEST end

ifneq ($(M55C0_AON_RAM_SIZE),)
KBUILD_CPPFLAGS += -DM55C0_AON_RAM_SIZE=$(M55C0_AON_RAM_SIZE)
endif

ifneq ($(M55C1_AON_RAM_SIZE),)
KBUILD_CPPFLAGS += -DM55C1_AON_RAM_SIZE=$(M55C1_AON_RAM_SIZE)
endif

ifneq ($(HIFI4C0_AON_RAM_SIZE),)
KBUILD_CPPFLAGS += -DHIFI4C0_AON_RAM_SIZE=$(HIFI4C0_AON_RAM_SIZE)
endif

#DSP_LOGIC_SROM_BASE_OFFSET = DSP_LOGIC_SROM_BASE - FLASH_BASE
DSP_LOGIC_SROM_BASE_OFFSET ?= 0x50000
KBUILD_CPPFLAGS += -DDSP_LOGIC_SROM_BASE_OFFSET=$(DSP_LOGIC_SROM_BASE_OFFSET)
