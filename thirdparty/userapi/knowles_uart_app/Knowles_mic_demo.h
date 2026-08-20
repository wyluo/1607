#ifndef __KNOWLES_MIC_DEMO_H__
#define __KNOWLES_MIC_DEMO_H__

enum sink_state {
    deviceLimbo,
    deviceConnectable,
    deviceConnDiscoverable, 
    deviceConnected,
    deviceA2DPStreaming,
    deviceIncomingCallEstablish,
    deviceCallEnd,
    deviceActiveCallSCO,
    deviceActiveCallNoSCO,
    deviceBursting,
};


#ifdef __cplusplus
extern "C" {
#endif

#define FRAME_SIZE  (640) //bytes


void smart_mic_get_kw_markers(uint32_t *kw_start_index, uint32_t *kw_end_index, bool *is_markers_read_done);
void smart_mic_stream_header_parser_init(uint32_t framesize);
void smart_mic_stream_header_parser( uint8_t *in_buf, uint8_t *out_buf, size_t in_buf_size, uint8_t * found , 
                                                    uint32_t *kw_start_index, uint32_t *kw_end_index, bool *is_markers_read_done);
void smart_mic_get_nextchunk_cmd(uint8_t *nextchunk_cmd);



#ifdef __cplusplus
}
#endif

#endif

