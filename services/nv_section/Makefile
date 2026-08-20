obj-y := aud_section/
obj-y += customparam_section/
obj-y += log_section/
obj-y += factory_section/
obj-y += userdata_section/

ifeq ($(WIFI_SECTION_ENABLED),1)
ccflags-y += -DWIFI_SECTION_ENABLED
obj-y += wifi_section/
endif