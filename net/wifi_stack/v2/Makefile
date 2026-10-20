cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
#obj-y := $(obj-y:.c=.o)
obj-y :=

ifeq ($(CHIP_HAS_WIFI), 1)
obj-y += drv/
ifeq ($(WIFI_CONN),1)
obj-y += net_al/
obj-y += rtos_al/
else # !WIFI_CONN
ifneq ($(WIFI_RF_TEST_ONLY),1)
obj-y += net_al/
obj-y += wpa_agent/
obj-y += $(WPA_SUPPLICANT_VER)/
ifeq ($(NETWORK_AGENT_SUPPORT),1)
obj-y += net_agent/
endif
endif
obj-y += rtos_al/
endif # WIFI_CONN
endif # CHIP_HAS_WIFI

# Maximum number of Wi-Fi concurrent interfaces, restricted by MACSW.
export WIFI_IFACE_MAX := 4
subdir-ccflags-y += -DWIFI_IFACE_MAX=$(WIFI_IFACE_MAX)

ifeq ($(WIFI_NETBUF_PREALLOC), 1)
ifneq ($(NETBUF_RX_MAX_CNT),)
subdir-ccflags-y += -DNETBUF_RX_MAX_CNT=$(NETBUF_RX_MAX_CNT)
endif
ifneq ($(TCP_OOSEQ_MAX_PBUFS),)
subdir-ccflags-y += -DTCP_OOSEQ_MAX_PBUFS=$(TCP_OOSEQ_MAX_PBUFS)
endif
endif
