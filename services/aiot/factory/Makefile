cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=

ifneq ($(filter 1,$(WIFI_HOST_RPMSG) $(SDIO_WIFI_HOST)),1)
obj-y += factory_user_api.o
endif

ifeq ($(FHOST_MASTER),1) #fhost master
ifeq ($(UTILS_ESHELL_EN),1)
obj-y += fhost_master/
endif
else ifeq ($(filter 1,$(FHOST_DEVICE) $(WIFI_CONN)),1) # fhost device or linux conn
obj-y += fhost_device/
else # fhost stand alone
ifeq ($(UTILS_ESHELL_EN),1)
obj-y += fhost_master/
endif
obj-y += fhost_device/
endif #FHOST_MASTER

subdir-ccflags-y += \
	-Iservices/aiot/factory/ \
	-Iservices/nv_section/factory_section/ \
	-Iservices/nv_section/userdata_section \
	-Iutils/crc/ \
	-Iutils/kfifo/ \
	-Iplatform/drivers/ana/ \
	-Iplatform/drivers/ana/$(CHIP) \
	-Iplatform/drivers/wifi/$(CHIP)/ \
	-Iservices/norflash_api/ \
	-Inet/wifi/ \
	-Inet/utils/ \
	-Iutils/hexdump
