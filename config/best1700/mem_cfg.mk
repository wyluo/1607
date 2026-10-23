#DSP_ALL_TCM_TEST start
ifeq ($(DSP_ALL_TCM_TEST),1)
KBUILD_CPPFLAGS += \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C40000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x000C0000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20AC0000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C0_ITCM_SIZE=0 \
                        -DSYS_M55C0_DTCM_SIZE=0 \
                        -DSYS_M55C1_ITCM_SIZE=0 \
                        -DSYS_M55C1_DTCM_SIZE=0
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
else ifeq ($(M55C0_MAIN_RAM_USE_SYS_RAM),1)
KBUILD_CPPFLAGS +=      -DSYS_HIFI4C0_ITCM_SIZE=0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0 \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00080000 \
                        -DSYS_M55C0_DTCM_BASE=0x21240000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00140000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0x40000
else ifeq ($(BTH_AS_MAIN_MCU),1)
ifeq ($(GSOUND_HOTWORD_ON_DSP),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00060000 \
                        -DSYS_M55C0_DTCM_BASE=0x21300000 \
                        -DSYS_M55C0_DTCM_SIZE=0x000a0000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x000C0000 \
                        -DBTHC0_RAM_BASE=0x23000000
else
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21300000 \
                        -DSYS_M55C0_DTCM_SIZE=0x000c0000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x000C0000 \
                        -DBTHC0_RAM_BASE=0x23000000
endif
ifeq ($(BTHC0_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC0_RAM_SIZE=0x00140000
else
KBUILD_CPPFLAGS +=      -DBTHC0_RAM_SIZE=$(BTHC0_RAM_SIZE)
endif

ifeq ($(BTHC1_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC1_RAM_SIZE=0x00060000
else
KBUILD_CPPFLAGS +=      -DBTHC1_RAM_SIZE=$(BTHC1_RAM_SIZE)
endif

else ifeq ($(XPLAY_SUPPORT),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21160000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00260000 \
                        -DSYS_M55C1_ITCM_BASE=0x20F60000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                        -DSYS_M55C1_DTCM_BASE=0x21CA0000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000c0000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x000C0000 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02500000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x00100000 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02760000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00000000 \
                        -DSYS_HIFI4C0_AXI_RAM_BASE=0x02780000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0x00000000 \
                        -DBTHC0_RAM_BASE=0x23000000 \
                        -DBTHC0_RAM_SIZE=0xC0000 \
                        -DBTHC1_RAM_BASE=0x230C0000
ifneq ($(BTHC0_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC0_RAM_SIZE=$(BTHC0_RAM_SIZE)
endif
ifneq ($(BTHC1_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC1_RAM_SIZE=$(BTHC1_RAM_SIZE)
endif
else ifeq ($(AIRPLAY_SUPPORT),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x003C0000 \
                        -DSYS_M55C1_DTCM_SIZE=0 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00000000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x00000000 \
                        \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02400000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x00200000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0
ifneq ($(BTHC0_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC0_RAM_SIZE=$(BTHC0_RAM_SIZE)
endif
ifneq ($(BTHC1_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC1_RAM_SIZE=$(BTHC1_RAM_SIZE)
endif
else
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21160000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00260000 \
                        -DSYS_M55C1_ITCM_BASE=0x20F60000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                        -DSYS_M55C1_DTCM_BASE=0x21CA0000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000c0000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x20C80000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00080000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20A80000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x000C0000 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02500000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x00040000 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02760000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00000000 \
                        -DSYS_HIFI4C0_AXI_RAM_BASE=0x02780000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0x00000000 \
                        -DBTHC0_RAM_BASE=0x23000000 \
                        -DBTHC0_RAM_SIZE=0xC0000 \
                        -DBTHC1_RAM_BASE=0x230C0000
ifneq ($(BTHC0_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC0_RAM_SIZE=$(BTHC0_RAM_SIZE)
endif
ifneq ($(BTHC1_RAM_SIZE),)
KBUILD_CPPFLAGS +=      -DBTHC1_RAM_SIZE=$(BTHC1_RAM_SIZE)
endif
endif

ifneq ($(M55C0_AON_RAM_SIZE),)
KBUILD_CPPFLAGS += -DM55C0_AON_RAM_SIZE=$(M55C0_AON_RAM_SIZE)
endif

ifneq ($(M55C1_AON_RAM_SIZE),)
KBUILD_CPPFLAGS += -DM55C1_AON_RAM_SIZE=$(M55C1_AON_RAM_SIZE)
endif

ifneq ($(HIFI4C0_AON_RAM_SIZE),)
KBUILD_CPPFLAGS += -DHIFI4C0_AON_RAM_SIZE=$(HIFI4C0_AON_RAM_SIZE)
endif

#DSP_ALL_TCM_TEST end
