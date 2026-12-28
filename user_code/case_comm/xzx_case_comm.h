/* TW24 charging case communication over the single wire UART, 115200 8N1.
 * Protocol: xzx_case_proto.h. UART driver: services/communication/communication_svr.cpp.
 */
#ifndef __XZX_CASE_COMM_H__
#define __XZX_CASE_COMM_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifdef XZX_CASE_COMM
// Once, in thread context, after the NV records are loaded
void xzx_case_comm_init(void);
#else
static inline void xzx_case_comm_init(void) {}
#endif

#ifdef __cplusplus
}
#endif

#endif
