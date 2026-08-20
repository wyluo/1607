#ifndef __RPTUN_OSIF_H__
#define __RPTUN_OSIF_H__

#ifdef  __cplusplus
extern "C" {
#endif

void *kmm_malloc(size_t size);

void *kmm_zalloc(size_t size);

void kmm_free(void *p);

osMutexId_t nxrmutex_create(const osMutexAttr_t * attr);

int nxrmutex_destroy(osMutexId_t rmutex);

int nxrmutex_lock(osMutexId_t rmutex);

int nxrmutex_unlock(osMutexId_t rmutex);

#ifdef  __cplusplus
}
#endif
#endif                          /* __RPTUN_OSIF_H__ */
