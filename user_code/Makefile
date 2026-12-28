# TW24 user code (non-BES), main image only, built when XZX_CODE=1 (config/best1607_ibrt/xzx_cfg.mk)
obj-y := board/ ble_adv/

ifeq ($(XZX_CASE_COMM),1)
obj-y += case_comm/
endif

ifeq ($(XZX_SPP_FACTORY),1)
obj-y += spp_factory/
endif
