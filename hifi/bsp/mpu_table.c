
#include <xtensa/hal.h>
#include <xtensa/core-macros.h>
#include "plat_addr_map.h"

#if (XCHAL_HAVE_HIFI5) && !defined(XTENSA_L2CC_ENABLE)
XTHAL_L2_SETUP(0x22800000, 0, 0);
#endif

#if defined (__cplusplus)
extern "C"
#endif

const struct xthal_MPU_entry
__xt_mpu_init_table[] __attribute__((section(".ResetHandler.text"))) = {
#if defined(SIMULATION)
  XTHAL_MPU_ENTRY(0x00000000, 1, XTHAL_AR_RWXrwx, XTHAL_MEM_DEVICE), // unused
#else
  MPU_INIT_TABLE
#endif
};

#if defined (__cplusplus)
extern "C"
#endif
const unsigned int
__xt_mpu_init_table_size __attribute__((section(".ResetHandler.text"))) = sizeof(__xt_mpu_init_table)/sizeof(__xt_mpu_init_table[0]);

#if defined (__cplusplus)
extern "C"
#endif
const unsigned int
__xt_mpu_init_cacheadrdis __attribute__((section(".ResetHandler.text"))) =
#if defined(MPU_INIT_CACHEADRDIS)
    MPU_INIT_CACHEADRDIS;
#elif defined(CHIP_BEST1600)
    0xFD; //0x20000000-0x3FFFFFFF
#elif defined(CHIP_BEST1605)
    0xE4; //0x00000000-0x1FFFFFFF 0x20000000-0x3FFFFFFF 0x60000000-0x7FFFFFFF 0x80000000-0x9FFFFFFF
#elif defined(CHIP_BEST1700)
    0xFE; //0x00000000-0x1FFFFFFF
#else
    0xFC; //0x00000000-0x1FFFFFFF 0x20000000-0x3FFFFFFF
#endif

#if defined (__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
#include <assert.h>
static_assert(sizeof(__xt_mpu_init_table)/sizeof(__xt_mpu_init_table[0]) == sizeof(__xt_mpu_init_table)/sizeof(__xt_mpu_init_table[0]), "Incorrect MPU table size");

static_assert(sizeof(__xt_mpu_init_table)/sizeof(__xt_mpu_init_table[0]) <= XCHAL_MPU_ENTRIES, "MPU table too large");
#endif

