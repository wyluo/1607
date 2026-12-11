
ifeq ($(DSP_ALL_TCM_TEST),1)
KBUILD_CPPFLAGS += \
                -DHIFI4_ITCM_SIZE=0x000C0000 \
                -DHIFI4_DTCM_SIZE=0x00140000 \
                -DM55_ITCM_SIZE=0 \
                -DM55_DTCM_SIZE=0

else ifeq ($(M55_ALL_TCM_TEST),1)
KBUILD_CPPFLAGS +=      -DHIFI4_ITCM_SIZE=0 \
                        -DHIFI4_DTCM_SIZE=0 \
                        -DM55_ITCM_SIZE=0x60000 \
                        -DM55_DTCM_SIZE=0x1A0000 \
                        -DM55_SYS_RAM_SIZE=0 \
                        -DBTHC0_RAM_SIZE=0xE0000

else ifeq ($(GRAPHIC_TEST),1)
KBUILD_CPPFLAGS += \
                -DM55_ITCM_SIZE=0x00020000 \
                -DM55_DTCM_SIZE=0x001e0000 \
                -DHIFI4_ITCM_SIZE=0x00000000 \
                -DHIFI4_DTCM_SIZE=0x00000000
else ifeq ($(U55_SRAM_TEST),1)
KBUILD_CPPFLAGS += \
                -DHIFI4_ITCM_SIZE=0x00000 \
                -DHIFI4_DTCM_SIZE=0x00000 \
                -DM55_ITCM_SIZE=0x60000 \
                -DM55_DTCM_SIZE=0x140000 \
                -DM55_ITCM_BASE=0x00040000 \
                -DM55_DTCM_BASE=0x20000000 \
                -DBTHC1_RAM_SIZE=0x00000
else ifeq ($(PT_APP),1)
KBUILD_CPPFLAGS += \
                -DHIFI4_ITCM_SIZE=0x20000 \
                -DHIFI4_ITCM_BASE=0x008a0000 \
                -DM55_ITCM_BASE=0x00040000 \
                -DM55_ITCM_SIZE=0xa0000 \
                -DM55_DTCM_BASE=0x200C0000 \
                -DM55_DTCM_SIZE=0x00020000 \
                -DHIFI4_DTCM_BASE=0x20800000 \
                -DHIFI4_DTCM_SIZE=0xC0000
else ifeq ($(M55C0_MAIN_RAM_USE_SYS_RAM),1)
KBUILD_CPPFLAGS += \
                -DHIFI4_ITCM_SIZE=0x00000 \
                -DHIFI4_DTCM_SIZE=0x00000 \
                -DM55_ITCM_SIZE=0x80000 \
                -DM55_DTCM_SIZE=0x140000 \
                -DM55_ITCM_BASE=0x00040000 \
                -DM55_DTCM_BASE=0x20040000 \
                -DM55_SYS_RAM_BASE=0x203C0000 \
                -DM55_SYS_RAM_SIZE=0x40000
else ifeq ($(BTWATCH),1)
KBUILD_CPPFLAGS += \
                -DM55_ITCM_BASE=0x00040000 \
                -DM55_ITCM_SIZE=0x00040000 \
                -DM55_DTCM_BASE=0x200C0000 \
                -DM55_DTCM_SIZE=0x000A0000 \
                -DHIFI4_ITCM_BASE=0x00840000 \
                -DHIFI4_ITCM_SIZE=0x00060000 \
                -DHIFI4_DTCM_BASE=0x20800000 \
                -DHIFI4_DTCM_SIZE=0x000C0000 \
                -DSENS_RAM_SIZE=0x100000 \
                -DBTH_RAM_SIZE=0xE0000
else ifeq ($(MEMMAP_CMD_01),1)
KBUILD_CPPFLAGS += \
                -DM55_ITCM_BASE=0x00040000 \
                -DM55_ITCM_SIZE=0x60000 \
                -DM55_DTCM_BASE=0x20100000 \
                -DM55_DTCM_SIZE=0xA0000 \
                -DHIFI4_ITCM_BASE=0x00800000 \
                -DHIFI4_ITCM_SIZE=0x0 \
                -DHIFI4_DTCM_BASE=0x20800000 \
                -DHIFI4_DTCM_SIZE=0x40000 \
                -DM55_SYS_RAM_BASE=0x20300000 \
                -DM55_SYS_RAM_SIZE=0x60000 \
                -DHIFI4_SYS_RAM_BASE=0x20360000 \
                -DHIFI4_SYS_RAM_SIZE=0x60000 \
                -DBTHC0_RAM_BASE=0x20600000 \
                -DBTHC0_RAM_SIZE=0x140000 \
                -DBTHC1_EXTRA_RAM_BASE=0x207E0000 \
                -DBTHC1_EXTRA_RAM_SIZE=0x00020000 \
                -DBTHC1_RAM_BASE=0x20740000 \
                -DBTHC1_RAM_SIZE=0x60000
else
KBUILD_CPPFLAGS += \
                -DHIFI4_ITCM_SIZE=0x40000 \
                -DHIFI4_DTCM_SIZE=0xC0000 \
                -DM55_ITCM_SIZE=0x40000 \
                -DM55_DTCM_SIZE=0xA0000 \
                -DM55_ITCM_BASE=0x000A0000 \
                -DM55_DTCM_BASE=0x200C0000 \
                -DM55_SYS_RAM_SIZE=0x20000 \
                -DBTHC0_RAM_SIZE=0x100000
endif
