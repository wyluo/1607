#include <stdio.h>
#include "initClockTop.h"

// CLKTOP control register
struct clktop_control_reg
{
    uint32_t minima_bypass        :  1;
    uint32_t minima_extend_180deg :  1;
    uint32_t minima_enable_fclk   :  1;
    uint32_t reserved             : 29;
};
typedef struct clktop_control_reg clktop_control;


// clk_top bypass should always be active before modifying extend_180deg.
// Updating all register bits with single write can cause extend_180deg
// to change while bypass is low.
#define CLKTOP_SAFE_CONFIG(bypass, extend_180deg, enable_fclk) do {     \
        if (!CLKTOP_CTRL_REG.minima_bypass)                             \
        {                                                               \
            CLKTOP_CTRL_REG.minima_bypass = bypass;                     \
            CLKTOP_CTRL_REG.minima_extend_180deg = extend_180deg;       \
            CLKTOP_CTRL_REG.minima_enable_fclk = enable_fclk;           \
        }                                                               \
        else {                                                          \
            CLKTOP_CTRL_REG.minima_extend_180deg = extend_180deg;       \
            CLKTOP_CTRL_REG.minima_enable_fclk = enable_fclk;           \
            CLKTOP_CTRL_REG.minima_bypass = bypass;                     \
        }                                                               \
    } while(0)


// Clock top configuration
void config_Clocktop(uint32_t bypass, uint32_t ext180_sel, uint32_t fclk_enable)
{
    CLKTOP_SAFE_CONFIG(bypass, ext180_sel, fclk_enable);
}

