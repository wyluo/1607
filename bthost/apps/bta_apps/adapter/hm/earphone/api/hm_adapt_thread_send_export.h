#ifndef __HM_ADAPT_THREAD_SEND_EXPORT_H__
#define __HM_ADAPT_THREAD_SEND_EXPORT_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int32_t hm_adapt_send_message(uint32_t   id,
                                     uint32_t   param0,
                                     uint32_t   param1,
                                     uint32_t   param2,
                                     uint32_t   param3);

#ifdef __cplusplus
}
#endif

#endif /* __HM_ADAPT_THREAD_SEND_H__ */
