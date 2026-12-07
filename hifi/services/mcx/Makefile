obj-y :=

obj-y += mcx.o
obj-y += mcx_node.o
obj-y += mcx_transport.o
obj-y += mcx_utils.o
obj-y += mcx_example.o

ifeq ($(MCX_COREBRIDGE_TRANSPORT),1)
obj-y += transports/corebridge/
ccflags-y += -Iservices/mcx/transports/corebridge \
             -DMCX_COREBRIDGE_TRANSPORT

subdir-ccflags-y += $(foreach core_macro,$(MCX_COREBRIDGE_MACRO_LIST),\
    $(if $(filter 1,$($(core_macro))),-D$(core_macro),))
endif

ifeq ($(MCX_IPC_TRANSPORT),1)
obj-y += transports/ipc/
ccflags-y += -Iservices/mcx/transports/ipc \
             -DMCX_IPC_TRANSPORT

subdir-ccflags-y += $(foreach core_macro,$(MCX_IPC_MACRO_LIST),\
    $(if $(filter 1,$($(core_macro))),-D$(core_macro),))
endif

ifeq ($(MCX_VERBOSE_TRACE),1)
ccflags-y += -DMCX_VERBOSE_TRACE=1
endif

ifneq ($(MCX_THREAD_STACK_SIZE),)
ccflags-y += -DMCX_THREAD_STACK_SIZE=$(MCX_THREAD_STACK_SIZE)
endif

ccflags-y += -DMCX_LOCAL_NODE=MCX_NODE_$(MCX_TARGET_NODE)

ccflags-y += -Iservices/mcx/transports \
             -Iutils/heap \
             -Iutils/hwtimer_list
