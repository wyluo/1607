#ifndef __LHDCV5_UTIL_ENC_H__
#define __LHDCV5_UTIL_ENC_H__


#ifdef __cplusplus
extern "C" {
#endif
#include <stdbool.h>

typedef enum __LHDCV5_SAMPLE_FREQ__
{
  LHDCV5_SR_44100HZ  =  44100,
  LHDCV5_SR_48000HZ  =  48000,
  LHDCV5_SR_96000HZ  =  96000,
  LHDCV5_SR_192000HZ = 192000,
} LHDCV5BT_SAMPLE_FREQ_T;


typedef enum __LHDCV5BT_SMPL_FMT__
{
  LHDCV5BT_SMPL_FMT_S16 = 16,
  LHDCV5BT_SMPL_FMT_S24 = 24,
  LHDCV5BT_SMPL_FMT_S32 = 32,
} LHDCV5BT_SMPL_FMT_T;


typedef enum __LHDCV5_SAMPLE_FRAME__
{
  LHDCV5_SAMPLE_FRAME_5MS_44100KHZ  = 240,
  LHDCV5_SAMPLE_FRAME_5MS_48000KHZ  = 240,
  LHDCV5_SAMPLE_FRAME_5MS_96000KHZ  = 480,
  LHDCV5_SAMPLE_FRAME_5MS_192000KHZ = 960,
  LHDCV5_SAMPLE_FRAME_10MS_44100KHZ  = 480,
  LHDCV5_SAMPLE_FRAME_10MS_48000KHZ  = 480,
  LHDCV5_SAMPLE_FRAME_10MS_96000KHZ  = 960,
  LHDCV5_SAMPLE_FRAME_10MS_192000KHZ = 1920,
  LHDCV5_MAX_SAMPLE_FRAME = 1920,
} LHDCV5_SAMPLE_FRAME_T;


typedef enum __LHDCV5_FRAME_DURATION__
{
  LHDCV5_FRAME_5MS   = 50,
  LHDCV5_FRAME_7P5MS = 75,
  LHDCV5_FRAME_10MS  = 100,
  LHDCV5_FRAME_1S    = 10000,
} LHDCV5_FRAME_DURATION_T;

typedef enum __LHDCV5_LOSSLESS_FUNC__
{
  LHDCV5_LOSSLESS_MAYBE_DISABLE = 0,
  LHDCV5_LOSSLESS_MAYBE_ENABLE = 1,
} LHDCV5_LOSSLESS_FUNC_T;

typedef enum __LHDCV5_ENC_INTERVAL__
{
  LHDCV5_ENC_INTERVAL_10MS = 10,
  LHDCV5_ENC_INTERVAL_20MS = 20,
} LHDCV5_ENC_INTERVAL_T;


typedef enum __LHDCV5_QUALITY__
{
  // standard quality index (sync to UI)
  LHDCV5_QUALITY_LOW0 = 0,  //base of standard
  LHDCV5_QUALITY_LOW1,        //128K
  LHDCV5_QUALITY_LOW2,        //192K
  LHDCV5_QUALITY_LOW3,        //256K/240K
  LHDCV5_QUALITY_LOW4,        //320K
  LHDCV5_QUALITY_LOW,         //400K
  LHDCV5_QUALITY_MID,         //500K
  LHDCV5_QUALITY_HIGH,        //900K
  LHDCV5_QUALITY_HIGH1,       //1000K
  LHDCV5_QUALITY_HIGH2,       //1100K
  LHDCV5_QUALITY_HIGH3,       //1200K
  LHDCV5_QUALITY_HIGH4,       //1300K
  LHDCV5_QUALITY_HIGH5,       //1400K
  LHDCV5_QUALITY_MAX_BITRATE = LHDCV5_QUALITY_HIGH5,
  // standard adaptive mode (sync to UI)
  LHDCV5_QUALITY_AUTO, //base of adaptive
  // end of standard (not sync to UI)
  LHDCV5_QUALITY_UNLIMIT,

  // control command
  LHDCV5_QUALITY_CTRL_RESET_ABR = 128,  //base of control command
  // end of control
  LHDCV5_QUALITY_CTRL_END,

  // always at bottom of table
  LHDCV5_QUALITY_INVALID
} LHDCV5_QUALITY_T;

typedef enum __LHDCV5_MTU_SIZE__
{
  LHDCV5_MTU_MIN   = 300,
  LHDCV5_MTU_2MBPS = 660,
  LHDCV5_MTU_3MBPS = 1023,
  LHDCV5_MTU_4MBPS = 1392,
  LHDCV5_MTU_6MBPS = 2089,
  LHDCV5_MTU_8MBPS = 2820,
  LHDCV5_MTU_MAX   = 4096,
} LHDCV5_MTU_SIZE_T;

typedef enum __LHDCV5_VERSION__
{
  LHDCV5_VERSION_1 = 1,
  LHDCV5_VERSION_INVALID
} LHDCV5_VERSION_T;


typedef enum __LHDCV5_ENC_TYPE__
{
  LHDCV5_ENC_TYPE_UNKNOWN = 0,
  LHDCV5_ENC_TYPE_LHDCV5,
  LHDCV5_ENC_TYPE_INVALID
} LHDCV5_ENC_TYPE_T;



typedef void * HANDLE_LHDCV5_BT;



/*
 ******************************************************************
 LHDC v5 common utilities functions group
 ******************************************************************
 */

/**
 *  @brief Free all resources allocated
 *  @param handle, a pointer to the resource allocated and is returned by function lhdcv5_util_get_handle ()
 *
 *  @return LHDCV5_FRET_SUCCESS: Succeed to free all resources. otherwise: Fail to free all resources
 */
int32_t lhdcv5_util_enc_free_handle (HANDLE_LHDCV5_BT	handle);

/**
 *  @brief Size of memory required by LHDC 5.0 Encoder
 *  @param version: version defined in BT A2DP capability
 *  @param mem_req_bytes: a pointer to save size of memory required by LHDC 5.0 Encoder
 *
 *  @return LHDCV5_FRET_SUCCESS: Succeed to return size of memory required by LHDC 5.0 Encoder.
 *          otherwise: Fail to return size of memory required by LHDC 5.0 Encoder
 */
int32_t lhdcv5_util_enc_get_mem_req (uint32_t version, uint32_t * mem_req_bytes);

/**
 *  @brief Allocate resources required by LHDC 5.0 Encoder
 *  @param version: version defined in BT A2DP capability
 *  @param handle: a pointer to the resource allocated
 *  @param mem_size: size of memory block by handle
 *
 *  @return LHDCV5_FRET_SUCCESS: Succeed to allocate resources
 *          otherwise: Fail to allocate resources
 */
int32_t lhdcv5_util_enc_get_handle (uint32_t version, HANDLE_LHDCV5_BT handle, uint32_t mem_size);

/**
 *  @brief Initialize LHDC 5.0 encoder
 *  @param handle: a pointer to the resource allocated and is returned by function lhdcv5_util_get_handle ()
 *  @param sampling_freq: sample frequency
 *  @param bits_per_sample: bits per sample
 *  @param bitrate_inx: bit rate index
 *  @param frame_duration: frame size (duration) in 0.1ms
 *  @param mtu: BT A2DP MTU
 *  @param interval: period of time triggering LHDC 5.0 encoding in ms
 *
 *  @return LHDCV5_FRET_SUCCESS: Succeed to set the ext. function state
 *          otherwise: Fail to set the ext. function state
 */
int32_t lhdcv5_util_init_encoder(HANDLE_LHDCV5_BT handle,
                                uint32_t sampling_freq,
                                uint32_t bits_per_sample,
                                uint32_t bitrate_inx,
                                uint32_t frame_duration,
                                uint32_t mtu,
                                uint32_t interval,
                                uint32_t lossless_supp);

/**
 *  @brief Encode pcm samples by LHDC 5.0
 *  @param handle: a pointer to the resource allocated and is returned by function lhdcv5_util_get_handle ()
 *  @param p_pcm: a pointer to a buffer contains PCM samples for encoding
 *  @param out_put: a pointer to a buffer to put encoded stream
 *  @param pcm_bytes: pcm buffer's size (in byte)
 *  @param out_buf_bytes: output buffer's size (in byte)
 *  @param written: a pointer to number of bytes of encoded stream in buffer
 *  @param out_frames: a pointer to number of frames of encoded stream in buffer
 *
 *  @return LHDCV5_FRET_SUCCESS: Succeed to set the ext. function state
 *          otherwise: Fail to set the ext. function state
 */
int32_t lhdcv5_util_enc_process(HANDLE_LHDCV5_BT handle,
                                      void * p_pcm,
                                      uint32_t pcm_bytes,
                                      uint8_t * out_put,
                                      uint32_t out_buf_bytes,
                                      uint32_t * written,
                                      uint32_t * out_frames);

/**
 *  @brief Get number of samples per block for LHDC 5.0 encoder
 *  @param handle: a pointer to the resource allocated and is returned by function lhdcv5_util_get_handle ()
 *  @param block_size: number of samples per block returned
 *
 *  @return LHDCV5_FRET_SUCCESS: Succeed to set the ext. function state
 *          otherwise: Fail to set the ext. function state
 */
int32_t lhdcv5_util_enc_get_block_Size(HANDLE_LHDCV5_BT handle, uint32_t * block_size);

/**
 *  @brief Set the bit rate (index) for LHDC 5.0 encoding
 *  @param handle: a pointer to the resource allocated and is returned by function lhdcv5_util_get_handle ()
 *  @param bitrate_inx: bit rate (index) to set range [LHDCV5_QUALITY_LOW0, LHDCV5_QUALITY_AUTO]
 *  @param bitrate_inx_set: bit rate (index) set actually
 *  @param upd_qual_status: (true) update "qualityStatus" field of LHDC 5.0 parameter
 *
 *  @return LHDCV5_FRET_SUCCESS: Succeed to set the ext. function state
 *          otherwise: Fail to set the ext. function state
 */
int32_t lhdcv5_util_enc_set_target_bitrate_inx(HANDLE_LHDCV5_BT handle, uint32_t bitrate_inx, uint32_t * bitrate_inx_set, bool upd_qual_status);


typedef enum __LHDCV5_FUNC_RET__
{
  LHDCV5_FRET_SUCCESS               =   0,
  LHDCV5_FRET_INVALID_INPUT_PARAM   =  -1,
  LHDCV5_FRET_INVALID_HANDLE_CB     =  -2,
  LHDCV5_FRET_INVALID_HANDLE_PARA   =  -3,
  LHDCV5_FRET_INVALID_HANDLE_ENC    =  -4,
  LHDCV5_FRET_INVALID_HANDLE_CBUF   =  -5,
  LHDCV5_FRET_INVALID_HANDLE_AR     =  -6,
  LHDCV5_FRET_INVALID_CODEC         =  -7,
  LHDCV5_FRET_CODEC_NOT_READY       =  -8,
  LHDCV5_FRET_AR_NOT_READY          =  -9,
  LHDCV5_FRET_ERROR                 = -10,
  LHDCV5_FRET_BUF_NOT_ENOUGH        = -11,
} LHDCV5_FUNC_RET_T;

#ifdef __cplusplus
}
#endif
#endif //End of __LHDCV5_UTIL_ENC_H__
