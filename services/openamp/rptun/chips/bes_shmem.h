#ifndef __BES_SHMEM_H__
#define __BES_SHMEM_H__
#include "rptun/chips/rptun_chips.h"

#ifdef __cplusplus
extern "C" {
#endif

uint32_t bes_shmem_get_rptun_rsc_table_addr(enum rptun_chan_id id,
                        uint32_t rsc_addr, uint32_t rsc_sz);

#ifdef __cplusplus
}
#endif
#endif /* __BES_SHMEM_H__ */
