/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "plat_addr_map.h"
#include "audioflinger.h"
#ifdef AF_SELF_THREAD_SUPPORT
#ifndef RTOS
#error "AF_SELF_THREAD_SUPPORT requires RTOS (cmsis_os thread/mutex APIs)"
#endif
#include "af_self_thread.h"
#endif
#include "af_stream_sw_gain.h"
#include "analog.h"
#include "cmsis.h"
#ifdef AF_DEVICE_INT_CODEC
#include "codec_int.h"
#endif
#ifdef AF_DEVICE_EXT_CODEC
#include "codec_tlv32aic32.h"
#endif
#include "hal_btpcm.h"
#include "hal_cmu.h"
#include "hal_codec.h"
#include "hal_dma.h"
#include "hal_i2s.h"
#include "hal_location.h"
#include "hal_spdif.h"
#include "hal_tdm.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include "string.h"
#include "tgt_hardware.h"
#ifdef DMA_RPC_CLI
#include "stream_dma_rpc.h"
#endif
#ifdef I2S_PLAYBACK_USE_ADCX
#include "i2s_playback.h"
#endif

#include "eq_cfg.h"

#ifdef RTOS
#include "cmsis_os.h"
#else
#include "hal_sleep.h"
#endif

#ifdef RTX_THREAD_INFO_TRC
#include "rtx_sche_trace.h"
#endif

#ifdef IRQ_INFO_TRC
#include "system_utils.h"
#endif

#ifdef AF_DELAY_HANDLE_DMA_IRQ_SUPPORT
#include "hwtimer_list.h"
#endif

#if defined(CHIP_BEST2001) && defined(FPGA)
#undef FPGA
#endif

#define AF_TRACE_DEBUG()   // TRACE(2,"%s:%d\n", __func__, __LINE__)

//#define CORRECT_SAMPLE_VALUE

#ifdef AUDIO_OUTPUT_DC_CALIB
#ifdef CHIP_BEST1000
#define AUDIO_OUTPUT_DC_CALIB_SW
#define AUDIO_OUTPUT_PA_ON_FADE_IN
//#define AUDIO_OUTPUT_PA_OFF_FADE_OUT
#elif (defined(__TWS__) || defined(IBRT)) && !(defined(ANC_APP) || defined(AUDIO_OUTPUT_DAC2) \
                                                || defined(AUDIO_OUTPUT_DAC3) || defined(AUDIO_OUTPUT_DAC4))
#define AUDIO_OUTPUT_PA_ON_FADE_IN
#endif // !CHIP_BEST1000 && __TWS__
#elif defined(AUDIO_OUTPUT_DC_CALIB_ANA) && (defined(__TWS__) || defined(IBRT)) \
    && !(defined(ANC_APP) || defined(AUDIO_OUTPUT_DAC2) || defined(AUDIO_OUTPUT_DAC3) || defined(AUDIO_OUTPUT_DAC4))
#define AUDIO_OUTPUT_PA_ON_FADE_IN
#endif // !AUDIO_OUTPUT_DC_CALIB && AUDIO_OUTPUT_DC_CALIB_ANA && __TWS__

#if (defined(AUDIO_OUTPUT_PA_ON_FADE_IN) || defined(AUDIO_OUTPUT_PA_OFF_FADE_OUT)) \
    && (defined(AUDIO_OUTPUT_DAC2) || defined(AUDIO_OUTPUT_DAC3) || defined(AUDIO_OUTPUT_DAC4))
#error "AUDIO_OUTPUT_PA_ON_FADE_IN or AUDIO_OUTPUT_PA_OFF_FADE_OUT will" \
    "conflict with AUDIO_OUTPUT_DAC2 or AUDIO_OUTPUT_DAC3 AUDIO_OUTPUT_DAC4"
#endif

#define AF_FADE_OUT_SIGNAL_ID           15
#define AF_FADE_IN_SIGNAL_ID            14

#ifdef AF_SELF_THREAD_SUPPORT
/* AF_SELF_THREAD_SUPPORT implies RTOS (enforced by #error at top of file). */
/* Max time (ms) to wait for a self thread to quit */
#define AF_SELF_THREAD_QUIT_TIMEOUT_MS  100

#ifndef AF_SELF_THREAD_MAX_NUM
#define AF_SELF_THREAD_MAX_NUM  2
#endif

/* Sentinel tid written during slot reservation to prevent concurrent
 * callers from selecting the same slot (see af_self_thread_create). */
#define AF_SELF_THREAD_SLOT_RESERVED  ((osThreadId_t)(uintptr_t)-1)
#endif /* AF_SELF_THREAD_SUPPORT */

/* config params */
#define AF_CODEC_INST                   HAL_CODEC_ID_0
#define AF_BTPCM_INST                   HAL_BTPCM_ID_0

#define AF_DESC_LOC                     SYNC_FLAGS_LOC

#define AF_CPU_WAKE_USER                HAL_CPU_WAKE_LOCK_USER_AUDIOFLINGER

#define AF_CODEC_RIGHT_CHAN_ATTN        0.968277856 // -0.28 dB

#define AF_CODEC_VOL_UPDATE_STEP        0.00002

#define AF_CODEC_DC_MAX_SCALE           32767
#define AF_CODEC_DC_MAX_SCALE_2         0x7FFFFF // reg[23:0],singned

#define AF_CODEC_DC_STABLE_INTERVAL     MS_TO_TICKS(4)
#ifdef AUDIO_OUTPUT_PA_OFF_FADE_OUT
#define AF_CODEC_PA_RESTART_INTERVAL    MS_TO_TICKS(160)
#else
#define AF_CODEC_PA_RESTART_INTERVAL    MS_TO_TICKS(8)
#endif

// The following might have been defined in tgt_hardware.h
#ifndef AF_CODEC_FADE_IN_MS
#define AF_CODEC_FADE_IN_MS             20
#endif
#ifndef AF_CODEC_FADE_OUT_MS
#define AF_CODEC_FADE_OUT_MS            20
#endif
#define AF_CODEC_FADE_MIN_SAMPLE_CNT    200

#define PP_PINGPANG(v)                  (v == PP_PING ? PP_PANG : PP_PING)

#define AF_TUNE_LOCK_TIMEOUT_MS         1000

#ifndef AF_STACK_SIZE
#if BLE_AUDIO_ENABLED
#define AF_STACK_SIZE                   (1024*10)
#elif defined(AUDIO_ANC_FB_ADJ_MC)
#define AF_STACK_SIZE                   (1024*10)
#elif defined(BLE_WALKIE_TALKIE)
#define AF_STACK_SIZE                   (1024*32)
#else
#define AF_STACK_SIZE                   (1024*4)
#endif
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP)
#define DYNAMIC_AUDIO_BUFFER_COUNT
#endif

#ifdef DYNAMIC_AUDIO_BUFFER_COUNT
#define MAX_AUDIO_BUFFER_COUNT          16
#define MIN_AUDIO_BUFFER_COUNT          2
#define AUDIO_BUFFER_COUNT              (role->dma_desc_cnt)
#else
#define MAX_AUDIO_BUFFER_COUNT          4
#define AUDIO_BUFFER_COUNT              MAX_AUDIO_BUFFER_COUNT
#if (AUDIO_BUFFER_COUNT & 0x1)
#error "AUDIO_BUFFER_COUNT must be an even number"
#endif
#ifdef AF_DMA_PRE_IRQ
#if (AUDIO_BUFFER_COUNT < 4)
#error "AF_DMA_PRE_IRQ requires AUDIO_BUFFER_COUNT >= 4"
#endif
#endif
#endif

/* internal use */
enum AF_BOOL_T {
    AF_FALSE = 0,
    AF_TRUE = 1
};

enum AF_RESULT_T {
    AF_RES_SUCCESS = 0,
    AF_RES_FAILD = 1
};

enum AF_DAC_PA_STATE_T {
    AF_DAC_PA_NULL,
    AF_DAC_PA_ON_TRIGGER,
    AF_DAC_PA_ON_SOFT_START,
    AF_DAC_PA_OFF_TRIGGER,
    AF_DAC_PA_OFF_SOFT_END,
    AF_DAC_PA_OFF_SOFT_END_DONE,
    AF_DAC_PA_OFF_DC_START,
};

//status machine
enum AF_STATUS_T {
    AF_STATUS_NULL = 0x00,
    AF_STATUS_OPEN_CLOSE = 0x01,
    AF_STATUS_STREAM_OPEN_CLOSE = 0x02,
    AF_STATUS_STREAM_START_STOP = 0x04,
    AF_STATUS_MASK = 0x07,
};

struct af_stream_ctl_t {
    enum AF_PP_T pp_index;      //pingpong operate
    uint8_t pp_cnt;             //use to count the lost signals
    uint8_t status;             //status machine
    enum AUD_STREAM_USE_DEVICE_T use_device;

    uint32_t hdlr_intvl_ticks;
    uint32_t prev_hdlr_time;
    bool first_hdlr_proc;
    bool intvl_check_en;
    //bitmask of AF_STREAMING_STATUS_T (protected by int_lock)
    uint32_t streaming_status;
};

struct af_stream_cfg_t {
    //used inside
    struct af_stream_ctl_t ctl;

    //dma buf parameters, RAM can be alloced in different way
    uint8_t *dma_buf_ptr;
    uint32_t dma_buf_size;

    //store stream cfg parameters
    struct AF_STREAM_CONFIG_T cfg;

    //dma cfg parameters
#ifdef DYNAMIC_AUDIO_BUFFER_COUNT
    uint8_t dma_desc_cnt;
#endif
    struct HAL_DMA_DESC_T dma_desc[MAX_AUDIO_BUFFER_COUNT];
    struct HAL_DMA_CH_CFG_T dma_cfg;
    uint32_t dma_base;

    //callback function
    AF_STREAM_HANDLER_T handler;
};

#ifdef AF_SELF_THREAD_SUPPORT
/* AF_SELF_THREAD_SUPPORT implies RTOS (enforced by #error at top of file). */
/* Global self thread configuration (indexed 0..AF_SELF_THREAD_MAX_NUM-1).
 * Thread instances are decoupled from (id,stream) -- streams bind to
 * a thread instance via stream_mask using af_stream_bind_self_thread()
 * before open, and unbind via af_stream_unbind_self_thread() after close.
 * Separated from af_stream_cfg_t so that non-self-thread builds
 * incur no RAM overhead for these fields. */
struct af_self_thread_cfg_t {
    osThreadId_t  tid;           // Self thread ID
    volatile bool quit;          // Self thread quit flag
    volatile bool exited;        // Self thread exited flag
    char          name[16];      // Self thread name (copied from caller)
    void         *stack_mem;     // Stack memory; NULL for dynamic allocation
    uint32_t      stack_size;    // Stack size; 0 for RTOS default
    osPriority_t  prio;          // Thread priority (osPriorityNone for default)
    osMutexId_t   run_lock_mutex; // Run lock (created/destroyed with self thread)
    uint32_t      stream_mask;   // bitmap: bit (id*2+stream) marks bound streams
};
#endif /* AF_SELF_THREAD_SUPPORT */

#ifdef AF_DMA_PRE_IRQ
struct af_pre_irq_cfg_t {
    uint32_t irq_mask;
    uint32_t pre_irq_us;
    AF_STREAM_DMA_PRE_IRQ_T pre_irq_handler;
    AF_STREAM_DMA_IRQ_T irq_handler;
};
AF_DESC_LOC
static struct af_pre_irq_cfg_t pre_irq_cfg[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];
#endif

AF_DESC_LOC
static struct af_stream_cfg_t af_stream[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];
static uint8_t af_sig_lost_cnt[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];

#ifdef AF_DELAY_HANDLE_DMA_IRQ_SUPPORT
static struct af_delay_handle_dma_irq_context
{
    bool is_occupized;
    HWTIMER_ID timer;
    uint32_t stream_id;
    uint32_t stream;
    uint32_t (*cb)(uint32_t dummy);
    uint32_t dummy;
} _af_delay_handle_ctx = {0};
#endif

#ifdef AF_SELF_THREAD_SUPPORT
static struct af_self_thread_cfg_t af_self_thread_cfg[AF_SELF_THREAD_MAX_NUM];
#endif /* AF_SELF_THREAD_SUPPORT */

/* Global streaming-status callback (NULL = not registered).
 * Single callback shared by all streams; the (id, stream) args are
 * passed back to the callback so the receiver can identify the source.
 * Protected by int_lock, same as streaming_status. */
static AF_STREAM_STATUS_CB_T af_status_cb = NULL;

enum AF_CODEC_PLAY_HDLR_ID_T {
    AF_CODEC_PLAY_HDLR_ID_0,
#ifdef AUDIO_OUTPUT_DAC2
    AF_CODEC_PLAY_HDLR_ID_1,
#endif
#ifdef AUDIO_OUTPUT_DAC3
    AF_CODEC_PLAY_HDLR_ID_2,
#endif
#ifdef AUDIO_OUTPUT_DAC4
    AF_CODEC_PLAY_HDLR_ID_3,
#endif
    AF_CODEC_PLAY_HDLR_ID_QTY,
};

static AF_CODEC_PLAYBACK_POST_HANDLER_T codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_QTY];

#ifdef AUDIO_OUTPUT_DC_CALIB
static bool dac_dc_valid;
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
static int16_t dac_dc[2];
#endif
#endif

#if defined(AUDIO_OUTPUT_PA_ON_FADE_IN) || defined(AUDIO_OUTPUT_PA_OFF_FADE_OUT)
static volatile enum AF_DAC_PA_STATE_T dac_pa_state;
static uint32_t dac_dc_start_time;
static uint32_t dac_pa_stop_time;
#endif

#if defined(AUDIO_OUTPUT_PA_OFF_FADE_OUT) && defined(RTOS)
static osThreadId_t fade_thread_id;
#ifdef AF_STREAM_ID_0_PLAYBACK_FADEOUT
#error "Cannot enable 2 kinds of fade out codes at the same time"
#endif
#endif

#ifdef RTOS
static osThreadId_t af_thread_tid = NULL;

static void af_thread(void *argument);
static uint64_t os_thread_def_stack_af_thread[ROUND_UP(AF_STACK_SIZE, 8) / sizeof(uint64_t)];
static const osThreadAttr_t af_thread_attr = {
    .name = "audio_flinger",
    .attr_bits = osThreadDetached,
    .cb_mem = NULL,
    .cb_size = 0U,
    .stack_mem = os_thread_def_stack_af_thread,
    .stack_size = ROUND_UP(AF_STACK_SIZE, 8),
    .priority = osPriorityAboveNormal,
    .tz_module = 0U,
    .reserved = 0U,
};
static int af_default_priority;

osMutexId_t audioflinger_mutex_id = NULL;
static const osMutexAttr_t audioflinger_mutex_attr = {
    .name = "audioflinger_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};

#ifdef AF_SELF_THREAD_SUPPORT
static struct af_self_thread_cfg_t *af_self_thread_find_by_tid(osThreadId_t tid);
static struct af_self_thread_cfg_t *af_self_thread_find_bound(
    enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

/* Compute the stream_mask bit for (id, stream).
 * Each id owns AUD_STREAM_NUM consecutive bits (one per stream direction). */
static inline uint32_t af_self_thread_bit(enum AUD_STREAM_ID_T id,
                                          enum AUD_STREAM_T stream)
{
    return 1U << (id * AUD_STREAM_NUM + stream);
}
#endif

/* Handler run lock (priority-inherit mutex).
 * Acquired by callers of af_thread_stream_handler (e.g. af_thread)
 * while running, and by af_stream_stop to wait for any in-flight
 * handler to finish.
 *
 * This global lock is the single shared lock used by all streams
 * that do NOT have a dedicated self thread.  When AF_SELF_THREAD_SUPPORT
 * is enabled, each self thread instance has its own run_lock_mutex
 * in af_self_thread_cfg_t, used for streams bound to it.  The
 * AF_RUN_LOCK/UNLOCK macros select the bound self thread lock when
 * found, falling back to this global lock otherwise. */
static osMutexId_t af_run_lock_mutex_id = NULL;
static const osMutexAttr_t af_run_lock_mutex_attr = {
    .name = "af_run_lock",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};

static osMutexId_t af_tune_mutex_id = NULL;
static const osMutexAttr_t af_tune_mutex_attr = {
    .name = "af_tune_lock",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};

#else // !RTOS

static volatile uint32_t af_flag_lock;

#endif // RTOS

static AF_IRQ_NOTIFICATION_T irq_notif;
static AF_IRQ_NOTIFICATION_T voice_server_irq_notif;

#ifdef RTOS
#define AF_TUNE_LOCK()            do { \
    osStatus_t __lock_ret = osMutexAcquire(af_tune_mutex_id, AF_TUNE_LOCK_TIMEOUT_MS); \
    ASSERT(__lock_ret == osOK, "af_tune_lock timeout: ret=%d", __lock_ret); \
} while (0)
#define AF_TUNE_UNLOCK()          osMutexRelease(af_tune_mutex_id)

/* run_lock macros: used by handler and stop to synchronise access to
 * a stream's RUNNING state.
 *
 * With AF_SELF_THREAD_SUPPORT: each self thread instance has its own
 * run_lock_mutex in af_self_thread_cfg_t.  The macro finds the bound
 * thread via af_self_thread_find_bound() and uses its lock.  If no
 * thread is bound (stream uses default af_thread), fall back to the
 * shared global af_run_lock_mutex_id.
 *
 * Without AF_SELF_THREAD_SUPPORT: a single global lock is used. */
#ifdef AF_SELF_THREAD_SUPPORT
#define AF_RUN_LOCK(id, stream)   do { \
    struct af_self_thread_cfg_t *__rl_cfg = af_self_thread_find_bound(id, stream); \
    osMutexId_t __rl_m = (__rl_cfg != NULL) ? __rl_cfg->run_lock_mutex : NULL; \
    if (__rl_m == NULL) __rl_m = af_run_lock_mutex_id; \
    osStatus_t __rl_ret = osMutexAcquire(__rl_m, osWaitForever); \
    ASSERT(__rl_ret == osOK, "af_run_lock timeout: ret=%d", __rl_ret); \
} while (0)
#define AF_RUN_UNLOCK(id, stream) do { \
    struct af_self_thread_cfg_t *__rl_cfg = af_self_thread_find_bound(id, stream); \
    osMutexId_t __rl_m = (__rl_cfg != NULL) ? __rl_cfg->run_lock_mutex : NULL; \
    if (__rl_m == NULL) __rl_m = af_run_lock_mutex_id; \
    osMutexRelease(__rl_m); \
} while (0)
#else
#define AF_RUN_LOCK(id, stream)   do { \
    osStatus_t __rl_ret = osMutexAcquire(af_run_lock_mutex_id, osWaitForever); \
    ASSERT(__rl_ret == osOK, "af_run_lock timeout: ret=%d", __rl_ret); \
} while (0)
#define AF_RUN_UNLOCK(id, stream) osMutexRelease(af_run_lock_mutex_id)
#endif
#else
#define AF_TUNE_LOCK()            ((void)0)
#define AF_TUNE_UNLOCK()          ((void)0)
#define AF_RUN_LOCK(id, stream)   ((void)0)
#define AF_RUN_UNLOCK(id, stream) ((void)0)
#endif

#ifdef CODEC_DSD
static bool af_dsd_enabled;
#endif

#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
static enum AF_CODEC_CALIB_CMD_T af_codec_calib_cmd = CODEC_CALIB_CMD_CLOSE;
#endif

#ifdef CODEC_ERROR_HANDLING
static void af_supervisor_init(void);
static void af_ping_supervisor(enum AUD_STREAM_ID_T streamId, enum AUD_STREAM_T streamType);
static void af_update_stream_state(enum AUD_STREAM_ID_T streamId, enum AUD_STREAM_T streamType, bool isOn);
#endif

static uint32_t af_stream_setup_internal(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, const struct AF_STREAM_CONFIG_T *cfg, bool vol_only);

void af_lock_thread(void)
{
    void * POSSIBLY_UNUSED lr = __builtin_return_address(0);
#ifdef RTOS
    osThreadId_t tid = osThreadGetId();
#ifdef AF_SELF_THREAD_SUPPORT
    uint32_t lock = int_lock();
    for (uint32_t i = 0; i < AF_SELF_THREAD_MAX_NUM; i++) {
        if (af_self_thread_cfg[i].tid) {
            ASSERT(tid != af_self_thread_cfg[i].tid,
                   "audioflinger recursive lock by self thread %p. LR=%p", (void *)tid, (void *)lr);
        }
    }
    int_unlock(lock);
#endif
    ASSERT(tid != af_thread_tid, "audioflinger has been recursive lock by %p. LR=%p", (void *)tid, (void *)lr);
    osMutexAcquire(audioflinger_mutex_id, osWaitForever);
#else
    static void * POSSIBLY_UNUSED locked_lr;
    ASSERT(af_flag_lock == 0, "audioflinger has been locked by %p. LR=%p", (void *)locked_lr, (void *)lr);
    af_flag_lock = 1;
    locked_lr = lr;
#endif
}

void af_unlock_thread(void)
{
    void * POSSIBLY_UNUSED lr = __builtin_return_address(0);
#ifdef RTOS
    osMutexRelease(audioflinger_mutex_id);
#else
    static void * POSSIBLY_UNUSED unlocked_lr;
    ASSERT(af_flag_lock == 1, "audioflinger not locked before (lastly unlocked by %p). LR=%p", (void *)unlocked_lr, (void *)lr);
    af_flag_lock = 0;
    unlocked_lr = lr;
#endif
}

#if defined(RTOS) && defined(AF_STREAM_ID_0_PLAYBACK_FADEOUT)
uint32_t af_stream_playback_fadeout(enum AUD_STREAM_ID_T id, uint32_t ms)
{
    af_stream_sw_gain_playback_before_close_fadeout(id, AUD_STREAM_PLAYBACK, ms);
    return 0;
}
#endif // RTOS && AF_STREAM_ID_0_PLAYBACK_FADEOUT

static inline int af_get_role_id_stream(const struct af_stream_cfg_t *role,
                                        enum AUD_STREAM_ID_T *rid, enum AUD_STREAM_T *rstream)
{
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;

    for (id = 0; id < AUD_STREAM_ID_NUM; id++) {
        for (stream = 0; stream < AUD_STREAM_NUM; stream++) {
            if (role == &af_stream[id][stream]) {
                *rid = id;
                *rstream = stream;
                return 0;
            }
        }
    }

    return -1;
}

#ifdef AF_DMA_PRE_IRQ
static inline struct af_pre_irq_cfg_t *af_get_pre_irq_role(enum AUD_STREAM_ID_T id,
                                                           enum AUD_STREAM_T stream)
{
    ASSERT(id < AUD_STREAM_ID_NUM, "[%s] Bad id=%d", __func__, id);
    ASSERT(stream < AUD_STREAM_NUM, "[%s] Bad stream=%d", __func__, stream);

    return &pre_irq_cfg[id][stream];
}
#endif

//used by dma irq and af_thread
static inline struct af_stream_cfg_t *af_get_stream_role(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    ASSERT(id < AUD_STREAM_ID_NUM, "[%s] Bad id=%d", __func__, id);
    ASSERT(stream < AUD_STREAM_NUM, "[%s] Bad stream=%d", __func__, stream);

    return &af_stream[id][stream];
}

static void af_set_status(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, enum AF_STATUS_T status)
{
    struct af_stream_cfg_t *role = NULL;

    role = af_get_stream_role(id, stream);

    role->ctl.status |= status;
}

static void af_clear_status(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, enum AF_STATUS_T status)
{
    struct af_stream_cfg_t *role = NULL;

    role = af_get_stream_role(id, stream);

    role->ctl.status &= ~status;
}

static bool af_streaming_status_test(enum AUD_STREAM_ID_T id,
                                        enum AUD_STREAM_T stream,
                                        uint32_t bits)
{
    struct af_stream_cfg_t *role = af_get_stream_role(id, stream);

    uint32_t lock = int_lock();
    bool ret = (role->ctl.streaming_status & bits) != 0;
    int_unlock(lock);
    return ret;
}

static void af_streaming_status_set(enum AUD_STREAM_ID_T id,
                                     enum AUD_STREAM_T stream,
                                     uint32_t bits)
{
    struct af_stream_cfg_t *role = af_get_stream_role(id, stream);

    uint32_t lock = int_lock();
    role->ctl.streaming_status |= bits;
    uint32_t new_status = role->ctl.streaming_status;
    AF_STREAM_STATUS_CB_T cb = af_status_cb;
    int_unlock(lock);

    if (cb) {
        cb(id, stream, new_status);
    }
}

static void af_streaming_status_clear(enum AUD_STREAM_ID_T id,
                                       enum AUD_STREAM_T stream,
                                       uint32_t bits)
{
    struct af_stream_cfg_t *role = af_get_stream_role(id, stream);

    uint32_t lock = int_lock();
    role->ctl.streaming_status &= ~bits;
    uint32_t new_status = role->ctl.streaming_status;
    AF_STREAM_STATUS_CB_T cb = af_status_cb;
    int_unlock(lock);

    if (cb) {
        cb(id, stream, new_status);
    }
}

uint32_t af_stream_register_status_cb(AF_STREAM_STATUS_CB_T cb)
{
    if (cb == NULL) {
        return AF_RES_FAILD;
    }
    uint32_t lock = int_lock();
    af_status_cb = cb;
    int_unlock(lock);

    return AF_RES_SUCCESS;
}

uint32_t af_stream_unregister_status_cb(void)
{
    uint32_t lock = int_lock();
    af_status_cb = NULL;
    int_unlock(lock);

    return AF_RES_SUCCESS;
}

#ifdef AF_SELF_THREAD_SUPPORT
/* AF_SELF_THREAD_SUPPORT implies RTOS (enforced by #error at top of file). */
/* Find self thread config by tid. Returns NULL if not found.
 * Uses int_lock to protect reads against bind/unbind/destroy writes. */
static struct af_self_thread_cfg_t *af_self_thread_find_by_tid(osThreadId_t tid)
{
    struct af_self_thread_cfg_t *ret = NULL;
    uint32_t lock = int_lock();
    for (uint32_t i = 0; i < AF_SELF_THREAD_MAX_NUM; i++) {
        if (af_self_thread_cfg[i].tid == tid) {
            ret = &af_self_thread_cfg[i];
            break;
        }
    }
    int_unlock(lock);
    return ret;
}

/* Find self thread config that (id,stream) is bound to. Returns NULL if not found.
 * Uses int_lock to protect reads in IRQ context and thread context alike. */
static struct af_self_thread_cfg_t *af_self_thread_find_bound(
    enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t bit = af_self_thread_bit(id, stream);
    struct af_self_thread_cfg_t *ret = NULL;
    uint32_t lock = int_lock();
    for (uint32_t i = 0; i < AF_SELF_THREAD_MAX_NUM; i++) {
        if (af_self_thread_cfg[i].tid && (af_self_thread_cfg[i].stream_mask & bit)) {
            ret = &af_self_thread_cfg[i];
            break;
        }
    }
    int_unlock(lock);
    return ret;
}

/* Atomically set a stream bit in stream_mask */
static inline void af_self_thread_mask_set(struct af_self_thread_cfg_t *cfg, uint32_t bit)
{
    uint32_t lock = int_lock();
    cfg->stream_mask |= bit;
    int_unlock(lock);
}

/* Atomically clear a stream bit from stream_mask */
static inline void af_self_thread_mask_clear(struct af_self_thread_cfg_t *cfg, uint32_t bit)
{
    uint32_t lock = int_lock();
    cfg->stream_mask &= ~bit;
    int_unlock(lock);
}

/* Atomically clear all stream bits from stream_mask */
static inline void af_self_thread_mask_clear_all(struct af_self_thread_cfg_t *cfg)
{
    uint32_t lock = int_lock();
    cfg->stream_mask = 0;
    int_unlock(lock);
}
#endif /* AF_SELF_THREAD_SUPPORT */

//get current stream config parameters
uint32_t af_stream_get_cfg(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
                           struct AF_STREAM_CONFIG_T *cfg, bool needlock)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;

    if (needlock) {
        af_lock_thread();
    }
    role = af_get_stream_role(id, stream);
    //check stream is open
    if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
        *cfg = role->cfg;
        ret = AF_RES_SUCCESS;
    } else {
        ret = AF_RES_FAILD;
    }
    if (needlock) {
        af_unlock_thread();
    }
    return ret;
}

uint32_t af_stream_get_vol(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint8_t *vol_ptr, bool needlock)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;

    if (needlock) {
        af_lock_thread();
    }
    role = af_get_stream_role(id, stream);
    //check stream is open
    if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
        *vol_ptr = role->cfg.vol;
        ret = AF_RES_SUCCESS;
    } else {
        ret = AF_RES_FAILD;
    }
    if (needlock) {
        af_unlock_thread();
    }
    return ret;
}

uint32_t af_stream_set_vol(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint8_t vol)
{
    enum AF_RESULT_T ret;
    struct af_stream_cfg_t *role;

    AF_TRACE_DEBUG();

    ret = AF_RES_FAILD;

    af_lock_thread();

    role = af_get_stream_role(id, stream);
    TRACE(0, "[%s] id = %d, stream = %d", __func__, id, stream);

    //check stream is open
    if (!(role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE)) {
        TRACE(0, "[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    role->cfg.vol = vol;
    ret = af_stream_setup_internal(id, stream, &role->cfg, true);

_exit:
    af_unlock_thread();

    return ret;
}

#if 0
static void af_dump_cfg()
{
    struct af_stream_cfg_t *role = NULL;

    TRACE(0,"dump cfg.........start");
    //initial parameter
    for (uint8_t id=0; id< AUD_STREAM_ID_NUM; id++) {
        for (uint8_t stream=0; stream < AUD_STREAM_NUM; stream++) {
            role = af_get_stream_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);

            TRACE(2,"id = %d, stream = %d:", id, stream);
            TRACE(1,"ctl.use_device = %d", role->ctl.use_device);
            TRACE(1,"cfg.device = %d", role->cfg.device);
            TRACE(1,"dma_cfg.ch = %d", role->dma_cfg.ch);
        }
    }
    TRACE(0,"dump cfg.........end");
}
#endif

#ifdef AUDIO_OUTPUT_I2S_SW_GAIN
POSSIBLY_UNUSED
static void sw_gain_i2s_set_volume(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint32_t vol)
{
    af_stream_sw_gain_set_volume_level(id, stream, vol);
}
#endif

#ifdef AUDIO_OUTPUT_TDM_SW_GAIN
POSSIBLY_UNUSED
static void sw_gain_tdm_set_volume(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint32_t vol)
{
    af_stream_sw_gain_set_volume_level(id, stream, vol);
}
#endif

POSSIBLY_UNUSED
static enum AUD_STREAM_ID_T af_codec_get_stream_id(enum AUD_STREAM_USE_DEVICE_T device, enum AUD_STREAM_T stream)
{
    enum AUD_STREAM_ID_T id;
    struct af_stream_cfg_t *role;

    for (id = AUD_STREAM_ID_0; id < AUD_STREAM_ID_NUM; id++) {
        role = af_get_stream_role(id, stream);
        if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
            if (role->cfg.device == device) {
                break;
            }
        }
    }

    return id;
}

#ifdef AUDIO_OUTPUT_SW_GAIN
static void af_codec_dac1_output_gain_changed(float coef)
{
    enum AUD_STREAM_ID_T id;

    id = af_codec_get_stream_id(AUD_STREAM_USE_INT_CODEC, AUD_STREAM_PLAYBACK);
    if (id >= AUD_STREAM_ID_NUM) {
        return;
    }

    TRACE(1, "output_gain_change da1:%08d", (int32_t)(coef * 10000000));
    af_stream_sw_gain_set_gain_coef(id, AUD_STREAM_PLAYBACK, coef);
}
#endif /* AUDIO_OUTPUT_SW_GAIN */

#ifdef AUDIO_OUTPUT_DAC2_SW_GAIN
static void af_codec_dac2_output_gain_changed(float coef)
{
    enum AUD_STREAM_ID_T id;

    id = af_codec_get_stream_id(AUD_STREAM_USE_INT_CODEC2, AUD_STREAM_PLAYBACK);
    if (id >= AUD_STREAM_ID_NUM) {
        return;
    }

    af_stream_sw_gain_set_gain_coef(id, AUD_STREAM_PLAYBACK, coef);
}
#endif /* AUDIO_OUTPUT_DAC2_SW_GAIN */

#ifdef AUDIO_OUTPUT_DAC3_SW_GAIN
static void af_codec_dac3_output_gain_changed(float coef)
{
    enum AUD_STREAM_ID_T id;

    id = af_codec_get_stream_id(AUD_STREAM_USE_INT_CODEC3, AUD_STREAM_PLAYBACK);
    if (id >= AUD_STREAM_ID_NUM) {
        return;
    }

    af_stream_sw_gain_set_gain_coef(id, AUD_STREAM_PLAYBACK, coef);
}
#endif /* AUDIO_OUTPUT_DAC3_SW_GAIN */

#ifdef AUDIO_OUTPUT_DAC4_SW_GAIN
static void af_codec_dac4_output_gain_changed(float coef)
{
    enum AUD_STREAM_ID_T id;

    id = af_codec_get_stream_id(AUD_STREAM_USE_INT_CODEC4, AUD_STREAM_PLAYBACK);
    if (id >= AUD_STREAM_ID_NUM) {
        return;
    }

    af_stream_sw_gain_set_gain_coef(id, AUD_STREAM_PLAYBACK, coef);
}
#endif /* AUDIO_OUTPUT_DAC4_SW_GAIN */

static uint32_t POSSIBLY_UNUSED af_codec_get_sample_count(uint32_t size, enum AUD_BITS_T bits, enum AUD_CHANNEL_NUM_T chans)
{
    uint32_t div;

    if (bits <= AUD_BITS_16) {
        div = 2;
    } else {
        div = 4;
    }
    div *= chans;
    return size / div;
}

static void POSSIBLY_UNUSED af_zero_mem(void *dst, unsigned int size)
{
    uint32_t *d = dst;
    uint32_t count = size / 4;

    while (count--) {
        *d++ = 0;
    }
}

static bool af_codec_playback_pre_handler(uint8_t *buf, uint32_t len, const struct af_stream_cfg_t *role)
{
    uint32_t POSSIBLY_UNUSED time;

    if ((role->cfg.device == AUD_STREAM_USE_INT_CODEC2) ||
            (role->cfg.device == AUD_STREAM_USE_INT_CODEC3)) {
        return false;
    }
    if (0) {

#ifdef AUDIO_OUTPUT_PA_ON_FADE_IN
    } else if (dac_pa_state == AF_DAC_PA_ON_TRIGGER &&
            (time = hal_sys_timer_get()) - dac_dc_start_time >= AF_CODEC_DC_STABLE_INTERVAL &&
            time - dac_pa_stop_time >= AF_CODEC_PA_RESTART_INTERVAL) {
        analog_aud_codec_speaker_enable(true);
        dac_pa_state = AF_DAC_PA_NULL;
#endif // AUDIO_OUTPUT_PA_ON_FADE_IN

#ifdef AUDIO_OUTPUT_PA_OFF_FADE_OUT
    } else if (dac_pa_state == AF_DAC_PA_OFF_TRIGGER) {
        dac_dc_start_time = hal_sys_timer_get();
        dac_pa_state = AF_DAC_PA_OFF_DC_START;
    } else if (dac_pa_state == AF_DAC_PA_OFF_DC_START) {
        time = hal_sys_timer_get();
        if (time - dac_dc_start_time >= AF_CODEC_DC_STABLE_INTERVAL) {
            dac_pa_state = AF_DAC_PA_NULL;
            analog_aud_codec_speaker_enable(false);
            dac_pa_stop_time = time;
#ifdef RTOS
            osThreadFlagsSet(fade_thread_id, (1 << AF_FADE_OUT_SIGNAL_ID));
#endif
        }
#endif // AUDIO_OUTPUT_PA_OFF_FADE_OUT

    }

#if defined(AUDIO_OUTPUT_PA_ON_FADE_IN) || defined(AUDIO_OUTPUT_PA_OFF_FADE_OUT)
    if (dac_pa_state == AF_DAC_PA_ON_TRIGGER || dac_pa_state == AF_DAC_PA_OFF_DC_START) {
        af_zero_mem(buf, len);
        return true;
    }
#endif

    return false;
}

#ifdef AUDIO_OUTPUT_DC_CALIB_SW
static void af_codec_playback_sw_dc_calib(uint8_t *buf, uint32_t len, enum AUD_BITS_T bits, enum AUD_CHANNEL_NUM_T chans)
{
    uint32_t cnt;

    if (bits <= AUD_BITS_16) {
        int16_t *ptr16 = (int16_t *)buf;
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
        int16_t dc_l = dac_dc[0];
        int16_t dc_r = dac_dc[1];
#endif
        if (chans == AUD_CHANNEL_NUM_1) {
            cnt = len / sizeof(int16_t);
            while (cnt-- > 0) {
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
                *ptr16 = __SSAT(*ptr16 + dc_l, 16);
#endif
                ptr16++;
            }
        } else {
            cnt = len / sizeof(int16_t) / 2;
            while (cnt-- > 0) {
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
                *ptr16 = __SSAT(*ptr16 + dc_l, 16);
                *(ptr16 + 1) = __SSAT(*(ptr16 + 1) + dc_r, 16);
#endif
                ptr16 += 2;
            }
        }
    } else {
        int32_t *ptr32 = (int32_t *)buf;
        int32_t dac_bits =
#ifdef CHIP_BEST1000
            CODEC_PLAYBACK_BIT_DEPTH;
#else
            24;
#endif
        int32_t val_shift;

        if (dac_bits < 24) {
            val_shift = 24 - dac_bits;
        } else {
            val_shift = 0;
        }

#ifdef AUDIO_OUTPUT_DC_CALIB_SW
        int32_t dc_l = dac_dc[0] << 8;
        int32_t dc_r = dac_dc[1] << 8;
#endif
        if (chans == AUD_CHANNEL_NUM_1) {
            cnt = len / sizeof(int32_t);
            while (cnt-- > 0) {
#ifdef CORRECT_SAMPLE_VALUE
                *ptr32 = ((*ptr32) << (32 - dac_bits)) >> (32 - dac_bits);
#endif
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
                *ptr32 = __SSAT((*ptr32 + dc_l) >> val_shift, dac_bits);
#elif defined(CORRECT_SAMPLE_VALUE)
                *ptr32 = __SSAT(*ptr32 >> val_shift, dac_bits);
#else
                *ptr32 = *ptr32 >> val_shift;
#endif
                ptr32++;
            }
        } else {
            cnt = len / sizeof(int32_t) / 2;
            while (cnt-- > 0) {
#ifdef CORRECT_SAMPLE_VALUE
                *ptr32 = ((*ptr32) << (32 - dac_bits)) >> (32 - dac_bits);
                *(ptr32 + 1) = ((*(ptr32 + 1)) << (32 - dac_bits)) >> (32 - dac_bits);
#endif
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
                *ptr32 = __SSAT((*ptr32 + dc_l) >> val_shift, dac_bits);
                *(ptr32 + 1) = __SSAT((*(ptr32 + 1) + dc_r) >> val_shift, dac_bits);
#elif defined(CORRECT_SAMPLE_VALUE)
                *ptr32 = __SSAT(*ptr32 >> val_shift, dac_bits);
                *(ptr32 + 1) = __SSAT(*(ptr32 + 1) >> val_shift, dac_bits);
#else
                *ptr32 = *ptr32 >> val_shift;
                *(ptr32 + 1) = *(ptr32 + 1) >> val_shift;
#endif
                ptr32 += 2;
            }
        }
    }
}
#endif // AUDIO_OUTPUT_DC_CALIB_SW

static void af_codec_playback_post_handler(uint8_t *buf, uint32_t len, enum AUD_STREAM_ID_T id,
                                            const struct af_stream_cfg_t *role)
{
    POSSIBLY_UNUSED enum AUD_BITS_T bits;
    POSSIBLY_UNUSED enum AUD_CHANNEL_NUM_T chans;
    POSSIBLY_UNUSED uint32_t cnt;
    POSSIBLY_UNUSED enum AF_CODEC_PLAY_HDLR_ID_T hdlr_id = AF_CODEC_PLAY_HDLR_ID_0;

#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    if (af_codec_calib_cmd != CODEC_CALIB_CMD_CLOSE) {
        return;
    }
#endif
    bits = role->cfg.bits;
    chans = role->cfg.channel_num;

    if (0) {
#ifdef AUDIO_OUTPUT_DAC2
    } else if (role->cfg.device == AUD_STREAM_USE_INT_CODEC2) {
        hdlr_id = AF_CODEC_PLAY_HDLR_ID_1;
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (role->cfg.device == AUD_STREAM_USE_INT_CODEC3) {
        hdlr_id = AF_CODEC_PLAY_HDLR_ID_2;
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (role->cfg.device == AUD_STREAM_USE_INT_CODEC4) {
        hdlr_id = AF_CODEC_PLAY_HDLR_ID_3;
#endif
    } else {
        hdlr_id = AF_CODEC_PLAY_HDLR_ID_0;
    }

    if (af_stream_sw_gain_get_position(id, AUD_STREAM_PLAYBACK) == AF_STREAM_SW_GAIN_POS_NORMAL) {
        af_stream_sw_gain_playback_process(id, AUD_STREAM_PLAYBACK, buf, len);
    }

    if (codec_play_post_hdlr[hdlr_id]) {
        codec_play_post_hdlr[hdlr_id](buf, len, (void *)&role->cfg);
    }

#if defined(AUDIO_OUTPUT_INVERT_RIGHT_CHANNEL)
    if (chans == AUD_CHANNEL_NUM_2) {
        if (bits == AUD_BITS_16) {
            int16_t *buf16 = (int16_t *)buf;
            for (int i = 1; i < len / sizeof(int16_t); i += 2) {
                int32_t tmp = -buf16[i];
                buf16[i] = __SSAT(tmp, 16);
            }
        } else {
            int32_t *buf32 = (int32_t *)buf;
            for (int i = 1; i < len / sizeof(int32_t); i += 2) {
                int32_t tmp = -buf32[i];
                buf32[i] = __SSAT(tmp, 24);
            }
        }
    }
#endif

#if (defined(CHIP_BEST1000) || defined(CHIP_BEST2000)) && defined(AUDIO_OUTPUT_CALIB_GAIN_MISSMATCH)
    // gain must less than 1.0
    float gain = 0.9441f;
    if (chans == AUD_CHANNEL_NUM_2) {
        if (bits == AUD_BITS_16) {
            int16_t *buf16 = (int16_t *)buf;
            for (int i = 1; i < len / sizeof(int16_t); i += 2) {
                int32_t tmp = (int)(buf16[i + 1] * gain);
                buf16[i + 1] = __SSAT(tmp, 16);
            }
        } else {
            int32_t *buf32 = (int32_t *)buf;
            for (int i = 1; i < len / sizeof(int32_t); i += 2) {
                int32_t tmp = (int)(buf32[i + 1] * gain);
                buf32[i + 1] = __SSAT(tmp, 24);
            }
        }
    }
#endif

#if defined(AUDIO_OUTPUT_DC_CALIB_SW)
    af_codec_playback_sw_dc_calib(buf, len, bits, chans);
#elif defined(CHIP_BEST1000)
    if (bits == AUD_BITS_24 || bits == AUD_BITS_32) {
        int32_t *ptr32 = (int32_t *)buf;
        int32_t val_shift;

        if (bits == AUD_BITS_24) {
            val_shift = 24 - CODEC_PLAYBACK_BIT_DEPTH;
        } else {
            val_shift = 32 - CODEC_PLAYBACK_BIT_DEPTH;
        }

        cnt = len / sizeof(int32_t);
        while (cnt-- > 0) {
            *ptr32 >>= val_shift;
            ptr32++;
        }
    }
#endif

#if defined(CHIP_BEST1000) && defined(AUDIO_OUTPUT_GAIN_M60DB_CHECK)
    hal_codec_dac_gain_m60db_check(HAL_CODEC_PERF_TEST_M60DB);
#endif
}

static void _config_handler_interval_check(struct af_stream_cfg_t *role, const struct AF_STREAM_CONFIG_T *cfg)
{
    uint32_t rate;
    uint32_t samp_size;
    uint32_t us;
    uint32_t ticks;
    uint32_t tmp_samp_cnt;

    if (role->ctl.use_device == AUD_STREAM_USE_DPD_RX) {
        // Not support yet
        role->ctl.intvl_check_en = false;
        return;
    }

    role->ctl.intvl_check_en = true;

    rate = cfg->sample_rate;
    if (role->ctl.use_device == AUD_STREAM_USE_BT_PCM) {
        // BT-PCM is not a real PCM stream, but a CVSD or MSBC stream
        rate = AUD_SAMPRATE_8000;
    }

    if (cfg->bits == AUD_BITS_24 || cfg->bits == AUD_BITS_32) {
        samp_size = 4;
    } else {
        samp_size = 2;
    }

    tmp_samp_cnt = cfg->data_size / 2 / samp_size / cfg->channel_num;
    us = (uint32_t)((float)(tmp_samp_cnt) * 1000 / ((float)rate / 1000) + 0.5);
#ifdef TIMER1_BASE
    ticks = US_TO_FAST_TICKS(us);
#else
    ticks = US_TO_TICKS(us);
#endif

    role->ctl.hdlr_intvl_ticks = ticks;

#if 0
    enum AUD_STREAM_ID_T id = -1;
    enum AUD_STREAM_T stream = -1;

    af_get_role_id_stream(role, &id, &stream);

    TRACE(0, "[%s] id=%d stream=%d rate=%u samp_size=%d chans=%d size=%u us=%d",
          __func__, id, stream, rate, samp_size, role->cfg.channel_num, role->cfg.data_size, us);
#endif
}

static uint32_t _get_fast_time_stamp(void)
{
#ifdef TIMER1_BASE
    return hal_fast_sys_timer_get();
#else
    return hal_sys_timer_get();
#endif
}

static uint32_t _fast_time_to_us(uint32_t ticks)
{
#ifdef TIMER1_BASE
    return FAST_TICKS_TO_US(ticks);
#else
    return TICKS_TO_US(ticks);
#endif
}

#ifdef ADVANCE_FILL_ENABLED
void af_pre_fill_handler(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint8_t pre_fill_seq)
{
    uint8_t *buf=NULL;
    uint32_t len;
    struct af_stream_cfg_t *role=NULL;

    role = af_get_stream_role(id, stream);
    bool skip_handler = false;
    len = role->dma_buf_size / 2;
    //for cp delay
    if (0 == pre_fill_seq) {
        buf = role->dma_buf_ptr;
        role->handler(buf, len);
    } else {
        buf = role->dma_buf_ptr + (pre_fill_seq-1)*len;
        skip_handler = af_codec_playback_pre_handler(buf, len, role);
        if (!skip_handler) {
            role->handler(buf, len);
        }
        af_codec_playback_post_handler(buf, len, id, role);
    }
}
#endif

static inline void af_thread_stream_handler(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t lock;
    struct af_stream_cfg_t *role=NULL;
    uint32_t dma_addr=0, hw_pos=0;
    uint8_t *buf=NULL;
    uint32_t len;
    uint32_t pp_cnt;
    bool codec_playback=false;
    bool skip_handler=false;
    enum AF_PP_T pp_index;

    /* Caller must hold AF_RUN_LOCK. If stop has already cleared RUNNING
     * (while holding run_lock), we see it atomically and bail out.
     * Otherwise the caller holds run_lock for the entire handler
     * execution, so stop blocks until we finish. */
    if (!af_streaming_status_test(id, stream, AF_STREAMING_RUNNING)) {
        TRACE(0, "[%s] id=%d stream=%d is not in RUNNING state", __func__, id, stream);
        return;
    }

    role = af_get_stream_role(id, stream);

    if (role->handler && (role->ctl.status & AF_STATUS_STREAM_START_STOP)) {
        lock = int_lock();
        pp_cnt = role->ctl.pp_cnt;
        role->ctl.pp_cnt = 0;
        int_unlock(lock);

        af_sig_lost_cnt[id][stream] = pp_cnt - 1;
        if (af_sig_lost_cnt[id][stream]) {
            TRACE(3,"af_thread:WARNING: id=%d stream=%d lost %u signals, prio:%d, freq = %d",
                id, stream, af_sig_lost_cnt[id][stream], af_get_priority(), hal_cmu_sys_get_freq());
#ifdef IRQ_INFO_TRC
            print_irq_history();
#endif
#ifdef RTX_THREAD_INFO_TRC
            print_thread_history();
#endif
        }

        pp_index = role->ctl.pp_index;

        // Get PP index from accurate DMA pos
#ifdef DMA_RPC_CLI
        if (dma_rpcif_forward_enabled(id, stream)) {
            dma_addr = dma_rpc_get_cur_dma_addr(id, stream);
        } else
#endif
        {
            dma_addr = af_stream_get_cur_dma_addr(id, stream);
        }
        hw_pos = dma_addr - (uint32_t)role->dma_buf_ptr;
        if (hw_pos > role->dma_buf_size) {
            TRACE(3,"af_thread: Failed to get valid dma addr for id=%d stream=%d: 0x%08x", id, stream, dma_addr);
        }
#ifndef CHIP_BEST1000
        if (role->cfg.chan_sep_buf && role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
            uint32_t chan_size;

            chan_size = role->dma_buf_size / role->cfg.channel_num;

            if (hw_pos <= role->dma_buf_size) {
                hw_pos = hw_pos % chan_size;
                if (hw_pos < chan_size / 2) {
                    pp_index = PP_PANG;
                } else if (hw_pos < chan_size) {
                    pp_index = PP_PING;
                }
            }
            if (pp_index == PP_PING) {
                buf = role->dma_buf_ptr;
            } else {
                buf = role->dma_buf_ptr + chan_size / 2;
            }
        } else
#endif
        {
            if (hw_pos < role->dma_buf_size / 2) {
                pp_index = PP_PANG;
            } else if (hw_pos < role->dma_buf_size) {
                pp_index = PP_PING;
            }
            if (pp_index == PP_PING) {
                buf = role->dma_buf_ptr;
            } else {
                buf = role->dma_buf_ptr + role->dma_buf_size / 2;
            }
        }

        if (role->ctl.intvl_check_en) {
            bool intvl_err = false;
            uint32_t cur_fast_time = _get_fast_time_stamp();

            if (pp_index == role->ctl.pp_index) {
                if (cur_fast_time - role->ctl.prev_hdlr_time >= 2 * role->ctl.hdlr_intvl_ticks) {
                    intvl_err = true;
                }
            } else {
                intvl_err = true;
            }
            if (role->ctl.first_hdlr_proc) {
                role->ctl.first_hdlr_proc = false;
            } else {
                if (intvl_err) {
                    TRACE(3,"af_thread:WARNING: id=%d stream=%d hdlr intvl ERROR: %u us (expecting %u), prio:%d, freq = %d",
                          id, stream, _fast_time_to_us(cur_fast_time - role->ctl.prev_hdlr_time), _fast_time_to_us(role->ctl.hdlr_intvl_ticks),
                          af_get_priority(), hal_cmu_sys_get_freq());
#ifdef IRQ_INFO_TRC
                    print_irq_history();
#endif
#ifdef RTX_THREAD_INFO_TRC
                    print_thread_history();
#endif
                }
            }
            role->ctl.prev_hdlr_time = cur_fast_time;
        }

        role->ctl.pp_index = PP_PINGPANG(pp_index);

        if (stream == AUD_STREAM_PLAYBACK
                && ((role->ctl.use_device == AUD_STREAM_USE_INT_CODEC)
                    || (role->ctl.use_device == AUD_STREAM_USE_INT_CODEC2)
                    || (role->ctl.use_device == AUD_STREAM_USE_INT_CODEC3)
                    || (role->ctl.use_device == AUD_STREAM_USE_I2S0_MASTER)
                    || (role->ctl.use_device == AUD_STREAM_USE_I2S1_MASTER)
                    || (role->ctl.use_device == AUD_STREAM_USE_TDM0_MASTER)
                    || (role->ctl.use_device == AUD_STREAM_USE_TDM1_MASTER))) {
            codec_playback = true;
        } else {
            codec_playback = false;
        }

        skip_handler = false;
        len = role->dma_buf_size / 2;

#ifdef ENABLE_CAPTURE_RAMP
        if (stream == AUD_STREAM_CAPTURE &&
            af_stream_sw_gain_get_position(id, stream) == AF_STREAM_SW_GAIN_POS_NORMAL) {
            af_stream_sw_gain_capture_process(id, stream, buf, len);
        }
#endif

        if (codec_playback) {
            skip_handler = af_codec_playback_pre_handler(buf, len, role);
        }

        if (!skip_handler) {
            role->handler(buf, len);
        }

        if (codec_playback) {
            af_codec_playback_post_handler(buf, len, id, role);
        }

        if (stream == AUD_STREAM_PLAYBACK) {
            af_stream_sw_gain_playback_fadeout_process(id, stream, buf, len);
        }

        if (role->ctl.pp_cnt) {
            TRACE(3,"af_thread:WARNING: id=%d stream=%d hdlr ran too long (pp_cnt=%u), prio:%d, freq = %d",
                id, stream, role->ctl.pp_cnt, af_get_priority(), hal_cmu_sys_get_freq());
#ifdef IRQ_INFO_TRC
            print_irq_history();
#endif
#ifdef RTX_THREAD_INFO_TRC
            print_thread_history();
#endif
        }
    }
}

#ifdef AF_DELAY_HANDLE_DMA_IRQ_SUPPORT
static void af_trigger_delay_handle_dmairq_task(void *param)
{
#ifdef RTOS
    uint32_t signals = 0x01 << (_af_delay_handle_ctx.stream_id * 2 + _af_delay_handle_ctx.stream);
    osSignalSet(af_thread_tid, signals);
#endif
}

static void af_delay_handle_dma_irq_init()
{
    if (_af_delay_handle_ctx.timer == NULL)
    {
        _af_delay_handle_ctx.timer = hwtimer_alloc(af_trigger_delay_handle_dmairq_task, NULL);

        ASSERT(_af_delay_handle_ctx.timer, "HW Timer for Delay handle dma irq allocated fail");
    }
}

static bool af_delay_handle_dma_irq_check(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    if (_af_delay_handle_ctx.is_occupized == false)
    {
        return false;
    }

    if (_af_delay_handle_ctx.stream_id != (uint32_t)id ||
            _af_delay_handle_ctx.stream != (uint32_t)stream)
    {
        return false;
    }

    do
    {
        if (_af_delay_handle_ctx.cb != NULL) {
            uint32_t lock = int_lock();
            uint32_t ticks = _af_delay_handle_ctx.cb(_af_delay_handle_ctx.dummy);
            if (ticks == 0) {
                int_unlock(lock);
                break;
            }

            hwtimer_stop(_af_delay_handle_ctx.timer);
            hwtimer_start(_af_delay_handle_ctx.timer, ticks);
            int_unlock(lock);
        }

        return true;
    } while (0);

    return false;
}

static void af_delay_handle_dma_irq_stop(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    if (_af_delay_handle_ctx.stream_id != (uint32_t)id ||
            _af_delay_handle_ctx.stream != (uint32_t)stream)
    {
        return;
    }

    if (_af_delay_handle_ctx.timer != NULL)
    {
        hwtimer_stop(_af_delay_handle_ctx.timer);
    }
}
#endif

#ifdef RTOS

static void af_thread(void *argument)
{
    uint32_t signals = 0;
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;
#ifdef AF_SELF_THREAD_SUPPORT
    struct af_self_thread_cfg_t *self_role = (struct af_self_thread_cfg_t *)argument;
#endif

    while (1) {
        //wait any signal
        signals = osThreadFlagsWait(0x7FFFFFFF, osFlagsWaitAny, osWaitForever);
        // TRACE(3,"[%s] signals = %d", __func__, signals);

#ifdef AF_SELF_THREAD_SUPPORT
        if (self_role != NULL && self_role->quit) {
            self_role->exited = true;
            break;
        }
#endif

        if ((signals & osFlagsError) == 0U) {
            for (uint8_t i=0; i<AUD_STREAM_ID_NUM * AUD_STREAM_NUM; i++) {
                if (signals & (1 << i)) {
                    id = (enum AUD_STREAM_ID_T)(i >> 1);
                    stream = (enum AUD_STREAM_T)(i & 1);

#ifdef AF_DELAY_HANDLE_DMA_IRQ_SUPPORT
                    if (af_delay_handle_dma_irq_check(id, stream)) {
                        continue;
                    }
#endif

#ifdef CODEC_ERROR_HANDLING
                    af_ping_supervisor(id, stream);
#endif

                    AF_RUN_LOCK(id, stream);
                    af_thread_stream_handler(id, stream);
                    AF_RUN_UNLOCK(id, stream);
                }
            }
        } else {
            TRACE(2,"[%s] ERROR: signals = 0x%x", __func__, signals);
            continue;
        }
    }
    osThreadExit();
}

#else // !RTOS

#include "cmsis.h"
static volatile uint32_t af_flag_open;
static volatile uint32_t af_flag_signal;

static void af_set_flag(volatile uint32_t *flag, uint32_t set)
{
    uint32_t lock;

    lock = int_lock();
    *flag |= set;
    int_unlock(lock);
}

static void af_clear_flag(volatile uint32_t *flag, uint32_t clear)
{
    uint32_t lock;

    lock = int_lock();
    *flag &= ~clear;
    int_unlock(lock);
}

static bool af_flag_active(volatile uint32_t *flag, uint32_t bits)
{
    return !!(*flag & bits);
}

void af_thread(void const *argument)
{
    uint32_t lock;
    uint32_t i;
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;

    if (af_flag_open == 0) {
        return;
    }

    for (i = 0; i < AUD_STREAM_ID_NUM * AUD_STREAM_NUM; i++) {
        if (!af_flag_active(&af_flag_signal, 1 << i)) {
            continue;
        }
        af_clear_flag(&af_flag_signal, 1 << i);

        id = (enum AUD_STREAM_ID_T)(i >> 1);
        stream = (enum AUD_STREAM_T)(i & 1);

#ifdef CODEC_ERROR_HANDLING
        af_ping_supervisor(id, stream);
#endif
        AF_RUN_LOCK(id, stream);
        af_thread_stream_handler(id, stream);
        AF_RUN_UNLOCK(id, stream);
    }

    lock = int_lock();
    if (af_flag_signal == 0) {
        hal_cpu_wake_unlock(AF_CPU_WAKE_USER);
    }
    int_unlock(lock);
}

#endif // !RTOS

static void af_dma_irq_handler(uint8_t ch, uint32_t remain_dst_tsize, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    struct af_stream_cfg_t *role = NULL;

    //initial parameter
    for (uint8_t id = 0; id < AUD_STREAM_ID_NUM; id++) {
        for (uint8_t stream = 0; stream < AUD_STREAM_NUM; stream++) {
            role = af_get_stream_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);

            if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) && (role->dma_cfg.ch == ch)) {
#ifdef AF_DMA_PRE_IRQ
                struct af_pre_irq_cfg_t *pre_irq_role =
                    af_get_pre_irq_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);
                if (pre_irq_role->pre_irq_us > 0) {
                    // lli is the next buffer's DMA descriptor address.
                    // If lli is not the descriptor following the half-buffer or full-buffer
                    // boundary irq, it is the pre-irq. Require AF_IRQ_MASK_PRE to be set,
                    // otherwise pre-irq descriptors do not generate interrupts and any irq
                    // seen here must be a DMA boundary irq.
                    bool is_pre_irq = ((pre_irq_role->irq_mask & AF_IRQ_MASK_PRE) &&
                        lli != &role->dma_desc[1] &&
                        lli != &role->dma_desc[AUDIO_BUFFER_COUNT / 2 + 1]);
                    if (is_pre_irq) {
                        if (pre_irq_role->pre_irq_handler) {
                            uint32_t len = role->dma_buf_size / 2;
                            uint8_t *buf = (stream == AUD_STREAM_PLAYBACK) ?
                                (uint8_t *)lli->src : (uint8_t *)lli->dst;
                            pre_irq_role->pre_irq_handler(buf, len);
                        }
                    } else {
                        if (pre_irq_role->irq_handler) {
                            // Pass the just-completed (now idle) half buffer.
                            // lli->src/dst cannot be used here: at a boundary irq it
                            // points inside the in-use half and buf+len would overrun.
                            //   lli == &dma_desc[C/2+1]: half boundary -> 1st half done
                            //   lli == &dma_desc[1]:     full boundary -> 2nd half done
                            uint32_t len = role->dma_buf_size / 2;
                            uint8_t *buf =
                                (lli == &role->dma_desc[AUDIO_BUFFER_COUNT / 2 + 1]) ?
                                role->dma_buf_ptr : role->dma_buf_ptr + len;
                            pre_irq_role->irq_handler(buf, len);
                        }
                    }
                    // Decide whether to notify af_thread based on irq_mask.
                    uint32_t notify_bit = is_pre_irq ? AF_IRQ_NOTIFY_PRE : AF_IRQ_NOTIFY_DMA;
                    if (!(pre_irq_role->irq_mask & notify_bit)) {
                        // No af_thread notification needed: return directly
                        return;
                    }
                }
#endif
                role->ctl.pp_cnt++;
                // TRACE(4,"[%s] id = %d, stream = %d, ch = %d", __func__, id, stream, ch);
                // TRACE(2,"[%s] PLAYBACK pp_cnt = %d", __func__, role->ctl.pp_cnt);
                if (irq_notif) {
                    irq_notif(id, stream);
                }
                if (voice_server_irq_notif) {
                    voice_server_irq_notif(id, stream);
                }

                af_stream_sw_gain_set_stream_start_flag(id, stream);

#ifdef RTOS
#ifdef AF_SELF_THREAD_SUPPORT
                struct af_self_thread_cfg_t *irq_cfg =
                    af_self_thread_find_bound((enum AUD_STREAM_ID_T)id,
                                             (enum AUD_STREAM_T)stream);
                if (irq_cfg != NULL) {
                    osThreadFlagsSet(irq_cfg->tid,
                        0x01 << (id * 2 + stream));
                } else
#endif
                {
                    osThreadFlagsSet(af_thread_tid, 0x01 << (id * 2 + stream));
                }
#else
                af_set_flag(&af_flag_signal, 0x01 << (id * 2 + stream));
                hal_cpu_wake_lock(AF_CPU_WAKE_USER);
#endif
                return;
            }
        }
    }

    //invalid dma irq
    ASSERT(0, "[%s] ERROR: channel id = %d", __func__, ch);
}

#ifdef __CODEC_ASYNC_CLOSE__
static void af_codec_async_close(void)
{
    af_lock_thread();
    codec_int_close(CODEC_CLOSE_ASYNC_REAL);
    af_unlock_thread();
}
#endif

bool af_thread_is_current(void)
{
#ifdef RTOS
    osThreadId_t curr = osThreadGetId();

    if (curr == af_thread_tid) {
        return true;
    }
#ifdef AF_SELF_THREAD_SUPPORT
    if (af_self_thread_find_by_tid(curr) != NULL) {
        return true;
    }
#endif
#endif
    return false;
}

POSSIBLY_UNUSED static void af_set_dac_dc_offset(void)
{
#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    int32_t dc_l, dc_r;
    uint32_t max_dc, max_scale = AF_CODEC_DC_MAX_SCALE_2;
#else
    int16_t dc_l, dc_r;
    uint16_t max_dc, max_scale = AF_CODEC_DC_MAX_SCALE;
#endif
    float attn;

#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    // Dig DC value comes from calibration cfg structure
    hal_codec_get_dig_dc_calib_value_high_dre_gain(&dc_l, &dc_r);
#else
    // Dig DC value comes from EFUSE
    analog_aud_get_dc_calib_value(&dc_l, &dc_r);
#endif
    if (ABS(dc_l) >= ABS(dc_r)) {
        max_dc = ABS(dc_l);
    } else {
        max_dc = ABS(dc_r);
    }
    ASSERT(max_dc + 1 < max_scale, "Bad dc values: (%d, %d)", dc_l, dc_r);
    if (max_dc) {
        attn = 1 - (float)(max_dc + 1) / max_scale;
    } else {
        attn = 1;
    }
    hal_codec_set_dac_dc_gain_attn(attn);
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
    dac_dc[0] = dc_l;
    dac_dc[1] = dc_r;
#else
    hal_codec_set_dac_dc_offset(dc_l, dc_r);
#endif
}

uint32_t af_open(void)
{
    AF_TRACE_DEBUG();
    struct af_stream_cfg_t *role = NULL;

#ifdef RTOS
    if (audioflinger_mutex_id == NULL) {
        audioflinger_mutex_id = osMutexNew(&audioflinger_mutex_attr);
    }
    if (af_tune_mutex_id == NULL) {
        af_tune_mutex_id = osMutexNew(&af_tune_mutex_attr);
        ASSERT(af_tune_mutex_id, "af_tune_mutex create failed");
    }
    /* Create the shared global run_lock mutex.
     * The self thread lock (when AF_SELF_THREAD_SUPPORT is enabled) is
     * created on demand in af_self_thread_create() and destroyed in
     * af_self_thread_destroy(). */
    if (af_run_lock_mutex_id == NULL) {
        af_run_lock_mutex_id = osMutexNew(&af_run_lock_mutex_attr);
        ASSERT(af_run_lock_mutex_id, "af_run_lock_mutex create failed");
    }
#endif

    af_status_cb = NULL;

    af_lock_thread();

#ifdef AUDIO_OUTPUT_DC_CALIB
    if (!dac_dc_valid) {
        af_set_dac_dc_offset();
        dac_dc_valid = true;
    }
#endif

    af_stream_sw_gain_init();

#ifdef AUDIO_OUTPUT_SW_GAIN
    hal_codec_set_sw_output_coef_callback(af_codec_dac1_output_gain_changed);
#endif

#ifdef AUDIO_OUTPUT_DAC2_SW_GAIN
    hal_codec_set_dac2_sw_output_coef_callback(af_codec_dac2_output_gain_changed);
#endif

#ifdef AUDIO_OUTPUT_DAC3_SW_GAIN
    hal_codec_set_dac3_sw_output_coef_callback(af_codec_dac3_output_gain_changed);
#endif

#ifdef AUDIO_OUTPUT_DAC4_SW_GAIN
    hal_codec_set_dac4_sw_output_coef_callback(af_codec_dac4_output_gain_changed);
#endif

#ifdef __CODEC_ASYNC_CLOSE__
    codec_int_set_close_handler(af_codec_async_close);
#endif

    //initial parameters
    for (uint8_t id=0; id< AUD_STREAM_ID_NUM; id++) {
        for (uint8_t stream=0; stream < AUD_STREAM_NUM; stream++) {
            role = af_get_stream_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);

            if (role->ctl.status == AF_STATUS_NULL) {
                role->dma_buf_ptr = NULL;
                role->dma_buf_size = 0;
                role->ctl.status = AF_STATUS_OPEN_CLOSE;
                role->ctl.use_device = AUD_STREAM_USE_DEVICE_NULL;
                role->dma_cfg.ch = HAL_DMA_CHAN_NONE;
            } else {
                ASSERT(0, "[%s] ERROR: id = %d, stream = %d", __func__, id, stream);
            }
        }
    }

#ifdef AF_SELF_THREAD_SUPPORT
    /* AF_SELF_THREAD_SUPPORT implies RTOS (enforced by #error at top of file). */
    /* Initialize global self thread config. */
    for (uint8_t i = 0; i < AF_SELF_THREAD_MAX_NUM; i++) {
        af_self_thread_cfg[i].tid = NULL;
        af_self_thread_cfg[i].quit = false;
        af_self_thread_cfg[i].exited = false;
        af_self_thread_cfg[i].name[0] = '\0';
        af_self_thread_cfg[i].stack_mem = NULL;
        af_self_thread_cfg[i].stack_size = 0;
        af_self_thread_cfg[i].prio = osPriorityNone;
        af_self_thread_cfg[i].run_lock_mutex = NULL;
        af_self_thread_mask_clear_all(&af_self_thread_cfg[i]);
    }
#endif /* AF_SELF_THREAD_SUPPORT */

#ifdef RTOS
    if (af_thread_tid == NULL) {
        af_thread_tid = osThreadNew(af_thread, NULL, &af_thread_attr);
        af_default_priority = af_get_priority();
    }
#endif

    af_unlock_thread();

#ifdef CODEC_ERROR_HANDLING
    af_supervisor_init();
#endif
    return AF_RES_SUCCESS;
}

static void af_stream_update_dma_buffer(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, struct af_stream_cfg_t *role, const struct AF_STREAM_CONFIG_T *cfg)
{
    int i;
    enum HAL_DMA_RET_T dma_ret;
    struct HAL_DMA_DESC_T *dma_desc, *next_desc;
    struct HAL_DMA_CH_CFG_T *dma_cfg;
    int irq;
    uint32_t desc_xfer_size;
    uint32_t align;
    uint8_t samp_size;
    enum HAL_DMA_WIDTH_T width;
#ifndef CHIP_BEST1000
    bool dma_2d_en;
    uint32_t chan_desc_xfer_size = 0;
#endif
#ifdef AF_DMA_PRE_IRQ
    struct af_pre_irq_cfg_t *pre_irq_role = af_get_pre_irq_role(id, stream);
    uint32_t pre_irq_us = pre_irq_role->pre_irq_us;
    uint32_t pre_desc_xfer_size = 0;
    uint32_t total_desc_xfer_size = 0;
#endif

    dma_desc = &role->dma_desc[0];
    dma_cfg = &role->dma_cfg;

#ifdef CODEC_DSD
    if (stream == AUD_STREAM_PLAYBACK && role->cfg.device == AUD_STREAM_USE_INT_CODEC) {
        if (dma_cfg->dst_periph == HAL_AUDMA_DSD_TX) {
            dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
        } else {
            dma_cfg->dst_bsize = HAL_DMA_BSIZE_4;
        }
    }
#endif

    if (role->cfg.device == AUD_STREAM_USE_BT_PCM) {
        dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->src_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->try_burst = 0;
    }

    role->dma_buf_ptr = cfg->data_ptr;
    role->dma_buf_size = cfg->data_size;

    if (cfg->bits == AUD_BITS_24 || cfg->bits == AUD_BITS_32) {
        width = HAL_DMA_WIDTH_WORD;
        samp_size = 4;
    } else if (cfg->bits == AUD_BITS_16) {
        width = HAL_DMA_WIDTH_HALFWORD;
        samp_size = 2;
    } else {
        ASSERT(false, "%s: Invalid stream config bits=%d", __func__, cfg->bits);
        width = HAL_DMA_WIDTH_BYTE;
        samp_size = 1;
    }

#ifdef DYNAMIC_AUDIO_BUFFER_COUNT
    uint32_t desc_cnt;

    desc_cnt = (cfg->data_size / samp_size + HAL_DMA_MAX_DESC_XFER_SIZE - 1) / HAL_DMA_MAX_DESC_XFER_SIZE;
    if (desc_cnt < 2) {
        desc_cnt = 2;
    } else if (desc_cnt & (desc_cnt - 1)) {
        desc_cnt = 1 << (31 - __CLZ(desc_cnt) + 1);
    }
    TRACE(4,"%s: desc_cnt=%u data_size=%u samp_size=%u", __func__, desc_cnt, cfg->data_size, samp_size);
    ASSERT(MIN_AUDIO_BUFFER_COUNT <= desc_cnt && desc_cnt <= MAX_AUDIO_BUFFER_COUNT, "%s: Bad desc_cnt=%u", __func__, desc_cnt);
    role->dma_desc_cnt = desc_cnt;
#endif

    desc_xfer_size = cfg->data_size / AUDIO_BUFFER_COUNT;

#ifndef CHIP_BEST1000
    if (cfg->chan_sep_buf && cfg->channel_num > AUD_CHANNEL_NUM_1) {
        dma_2d_en = true;
    } else {
        dma_2d_en = false;
    }

    if (dma_2d_en) {
        enum HAL_DMA_BSIZE_T bsize;
        uint8_t burst_size;

        chan_desc_xfer_size = desc_xfer_size / cfg->channel_num;

        if (stream == AUD_STREAM_PLAYBACK) {
            bsize = dma_cfg->src_bsize;
        } else {
            bsize = dma_cfg->dst_bsize;
        }
        if (bsize == HAL_DMA_BSIZE_1) {
            burst_size = 1;
        } else if (bsize == HAL_DMA_BSIZE_4) {
            burst_size = 4;
        } else {
            burst_size = 8;
        }
        align = burst_size * samp_size * cfg->channel_num;
        // Ensure word-aligned too
        if (align & 0x1) {
            align *= 4;
        } else if (align & 0x2) {
            align *= 2;
        }
    } else
#endif
    {
        align = 4;
    }
#ifdef AF_DMA_PRE_IRQ
    // desc_cnt is a runtime value under DYNAMIC_AUDIO_BUFFER_COUNT and can drop below 4.
    // AF_DMA_PRE_IRQ splits the buffer into unevenly-sized descriptors, but the 2D
    // startup parameters in af_stream_start() assume equal length, corrupting the
    // 2D address sequence. Reject the combination.
    if (pre_irq_us > 0) {
        ASSERT(AUDIO_BUFFER_COUNT >= 4,
               "[%s] ERROR: AF_DMA_PRE_IRQ requires AUDIO_BUFFER_COUNT >= 4, got %u",
               __func__, (uint32_t)AUDIO_BUFFER_COUNT);
#ifndef CHIP_BEST1000
        ASSERT(!dma_2d_en,
               "[%s] ERROR: AF_DMA_PRE_IRQ is not supported with 2D DMA", __func__);
#endif
    }
#endif
    ASSERT(desc_xfer_size * AUDIO_BUFFER_COUNT == cfg->data_size && (desc_xfer_size % align) == 0,
           "%s: Dma data size is not aligned: data_size=%u AUDIO_BUFFER_COUNT=%u align=%u",
           __func__, cfg->data_size, AUDIO_BUFFER_COUNT, align);

    dma_cfg->dst_width = width;
    dma_cfg->src_width = width;
    dma_cfg->src_tsize = desc_xfer_size / samp_size;

    for (i = 0; i < AUDIO_BUFFER_COUNT; i++) {
        if (i == AUDIO_BUFFER_COUNT - 1) {
            next_desc = &dma_desc[0];
            irq = 1;
        } else {
            next_desc = &dma_desc[i + 1];
            if (i == AUDIO_BUFFER_COUNT / 2 - 1) {
                irq = 1;
            } else {
                irq = 0;
            }
        }

        if (stream == AUD_STREAM_PLAYBACK) {
#ifndef CHIP_BEST1000
            if (dma_2d_en) {
                dma_cfg->src = (uint32_t)(role->dma_buf_ptr + chan_desc_xfer_size * i);
            } else
#endif
            {
                dma_cfg->src = (uint32_t)(role->dma_buf_ptr + desc_xfer_size * i);
            }
        } else {
#ifndef CHIP_BEST1000
            if (dma_2d_en) {
                dma_cfg->dst = (uint32_t)(role->dma_buf_ptr + chan_desc_xfer_size * i);
            } else
#endif
            {
                dma_cfg->dst = (uint32_t)(role->dma_buf_ptr + desc_xfer_size * i);
            }
        }

#ifdef AF_DMA_PRE_IRQ
        if (pre_irq_us > 0) {
            // Convert pre_irq_us to the number of samples, rounding UP to the next sample.
            // The underlying granularity is one sample period (e.g. 22.7us @ 44.1K),
            // so the actual pre-irq time is never less than pre_irq_us.
            // Use 64-bit math to avoid overflow of pre_irq_us * sample_rate.
            if (i == 0) {
                uint64_t pre_sample_cnt =
                    (((uint64_t)pre_irq_us * cfg->sample_rate) + (1000000 - 1)) / 1000000;
                pre_desc_xfer_size = (uint32_t)(pre_sample_cnt * cfg->channel_num * samp_size);
                // Round UP to the align boundary to keep the DMA transfer size aligned
                pre_desc_xfer_size = (pre_desc_xfer_size + align - 1) / align * align;
                uint32_t pre_total = pre_desc_xfer_size * (AUDIO_BUFFER_COUNT / 2 - 1);
                if (pre_total < cfg->data_size / 2) {
                    // The boundary (remainder) descriptors at i==0 and i==count/2 carry
                    // rem = data_size/2 - pre_total bytes. They must also form valid
                    // DMA blocks: at least one aligned unit, and channel-aligned for
                    // multi-channel/2D mode.
                    uint32_t rem = (cfg->data_size / 2) - pre_total;
                    ASSERT(pre_desc_xfer_size > 0 &&
                           rem >= align && (rem % align) == 0 &&
                           (rem % (cfg->channel_num * samp_size)) == 0,
                           "[%s] ERROR: pre_irq_us %u too large or too small: pre_total=%u "
                           "rem=%u data_size/2=%u pre_desc_xfer_size=%u align=%u",
                           __func__, pre_irq_us, pre_total, rem, cfg->data_size / 2,
                           pre_desc_xfer_size, align);
                    // The rem block is a single DMA descriptor and is ~data_size/2,
                    // so it can exceed the hardware per-descriptor transfer limit.
                    ASSERT(rem / samp_size <= HAL_DMA_MAX_DESC_XFER_SIZE,
                           "[%s] ERROR: rem block src_tsize %u exceeds "
                           "HAL_DMA_MAX_DESC_XFER_SIZE %u: pre_irq_us=%u rem=%u "
                           "data_size=%u samp_size=%u",
                           __func__, rem / samp_size,
                           (uint32_t)HAL_DMA_MAX_DESC_XFER_SIZE, pre_irq_us, rem,
                           cfg->data_size, samp_size);
                } else {
                    ASSERT(0,
                           "[%s] ERROR: pre_irq_us %u too large: pre_total=%u "
                           "data_size/2=%u pre_desc_xfer_size=%u",
                           __func__, pre_irq_us, pre_total, cfg->data_size / 2,
                           pre_desc_xfer_size);
                }
            }

            // 2D DMA is rejected above, so only the flat (non-2D) layout exists here.
            if (stream == AUD_STREAM_PLAYBACK) {
                dma_cfg->src = (uint32_t)(role->dma_buf_ptr + total_desc_xfer_size);
            } else {
                dma_cfg->dst = (uint32_t)(role->dma_buf_ptr + total_desc_xfer_size);
            }
            // Apply irq_mask: bit0/bit1 enable DMA/pre irq, bit2/bit3 control whether
            // the corresponding irq notifies af_thread.
            irq = 0;
            if ((i == AUDIO_BUFFER_COUNT / 2 - 1) || (i == AUDIO_BUFFER_COUNT - 1)) {
                if (pre_irq_role->irq_mask & AF_IRQ_MASK_DMA) {
                    irq = 1;
                }
            }
            if ((i == AUDIO_BUFFER_COUNT / 2 - 2) || (i == AUDIO_BUFFER_COUNT - 2)) {
                if (pre_irq_role->irq_mask & AF_IRQ_MASK_PRE) {
                    irq = 1;
                }
            }
            // Unevenly set dma_cfg->src_tsize based on pre_desc_xfer_size:
            // first and half-buffer descriptors carry the remainder, others use pre_desc_xfer_size
            if ((i == 0) || (i == AUDIO_BUFFER_COUNT / 2)) {
                desc_xfer_size =
                    (cfg->data_size / 2) - (pre_desc_xfer_size * (AUDIO_BUFFER_COUNT / 2 - 1));
                dma_cfg->src_tsize = desc_xfer_size / samp_size;
            } else {
                desc_xfer_size = pre_desc_xfer_size;
                dma_cfg->src_tsize = desc_xfer_size / samp_size;
            }
            total_desc_xfer_size += desc_xfer_size;
            TRACE(5, "[%s] buff %d, cfg->data_size %d, desc_xfer_size %d, dma_cfg->src_tsize %d",
                  __func__, i, cfg->data_size, desc_xfer_size, dma_cfg->src_tsize);
        }
#endif

#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_ret = dma_rpc_init_desc(&dma_desc[i], dma_cfg, next_desc, irq);
        } else
#endif
        {
            dma_ret = hal_audma_init_desc(&dma_desc[i], dma_cfg, next_desc, irq);
        }
        ASSERT(dma_ret == HAL_DMA_OK, "[%s] Failed to init dma desc for stream %d: ret=%d", __func__, stream, dma_ret);
    }

    _config_handler_interval_check(role, cfg);
}

// Support memory<-->peripheral
// Note: Do not support peripheral <--> peripheral

uint32_t af_stream_open(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, const struct AF_STREAM_CONFIG_T *cfg)
{
    AF_TRACE_DEBUG();
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;
    struct HAL_DMA_CH_CFG_T *dma_cfg = NULL;
    enum AF_STREAM_SW_GAIN_TYPE_T gain_type = DEFAULT_SW_GAIN_TYPE;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    ASSERT(cfg->data_ptr != NULL, "[%s] ERROR: data_ptr == NULL!!!", __func__);
    ASSERT(((uint32_t)cfg->data_ptr) % 4 == 0, "[%s] ERROR: data_ptr(%p) is not align!!!", __func__, cfg->data_ptr);
    ASSERT(cfg->data_size != 0, "[%s] ERROR: data_size == 0!!!", __func__);
#ifndef CHIP_BEST1000
    if (cfg->chan_sep_buf && cfg->channel_num > AUD_CHANNEL_NUM_1) {
        ASSERT(cfg->device == AUD_STREAM_USE_INT_CODEC || cfg->device == AUD_STREAM_USE_INT_CODEC2 ||
               cfg->device == AUD_STREAM_USE_INT_CODEC3 ||
               cfg->device == AUD_STREAM_USE_I2S0_MASTER || cfg->device == AUD_STREAM_USE_I2S0_SLAVE ||
               cfg->device == AUD_STREAM_USE_I2S1_MASTER || cfg->device == AUD_STREAM_USE_I2S1_SLAVE ||
               cfg->device == AUD_STREAM_USE_TDM0_MASTER || cfg->device == AUD_STREAM_USE_TDM0_SLAVE ||
               cfg->device == AUD_STREAM_USE_TDM1_MASTER || cfg->device == AUD_STREAM_USE_TDM1_SLAVE,
               "[%s] ERROR: Unsupport chan_sep_buf for device %d", __func__, cfg->device);
    }
#endif

    ret = AF_RES_FAILD;

    af_lock_thread();

    af_streaming_status_set(id, stream, AF_STREAMING_OPENING);

    //check af is open
    if (role->ctl.status != AF_STATUS_OPEN_CLOSE) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        goto _exit;
    }

    role->cfg = *cfg;

    device = cfg->device;
    role->ctl.use_device = device;

    dma_cfg = &role->dma_cfg;
    memset(dma_cfg, 0, sizeof(*dma_cfg));

    if (device == AUD_STREAM_USE_BT_PCM) {
        dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->src_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->try_burst = 0;
    } else {
        dma_cfg->dst_bsize = HAL_DMA_BSIZE_4;

#ifndef CHIP_BEST1000
        // If channel num > 1, burst size should be set to 1 for:
        // 1) all playback streams with 2D DMA enabled; or
        // 2) internal codec capture streams with 2D DMA disabled.
        if (cfg->channel_num > AUD_CHANNEL_NUM_1 &&
                ((stream == AUD_STREAM_PLAYBACK && cfg->chan_sep_buf) ||
                 (stream == AUD_STREAM_CAPTURE && !cfg->chan_sep_buf &&
                  (device == AUD_STREAM_USE_INT_CODEC
                   || device == AUD_STREAM_USE_INT_CODEC2
                   || device == AUD_STREAM_USE_INT_CODEC3)))) {
            dma_cfg->src_bsize = HAL_DMA_BSIZE_1;
        } else
#endif
        {
            dma_cfg->src_bsize = HAL_DMA_BSIZE_4;
        }
        dma_cfg->try_burst = 1;
    }

    dma_cfg->handler = af_dma_irq_handler;

    if (stream == AUD_STREAM_PLAYBACK) {
        AF_TRACE_DEBUG();
        dma_cfg->src_periph = (enum HAL_DMA_PERIPH_T)0;
        dma_cfg->type = HAL_DMA_FLOW_M2P_DMA;

#ifdef I2S_PLAYBACK_USE_ADCX
        i2s_playback_open(device);
#endif

        //open device and stream
        if (0) {
#ifdef AF_DEVICE_EXT_CODEC
        } else if (device == AUD_STREAM_USE_EXT_CODEC) {
            AF_TRACE_DEBUG();
            tlv32aic32_open();
            tlv32aic32_stream_open(stream);

            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#endif
#ifdef AF_DEVICE_I2S
        } else if (device == AUD_STREAM_USE_I2S0_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
        } else if (device == AUD_STREAM_USE_I2S0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_I2S1_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
        } else if (device == AUD_STREAM_USE_I2S1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
#endif
#endif
#ifdef AF_DEVICE_TDM
        } else if (device == AUD_STREAM_USE_TDM0_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
        } else if (device == AUD_STREAM_USE_TDM0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_TDM1_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
        } else if (device == AUD_STREAM_USE_TDM1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
        } else if (device == AUD_STREAM_USE_INT_CODEC) {
            AF_TRACE_DEBUG();
            codec_int_open();
            codec_int_stream_open(stream);
#ifdef CODEC_DSD
            if (af_dsd_enabled) {
                dma_cfg->dst_periph = HAL_AUDMA_DSD_TX;
                dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
            } else
#endif
            {
                dma_cfg->dst_periph = HAL_AUDMA_CODEC_TX;
            }
#endif
#ifdef AUDIO_OUTPUT_DAC2
        } else if (device == AUD_STREAM_USE_INT_CODEC2) {
            AF_TRACE_DEBUG();
            codec2_int_open();
            codec2_int_stream_open(stream);
            dma_cfg->dst_periph = HAL_AUDMA_CODEC_TX2;
#endif
#ifdef AUDIO_OUTPUT_DAC3
        } else if (device == AUD_STREAM_USE_INT_CODEC3) {
            AF_TRACE_DEBUG();
            codec3_int_open();
            codec3_int_stream_open(stream);
            dma_cfg->dst_periph = HAL_AUDMA_CODEC_TX3;
#endif
#ifdef AUDIO_OUTPUT_DAC4
        } else if (device == AUD_STREAM_USE_INT_CODEC4) {
            AF_TRACE_DEBUG();
            codec4_int_open();
            codec4_int_stream_open(stream);
            dma_cfg->dst_periph = HAL_AUDMA_CODEC_TX4;
#ifdef AUDIO_OUTPUT_DAC4_SW_GAIN
#ifdef AUDIO_OUTPUT_DAC4_SW_LIMITER
            FLOATLIMITER_ERROR limiter_err;

            Dac4FloatLimiterP = CreateFloatLimiter(Dac4FloatLimiterMem, FL_ATTACK_DEFAULT_MS, FL_RELEASE_DEFAULT_MS, FL_THRESHOLD, MAX_CHANEL, MAX_SAMPLERATE, MAX_SAMPLEBIT);

            limiter_err = SetFloatLimiterNChannels(Dac4FloatLimiterP, cfg->channel_num);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleRate(Dac4FloatLimiterP, cfg->sample_rate);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleBit(Dac4FloatLimiterP, cfg->bits);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
#endif
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#endif /* #ifdef AUDIO_OUTPUT_DAC4_SW_GAIN */
#endif
#ifdef AF_DEVICE_SPDIF
        } else if (device == AUD_STREAM_USE_SPDIF0) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_0, stream);
            dma_cfg->dst_periph = HAL_AUDMA_SPDIF0_TX;
#ifdef SPDIF1_BASE
        } else if (device == AUD_STREAM_USE_SPDIF1) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_1, stream);
            dma_cfg->dst_periph = HAL_AUDMA_SPDIF1_TX;
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
        } else if (device == AUD_STREAM_USE_BT_PCM) {
            AF_TRACE_DEBUG();
            hal_btpcm_open(AF_BTPCM_INST, stream);
            dma_cfg->dst_periph = HAL_AUDMA_BTPCM_TX;
#endif
#ifdef AUDIO_ANC_FB_MC
        } else if (device == AUD_STREAM_USE_MC) {
            AF_TRACE_DEBUG();
            hal_codec_mc_enable();
            dma_cfg->dst_periph = HAL_AUDMA_MC_RX;
#endif
        } else {
            ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
        }

#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_cfg->ch = dma_rpc_get_chan(dma_cfg->dst_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = dma_rpc_get_base_addr(dma_cfg->ch);
        } else
#endif
        {
            dma_cfg->ch = hal_audma_get_chan(dma_cfg->dst_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = hal_audma_get_base_addr(dma_cfg->ch);
        }

    } else { // CAPTURE
        AF_TRACE_DEBUG();
        dma_cfg->dst_periph = (enum HAL_DMA_PERIPH_T)0;
        dma_cfg->type = HAL_DMA_FLOW_P2M_DMA;

        //open device and stream
        if (0) {
#ifdef AF_DEVICE_EXT_CODEC
        } else if (device == AUD_STREAM_USE_EXT_CODEC) {
            AF_TRACE_DEBUG();
            tlv32aic32_open();
            tlv32aic32_stream_open(stream);

            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
#endif
#ifdef AF_DEVICE_I2S
        } else if (device == AUD_STREAM_USE_I2S0_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
        } else if (device == AUD_STREAM_USE_I2S0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_I2S1_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
        } else if (device == AUD_STREAM_USE_I2S1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
#endif
#endif
#ifdef AF_DEVICE_TDM
        } else if (device == AUD_STREAM_USE_TDM0_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
            AF_TRACE_DEBUG();
        } else if (device == AUD_STREAM_USE_TDM0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_TDM1_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
        } else if (device == AUD_STREAM_USE_TDM1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
        } else if (device == AUD_STREAM_USE_INT_CODEC) {
            AF_TRACE_DEBUG();
            codec_int_open();
            codec_int_stream_open(stream);
            dma_cfg->src_periph = HAL_AUDMA_CODEC_RX;
#endif
#ifdef AUDIO_OUTPUT_DAC2
        } else if (device == AUD_STREAM_USE_INT_CODEC2) {
            AF_TRACE_DEBUG();
            codec2_int_open();
            codec2_int_stream_open(stream);
            dma_cfg->src_periph = HAL_AUDMA_CODEC_RX2;
#endif
#ifdef AUDIO_OUTPUT_DAC3
        } else if (device == AUD_STREAM_USE_INT_CODEC3) {
            AF_TRACE_DEBUG();
            codec3_int_open();
            codec3_int_stream_open(stream);
            dma_cfg->src_periph = HAL_AUDMA_CODEC_RX3;
#endif
#ifdef AF_DEVICE_SPDIF
        } else if (device == AUD_STREAM_USE_SPDIF0) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_0, stream);
            dma_cfg->src_periph = HAL_AUDMA_SPDIF0_RX;
#ifdef SPDIF1_BASE
        } else if (device == AUD_STREAM_USE_SPDIF1) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_1, stream);
            dma_cfg->src_periph = HAL_AUDMA_SPDIF1_RX;
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
        } else if (device == AUD_STREAM_USE_BT_PCM) {
            AF_TRACE_DEBUG();
            hal_btpcm_open(AF_BTPCM_INST, stream);

            dma_cfg->src_periph = HAL_AUDMA_BTPCM_RX;
#endif
#ifdef AF_DEVICE_DPD_RX
        } else if (device == AUD_STREAM_USE_DPD_RX) {
            AF_TRACE_DEBUG();
            dma_cfg->src_periph = HAL_AUDMA_DPD_RX;
#endif
        } else {
            ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
        }

#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_cfg->ch = dma_rpc_get_chan(dma_cfg->src_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = dma_rpc_get_base_addr(dma_cfg->ch);
        } else
#endif
        {
            dma_cfg->ch = hal_audma_get_chan(dma_cfg->src_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = hal_audma_get_base_addr(dma_cfg->ch);
        }
    }

    if (device != AUD_STREAM_USE_BT_PCM) {
        af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->channel_num, cfg->bits, cfg->chan_sep_buf, gain_type);
    }

    af_stream_update_dma_buffer(id, stream, role, cfg);
    role->handler = cfg->handler;

    af_set_status(id, stream, AF_STATUS_STREAM_OPEN_CLOSE);

#ifndef RTOS
    af_clear_flag(&af_flag_signal, 1 << (id * 2 + stream));
    af_set_flag(&af_flag_open, 1 << (id * 2 + stream));
#endif
#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_stream_open(id, stream, (void *)&role->cfg);
    }
#endif

    AF_TRACE_DEBUG();

    ret = af_stream_setup_internal(id, stream, &role->cfg, false);

_exit:
    af_streaming_status_clear(id, stream, AF_STREAMING_OPENING);

    af_unlock_thread();

    return ret;
}

//volume, path, sample rate, channel num ...
static uint32_t af_stream_setup_internal(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, const struct AF_STREAM_CONFIG_T *cfg, bool vol_only)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    ret = AF_RES_FAILD;

    //check stream is open
    if (!(role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE)) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

    if (&role->cfg != cfg) {
        bool update_dma = false;
        bool update_intvl_chk = false;

        if (memcmp(&role->cfg, cfg, OFFSETOF(struct AF_STREAM_CONFIG_T, vol)) == 0) {
            if (memcmp((uint8_t *)&role->cfg.vol + sizeof(cfg->vol),
                    (uint8_t *)&cfg->vol + sizeof(cfg->vol),
                    (uint8_t *)(cfg + 1) - (uint8_t *)&cfg->vol - sizeof(cfg->vol)) == 0) {
                if (role->cfg.vol == cfg->vol) {
                    ret = AF_RES_SUCCESS;
                    goto _exit;
                } else {
                    role->cfg.vol = cfg->vol;
                    vol_only = true;
                    goto _check_vol_only;
                }
            }
        }

        if (role->cfg.bits != cfg->bits) {
            TRACE(4,"[%s] Change bits from %d to %d for stream %d", __func__, role->cfg.bits, cfg->bits, stream);
            update_dma = true;
        }
        if (role->cfg.data_ptr != cfg->data_ptr) {
            TRACE(4,"[%s] Change data_ptr from %p to %p for stream %d",
                  __func__, role->cfg.data_ptr, cfg->data_ptr, stream);
            update_dma = true;
        }
        if (role->cfg.data_size != cfg->data_size) {
            TRACE(4,"[%s] Change data_size from %d to %d for stream %d",
                  __func__, role->cfg.data_size, cfg->data_size, stream);
            update_dma = true;
        }
        if (update_dma) {
            // To avoid FIFO corruption, streams must be stopped before changing sample size
            ASSERT((role->ctl.status & AF_STATUS_STREAM_START_STOP) == 0,
                   "[%s] ERROR: Update dma while stream %d started", __func__, stream);

            af_stream_update_dma_buffer(id, stream, role, cfg);
        }

        if (role->cfg.sample_rate != cfg->sample_rate) {
            TRACE(4,"[%s] Change sample rate from %d to %d for stream %d",
                  __func__, role->cfg.sample_rate, cfg->sample_rate, stream);

            // To avoid L/R sample misalignment, streams must be stopped before changing sample rate
            ASSERT((role->ctl.status & AF_STATUS_STREAM_START_STOP) == 0,
                   "[%s] ERROR: Change sample rate from %d to %d while stream %d started",
                   __func__, role->cfg.sample_rate, cfg->sample_rate, stream);
        }

        if (role->cfg.sample_rate != cfg->sample_rate || role->cfg.channel_num != cfg->channel_num) {
            // Changes in data_size and/or bits have been processed in af_stream_update_dma_buffer()
            // Changes in device is forbidden
            update_intvl_chk = true;
        }

        role->cfg = *cfg;

        if (update_intvl_chk) {
            _config_handler_interval_check(role, cfg);
        }
    }

    if (vol_only) {
_check_vol_only:
        if (!(
#ifdef AF_DEVICE_INT_CODEC
                device == AUD_STREAM_USE_INT_CODEC ||
#endif
#ifdef AUDIO_OUTPUT_DAC2
                device == AUD_STREAM_USE_INT_CODEC2 ||
#endif
#ifdef AUDIO_OUTPUT_DAC3
                device == AUD_STREAM_USE_INT_CODEC3 ||
#endif
                false)) {
            ret = AF_RES_SUCCESS;
            goto _exit;
        }
    }

    AF_TRACE_DEBUG();
    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();

        struct tlv32aic32_config_t tlv32aic32_cfg;

        memset(&tlv32aic32_cfg, 0, sizeof(tlv32aic32_cfg));
        tlv32aic32_cfg.bits = cfg->bits;
        tlv32aic32_cfg.channel_num = cfg->channel_num;
        tlv32aic32_cfg.channel_map = cfg->channel_map;
        tlv32aic32_cfg.sample_rate = cfg->sample_rate;
        tlv32aic32_cfg.use_dma = AF_TRUE;
        tlv32aic32_cfg.chan_sep_buf = cfg->chan_sep_buf;
        tlv32aic32_cfg.sync_start = cfg->sync_start;
        tlv32aic32_cfg.slot_cycles = cfg->slot_cycles;
        tlv32aic32_stream_setup(stream, &tlv32aic32_cfg);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE
#ifdef I2S1_BASE
             || device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE
#endif
            ) {
        AF_TRACE_DEBUG();

        struct HAL_I2S_CONFIG_T i2s_cfg;
        enum HAL_I2S_ID_T i2s_id;

        i2s_id = HAL_I2S_ID_0;
#ifdef I2S1_BASE
        if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
            i2s_id = HAL_I2S_ID_1;
        }
#endif

        memset(&i2s_cfg, 0, sizeof(i2s_cfg));
        i2s_cfg.use_dma = AF_TRUE;
        i2s_cfg.chan_sep_buf = cfg->chan_sep_buf;
        i2s_cfg.sync_start = cfg->sync_start;
        i2s_cfg.cycles = cfg->slot_cycles;
        i2s_cfg.bits = cfg->bits;
        i2s_cfg.channel_num = cfg->channel_num;
        i2s_cfg.channel_map = cfg->channel_map;
        i2s_cfg.sample_rate = cfg->sample_rate;
        i2s_cfg.ext_mclk_freq = cfg->ext_mclk_freq;
        hal_i2s_setup_stream(i2s_id, stream, &i2s_cfg);
#ifdef AUDIO_OUTPUT_I2S_SW_GAIN
        if (device == AUD_STREAM_USE_I2S0_MASTER
#ifdef I2S1_BASE
            || device == AUD_STREAM_USE_I2S1_MASTER
#endif
        ) {
            sw_gain_i2s_set_volume(id, stream, cfg->vol);
        }
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE
#ifdef I2S1_BASE
             || device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE
#endif
            ) {
        AF_TRACE_DEBUG();

        struct HAL_TDM_CONFIG_T tdm_cfg;
        enum HAL_I2S_ID_T i2s_id;

        i2s_id = HAL_I2S_ID_0;
#ifdef I2S1_BASE
        if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
            i2s_id = HAL_I2S_ID_1;
        }
#endif

        memset(&tdm_cfg, 0, sizeof(tdm_cfg));
        tdm_cfg.mode = (cfg->align == AUD_DATA_ALIGN_I2S) ? HAL_TDM_MODE_FS_ASSERTED_AT_LAST : HAL_TDM_MODE_FS_ASSERTED_AT_FIRST;
        tdm_cfg.edge = (cfg->fs_edge == AUD_FS_FIRST_EDGE_NEG) ? HAL_TDM_FS_EDGE_NEGEDGE : HAL_TDM_FS_EDGE_POSEDGE;
        tdm_cfg.cycles = (cfg->channel_num * cfg->slot_cycles);
        tdm_cfg.fs_cycles = cfg->fs_cycles;
        tdm_cfg.slot_cycles = cfg->slot_cycles;
        tdm_cfg.bits = cfg->bits;
        tdm_cfg.channel_num = cfg->channel_num;
        tdm_cfg.data_offset = (cfg->align == AUD_DATA_ALIGN_RIGHT_JUSTIFIED) ? (cfg->slot_cycles - cfg->bits) : 0;
        tdm_cfg.chan_sep_buf = cfg->chan_sep_buf;
        tdm_cfg.sync_start = cfg->sync_start;
        tdm_cfg.ext_mclk_freq = cfg->ext_mclk_freq;
        TRACE(5,"%s: cycle=%d fs_cycles=%d slot_cycles=%d wait=%d",
              __func__, tdm_cfg.cycles, tdm_cfg.fs_cycles, tdm_cfg.slot_cycles,tdm_cfg.sync_start);
        hal_tdm_setup_stream(i2s_id, stream, cfg->sample_rate, &tdm_cfg);
#ifdef AUDIO_OUTPUT_TDM_SW_GAIN
        if (device == AUD_STREAM_USE_TDM0_MASTER
#ifdef I2S1_BASE
            || device == AUD_STREAM_USE_TDM1_MASTER
#endif
        ) {
            sw_gain_tdm_set_volume(id, stream, cfg->vol);
        }
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
        struct HAL_CODEC_CONFIG_T codec_cfg;
        memset(&codec_cfg, 0, sizeof(codec_cfg));
        codec_cfg.bits = cfg->bits;
        codec_cfg.sample_rate = cfg->sample_rate;
        codec_cfg.channel_num = cfg->channel_num;
        codec_cfg.channel_map = cfg->channel_map;
        codec_cfg.use_dma = AF_TRUE;
        codec_cfg.vol = cfg->vol;
        codec_cfg.io_path = cfg->io_path;

        AF_TRACE_DEBUG();
        TRACE(2, "[%s] current vol:%d", __func__, cfg->vol);
        codec_int_stream_setup(stream, &codec_cfg);
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
        struct HAL_CODEC_CONFIG_T codec_cfg;
        memset(&codec_cfg, 0, sizeof(codec_cfg));
        codec_cfg.bits = cfg->bits;
        codec_cfg.sample_rate = cfg->sample_rate;
        codec_cfg.channel_num = cfg->channel_num;
        codec_cfg.channel_map = cfg->channel_map;
        codec_cfg.use_dma = AF_TRUE;
        codec_cfg.vol = cfg->vol;
        codec_cfg.io_path = cfg->io_path;

        AF_TRACE_DEBUG();
        TRACE(2, "[%s] current vol:%d", __func__, cfg->vol);
        codec2_int_stream_setup(stream, &codec_cfg);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
        struct HAL_CODEC_CONFIG_T codec_cfg;
        memset(&codec_cfg, 0, sizeof(codec_cfg));
        codec_cfg.bits = cfg->bits;
        codec_cfg.sample_rate = cfg->sample_rate;
        codec_cfg.channel_num = cfg->channel_num;
        codec_cfg.channel_map = cfg->channel_map;
        codec_cfg.use_dma = AF_TRUE;
        codec_cfg.vol = cfg->vol;
        codec_cfg.io_path = cfg->io_path;

        AF_TRACE_DEBUG();
        TRACE(2, "[%s] current vol:%d", __func__, cfg->vol);
        codec3_int_stream_setup(stream, &codec_cfg);
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        AF_TRACE_DEBUG();
        struct HAL_CODEC_CONFIG_T codec_cfg;
        memset(&codec_cfg, 0, sizeof(codec_cfg));
        codec_cfg.bits = cfg->bits;
        codec_cfg.sample_rate = cfg->sample_rate;
        codec_cfg.channel_num = cfg->channel_num;
        codec_cfg.channel_map = cfg->channel_map;
        codec_cfg.use_dma = AF_TRUE;
        codec_cfg.vol = cfg->vol;
        codec_cfg.io_path = cfg->io_path;

        AF_TRACE_DEBUG();
        TRACE(2, "[%s] current vol:%d", __func__, cfg->vol);
        codec4_int_stream_setup(stream, &codec_cfg);
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0
#ifdef SPDIF1_BASE
             || device == AUD_STREAM_USE_SPDIF1
#endif
            ) {
        AF_TRACE_DEBUG();
        struct HAL_SPDIF_CONFIG_T spdif_cfg;
        enum HAL_SPDIF_ID_T spdif_id;

        spdif_id = HAL_SPDIF_ID_0;
#ifdef SPDIF1_BASE
        if (device == AUD_STREAM_USE_SPDIF1) {
            spdif_id = HAL_SPDIF_ID_1;
        }
#endif

        memset(&spdif_cfg, 0, sizeof(spdif_cfg));
        spdif_cfg.use_dma = AF_TRUE;
        spdif_cfg.bits = cfg->bits;
        spdif_cfg.channel_num = cfg->channel_num;
        spdif_cfg.sample_rate = cfg->sample_rate;
        hal_spdif_setup_stream(spdif_id, stream, &spdif_cfg);
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        struct HAL_BTPCM_CONFIG_T btpcm_cfg;

        memset(&btpcm_cfg, 0, sizeof(btpcm_cfg));
        btpcm_cfg.use_dma = AF_TRUE;
        btpcm_cfg.bits = cfg->bits;
        btpcm_cfg.channel_num = cfg->channel_num;
        btpcm_cfg.sample_rate = cfg->sample_rate;
        hal_btpcm_setup_stream(AF_BTPCM_INST, stream, &btpcm_cfg);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
        hal_codec_setup_mc(cfg->channel_num, cfg->bits);
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

    AF_TRACE_DEBUG();

    ret = AF_RES_SUCCESS;

_exit:
    return ret;
}

uint32_t af_stream_setup(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, const struct AF_STREAM_CONFIG_T *cfg)
{
    enum AF_RESULT_T ret;

    af_lock_thread();

    ret = af_stream_setup_internal(id, stream, cfg, false);

    af_unlock_thread();

    return ret;
}

uint32_t af_stream_mute(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool mute)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T device;

    ret = AF_RES_FAILD;
    role = af_get_stream_role(id, stream);

    af_lock_thread();

    if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) == 0) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

#ifdef AF_DEVICE_INT_CODEC
    if (device == AUD_STREAM_USE_INT_CODEC) {
        codec_int_stream_mute(stream, mute);
        ret = AF_RES_SUCCESS;
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        codec2_int_stream_mute(stream, mute);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        codec3_int_stream_mute(stream, mute);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        codec4_int_stream_mute(stream, mute);
        ret = AF_RES_SUCCESS;
#endif
    }
#endif//AF_DEVICE_INT_CODEC

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_stream_set_chan_vol(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, enum AUD_CHANNEL_MAP_T ch_map, uint8_t vol)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T device;

    ret = AF_RES_FAILD;
    role = af_get_stream_role(id, stream);

    af_lock_thread();

    if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) == 0) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

#ifdef AF_DEVICE_INT_CODEC
    if (device == AUD_STREAM_USE_INT_CODEC) {
        codec_int_stream_set_chan_vol(stream, ch_map, vol);
        ret = AF_RES_SUCCESS;
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        codec2_int_stream_set_chan_vol(stream, ch_map, vol);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        codec3_int_stream_set_chan_vol(stream, ch_map, vol);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        codec4_int_stream_set_chan_vol(stream, ch_map, vol);
        ret = AF_RES_SUCCESS;
#endif
    }
#endif//AF_DEVICE_INT_CODEC

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_stream_restore_chan_vol(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T device;

    ret = AF_RES_FAILD;
    role = af_get_stream_role(id, stream);

    af_lock_thread();

    if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) == 0) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

#ifdef AF_DEVICE_INT_CODEC
    if (device == AUD_STREAM_USE_INT_CODEC) {
        codec_int_stream_restore_chan_vol(stream);
        ret = AF_RES_SUCCESS;
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        codec2_int_stream_restore_chan_vol(stream);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        codec3_int_stream_restore_chan_vol(stream);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        codec4_int_stream_restore_chan_vol(stream);
        ret = AF_RES_SUCCESS;
#endif
    }
#endif

_exit:
    af_unlock_thread();

    return ret;
}

#ifdef CODEC_PLAY_BEFORE_CAPTURE
static struct af_stream_cfg_t *codec_capture_role;

static void af_codec_stream_pre_start(enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role = NULL;

    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    for (uint8_t id=0; id< AUD_STREAM_ID_NUM; id++) {
        role = af_get_stream_role((enum AUD_STREAM_ID_T)id, AUD_STREAM_CAPTURE);
        if (role->cfg.device == AUD_STREAM_USE_INT_CODEC &&
                role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
            hal_audma_stop(role->dma_cfg.ch);
            codec_int_stream_stop(AUD_STREAM_CAPTURE);
            codec_capture_role = role;
            return;
        }
    }
}

static void af_codec_stream_post_start(enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    if (codec_capture_role) {
        hal_audma_sg_start(&codec_capture_role->dma_desc[0], &codec_capture_role->dma_cfg);
        codec_int_stream_start(AUD_STREAM_CAPTURE);
        codec_capture_role = NULL;
    }
}

static void af_codec_stream_pre_stop(enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role = NULL;

    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    for (uint8_t id=0; id< AUD_STREAM_ID_NUM; id++) {
        role = af_get_stream_role((enum AUD_STREAM_ID_T)id, AUD_STREAM_CAPTURE);
        if (role->cfg.device == AUD_STREAM_USE_INT_CODEC &&
                role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
            hal_audma_stop(role->dma_cfg.ch);
            codec_int_stream_stop(AUD_STREAM_CAPTURE);
            codec_capture_role = role;
            return;
        }
    }
}

static void af_codec_stream_post_stop(enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    if (codec_capture_role) {
        hal_audma_sg_start(&codec_capture_role->dma_desc[0], &codec_capture_role->dma_cfg);
        codec_int_stream_start(AUD_STREAM_CAPTURE);
        codec_capture_role = NULL;
    }
}
#endif

uint32_t af_stream_start(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;
    enum HAL_DMA_RET_T dma_ret;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    af_lock_thread();

    af_streaming_status_set(id, stream, AF_STREAMING_STARTING);

    //check stream is open and not start.
    if (role->ctl.status != (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        ret = AF_RES_FAILD;
        goto _exit;
    }

    device = role->ctl.use_device;

    role->ctl.pp_index = PP_PING;
    role->ctl.pp_cnt = 0;
    role->ctl.prev_hdlr_time = _get_fast_time_stamp();
    role->ctl.first_hdlr_proc = true;

#ifndef RTOS
    af_clear_flag(&af_flag_signal, 1 << (id * 2 + stream));
#endif
    af_streaming_status_set(id, stream, AF_STREAMING_RUNNING);

    if (device == AUD_STREAM_USE_INT_CODEC && stream == AUD_STREAM_PLAYBACK) {
#ifdef AUDIO_OUTPUT_PA_ON_FADE_IN
        dac_pa_state = AF_DAC_PA_ON_TRIGGER;
        // Has the buffer been zero-ed out?
        af_zero_mem(role->dma_buf_ptr, role->dma_buf_size);
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
        af_codec_playback_sw_dc_calib(role->dma_buf_ptr, role->dma_buf_size, role->cfg.bits, role->cfg.channel_num);
#endif
        dac_dc_start_time = hal_sys_timer_get();
#endif
    }

#ifndef CHIP_BEST1000
    if (role->cfg.chan_sep_buf && role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
        struct HAL_DMA_2D_CFG_T *src, *dst;
        struct HAL_DMA_2D_CFG_T dma_2d_cfg;
        uint8_t burst_size = 1;
        uint32_t chan_xfer_cnt;

        src = NULL;
        dst = NULL;
        if (stream == AUD_STREAM_PLAYBACK) {
            if (role->cfg.channel_num == AUD_CHANNEL_NUM_2) {
                ASSERT(role->dma_cfg.src_bsize == HAL_DMA_BSIZE_1,
                       "Play 2D DMA: Bad src burst size: %d", role->dma_cfg.src_bsize);
                burst_size = 1;
                src = &dma_2d_cfg;
            }
        } else {
            if (role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
                ASSERT(role->dma_cfg.src_bsize == role->dma_cfg.dst_bsize,
                       "Cap 2D DMA: src burst size (%d) != dst (%d)", role->dma_cfg.src_bsize, role->dma_cfg.dst_bsize);
                if (role->dma_cfg.dst_bsize == HAL_DMA_BSIZE_1) {
                    burst_size = 1;
                } else if (role->dma_cfg.dst_bsize == HAL_DMA_BSIZE_4) {
                    burst_size = 4;
                } else if (role->dma_cfg.dst_bsize == HAL_DMA_BSIZE_8) {
                    burst_size = 8;
                } else {
                    ASSERT(false, "Cap 2D DMA: Bad dst burst size: %d", role->dma_cfg.dst_bsize);
                }
                dst = &dma_2d_cfg;
            }
        }

        if (src || dst) {
            chan_xfer_cnt = role->dma_cfg.src_tsize * AUDIO_BUFFER_COUNT / role->cfg.channel_num;
            dma_2d_cfg.xcount = role->cfg.channel_num;
            dma_2d_cfg.xmodify = chan_xfer_cnt - burst_size;
            dma_2d_cfg.ycount = chan_xfer_cnt / burst_size;
            dma_2d_cfg.ymodify = -chan_xfer_cnt * (role->cfg.channel_num - 1);
        }
#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_ret = dma_rpc_sg_2d_start(&role->dma_desc[0], &role->dma_cfg, src, dst);
        } else
#endif
        {
            dma_ret = hal_dma_sg_2d_start(&role->dma_desc[0], &role->dma_cfg, src, dst);
        }
    } else
#endif
    {
#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_ret = dma_rpc_sg_start(&role->dma_desc[0], &role->dma_cfg);
        } else
#endif
        {
            dma_ret = hal_dma_sg_start(&role->dma_desc[0], &role->dma_cfg);
        }
    }
    ASSERT(dma_ret == HAL_DMA_OK, "[%s] Failed to start dma for stream %d: ret=%d", __func__, stream, dma_ret);

    if (dma_ret != HAL_DMA_OK) {
        af_streaming_status_clear(id, stream, AF_STREAMING_RUNNING);
    }

    AF_TRACE_DEBUG();
    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();
        tlv32aic32_stream_start(stream);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE) {
        hal_i2s_start_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
        hal_i2s_start_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE) {
        hal_tdm_start_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
        hal_tdm_start_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_pre_start(stream);
#endif
        codec_int_stream_start(stream);
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_post_start(stream);
#endif
#ifdef CODEC_ERROR_HANDLING
        af_update_stream_state(id, stream, true);
#endif
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
        codec2_int_stream_start(stream);
#ifdef CODEC_ERROR_HANDLING
        af_update_stream_state(id, stream, true);
#endif
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
        codec3_int_stream_start(stream);
#ifdef CODEC_ERROR_HANDLING
        af_update_stream_state(id, stream, true);
#endif
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        AF_TRACE_DEBUG();
        codec4_int_stream_start(stream);
#ifdef CODEC_ERROR_HANDLING
        af_update_stream_state(id, stream, true);
#endif
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0) {
        AF_TRACE_DEBUG();
        hal_spdif_start_stream(HAL_SPDIF_ID_0, stream);
#ifdef SPDIF1_BASE
    } else if (device == AUD_STREAM_USE_SPDIF1) {
        AF_TRACE_DEBUG();
        hal_spdif_start_stream(HAL_SPDIF_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        hal_btpcm_start_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
        hal_btpcm_start_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

    AF_TRACE_DEBUG();
    af_set_status(id, stream, AF_STATUS_STREAM_START_STOP);

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_sync_data(id, stream, (void *)&af_stream[id][stream], sizeof(struct af_stream_cfg_t));
        dma_rpc_stream_start(id, stream);
    }
#endif

    ret = AF_RES_SUCCESS;

_exit:
    af_streaming_status_clear(id, stream, AF_STREAMING_STARTING);

    af_unlock_thread();

    return ret;
}

uint32_t af_stream_stop(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;
    bool run_lock_held = false;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    af_streaming_status_set(id, stream, AF_STREAMING_STOPPING);

    af_lock_thread();

    device = role->ctl.use_device;

    //check stream is start and not stop
    if (role->ctl.status != (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        ret = AF_RES_FAILD;
        goto _exit;
    }

#ifdef CODEC_ERROR_HANDLING
    af_update_stream_state(id, stream, false);
#endif

    if (device == AUD_STREAM_USE_INT_CODEC && stream == AUD_STREAM_PLAYBACK) {
#ifdef AUDIO_OUTPUT_PA_OFF_FADE_OUT
#ifdef RTOS
        fade_thread_id = osThreadGetId();
        osThreadFlagsClear((1 << AF_FADE_OUT_SIGNAL_ID));
#endif
        dac_pa_state = AF_DAC_PA_OFF_TRIGGER;
        af_unlock_thread();
        while (dac_pa_state != AF_DAC_PA_NULL) {
#ifdef RTOS
            osThreadFlagsWait((1 << AF_FADE_OUT_SIGNAL_ID), osFlagsWaitAny, 300);
            osThreadFlagsClear((1 << AF_FADE_OUT_SIGNAL_ID));
#else
            af_thread(NULL);
#endif
        }
        af_lock_thread();
#elif defined(AUDIO_OUTPUT_PA_ON_FADE_IN)
        dac_pa_state = AF_DAC_PA_NULL;
        analog_aud_codec_speaker_enable(false);
        dac_pa_stop_time = hal_sys_timer_get();
#endif // !AUDIO_OUTPUT_PA_OFF_FADE_OUT && AUDIO_OUTPUT_PA_ON_FADE_IN
    }

    /* Release big lock before acquiring run_lock to avoid AB-BA
     * deadlock: handler holds run_lock and may call AF APIs that
     * need the big lock. */
    af_unlock_thread();
    AF_RUN_LOCK(id, stream);
    run_lock_held = true;
    af_streaming_status_clear(id, stream, AF_STREAMING_RUNNING);
    af_lock_thread();

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id,stream)) {
        dma_rpc_stop(role->dma_cfg.ch);
    } else
#endif
    {
        hal_audma_stop(role->dma_cfg.ch);
    }

    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();
        tlv32aic32_stream_stop(stream);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE) {
        AF_TRACE_DEBUG();
        hal_i2s_stop_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
        AF_TRACE_DEBUG();
        hal_i2s_stop_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE) {
        AF_TRACE_DEBUG();
        hal_tdm_stop_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
        AF_TRACE_DEBUG();
        hal_tdm_stop_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_pre_stop(stream);
#endif
        codec_int_stream_stop(stream);
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_post_stop(stream);
#endif
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
        codec2_int_stream_stop(stream);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
        codec3_int_stream_stop(stream);
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        AF_TRACE_DEBUG();
        codec4_int_stream_stop(stream);
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0) {
        AF_TRACE_DEBUG();
        hal_spdif_stop_stream(HAL_SPDIF_ID_0, stream);
#ifdef SPDIF1_BASE
    } else if (device == AUD_STREAM_USE_SPDIF1) {
        AF_TRACE_DEBUG();
        hal_spdif_stop_stream(HAL_SPDIF_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        hal_btpcm_stop_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
        hal_btpcm_stop_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

    AF_TRACE_DEBUG();
    af_clear_status(id, stream, AF_STATUS_STREAM_START_STOP);

#ifndef RTOS
    af_clear_flag(&af_flag_signal, 1 << (id * 2 + stream));
#endif

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_stream_stop(id, stream);
        dma_rpc_sync_data(id, stream, (void *)&af_stream[id][stream], sizeof(struct af_stream_cfg_t));
    }
#endif

    ret = AF_RES_SUCCESS;

_exit:
    af_streaming_status_clear(id, stream, AF_STREAMING_STOPPING);

    if (run_lock_held) {
        AF_RUN_UNLOCK(id, stream);
    }

    af_unlock_thread();

    return ret;
}

uint32_t af_stream_close(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    af_lock_thread();

    af_streaming_status_set(id, stream, AF_STREAMING_CLOSING);

    //check stream is stop and not close.
    if (role->ctl.status != (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        ret = AF_RES_FAILD;
        goto _exit;
    }

#ifdef AF_DELAY_HANDLE_DMA_IRQ_SUPPORT
    af_delay_handle_dma_irq_stop(id, stream);
#endif

    device = role->ctl.use_device;

    if (device != AUD_STREAM_USE_BT_PCM) {
        af_stream_sw_gain_close(id, stream);
    }

#ifdef I2S_PLAYBACK_USE_ADCX
    if (stream == AUD_STREAM_PLAYBACK) {
        i2s_playback_close(device);
    }
#endif

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id,stream)) {
        dma_rpc_free_chan(role->dma_cfg.ch);
    } else
#endif
    {
        memset(role->dma_buf_ptr, 0, role->dma_buf_size);
        hal_audma_free_chan(role->dma_cfg.ch);
    }

    //  TODO: more parameter should be set!!!
//    memset(role, 0xff, sizeof(struct af_stream_cfg_t));
    role->handler = NULL;
    role->ctl.pp_index = PP_PING;
    role->ctl.use_device = AUD_STREAM_USE_DEVICE_NULL;
    role->dma_buf_ptr = NULL;
    role->dma_buf_size = 0;
    role->dma_cfg.ch = HAL_DMA_CHAN_NONE;
#ifdef AF_DMA_PRE_IRQ
    struct af_pre_irq_cfg_t *pre_irq_role = af_get_pre_irq_role(id, stream);
    pre_irq_role->irq_mask = 0;
    pre_irq_role->pre_irq_us = 0;
    pre_irq_role->pre_irq_handler = NULL;
    pre_irq_role->irq_handler = NULL;
#endif

    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();
        tlv32aic32_stream_close(stream);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE) {
        AF_TRACE_DEBUG();
        hal_i2s_close(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
        AF_TRACE_DEBUG();
        hal_i2s_close(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE) {
        AF_TRACE_DEBUG();
        hal_tdm_close(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
        AF_TRACE_DEBUG();
        hal_tdm_close(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
        codec_int_stream_close(stream);
        codec_int_close(CODEC_CLOSE_NORMAL);
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
        codec2_int_stream_close(stream);
        codec2_int_close(CODEC_CLOSE_NORMAL);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
        codec3_int_stream_close(stream);
        codec3_int_close(CODEC_CLOSE_NORMAL);
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_DAC4_SW_GAIN
        af_stream_sw_gain_close(id, stream);
#endif
        codec4_int_stream_close(stream);
        codec4_int_close(CODEC_CLOSE_NORMAL);
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0) {
        AF_TRACE_DEBUG();
        hal_spdif_close(HAL_SPDIF_ID_0, stream);
#ifdef SPDIF1_BASE
    } else if (device == AUD_STREAM_USE_SPDIF1) {
        AF_TRACE_DEBUG();
        hal_spdif_close(HAL_SPDIF_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        hal_btpcm_close(AF_BTPCM_INST, stream);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
        hal_codec_mc_disable();
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

    AF_TRACE_DEBUG();
    af_clear_status(id, stream, AF_STATUS_STREAM_OPEN_CLOSE);

#ifndef RTOS
    af_clear_flag(&af_flag_open, 1 << (id * 2 + stream));
    if (af_flag_open == 0) {
        hal_cpu_wake_unlock(AF_CPU_WAKE_USER);
    }
#endif

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_stream_close(id, stream);
    }
#endif

    ret = AF_RES_SUCCESS;

_exit:
    af_streaming_status_clear(id, stream, AF_STREAMING_CLOSING);

    af_unlock_thread();

    return ret;
}

uint32_t af_close(void)
{
    struct af_stream_cfg_t *role;

    // Avoid blocking shutdown process
    //af_lock_thread();

    for (uint8_t id=0; id < AUD_STREAM_ID_NUM; id++) {
        for (uint8_t stream=0; stream < AUD_STREAM_NUM; stream++) {
            role = af_get_stream_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);
            role->ctl.status = AF_STATUS_NULL;
        }
    }

#ifdef AF_DEVICE_INT_CODEC
    codec_int_close(CODEC_CLOSE_FORCED);
#endif

    //af_unlock_thread();

    return AF_RES_SUCCESS;
}

static uint32_t _get_cur_dma_virtual_src_addr(const struct af_stream_cfg_t *role)
{
    uint32_t remain;
    uint32_t src;
    uint32_t desc_cnt;
    uint32_t desc_size;
    uint8_t idx;
    uint32_t offset;
    uint32_t addr_offset;

    hal_dma_get_cur_src_remain_and_addr(role->dma_cfg.ch, &remain, &src);
    if (role->dma_cfg.src_width == HAL_DMA_WIDTH_HALFWORD) {
        remain *= 2;
    } else if (role->dma_cfg.src_width == HAL_DMA_WIDTH_WORD) {
        remain *= 4;
    }
    if (src < (uint32_t)role->dma_buf_ptr || src >= ((uint32_t)role->dma_buf_ptr + role->dma_buf_size)) {
        return 0;
    }
    desc_cnt = AUDIO_BUFFER_COUNT;
    if (desc_cnt == 0) {
        return 0;
    }
    desc_size = role->dma_buf_size / desc_cnt;
    if (desc_size < remain) {
        return 0;
    }
    offset = desc_size - remain;
    idx = (src - (uint32_t)role->dma_buf_ptr) / desc_size;
    addr_offset = (src - (uint32_t)role->dma_buf_ptr) % desc_size;
    if (offset > addr_offset) {
        if (idx) {
            idx--;
        } else {
            idx = desc_cnt - 1;
        }
    }

    return ((uint32_t)role->dma_buf_ptr + desc_size * idx + offset);
}

uint32_t _get_cur_dma_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool virtual)
{
    struct af_stream_cfg_t *role;
    int i;
    uint32_t addr = 0;

    role = af_get_stream_role(id, stream);

    //check stream is start and not stop
    if (role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
        if (role->dma_cfg.ch != HAL_DMA_CHAN_NONE) {
            for (i = 0; i < 2; i++) {
                if (stream == AUD_STREAM_PLAYBACK) {
                    if (virtual) {
                        addr = _get_cur_dma_virtual_src_addr(role);
                    } else {
                        addr = hal_audma_get_cur_src_addr(role->dma_cfg.ch);
                    }
                } else {
                    addr = hal_audma_get_cur_dst_addr(role->dma_cfg.ch);
                }
                if (addr) {
                    break;
                }
                // Previous link list item was just finished. Read current DMA address again.
            }
        }
    }

    return addr;
}

int _get_cur_dma_pos(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool virtual)
{
    struct af_stream_cfg_t *role;
    uint32_t addr;
    int pos;

    role = af_get_stream_role(id, stream);

    addr = _get_cur_dma_addr(id, stream, virtual);

    pos = addr - (uint32_t)role->dma_buf_ptr;

    if (pos < 0 || pos > role->dma_buf_size) {
        return -1;
    }

#ifndef CHIP_BEST1000
    if (role->cfg.chan_sep_buf && role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
        uint32_t chan_size;
        uint8_t chan_idx;
        uint8_t desc_idx;
        uint16_t chan_desc_offset;
        uint16_t chan_desc_xfer_size;
        uint32_t chan_offset;

        chan_size = role->dma_buf_size / role->cfg.channel_num;
        chan_desc_xfer_size = chan_size / AUDIO_BUFFER_COUNT;

        chan_idx = pos / chan_size;
        chan_offset = pos % chan_size;
        desc_idx = chan_offset / chan_desc_xfer_size;
        chan_desc_offset = chan_offset % chan_desc_xfer_size;

        pos = desc_idx * (role->dma_buf_size / AUDIO_BUFFER_COUNT) + chan_idx * chan_desc_xfer_size + chan_desc_offset;
    }
#endif

    return pos;
}

uint32_t af_stream_get_cur_dma_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_addr(id, stream, false);
}

int af_stream_get_cur_dma_pos(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_pos(id, stream, false);
}

uint32_t af_stream_get_cur_dma_virtual_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_addr(id, stream, true);
}

int af_stream_get_cur_dma_virtual_pos(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_pos(id, stream, true);
}

int af_stream_buffer_error(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return af_sig_lost_cnt[id][stream];
}

uint32_t af_stream_dma_tc_irq_enable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
#ifdef DMA_RPC_CLI
        if (dma_rpcif_forward_enabled(id, stream)) {
            dma_rpc_tc_irq_enable(role->dma_cfg.ch);
        } else
#endif
        {
            hal_dma_tc_irq_enable(role->dma_cfg.ch);
        }
        return AF_RES_SUCCESS;
    }

    return AF_RES_FAILD;
}

uint32_t af_stream_dma_tc_irq_disable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
#ifdef DMA_RPC_CLI
        if (dma_rpcif_forward_enabled(id, stream)) {
            dma_rpc_tc_irq_disable(role->dma_cfg.ch);
        } else
#endif
        {
            hal_dma_tc_irq_disable(role->dma_cfg.ch);
        }
        return AF_RES_SUCCESS;
    }

    return AF_RES_FAILD;
}

uint32_t af_stream_get_dma_base_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t addr = 0;
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        addr = role->dma_base;
    }
    return addr;
}

uint8_t af_stream_get_dma_chan(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        return role->dma_cfg.ch;
    }

    return HAL_DMA_CHAN_NONE;
}

void af_set_irq_notification(AF_IRQ_NOTIFICATION_T notif)
{
    irq_notif = notif;
}

void af_set_voice_server_irq_notification(AF_IRQ_NOTIFICATION_T notif)
{
    voice_server_irq_notif = notif;
}

#ifdef AF_DMA_PRE_IRQ
void af_stream_set_pre_irq(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
                           uint32_t irq_mask, uint32_t pre_irq_us,
                           AF_STREAM_DMA_PRE_IRQ_T pre_irq_handler,
                           AF_STREAM_DMA_IRQ_T irq_handler)
{
    struct af_stream_cfg_t *role = NULL;
    struct af_pre_irq_cfg_t *pre_irq_role = NULL;

    af_lock_thread();
    role = af_get_stream_role(id, stream);
    pre_irq_role = af_get_pre_irq_role(id, stream);
    // pre_irq must be set before af_stream_open() to take effect, because DMA
    // descriptor layout is configured in af_stream_open()
    ASSERT(!(role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE),
           "[%s] ERROR: id %d stream %d is already open, pre_irq must be set "
           "before af_stream_open()", __func__, id, stream);
    // irq_mask consistency check: NOTIFY bits must have corresponding MASK bits set,
    // otherwise the irq will never fire and the notify flag is meaningless.
    ASSERT(!(irq_mask & AF_IRQ_NOTIFY_DMA) || (irq_mask & AF_IRQ_MASK_DMA),
           "[%s] ERROR: AF_IRQ_NOTIFY_DMA set without AF_IRQ_MASK_DMA", __func__);
    ASSERT(!(irq_mask & AF_IRQ_NOTIFY_PRE) || (irq_mask & AF_IRQ_MASK_PRE),
           "[%s] ERROR: AF_IRQ_NOTIFY_PRE set without AF_IRQ_MASK_PRE", __func__);
    // NOTIFY_DMA and NOTIFY_PRE are mutually exclusive: enabling both would wake
    // af_thread twice per half buffer (once at the pre-irq, once at the boundary
    // irq), which also breaks the half-buffer interval-check semantics.
    ASSERT(!((irq_mask & AF_IRQ_NOTIFY_DMA) && (irq_mask & AF_IRQ_NOTIFY_PRE)),
           "[%s] ERROR: AF_IRQ_NOTIFY_DMA and AF_IRQ_NOTIFY_PRE cannot both be set", __func__);
    ASSERT(pre_irq_us == 0 || (irq_mask & (AF_IRQ_MASK_DMA | AF_IRQ_MASK_PRE)),
           "[%s] ERROR: pre_irq enabled but irq_mask enables no irq "
           "(need AF_IRQ_MASK_DMA or AF_IRQ_MASK_PRE)", __func__);
    ASSERT(pre_irq_us != 0 || irq_mask == 0,
           "[%s] ERROR: irq_mask 0x%x has no effect when pre_irq_us is 0 "
           "(pre-irq disabled)", __func__, irq_mask);
    pre_irq_role->irq_mask = irq_mask;
    pre_irq_role->pre_irq_us = pre_irq_us;
    pre_irq_role->pre_irq_handler = pre_irq_handler;
    pre_irq_role->irq_handler = irq_handler;
    af_unlock_thread();
}
#endif

#ifdef RTOS
static int af_priority[AF_USER_NUM];

void af_set_priority(AF_USER_E user, int priority)
{
    uint8_t i = 0;
    int max_priority = 0;
    af_priority[user] = priority;

    for (i=0; i<AF_USER_NUM; i++) {
        if (max_priority < af_priority[i]) {
            max_priority = af_priority[i];
        }
    }

    if (max_priority != af_get_priority()) {
        osThreadSetPriority(af_thread_tid, max_priority);
    }
}

int af_get_priority(void)
{
    return (int)osThreadGetPriority(af_thread_tid);
}

int af_get_default_priority(void)
{
    return af_default_priority;
}

void af_reset_priority(void)
{
    osThreadSetPriority(af_thread_tid, af_default_priority);
}
#endif

#ifdef AF_DEVICE_INT_CODEC
static void af_codec_direct_tune(enum AUD_STREAM_T stream, float ratio)
{
    ASSERT(stream <= AUD_STREAM_NUM, "[%s] Bad stream=%d", __func__, stream);

#ifdef __AUDIO_RESAMPLE__
    if (hal_cmu_get_audio_resample_status()) {
        if (stream < AUD_STREAM_NUM) {
            hal_codec_tune_resample_rate(stream, ratio);
        } else {
            hal_codec_tune_both_resample_rate(ratio);
        }
    } else
#endif
    {
        analog_aud_pll_tune(ratio);
    }
}

#ifdef AUDIO_OUTPUT_DAC2
static void af_codec2_direct_tune(enum AUD_STREAM_T stream, float ratio)
{
#ifdef __AUDIO_RESAMPLE__
    if (hal_cmu_get_audio_resample_status()) {
        if (stream == AUD_STREAM_PLAYBACK) {
            hal_codec_tune_dac2_resample_rate(stream, ratio);
        } else {
            hal_codec_tune_adc2_resample_rate(stream, ratio);
        }
    } else
#endif
    {
        analog_aud_pll_tune(ratio);
    }
}
#endif

#ifdef AUDIO_OUTPUT_DAC3
static void af_codec3_direct_tune(enum AUD_STREAM_T stream, float ratio)
{
#ifdef __AUDIO_RESAMPLE__
    if (hal_cmu_get_audio_resample_status()) {
        if (stream == AUD_STREAM_PLAYBACK) {
            hal_codec_tune_dac3_resample_rate(stream, ratio);
        } else {
            hal_codec_tune_adc3_resample_rate(stream, ratio);
        }
    } else
#endif
    {
        analog_aud_pll_tune(ratio);
    }
}
#endif

#ifdef AUDIO_OUTPUT_DAC4
static void af_codec4_direct_tune(enum AUD_STREAM_T stream, float ratio)
{
#ifdef __AUDIO_RESAMPLE__
    if (hal_cmu_get_audio_resample_status()) {
        TRACE(0, "DAC4 not use audio resample");
    } else
#endif
    {
        analog_aud_pll_tune(ratio);
    }
}
#endif
#endif

void af_codec_tune(enum AUD_STREAM_T stream, float ratio)
{
    AF_TUNE_LOCK();
#ifdef AF_DEVICE_INT_CODEC
    af_codec_direct_tune(stream, ratio);
#endif
    AF_TUNE_UNLOCK();
}

uint32_t af_stream_direct_tune(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, float ratio)
{
    enum AUD_STREAM_T role_stream;
    struct af_stream_cfg_t *role;
    POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T device;

    if (stream < AUD_STREAM_NUM) {
        role_stream = stream;
    } else {
        role_stream = AUD_STREAM_PLAYBACK;
    }

    role = af_get_stream_role(id, role_stream);
    if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) == 0) {
        return AF_RES_FAILD;
    }

    device = role->cfg.device;

    if (0) {
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        af_codec_direct_tune(stream, ratio);
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        af_codec2_direct_tune(stream, ratio);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        af_codec3_direct_tune(stream, ratio);
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        af_codec4_direct_tune(stream, ratio);
#endif
#endif
    } else {
        analog_aud_pll_tune(ratio);
    }

    return AF_RES_SUCCESS;
}

uint32_t af_stream_tune(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, float ratio)
{
    uint32_t ret;

    AF_TUNE_LOCK();

    ret = af_stream_direct_tune(id, stream, ratio);

    AF_TUNE_UNLOCK();

    return ret;
}

void af_codec_set_perf_test_power(int type)
{
    af_lock_thread();

    hal_codec_dac_gain_m60db_check((enum HAL_CODEC_PERF_TEST_POWER_T)type);

    af_unlock_thread();
}

void af_codec_set_noise_reduction(bool enable)
{
    af_lock_thread();

    hal_codec_set_noise_reduction(enable);

    af_unlock_thread();
}

void af_codec_bt_trigger_config(bool en, AF_CODEC_BT_TRIGGER_CALLBACK callback)
{
    if (en) {
        hal_codec_set_bt_trigger_callback(callback);
        hal_codec_bt_trigger_start();
    } else {
        hal_codec_bt_trigger_stop();
    }
}

void af_codec_set_bt_sync_source(enum AUD_STREAM_T stream, uint32_t src)
{
#ifndef CHIP_BEST1000
#ifdef AF_DEVICE_INT_CODEC
    af_lock_thread();
    if (stream == AUD_STREAM_PLAYBACK) {
        hal_codec_set_dac_bt_sync_source(src);
    } else {
        hal_codec_set_adc_bt_sync_source(src);
    }
    af_unlock_thread();
#endif
#endif
}

void af_codec_sync_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
#ifndef CHIP_BEST1000
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc_disable();
        }
    }

    af_unlock_thread();
#endif
}

void af_codec_sync_resample_rate_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
#ifndef CHIP_BEST1000
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac_resample_rate_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc_resample_rate_disable();
        }
    }

    af_unlock_thread();
#endif
}

void af_codec_sync_gain_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
#ifndef CHIP_BEST1000
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac_gain_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc_gain_disable();
        }
    }

    af_unlock_thread();
#endif
}

#ifdef AUDIO_OUTPUT_DAC2
void af_codec2_set_bt_sync_source(enum AUD_STREAM_T stream, uint32_t src)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        hal_codec_set_dac2_bt_sync_source(src);
    } else {
        hal_codec_set_adc2_bt_sync_source(src);
    }

    af_unlock_thread();
}

void af_codec2_sync_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac2_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac2_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc2_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc2_disable();
        }
    }

    af_unlock_thread();
}

void af_codec2_sync_resample_rate_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac2_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac2_resample_rate_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc2_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc2_resample_rate_disable();
        }
    }

    af_unlock_thread();
}

void af_codec2_sync_gain_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac2_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac2_gain_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc2_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc2_gain_disable();
        }
    }

    af_unlock_thread();
}
#endif

#ifdef AUDIO_OUTPUT_DAC3
void af_codec3_set_bt_sync_source(enum AUD_STREAM_T stream, uint32_t src)
{
    af_lock_thread();

    ASSERT(stream == AUD_STREAM_PLAYBACK, "[%s]: Invalid stream %d", __func__, stream);

    if (stream == AUD_STREAM_PLAYBACK) {
        hal_codec_set_dac3_bt_sync_source(src);
    }

    af_unlock_thread();
}

void af_codec3_sync_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    ASSERT(stream == AUD_STREAM_PLAYBACK, "[%s]: Invalid stream %d", __func__, stream);

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac3_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac3_disable();
        }
    }

    af_unlock_thread();
}

void af_codec3_sync_resample_rate_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    ASSERT(stream == AUD_STREAM_PLAYBACK, "[%s]: Invalid stream %d", __func__, stream);

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac3_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac3_resample_rate_disable();
        }
    }

    af_unlock_thread();
}

void af_codec3_sync_gain_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    ASSERT(stream == AUD_STREAM_PLAYBACK, "[%s]: Invalid stream %d", __func__, stream);

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac3_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac3_gain_disable();
        }
    }

    af_unlock_thread();
}
#endif

#ifdef AUDIO_OUTPUT_DAC4
void af_codec4_set_bt_sync_source(enum AUD_STREAM_T stream, uint32_t src)
{
    af_lock_thread();

    ASSERT(stream == AUD_STREAM_PLAYBACK, "[%s]: Invalid stream %d", __func__, stream);

    if (stream == AUD_STREAM_PLAYBACK) {
        hal_codec_set_dac4_bt_sync_source(src);
    }

    af_unlock_thread();
}

void af_codec4_sync_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    ASSERT(stream == AUD_STREAM_PLAYBACK, "[%s]: Invalid stream %d", __func__, stream);

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac4_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac4_disable();
        }
    }

    af_unlock_thread();
}

void af_codec4_sync_gain_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    ASSERT(stream == AUD_STREAM_PLAYBACK, "[%s]: Invalid stream %d", __func__, stream);

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac4_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac4_gain_disable();
        }
    }

    af_unlock_thread();
}
#endif

void af_codec_set_device_bt_sync_source(enum AUD_STREAM_USE_DEVICE_T device,
                                        enum AUD_STREAM_T stream, uint32_t src)
{
    if (device == AUD_STREAM_USE_INT_CODEC) {
        af_codec_set_bt_sync_source(stream, src);
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        af_codec2_set_bt_sync_source(stream, src);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        af_codec3_set_bt_sync_source(stream, src);
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        af_codec4_set_bt_sync_source(stream, src);
#endif
    }
}

void af_codec_sync_device_config(enum AUD_STREAM_USE_DEVICE_T device,
                                 enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    if (device == AUD_STREAM_USE_INT_CODEC) {
        af_codec_sync_config(stream, type, enable);
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        af_codec2_sync_config(stream, type, enable);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        af_codec3_sync_config(stream, type, enable);
#endif
#ifdef AUDIO_OUTPUT_DAC4
    } else if (device == AUD_STREAM_USE_INT_CODEC4) {
        af_codec4_sync_config(stream, type, enable);
#endif
    }
}

void af_codec_swap_output(bool swap)
{
    af_lock_thread();

    hal_codec_swap_output(swap);

    af_unlock_thread();
}

void af_codec_set_playback_post_handler(AF_CODEC_PLAYBACK_POST_HANDLER_T hdlr)
{
    codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_0] = hdlr;
}

#ifdef AUDIO_OUTPUT_DAC2
void af_codec_set_playback2_post_handler(AF_CODEC_PLAYBACK_POST_HANDLER_T hdlr)
{
    codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_1] = hdlr;
}
#endif

#ifdef AUDIO_OUTPUT_DAC3
void af_codec_set_playback3_post_handler(AF_CODEC_PLAYBACK_POST_HANDLER_T hdlr)
{
    codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_2] = hdlr;
}
#endif

#ifdef AUDIO_OUTPUT_DAC4
void af_codec_set_playback4_post_handler(AF_CODEC_PLAYBACK_POST_HANDLER_T hdlr)
{
    codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_3] = hdlr;
}
#endif

void af_codec_min_phase_mode_enable(enum AUD_STREAM_T stream)
{
    af_lock_thread();

    hal_codec_min_phase_mode_enable(stream);

    af_unlock_thread();
}

void af_codec_min_phase_mode_disable(enum AUD_STREAM_T stream)
{
    af_lock_thread();

    hal_codec_min_phase_mode_disable(stream);

    af_unlock_thread();
}

int af_anc_open(enum ANC_TYPE_T type, enum AUD_SAMPRATE_T play_rate,
                enum AUD_SAMPRATE_T capture_rate, AF_ANC_HANDLER handler)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

#ifdef AF_DEVICE_INT_CODEC
    codec_anc_open(type, play_rate, capture_rate, handler);
#endif

    af_unlock_thread();

    return AF_RES_SUCCESS;
}

int af_anc_close(enum ANC_TYPE_T type)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

#ifdef AF_DEVICE_INT_CODEC
    codec_anc_close(type);
#endif

    af_unlock_thread();

    return AF_RES_SUCCESS;
}

#ifdef VOICE_DETECTOR_EN
int af_vad_open_simplified(bool init, struct AUD_VAD_SIMP_CFG_T *cfg)
{
    struct AUD_VAD_CONFIG_T c;

    c.type        = cfg->type;
    c.sample_rate = cfg->sample_rate;
    c.bits        = cfg->bits;
    c.handler     = cfg->handler;
    c.adc_gain    = cfg->adc_gain;
    c.frame_len   = cfg->frame_len;
    c.sth         = cfg->sound_thresh;
    c.mvad        = cfg->frame_thresh;
    c.psd_th[0]   = VAD_DEF_PSD_TH0;
    c.psd_th[1]   = VAD_DEF_PSD_TH1;
    c.udc         = VAD_DEF_UDC;
    c.upre        = VAD_DEF_UPRE;
    c.dig_mode    = VAD_DEF_DIG_MODE;
    c.pre_gain    = VAD_DEF_PRE_GAIN;
    c.dc_bypass   = VAD_DEF_DC_BYPASS;
    c.frame_th[0] = VAD_DEF_FRAME_TH0;
    c.frame_th[1] = VAD_DEF_FRAME_TH0;
    c.frame_th[2] = VAD_DEF_FRAME_TH0;
    c.range[0]    = VAD_DEF_RANGE0;
    c.range[1]    = VAD_DEF_RANGE1;
    c.range[2]    = VAD_DEF_RANGE2;
    c.range[3]    = VAD_DEF_RANGE3;

    return af_vad_open(&c);
}

int af_vad_open(const struct AUD_VAD_CONFIG_T *cfg)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

    codec_vad_open(cfg);

    af_unlock_thread();

    return AF_RES_SUCCESS;
}

int af_vad_close(void)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

    codec_vad_close();

    af_unlock_thread();

    return AF_RES_SUCCESS;
}

int af_vad_start(void)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

    hal_codec_vad_start();

    af_unlock_thread();

    return AF_RES_SUCCESS;
}

int af_vad_stop(void)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

    hal_codec_vad_stop();

    af_unlock_thread();

    return AF_RES_SUCCESS;
}

uint32_t af_vad_get_data(uint8_t *buf, uint32_t len)
{
    return hal_codec_vad_recv_data(buf, len);
}

void af_vad_get_data_info(struct CODEC_VAD_BUF_INFO_T * vad_buf_info)
{
    hal_codec_get_vad_data_info(vad_buf_info);
}

#endif

#ifdef CODEC_DSD
void af_dsd_enable(void)
{
    enum AUD_STREAM_ID_T id;
    struct af_stream_cfg_t *role;
    bool opened = false;

    af_lock_thread();

    for (id = AUD_STREAM_ID_0; id < AUD_STREAM_ID_NUM; id++) {
        role = af_get_stream_role(id, AUD_STREAM_PLAYBACK);
        if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
            if (role->cfg.device == AUD_STREAM_USE_INT_CODEC && role->dma_cfg.dst_periph == HAL_AUDMA_CODEC_TX) {
                ASSERT(role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE),
                       "Bad stream status when DSD enabled: 0x%X", role->ctl.status);
                role->dma_cfg.dst_periph = HAL_AUDMA_DSD_TX;
                af_stream_update_dma_buffer(id, AUD_STREAM_PLAYBACK, role, &role->cfg);
                opened = true;
                break;
            }
        }
    }

    hal_codec_dsd_enable();
    af_dsd_enabled = true;

    af_unlock_thread();

    if (opened) {
        // Enable DSD sample rate handling
        af_stream_setup(id, AUD_STREAM_PLAYBACK, &role->cfg);
    }
}

void af_dsd_disable(void)
{
    enum AUD_STREAM_ID_T id;
    struct af_stream_cfg_t *role;
    bool opened = false;

    af_lock_thread();

    for (id = AUD_STREAM_ID_0; id < AUD_STREAM_ID_NUM; id++) {
        role = af_get_stream_role(id, AUD_STREAM_PLAYBACK);
        if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
            if (role->cfg.device == AUD_STREAM_USE_INT_CODEC && role->dma_cfg.dst_periph == HAL_AUDMA_DSD_TX) {
                ASSERT(role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE),
                       "Bad stream status when DSD disabled: 0x%X", role->ctl.status);
                role->dma_cfg.dst_periph = HAL_AUDMA_CODEC_TX;
                af_stream_update_dma_buffer(id, AUD_STREAM_PLAYBACK, role, &role->cfg);
                opened = true;
                break;
            }
        }
    }

    hal_codec_dsd_disable();
    af_dsd_enabled = false;

    af_unlock_thread();

    if (opened) {
        // Disable DSD sample rate handling
        af_stream_setup(id, AUD_STREAM_PLAYBACK, &role->cfg);
    }
}
#endif

#if defined(AF_DEVICE_I2S) || defined(AF_DEVICE_TDM)
static int af_stream_get_i2s_id(struct af_stream_cfg_t *role, enum HAL_I2S_ID_T *i2s_id_p)
{
    enum AUD_STREAM_USE_DEVICE_T dev;

    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) !=
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        return AF_RES_FAILD;
    }

    dev = role->cfg.device;

    if (dev == AUD_STREAM_USE_I2S0_MASTER || dev == AUD_STREAM_USE_TDM0_MASTER) {
        *i2s_id_p = HAL_I2S_ID_0;
#ifdef I2S1_BASE
    } else if (dev == AUD_STREAM_USE_I2S1_MASTER || dev == AUD_STREAM_USE_TDM1_MASTER) {
        *i2s_id_p = HAL_I2S_ID_1;
#endif
    } else {
        return AF_RES_FAILD;
    }

    return AF_RES_SUCCESS;
}

int af_i2s_sync_config(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, enum AF_I2S_SYNC_TYPE_T type, bool enable)
{
    int ret;
    struct af_stream_cfg_t *role;
    enum HAL_I2S_ID_T i2s_id;

    role = af_get_stream_role(id, stream);

    af_lock_thread();

    ret = af_stream_get_i2s_id(role, &i2s_id);
    if (ret) {
        goto _exit;
    }

    if (enable) {
        hal_i2s_clk_sync_enable(i2s_id, (enum HAL_I2S_SYNC_TYPE_T)type);
    } else {
        hal_i2s_clk_sync_disable(i2s_id);
    }

_exit:
    af_unlock_thread();

    return ret;
}

#ifdef I2S_RESAMPLE
int af_i2s_resample_config(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool enable)
{
    enum AF_RESULT_T ret;
    struct af_stream_cfg_t *role;
    enum HAL_I2S_ID_T i2s_id;

    role = af_get_stream_role(id, stream);

    af_lock_thread();

    ret = af_stream_get_i2s_id(role, &i2s_id);
    if (ret) {
        goto _exit;
    }

    if (enable) {
        hal_i2s_resample_enable(i2s_id);
    } else {
        hal_i2s_resample_disable(i2s_id);
    }

_exit:
    af_unlock_thread();

    return ret;
}
#endif
#endif

#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
//#define DEBUG_DAC_DC_AUTO_CALIB

#ifdef DEBUG_DAC_DC_AUTO_CALIB
#define DAC_DC_CALIB_GET_DC_CNT         8
#else
#define DAC_DC_CALIB_GET_DC_CNT         2
#endif
#define DAC_DC_CALIB_SAMP_RATE          AUD_SAMPRATE_48000
#ifdef  AUDIO_OUTPUT_SHORT_CALIB_TIME
#define DAC_DC_CALIB_BUF_SAMP_CNT       (DAC_DC_CALIB_SAMP_RATE * 16 / 1000)
#else
#define DAC_DC_CALIB_BUF_SAMP_CNT       (DAC_DC_CALIB_SAMP_RATE * 64 / 1000)
#endif
#define DAC_DC_CALIB_AVG_SAMP_CNT       (DAC_DC_CALIB_BUF_SAMP_CNT / 2 * DAC_DC_CALIB_GET_DC_CNT)

#define DAC_GAIN_CALIB_AUTO_CNT         4
#define DAC_DC_CALIB_AUTO_CNT           100
#define SET_LARGE_ANA_DC_CNT            20

// About +-50mV
#define DAC_DC_CALIB_MAX_ABS            0x50000
// About +- 13 mV
#define ADC_DC_CALIB_MAX_ABS            80000

#define FINAL_DAC_DC_CALIB_MAX_ABS      (0x3FFFF)

//#define AUDIO_OUTPUT_DEBUG_ANA_ADC

#ifdef DEBUG_DAC_DC_AUTO_CALIB
static volatile uint32_t dc_calib_loop_cnt;
#endif
static volatile int64_t dc_calib_sum_l;
static volatile int64_t dc_calib_sum_r;
static volatile uint32_t dc_calib_samp_cnt;
static volatile bool dc_calib_first_irq;

static uint32_t codec_dac_calc_dc_handler(uint8_t *buf, uint32_t len)
{
    int64_t dc_l, dc_r;
    uint32_t i;
    int32_t *samp;
    uint32_t samp_cnt;
//    uint32_t time = TICKS_TO_MS(hal_sys_timer_get());

//    TRACE(1, "[%d] CODEC_CAP: %s, buf=%x, len=%d", time, __func__, (int)buf, len);

    if (dc_calib_first_irq) {
        dc_calib_first_irq = false;
        return 0;
    }

    samp = (int32_t *)buf;
    samp_cnt = len / 4 / 2;

#ifdef DEBUG_DAC_DC_AUTO_CALIB
    int32_t min_l, max_l, min_r, max_r;
    int32_t val;

    min_l = samp[0];
    max_l = min_l;
    min_r = samp[1];
    max_r = min_r;
    for (i = 1; i < samp_cnt; i++) {
        val = samp[i * 2];
        if (min_l > val) {
            min_l = val;
        } else if (max_l < val) {
            max_l = val;
        }
        val = samp[i * 2 + 1];
        if (min_r > val) {
            min_r = val;
        } else if (max_r < val) {
            max_r = val;
        }
    }
#endif

    dc_l = 0;
    dc_r = 0;
    for (i = 0; i < samp_cnt; i++) {
        dc_l += (int64_t)samp[i * 2];
        dc_r += (int64_t)samp[i * 2 + 1];
    }

    dc_calib_sum_l += (int64_t)dc_l;
    dc_calib_sum_r += (int64_t)dc_r;
    dc_calib_samp_cnt += i;

#ifdef DEBUG_DAC_DC_AUTO_CALIB
    dc_calib_loop_cnt++;
    if (dc_calib_loop_cnt > DAC_DC_CALIB_GET_DC_CNT) {
        return 0;
    }

    dc_l /= (int)i;
    dc_r /= (int)i;

    TRACE(1, "[%4u] DC_L=%6d (%6d/%6d) DC_R=%6d (%6d/%6d)", dc_calib_loop_cnt, dc_l, min_l, max_l, dc_r, min_r, max_r);
#endif

    return 0;
}

static void get_codec_dac_dc(int32_t *dc_l, int32_t *dc_r)
{
    uint32_t lock;

    lock = int_lock();
    dc_calib_first_irq = true;
    dc_calib_sum_l = 0;
    dc_calib_sum_r = 0;
    dc_calib_samp_cnt = 0;
#ifdef DEBUG_DAC_DC_AUTO_CALIB
    dc_calib_loop_cnt = 0;
#endif
    int_unlock(lock);

    while (dc_calib_samp_cnt < DAC_DC_CALIB_AVG_SAMP_CNT
#ifdef DEBUG_DAC_DC_AUTO_CALIB
            || dc_calib_loop_cnt < DAC_DC_CALIB_GET_DC_CNT
#endif
          ) {
#ifdef RTOS
        osStatus_t r;
        r = osDelay(2);
        if (r != osOK) {
            TRACE(1, "osDelay failed %d", (int)r);
        } else {
//            TRACE(1, "dc_calib_samp_cnt=%d", dc_calib_samp_cnt);
        }
#else
        af_thread(NULL);
#endif
    }

    lock = int_lock();
    *dc_l = (int32_t)(dc_calib_sum_l / (int64_t)dc_calib_samp_cnt);
    *dc_r = (int32_t)(dc_calib_sum_r / (int64_t)dc_calib_samp_cnt);
    int_unlock(lock);

    TRACE(1, "Dac dc_l=%d dc_r=%d cnt=%u", *dc_l, *dc_r, dc_calib_samp_cnt);
}
#endif

static volatile uint8_t cal_dac_ana_gain = 0x11;
static volatile uint8_t cal_dac_ini_ana_gain = 0;
static volatile uint8_t cal_dac_gain_offset = 2;
static volatile uint8_t cal_dac_chan_enable = 3;
static volatile uint16_t cal_dac_ana_dc_l = 0;
static volatile uint16_t cal_dac_ana_dc_r = 0;
static volatile int32_t cal_dac_dig_dc_l = 0;
static volatile int32_t cal_dac_dig_dc_r = 0;
static volatile int32_t cal_dac_out_dc_l = 0;
static volatile bool cal_dac_out_enable = false;
static volatile bool cal_stream_is_opened = false;

void af_codec_calib_dac_chan_enable(bool en_l, bool en_r)
{
    if (en_l)
        cal_dac_chan_enable |= (1<<0);
    else
        cal_dac_chan_enable &= ~(1<<0);

    if (en_r)
        cal_dac_chan_enable |= (1<<1);
    else
        cal_dac_chan_enable &= ~(1<<1);
}

void af_codec_calib_param_setup(enum AF_CODEC_CALIB_PARAM_T type, uint32_t p0, uint32_t p1, uint32_t p2)
{
    switch (type) {
    case DAC_PARAM_ANA_GAIN:
        cal_dac_ana_gain     = (uint8_t)p0;
        cal_dac_ini_ana_gain = (uint8_t)p1;
        cal_dac_gain_offset  = (uint8_t)p2;
        break;
    case DAC_PARAM_ANA_DC:
        cal_dac_ana_dc_l = (uint16_t)p0;
        cal_dac_ana_dc_r = (uint16_t)p1;
        break;
    case DAC_PARAM_DIG_DC:
        cal_dac_dig_dc_l = (int32_t)p0;
        cal_dac_dig_dc_r = (int32_t)p1;
        break;
    case DAC_PARAM_OUT_DC:
        cal_dac_out_dc_l = (int32_t)p0;
        break;
    default:
        break;
    }
}

#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
static uint32_t codec_dac_output_dc_handler(uint8_t *buf, uint32_t len)
{
    if (cal_dac_out_enable) {
        int16_t *p = (int16_t *)buf;
        uint32_t n = len / sizeof(int16_t), i;
        int16_t outval = (int16_t)cal_dac_out_dc_l;

        for (i = 0; i < n; i++) {
            p[i] = outval;
        }
//        TRACE("DC OUTPUT: 0x%x, len=%d", outval, len);
    }
    return 0;
}
#endif

#ifdef AUDIO_OUTPUT_DIG_DC_DEEP_CALIB
int codec_calib_dac_dig_dc(uint32_t ch_l_en, uint32_t ch_r_en,
                           int32_t tgt_dc_l, int32_t tgt_dc_r,
                           uint32_t *comp_dc_l, uint32_t *comp_dc_r)
{
#define DC_CALIB_DEBUG
#define DC_DET_GATE    (10)
#define DC_DET_GATE_ERR (100)
#define DC_REG_MSB_POS (18)
#define DC_REG_EXT(v)  (((v)<<(31-(DC_REG_MSB_POS)))>>(31-(DC_REG_MSB_POS)))
    int i;
    int success = 0;
    int ch_l_done = 0, ch_r_done = 0;
    int32_t dc_l = 0, dc_r = 0;
    int32_t det_l = 0, det_r = 0;
    int32_t regval_l = 0, regval_r = 0;
    uint32_t comp_val_l = 0, comp_val_r = 0;
    uint32_t det_gate_l = DC_DET_GATE;
    uint32_t det_gate_r = DC_DET_GATE;

    if ((!ch_l_en) && (!ch_r_en)) {
        return 0;
    }
    TRACE(1, "CALIB: TGT_DC: tgt_dc_l=%d, tgt_dc_r=%d", tgt_dc_l, tgt_dc_r);

    analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_ADD_DAC);
    osDelay(10);

    get_codec_dac_dc(&dc_l, &dc_r);
    det_l = tgt_dc_l - dc_l;
    det_r = tgt_dc_r - dc_r;

    for (i = DC_REG_MSB_POS; i >= 0;) {
#ifdef DC_CALIB_DEBUG
        TRACE(1, "[%d]:dc_l=%d,tgt_dc_l=%d,det_l=%d",i,dc_l,tgt_dc_l,det_l);
        TRACE(1, "[%d]:dc_r=%d,tgt_dc_r=%d,det_r=%d",i,dc_r,tgt_dc_r,det_r);
#endif
        if (ch_l_en) {
            if (!ch_l_done) {
                if (ABS(det_l) < det_gate_l) {
                    ch_l_done = 1;
                    TRACE(1, "[%d]: DONE: comp_val_l=%x", i, comp_val_l);
                }
                if (!ch_l_done) {
                    if (det_l < 0) {
                        comp_val_l |= (1<<i);
                    } else {
                        if (i < DC_REG_MSB_POS) {
                            comp_val_l &= ~(1<<(i+1));
                            comp_val_l |= (1<<i);
                        } else {
                            comp_val_l &= ~(1<<DC_REG_MSB_POS);
                        }
                    }
                    regval_l = (int32_t)comp_val_l;
                    regval_l = DC_REG_EXT(regval_l);
                }
            }
#ifdef DC_CALIB_DEBUG
            TRACE(1, "[%d]:comp_val_l=%x,regval_l=%x",i,comp_val_l,regval_l);
#endif
        }
        if (ch_r_en) {
            if (!ch_r_done) {
                if (ABS(det_r) < det_gate_r) {
                    ch_r_done = 1;
                    TRACE(1, "[%d]: DONE: comp_val_r=%x", i, comp_val_r);
                }
                if (!ch_r_done) {
                    if (det_r < 0) {
                        comp_val_r |= (1<<i);
                    } else {
                        if (i < DC_REG_MSB_POS) {
                            comp_val_r &= ~(1<<(i+1));
                            comp_val_r |= (1<<i);
                        } else {
                            comp_val_r &= ~(1<<DC_REG_MSB_POS);
                        }
                    }
                    regval_r = (int32_t)comp_val_r;
                    regval_r = DC_REG_EXT(regval_r);
                }
            }
#ifdef DC_CALIB_DEBUG
            TRACE(1, "[%d]:comp_val_r=%x,regval_r=%x",i,comp_val_r,regval_r);
#endif
        }
        if (ch_l_en && ch_r_en) {
            if (ch_l_done && ch_r_done) {
                TRACE(1, "DAC CH L/R DC calib done");
                success = 1;
                break;
            }
        } else if (ch_l_en) {
            if (ch_l_done) {
                TRACE(1, "DAC CH L DC calib done");
                success = 1;
                break;
            }
        } else if (ch_r_en) {
            if (ch_r_done) {
                TRACE(1, "DAC CH R DC calib done");
                success = 1;
                break;
            }
        }
        hal_codec_dac_dc_offset_enable(regval_l, regval_r);
        osDelay(5);

        get_codec_dac_dc(&dc_l, &dc_r);
        det_l = dc_l - tgt_dc_l;
        det_r = dc_r - tgt_dc_r;
        i--;
#ifdef DC_CALIB_DEBUG
        TRACE(1,"-----------------------");
#endif
    }
    // DC CALIB CHECK
    if (!success) {
        if (ch_l_en && !ch_l_done) {
            if (ABS(det_l) > DC_DET_GATE_ERR) {
                TRACE(false, " ** L DAC CALIB FAIL det_l=%d **", det_l);
            } else {
                ch_l_done = 1;
            }
        }
        if (ch_r_en && !ch_r_done) {
            if (ABS(det_r) > DC_DET_GATE_ERR) {
                TRACE(false, " ** R DAC CALIB FAIL det_l=%d **", det_r);
            } else {
                ch_r_done = 1;
            }
        }
        success = (ch_l_en ? ch_l_done : 1) && (ch_r_en ? ch_r_done : 1);
        TRACE(1, "DAC DC CALIB CHECK success = %d", success);
    }

    TRACE(1, "FINAL DIG DC: regval_l=%x, regval_r=%x", regval_l, regval_r);
    if (comp_dc_l) {
        *comp_dc_l = regval_l;
    }
    if (comp_dc_r) {
        *comp_dc_r = regval_r;
    }
    return success;
}
#endif /* AUDIO_OUTPUT_DIG_DC_DEEP_CALIB */

#ifdef AUDIO_OUTPUT_ANA_DC_DEEP_CALIB
int codec_calib_dac_ana_dc(uint32_t ch_l_en, uint32_t ch_r_en,
                           int32_t tgt_dc_l, int32_t tgt_dc_r,
                           uint32_t *comp_dc_l, uint32_t *comp_dc_r)
{
#define DC_CALIB_DEBUG
#define ANA_DC_SIGN_BIT             (13)
#define ANA_DC_REG_MSB_POS          (12)
#define ANA_DC_REG_BIT_MAX_WEIGHT   (8) //BIT 12: x256(1<<8)
#define ANA_DC_DET_GATE             (10)
#define ANA_DC_DET_GATE_ERR         (100)

    int i;
    int success = 0;
    int ch_l_done = 0, ch_r_done = 0;
    int32_t dc_l = 0, dc_r = 0;
    int32_t det_l = 0, det_r = 0;
    int32_t orig_det_l = 0, orig_det_r = 0;
    uint16_t regval_l = 0, regval_r = 0;
    uint32_t det_gate_l = ANA_DC_DET_GATE, det_gate_r = ANA_DC_DET_GATE;
    int32_t weight_a_l, weight_b_l;
    int32_t weight_a_r, weight_b_r;
    int32_t weight_mid_l = 0, weight_mid_r = 0;

    if ((!ch_l_en) && (!ch_r_en)) {
        return 0;
    }
    TRACE(1, "CALIB: TGT_DC: tgt_dc_l=%d, tgt_dc_r=%d", tgt_dc_l, tgt_dc_r);

    analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_ADD_DAC);
    analog_aud_dc_calib_set_value(0, 0);
    osDelay(10);

    get_codec_dac_dc(&dc_l, &dc_r);
    det_l = tgt_dc_l - dc_l;
    det_r = tgt_dc_r - dc_r;

    orig_det_l = det_l;
    orig_det_r = det_r;
    TRACE(0, "orig_det_l: %d", orig_det_l);
    TRACE(0, "orig_det_r: %d", orig_det_r);

    int32_t dac_l_dc_value[ANA_DC_SIGN_BIT],  dac_r_dc_value[ANA_DC_SIGN_BIT];
    int32_t max_dac_l_dc = 0, max_dac_r_dc = 0;
    for (uint16_t reg_bit = 0; reg_bit < ANA_DC_SIGN_BIT; reg_bit++) {
        regval_l = (1 << reg_bit);
        regval_r = (1 << reg_bit);
        if (orig_det_l < 0) {
            regval_l |= (1 << ANA_DC_SIGN_BIT);
        }
        if (orig_det_r < 0) {
            regval_r |= (1 << ANA_DC_SIGN_BIT);
        }
        analog_aud_dc_calib_set_value(regval_l, regval_r);

        get_codec_dac_dc(&dc_l, &dc_r);
        det_l = tgt_dc_l - dc_l;
        det_r = tgt_dc_r - dc_r;

        dac_l_dc_value[reg_bit] = orig_det_l - det_l;
        dac_r_dc_value[reg_bit] = orig_det_r - det_r;
    }

    for (uint16_t reg_bit = 0; reg_bit < ANA_DC_SIGN_BIT; reg_bit++) {
        max_dac_l_dc += ABS(dac_l_dc_value[reg_bit]);
        TRACE(0, "[%d] dc_l: %d", reg_bit, dac_l_dc_value[reg_bit]);
    }
    for (uint16_t reg_bit = 0; reg_bit < ANA_DC_SIGN_BIT; reg_bit++) {
        max_dac_r_dc += ABS(dac_r_dc_value[reg_bit]);
        TRACE(0, "[%d] dc_r: %d", reg_bit, dac_r_dc_value[reg_bit]);
    }

    weight_a_l = -max_dac_l_dc;
    weight_b_l = max_dac_l_dc;

    weight_a_r = -max_dac_r_dc;
    weight_b_r = max_dac_r_dc;
    analog_aud_dc_calib_set_value(0, 0);
    if (ch_l_en) {
        TRACE(0, "init [%d, %d]", weight_a_l, weight_b_l);
    }
    if (ch_r_en) {
        TRACE(0, "init [%d, %d]", weight_a_r, weight_b_r);
    }

    get_codec_dac_dc(&dc_l, &dc_r);
    det_l = tgt_dc_l - dc_l;
    det_r = tgt_dc_r - dc_r;

    for (i = ANA_DC_REG_MSB_POS; i >= 0;) {
#ifdef DC_CALIB_DEBUG
        TRACE(1, "[%d]:dc_l=%d,tgt_dc_l=%d,det_l=%d",i,dc_l,tgt_dc_l,det_l);
        TRACE(1, "[%d]:dc_r=%d,tgt_dc_r=%d,det_r=%d",i,dc_r,tgt_dc_r,det_r);
#endif
        if (ch_l_en) {
            if (!ch_l_done) {
                if (ABS(det_l) < det_gate_l) {
                    ch_l_done = 1;
                    TRACE(1, "[%d]: DONE: weight_mid_l=%d", i, weight_mid_l);
                }
                if (!ch_l_done) {
                    if (det_l < 0) {
                        weight_a_l = weight_mid_l;
                    } else {
                        weight_b_l = weight_mid_l;
                    }
                    TRACE(0, "[%d]:[%d, %d]", i, weight_a_l, weight_b_l);
                }
            }
            TRACE(1, "[%d]: weight_mid_l=%d, regval_l=0x%x", i, weight_mid_l, regval_l);
        }
        if (ch_r_en) {
            if (!ch_r_done) {
                if (ABS(det_r) < det_gate_r) {
                    ch_r_done = 1;
                    TRACE(1, "[%d]: DONE: weight_mid_r=%d", i, weight_mid_r);
                }
                if (!ch_r_done) {
                    if (det_r < 0) {
                        weight_a_r = weight_mid_r;
                    } else {
                        weight_b_r = weight_mid_r;
                    }
                    TRACE(0, "[%d]:[%d, %d]", i, weight_a_r, weight_b_r);
                }
            }
            TRACE(1, "[%d]: weight_mid_r=%d, regval_r=0x%x", i, weight_mid_r, regval_r);
        }

        if (ch_l_en && ch_r_en) {
            if (ch_l_done && ch_r_done) {
                TRACE(1, "DAC CH L/R DC calib done");
                success = 1;
                break;
            }
        } else if (ch_l_en) {
            if (ch_l_done) {
                TRACE(1, "DAC CH L DC calib done");
                success = 1;
                break;
            }
        } else if (ch_r_en) {
            if (ch_r_done) {
                TRACE(1, "DAC CH R DC calib done");
                success = 1;
                break;
            }
        }
        weight_mid_l = (weight_a_l + weight_b_l) / 2;
        weight_mid_r = (weight_a_r + weight_b_r) / 2;
        regval_l = analog_aud_dc_diff_to_val(weight_mid_l, dac_l_dc_value);
        regval_r = analog_aud_dc_diff_to_val(weight_mid_r, dac_r_dc_value);
        analog_aud_dc_calib_set_value(regval_l, regval_r);
        osDelay(5);

        get_codec_dac_dc(&dc_l, &dc_r);
        det_l = tgt_dc_l - dc_l;
        det_r = tgt_dc_r - dc_r;
        i--;
#ifdef DC_CALIB_DEBUG
        TRACE(1,"-----------------------");
#endif
    }
    // DC CALIB CHECK
    if (!success) {
        if (ch_l_en && !ch_l_done) {
            if (ABS(det_l) > ANA_DC_DET_GATE_ERR) {
                TRACE(false, " ** L DAC CALIB FAIL det_l=%d **", det_l);
            } else {
                ch_l_done = 1;
            }
        }
        if (ch_r_en && !ch_r_done) {
            if (ABS(det_r) > ANA_DC_DET_GATE_ERR) {
                TRACE(false, " ** R DAC CALIB FAIL det_r=%d **", det_r);
            } else {
                ch_r_done = 1;
            }
        }
        success = (ch_l_en ? ch_l_done : 1) && (ch_r_en ? ch_r_done : 1);
        TRACE(1, "DAC DC CALIB CHECK success = %d", success);
    }

    TRACE(1, "FINAL ANA DC: regval_l=%x, regval_r=%x", regval_l, regval_r);
    if (comp_dc_l) {
        *comp_dc_l = regval_l;
    }
    if (comp_dc_r) {
        *comp_dc_r = regval_r;
    }
    // DAC dre dc select ana ctrl mode
    analog_aud_dre_dc_sel(true);
    return success;
}
#endif /* AUDIO_OUTPUT_ANA_DC_DEEP_CALIB */

#ifndef DAC_DC_CALIB_MIC_CHAN_MAP
#define DAC_DC_CALIB_MIC_CHAN_MAP (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#endif
#define DAC_DC_CALIB_SPK_CHAN_MAP (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)

int af_codec_calib_dac_dc(enum AF_CODEC_CALIB_CMD_T calib_cmd,
                          struct AF_CODEC_CALIB_CFG_T *cfg)
{
#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    const uint32_t dc_avg_samp_cnt = DAC_DC_CALIB_BUF_SAMP_CNT;
    uint32_t ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;
    uint8_t *play_buf, *cap_buf;
    uint32_t play_buf_len, cap_buf_len;
    int i;
    int32_t adc_add_dac_l, adc_add_dac_r;
    int32_t adc_sub_dac_l, adc_sub_dac_r;
    int32_t dc_target_l, dc_target_r;
    int32_t dc_l, dc_r;
    int32_t comp_l = 0, comp_r = 0;
    int32_t comp_old_l = 0, comp_old_r = 0;
    uint32_t val_l = 0, val_r = 0;
    int32_t diff_l, diff_r;
    int16_t dc_step_l = 0, dc_step_r = 0;
    uint32_t en_l, en_r;
    uint8_t *buf = cfg->buf;
    uint32_t len = cfg->len;
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
    uint32_t ana_val_l = 0, ana_val_r = 0;
    analog_aud_dre_dc_sel(false);
#endif

    uint32_t time = hal_fast_sys_timer_get();

    en_l = (cal_dac_chan_enable >> 0)&0x1;
    en_r = (cal_dac_chan_enable >> 1)&0x1;

    af_codec_calib_cmd = calib_cmd;
    // open stream for dac calibration
    if (calib_cmd == CODEC_CALIB_CMD_OPEN) {
        if (cal_stream_is_opened) {
            TRACE(1, "dac calib stream already opened");
            goto _end;
        }
        TRACE(1, "\nOPEN CALIB STREAM\n");

        play_buf = (uint8_t *)(((uint32_t)buf + 0x3) & ~0x3);
        play_buf_len = DAC_DC_CALIB_SAMP_RATE / 1000 * 2 * 2 * 10; //48K,16bit,2ch,10 frame
        cap_buf = play_buf + play_buf_len;
        cap_buf_len = dc_avg_samp_cnt * 2 * 4; //48K, 24bit, 2ch, 4 frame

        TRACE(1, "playback stream: play_buf=%x, play_buf_len=%d", (int)play_buf, play_buf_len);
        TRACE(1, "capture  stream: cap_buf=%x,  cap_buf_len=%d",  (int)cap_buf,  cap_buf_len);

        ASSERT(cap_buf + cap_buf_len <= buf + len, "buf too small: len=%u but needs %u", len, cap_buf + cap_buf_len - buf);

        for (i = 0; i < (play_buf_len + cap_buf_len) / 4; i++) {
            *((volatile uint32_t *)play_buf + i) = 0;
        }

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits        = AUD_BITS_16;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.channel_map = DAC_DC_CALIB_SPK_CHAN_MAP;
        stream_cfg.sample_rate = DAC_DC_CALIB_SAMP_RATE;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.vol         = 0;
        stream_cfg.io_path     = AUD_IO_PATH_NULL;
        stream_cfg.handler     = codec_dac_output_dc_handler;
        stream_cfg.data_ptr    = play_buf;
        stream_cfg.data_size   = play_buf_len;
        TRACE(1, "PLAY_BUF:%x, LEN=%d", (uint32_t)play_buf, play_buf_len);

        ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.bits        = AUD_BITS_24;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.channel_map = DAC_DC_CALIB_MIC_CHAN_MAP;
        stream_cfg.sample_rate = DAC_DC_CALIB_SAMP_RATE;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.vol         = 0;
        stream_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler     = codec_dac_calc_dc_handler;
        stream_cfg.data_ptr    = cap_buf;
        stream_cfg.data_size   = cap_buf_len;
        TRACE(1, "CAP_BUF:%x, LEN=%d", (uint32_t)cap_buf, cap_buf_len);

        ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

#if 1
        hal_codec_dac_dc_auto_calib_enable();
        analog_aud_dac_dc_auto_calib_enable();
        osDelay(200);
#endif
        ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);
        ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);

        hal_codec_dac_dc_auto_calib_enable();
        analog_aud_dac_dc_auto_calib_enable();
        osDelay(200);

        cal_stream_is_opened = true;
        goto _end;
    }

    if (calib_cmd == CODEC_CALIB_CMD_CLOSE) {
        TRACE(1, "\nCLOSE CALIB STREAM\n");
        ret = af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "af_stream_stop capture failed: %d", ret);

        ret = af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af_stream_stop playback failed: %d", ret);

        analog_aud_dac_dc_auto_calib_disable();
        hal_codec_dac_dc_auto_calib_disable();

        ret = af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "af_stream_close capture failed: %d", ret);

        ret = af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af_stream_close playback failed: %d", ret);

        codec_int_stream_reset_state(AUD_STREAM_CAPTURE);
        codec_int_stream_reset_state(AUD_STREAM_PLAYBACK);

        TRACE(1, "\nDC auto calib consumes %u ms\n", FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - time));

        cal_stream_is_opened = false;

        af_set_dac_dc_offset();
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        analog_aud_dre_dc_sel(true);
#endif
        goto _end;
    }

    ASSERT(cal_stream_is_opened == true, "calib stream is not opend");

    TRACE(1, "\nADC only\n");
    if (calib_cmd == CODEC_CALIB_CMD_DIG_GAIN) {
        analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_ONLY);
#ifdef AUDIO_OUTPUT_DEBUG_ANA_ADC
        osDelay(3000);
#endif
        osDelay(10);
        get_codec_dac_dc(&dc_target_l, &dc_target_r);
    } else {
        analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_SUB_DAC);
        osDelay(10);
        get_codec_dac_dc(&adc_sub_dac_l, &adc_sub_dac_r);

        analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_ADD_DAC);
        osDelay(10);
        get_codec_dac_dc(&adc_add_dac_l, &adc_add_dac_r);

        dc_target_l = (adc_add_dac_l + adc_sub_dac_l) / 2;
        dc_target_r = (adc_add_dac_r + adc_sub_dac_r) / 2;
        TRACE(1, "dc_target_l = %d, dc_target_r = %d", dc_target_l, dc_target_r);
    }

#ifdef AUDIO_OUTPUT_USE_FIXED_DC
    analog_aud_dc_calib_get_fixed_comp_value(cal_dac_ana_gain, &dc_l, &dc_r);
    TRACE(1, "FIXED DC: GAIN=%d, L=%d, R=%d", cal_dac_ana_gain, dc_l, dc_r);
    dc_target_l += dc_l;
    dc_target_r += dc_r;
#endif
    /* check ADC DC value */
    if (calib_cmd == CODEC_CALIB_CMD_DIG_DC) {
#ifdef AUDIO_OUTPUT_ASSERT_LARGE_DC
        if (en_l) {
            ASSERT(ABS(dc_target_l) <= ADC_DC_CALIB_MAX_ABS,
                   "ADC_DC_L too large: %d", dc_target_l);
        }
        if (en_r) {
            ASSERT(ABS(dc_target_r) <= ADC_DC_CALIB_MAX_ABS,
                   "ADC_DC_R too large: %d", dc_target_r);
        }
#elif defined(AUDIO_OUTPUT_ERROR_LARGE_DC)
        if (en_l) {
            if (ABS(dc_target_l) > ADC_DC_CALIB_MAX_ABS) {
                cfg->state = CODEC_CALIB_STATE_ERR_ADC_DC_L;
                goto _end;
            }
        }
        if (en_r) {
            if (ABS(dc_target_r) > ADC_DC_CALIB_MAX_ABS) {
                cfg->state = CODEC_CALIB_STATE_ERR_ADC_DC_R;
                goto _end;
            }
        }
#endif
    }
    TRACE(1, "\nDAC TO ADC\n");
    analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_ADD_DAC);
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
    hal_codec_set_dac_ana_gain(cal_dac_ini_ana_gain, cal_dac_gain_offset);
    analog_aud_dc_calib_set_value(0, 0);
    hal_codec_dac_dc_offset_enable(cal_dac_dig_dc_l, cal_dac_dig_dc_r);
    dc_step_l = analog_aud_dac_dc_get_step();
    dc_step_r = dc_step_l;
#else
    uint32_t comp_gate_l = 0, comp_gate_r = 0;
    dc_step_l = 1;
    dc_step_r = dc_step_l;
    if (cal_dac_ana_gain >= 0xF) {
        comp_gate_l = dc_step_l * 10 / 2;//0.163*10=1.63
        comp_gate_r = dc_step_r * 10 / 2;
    } else {
        comp_gate_l = dc_step_l * 50 ;//0.049*50=2.45
        comp_gate_r = dc_step_r * 50 ;
    }
    TRACE(1, "comp_gate_l=%d, comp_gate_r=%d", comp_gate_l, comp_gate_r);
    hal_codec_set_dac_ana_gain(cal_dac_ini_ana_gain, cal_dac_gain_offset);
    hal_codec_dac_dc_offset_enable(0, 0);
    analog_aud_dc_calib_set_value(0, 0);

    if (calib_cmd == CODEC_CALIB_CMD_SET_LARGE_ANA_DC) {
        int16_t ana_dc_l = 0, ana_dc_r = 0;
        uint16_t ana_reg_val_l = 0, ana_reg_val_r = 0;
#ifdef AUDIO_OUTPUT_SET_LARGE_ANA_DC
        bool ok_l = false, ok_r = false;

        TRACE(1,"\nSET LARGE ANA DC\n");
        TRACE(1,"dc_target_l=%d,dc_target_r=%d", dc_target_l, dc_target_r);
        dc_l = dc_r = 0;
        get_codec_dac_dc(&dc_l, &dc_r);
        TRACE(1,"INIT DAC DC dc_l=%d,dc_r=%d", dc_l, dc_r);
        analog_aud_dc_calib_get_large_ana_dc_value(&ana_dc_l, dc_l, dc_target_l, 0, true);
        analog_aud_dc_calib_get_large_ana_dc_value(&ana_dc_r, dc_r, dc_target_r, 1, true);
        TRACE(1, "ANA_DC init: ana_dc_l=%d,ana_dc_r=%d", ana_dc_l, ana_dc_r);
        ana_reg_val_l = analog_aud_dac_dc_diff_to_val(ana_dc_l);
        ana_reg_val_r = analog_aud_dac_dc_diff_to_val(ana_dc_r);
        analog_aud_dc_calib_set_value(ana_reg_val_l, ana_reg_val_r);
        TRACE(1, "ANA_DC init: ana_reg_val_l=0x%x,ana_reg_val_l=0x%x", ana_reg_val_l, ana_reg_val_l);
        analog_aud_dc_calib_enable(true);
        for (i = 0; i < SET_LARGE_ANA_DC_CNT; i++) {
            osDelay(5);
            get_codec_dac_dc(&dc_l, &dc_r);
            if (en_l && !en_r) {
                ok_l = analog_aud_dc_calib_get_large_ana_dc_value(&ana_dc_l, dc_l, dc_target_l, 0, false);
                if (ok_l) {
                    break;
                }
            } else if (en_r && !en_l) {
                ok_r = analog_aud_dc_calib_get_large_ana_dc_value(&ana_dc_r, dc_r, dc_target_r, 1, false);
                if (ok_r) {
                    break;
                }
            } else if (en_l && en_r) {
                ok_l = analog_aud_dc_calib_get_large_ana_dc_value(&ana_dc_l, dc_l, dc_target_l, 0, false);
                ok_r = analog_aud_dc_calib_get_large_ana_dc_value(&ana_dc_r, dc_r, dc_target_r, 1, false);
                if (ok_l && ok_r) {
                    break;
                }
            }
            TRACE(1, "ANA_DC[%d]: ana_dc_l=%d,ana_dc_r=%d,dc_l=%d,dc_r=%d", i, ana_dc_l, ana_dc_r, dc_l, dc_r);
            ana_reg_val_l = analog_aud_dac_dc_diff_to_val(ana_dc_l);
            ana_reg_val_r = analog_aud_dac_dc_diff_to_val(ana_dc_r);
            analog_aud_dc_calib_set_value(ana_reg_val_l, ana_reg_val_r);
            TRACE(1, "ANA_DC[%d]: ana_reg_val_l=0x%x,ana_reg_val_r=0x%x,dc_l=%d,dc_r=%d", i, ana_reg_val_l, ana_reg_val_r, dc_l, dc_r);
        }
#endif /* AUDIO_OUTPUT_SET_LARGE_ANA_DC */
        ana_reg_val_l = analog_aud_dac_dc_diff_to_val(ana_dc_l);
        ana_reg_val_r = analog_aud_dac_dc_diff_to_val(ana_dc_r);
        cfg->ana_dc_l = ana_reg_val_l;
        cfg->ana_dc_r = ana_reg_val_r;
        TRACE(1, "====>Final ana_dc_l=0x%x, ana_dc_r=0x%x",cfg->ana_dc_l, cfg->ana_dc_r);
        goto _end;
    }
#endif

    TRACE(1, "\nSET ANA DC\n");
    TRACE(1, "cal_dac_ana_dc_l=0x%x, cal_dac_ana_dc_r=0x%x", cal_dac_ana_dc_l, cal_dac_ana_dc_r);
    analog_aud_dc_calib_set_value(cal_dac_ana_dc_l, cal_dac_ana_dc_r);
    analog_aud_dc_calib_enable(true);

    if (calib_cmd == CODEC_CALIB_CMD_DIG_GAIN) {
        int32_t dc_out_l = 0, dc_out_r = 0;

        TRACE(1, "\nCALIB DAC GAIN\n");
        TRACE(1, "cal_dac_dig_dc_l=%d, cal_dac_dig_dc_r=%d",cal_dac_dig_dc_l, cal_dac_dig_dc_r);
        hal_codec_dac_dc_offset_enable(cal_dac_dig_dc_l, cal_dac_dig_dc_r);
        hal_codec_set_dig_dac_gain_dr(DAC_DC_CALIB_SPK_CHAN_MAP, 0);
        cal_dac_out_enable = true;
        osDelay(5);
        get_codec_dac_dc(&dc_l, &dc_r);
        for (i = 0; i < DAC_GAIN_CALIB_AUTO_CNT; i++) {
            get_codec_dac_dc(&dc_l, &dc_r);
            dc_out_l += (dc_l - dc_target_l);
            dc_out_r += (dc_r - dc_target_r);
        }
        cal_dac_out_enable = false;
        dc_out_l /= DAC_GAIN_CALIB_AUTO_CNT;
        dc_out_r /= DAC_GAIN_CALIB_AUTO_CNT;
        cfg->out_dc_l = dc_out_l;
        cfg->out_dc_r = dc_out_r;
        TRACE(1, "====>Final dc_out_l=%d, dc_out_r=%d", dc_out_l, dc_out_r);
        goto _end;
    }

    if (calib_cmd == CODEC_CALIB_CMD_GET_CUR_DC) {
        get_codec_dac_dc(&dc_l, &dc_r);
        osDelay(5);
        cfg->dig_dc_l = dc_target_l;
        cfg->dig_dc_r = dc_target_r;
        cfg->out_dc_l = dc_l;
        cfg->out_dc_r = dc_r;
        TRACE(1, "====>GET_CUR_DC: tgt_l=%d, tgt_r=%d, dc_l=%d, dc_r=%d",
              dc_target_l, dc_target_r, dc_l, dc_r);
        goto _end;
    }

    if (calib_cmd == CODEC_CALIB_CMD_CHECK_DC_RESULT) {
        int32_t result_l, result_r;

        TRACE(1, "\nDAC DC RESULT CHECK\n");
        hal_codec_dac_dc_offset_enable(cal_dac_dig_dc_l, cal_dac_dig_dc_r);

        get_codec_dac_dc(&dc_l, &dc_r);
        osDelay(5);
        result_l = en_l ? (dc_target_l - dc_l) : 0;
        result_r = en_r ? (dc_target_r - dc_r) : 0;

        TRACE(1, "====>CHECK_DC_RESULT: det_l=%d, det_r=%d", result_l, result_r);
        cfg->dig_dc_l = result_l;
        cfg->dig_dc_r = result_r;

        goto _end;
    }

    TRACE(1, "\nCALIB DIG DC\n");
    val_l = val_r = 0;
    diff_l = diff_r = 0;
    comp_old_l = comp_old_r = 0;
#ifdef AUDIO_OUTPUT_DEBUG_ANA_ADC
    do {
        osDelay(5);
        get_codec_dac_dc(&dc_l, &dc_r);
        TRACE(1, "dc_tgt_l=%d, dc_tgt_r=%d", dc_target_l, dc_target_r);
    } while (1);
#endif

#if defined(AUDIO_OUTPUT_DIG_DC_DEEP_CALIB) || defined(AUDIO_OUTPUT_ANA_DC_DEEP_CALIB)
#if defined(AUDIO_OUTPUT_DIG_DC_DEEP_CALIB)
    ret = codec_calib_dac_dig_dc(en_l, en_r, dc_target_l, dc_target_r, &val_l, &val_r);
#elif defined(AUDIO_OUTPUT_ANA_DC_DEEP_CALIB)
    ret = codec_calib_dac_ana_dc(en_l, en_r, dc_target_l, dc_target_r, &ana_val_l, &ana_val_r);
    TRACE(0, "ana_val_l = 0x%x, ana_val_r = 0x%x", ana_val_l, ana_val_r);
#endif
    if (!ret) {
        cfg->state = CODEC_CALIB_STATE_ERR_DAC_DC_L | CODEC_CALIB_STATE_ERR_DAC_DC_R;
    }
    (void)dc_step_l;
    (void)dc_step_r;
    (void)diff_l;
    (void)diff_r;
    (void)comp_old_l;
    (void)comp_old_r;
    (void)comp_l;
    (void)comp_r;
#else
    for (i = 0; i < DAC_DC_CALIB_AUTO_CNT; i++) {
        if (cal_dac_ana_gain >= 0xF) {
            osDelay(5);
        } else {
            osDelay(5);
        }
        get_codec_dac_dc(&dc_l, &dc_r);

        if (en_l) {
            comp_l = dc_target_l - dc_l;
        }
        if (en_r) {
            comp_r = dc_target_r - dc_r;
        }
        TRACE(1, "[%u] comp_l=%d comp_r=%d", i, comp_l, comp_r);

#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        int16_t dc_step_old_l = 0, dc_step_old_r = 0;
        if (i == 1) {
            if (en_l) {
                dc_step_old_l = dc_step_l;
                dc_step_l -= diff_l ? comp_l / diff_l : 0;
            }
            if (en_r) {
                dc_step_old_r = dc_step_r;
                dc_step_r -= diff_r ? comp_r / diff_r : 0;
            }
            TRACE(1, "Update dc_step_l=%d->%d dc_step_r=%d->%d", dc_step_old_l, dc_step_l, dc_step_old_r, dc_step_r);
        }
#endif

        // DC noise is larger than one dc step unit ...
        if (en_l && !en_r) {
            if ((ABS(comp_l) <= dc_step_l)
#ifndef AUDIO_OUTPUT_DC_CALIB_ANA
                    || (ABS(comp_l) <= comp_gate_l)
#endif
               ) {
                TRACE(1, "break: comp_l=%d, dc_step_l=%d", comp_l, dc_step_l);
                break;
            }
        } else if (en_l && en_r) {
            if ((ABS(comp_l) < dc_step_l && ABS(comp_r) < dc_step_r)
#ifndef AUDIO_OUTPUT_DC_CALIB_ANA
                    || (ABS(comp_l) <= comp_gate_l && ABS(comp_r) <= comp_gate_r)
#endif
               ) {
                TRACE(1, "break: comp_l=%d, dc_step_l=%d", comp_l, dc_step_l);
                TRACE(1, "break: comp_r=%d, dc_step_r=%d", comp_r, dc_step_r);
                break;
            }
        } else if (!en_l && en_r) {
            if ((ABS(comp_r) <= dc_step_r)
#ifndef AUDIO_OUTPUT_DC_CALIB_ANA
                    || ABS(comp_r) <= comp_gate_r
#endif
               ) {
                TRACE(1, "break: comp_r=%d, dc_step_r=%d", comp_r, dc_step_r);
                break;
            }
        }
        if (i >= 2) {
            if (en_l) {
                if (ABS(comp_l) > 5 * ABS(comp_old_l) && ABS(comp_l) > 5 * dc_step_l) {
                    comp_l = dc_step_l * ((comp_l > 0) ? 1 : -1);
                    TRACE(1, "[%u] ERROR: comp_l too large -- reset to %d", i, comp_l);
                }
            }
            if (en_r) {
                if (ABS(comp_r) > 5 * ABS(comp_old_r) && ABS(comp_r) > 5 * dc_step_r) {
                    comp_r = dc_step_r * ((comp_r > 0) ? 1 : -1);
                    TRACE(1, "[%u] ERROR: comp_r too large -- reset to %d", i, comp_r);
                }
            }
        }
        if (en_l) {
            ASSERT(dc_step_l != 0, "[%u] zero dc_step_l", i);
            comp_old_l = comp_l;
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
            diff_l += (comp_l + (dc_step_l / 2) * (comp_l > 0 ? 1 : -1)) / dc_step_l;
#else
            diff_l += comp_l;
#endif
            ASSERT(ABS(comp_l) <= DAC_DC_CALIB_MAX_ABS, "[%u] comp_l too large: %d", i, comp_l);
            ASSERT(ABS(diff_l) <= DAC_DC_CALIB_MAX_ABS, "[%u] diff_l too large: %d", i, diff_l);
        } else {
            diff_l = comp_l = 0;
        }
        if (en_r) {
            ASSERT(dc_step_r != 0, "[%u] zero dc_step_r", i);
            comp_old_r = comp_r;
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
            diff_r += (comp_r + (dc_step_r / 2) * (comp_r > 0 ? 1 : -1)) / dc_step_r;
#else
            diff_r += comp_r;
#endif
            ASSERT(ABS(comp_r) <= DAC_DC_CALIB_MAX_ABS, "[%u] comp_r too large: %d", i, comp_r);
            ASSERT(ABS(diff_r) <= DAC_DC_CALIB_MAX_ABS, "[%u] diff_r too large: %d", i, diff_r);
        } else {
            diff_r = comp_r = 0;
        }
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
        val_l = analog_aud_dac_dc_diff_to_val(diff_l);
        val_r = analog_aud_dac_dc_diff_to_val(diff_r);
        analog_aud_dc_calib_set_value(val_l, val_r);
#else
#if defined(CHIP_BEST2300A)
        val_l = -diff_l;
        val_r = -diff_r;
#else
        val_l = diff_l;
        val_r = diff_r;
#endif
        hal_codec_dac_dc_offset_enable(val_l, val_r);
#endif
        TRACE(1, "[%u] val_l=0x%08X val_r=0x%08X diff_l=%d diff_r=%d", i, val_l, val_r, diff_l, diff_r);
    }
#endif /* AUDIO_OUTPUT_DIG_DC_DEEP_CALIB */
    if (calib_cmd == CODEC_CALIB_CMD_DIG_DC) {
        cfg->dig_dc_l = val_l;
        cfg->dig_dc_r = val_r;
#ifdef AUDIO_OUTPUT_ASSERT_LARGE_DC
        if (en_l) {
            ASSERT(ABS(diff_l) <= FINAL_DAC_DC_CALIB_MAX_ABS, "final DAC_DC_L too large: %d", val_l);
        }
        if (en_r) {
            ASSERT(ABS(diff_r) <= FINAL_DAC_DC_CALIB_MAX_ABS, "final DAC_DC_R too large: %d", val_r);
        }
#elif defined(AUDIO_OUTPUT_ERROR_LARGE_DC)
        if (en_l) {
            if (ABS(diff_l) > FINAL_DAC_DC_CALIB_MAX_ABS) {
                cfg->state = CODEC_CALIB_STATE_ERR_DAC_DC_L;
            }
        }
        if (en_r) {
            if (ABS(diff_r) > FINAL_DAC_DC_CALIB_MAX_ABS) {
                cfg->state = CODEC_CALIB_STATE_ERR_DAC_DC_R;
            }
        }
#endif
    }
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
    if (calib_cmd == CODEC_CALIB_CMD_ANA_DC) {
        cfg->ana_dc_l = (uint16_t)ana_val_l;
        cfg->ana_dc_r = (uint16_t)ana_val_r;
    }
#endif

    TRACE(1, "Final analog_gain: %d", cal_dac_ana_gain);
    TRACE(1, "Final comp_l=%d, comp_r=%d", comp_l, comp_r);
    TRACE(1, "Final diff_l=%d, diff_r=%d", diff_l, diff_r);
    TRACE(1, "Final val_l  =0x%08X val_r  =0x%08X", val_l, val_r);
#ifdef AUDIO_OUTPUT_DC_CALIB_ANA
    TRACE(1, "Final ana_val_l = 0x%08x ana_val_r = 0x%08x", (uint16_t)ana_val_l, (uint16_t)ana_val_r);
    TRACE(1, "Final ana_dc_l = 0x%08x ana_dc_r = 0x%08x", cfg->ana_dc_l, cfg->ana_dc_r);
    // TRACE(1, "Final efuse_l=0x%04X efuse_r=0x%04X", analog_aud_dc_calib_val_to_efuse(val_l), analog_aud_dc_calib_val_to_efuse(val_r));
#endif

    TRACE(1, "\nGetting final values consumes %u ms\n", FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - time));

    //hal_codec_set_dac_dc_offset(val_l, val_r);
    //hal_codec_dac_dc_offset_enable(val_l, val_r);
    //while (1) {}

_end:
    return 0;

#else
    cfg->dig_dc_l = 0;
    cfg->dig_dc_r = 0;
    cfg->ana_dc_l = 0;
    cfg->ana_dc_r = 0;
    cfg->out_dc_l = 0;
    cfg->out_dc_r = 0;
    return 1;
#endif
}

#ifdef CODEC_ERROR_HANDLING
static bool is_audio_stream_on[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];
static uint8_t af_supervisor_period_cnt_since_last_dma_irq[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];
static uint8_t alive_audio_stream_count = 0;
static af_enter_abnormal_state_callback_func_t af_enter_abnormal_state_cb_handler = NULL;

static void af_supervisor_timer_cb(void const *n);
osTimerDef(AF_SUPERVISOR_TIMER, af_supervisor_timer_cb);
osTimerId af_supervisor_timer_id = NULL;

static void af_supervisor_init(void)
{
    alive_audio_stream_count = 0;
    memset(is_audio_stream_on, 0, sizeof(is_audio_stream_on));
    memset(af_supervisor_period_cnt_since_last_dma_irq, 0, sizeof(af_supervisor_period_cnt_since_last_dma_irq));
    af_supervisor_timer_id = osTimerCreate(osTimer(AF_SUPERVISOR_TIMER), osTimerPeriodic, NULL);
}

static void af_ping_supervisor(enum AUD_STREAM_ID_T streamId, enum AUD_STREAM_T streamType)
{
    af_supervisor_period_cnt_since_last_dma_irq[streamId][streamType] = 0;
}


void af_register_enter_abnormal_state_callback(af_enter_abnormal_state_callback_func_t func)
{
    af_enter_abnormal_state_cb_handler = func;
}

static void af_supervisor_timer_cb(void const *n)
{
    for (uint8_t id = 0; id < AUD_STREAM_ID_NUM; id++) {
        for (uint8_t type = 0; type < AUD_STREAM_NUM; type++) {
            if (is_audio_stream_on[id][type]) {
                af_supervisor_period_cnt_since_last_dma_irq[id][type]++;
                if (af_supervisor_period_cnt_since_last_dma_irq[id][type] >=
                        AF_SUPERVISOR_TIMOUT_PERIOD_CNT_SINCE_LAST_DMA_IRQ) {
                    if (af_enter_abnormal_state_cb_handler != NULL) {
                        af_enter_abnormal_state_cb_handler(id, type);
                    }
                }
            }
        }
    }
}

static void af_update_stream_state(enum AUD_STREAM_ID_T streamId, enum AUD_STREAM_T streamType, bool isOn)
{
    if (is_audio_stream_on[streamId][streamType] ^ isOn) {
        is_audio_stream_on[streamId][streamType] = isOn;
        af_supervisor_period_cnt_since_last_dma_irq[streamId][streamType] = 0;

        uint8_t formerAliveStreamCount = alive_audio_stream_count;

        if (isOn) {
            if (alive_audio_stream_count < (AUD_STREAM_ID_NUM * AUD_STREAM_NUM)) {
                alive_audio_stream_count++;

                if (0 == formerAliveStreamCount) {
                    osTimerStart(af_supervisor_timer_id, AF_SUPERVISOR_PERIOD_IN_MS);
                }
            }
        } else {
            if (alive_audio_stream_count > 0) {
                alive_audio_stream_count--;
                if (0 == alive_audio_stream_count) {
                    osTimerStop(af_supervisor_timer_id);
                }
            }
        }
    }
}
#if 0
void af_codec_monitor_get_info(uint32_t *volume)
{
    *volume = audio_mon_volume;
}

void af_codec_monitor_get_info_interrupt(uint32_t (*irq_table)[2])
{
    for (int i = 0; i < AUD_STREAM_ID_NUM; i++)    {
        irq_table[i][0] = audio_mon_dma_irq[i][0];
        irq_table[i][1] = audio_mon_dma_irq[i][1];
    }
}

float af_codec_monitor_get_coef(void)
{
    return output_coef;
}
#endif
#endif

#ifdef AF_DELAY_HANDLE_DMA_IRQ_SUPPORT
void af_register_delay_ticks_get_callback(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
                                          uint32_t (*_af_delay_ticks_get_cb)(uint32_t dummy), uint32_t dummy)
{
    if (_af_delay_handle_ctx.is_occupized == true)
    {
        return;
    }

    _af_delay_handle_ctx.stream_id = (uint32_t)id;
    _af_delay_handle_ctx.stream = (uint32_t)stream;
    _af_delay_handle_ctx.cb = _af_delay_ticks_get_cb;
    _af_delay_handle_ctx.dummy = dummy;

    af_delay_handle_dma_irq_init();
}

void af_delay_handle_dma_irq_enable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool enable)
{
    if (_af_delay_handle_ctx.stream_id != (uint32_t)id ||
            _af_delay_handle_ctx.stream != (uint32_t)stream)
    {
        return;
    }

    if (enable == false)
    {
        if (_af_delay_handle_ctx.timer != NULL)
        {
            hwtimer_stop(_af_delay_handle_ctx.timer);
        }
    }

    _af_delay_handle_ctx.is_occupized = enable;
}
#endif

#ifdef AF_SELF_THREAD_SUPPORT
/* AF_SELF_THREAD_SUPPORT implies RTOS (enforced by #error at top of file). */

/* ---- Thread lifecycle layer ---- */

/* Alloc a free slot, create the thread, return tid.
 * Does NOT implicitly terminate existing threads.
 * Returns NULL on failure (no free slot or osThreadNew failed). */
osThreadId_t af_self_thread_create(const char *name, void *stack_mem,
                                   uint32_t stack_size, osPriority_t priority)
{
    struct af_self_thread_cfg_t *self_cfg = NULL;
    void *aligned_stack;
    uint32_t aligned_size;
    uint32_t lock;

    /* Validate pure input parameters first, before claiming any slot
     * or creating any resource, so failure can return NULL directly
     * with nothing to tear down. This check rejects the mismatched
     * pair where a static stack buffer is provided (stack_mem != NULL)
     * but its size is zero (stack_size == 0): a buffer without a
     * usable size cannot back a thread stack. The dynamic case
     * (stack_mem == NULL) is left to osThreadNew; static stacks are
     * further aligned and size-checked below. */
    if ((stack_mem != NULL) && (stack_size == 0)) {
        TRACE(0, "[%s] invalid stack pair: mem=%p size=%u",
              __func__, stack_mem, stack_size);
        return NULL;
    }

    aligned_stack = stack_mem;
    aligned_size = stack_size;
    if (aligned_stack != NULL) {
        uintptr_t base = (uintptr_t)aligned_stack;
        uintptr_t aligned_base = (base + 7U) & ~(uintptr_t)7U;
        uint32_t offset = (uint32_t)(aligned_base - base);
        aligned_stack = (void *)aligned_base;
        /* Subtract alignment offset so we never write past the
         * caller-provided buffer. */
        if (aligned_size > offset) {
            aligned_size -= offset;
        } else {
            TRACE(0, "[%s] stack too small after alignment", __func__);
            return NULL;
        }
        aligned_size &= ~7U;
        if (aligned_size < (64U + 8U)) {
            TRACE(0, "[%s] stack size %u below RTX5 minimum %u",
                  __func__, aligned_size, 64U + 8U);
            return NULL;
        }
    }

    /* alloc: find a free slot (tid == NULL) and reserve it atomically
     * by writing a sentinel tid before releasing int_lock. This
     * prevents concurrent callers from claiming the same slot. */
    lock = int_lock();
    for (uint32_t i = 0; i < AF_SELF_THREAD_MAX_NUM; i++) {
        if (af_self_thread_cfg[i].tid == NULL) {
            af_self_thread_cfg[i].tid = AF_SELF_THREAD_SLOT_RESERVED;
            self_cfg = &af_self_thread_cfg[i];
            break;
        }
    }
    int_unlock(lock);

    if (self_cfg == NULL) {
        TRACE(0, "[%s] no free self thread slot (MAX_NUM=%d)",
              __func__, AF_SELF_THREAD_MAX_NUM);
        return NULL;
    }

    self_cfg->quit = false;
    self_cfg->exited = false;
    self_cfg->stream_mask = 0;

    /* Save name */
    if (name != NULL) {
        strncpy(self_cfg->name, name, sizeof(self_cfg->name) - 1);
        self_cfg->name[sizeof(self_cfg->name) - 1] = '\0';
    } else {
        self_cfg->name[0] = '\0';
    }
    self_cfg->stack_mem = stack_mem;
    self_cfg->stack_size = stack_size;
    self_cfg->prio = priority;

    /* Create run_lock_mutex with the same lifecycle as the thread.
     * From here on a resource is held, so failure must go through
     * _create_fail to delete the mutex. */
    self_cfg->run_lock_mutex = osMutexNew(&af_run_lock_mutex_attr);
    if (self_cfg->run_lock_mutex == NULL) {
        TRACE(0, "[%s] run_lock_mutex create failed", __func__);
        goto _create_fail;
    }

    /* Use osThreadJoinable so the TCB survives after the thread exits and
     * af_self_thread_destroy() can osThreadJoin() it. join guarantees that
     * the thread's stack is no longer in use before stack_mem is reclaimed,
     * closing the use-after-free window that existed when exited was polled
     * on a detached thread (tid goes stale immediately after exit). */
    osThreadAttr_t thread_attr = {
        .name = self_cfg->name[0] ? self_cfg->name : "af_self",
        .attr_bits = osThreadJoinable,
        .priority = osPriorityAboveNormal,
        .stack_mem = aligned_stack,
    };
    if (aligned_size > 0) {
        thread_attr.stack_size = aligned_size;
    }
    if (priority > osPriorityNone) {
        thread_attr.priority = priority;
    }

    /* Create thread, passing self_cfg as argument so the thread
     * can access its own quit/exited flags. */
    osThreadId_t new_tid = osThreadNew(af_thread, self_cfg, &thread_attr);
    if (new_tid == NULL) {
        TRACE(0, "[%s] osThreadNew failed", __func__);
        goto _create_fail;
    }

    /* Commit the real tid, replacing the sentinel */
    lock = int_lock();
    self_cfg->tid = new_tid;
    int_unlock(lock);

    return new_tid;

_create_fail:
    /* run_lock_mutex may be NULL if osMutexNew itself failed. */
    if (self_cfg->run_lock_mutex != NULL) {
        osMutexDelete(self_cfg->run_lock_mutex);
        self_cfg->run_lock_mutex = NULL;
    }
    self_cfg->name[0] = '\0';
    self_cfg->stack_mem = NULL;
    self_cfg->stack_size = 0;
    self_cfg->prio = osPriorityNone;

    lock = int_lock();
    self_cfg->tid = NULL;
    int_unlock(lock);

    return NULL;
}

/* Destroy a self thread by tid.
 * Defensive: auto-clears stream_mask if non-zero (with warning).
 * Teardown is deterministic: the thread is created osThreadJoinable, so
 * osThreadJoin() can confirm its stack is no longer in use before stack_mem
 * is reclaimed (closing the use-after-free window that existed when exited
 * was polled on a detached thread).
 * Order: quit=true -> wait exited (grace) -> osThreadJoin (confirm) ->
 *        stream_mask=0 -> tid=NULL -> destroy mutex.
 * On timeout: returns AF_RES_FAILD without join/cleanup - the thread may
 * still be executing a handler that holds run_lock_mutex. Caller may
 * retry destroy after the thread eventually exits (exited will then be
 * true and the join below will reclaim the TCB from the terminate_list). */
uint32_t af_self_thread_destroy(osThreadId_t tid)
{
    uint32_t lock;
    struct af_self_thread_cfg_t *self_cfg;

    if (tid == NULL) {
        return AF_RES_FAILD;
    }

    self_cfg = af_self_thread_find_by_tid(tid);
    if (self_cfg == NULL) {
        return AF_RES_FAILD;
    }

    /* The thread may have already exited from a previous (timed-out) destroy
     * attempt - in that case exited is already true but osThreadJoin() was
     * never called, so the TCB is still in RTX5's terminate_list and the
     * stack may still be in use. The join below is therefore mandatory for
     * BOTH the first-attempt and retry paths. */
    if (!self_cfg->exited) {
        /* Signal quit and wake the thread from FlagsWait.
         * Do NOT clear stream_mask yet - if the thread is mid-handler,
         * AF_RUN_LOCK/UNLOCK uses af_self_thread_find_bound() to locate
         * the correct mutex. Clearing stream_mask prematurely would cause
         * it to fall back to the global mutex, corrupting lock state. */
        lock = int_lock();
        if (!self_cfg->quit) {
            self_cfg->quit = true;
            osThreadFlagsSet(tid, 0x01);
        }
        int_unlock(lock);

        /* Poll exited flag first (grace wait): confirms the thread has left
         * the handler and is on the exit path (break -> osThreadExit). The
         * thread is joinable, so the TCB (and tid) stays valid after exit,
         * making the subsequent osThreadJoin() safe. */
        for (uint32_t i = 0; i < AF_SELF_THREAD_QUIT_TIMEOUT_MS; i++) {
            if (self_cfg->exited) {
                break;
            }
            osDelay(1);
        }

        if (!self_cfg->exited) {
            TRACE(0, "[%s] ERROR: self thread quit timeout, deferring cleanup",
                  __func__);
            /* Thread is stuck in a handler and cannot reach the exit path.
             * Do NOT call osThreadJoin() (it would block forever since the
             * thread never reaches osThreadExit) and do NOT reclaim any
             * resource (the thread still needs stack_mem/run_lock_mutex).
             * Return failure so the caller is not dragged down; it may
             * retry destroy once the thread eventually exits. */
            return AF_RES_FAILD;
        }
    }

    /* exited==true means the thread already broke out of the loop and is
     * executing break -> epilogue -> osThreadExit (first attempt), OR has
     * already fully exited and its TCB sits in the terminate_list (retry of
     * a previously timed-out destroy that never joined). In both cases
     * osThreadJoin() is guaranteed to return within a few instructions
     * (microsecond range); it will not block indefinitely here. join
     * returns only after RTX5 has switched off the thread's stack and freed
     * the TCB, so reclaiming stack_mem below is safe (no use-after-free
     * window). This runs for every successful path, including the retry. */
    if (osThreadJoin(tid) != osOK) {
        TRACE(0, "[%s] ERROR: osThreadJoin failed after exited, tid may be stale",
              __func__);
        return AF_RES_FAILD;
    }

    /* Thread has fully terminated and its stack is no longer in use -
     * safe to clean up everything. */

    /* Defensive: auto-clear stream_mask if streams still bound */
    if (self_cfg->stream_mask != 0) {
        TRACE(0, "[%s] stream_mask=0x%x not empty, auto-clear",
              __func__, self_cfg->stream_mask);
        af_self_thread_mask_clear_all(self_cfg);
    }

    /* Clear tid under int_lock so DMA IRQ sees consistent state */
    lock = int_lock();
    self_cfg->tid = NULL;
    int_unlock(lock);

    /* Destroy run_lock: thread has exited, no handler can be holding
     * this lock anymore. */
    if (self_cfg->run_lock_mutex != NULL) {
        osMutexDelete(self_cfg->run_lock_mutex);
        self_cfg->run_lock_mutex = NULL;
    }

    /* Clear stored configuration */
    self_cfg->name[0] = '\0';
    self_cfg->stack_mem = NULL;
    self_cfg->stack_size = 0;
    self_cfg->prio = osPriorityNone;
    self_cfg->quit = false;
    self_cfg->exited = false;

    return AF_RES_SUCCESS;
}

/* Set priority of a self thread by tid */
uint32_t af_self_thread_set_priority(osThreadId_t tid, osPriority_t priority)
{
    struct af_self_thread_cfg_t *self_cfg;
    osStatus_t status;
    uint32_t ret = AF_RES_FAILD;

    af_lock_thread();

    self_cfg = af_self_thread_find_by_tid(tid);
    if (self_cfg == NULL) {
        goto _exit;
    }

    /* Store the requested priority */
    self_cfg->prio = priority;

    /* Nothing to do if the running thread already has this priority */
    if (osThreadGetPriority(tid) == priority) {
        ret = AF_RES_SUCCESS;
        goto _exit;
    }

    status = osThreadSetPriority(tid, priority);
    if (status == osOK) {
        ret = AF_RES_SUCCESS;
    }

_exit:
    af_unlock_thread();
    return ret;
}

/* ---- Stream binding layer ---- */

/* Bind multiple (id,stream) pairs to a self thread by tid.
 * If a stream is already bound to another thread, unbind from the
 * old thread first (with trace warning) then bind to the new one. */
uint32_t af_stream_bind_self_thread(
    const struct AF_SELF_THREAD_BIND_ENTRY_T *bind_list,
    uint32_t list_size,
    osThreadId_t tid)
{
    struct af_self_thread_cfg_t *self_cfg;

    if (bind_list == NULL || list_size == 0 || tid == NULL) {
        return AF_RES_FAILD;
    }

    self_cfg = af_self_thread_find_by_tid(tid);
    if (self_cfg == NULL) {
        TRACE(0, "[%s] tid %p not found", __func__, (void *)tid);
        return AF_RES_FAILD;
    }

    /* Reject binding if any stream in the list is already open.
     * Rebinding an open stream would race with the active DMA IRQ
     * handler on two different run_lock mutexes. */
    for (uint32_t i = 0; i < list_size; i++) {
        struct af_stream_cfg_t *role = af_get_stream_role(bind_list[i].id, bind_list[i].stream);
        if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
            TRACE(0, "[%s] (id=%d,stream=%d) already open, reject bind",
                  __func__, bind_list[i].id, bind_list[i].stream);
            return AF_RES_FAILD;
        }
    }

    for (uint32_t i = 0; i < list_size; i++) {
        uint32_t bit = af_self_thread_bit(bind_list[i].id, bind_list[i].stream);

        /* Check if already bound to another thread */
        struct af_self_thread_cfg_t *prev = af_self_thread_find_bound(bind_list[i].id, bind_list[i].stream);
        if (prev != NULL && prev != self_cfg) {
            TRACE(0, "[%s] (id=%d,stream=%d) rebind",
                  __func__, bind_list[i].id, bind_list[i].stream);
            af_self_thread_mask_clear(prev, bit);
        }

        af_self_thread_mask_set(self_cfg, bit);
    }

    return AF_RES_SUCCESS;
}

/* Unbind multiple (id,stream) pairs from their bound thread.
 * Automatically finds which thread each stream is bound to. */
uint32_t af_stream_unbind_self_thread(
    const struct AF_SELF_THREAD_BIND_ENTRY_T *bind_list,
    uint32_t list_size)
{
    if (bind_list == NULL || list_size == 0) {
        return AF_RES_FAILD;
    }

    /* Reject unbinding if any stream in the list is still open.
     * Unbinding an open stream would switch its run_lock ownership while
     * the active DMA IRQ handler may be holding the bound thread's lock,
     * racing with the stop path on a different mutex -- same hazard as
     * binding an open stream. */
    for (uint32_t i = 0; i < list_size; i++) {
        struct af_stream_cfg_t *role = af_get_stream_role(bind_list[i].id, bind_list[i].stream);
        if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
            TRACE(0, "[%s] (id=%d,stream=%d) still open, reject unbind",
                  __func__, bind_list[i].id, bind_list[i].stream);
            return AF_RES_FAILD;
        }
    }

    for (uint32_t i = 0; i < list_size; i++) {
        struct af_self_thread_cfg_t *cfg =
            af_self_thread_find_bound(bind_list[i].id, bind_list[i].stream);
        if (cfg != NULL) {
            uint32_t bit = af_self_thread_bit(bind_list[i].id, bind_list[i].stream);
            af_self_thread_mask_clear(cfg, bit);
        }
    }

    return AF_RES_SUCCESS;
}
#endif /* AF_SELF_THREAD_SUPPORT */
