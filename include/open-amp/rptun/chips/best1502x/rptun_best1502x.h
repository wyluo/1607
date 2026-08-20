#ifndef __RPTUN_BEST1502X_H__
#define __RPTUN_BEST1502X_H__

enum rptun_chan_id {
	RPTUN_CHAN_MCU2SENS,
};

/**
 * @brief Initialize cpu to sensor hub RPTUN
 *
 * This function initializes RPTUN CPU2M55 and returns the result of the operation.
 *
 * @param role 	   The role of rptun, master/slave
 * @param rsc_addr The address of the openamp resource table, if called in slave itself,
 *                   it should be set to 0;
 * @param rsc_size The size of the openamp resource table, if called in slave itself,
 *                   it should be set to 0;
 * @return 0 if the initialization succeeds, otherwise an error code is returned.
 */
int rptun_init_mcu2sens(int role, uint32_t rsc_addr, uint32_t rsc_size);

/**
 * @brief Handle cpu2sens tx interrupt
 *
 * This function is a callback function that handles the tx interrtup of cpu2sens.
 *
 * @param param A pointer to the data being transmitted
 * @param len The length of the data being transmitted
 */
void bes_mcu2sens_rx_handler(const void *param, uint32_t len);

/**
 * @brief Handle cpu2sens rx interrupt
 *
 * This function is a callback function that handles the rx interrupt of cpu2sens.
 *
 * @param param A pointer to the data being received
 * @param len The length of the data being received
 * @return 0 if the receiving data operation succeeds, otherwise a non-zero value is returned.
 */
unsigned int bes_mcu2sens_tx_handler(const void *param, uint32_t len);

#endif /* __RPTUN_BEST1502X_H__ */
