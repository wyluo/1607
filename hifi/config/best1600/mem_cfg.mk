
#DSP_ALL_TCM_TEST start
ifeq ($(DSP_ALL_TCM_TEST),1)
KBUILD_CPPFLAGS +=      -DHIFI4_ITCM_SIZE=0x000C0000 \
                        -DHIFI4_DTCM_SIZE=0x00140000 \
                        -DM55_ITCM_SIZE=0 \
                        -DM55_DTCM_SIZE=0
else ifeq ($(BTWATCH), 1)
KBUILD_CPPFLAGS += \
                        -DM55_ITCM_SIZE=0x00020000 \
                        -DM55_DTCM_SIZE=0x00180000 \
                        -DHIFI4_ITCM_BASE=0x00820000 \
                        -DHIFI4_ITCM_SIZE=0x00020000 \
                        -DHIFI4_DTCM_BASE=0x20980000 \
                        -DHIFI4_DTCM_SIZE=0x00040000 \
                        -DHIFI4_PSRAM_BASE=0x3C000000 \
                        -DHIFI4_PSRAM_SIZE=0x100000
else ifeq ($(MAIN_RAM_USE_SYS_RAM), 1)
KBUILD_CPPFLAGS +=      -DHIFI4_ITCM_SIZE=0x00000 \
                        -DHIFI4_DTCM_SIZE=0x00000 \
                        -DM55_ITCM_SIZE=0x80000 \
                        -DM55_DTCM_SIZE=0x140000 \
                        -DM55_ITCM_BASE=0x00040000 \
                        -DM55_DTCM_BASE=0x20040000 \
                        -DHIFI4_SYS_RAM_BASE=0x203C0000 \
                        -DHIFI4_SYS_RAM_SIZE=0x40000

KBUILD_CPPFLAGS +=      -DMAIN_RAM_USE_SYS_RAM
else
KBUILD_CPPFLAGS += \
                        -DHIFI4_ITCM_SIZE=0x60000 \
                        -DHIFI4_DTCM_SIZE=0xC0000 \
                        -DM55_ITCM_SIZE=0x40000 \
                        -DM55_DTCM_SIZE=0xA0000 \
                        -DM55_ITCM_BASE=0x000A0000 \
                        -DM55_DTCM_BASE=0x200C0000
endif
#DSP_ALL_TCM_TEST end

#DSP_LOGIC_SROM_BASE_OFFSET = DSP_LOGIC_SROM_BASE - FLASH_BASE
DSP_LOGIC_SROM_BASE_OFFSET ?= 0x50000
KBUILD_CPPFLAGS += -DDSP_LOGIC_SROM_BASE_OFFSET=$(DSP_LOGIC_SROM_BASE_OFFSET)
