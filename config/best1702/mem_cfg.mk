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
                        -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00320000
ifeq ($(TEST_DSP_CORE),M55C1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C1_ITCM_BASE=0x01900000 \
                        -DSYS_M55C1_ITCM_SIZE=0x000C0000 \
                        -DSYS_M55C1_DTCM_BASE=0x21800000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C2_ITCM_SIZE=0x0 \
                        -DSYS_M55C2_DTCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0
else ifeq ($(TEST_DSP_CORE),M55C2)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C2_ITCM_BASE=0x01D00000 \
                        -DSYS_M55C2_ITCM_SIZE=0x000C0000 \
                        -DSYS_M55C2_DTCM_BASE=0x21C00000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C1_ITCM_SIZE=0x0 \
                        -DSYS_M55C1_DTCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0
else ifeq ($(TEST_DSP_CORE),M55C3)
# M55C3 has no TCM of its own
KBUILD_CPPFLAGS += \
                        -DSYS_M55C1_ITCM_SIZE=0x0 \
                        -DSYS_M55C1_DTCM_SIZE=0x0 \
                        -DSYS_M55C2_ITCM_SIZE=0x0 \
                        -DSYS_M55C2_DTCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0
else ifeq ($(TEST_DSP_CORE),HIFI)
KBUILD_CPPFLAGS += \
                        -DSYS_HIFI4C0_ITCM_BASE=0x00B00000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x000C0000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20B00000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C1_ITCM_SIZE=0x0 \
                        -DSYS_M55C1_DTCM_SIZE=0x0 \
                        -DSYS_M55C2_ITCM_SIZE=0x0 \
                        -DSYS_M55C2_DTCM_SIZE=0x0
endif # TEST_DSP_CORE

M55C0_AXI_RAM_BASE = 0x02600000
M55C0_AXI_RAM_SIZE = 0x0
M55C1_AXI_RAM_SIZE = 0x0
M55C2_AXI_RAM_SIZE = 0x0
M55C3_AXI_RAM_SIZE = 0x0
HIFI4C0_AXI_RAM_SIZE = 0x0

ifeq ($(U55_AXI_HOST),MAIN)
M55C0_AXI_RAM_SIZE = 0x001C0000
else ifeq ($(TEST_DSP_CORE),M55C1)
M55C1_AXI_RAM_SIZE = 0x001C0000
else ifeq ($(TEST_DSP_CORE),M55C2)
M55C2_AXI_RAM_SIZE = 0x001C0000
else ifeq ($(TEST_DSP_CORE),HIFI)
HIFI4C0_AXI_RAM_SIZE = 0x001C0000
endif

ifeq ($(TEST_DSP_CORE),M55C3)
M55C3_AXI_RAM_SIZE = 0x001C0000
ifeq ($(U55_AXI_HOST),MAIN)
M55C0_AXI_RAM_BASE = 0x02000000
M55C0_AXI_RAM_SIZE = 0x00200000
endif
endif

KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_AXI_RAM_BASE=$(M55C0_AXI_RAM_BASE) \
                        -DSYS_M55C0_AXI_RAM_SIZE=$(M55C0_AXI_RAM_SIZE) \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=$(M55C1_AXI_RAM_SIZE) \
                        -DSYS_M55C2_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C2_AXI_RAM_SIZE=$(M55C2_AXI_RAM_SIZE) \
                        -DSYS_M55C3_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C3_AXI_RAM_SIZE=$(M55C3_AXI_RAM_SIZE) \
                        -DSYS_HIFI4C0_AXI_RAM_BASE=0x02600000 \
                        -DSYS_HIFI4C0_AXI_RAM_SIZE=$(HIFI4C0_AXI_RAM_SIZE)
else ifeq ($(U55_SRAM_TEST),1)
KBUILD_CPPFLAGS += \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x00000 \
                        -DSYS_M55C0_ITCM_SIZE=0x60000 \
                        -DSYS_M55C0_DTCM_SIZE=0xA0000 \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_DTCM_BASE=0x21300000 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02300000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x300000
else ifeq ($(VOICE_ASSIST_FIR_LMS_TEST),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                        -DSYS_M55C1_ITCM_BASE=0x01900000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C1_DTCM_BASE=0x21800000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00100000 \
                        -DSYS_M55C2_ITCM_BASE=0x01D20000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C2_DTCM_BASE=0x21D00000 \
                        -DSYS_M55C2_DTCM_SIZE=0x000C0000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00100000 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C3_AXI_RAM_BASE=0x02700000 \
                        -DSYS_M55C3_AXI_RAM_SIZE=0x000C0000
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
else ifeq ($(XPLAY_SUPPORT),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x21900000 \
                        -DSYS_M55C0_ITCM_SIZE=0x00080000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00300000 \
                        -DSYS_M55C1_ITCM_BASE=0x20F00000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00000000 \
                        -DSYS_M55C1_DTCM_BASE=0x21C00000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00000000 \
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
                        -DBTHC1_RAM_BASE=0x23080000
else ifneq ($(filter 1,$(MCPP_HIFI_TEST) $(MCX_TEST)),)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                        -DSYS_M55C1_ITCM_BASE=0x01900000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C1_DTCM_BASE=0x218E0000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000E0000 \
                        -DSYS_M55C2_ITCM_BASE=0x01E20000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00020000 \
                        -DSYS_M55C2_DTCM_BASE=0x21CA0000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00020000 \
                        -DSYS_HIFI4C0_ITCM_BASE=0x00C60000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x00020000 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20B00000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x00080000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C3_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C3_AXI_RAM_SIZE=0x000C0000
else ifeq ($(BT_RAMRUN_NEW),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                        -DSYS_M55C1_ITCM_BASE=0x01900000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C1_DTCM_BASE=0x21800000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C2_ITCM_BASE=0x01D40000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C2_DTCM_BASE=0x21D40000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00040000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C3_AXI_RAM_SIZE=0x0
else ifeq ($(M55C1_AS_MAIN_MCU),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                        -DSYS_M55C1_ITCM_BASE=0x01900000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C1_DTCM_BASE=0x21800000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00140000 \
                        -DSYS_M55C2_ITCM_BASE=0x01D40000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C2_DTCM_BASE=0x21D40000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00040000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00100000 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C3_AXI_RAM_BASE=0x02700000 \
                        -DSYS_M55C3_AXI_RAM_SIZE=0x000C0000
else ifeq ($(VOICE_ASSIST_FIR_LMS_STEREO_TEST),1)
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                        -DSYS_M55C1_ITCM_BASE=0x01900000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00060000 \
                        -DSYS_M55C1_DTCM_BASE=0x21800000 \
                        -DSYS_M55C1_DTCM_SIZE=0x000c0000 \
                        -DSYS_M55C2_ITCM_BASE=0x01D60000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C2_DTCM_BASE=0x21CC0000 \
                        -DSYS_M55C2_DTCM_SIZE=0x000a0000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20b00000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0 \
                        -DSYS_M55C0_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x00100000 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00000000 \
                        -DSYS_M55C2_AXI_RAM_BASE=0x02700000 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x000C0000 \
                        -DSYS_M55C3_AXI_RAM_BASE=0x02700000 \
                        -DSYS_M55C3_AXI_RAM_SIZE=0x00000000
else ifeq ($(MEMMAP_CMD_12),1)
KBUILD_CPPFLAGS += \
                -DSYS_M55C0_ITCM_BASE=0x01100000 \
                -DSYS_M55C0_ITCM_SIZE=0x40000 \
                -DSYS_M55C0_DTCM_BASE=0x21140000 \
                -DSYS_M55C0_DTCM_SIZE=0x280000 \
                -DSYS_M55C1_ITCM_BASE=0x01900000 \
                -DSYS_M55C1_ITCM_SIZE=0x60000 \
                -DSYS_M55C1_DTCM_BASE=0x21800000 \
                -DSYS_M55C1_DTCM_SIZE=0x80000 \
                -DSYS_M55C2_ITCM_BASE=0x01D60000 \
                -DSYS_M55C2_ITCM_SIZE=0x40000 \
                -DSYS_M55C2_DTCM_BASE=0x21C80000 \
                -DSYS_M55C2_DTCM_SIZE=0xE0000 \
                -DSYS_HIFI4C0_ITCM_BASE=0x00B80000 \
                -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                -DSYS_HIFI4C0_DTCM_BASE=0x20C80000 \
                -DSYS_HIFI4C0_DTCM_SIZE=0x0 \
                -DSYS_M55C0_AXI_RAM_BASE=0x024C0000 \
                -DSYS_M55C0_AXI_RAM_SIZE=0x180000 \
                -DSYS_M55C1_AXI_RAM_BASE=0x02600000 \
                -DSYS_M55C1_AXI_RAM_SIZE=0x0 \
                -DSYS_M55C2_AXI_RAM_BASE=0x02700000 \
                -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
                -DSYS_M55C3_AXI_RAM_BASE=0x02640000 \
                -DSYS_M55C3_AXI_RAM_SIZE=0x180000 \
                -DSYS_HIFI4C0_AXI_RAM_BASE=0x027C0000 \
                -DSYS_HIFI4C0_AXI_RAM_SIZE=0x0
else
KBUILD_CPPFLAGS += \
                        -DSYS_M55C0_ITCM_BASE=0x01100000 \
                        -DSYS_M55C0_ITCM_SIZE=0x000e0000 \
                        -DSYS_M55C0_DTCM_BASE=0x21000000 \
                        -DSYS_M55C0_DTCM_SIZE=0x00320000 \
                        -DSYS_M55C1_ITCM_BASE=0x01900000 \
                        -DSYS_M55C1_ITCM_SIZE=0x00080000 \
                        -DSYS_M55C1_DTCM_BASE=0x21800000 \
                        -DSYS_M55C1_DTCM_SIZE=0x00100000 \
                        -DSYS_M55C2_ITCM_BASE=0x01D80000 \
                        -DSYS_M55C2_ITCM_SIZE=0x00040000 \
                        -DSYS_M55C2_DTCM_BASE=0x21D00000 \
                        -DSYS_M55C2_DTCM_SIZE=0x00040000 \
                        -DSYS_HIFI4C0_ITCM_SIZE=0x0 \
                        -DSYS_HIFI4C0_DTCM_BASE=0x20b00000 \
                        -DSYS_HIFI4C0_DTCM_SIZE=0x0 \
                        -DSYS_M55C0_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C1_AXI_RAM_BASE=0x02600000 \
                        -DSYS_M55C1_AXI_RAM_SIZE=0x00100000 \
                        -DSYS_M55C2_AXI_RAM_SIZE=0x0 \
                        -DSYS_M55C3_AXI_RAM_BASE=0x02700000 \
                        -DSYS_M55C3_AXI_RAM_SIZE=0x000C0000
endif
#DSP_ALL_TCM_TEST end
