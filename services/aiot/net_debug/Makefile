cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

ifeq ($(ADHOC_MODE_SUPPORT), 1)
subdir-ccflags-y += -Inet/wifi/wifi_adhoc/
endif

ifeq ($(P2P_MODE_SUPPORT), 1)
ccflags-y += -Inet/wifi/wifi_p2p
endif

ifeq ($(WIFI_STA_AUX_SUPPORT),1)
subdir-ccflags-y += -Inet/wifi/wifi_sta_aux
endif

ifneq ($(WIFI_PEER_STA_MAX),)
LINKINFO_STA_MAX := $(WIFI_PEER_STA_MAX)
else
LINKINFO_STA_MAX := 10
endif

ifeq ($(WIFI_LP_DBG_INFO), 1)
subdir-ccflags-y += -DWIFI_LP_DBG_INFO
endif

ifeq ($(WIFI_RATE_STATS_ENABLE), 1)
subdir-ccflags-y += -DWIFI_RATE_STATS_ENABLE
endif

ifneq ($(WIFI_LINKINFO_PRINT_INTV),)
subdir-ccflags-y += -DWIFI_LINKINFO_PRINT_INTV=$(WIFI_LINKINFO_PRINT_INTV)
endif

subdir-ccflags-y += -DLINKINFO_STA_MAX=$(LINKINFO_STA_MAX)


obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
