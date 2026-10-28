#ifndef __HRP_H__
#define __HRP_H__

#include <stdint.h>
#include <stdbool.h>
#include <bt.h>

#define HRP_SERVICE_UUID            0x180D
#define HRP_CHAR_MEAS_UUID          0x2A37
#define HRP_CHAR_BODY_LOC_UUID      0x2A38
#define HRP_CHAR_CTRL_POINT_UUID    0x2A39
#define HRP_DESC_CCCD_UUID          0x2902

#define HRP_NTF_EN                            (0x01)
#define HRP_IND_EN                            (0x02)

#define HRP_MAX_RR_INTERVAL         (4)

#define HRP_FLAG_HR_VALUE_FORMAT    (1 << 0)
#define HRP_FLAG_CONTACT_DETECTED   (1 << 1)
#define HRP_FLAG_CONTACT_SUPPORT    (1 << 2)
#define HRP_FLAG_NRG_EXP_PRSNT      (1 << 3)
#define HRP_FLAG_RR_INTVL_PRSNT     (1 << 4)

#define HRP_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS

typedef enum
{
    HRP_SENS_LOC_OTHER       = 0,
    HRP_SENS_LOC_CHEST       = 1,
    HRP_SENS_LOC_WRIST       = 2,
    HRP_SENS_LOC_FINGER      = 3,
    HRP_SENS_LOC_HAND        = 4,
    HRP_SENS_LOC_EAR_LOBE    = 5,
    HRP_SENS_LOC_FOOT        = 6,
    HRP_SENS_LOC_RFU         = 7,
    HRP_SENS_LOC_MAX,
} HRPC_SENS_LOC_E;

typedef struct
{
    /// Flag
    uint8_t  flags;
    /// Heart Rate Measurement Value
    uint16_t heart_rate;
    /// Energy Expended
    uint16_t energy_expended;
    /// RR-Interval numbers (max 4)
    uint8_t  nb_rr_interval;
    /// RR-Intervals
    uint16_t rr_intervals[HRP_MAX_RR_INTERVAL];
} hrp_meas_t;


#endif //__HRP_H__