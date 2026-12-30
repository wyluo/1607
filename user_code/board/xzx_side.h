/* TW24 left / right detection. Board function: always in the main image, not only for the factory test. */
#ifndef __XZX_SIDE_H__
#define __XZX_SIDE_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define XZX_SIDE_LEFT           0
#define XZX_SIDE_RIGHT          1

// GPIO34 (P3_4): 1K to GND on the left board, open on the right one.
// The first call samples the pin for about 50 ms (thread context), later calls return the result.
// A debug build with XZX_FORCE_SIDE=left / right ignores the pin.
uint8_t xzx_side_get(void);

#ifdef __cplusplus
}
#endif

#endif
