#ifndef _UTILS_LOG_H_
#define _UTILS_LOG_H_

#define COLOR_LOG
#define XLOG_DEFAULT_MODULE_NAME "LOG"

typedef enum {
    XLOG_LOG_LEVEL_DEBUG = 0,
    XLOG_LOG_LEVEL_INFO,
    XLOG_LOG_LEVEL_WARNING,
    XLOG_LOG_LEVEL_ERROR,
    XLOG_LOG_LEVEL_FATAL,
} XLOG_LOG_LEVEL;

typedef enum {
    XLOG_OUTPUT_TYPE_UART     = 0,
    XLOG_OUTPUT_TYPE_CALLBACK = 1,
} XLOG_OUTPUT_TYPE;

typedef int (*xlog_output_callback_t)(
    void* userdata, const char* module_name, XLOG_LOG_LEVEL loglevel, const char* log_buf, int log_len,
    const char* func, int line);

typedef struct xlog_attr_t {
    XLOG_OUTPUT_TYPE output_type;
    xlog_output_callback_t output_callback;
    void* output_callback_param;
    XLOG_LOG_LEVEL log_level;
    int is_enable;
} xlog_attr_t;


int xlog_init();
void xlog_release();

int xlog_get_attr(XLOG_OUTPUT_TYPE output_type, xlog_attr_t* attr);
int xlog_set_attr(XLOG_OUTPUT_TYPE output_type, xlog_attr_t* attr);
int xlog_set_output_callback(XLOG_OUTPUT_TYPE output_type,
    xlog_output_callback_t callback, void* callback_param);
int xlog_set_output_debug_level(XLOG_OUTPUT_TYPE output_type, XLOG_LOG_LEVEL log_level);
int xlog_set_output_enable(XLOG_OUTPUT_TYPE output_type, int is_enable);

void xlog_log(const char *module_name, XLOG_LOG_LEVEL loglevel, const char* function, int line, const char* format, ...);

#endif //_UTILS_LOG_H_