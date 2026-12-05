# ---------------------------------------------------
# Multi-Core eXchange Framework (MCX) transports
# ---------------------------------------------------

MCX_DEFAULT_TRANSPORT ?= corebridge

MCX_TRANSPORTS := ipc corebridge

MCX_TRANSPORT_ipc_MACRO_PREFIX         := MCX_IPC
MCX_TRANSPORT_ipc_EXTRA_FIELD          :=
MCX_TRANSPORT_ipc_GLOBAL_ENABLE        := MCX_IPC_TRANSPORT
MCX_TRANSPORT_ipc_MACRO_LIST           := MCX_IPC_MACRO_LIST

MCX_TRANSPORT_corebridge_MACRO_PREFIX  := MCX_COREBRIDGE
MCX_TRANSPORT_corebridge_EXTRA_FIELD   := 1
MCX_TRANSPORT_corebridge_GLOBAL_ENABLE := MCX_COREBRIDGE_TRANSPORT
MCX_TRANSPORT_corebridge_MACRO_LIST    := MCX_COREBRIDGE_MACRO_LIST

MCX_LINKS := \
    BTH_M55|corebridge|APP_RPC_BTH_M55_EN                   \
    BTH_HIFI|ipc,corebridge|APP_RPC_BTH_DSP_EN              \
    BTH_CP_SUBSYS|ipc|-                                     \
    BTH_SENS|corebridge|APP_RPC_MCU_SENSOR_EN               \
    M55_CP_SUBSYS|corebridge|APP_RPC_BTH_M55_EN             \
    M55_HIFI|ipc,corebridge|APP_RPC_M55_DSP_EN              \
    M55_CP_SUBSYS1|ipc,corebridge|APP_RPC_M55_CP_SUBSYS1_EN \
    M55_CP_SUBSYS2|ipc,corebridge|APP_RPC_M55_CP_SUBSYS2_EN
