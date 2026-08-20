#ifndef __RPTUN_BEST1700_H__
#define __RPTUN_BEST1700_H__

/*bth to hifi channnel */

/**
 * @brief Initialize BTH2HIFI RPTUN
 *
 * This function initializes RPTUN BTH2HIFI and returns the result of the operation.
 *
 * @param role 	   The role of rptun, master/slave
 * @param hw_ep    The low level hardware endpoint
 * @return 0 if the initialization succeeds, otherwise an error code is returned.
 */
int rptun_init_mcu2hifi4(int role, void *hw_ep);

/**
 * @brief Handle BTH2HIFI tx interrupt
 *
 * This function is a callback function that handles the tx interrtup of BTH2HIFI.
 *
 * @param param A pointer to the data being transmitted
 * @param len The length of the data being transmitted
 */
void bes_mcu2hifi4_tx_handler(const void *param, uint32_t len);

/**
 * @brief Handle BTH2HIFI rx interrupt
 *
 * This function is a callback function that handles the rx interrupt of BTH2HIFI.
 *
 * @param param A pointer to the data being received
 * @param len The length of the data being received
 * @return 0 if the receiving data operation succeeds, otherwise a non-zero value is returned.
 */
unsigned int bes_mcu2hifi4_rx_handler(const void *param, uint32_t len);

/*m55c0 to dspc0 channnel */

#endif /* __RPTUN_BEST1700_H__ */
