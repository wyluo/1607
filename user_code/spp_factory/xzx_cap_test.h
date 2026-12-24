/* Cap sensor tests (properties 8B, 8C). Plain C, also built on the host.
 * TW24: PAD0/REF0 = CHAN0/CHAN2, PAD1/REF1 = CHAN1/CHAN3.
 */
#ifndef __XZX_CAP_TEST_H__
#define __XZX_CAP_TEST_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define XZX_CAP_CH_NUM          4
#define XZX_CAP_PAD_NUM         2
#define XZX_CAP_FRAMES          10

void xzx_cap_clear_start(void);                 // no effect while running
bool xzx_cap_diff_start(void);                  // false: do the clear test first
uint8_t xzx_cap_clear_get(uint8_t *out);        // 1 byte, 33 when finished
uint8_t xzx_cap_diff_get(uint8_t *out);         // 1 byte, 49 when finished

#ifdef __cplusplus
}
#endif

#endif
