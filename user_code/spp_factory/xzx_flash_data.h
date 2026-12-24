/* TW24 flash sections (scripts/link/tail_section.lds.S, sizes in config/best1607_ibrt/xzx_cfg.mk):
 *   xzx_user_data     4K main + 4K backup: settings that "exit factory" puts back to default
 *   xzx_factory_data  4K: SN, color, license key; never erased by OTA or "exit factory"
 * Thread context only (flash erase / write).
 */
#ifndef __XZX_FLASH_DATA_H__
#define __XZX_FLASH_DATA_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define XZX_SN_LEN              7

void xzx_flash_data_init(void);

// Never written: 7 x FF
void xzx_factory_data_get_sn(uint8_t sn[XZX_SN_LEN]);
bool xzx_factory_data_set_sn(const uint8_t sn[XZX_SN_LEN]);

// true: the PWR key may enter DUT mode. Default false.
bool xzx_user_data_get_key_dut_enable(void);
bool xzx_user_data_set_key_dut_enable(bool enable);
bool xzx_user_data_reset(void);

#ifdef __cplusplus
}
#endif

#endif
