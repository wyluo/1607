#include "cmsis_os.h"
#include <metal/alloc.h>
#include <string.h>

void *kmm_malloc(size_t size)
{
    return metal_allocate_memory(size);
}

void *kmm_zalloc(size_t size)
{
    void *p;
    p = metal_allocate_memory(size);
    if (p) {
        memset(p, 0, size);
    }

    return p;
}

void kmm_free(void *p)
{
    metal_free_memory(p);
}

osMutexId_t nxrmutex_create(const osMutexAttr_t * attr)
{
    return osMutexNew(attr);
}

int nxrmutex_destroy(osMutexId_t rmutex)
{
    osStatus_t status = osMutexDelete(rmutex);
    if (status == osOK)
        return 0;
    else
        return -1;
}

int nxrmutex_lock(osMutexId_t rmutex)
{
    osStatus_t status = osMutexAcquire(rmutex, osWaitForever);
    if (status == osOK)
        return 0;
    else
        return -1;
}

int nxrmutex_unlock(osMutexId_t rmutex)
{
    osStatus_t status = osMutexRelease(rmutex);
    if (status == osOK)
        return 0;
    else
        return -1;
}
