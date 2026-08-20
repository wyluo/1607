#include "speech_memory.h"

void* rdsp_malloc(uint32_t Asize)
{
    return speech_malloc(Asize);
}

void rdsp_free(void* data)
{
    speech_free(data);
}
