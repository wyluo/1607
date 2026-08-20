#ifndef __LHDC_LEA_H__
#define __LHDC_LEA_H__


#ifdef __cplusplus
extern "C" {
#endif

    /*=================================================
    * Return status code of library APIs
    *=================================================*/
    typedef enum __LHDC_LEA_FUNC_RET__ {
        LHDC_LEA_FRET_SUCCESS               =  0,
        LHDC_LEA_FRET_INVALID_INPUT_PARAM   = -1,
        LHDC_LEA_FRET_INVALID_HANDLE_CB     = -2,
        LHDC_LEA_FRET_INVALID_HANDLE_PARA   = -3,
        LHDC_LEA_FRET_INVALID_HANDLE_ENC    = -4,
        LHDC_LEA_FRET_INVALID_STATE         = -5,
        LHDC_LEA_FRET_INVALID_CODEC         = -7,
        LHDC_LEA_FRET_CODEC_NOT_READY       = -8,
        LHDC_LEA_FRET_ERROR                 = -10,
    } LHDC_LEA_FUNC_RET_T;

    /*=================================================
    * format of PCM bit depth
    *==================================================*/
    enum lhdc_pcm_format {
        LHDC_PCM_FORMAT_S16 = 0,
        LHDC_PCM_FORMAT_S24,
        LHDC_PCM_FORMAT_S24_HIGH
    };

    /*=================================================
    * Log levels based on their severity
    *==================================================*/
    typedef enum {
        LHDC_LEA_LOG_LEVEL_EMERG = 0,
        LHDC_LEA_LOG_LEVEL_ALERT,
        LHDC_LEA_LOG_LEVEL_CRIT,
        LHDC_LEA_LOG_LEVEL_ERROR,
        LHDC_LEA_LOG_LEVEL_WARNING,
        LHDC_LEA_LOG_LEVEL_NOTICE,
        LHDC_LEA_LOG_LEVEL_INFO,
        LHDC_LEA_LOG_LEVEL_DEBUG
    } LHDC_LEA_LOG_LEVEL_T;

    /*=================================================
    * type to handle of library
    *==================================================*/
    typedef struct lhdc_encoder  *lhdc_encoder_t;
    typedef struct lhdc_decoder  *lhdc_decoder_t;

    /***************************
    * Common Utility
    ****************************/

    /** lhdc_lea_util_frame_samples
    *  Get the "samples per frame"
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    sr_hz, sample rate (hz)
    *  return:
    *    Success, the number of PCM samples in a frame (per channel);
    *    Fail, value lesser than or equal to 0
    */
    int lhdc_lea_util_frame_samples(int dt_us, int sr_hz);

    /** lhdc_lea_util_frame_bytes
    *  Get the "bytes of frame"
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    bitrate, bit rate (bps). [Min,Max]=[32000,2100267]
    *  return:
    *    Success, bytes size of a frame
    *    Fail, value lesser than or equal to 0
    */
    int lhdc_lea_util_frame_bytes(int dt_us, int bitrate);

    /** lhdc_lea_util_resolve_bitrate
    *  Resolve the "bit rate" by frame duration and nBytes
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    nbytes, byte size of a frame per channel. [Min,Max]=[30,625]
    *  return:
    *    Success, the bitrate (bps)
    *    Fail, value lesser than or equal to 0
    */
    int lhdc_lea_util_resolve_bitrate(int dt_us, int nbytes);

    /** lhdc_lea_util_delay_samples
    *  Get the number of "samples for delay"
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    sr_hz, sample rate (hz)
    *  return:
    *    Success, Number of samples for delay
    *    Fail, value lesser than or equal to 0
    */
    int lhdc_lea_util_delay_samples(int dt_us, int sr_hz);

    /** lhdc_lea_util_register_logger_cb
    *  Register a logger(printing function) callback instance for debugging
    *
    *  parameter:
    *    cb: a pointer to the callback function of logger.
    *    msg_buff: buffer imported from external for storing the char string.
    *    level: an integer of log level.
    *  return:
    *    Success, LHDC_LEA_FRET_SUCCESS
    *    Fail, otherwise
    */
    int lhdc_lea_util_register_logger_cb(void *cb, char *msg_buff, int32_t level);

    /****************************
    * Encoder
    ****************************/

    /** lhdc_lea_util_enc_get_mem_size
    *  Get the required memory size of encoder library
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    sr_pcm_hz, sample rate (hz) of the PCM input stream
    *  return:
    *    Success, bytes size of encoder requirement
    *    Fail, 0
    */
    unsigned int lhdc_lea_util_enc_get_mem_size(int dt_us, int sr_pcm_hz);

    /** lhdc_lea_util_init_encoder
    *  Initialize the encoder
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    sr_hz, target sample rate (hz) configuration
    *    reserved, reserved (always set to 0)
    *    mem, allocated memory space for the encoder
    *  return:
    *    Success, Non-NULL pointer address (Handle of the encoder context structure)
    *    Fail: NULL pointer address
    */
    lhdc_encoder_t lhdc_lea_util_init_encoder(int dt_us, int sr_hz, int reserved, void* mem);
    
    /** lhdc_lea_util_enc_set_format
    *  Set PCM format to encoder
    *
    *  parameter:
    *    encoder, handle of the encoder context (by channel)
    *    fmt, PCM input format (bit-per-sample) index
    *  return:
    *    Success, LHDC_LEA_FRET_SUCCESS
    *    Fail, otherwise
    */
    int lhdc_lea_util_enc_set_format(lhdc_encoder_t encoder, enum lhdc_pcm_format fmt);

    /** lhdc_lea_util_enc_process
    * Process encoding of a frame
    *
    *  parameter:
    *    encoder, handle of the encoder context (by channel)
    *    fmt, PCM input format (bit-per-sample) index
    *    pcm, pointer to the input buffer of a PCM frame
    *    stride, the hop count between two consecutive samples of the same channel in input buffer
    *    nbytes, target byte size of an encoded frame (per channel)
    *    out, pointer to output buffer for storing an encoded frame
    *  return:
    *    Success, LHDC_LEA_FRET_SUCCESS
    *    Fail, otherwise
    */
    int lhdc_lea_util_enc_process (lhdc_encoder_t encoder, enum lhdc_pcm_format fmt,
        const void* pcm, int stride, int nbytes, void* out);

    /****************************
    * decoder
    ****************************/

    /** lhdc_lea_util_init_decoder
    *  Get the required memory size of decoder library
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    sr_pcm_hz, sample rate (hz) of the PCM output stream
    *  return:
    *    Success, bytes size of decoder requirement
    *    Fail, 0
    */
    unsigned int lhdc_lea_util_dec_get_mem_size(int dt_us, int sr_pcm_hz);

    /** lhdc_lea_util_init_decoder
    *  Initialize the decoder
    *
    *  parameter:
    *    dt_us, frame duration in us
    *    sr_hz, target sample rate (hz) configuration
    *    reserved, reserved (always set to 0)
    *    mem, allocated memory space for the decoder
    *  return:
    *    Success, Non-NULL pointer address (Handle of the decoder context structure)
    *    Fail, NULL pointer address
    */
    lhdc_decoder_t lhdc_lea_util_init_decoder(int dt_us, int sr_hz, int reserved, void* mem);

    /** lhdc_lea_util_dec_set_format
    *  Set PCM format to decoder
    *
    *  parameter:
    *    decoder, handle of the decoder context
    *    fmt, encoded frame format (bit-per-sample) index
    *  return:
    *    Success, LHDC_LEA_FRET_SUCCESS
    *    Fail, otherwise
    */
    int lhdc_lea_util_dec_set_format(lhdc_decoder_t decoder, enum lhdc_pcm_format fmt);

    /** lhdc_lea_util_dec_process
    * Process decoding of a frame
    *
    *  parameter:
    *    decoder, handle of the decoder context
    *    in, pointer to the input buffer of an encoded frame
    *    nbytes, byte size of an encoded frame (per channel)
    *    fmt, PCM output format (bit-per-sample) index
    *    pcm, pointer to output buffer of a decoded PCM frame
    *    stride, the hop count between two consecutive samples of the same channel in output buffer
    *  return:
    *    Success, LHDC_LEA_FRET_SUCCESS
    *    Fail, otherwise
    */
    int lhdc_lea_util_dec_process (lhdc_decoder_t decoder, const void* in, int nbytes,
        enum lhdc_pcm_format fmt, void* pcm, int stride);


#ifdef __cplusplus
}
#endif
#endif /* End of _LHDC_LEA_H_ */
