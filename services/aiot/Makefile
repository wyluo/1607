cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=

ifeq ($(AIOT_LFS_EN),1)
obj-y += littlefs/
endif # AIOT_LFS_EN
ifeq ($(AIOT_FATFS_EN),1)
obj-y += ../../services/fs/
endif # AIOT_FATFS_EN
ifeq ($(AIOT_VFS_EN),1)
obj-y += vfs/
endif # AIOT_VFS_EN

ifeq ($(AIOT_FACTORY_EN),1)
obj-y += factory/
endif

ifeq ($(ALSA_EN), 1)
obj-y += alsa_adapter/
endif

ifeq ($(LPLAYER_EN), 1)
obj-y += lplayer/
endif

ifeq ($(AIOT_CODEC_EN), 1)
obj-y += codec/
endif

ifeq ($(CHIP_OCD), 1)
obj-y += ocd/
endif

ifeq ($(BT_RPC_EN), 1)
obj-y += bt_rpc/
endif

ifeq ($(NET_LWIP_SUPPORT),1)
ifeq ($(UTILS_ESHELL_EN),1)
ifeq ($(NET_APP_SUPPORT), 1)
obj-y += net_app/
endif
endif
endif

ifeq ($(SYS_TIME_SUPPORT),1)
obj-y += sys_time/
endif

ifeq ($(A7_DSP_ENABLE),1)
obj-y += a7_dsp/
obj-y += transq_msg/
endif

ifeq ($(BT_NATIVE_SUPPORT),1)
obj-y += bt_app/
endif

ifeq ($(VOICE_DETECTOR_EN), 1)
obj-y += hw_vad/
endif

ifeq ($(NET_UNIT_SOCKET_TEST),1)
obj-y += wifi_unit_test/test_socket/
endif

ifeq ($(BWIFI_UNIT_TEST),1)
obj-y += wifi_unit_test/test_bwifi_interface/
endif

ifeq ($(CP_ENABLE),1)
obj-y += cp_server/
endif

ifeq ($(OPENAI_SUPPORT),1)
obj-y += openai/
endif

ifeq ($(WIFI_NET_TOOL_SUPPORT),1)
obj-y += net_test_tool/
endif

ifeq ($(NET_LWIP_IPV6_SUPPORT),1)
obj-y += wifi_unit_test/ipv6/
endif

ifeq ($(MEDIA_SOURCE_SUPPORT),1)
obj-y += media_source/
endif

ifeq ($(MCU_DSP),1)
obj-y += mcu_dsp/
endif

ifeq ($(USER_OTP_APP_EN), 1)
obj-y += user_otp_app/
endif

ifeq ($(AIOT_WIFI_TWS_ENABLE),1)
obj-y += wifi_tws/
endif