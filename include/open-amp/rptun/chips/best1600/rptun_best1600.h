#ifndef __RPTUN_BEST1600_H__
#define __RPTUN_BEST1600_H__

enum rptun_chan_id {
	RPTUN_CHAN_BTH2M55,
	RPTUN_CHAN_MCU2HIFI4,
	RPTUN_CHAN_MCU2SENS,
};

/*bth to m55 channnel */

/**
 * @brief Initialize BTH2M55 RPTUN
 *
 * This function initializes RPTUN BTH2M55 and returns the result of the operation.
 *
 * @param role 	   The role of rptun, master/slave
 * @param hw_ep    The low level hardware endpoint
 * @return 0 if the initialization succeeds, otherwise an error code is returned.
 */
int rptun_init_bth2m55(int role, void *hw_ep);

/**
 * @brief Handle BTH2M55 tx interrupt
 *
 * This function is a callback function that handles the tx interrtup of BTH2M55.
 *
 * @param param A pointer to the data being transmitted
 * @param len The length of the data being transmitted
 */
void bes_bth2m55_tx_handler(const void *param, uint32_t len);

/**
 * @brief Handle BTH2M55 rx interrupt
 *
 * This function is a callback function that handles the rx interrupt of BTH2M55.
 *
 * @param param A pointer to the data being received
 * @param len The length of the data being received
 * @return 0 if the receiving data operation succeeds, otherwise a non-zero value is returned.
 */
unsigned int bes_bth2m55_rx_handler(const void *param, uint32_t len);

/*bth to sensor hub channnel */

/**
 * @brief Initialize bth to sensor hub RPTUN
 *
 * This function initializes RPTUN 2SENS and returns the result of the operation.
 *
 * @param role 	   The role of rptun, master/slave
 * @param hw_ep    The low level hardware endpoint
 * @return 0 if the initialization succeeds, otherwise an error code is returned.
 */
int rptun_init_mcu2sens(int role, void *hw_ep);

/**
 * @brief Handle bth2sens tx interrupt
 *
 * This function is a callback function that handles the tx interrtup of bth2sens.
 *
 * @param param A pointer to the data being transmitted
 * @param len The length of the data being transmitted
 */
unsigned int bes_mcu2sens_rx_handler(const void *param, uint32_t len);

/**
 * @brief Handle bth2sens rx interrupt
 *
 * This function is a callback function that handles the rx interrupt of bth2sens.
 *
 * @param param A pointer to the data being received
 * @param len The length of the data being received
 * @return 0 if the receiving data operation succeeds, otherwise a non-zero value is returned.
 */
void bes_mcu2sens_tx_handler(const void *param, uint32_t len);

/*bth to hifi4 hub channnel */

/**
 * @brief Initialize bth to hifi4 RPTUN
 *
 * This function initializes RPTUN BTH2HIFI and returns the result of the operation.
 *
 * @param role 	   The role of rptun, master/slave
 * @param hw_ep    The low level hardware endpoint
 * @return 0 if the initialization succeeds, otherwise an error code is returned.
 */
int rptun_init_mcu2hifi4(int role, void *hw_ep);

/**
 * @brief Handle bth2hifi4 tx interrupt
 *
 * This function is a callback function that handles the tx interrtup of bth2sens.
 *
 * @param param A pointer to the data being transmitted
 * @param len The length of the data being transmitted
 */
unsigned int bes_mcu2hifi4_rx_handler(const void *param, uint32_t len);

/**
 * @brief Handle bth2hifi4 rx interrupt
 *
 * This function is a callback function that handles the rx interrupt of bth2hifi4.
 *
 * @param param A pointer to the data being received
 * @param len The length of the data being received
 * @return 0 if the receiving data operation succeeds, otherwise a non-zero value is returned.
 */
void bes_mcu2hifi4_tx_handler(const void *param, uint32_t len);

#endif /* __RPTUN_BEST1600_H__ */
