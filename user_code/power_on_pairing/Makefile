obj-y := xzx_power_on_pairing_core.o xzx_power_on_pairing.o

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iplatform/hal \
    -Iservices/norflash_api \
    -Iservices/ota \
    -Iapps/key \
    -Iplatform/drivers/bt \
    -Iapps/main \
    -Iapps/battery \
    -Iapps/factory \
    -Iapps/earbuds/conn \
    -Iservices/ota/bes_ota/inc \
    -Iservices/nv_section/userdata_section \
    -Iservices/nv_section/include

ccflags-y += -DXZX_POWER_ON_PAIRING_SEC=$(XZX_POWER_ON_PAIRING_SEC) \
    -DXZX_POWER_ON_RECONNECT_SEC=$(XZX_POWER_ON_RECONNECT_SEC)
