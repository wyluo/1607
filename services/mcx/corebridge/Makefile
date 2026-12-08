<<<<<<< HEAD   (918ebbceef9134fc987d2641d1fe22c4de673ff3 update build_1702_cmd_01.sh:BLE_CONNECTION_MAX=3)
obj-y :=

obj-y += mcx_corebridge_node.o
obj-y += mcx_corebridge_transport.o

node_map_BTH        := mcx_corebridge_node_bth.o
node_map_M55        := mcx_corebridge_node_m55.o
node_map_HIFI       := mcx_corebridge_node_hifi.o
node_map_SENS       := mcx_corebridge_node_sens.o
node_map_CP_SUBSYS  := mcx_corebridge_node_cp_subsys.o
node_map_CP_SUBSYS1 := mcx_corebridge_node_cp_subsys1.o
node_map_CP_SUBSYS2 := mcx_corebridge_node_cp_subsys2.o

obj-y += $(node_map_$(MCX_TARGET_NODE))

ifndef node_map_$(MCX_TARGET_NODE)
$(error Unknown MCX_TARGET_NODE value: $(MCX_TARGET_NODE))
endif

ccflags-y += -Iservices/mcx \
             -Iapps/cross_core_common \
             -Iapps/dsp_m55 \
             -Iapps/dsp_hifi4 \
             -Iapps/sensorhub \
             -Iapps/app_rpc \
             -Iapps/app_rpc/rpc_bth_dsp \
             -Iapps/app_rpc/rpc_m55_dsp

ccflags-y += -Iservices/corebridge \
             -Iservices/corebridge/rpc_m55_dsp \
             -Iservices/corebridge/rpc_bth_dsp \
             -Iplatform/drivers/hifi4
=======
>>>>>>> CHANGE (0c240ce7ad09b625d41dfd564b8010b3fd31c966 <mcx>(fix): update mcx to version 1.4.1)
