#  ===============================================================
#  |                      MEM_CFG_OPT table                      |
#  ===============================================================
#  | OPT  |  CHIP   | MCUC0 | MCUC1 | Detail                     |
#  |------+---------+-------+-------+----------------------------|
#  |OPT_C | 2700IMP |   /   |   /   | Custom configuration       |
#  |OPT_1 | 2700IMP |  on   |  on   | Memcfg with co-processor   |
#  |OPT_2 | 2700IMP |  on   |  off  | Memcfg without co-processor|
#  ===============================================================

#    MCU Domain
# RAM0_BASE 0x20000000 +----------+
#            RAM0      |0x00020000|
# RAM1_BASE 0x20020000 +----------+
#            RAM1      |0x00020000|
# RAM2_BASE 0x20040000 +----------+
#            RAM2      |0x00020000|
# RAM3_BASE 0x20060000 +----------+
#            RAM3      |0x00040000|
# RAM4_BASE 0x200A0000 +----------+
#            RAM4      |0x00040000|
# RAM5_BASE 0x200E0000 +----------+
#            RAM5      |0x00040000|
# RAM6_BASE 0x20120000 +----------+
#            RAM6      |0x00030000|
#           0x20150000 +----------+

# =========================
# Memory Configuration
# =========================
ifeq ($(MEM_CFG_OPT), OPT_C)
ifeq ($(MEM_CFG_NAME),)
$(error "`MEM_CFG_OPT' in CUST mode, need `MEM_CFG_NAME'")
endif
include $(srctree)/config/$(CHIP)/$(MEM_CFG_NAME).mk
else ifeq ($(MEM_CFG_OPT), OPT_1)
# MCUC1: RAM0 ~ RAM2
# MCUC0: RAM3 ~ RAM6
KBUILD_CPPFLAGS += \
    -DRAMCP_SUBSYS_SIZE=\(RAM3_BASE-RAM0_BASE\)
else ifeq ($(MEM_CFG_OPT), OPT_2)
# MCUC1: NO Memory
# MCUC0: RAM0 ~ RAM6
KBUILD_CPPFLAGS += \
    -DRAMCP_SUBSYS_SIZE=0
endif

# =========================
# RAM REGION
# =========================
ifneq ($(RAM_REGION_OFFSET),)
    KBUILD_CPPFLAGS +=  -DRAM_REGION_OFFSET=$(RAM_REGION_OFFSET)
endif

ifneq ($(RAM_REGION_SIZE),)
    KBUILD_CPPFLAGS +=  -DRAM_REGION_SIZE=$(RAM_REGION_SIZE)
endif

ifneq ($(RAMX_REGION_OFFSET),)
    KBUILD_CPPFLAGS +=  -DRAMX_REGION_OFFSET=$(RAMX_REGION_OFFSET)
endif

ifneq ($(RAMX_REGION_SIZE),)
    KBUILD_CPPFLAGS +=  -DRAMX_REGION_SIZE=$(RAMX_REGION_SIZE)
endif

ifneq ($(RAM_NC_BASE),)
    KBUILD_CPPFLAGS +=  -DRAM_NC_BASE=$(RAM_NC_BASE)
endif

ifneq ($(RAM_NC_SIZE),)
    KBUILD_CPPFLAGS +=  -DRAM_NC_SIZE=$(RAM_NC_SIZE)
endif
