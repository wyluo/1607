/***************************************************************************
 *
 * Copyright 2015-2026 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#ifdef MCX_COREBRIDGE_BTH_M55
MCX_LINK(MCX_NODE_BTH,  MCX_NODE_M55,       mcx_corebridge_node_ops, mcx_corebridge_transport_ops)
#endif
#ifdef MCX_COREBRIDGE_BTH_HIFI
MCX_LINK(MCX_NODE_BTH,  MCX_NODE_HIFI,      mcx_corebridge_node_ops, mcx_corebridge_transport_ops)
#endif
#ifdef MCX_COREBRIDGE_BTH_SENS
MCX_LINK(MCX_NODE_BTH,  MCX_NODE_SENS,      mcx_corebridge_node_ops, mcx_corebridge_transport_ops)
#endif
#ifdef MCX_COREBRIDGE_M55_HIFI
MCX_LINK(MCX_NODE_M55,  MCX_NODE_HIFI,      mcx_corebridge_node_ops, mcx_corebridge_transport_ops)
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
MCX_LINK(MCX_NODE_M55,  MCX_NODE_CP_SUBSYS,  mcx_corebridge_node_ops, mcx_corebridge_transport_ops)
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
MCX_LINK(MCX_NODE_M55,  MCX_NODE_CP_SUBSYS1, mcx_corebridge_node_ops, mcx_corebridge_transport_ops)
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
MCX_LINK(MCX_NODE_M55,  MCX_NODE_CP_SUBSYS2, mcx_corebridge_node_ops, mcx_corebridge_transport_ops)
#endif

#ifdef MCX_IPC_BTH_HIFI
MCX_LINK(MCX_NODE_BTH,  MCX_NODE_HIFI,      mcx_ipc_node_ops, mcx_ipc_transport_ops)
#endif
#ifdef MCX_IPC_BTH_CP_SUBSYS
MCX_LINK(MCX_NODE_BTH,  MCX_NODE_CP_SUBSYS, mcx_ipc_node_ops, mcx_ipc_transport_ops)
#endif
#ifdef MCX_IPC_M55_HIFI
MCX_LINK(MCX_NODE_M55,  MCX_NODE_HIFI,      mcx_ipc_node_ops, mcx_ipc_transport_ops)
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS1
MCX_LINK(MCX_NODE_M55,  MCX_NODE_CP_SUBSYS1, mcx_ipc_node_ops, mcx_ipc_transport_ops)
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS2
MCX_LINK(MCX_NODE_M55,  MCX_NODE_CP_SUBSYS2, mcx_ipc_node_ops, mcx_ipc_transport_ops)
#endif
