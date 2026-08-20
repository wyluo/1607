#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#define SMF_ALGO_VERSION 20250619

typedef enum {
	SMF_ALGO_LOG_ERRER = 0xa,
	SMF_ALGO_LOG_INFO = 0xb,
	SMF_ALGO_LOG_TEST = 0xc,
}smf_algo_log_chl_e;

typedef enum {
	SMF_ALGO_SETUP_FLAGS_DOWNWARD = 1<<0,
	SMF_ALGO_SETUP_FLAGS_INPUT = 1<<1,
	SMF_ALGO_SETUP_FLAGS_INPUT_REFS = 1<<2,
	SMF_ALGO_SETUP_FLAGS_OUTPUT = 1<<3,
}smf_algo_setup_flags_e;

typedef struct smf_algo_buffer_t {
	void* addr;
	uint32_t size;
}smf_algo_buffer_t;

typedef struct smf_algo_pcm_t{
	uint32_t sample_rate;
	uint8_t sample_bits;
	uint8_t sample_width;
	uint8_t channels;
	bool interlaced;
	uint32_t frame_size;
}smf_algo_pcm_t;

typedef struct smf_algo_kips_t{
	uint32_t avg;
	uint32_t min;
	uint32_t max;
}smf_algo_kips_t;

struct smf_algo_open_t;
typedef void (*cb_smf_algo_log)(uint32_t chl, const char* fmt, va_list* ap);
typedef void (*cb_smf_algo_event)(uint32_t evtid, void* data, uint32_t size, void* pirv);
typedef bool (*cb_smf_algo_get_mem_size)(uint32_t* heap_size, uint32_t* temp_size);
typedef void* (*cb_smf_algo_open)(struct smf_algo_open_t* setup);
typedef bool (*cb_smf_algo_close)(void* handle);
typedef uint32_t(*cb_smf_algo_get_error)(void* handle);
typedef bool (*cb_smf_algo_process)(void* handle
	, void* input, uint32_t input_size
	, void* output, uint32_t output_size
	, void* ref, uint32_t ref_size
	, void* temp_buff, uint32_t temp_size
	);
typedef bool (*cb_smf_algo_set)(void* handle, smf_algo_buffer_t* para);
typedef bool (*cb_smf_algo_get)(void* handle, smf_algo_buffer_t* para);

//algorithm setup
typedef struct smf_algo_open_t {
	uint32_t flags;
	//
	smf_algo_buffer_t heap;
	smf_algo_buffer_t init;
	//input param
	smf_algo_pcm_t input;
	smf_algo_pcm_t output;
	smf_algo_pcm_t ref;
	//output param
	smf_algo_kips_t kips;
	//others
	uint32_t others[6];
}smf_algo_open_t;

//for dynamic _start()
typedef struct smf_algo_dl_t {
	void* priv;
	uint16_t size;
	uint16_t error;
	uint32_t version;
	//
	cb_smf_algo_log log;
	cb_smf_algo_event event;
	//
	cb_smf_algo_get_mem_size get_mem_size;
	cb_smf_algo_open open;
	cb_smf_algo_close close;
	cb_smf_algo_get_error get_error;
	cb_smf_algo_process process;
	cb_smf_algo_set set;
	cb_smf_algo_get get;
}smf_algo_dl_t;


#ifndef EXTERNC
#ifndef __cplusplus
#define EXTERNC
#else
#define EXTERNC extern "C"
#endif
#endif
EXTERNC void dbgPrintfc(unsigned chl, const char* fmt, ...);
EXTERNC void smf_algo_event(uint32_t evtid, void* data, uint32_t size, void* priv);

