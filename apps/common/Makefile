cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

obj-y += ../cross_core_common/

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iplatform/drivers/ana \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iinclude

ifeq ($(NO_WDT),1)
CFLAGS_app_watchdog.o += -DNO_WDT
endif

ifeq ($(NO_WDT_TIMER),1)
CFLAGS_app_watchdog.o += -DNO_WDT_TIMER
endif

ifneq ($(APP_THREAD_STACK_SIZE),)
CFLAGS_app_thread.o += -DAPP_THREAD_STACK_SIZE=$(APP_THREAD_STACK_SIZE)
endif

ifeq ($(APP_UART_MODULE),1)
obj-y += uart_dma/
endif

ifeq ($(APP_UART_BRIDGE_MODULE),1)
obj-y += uart_bridge/
endif

ifneq ($(HCI_BRIDGE_MODE),0)
obj-y += hci_bridge/
endif

ifeq ($(AUDIO_DEBUG_CMD),1)
CFLAGS_app_trace_rx.o += -DAUDIO_DEBUG_CMD
endif

ifneq ($(APP_DEBUG_TOOL),)
CFLAGS_app_trace_rx.o += -DAUDIO_DEBUG_CMD
endif

ifneq ($(DEBUG_PORT),)
subdir-ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(IRQ_INFO_TRC),1)
ccflags-y += -DIRQ_INFO_TRC
endif

ifeq ($(RTX_THREAD_INFO_TRC),1)
ccflags-y += -DRTX_THREAD_INFO_TRC
ccflags-y += -Irtos/rtx5/
endif

ifneq ($(APP_TRACE_RX_HEAP_SIZE),)
CFLAGS_app_trace_rx.o += -DAPP_TRACE_RX_HEAP_SIZE=$(APP_TRACE_RX_HEAP_SIZE)
endif
