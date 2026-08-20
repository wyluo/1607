#ifndef _VOW_MIC_H_
#define _VOW_MIC_H_

#ifdef __cplusplus
extern "C" {
#endif

#define VOW_PLAYBACK_1K_TONE    0
#define VOW_MIC_48000_16

#ifndef VOW_MIC_CAPTUER_TIME
#define VOW_MIC_CAPTUER_TIME 2
#endif

#ifndef VOW_MIC_CH_NUM
#define VOW_MIC_CH_NUM  AUD_CHANNEL_NUM_2
#endif

#ifdef VOW_MIC_48000_16
#define  VOW_MIC_SAMPLE_FREQ  48000
#define VOW_MIC_SAMPLE_BITS 2
#define SAMPLE_BITS                 (16)
#endif

#ifdef VOW_MIC_48000_24
#define  VOW_MIC_SAMPLE_FREQ  48000
#define VOW_MIC_SAMPLE_BITS 4
#define SAMPLE_BITS                 (24)
#endif

#define DMA_VOW_MIC_SIZE        ((48 * VOW_MIC_CH_NUM * VOW_MIC_SAMPLE_BITS * VOW_MIC_CAPTUER_TIME) * 2)  // 48k/CH_NUM/MIC_SAMPLE_BITS bits/MIC_CAPTUER_TIME/2 pp buffer

void vow_mic_capture_start(void);
void vow_mic_capture_stop(void);
void vow_mic_init(VOW_DEVICE *vodev, SceneParam_t *sceneparam);
void vow_playback_vol_updata(uint32_t level);

#ifdef __cplusplus
}
#endif

#endif //_VOW_MIC_H_

