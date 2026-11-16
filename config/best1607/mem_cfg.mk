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
else ifeq ($(M55_PRIMARY_DSP_TEST),1)
KBUILD_CPPFLAGS += \
                -DSYS_M55C0_ITCM_BASE=0x01100000 \
                -DSYS_M55C0_ITCM_SIZE=0x40000 \
                -DSYS_M55C0_DTCM_BASE=0x21060000 \
                -DSYS_M55C0_DTCM_SIZE=0xC0000
ifeq ($(TEST_DSP_CORE),M55C1)
KBUILD_CPPFLAGS += \
                -DSYS_M55C1_ITCM_BASE=0x01940000 \
                -DSYS_M55C1_ITCM_SIZE=0x80000 \
                -DSYS_M55C1_DTCM_BASE=0x21920000 \
                -DSYS_M55C1_DTCM_SIZE=0xA0000 \
                -DSYS_M55C2_ITCM_SIZE=0x0 \
                -DSYS_M55C2_DTCM_SIZE=0x0
else ifeq ($(TEST_DSP_CORE),M55C2)
KBUILD_CPPFLAGS += \
                -DSYS_M55C2_ITCM_BASE=0x01D40000 \
                -DSYS_M55C2_ITCM_SIZE=0x80000 \
                -DSYS_M55C2_DTCM_BASE=0x21D20000 \
                -DSYS_M55C2_DTCM_SIZE=0xA0000 \
                -DSYS_M55C1_ITCM_SIZE=0x0 \
                -DSYS_M55C1_DTCM_SIZE=0x0
endif

M55C0_AXI_RAM_SIZE = 0x0
M55C1_AXI_RAM_SIZE = 0x0
M55C2_AXI_RAM_SIZE = 0x0

ifeq ($(U55_AXI_HOST),MAIN)
M55C0_AXI_RAM_SIZE = 0x000A0000
else ifeq ($(TEST_DSP_CORE),M55C1)
M55C1_AXI_RAM_SIZE = 0x000A0000
else ifeq ($(TEST_DSP_CORE),M55C2)
M55C2_AXI_RAM_SIZE = 0x000A0000
endif

KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02220000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=$(M55C0_AXI_RAM_SIZE) \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02220000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=$(M55C1_AXI_RAM_SIZE) \
                        -DSYS_M55C2_AXI_RAM_BASE=0x02220000 \
                        -DSYS_M55C2_AXI_RAM_SIZE=$(M55C2_AXI_RAM_SIZE)
else ifeq ($(U55_SRAM_TEST),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21020000 \
                        -DSYS_M55C0_DTCM_SIZE=0x000c0000 \
                        -DSYS_M55C1_ITCM_BASE=0x01940000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                        -DSYS_M55C1_DTCM_BASE=0x218e0000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000c0000 \
                        -DSYS_M55C2_ITCM_BASE=0x01DA0000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C2_DTCM_BASE=0x21DA0000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00020000 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02260000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x00060000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0
else ifeq ($(BTWATCH), 1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C0_DTCM_BASE=0x21040000 \
                        -DSYS_M55C0_DTCM_SIZE=0x003A0000 \
                        -DSYS_M55C1_ITCM_BASE=0x20FE0000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C1_DTCM_BASE=0x21C20000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00020000 \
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
                        -DBTHC1_RAM_SIZE=0x40000
else ifeq ($(M55C0_MAIN_RAM_USE_SYS_RAM),1)
KBUILD_CPPFLAGS +=      -DSYS_HIFI4C0_ITCM_SIZE=0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0 \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00080000 \
                        -DSYS_M55C0_DTCM_BASE=0x21240000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00140000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=0x40000
else ifeq ($(WIFI_TWS),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C0_DTCM_BASE=0x21080000 \
                        -DSYS_M55C0_DTCM_SIZE=0x001E0000 \
                        -DSYS_M55C1_ITCM_BASE=0x01B60000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C1_DTCM_BASE=0x21820000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00060000 \
                        -DSYS_M55C2_ITCM_SIZE=0x0 \
                        -DSYS_M55C2_DTCM_SIZE=0x0 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0
else ifeq ($(XPLAY_SUPPORT),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21100000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C1_ITCM_BASE=0x01A80000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C1_DTCM_BASE=0x21860000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00060000 \
                        -DSYS_M55C2_ITCM_BASE=0x01F60000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C2_DTCM_BASE=0x21C20000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00040000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0
else ifeq ($(BT_RAMRUN_NEW),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x000e0000 \
                        -DSYS_M55C1_ITCM_BASE=0x01940000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                        -DSYS_M55C1_DTCM_BASE=0x218e0000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000c0000 \
                        -DSYS_M55C2_ITCM_BASE=0x01DA0000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C2_DTCM_BASE=0x21DA0000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00020000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0
else ifeq ($(WIFI_CALI_ENABLE),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00080000 \
                        -DSYS_M55C0_DTCM_BASE=0x21080000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00100000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00000000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00000000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00000000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00000000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0
else ifeq ($(MEMMAP_CMD_02),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x40000 \
                        -DSYS_M55C0_DTCM_BASE=0x21140000 \
                        -DSYS_M55C0_DTCM_SIZE=0x100000 \
                        -DSYS_M55C1_ITCM_BASE=0x01980000 \
                        -DSYS_M55C1_ITCM_SIZE=0x0 \
                        -DSYS_M55C1_DTCM_BASE=0x21880000 \
                        -DSYS_M55C1_DTCM_SIZE=0x0 \
                        -DSYS_M55C2_ITCM_BASE=0x01E40000 \
                        -DSYS_M55C2_ITCM_SIZE=0x40000 \
                        -DSYS_M55C2_DTCM_BASE=0x21C60000 \
                        -DSYS_M55C2_DTCM_SIZE=0xA0000 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02280000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02280000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_BASE=0x02220000 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0xA0000 
else
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x000e0000 \
                        -DSYS_M55C1_ITCM_BASE=0x01940000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                        -DSYS_M55C1_DTCM_BASE=0x218e0000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000c0000 \
                        -DSYS_M55C2_ITCM_BASE=0x01DA0000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C2_DTCM_BASE=0x21DA0000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00020000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0
endif
#DSP_ALL_TCM_TEST end
