#ifndef __SPEECH_DC_FILTER_RPC_H__
#define __SPEECH_DC_FILTER_RPC_H__

#ifdef __cplusplus
extern "C" {
#endif

#define SPEECH_3RD_PROCESS          "3rd_process"
#define SPEECH_3RD_PROCESS_RX       "3rd_process_rx"
#define SPEECH_3RD_PROCESS_TX       "3rd_process_tx"
#define SPEECH_3RD_INIT             "3rd_init"
#define SPEECH_3RD_DEINIT           "3rd_deinit"

struct sco_3rd_process {
    int16_t *pcm_buf;
    int16_t *ref_buf;
    int32_t pcm_len;
};

typedef struct sco_3rd_init_data_s
{
    int         tx_sample_rate;
    int         rx_sample_rate;
    int         tx_frame_ms;
    int         rx_frame_ms;
    int         sco_frame_ms;
    int8_t      *buf;
    int         len;
}sco_3rd_init_data_st;

int speech_sco_chain_3rd_open_rpc(void);

#ifdef __cplusplus
}
#endif

#endif /* __SPEECH_DC_FILTER_RPC_H__ */
