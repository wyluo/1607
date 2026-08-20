#ifndef __VCP_API_CALIB_H__
#define __VCP_API_CALIB_H__

/************************************************************************/
/*                                                                      */
/*                    ADM Calibration API                               */
/*                                                                      */
/*      for Alango Voice Communication Package (VCP) Extension          */
/*                        generation 8                                  */
/*                                                                      */
/************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
* FUNCTION:
*   vcp_adm_calib_get_memsize() -- returns memory size required for ADM calibration
*                                  structure
* DESCRIPTION: 
*   VCP8 object must be initialized because the memory size
*   required for the ADM calibration structure depends on sampling rate,
*   samples per frame, and some other acoustic settings
*   This memory size passes to 'vcp_adm_calib_start()' procedure
* ARGS:
*   mem_reg_t *reg   -- pointer to memory region structure.
* RETURNS:
*   error code (negative value)
*******************************************************************************/
extern int vcp_adm_calib_get_memsize(mem_reg_t *reg, int *calib_data_size, int *correct_data_size);


/******************************************************************************
* FUNCTION:
*   vcp_adm_calib_start() -- start ADM calibration.
* DESCRIPTION: 
*   Starts collecting ADM calibration data in the calibration structure
* ARGS:
*   mem_reg_t *reg  -- pointer to memory region structure(s).
*   void      *calib_data  -- a memory block allocated for calibration process
*   short     arf   -- adaptation rate [0, 32767] as [0.0, 1.0]
*   short     time  -- amplitude averaging time, ms
* RETURNS:
*   error code (negative value)
******************************************************************************/
extern int vcp_adm_calib_start(mem_reg_t *reg, void* calib_data, short arf, short time);


/******************************************************************************
* FUNCTION:
*   vcp_adm_calib_stop() -- stop ADM calibration
* DESCRIPTION: 
*   Stops ADM calibration, returns VCP8 to normal processing state
*   and makes the collected calibration data  available to external routines
* ARGS:
*   mem_reg_t *reg       -- pointer to memory region structure
* RETURNS:
*   error code (negative value)
******************************************************************************/
extern int vcp_adm_calib_stop(mem_reg_t *reg);


/******************************************************************************
* FUNCTION:
*   vcp_adm_calib_data_get() -- Get ADM calibration data from calibrated VCP object
* DESCRIPTION: 
*   Receives currently collected calibration data from VCP object and
*   makes it available for processing by vcp_adm_correction_data_get()
* ARGS:
*   mem_reg_t *reg   -- pointer to memory region structure(s)
* RETURNS:
*   error code (negative value)
*   size of calib_data (positive value)
******************************************************************************/
extern int vcp_adm_calib_data_get(mem_reg_t *reg);


/******************************************************************************
* FUNCTION:
*   vcp_adm_correction_data_set() -- Apply ADM correction data
* DESCRIPTION: 
*   Applies ADM correction data in initialized VCP8 object. The
*   data is assumed to be obtained from the external ADM calibration
*   routines

* ARGS:
*   mem_reg_t *reg   -- pointer to memory region structure(s)
*   void      *correct_data  -- pointer to correction data
* RETURNS:
*   error code (negative value)
******************************************************************************/
extern int vcp_adm_correction_data_set(mem_reg_t *reg, void* correct_data, int correct_data_size);


/* ADM calibration API return codes */
#define ADMC_ERR_NO_ERROR         0
#define ADMC_ERR_NO_INIT         -1  /* VCP8 object isn't initialized */
#define ADMC_ERR_NO_ADM          -2  /* ADM is disabled in the profile */
#define ADMC_ERR_NO_START        -3  /* ADM calibration process isn't started */
#define ADMC_ERR_NO_DATA         -4  /* ADM calibration data isn't completed (it hasn't been stopped) */
#define ADMC_ERR_OUT_OF_RANGE    -5  /* Parameter is wrong (out of range) */
#define ADMC_ERR_DATA_MISMATCH   -6  /* Data size doesn't match ADM parameters */
#define ADMC_ERR_BINS_MISMATCH   -7  /* Alias and last directivity bins mismatched  */
#define ADMC_ERR_DATA_INTEGRITY  -8  /* Data integrity violation is detected */
#define ADMC_ERR_EXPECT_OUTPUT   -9  /* Data is not output */
#define ADMC_ERR_BUSY            -10 /* Processing in progress */

#ifdef __cplusplus
};
#endif

#endif /*__VCP_API_CALIB_H__ */
