
#include "plat_types.h"
#include "cmsis.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include <string.h>
#include "rpc.h"
#include "speech_sco_chain_3rd.h"
//#include "speech_memory.h"

//static uint8_t *speech_sco_chain_data_st = NULL;

static int rpc_sco_chain_3rd_process(uint32_t handle, struct rpc_args *in_args,
                                    rpc_backend_complete complete)
{
    struct sco_3rd_process *process = (struct sco_3rd_process *)in_args;
    struct rpc_args out_args = {0};
    struct sco_3rd_process param;

    int16_t *pcm_buf = process->pcm_buf;
    int32_t pcm_len = process->pcm_len;

    for(int i=0; i<pcm_len/3; i++)
    {
        pcm_buf[i] = pcm_buf[i*3+0];   //talk
        //buf[i] = buf[i*3+1];   //FF
        //buf[i] = buf[i*3+2];   //FB
    }

    param.pcm_buf = pcm_buf;
    param.pcm_len = pcm_len/3;

    out_args.args = &param;
    out_args.args_len = sizeof(param);

    //TRACE(0, "[%s] out pcm_len: %d", __func__, param.pcm_len);

    if (complete)
        complete(RPC_CORE_BTH_DSP, handle, 0, &out_args);

    return 0;
}

static int rpc_sco_chain_3rd_process_rx(uint32_t handle, struct rpc_args *in_args,
                                    rpc_backend_complete complete)
{
    struct sco_3rd_process *process = (struct sco_3rd_process *)in_args;
    struct rpc_args out_args = {0};
    struct sco_3rd_process param;

    int16_t *pcm_buf = process->pcm_buf;
    int32_t pcm_len = process->pcm_len;

    param.pcm_buf = pcm_buf;
    param.pcm_len = pcm_len/3;

    out_args.args = &param;
    out_args.args_len = sizeof(param);

    //TRACE(0, "[%s] out pcm_len: %d", __func__, param.pcm_len);

    if (complete)
        complete(RPC_CORE_BTH_DSP, handle, 0, &out_args);

    return 0;
}

static int rpc_sco_chain_3rd_process_tx(uint32_t handle, struct rpc_args *in_args,
                                    rpc_backend_complete complete)
{
    struct sco_3rd_process *process = (struct sco_3rd_process *)in_args;
    struct rpc_args out_args = {0};
    struct sco_3rd_process param;

    int16_t *pcm_buf = process->pcm_buf;
    int16_t *ref_buf = process->ref_buf;
    int32_t pcm_len = process->pcm_len;

    for(int i=0; i<pcm_len/3; i++)
    {
        pcm_buf[i] = pcm_buf[i*3+0];   //talk
        //buf[i] = buf[i*3+1];   //FF
        //buf[i] = buf[i*3+2];   //FB
    }

    param.pcm_buf = pcm_buf;
    param.ref_buf = ref_buf;
    param.pcm_len = pcm_len/3;

    out_args.args = &param;
    out_args.args_len = sizeof(param);

    //TRACE(0, "[%s] out pcm_len: %d", __func__, param.pcm_len);

    if (complete)
        complete(RPC_CORE_BTH_DSP, handle, 0, &out_args);

    return 0;
}

static int rpc_sco_chain_3rd_init(uint32_t handle, struct rpc_args *in_args,
                                    rpc_backend_complete complete)
{
    struct sco_3rd_init_data_s *process = (struct sco_3rd_init_data_s *)in_args;
    struct rpc_args out_args = {0};
    struct sco_3rd_init_data_s param;

    TRACE(0, "#### [%s] process->rx_sample_rate: %d", __func__, process->rx_sample_rate);
    TRACE(0, "#### [%s] process->tx_sample_rate: %d", __func__, process->tx_sample_rate);
    TRACE(0, "#### [%s] process->rx_frame_ms: %d", __func__, process->rx_frame_ms);
    TRACE(0, "#### [%s] process->tx_frame_ms: %d", __func__, process->tx_frame_ms);
    TRACE(0, "#### [%s] process->len: %d", __func__, process->len);

    param.tx_sample_rate    = process->tx_sample_rate;
    param.rx_sample_rate    = process->rx_sample_rate;
    param.tx_frame_ms       = process->tx_frame_ms;
    param.rx_frame_ms       = process->rx_frame_ms;
    param.buf               = process->buf;
    param.len               = process->len;

    out_args.args = &param;
    out_args.args_len = sizeof(param);

    if (complete)
        complete(RPC_CORE_BTH_DSP, handle, 0, &out_args);

    return 0;
}

static int rpc_sco_chain_3rd_deinit(uint32_t handle, struct rpc_args *in_args,
                                    rpc_backend_complete complete)
{
    TRACE(0, "[%s] success", __func__);

    if (complete)
        complete(RPC_CORE_BTH_DSP, handle, 0, NULL);

    return 0;
}

static const struct rpc_backend_cmd sco_chain_3rd_cmds[] = {
    {SPEECH_3RD_PROCESS,    rpc_sco_chain_3rd_process},
    {SPEECH_3RD_PROCESS_RX, rpc_sco_chain_3rd_process_rx},
    {SPEECH_3RD_PROCESS_TX, rpc_sco_chain_3rd_process_tx},
    {SPEECH_3RD_INIT,       rpc_sco_chain_3rd_init},
    {SPEECH_3RD_DEINIT,     rpc_sco_chain_3rd_deinit},
};

#define ANC_SELECT_MODE_HEAP_SIZE 50*1024
static u8 speech_buf[50*1024];

static uint8_t * anc_select_mode_heap = NULL;

static void speec_init(void)
{
    #if 0
    if(anc_select_mode_heap == NULL){
        /* syspool_get_buff(&anc_select_mode_heap, ANC_SELECT_MODE_HEAP_SIZE); */
        anc_select_mode_heap = &speech_buf[0];
        speech_heap_init(anc_select_mode_heap, ANC_SELECT_MODE_HEAP_SIZE);
    }
    #endif
}

/*****************************
*sco_chain_3rd Entry function
*
*****************************/
extern "C" int speech_sco_chain_3rd_open_rpc(void)
{
    rpc_status_t ret;

    TRACE(0, "%s", __func__);

#ifdef BTH_M55
    ret = rpc_open_backend(RPC_CORE_BTH_M55);
#else
    ret = rpc_open_backend(RPC_CORE_BTH_DSP);
#endif
    if (ret != RPC_OK) {
        TRACE_IMM(0, "cannot open server");
        return -1;
    }

    TRACE(0, "[%s] open backend cmds", __func__);
#ifdef BTH_M55
    ret = rpc_register_backend_cmd(RPC_CORE_BTH_M55, &sbc_commands[0],
                                                ARRAY_SIZE(sbc_commands));
#else
    ret = rpc_register_backend_cmd(RPC_CORE_BTH_DSP, &sco_chain_3rd_cmds[0],
                                                ARRAY_SIZE(sco_chain_3rd_cmds));
#endif

    if (ret != RPC_OK) {
        TRACE_IMM(0, "cannot register commands");
        return -1;
    }

    speec_init();

#if !defined(RTOS)
    rpc_start_loop(RPC_CORE_BTH_DSP);
#endif

    return 0;
}

