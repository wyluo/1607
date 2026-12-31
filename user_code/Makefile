# XZX user code (non-BES), main image only, built when XZX_CODE=1 (config/best1607_ibrt/xzx_cfg.mk)
obj-y := board/ power_on_pairing/ mfb_key/

# Cap sensor debug over SPP for the APK, debug builds only
ifeq ($(CAPSENSOR_SPP_SERVER),1)
obj-y += capsensor_spp/
endif
