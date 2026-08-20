#ifndef __BATT_H__
#define __BATT_H__

#include <stdint.h>
#include <stdbool.h>
#include <bt.h>

#define BATT_SERVICE_UUID        0x180F
#define BATT_CHAR_LEVEL_UUID     0x2A19
#define BATT_DESC_CCCD_UUID      0x2902

#define BATT_NTF_EN                            (0x01)
#define BATT_IND_EN                            (0x02)


#define BATT_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS

#endif //__BATT_H__