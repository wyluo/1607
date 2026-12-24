/* TW24 factory test: the only header BES files include for it (inside #ifdef XZX_CODE).
 * XZX_SPP_FACTORY is defined for the main image only, other build stages get empty hooks.
 */
#ifndef __XZX_HOOK_H__
#define __XZX_HOOK_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef XZX_SPP_FACTORY
// Once, in thread context, after the BT host is ready
void xzx_factory_init(void);
// Every key event, may be IRQ context. true: swallow the event (PWR key test is running).
bool xzx_key_event_hook(uint32_t code, uint8_t event);
// Every cap sensor frame, sdm values of CHAN0..3
void xzx_cap_frame_hook(const uint32_t *sdm, uint32_t ch_num);
// A2DP EQ chain, read by the audio thread
bool xzx_eq_bypass_is_on(void);
#else
static inline void xzx_factory_init(void) {}
static inline bool xzx_key_event_hook(uint32_t code, uint8_t event) { return false; }
static inline void xzx_cap_frame_hook(const uint32_t *sdm, uint32_t ch_num) {}
static inline bool xzx_eq_bypass_is_on(void) { return false; }
#endif

#ifdef __cplusplus
}
#endif

#endif
