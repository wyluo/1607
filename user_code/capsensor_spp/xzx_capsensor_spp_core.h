// Cap sensor debug protocol over SPP (capsensor_android_apk/docs/spp_protocol.md): no BES dependency.
// Receive functions run in the BT thread, sample functions in the cap sensor thread.
#ifndef __XZX_CAPSENSOR_SPP_CORE_H__
#define __XZX_CAPSENSOR_SPP_CORE_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CAPSENSOR_SPP_PAYLOAD_MAX        512
#define CAPSENSOR_SPP_FRAME_OVERHEAD     12      // header 8 + CRC 4
#define CAPSENSOR_SPP_FRAME_MAX          (CAPSENSOR_SPP_PAYLOAD_MAX + CAPSENSOR_SPP_FRAME_OVERHEAD)
#define CAPSENSOR_SPP_CHANNEL_MAX        8
#define CAPSENSOR_SPP_VERSION_MAX        32
#define CAPSENSOR_SPP_PAIR_NUM           2       // detect / reference channel pairs

// Wear parameters: number in the protocol = index + 1
typedef enum
{
    CAPSENSOR_SPP_PARAM_ON_THRESHOLD0,
    CAPSENSOR_SPP_PARAM_ON_THRESHOLD1,
    CAPSENSOR_SPP_PARAM_OFF_THRESHOLD0,
    CAPSENSOR_SPP_PARAM_OFF_THRESHOLD1,
    CAPSENSOR_SPP_PARAM_ON_COUNT,
    CAPSENSOR_SPP_PARAM_OFF_COUNT,
    CAPSENSOR_SPP_PARAM_SUM_THRESHOLD,
    CAPSENSOR_SPP_PARAM_SUM_COUNT,
    CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD0,
    CAPSENSOR_SPP_PARAM_JUMP_THRESHOLD1,
    CAPSENSOR_SPP_PARAM_BASELINE_TRACK0,
    CAPSENSOR_SPP_PARAM_BASELINE_TRACK1,
    CAPSENSOR_SPP_PARAM_BASELINE_STABLE0,
    CAPSENSOR_SPP_PARAM_BASELINE_STABLE1,
    CAPSENSOR_SPP_PARAM_START_COUNT,
    CAPSENSOR_SPP_PARAM_ON_DELAY_ENABLE,
    CAPSENSOR_SPP_PARAM_ON_DELAY_COUNT,
    CAPSENSOR_SPP_PARAM_ON_DELAY_STABLE,
    CAPSENSOR_SPP_PARAM_NUM,
} capsensor_spp_param_t;

typedef struct
{
    uint8_t side;               // 0: unknown, 1: left, 2: right
    uint8_t channel_num;
    uint16_t sample_interval_ms;
    uint8_t detect_channel[CAPSENSOR_SPP_PAIR_NUM];
    uint8_t reference_channel[CAPSENSOR_SPP_PAIR_NUM];
    uint32_t full_scale;
    char version[CAPSENSOR_SPP_VERSION_MAX + 1];
} capsensor_spp_info_t;

// Result of one sample
typedef struct
{
    uint32_t now_ms;
    bool on_ear;
    bool baseline_valid;
    uint8_t off_ear_reason;     // only used when on_ear changes to false
    uint8_t channel_num;
    int32_t baseline[CAPSENSOR_SPP_PAIR_NUM];
    int32_t current[CAPSENSOR_SPP_PAIR_NUM];
    int32_t diff[CAPSENSOR_SPP_PAIR_NUM];
    int32_t min_baseline[CAPSENSOR_SPP_PAIR_NUM];
    uint32_t raw[CAPSENSOR_SPP_CHANNEL_MAX];
} capsensor_spp_sample_t;

typedef struct
{
    void (*send)(uint8_t *data, uint16_t length);
    void (*get_info)(capsensor_spp_info_t *info);
    uint32_t (*lock)(void);
    void (*unlock)(uint32_t lock);
} capsensor_spp_ops_t;

void capsensor_spp_core_init(const capsensor_spp_ops_t *ops, const int32_t defaults[CAPSENSOR_SPP_PARAM_NUM]);

// BT thread
void capsensor_spp_core_on_connection(void);    // connected or disconnected: stop the report
void capsensor_spp_core_on_receive(const uint8_t *data, uint16_t length);

// Cap sensor thread
bool capsensor_spp_core_take_config(int32_t values[CAPSENSOR_SPP_PARAM_NUM]);    // true: use these from now on
bool capsensor_spp_core_take_recalibrate(void);
void capsensor_spp_core_on_sample(const capsensor_spp_sample_t *sample);
bool capsensor_spp_core_is_v1_on(void);         // report in the original BES format

#ifdef __cplusplus
}
#endif

#endif
