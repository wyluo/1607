#include "cmsis.h"
#include "audio_recognizer.h"

/////////////////////// BES AI Lib Driver ///////////////////////
#include "hal_aud.h"
#if defined(USE_BES_AID)
#include "aqe_kws.h"
#include "speech_ssat.h"
/**< KWS Engine hooks                    */
void filter_iir_dc_block(short *inout, int in_len)
{
    static int z = 0;
    int tmp;

    for (int i = 0; i < in_len; i++) {
        z = (15 * z + inout[i]) >> 4;
        tmp = inout[i] - z;
        inout[i] = speech_ssat_int16(tmp);
    }
}

/* bes library */
AqeKwsState *recog_state = NULL;
int recognizer_lib_init(bool init, void (*callback)(int word, int score))
{
    if (init) {
        recog_state = aqe_kws_create(AUD_SAMPRATE_8000, 128, NULL);
    } else {
        aqe_kws_destroy(recog_state);
    }
    AUD_TRACE(1, "%s: init=%d, done", init);
    return 0;
}

int recognizer_lib_parse(uint8_t *buf, uint32_t len)
{
    short thres_tmp[1] = {77};
    int ret;
    short *frame = (short *)buf;

    //filter_iir_dc_block(frame, KWS_ENGINE_SAMPLES_PER_FRAME);
    ret = aqe_kws_process(recog_state, frame, 128, thres_tmp);
    return ret;
}

/////////////////////// Cyberon Lib Driver ///////////////////////
#elif defined(USE_CYB_LIB)
/* cyberon libaray */
#include "CSpotterSDKApi.h"

#if 1
extern unsigned char __g_cybase_start[];
extern unsigned char __g_cygroup_start[];
#define BASE_MODEL_DATA (__g_cybase_start)
#define COMMAND_MODEL_DATA  (__g_cygroup_start)

//extern unsigned char __g_cybase_start2[];
//extern unsigned char __g_cygroup_start2[];
//#define BASE_MODEL_DATA2 (__g_cybase_start2)
//#define COMMAND_MODEL_DATA2  (__g_cygroup_start2)
#else
//#define BASE_MODEL_DATA (g_lpdwCYBase)
//#define COMMAND_MODEL_DATA  (g_lpdwGroup_1)
#endif

HANDLE hCSpotter = NULL;

//CQueue cyberon_queue;
//unsigned char cyberon_queue_buff[8192] ;//__attribute__((aligned(4)));

#define CSPOTTER_BUFF_SIZE (1024*20)
static uint32_t cspotter_buffer[CSPOTTER_BUFF_SIZE/4];
static uint32_t cspotter_buff_used = 0;

static void cspotter_buff_clear(void)
{
    cspotter_buff_used = 0;
    memset(cspotter_buffer,0x0,CSPOTTER_BUFF_SIZE);
}

static uint8_t *cspotter_buff_alloc(uint32_t size)
{
    uint8_t *pmem = NULL;

    if (CSPOTTER_BUFF_SIZE < cspotter_buff_used) {
        TRACE(3,"%s, buff used up, sz:%d, used:%d", __func__,
            CSPOTTER_BUFF_SIZE, cspotter_buff_used);
        return pmem;
    }
    if (size > (CSPOTTER_BUFF_SIZE - cspotter_buff_used)) {
        TRACE(2,"%s, size too large %d", __func__, size);
        return pmem;
    }

    pmem = (uint8_t *)cspotter_buffer + cspotter_buff_used;
    cspotter_buff_used += size;

    TRACE(3,"alloc buff %d B at %x done, avail %d B",
        size, (uint32_t)pmem, (CSPOTTER_BUFF_SIZE - cspotter_buff_used));

    return pmem;
}

WEAK void cspotter_hacker_enable(void) {};
WEAK void cspotter_hacker_disable(void) {};

int recognizer_lib_init(bool init, void (*callback)(int word, int score))
{
#define TIMES (1000)
    int err;

    TRACE(2,"%s: init=%d", __func__, init);

    if (init) {
        int state_size, mem_size;
        uint8_t *state_buff, *mem_pool;

        cspotter_hacker_enable();

        cspotter_buff_clear();

        state_size = CSpotter_GetStateSize((BYTE*)COMMAND_MODEL_DATA);
        state_buff = cspotter_buff_alloc(state_size);
        if (!state_buff) {
            TRACE(0,"alloc state_buff failed");
            return -1;
        }
        TRACE(2,"CSpotter: state_buff=%8X, state_size=%d", state_buff, state_size);
        memset(state_buff, 0x0, state_size);

        mem_size = CSpotter_GetMemoryUsage_Sep((BYTE*)BASE_MODEL_DATA, (BYTE*)COMMAND_MODEL_DATA, TIMES);
        mem_pool = cspotter_buff_alloc(mem_size);
        if (!mem_pool) {
            TRACE(1,"alloc mem_pool failed, mem_size=%d", mem_size);
            return -2;
        }
        TRACE(2,"CSpotter: mem_poll=%8X, mem_size=%d", mem_pool, mem_size);

        hCSpotter = CSpotter_Init_Sep((BYTE*)BASE_MODEL_DATA, (BYTE*)COMMAND_MODEL_DATA,
                TIMES, mem_pool, mem_size, state_buff, state_size, &err);
        if (!hCSpotter || (err != CSPOTTER_SUCCESS)) {
            TRACE(1,"CSpotter Init fail! %d", err);
            return -3;
        }
        TRACE(2,"CSpotter: hCSpotter=%x, err=%d", hCSpotter, err);

        CSpotter_Reset(hCSpotter);

        cspotter_hacker_disable();
    } else {
        CSpotter_Release(hCSpotter);
        cspotter_buff_clear();
    }
    TRACE(1,"%s: done", __func__);
    return 0;
}

void recognizer_word_handler(int word, int score);

void recogn_dump_data(uint8_t *buf, uint32_t len)
{
    uint32_t i;

    AUD_TRACE(1," ");
    for(i = 0; i < len; i+=16) {
        AUD_TRACE(1, "%02X %02X %02X %02X %02X %02X %02X %02X  "
                     "%02X %02X %02X %02X %02X %02X %02X %02X",
            buf[i+0], buf[i+1], buf[i+2], buf[i+3],
            buf[i+4], buf[i+5], buf[i+6], buf[i+7],
            buf[i+8], buf[i+9], buf[i+10],buf[i+11],
            buf[i+12],buf[i+13],buf[i+14],buf[i+15]
            );
    }
}

uint32_t recogn_buf[0x100];

uint8_t *recogn_lib_data_1(uint8_t *buf, uint32_t len, uint32_t *new_len)
{
    uint8_t *pd = (uint8_t *)recogn_buf;
    uint32_t i,j=0;

    for(i = 0 ; i < len; i +=4) {
        pd[j++] = buf[i+2];
        pd[j++] = buf[i+3];
    }
    *new_len = j;
    return pd;
}

int recognizer_lib_parse(uint8_t *buf, uint32_t len)
{
    int ret;
    uint32_t lock;
    short *samp;
    uint32_t samp_len;
    static uint32_t errcnt = 0;

    //TRACE(1,"%s" ,__func__);
#if 0
    if (errcnt > 995) {
        AUD_TRACE(1, "buf=%x, len=%d", (uint32_t)buf, len);
        recogn_dump_data(buf, 16);
    }
#endif

    if (hCSpotter == NULL) {
        AUD_TRACE(1, "%s: hCSpotter is null", __func__);
        return -1;
    }

    // we assume sample size is 16 bits
#if 0
    samp = (short *)buf;
    samp_len = len / 2;
#else
    samp = (short *)recogn_lib_data_1(buf, len, &samp_len);
    samp_len = samp_len/2;
#if 0
    if (errcnt > 995) {
        AUD_TRACE(1, "samp=%x, samp_len=%d", (uint32_t)samp, samp_len);
        recogn_dump_data(buf, 16);
    }
#endif
#endif

    // trasfer data to recognizer
    lock = int_lock();
    ret = CSpotter_AddSample(hCSpotter, samp, samp_len);
    int_unlock(lock);

    // check result
    if (ret == CSPOTTER_SUCCESS) {
        int word, score;

        word  = CSpotter_GetResult(hCSpotter);
        score = CSpotter_GetResultScore(hCSpotter);

        CSpotter_Reset(hCSpotter);

        recognizer_word_handler(word, score);
    } else {
        errcnt++;
        if (errcnt > 1000) {
            errcnt = 0;
            AUD_TRACE(1, "### CSpotter ret=%d", ret);
        }
    }
    return 0;
}

#else
int recognizer_lib_init(bool init, void (*callback)(int word, int score))
{
    AUD_TRACE(1, "%s: empty", __func__);
    return 0;
}

int recognizer_lib_parse(uint8_t *buf, uint32_t len)
{
    return 0;
}
#endif

/////////////////////// Recognizer Driver ///////////////////////
typedef void (*words_cb_t)(int word, int score);

static words_cb_t words_cb;

void recognizer_word_handler(int word, int score)
{
    AUD_TRACE(1, "%s: word=%d, score=%d", __func__, word, score);

    if (words_cb) {
        words_cb(word, score);
    }
}

static int recognizer_init(bool init, void (*callback)(int word, int score))
{
    words_cb = callback;
    return recognizer_lib_init(init, callback);
}

static int recognizer_parse(uint8_t *buf, uint32_t len)
{
    return recognizer_lib_parse(buf, len);
}

static struct aud_voice_recognizer vad_recognizer = {
    .id = 0,
    .init  = recognizer_init,
    .parse = recognizer_parse,
};

struct aud_voice_recognizer *vad_get_recognizer(int id)
{
    return &vad_recognizer;
}
