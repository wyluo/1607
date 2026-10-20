#include "net_memory.h"
#include "net_debug.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_trace.h"
#include "hal_timer.h"
#include <string.h>

#define NTS_USING_HEAP
#define NTS_USING_SMALL_MEM
#define nts_size_t size_t
#define nts_uint8_t uint8_t
#define nts_uint16_t uint16_t
#define nts_uint32_t uint32_t

//#define HEAP_MF_DEBUG // malloc/free debug

#define HEAP_DBG_HDR_SIZE    0
#define HEAP_DBG_HDR_MAGIC  0x99
#define HEAP_DBG_TAIL_SIZE    0
#define HEAP_DBG_TAIL_MAGIC  0x55

#ifdef HEAP_MF_DEBUG
#define HEAP_MF_MAX_TASK_NAME_LEN 16

typedef struct {
    uint8_t hdr_magic[HEAP_DBG_HDR_SIZE];
    uint32_t tsk_id:12;
    uint32_t size:20;
    unsigned char ptr[0];
} mf_info;

typedef struct {
    unsigned int tsk_id;
    char name[HEAP_MF_MAX_TASK_NAME_LEN];
    unsigned int ttl_m_size;
    unsigned int ttl_f_size;
    unsigned int last_tick;
} mf_dump_info;

typedef struct {
    uint32_t tm;
    void *addr;
    uint32_t size;
} leak_info;

#define MAX_TSK_MF_INFO_SIZE 128
#define MAX_TSK_MF_LEAK_SIZE 1024
static mf_dump_info tsk_mf_info[MAX_TSK_MF_INFO_SIZE];
static leak_info _shoot_tsk[MAX_TSK_MF_LEAK_SIZE];
static char _shoot_tsk_name[16] = "";
static int _shoot_tsk_id = 0;
static int _shoot_tsk_leak_curidx = 0;
static int _shoot_tsk_leak_size = 0;
#endif

#define NTS_NULL NULL
//#define NTS_ASSERT(cond)       { if (!(cond)) { hal_trace_printf("%s line: %d\n", __func__, __LINE__); } }
#define NTS_ASSERT(cond)       {ASSERT(cond, "NTS_ASSERT")}

#ifndef NTS_USING_MEMHEAP_AS_HEAP

/* #define NTS_MEM_DEBUG */
#define NTS_MEM_STATS

#if defined (NTS_USING_HEAP) && defined (NTS_USING_SMALL_MEM)

#define HEAP_MAGIC 0x1ea0
struct heap_mem {
    /* magic and used flag */
    uint16_t magic;
    uint16_t used;

    size_t next, prev;
};

/** pointer to the heap: for alignment, heap_ptr is now a pointer instead of an array */
static uint8_t *heap_ptr;

/** the last entry, always unused! */
static struct heap_mem *heap_end;

/* NTS_ALIGN_SIZE*/
#define NTS_ALIGN_SIZE			        4
#define MIN_SIZE 12
#define NTS_ALIGN(size, align)           (((size) + (align) - 1) & ~((align) - 1))
#define NTS_ALIGN_DOWN(size, align)      ((size) & ~((align) - 1))
#define MIN_SIZE_ALIGNED     NTS_ALIGN(MIN_SIZE, NTS_ALIGN_SIZE)
#define SIZEOF_STRUCT_MEM    NTS_ALIGN(sizeof(struct heap_mem), NTS_ALIGN_SIZE)

static struct heap_mem *lfree;   /* pointer to the lowest free block */

#ifdef RTOS
osSemaphoreDef(heap_sem);
osSemaphoreId heap_sem;
#endif
static nts_size_t mem_size_aligned;

static void _nts_free(void *rmem);

#ifdef NTS_MEM_STATS
static nts_size_t used_mem, max_mem;
#endif
//#define HEAP_SIZE (1000*1024)

uint32_t get_used_mem(void)
{
    return (used_mem);
    //return max_mem;
}
uint32_t get_used_max_heap(void)
{
    //return (used_mem);
    return max_mem;
}

uint32_t nts_get_free_heap_size(void)
{
    return (mem_size_aligned - used_mem);
}

static void plug_holes(struct heap_mem *mem)
{
    struct heap_mem *nmem;
    struct heap_mem *pmem;

    NTS_ASSERT((nts_uint8_t *)mem >= heap_ptr);
    NTS_ASSERT((nts_uint8_t *)mem < (nts_uint8_t *)heap_end);
    NTS_ASSERT(mem->used == 0);

    /* plug hole forward */
    nmem = (struct heap_mem *)&heap_ptr[mem->next];
    if (mem != nmem &&
        nmem->used == 0 &&
        (nts_uint8_t *)nmem != (nts_uint8_t *)heap_end) {
        /* if mem->next is unused and not end of heap_ptr,
         * combine mem and mem->next
         */
        if (lfree == nmem) {
            lfree = mem;
        }
        mem->next = nmem->next;
        ((struct heap_mem *)&heap_ptr[nmem->next])->prev = (nts_uint8_t *)mem - heap_ptr;
    }

    /* plug hole backward */
    pmem = (struct heap_mem *)&heap_ptr[mem->prev];
    if (pmem != mem && pmem->used == 0) {
        /* if mem->prev is unused, combine mem and mem->prev */
        if (lfree == mem) {
            lfree = pmem;
        }
        pmem->next = mem->next;
        ((struct heap_mem *)&heap_ptr[mem->next])->prev = (nts_uint8_t *)pmem - heap_ptr;
    }
}

/**
 * @ingroup SystemInit
 *
 * This function will initialize system heap memory.
 *
 * @param begin_addr the beginning address of system heap memory.
 * @param end_addr the end address of system heap memory.
 */
void nts_system_heap_init(void *begin_addr, void *end_addr)
{
    struct heap_mem *mem;
    nts_uint32_t begin_align = NTS_ALIGN((nts_uint32_t)begin_addr, NTS_ALIGN_SIZE);
    nts_uint32_t end_align = NTS_ALIGN_DOWN((nts_uint32_t)end_addr, NTS_ALIGN_SIZE);


    /* alignment addr */
    if ((end_align > (2 * SIZEOF_STRUCT_MEM)) &&
        ((end_align - 2 * SIZEOF_STRUCT_MEM) >= begin_align)) {
        /* calculate the aligned memory size */
        mem_size_aligned = end_align - begin_align - 2 * SIZEOF_STRUCT_MEM;
    } else {
        printk(KERN_DEBUG, "mem init, error begin address 0x%x, and end address 0x%x\n",
               (nts_uint32_t)begin_addr, (nts_uint32_t)end_addr);

        return;
    }

    /* point to begin address of heap */
    heap_ptr = (nts_uint8_t *)begin_align;

    printk(KERN_DEBUG, "mem init, heap begin address 0x%x, size %d\n",
           (nts_uint32_t)heap_ptr, mem_size_aligned);

    /* initialize the start of the heap */
    mem        = (struct heap_mem *)heap_ptr;
    mem->magic = HEAP_MAGIC;
    mem->next  = mem_size_aligned + SIZEOF_STRUCT_MEM;
    mem->prev  = 0;
    mem->used  = 0;

    /* initialize the end of the heap */
    heap_end        = (struct heap_mem *)&heap_ptr[mem->next];
    heap_end->magic = HEAP_MAGIC;
    heap_end->used  = 1;
    heap_end->next  = mem_size_aligned + SIZEOF_STRUCT_MEM;
    heap_end->prev  = mem_size_aligned + SIZEOF_STRUCT_MEM;
#ifdef RTOS
    heap_sem = osSemaphoreCreate(osSemaphore(heap_sem), 1);
#endif
    /* initialize the lowest-free pointer to the start of the heap */
    lfree = (struct heap_mem *)heap_ptr;

#ifdef HEAP_MF_DEBUG
    for (int i = 0; i < MAX_TSK_MF_INFO_SIZE; i++) {
        tsk_mf_info[i].tsk_id = -1;
        strcpy(tsk_mf_info[i].name, "");
        tsk_mf_info[i].ttl_m_size = 0;
        tsk_mf_info[i].ttl_f_size = 0;
        tsk_mf_info[i].last_tick = 0;
    }
    memset(_shoot_tsk, 0, sizeof(leak_info)*MAX_TSK_MF_LEAK_SIZE);
#endif
    used_mem = 0;
}

#ifdef HEAP_MF_DEBUG
static int _nts_heap_mf_find(int id)
{
    int idx = -1;

    for (int i = 0; i < MAX_TSK_MF_INFO_SIZE; i++) {
        if (tsk_mf_info[i].tsk_id == id) {
            idx = i;
            break;
        }
    }

    return idx;
}

static int _nts_heap_mf_add(int id)
{
    int idx = -1;
    int now = TICKS_TO_MS(hal_sys_timer_get());

    for (int i = 0; i < MAX_TSK_MF_INFO_SIZE; i++) {
        // deleted app threads of no-memory-leak in last 60s
        if (tsk_mf_info[i].tsk_id > 10) {
            if ((tsk_mf_info[i].ttl_f_size == tsk_mf_info[i].ttl_m_size)
                && (now - tsk_mf_info[i].last_tick >= 60000)) {
                //LOG_NET("%s remove tsk %d %s", __FUNCTION__, tsk_mf_info[i].tsk_id, tsk_mf_info[i].name);
                tsk_mf_info[i].tsk_id = -1;
                strcpy(tsk_mf_info[i].name, "");
                tsk_mf_info[i].ttl_m_size = 0;
                tsk_mf_info[i].ttl_f_size = 0;
                tsk_mf_info[i].last_tick = 0;
            }
        }
        if ((idx == -1) && (tsk_mf_info[i].tsk_id == -1)) {
            idx = i;
        }
    }
    if (idx != -1) {
        tsk_mf_info[idx].tsk_id = id;
    }

    return idx;
}

static void _nts_heap_mf_leak_add(void *rmem, uint32_t size)
{
    if (_shoot_tsk_leak_curidx >= MAX_TSK_MF_LEAK_SIZE) {
        LOG_NET("%s, repack heap leak array, curidx=%d", __FUNCTION__, _shoot_tsk_leak_curidx);
        int empty_idx = -1;
        for (int i = 0; i < _shoot_tsk_leak_curidx; i++) {
            // find first empty_idx
            if (empty_idx == -1) {
                if (_shoot_tsk[i].tm == 0) {
                    empty_idx = i;
                }
                continue;
            }

            if (_shoot_tsk[i].tm > 0) {
                // move i->empty
                _shoot_tsk[empty_idx].tm = _shoot_tsk[i].tm;
                _shoot_tsk[empty_idx].addr = _shoot_tsk[i].addr;
                _shoot_tsk[empty_idx].size = _shoot_tsk[i].size;
                // clear i
                _shoot_tsk[i].tm = 0;
                // find next empty_idx from (empty_idx, i]
                for (int j = empty_idx + 1; j <= i; j++) {
                    if (_shoot_tsk[j].tm == 0) {
                        empty_idx = j;
                        break;
                    }
                }
            }
        }
        if (empty_idx != -1) {
            _shoot_tsk_leak_curidx = empty_idx;
            LOG_NET("%s, repack heap leak array done, curidx=%d", __FUNCTION__, _shoot_tsk_leak_curidx);
            return;
        } else {
            LOG_NET("%s, !!!!!!!!!!heap leak array FULL!!!!!!!!!", __FUNCTION__);
        }
    }

    if (_shoot_tsk_leak_curidx < MAX_TSK_MF_LEAK_SIZE) {
        _shoot_tsk[_shoot_tsk_leak_curidx].tm = TICKS_TO_MS(hal_sys_timer_get());
        _shoot_tsk[_shoot_tsk_leak_curidx].addr = rmem;
        _shoot_tsk[_shoot_tsk_leak_curidx].size = size;
        _shoot_tsk_leak_size += size;
        _shoot_tsk_leak_curidx++;
    } else {
        LOG_NET("%s, !!!!!!!!!!heap leak array FULL!!!!!!!!!", __FUNCTION__);
    }
}

static void _nts_heap_mf_leak_del(void *rmem, uint32_t size)
{
    for (int i = 0; i < _shoot_tsk_leak_curidx; i++) {
        if ((_shoot_tsk[i].tm > 0) && (_shoot_tsk[i].addr == rmem) && (_shoot_tsk[i].size == size)) {
            _shoot_tsk[i].tm = 0;
            //_shoot_tsk[i].addr = 0;
            //_shoot_tsk[i].size = 0;
            _shoot_tsk_leak_size -= size;
            break;
        }
    }
}

static void _nts_heap_mf_alloc(mf_info *pmem, int id, nts_size_t size, char type)
{
    int idx = _nts_heap_mf_find(id);
    if (idx < 0) {
        idx = _nts_heap_mf_add(id);
    }

    if (idx >= 0 ) {
        if (strlen(tsk_mf_info[idx].name) == 0) {
            if (osThreadGetId() == NULL) {
                strcpy(tsk_mf_info[idx].name, "<Interrupt>");
            } else {
                char *name = (char *)osThreadGetName(osThreadGetId());
                if ((name != NULL) && (strlen(name) > 0)) {
                    if (strlen(name) < HEAP_MF_MAX_TASK_NAME_LEN)
                        strcpy(tsk_mf_info[idx].name, name);
                    else
                        strncpy(tsk_mf_info[idx].name, name, HEAP_MF_MAX_TASK_NAME_LEN - 1);
                } else if (osGetThreadIntId() == 1) {
                    strcpy(tsk_mf_info[idx].name, "<main>");
                } else {
                    strcpy(tsk_mf_info[idx].name, "<unknown>");
                }
            }
            //LOG_NET("%s, new MF thread %s, id=0x%x, idx=%d", __FUNCTION__,
            //    tsk_mf_info[idx].name, osThreadGetId(), osGetThreadIntId());

            if ((_shoot_tsk_id == 0) && (strlen(_shoot_tsk_name) > 0)
                && (strcmp(tsk_mf_info[idx].name, _shoot_tsk_name) == 0)) {
                _shoot_tsk_id = id;
                memset(_shoot_tsk, 0, sizeof(leak_info)*MAX_TSK_MF_LEAK_SIZE);
                LOG_NET("%calloc, hit _shoot_tsk_name=%s, _shoot_tsk_id=%d", type, _shoot_tsk_name, _shoot_tsk_id);
            }
        }
        tsk_mf_info[idx].ttl_m_size += size;
        tsk_mf_info[idx].last_tick = TICKS_TO_MS(hal_sys_timer_get());
        if ((_shoot_tsk_id > 0) && (id == _shoot_tsk_id)) {
            LOG_NET("%calloc [%s][%p] size=%d", type, _shoot_tsk_name, pmem->ptr, size);
            _nts_heap_mf_leak_add(pmem->ptr, size);
        }
    } else {
        LOG_NET("%calloc, size=%d, tsk_id=%d, MAX_TSK_MF_INFO_SIZE %d FULL!!!", type, size, id, MAX_TSK_MF_INFO_SIZE);
    }
    //LOG_NET("nts_malloc 0x%x, tsk %d, size 0x%x", ret->ptr, ret->tsk_id, ret->size);
}

static void _nts_heap_mf_free(mf_info *pmem, int id)
{
    int idx = _nts_heap_mf_find(pmem->tsk_id);
    if (idx >= 0 ) {
        //LOG_NET("nts_free 0x%x, tsk %d, size 0x%x", rmem, id, ret->size);
        if (_shoot_tsk_id > 0) {
            if (pmem->tsk_id == _shoot_tsk_id) {
                LOG_NET("%s [%s][%p] size=%d", __FUNCTION__, _shoot_tsk_name, pmem->ptr, pmem->size);
                _nts_heap_mf_leak_del(pmem->ptr, pmem->size);
            } else if (osGetThreadIntId() == _shoot_tsk_id) {
                //LOG_NET("!!!%s [tsk %d][0x%X] size=%d", __FUNCTION__, pmem->tsk_id, pmem->ptr, pmem->size);
            }
        }
        tsk_mf_info[idx].ttl_f_size += pmem->size;
        tsk_mf_info[idx].last_tick = TICKS_TO_MS(hal_sys_timer_get());
    }
}
#endif

/**
 * @addtogroup MM
 */

/*@{*/

/**
 * Allocate a block of memory with a minimum of 'size' bytes.
 *
 * @param size is the minimum size of the requested block in bytes.
 *
 * @return pointer to allocated memory or NULL if no free memory was found.
 */
static void *_nts_malloc(nts_size_t size)
{
    nts_size_t ptr, ptr2;
    struct heap_mem *mem, *mem2;

    if (size == 0)
        return NTS_NULL;
#if 0
    if (size != NTS_ALIGN(size, NTS_ALIGN_SIZE))
        printk(KERN_DEBUG, "malloc size %d, but align to %d\n",
               size, NTS_ALIGN(size, NTS_ALIGN_SIZE));
    else
        printk(KERN_DEBUG, "malloc size %d\n", size);
#endif
    /* alignment size */
    size = NTS_ALIGN(size, NTS_ALIGN_SIZE);

    if (size > mem_size_aligned) {
        printk(KERN_ERR, "no memory\n");

        return NTS_NULL;
    }

    /* every data block must be at least MIN_SIZE_ALIGNED long */
    if (size < MIN_SIZE_ALIGNED)
        size = MIN_SIZE_ALIGNED;

#ifdef RTOS
    /* take memory semaphore */
    if (in_isr() == 0U)
        osSemaphoreWait(heap_sem, osWaitForever);
#endif
    for (ptr = (nts_uint8_t *)lfree - heap_ptr;
         ptr < mem_size_aligned - size;
         ptr = ((struct heap_mem *)&heap_ptr[ptr])->next) {
        mem = (struct heap_mem *)&heap_ptr[ptr];

        if ((!mem->used) && (mem->next - (ptr + SIZEOF_STRUCT_MEM)) >= size) {
            /* mem is not used and at least perfect fit is possible:
             * mem->next - (ptr + SIZEOF_STRUCT_MEM) gives us the 'user data size' of mem */

            if (mem->next - (ptr + SIZEOF_STRUCT_MEM) >=
                (size + SIZEOF_STRUCT_MEM + MIN_SIZE_ALIGNED)) {
                /* (in addition to the above, we test if another struct heap_mem (SIZEOF_STRUCT_MEM) containing
                 * at least MIN_SIZE_ALIGNED of data also fits in the 'user data space' of 'mem')
                 * -> split large block, create empty remainder,
                 * remainder must be large enough to contain MIN_SIZE_ALIGNED data: if
                 * mem->next - (ptr + (2*SIZEOF_STRUCT_MEM)) == size,
                 * struct heap_mem would fit in but no data between mem2 and mem2->next
                 * @todo we could leave out MIN_SIZE_ALIGNED. We would create an empty
                 *       region that couldn't hold data, but when mem->next gets freed,
                 *       the 2 regions would be combined, resulting in more free memory
                 */
                ptr2 = ptr + SIZEOF_STRUCT_MEM + size;

                /* create mem2 struct */
                mem2       = (struct heap_mem *)&heap_ptr[ptr2];
                mem2->used = 0;
                mem2->next = mem->next;
                mem2->prev = ptr;

                /* and insert it between mem and mem->next */
                mem->next = ptr2;
                mem->used = 1;

                if (mem2->next != mem_size_aligned + SIZEOF_STRUCT_MEM) {
                    ((struct heap_mem *)&heap_ptr[mem2->next])->prev = ptr2;
                }
#ifdef NTS_MEM_STATS
                used_mem += (size + SIZEOF_STRUCT_MEM);
                if (max_mem < used_mem)
                    max_mem = used_mem;
#endif
            } else {
                /* (a mem2 struct does no fit into the user data space of mem and mem->next will always
                 * be used at this point: if not we have 2 unused structs in a row, plug_holes should have
                 * take care of this).
                 * -> near fit or excact fit: do not split, no mem2 creation
                 * also can't move mem->next directly behind mem, since mem->next
                 * will always be used at this point!
                 */
                mem->used = 1;
#ifdef NTS_MEM_STATS
                used_mem += mem->next - ((nts_uint8_t *)mem - heap_ptr);
                if (max_mem < used_mem)
                    max_mem = used_mem;
#endif
            }
            /* set memory block magic */
            mem->magic = HEAP_MAGIC;

            if (mem == lfree) {
                /* Find next free block after mem and update lowest free pointer */
                while (lfree->used && lfree != heap_end)
                    lfree = (struct heap_mem *)&heap_ptr[lfree->next];

                NTS_ASSERT(((lfree == heap_end) || (!lfree->used)));
            }
#ifdef RTOS
            if (in_isr() == 0U)
                osSemaphoreRelease(heap_sem);
#endif
            NTS_ASSERT((nts_uint32_t)mem + SIZEOF_STRUCT_MEM + size <= (nts_uint32_t)heap_end);
            NTS_ASSERT((nts_uint32_t)((nts_uint8_t *)mem + SIZEOF_STRUCT_MEM) % NTS_ALIGN_SIZE == 0);
            NTS_ASSERT((((nts_uint32_t)mem) & (NTS_ALIGN_SIZE - 1)) == 0);
#if 0
            printk(KERN_DEBUG, "allocate memory at 0x%x, size: %d\n",
                   (nts_uint32_t)((nts_uint8_t *)mem + SIZEOF_STRUCT_MEM),
                   (nts_uint32_t)(mem->next - ((nts_uint8_t *)mem - heap_ptr)));
            printk(KERN_DEBUG, "nts_malloc mem:0x%x magic:0x%x next:0x%x prv:0x%x used:%d\n", mem, mem->magic, mem->next, mem->prev, used_mem);
#endif
            /* return the memory data except mem struct */
            return (nts_uint8_t *)mem + SIZEOF_STRUCT_MEM;
        }
    }
#ifdef RTOS
    if (in_isr() == 0U)
        osSemaphoreRelease(heap_sem);
#endif
    return NTS_NULL;
}
//RTM_EXPORT(nts_malloc);

void *nts_malloc(nts_size_t size)
{
#if defined(HEAP_MF_DEBUG) && defined(RTOS)
    mf_info *ret = NULL;

    ret = _nts_malloc(size + sizeof(mf_info) + HEAP_DBG_TAIL_SIZE);
    if (ret) {
        int id = osGetThreadIntId();
#if HEAP_DBG_HDR_SIZE
        memset(ret->hdr_magic, HEAP_DBG_HDR_MAGIC, HEAP_DBG_HDR_SIZE);
#endif
        ret->tsk_id = id;
        ret->size = size;
        _nts_heap_mf_alloc(ret, id, size, 'm');
#if HEAP_DBG_TAIL_SIZE
        memset(&ret->ptr[size], HEAP_DBG_TAIL_MAGIC, HEAP_DBG_TAIL_SIZE);
#endif
        return ret->ptr;
    }
    return NULL;
#else
    return _nts_malloc(size);
#endif
}

/**
 * This function will change the previously allocated memory block.
 *
 * @param rmem pointer to memory allocated by nts_malloc
 * @param newsize the required new size
 *
 * @return the changed memory block address
 */
static void *_nts_realloc(void *rmem, nts_size_t newsize)
{
    nts_size_t size;
    nts_size_t ptr, ptr2;
    struct heap_mem *mem, *mem2;
    void *nmem;

    /* alignment size */
    newsize = NTS_ALIGN(newsize, NTS_ALIGN_SIZE);
    if (newsize > mem_size_aligned) {
        printk(KERN_ERR, "realloc: out of memory\n");

        return NTS_NULL;
    }

    /* free mem if new size is zero */
    if (newsize == 0) {
        _nts_free(rmem);
        return NTS_NULL;
    }

    /* allocate a new memory block */
    if (rmem == NTS_NULL)
        return _nts_malloc(newsize);

#ifdef RTOS
    if (in_isr() == 0U)
        osSemaphoreWait(heap_sem, osWaitForever);
#endif

    if ((nts_uint8_t *)rmem < (nts_uint8_t *)heap_ptr ||
        (nts_uint8_t *)rmem >= (nts_uint8_t *)heap_end) {
#ifdef RTOS
        /* illegal memory */
        if (in_isr() == 0U)
            osSemaphoreRelease(heap_sem);
#endif
        return NTS_NULL;
    }

    mem = (struct heap_mem *)((nts_uint8_t *)rmem - SIZEOF_STRUCT_MEM);

    ptr = (nts_uint8_t *)mem - heap_ptr;
    size = mem->next - ptr - SIZEOF_STRUCT_MEM;
    if (size == newsize) {
#ifdef RTOS
        /* the size is the same as */
        if (in_isr() == 0U)
            osSemaphoreRelease(heap_sem);
#endif
        return rmem;
    }

    if (newsize + SIZEOF_STRUCT_MEM + MIN_SIZE < size) {
        /* split memory block */
#ifdef NTS_MEM_STATS
        used_mem -= (size - newsize);
#endif

        ptr2 = ptr + SIZEOF_STRUCT_MEM + newsize;
        mem2 = (struct heap_mem *)&heap_ptr[ptr2];
        mem2->magic = HEAP_MAGIC;
        mem2->used = 0;
        mem2->next = mem->next;
        mem2->prev = ptr;
        mem->next = ptr2;
        if (mem2->next != mem_size_aligned + SIZEOF_STRUCT_MEM) {
            ((struct heap_mem *)&heap_ptr[mem2->next])->prev = ptr2;
        }

        plug_holes(mem2);
#ifdef RTOS
        if (in_isr() == 0U)
            osSemaphoreRelease(heap_sem);
#endif
        return rmem;
    }
#ifdef RTOS
    if (in_isr() == 0U)
        osSemaphoreRelease(heap_sem);
#endif
    /* expand memory */
    nmem = _nts_malloc(newsize);
    if (nmem != NTS_NULL) { /* check memory */
        memcpy(nmem, rmem, size < newsize ? size : newsize);
        _nts_free(rmem);
    }

    return nmem;
}

void *nts_realloc(void *rmem, nts_size_t newsize)
{
#if defined(HEAP_MF_DEBUG) && defined(RTOS)
    if (rmem == NTS_NULL)
        return nts_malloc(newsize);

    mf_info *ret = (mf_info *)((size_t)rmem - offsetof(mf_info, ptr));
    int id = osGetThreadIntId();
    _nts_heap_mf_free(ret, id);

    ret = _nts_realloc(ret, newsize + sizeof(mf_info) + HEAP_DBG_TAIL_SIZE);
    if (ret) {
#if HEAP_DBG_HDR_SIZE
        memset(ret->hdr_magic, HEAP_DBG_HDR_MAGIC, HEAP_DBG_HDR_SIZE);
#endif
        ret->tsk_id = id;
        ret->size = newsize;
        _nts_heap_mf_alloc(ret, id, newsize, 'r');
#if HEAP_DBG_TAIL_SIZE
        memset(&ret->ptr[newsize], HEAP_DBG_TAIL_MAGIC, HEAP_DBG_TAIL_SIZE);
#endif
        return ret->ptr;
    }
    return NULL;
#else
    return _nts_realloc(rmem, newsize);
#endif
}


/**
 * This function will contiguously allocate enough space for count objects
 * that are size bytes of memory each and returns a pointer to the allocated
 * memory.
 *
 * The allocated memory is filled with bytes of value zero.
 *
 * @param count number of objects to allocate
 * @param size size of the objects to allocate
 *
 * @return pointer to allocated memory / NULL pointer if there is an error
 */
#ifndef HEAP_MF_DEBUG
static void *_nts_calloc(nts_size_t count, nts_size_t size)
{
    void *p;

    /* allocate 'count' objects of size 'size' */
    p = _nts_malloc(count * size);

    /* zero the memory */
    if (p)
        memset(p, 0, count * size);

    return p;
}
#endif

void *nts_calloc(nts_size_t count, nts_size_t size)
{
#if defined(HEAP_MF_DEBUG) && defined(RTOS)
    mf_info *ret = NULL;

    ret = _nts_malloc(count * size + sizeof(mf_info) + HEAP_DBG_TAIL_SIZE);
    if (ret) {
        int id = osGetThreadIntId();
#if HEAP_DBG_HDR_SIZE
        memset(ret->hdr_magic, HEAP_DBG_HDR_MAGIC, HEAP_DBG_HDR_SIZE);
#endif
        ret->tsk_id = id;
        ret->size = count * size;
        _nts_heap_mf_alloc(ret, id, count * size, 'c');
        /* zero the memory */
        memset(ret->ptr, 0, count * size);
#if HEAP_DBG_TAIL_SIZE
        memset(&ret->ptr[count * size], HEAP_DBG_TAIL_MAGIC, HEAP_DBG_TAIL_SIZE);
#endif
        //LOG_NET("%s 0x%x, tsk %d, size 0x%x", __FUNCTION__, ret->ptr, ret->tsk_id, ret->size);
        return ret->ptr;
    }
    return NULL;
#else
    return _nts_calloc(count, size);
#endif
}


/**
 * This function will release the previously allocated memory block by
 * nts_malloc. The released memory block is taken back to system heap.
 *
 * @param rmem the address of memory which will be released
 */
static void _nts_free(void *rmem)
{
    struct heap_mem *mem;

#ifndef HEAP_MF_DEBUG
    if (rmem == NTS_NULL)
        return;
#endif

    NTS_ASSERT((((nts_uint32_t)rmem) & (NTS_ALIGN_SIZE - 1)) == 0);
    NTS_ASSERT((nts_uint8_t *)rmem >= (nts_uint8_t *)heap_ptr &&
               (nts_uint8_t *)rmem < (nts_uint8_t *)heap_end);


    if ((nts_uint8_t *)rmem < (nts_uint8_t *)heap_ptr ||
        (nts_uint8_t *)rmem >= (nts_uint8_t *)heap_end) {
        printk(KERN_ERR, "illegal memory, rmem:0x%x, 0x%x 0x%x\n", (int)rmem, (int)heap_ptr, (int)heap_end);
        printk(KERN_ERR, "returnaddr:%p.\n", __builtin_return_address(0));
        return;
    }

    /* Get the corresponding struct heap_mem ... */
    mem = (struct heap_mem *)((nts_uint8_t *)rmem - SIZEOF_STRUCT_MEM);
#if 0
    printk(KERN_DEBUG, "release memory 0x%x, size: %d used_mem: %d\n",
           (nts_uint32_t)rmem,
           (nts_uint32_t)(mem->next - ((nts_uint8_t *)mem - heap_ptr)),
           used_mem - (mem->next - ((nts_uint8_t *)mem - heap_ptr)));
#endif

#ifdef RTOS
    /* protect the heap from concurrent access */
    if (in_isr() == 0U)
        osSemaphoreWait(heap_sem, osWaitForever);
#endif
    /* ... which has to be in a used state ... */
    NTS_ASSERT(mem->used);
    NTS_ASSERT(mem->magic == HEAP_MAGIC);
    /* ... and is now unused. */
    mem->used  = 0;
    mem->magic = 0;

    if (mem < lfree) {
        /* the newly freed struct is now the lowest */
        lfree = mem;
    }

#ifdef NTS_MEM_STATS
    used_mem -= (mem->next - ((nts_uint8_t *)mem - heap_ptr));
#endif

    /* finally, see if prev or next are free also */
    plug_holes(mem);
#ifdef RTOS
    if (in_isr() == 0U)
        osSemaphoreRelease(heap_sem);
#endif
}
//RTM_EXPORT(nts_free);

void nts_free(void *rmem)
{
#ifdef HEAP_MF_DEBUG
    if (rmem == NTS_NULL)
        return;

    mf_info *ret = (mf_info *)((size_t)rmem - offsetof(mf_info, ptr));
    if (HEAP_DBG_HDR_SIZE) {
        uint32_t i;
        for (i = 0; i < HEAP_DBG_HDR_SIZE; i++) {
            if (ret->hdr_magic[i] != HEAP_DBG_HDR_MAGIC) {
                LOG_NET("mem 0x%08X hdr dirty", (int)rmem);
                hal_trace_dump("%02x ", 1, HEAP_DBG_HDR_SIZE, ret->hdr_magic);
                break;
            }
        }
    }

    if (HEAP_DBG_TAIL_SIZE) {
        uint32_t i;
        for (i = 0; i < HEAP_DBG_TAIL_SIZE; i++) {
            if (ret->ptr[ret->size + i] != HEAP_DBG_TAIL_MAGIC) {
                LOG_NET("mem 0x%08X tail dirty", (int)rmem);
                hal_trace_dump("%02x ", 1, HEAP_DBG_TAIL_SIZE, &ret->ptr[ret->size]);
                break;
            }
        }
    }
    _nts_heap_mf_free(ret, osGetThreadIntId());

    _nts_free(ret);
#else
    _nts_free(rmem);
#endif
}

uint32_t nts_size(const void *rmem)
{
    nts_size_t size;
    nts_size_t ptr;
    struct heap_mem *mem;

    if (rmem == NULL)
        return 0;

    mem = (struct heap_mem *)((nts_uint8_t *)rmem - SIZEOF_STRUCT_MEM);
    ptr = (nts_uint8_t *)mem - heap_ptr;
    size = mem->next - ptr - SIZEOF_STRUCT_MEM;

    return size;
}

#ifndef OS_WRAP_MALLOC
void *__wrap_malloc(size_t size)
{
    return nts_malloc(size);
}

void *__wrap__malloc_r(void *reent, size_t nbytes)
{
    return nts_malloc(nbytes);
}

void __wrap__free_r(struct _reent *reent, void *aptr)
{
    if (aptr == NULL) {
        return;
    }
    nts_free(aptr);
}

void *__wrap__realloc_r(void *reent,
                        void *aptr, size_t nbytes)
{
    return nts_realloc(aptr, nbytes);
}

void *__wrap_calloc(size_t count, size_t size)
{
    return nts_calloc(count, size);
}

void *__wrap__calloc_r(struct _reent *reent, size_t nitems, size_t size)
{
    void *ptr = NULL;

    if (nitems == 0 || size == 0) {
        return NULL;
    }

    ptr = nts_calloc(nitems, size);
    if (ptr != NULL) {
        (void)memset(ptr, 0, nitems * size);
    }
    return ptr;
}

void *__wrap_realloc(void *rmem, size_t newsize)
{
    return nts_realloc(rmem, newsize);
}
void __wrap_free(void *rmem)
{
    nts_free(rmem);
    return;
}
#endif

void *nts_zalloc(size_t size)
{
    unsigned char *data = NULL;
    data = nts_malloc(size);
    if (data) {
        memset(data, 0, size);
        return data;
    }
    return NULL;
}

#ifdef NTS_MEM_STATS
void nts_memory_info(nts_uint32_t *total,
                     nts_uint32_t *used,
                     nts_uint32_t *max_used)
{
    if (total != NTS_NULL)
        *total = mem_size_aligned;
    if (used  != NTS_NULL)
        *used = used_mem;
    if (max_used != NTS_NULL)
        *max_used = max_mem;
}

#endif

void nts_set_shoottsk(const char *name)
{
#ifdef HEAP_MF_DEBUG
    LOG_NET("%s %s", __FUNCTION__, name);
    strcpy(_shoot_tsk_name, name);
    _shoot_tsk_id = 0;
    _shoot_tsk_leak_size = 0;
    memset(_shoot_tsk, 0, sizeof(leak_info)*MAX_TSK_MF_LEAK_SIZE);

    for (int i = MAX_TSK_MF_INFO_SIZE - 1; i >= 0; i--) {
        if ((strlen(tsk_mf_info[i].name) > 0) && (strlen(_shoot_tsk_name) > 0)
            && (strcmp(tsk_mf_info[i].name, _shoot_tsk_name) == 0)) {
            _shoot_tsk_id = tsk_mf_info[i].tsk_id;
            LOG_NET("%s, hit _shoot_tsk_name=%s, _shoot_tsk_id=%d", __FUNCTION__, _shoot_tsk_name, _shoot_tsk_id);
            return;
        }
    }
#endif
}

void nts_dump_heapsummary(void)
{
#ifdef HEAP_MF_DEBUG
    LOG_NET("-------DUMP TSK HEAP SUMMARY---------");
#ifdef osCMSIS_FreeRTOS
    printf("\tFreeRTOS\t\t0x%07X\n", xPortGetFreeHeapSize());
#endif
    printf("\tApplication\t0x%07X\n", nts_get_free_heap_size());

    for (int i = 0; i < MAX_TSK_MF_INFO_SIZE; i++) {
        if ((tsk_mf_info[i].tsk_id >= 0) && ((tsk_mf_info[i].ttl_m_size > 0) || (tsk_mf_info[i].ttl_f_size > 0))) {
            printf("\ttsk %3d[%-16s]: m/f/u=0x%06X/0x%06X/[%c0x%06X]\n", tsk_mf_info[i].tsk_id, tsk_mf_info[i].name,
                   tsk_mf_info[i].ttl_m_size, tsk_mf_info[i].ttl_f_size,
                   (tsk_mf_info[i].ttl_m_size >= tsk_mf_info[i].ttl_f_size) ? ' ' : '-',
                   (tsk_mf_info[i].ttl_m_size >= tsk_mf_info[i].ttl_f_size) ?
                   (tsk_mf_info[i].ttl_m_size - tsk_mf_info[i].ttl_f_size) : (tsk_mf_info[i].ttl_f_size - tsk_mf_info[i].ttl_m_size));
        }
    }
    LOG_NET("-----DUMP TSK HEAP SUMMARY DONE------");
    if (_shoot_tsk_id > 0) {
        LOG_NET("-----DUMP SHOOT TSK LEAK------");
        int j = 0;
        int total_size = 0;
        for (int i = 0; i < _shoot_tsk_leak_curidx; i++) {
            if (_shoot_tsk[i].tm > 0) {
                total_size += _shoot_tsk[i].size;
                printf("\t%d\t%9u : %p %d\n", ++j, _shoot_tsk[i].tm, _shoot_tsk[i].addr, _shoot_tsk[i].size);
            }
        }
        LOG_NET("-----DUMP SHOOT TSK LEAK SUMMARY DONE, curidx=%d, total num %d, size 0x%X[calc 0x%X]------",
                _shoot_tsk_leak_curidx, j, _shoot_tsk_leak_size, total_size);
    }
#endif
}

/*@}*/

#endif /* end of NTS_USING_HEAP */
#endif /* end of NTS_USING_MEMHEAP_AS_HEAP */

/**
 * nts_memdup - duplicate region of memory
 *
 * @src: memory region to duplicate
 * @len: memory region length
 * @gfp: GFP mask to use
 */
void *nts_memdup(const void *src, size_t len)
{
    unsigned char *data;
    data = nts_malloc(len);
    if (!data)
        return NULL;
    memcpy(data, src, len);

    return data;
}

void print_mem_dump(void *mem)
{
    // struct heap_mem *hmem = NULL;
    //  struct mem_element* mem_p = NULL;
    //  mem_p = (struct mem_element *)((size_t)mem - offsetof(struct mem_element, data));
    //  hmem = (struct heap_mem *)((nts_uint8_t *)mem_p - SIZEOF_STRUCT_MEM);
    //  printk(KERN_DEBUG, "mem mem_p:0x%x mem:0x%x magic:0x%x next:0x%x prv:0x%x used:%d psp = 0x%x \n",mem_p, hmem, hmem->magic,
    //     hmem->next, hmem->prev, hmem->used, nts_get_PSP());
}
