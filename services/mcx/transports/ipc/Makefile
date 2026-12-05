obj-y :=

obj-y += mcx_ipc_node.o
obj-y += mcx_ipc_transport.o

node_map_BTH        := mcx_ipc_node_bth.o
node_map_M55        := mcx_ipc_node_m55.o
node_map_HIFI       := mcx_ipc_node_hifi.o
node_map_SENS       := mcx_ipc_node_sens.o
node_map_CP_SUBSYS  := mcx_ipc_node_cp_subsys.o
node_map_CP_SUBSYS1 := mcx_ipc_node_cp_subsys1.o
node_map_CP_SUBSYS2 := mcx_ipc_node_cp_subsys2.o

obj-y += $(node_map_$(MCX_TARGET_NODE))

ifndef node_map_$(MCX_TARGET_NODE)
$(error Unknown MCX_TARGET_NODE value: $(MCX_TARGET_NODE))
endif

ccflags-y += -Iservices/mcx \
             -Iplatform/drivers/hifi4 \
             -Iplatform/drivers/cp_subsys \
             -Iplatform/drivers/cp_subsys1 \
             -Iplatform/drivers/cp_subsys2 \
             -Iapps/cross_core_common \
             -Iapps/dsp_m55 \
             -Iapps/dsp_hifi4 \
             -Iapps/sensorhub
