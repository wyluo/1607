/*
 * lhdcv5_util_mcu_parse.h
 *
 */
#ifndef LHDCV5_UTIL_PARSE_H
#define LHDCV5_UTIL_PARSE_H

#include <stdbool.h>
#include <stdint.h>
/*PLAT_BES*/
//#include "bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

/*PLAT_BES*/
//#ifndef A2DP_LHDC_ON
//typedef struct bes_bt_local_info_t{
//    uint8_t bt_addr[BTIF_BD_ADDR_SIZE];
//    const char *bt_name;
//    uint8_t bt_len;
//    uint8_t ble_addr[BTIF_BD_ADDR_SIZE];
//    const char *ble_name;
//    uint8_t ble_len;
//}bes_bt_local_info;
//typedef int (*LHDC_GET_BT_INFO)(bes_bt_local_info * bt_info);
//#endif

typedef struct _lhdcv5_frame_Info {
    uint32_t frame_len;
    uint32_t reserved1;
    uint32_t reserved2;
} lhdcv5_frame_Info_t;


/**
 *  Define return value
 */
#define LHDCV5_UTIL_SUCCESS 0 
#define LHDCV5_UTIL_ERROR_NO_INIT -1
#define LHDCV5_UTIL_ERROR_PARAM -2
#define LHDCV5_UTIL_ERROR -3
#define LHDCV5_UTIL_ERROR_WRONG_DEC -10

#define LHDCV5_SEL_LHDCV5_ON      			((uint32_t)(0x01 << 4))
#define LHDCV5_SEL_LHDCV5_LOSSLESS_ON		((uint32_t)(0x01 << 5))
#define LHDCV5_SEL_LHDCV5_LITE				((uint32_t)(0x01 << 6))

/**
 *  @brief Get lhdcv5 frame information
 *  @param frameData, [in] Pointer of encoded frame data
 *  @param frameDataLen, [in] The information of encoded frame data
 *  @param frameInfo, [out] The information of encoded frame data
 *  @return return value
 */
int32_t lhdcv5_util_mcu_fetch_frame_info(uint8_t *frameData, uint32_t frameDataLen, lhdcv5_frame_Info_t *frameInfo);

/**
 *  @brief Set license information
 *  @param plhdc_data, [in/out] pointer of lhdc_data
 *  @param in_len, [in] size of plhdc_data, must over LHDC_DATA_LEN(128*3)
 *  @param data_addr, [in] pointer of license key 
 *  @param pf_bt_info_get, [in] callback function to get bt information
 *  @param blhdc_data, [in] lhdc_data
 *  @return return value
 */
int32_t lhdcv5_util_mcu_set_data(uint8_t* plhdc_data, int in_len, uint8_t* data_addr, void* pf_bt_info_get, uint8_t blhdc_data);

/**
    * @brief lhdc license key
    *
    * @param[in] licTable, pointer of license key
    * @param[in] reserve, use NULL
    * @param[in] sel, which function need to check
    * @return true: success; false: fail.
    */
bool lhdcv5_util_set_license_sel(uint8_t* licTable, void* reserve, uint32_t sel);

#ifdef __cplusplus
}
#endif
#endif /* End of LHDCV5_UTIL_PARSE_H */
