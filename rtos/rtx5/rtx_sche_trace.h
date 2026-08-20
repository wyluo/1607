#ifndef __RTX_SCHE_TRACE_H__
#define __RTX_SCHE_TRACE_H__

#ifdef  __cplusplus
extern "C"
{
#endif

void init_thread_history(void);

/* print thrad info */
void print_thread_history(void);

#ifdef  __cplusplus
}
#endif
#endif /* __RTX_SCHE_TRACE_H__ */
