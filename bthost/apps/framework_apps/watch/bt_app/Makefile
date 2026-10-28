MAKEFILE_PATH := $(abspath $(lastword $(MAKEFILE_LIST)))
CUR_DIR := $(dir $(MAKEFILE_PATH))

CSRCS += main.c
CSRCS += le_scanner/scanner_module.c
CSRCS += le_scanner/scanner.c

MODULE = $(CONFIG_BT_APPS)

APP_FLAGS :=

CSRCS += bt_basic_func/bt_basic_module.c

CONFIG_BT_MODULE_AMS    ?=y
CONFIG_BT_MODULE_BATT   ?=y
CONFIG_BT_MODULE_DIS    ?=y
CONFIG_BT_MODULE_ANCC   ?=y
CONFIG_BT_MODULE_CPPC   ?=y
CONFIG_BT_MODULE_CSCPC  ?=y
CONFIG_BT_MODULE_HRP    ?=y

ifneq ($(CONFIG_BT_MODULE_AMS),)
CSRCS += bt_ams/ams_module.c
CSRCS += bt_ams/amsc.c
APP_FLAGS += -DCONFIG_BT_MODULE_AMS
endif

ifneq ($(CONFIG_BT_MODULE_BATT),)
CSRCS += le_batt/batt_module.c
CSRCS += le_batt/battc.c
CSRCS += le_batt/batts.c
APP_FLAGS += -DCONFIG_BT_MODULE_BATT
endif

ifneq ($(CONFIG_BT_MODULE_HRP),)
CSRCS += le_hrp/hrp_module.c
CSRCS += le_hrp/hrpc.c
CSRCS += le_hrp/hrps.c
APP_FLAGS += -DCONFIG_BT_MODULE_HRP
endif

ifneq ($(CONFIG_BT_MODULE_DIS),)
CSRCS += le_dis/dis_module.c
CSRCS += le_dis/disc.c
CSRCS += le_dis/diss.c
APP_FLAGS += -DCONFIG_BT_MODULE_DIS
endif

ifneq ($(CONFIG_BT_MODULE_ANCC),)
CSRCS += le_ancc/ancc_module.c
CSRCS += le_ancc/ancc.c
APP_FLAGS += -DCONFIG_BT_MODULE_ANCC
endif

ifneq ($(CONFIG_BT_MODULE_SPP),)
CSRCS += bt_spp/spp_module.c
CSRCS += bt_spp/bt_app_spp.c
APP_FLAGS += -DCONFIG_BT_MODULE_SPP
endif

ifneq ($(CONFIG_BT_MODULE_CPPC),)
CSRCS += le_cppc/cpp_module.c
CSRCS += le_cppc/cppc.c
APP_FLAGS += -DCONFIG_BT_MODULE_CPPC
endif

ifneq ($(CONFIG_BT_MODULE_CSCPC),)
CSRCS += le_cscpc/cscp_module.c
CSRCS += le_cscpc/cscpc.c
APP_FLAGS += -DCONFIG_BT_MODULE_CSCPC
endif

CSRCS := $(addprefix $(CUR_DIR),$(CSRCS))


CSRCS := $(wildcard $(CSRCS))
CSRCS := $(patsubst $(CUR_DIR)%,%, $(CSRCS))


obj_c := $(CSRCS)
subdir-ccflags-y += $(APP_FLAGS)
subdir-ccflags-y += -Iservices/nv_section/factory_section

obj-y += $(obj_c:.c=.o)
