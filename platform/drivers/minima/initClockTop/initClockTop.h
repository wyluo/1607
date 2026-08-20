#ifndef INIT_CLOCK_TOP_H_INCLUDED
#define INIT_CLOCK_TOP_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

// Clock top settings
#define MINIMA_BYPASS      0
#define MINIMA_180DEG      1
#define MINIMA_FCLK_ENABLE 0

void config_Clocktop(uint32_t bypass, uint32_t ext180_sel, uint32_t fclk_enable);

#define CLKTOP_CTRL_REG (*(volatile struct clktop_control_reg *) 0x500000e0)

#ifdef __cplusplus
}
#endif

#endif
