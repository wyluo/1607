obj-y := xzx_ble_adv.o

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iplatform/hal \
    -Iplatform/drivers/bt

ifeq ($(XZX_BLE_ADV_PUBLIC),1)
ccflags-y += -DXZX_BLE_ADV_PUBLIC
endif
