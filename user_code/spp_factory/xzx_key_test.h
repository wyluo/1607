/* PWR key test (property 8F): count the presses and keep them away from the normal key handling */
#ifndef __XZX_KEY_TEST_H__
#define __XZX_KEY_TEST_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void xzx_key_test_start(void);          // no effect while running
void xzx_key_test_stop(void);
void xzx_key_test_get(uint8_t out[3]);  // running, pressed now, press count

#ifdef __cplusplus
}
#endif

#endif
