#include "net_defs.h"
#include "s_memory.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "net_debug.h"


#define RT_USING_HEAP
#define RT_USING_SMALL_MEM
#define rt_size_t size_t
#define rt_uint8_t uint8_t
#define rt_uint16_t uint16_t
#define rt_uint32_t uint32_t

#define RT_NULL NULL
//#define RT_ASSERT(cond)       { if (!(cond)) { hal_trace_printf("%s line: %d\n", __func__, __LINE__); while(1); } }
#define RT_ASSERT(cond)       {ASSERT(cond, "RT_ASSERT")}

#ifndef RT_USING_MEMHEAP_AS_HEAP

/* #define RT_MEM_DEBUG */
#define RT_MEM_STATS

#if defined (RT_USING_HEAP) && defined (RT_USING_SMALL_MEM)

#define HEAP_MAGIC 0x1ea0
struct s_heap_mem {
    /* magic and used flag */
    uint16_t magic;
    uint16_t used;

    size_t next, prev;
};

/** pointer to the heap: for alignment, heap_ptr is now a pointer instead of an array */
static uint8_t *heap_ptr;

/** the last entry, always unused! */
static struct s_heap_mem *heap_end;

/* RT_ALIGN_SIZE*/
#define RT_ALIGN_SIZE			        4
#define MIN_SIZE 12
#define RT_ALIGN(size, align)           (((size) + (align) - 1) & ~((align) - 1))
#define RT_ALIGN_DOWN(size, align)      ((size) & ~((align) - 1))
#define MIN_SIZE_ALIGNED     RT_ALIGN(MIN_SIZE, RT_ALIGN_SIZE)
#define SIZEOF_STRUCT_MEM    RT_ALIGN(sizeof(struct s_heap_mem), RT_ALIGN_SIZE)

static struct s_heap_mem *lfree;   /* pointer to the lowest free block */

osSemaphoreDef(s_heap_sem);
osSemaphoreId s_heap_sem;

static rt_size_t mem_size_aligned;

#ifdef RT_MEM_STATS
static rt_size_t used_sram_mem = 0, max_mem = 0;
#endif

uint32 get_used_sram_mem(void)
{
    return used_sram_mem;
}


#ifdef DEBUG_S_MEMORY
#define TEST_NODE_CNT 4096
#define FUNC_NAME_LEN   64
#define FUNC_LIST_CNT   100
typedef struct {
    uint32 p;
    uint32 size;
    uint32 ind;
} TEST_NB;

typedef struct {
    uint8 name[FUNC_NAME_LEN];
    uint32 line;
} FUNC_LIST;

typedef struct {
    TEST_NB nb[TEST_NODE_CNT];
    FUNC_LIST func_list[FUNC_LIST_CNT];
    uint32 func_list_cnt;
    uint32 cnt;
    uint32 total_size;
} TEST_NB_INFO;

#define TEST_ALIGN(X)  ((X + 3)*4/4)
static TEST_NB_INFO g_test_nb;
static uint8 g_test_is_fst = 1;
static uint32 test_func_list_add(char *name, uint32 line)
{
    int i;
    int len;

    len = strlen(name) >= FUNC_NAME_LEN ? FUNC_NAME_LEN - 1 : strlen(name);
    for (i = 0; i < g_test_nb.func_list_cnt ; i++) {
        if (strncmp(name, (char *)g_test_nb.func_list[i].name, len) == 0
            && g_test_nb.func_list[i].line == line) {
            break;
        }
    }
    if (i == g_test_nb.func_list_cnt) {
        if (i < FUNC_LIST_CNT) {
            memset((char *)g_test_nb.func_list[i].name, 0, sizeof(g_test_nb.func_list[i].name));
            strncpy((char *)g_test_nb.func_list[i].name, name, len);
            g_test_nb.func_list[i].line = line;
            g_test_nb.func_list_cnt ++;
        } else {
            ASSERT(0, "S-memory function name list is overflow.");
        }
    }
    return i;
}


static void test_add(void *p, uint32 size, char *func, uint32 line)
{
    uint32 num;
    uint32 index;
    uint32 total_size;
    uint32 per_size;

    if (g_test_nb.cnt >= TEST_NODE_CNT || p == NULL) {
        osDelay(1000);
        printk(KERN_DEBUG, "_debug: S-memory alloc cnt = 0x%x, alloc size = 0x%x.", g_test_nb.cnt, g_test_nb.total_size);

        for (int i = 0; i < g_test_nb.func_list_cnt; i++) {
            num = 0;
            total_size = 0;
            for (int j = 0; j < g_test_nb.cnt; j ++ ) {
                if (g_test_nb.nb[j].ind == i) {
                    num ++;
                    total_size += g_test_nb.nb[j].size;
                }
            }
            if (num == 0) {
                per_size = 0;
            } else {
                per_size = total_size / num;
            }
            osDelay(100);
            printk(KERN_DEBUG, "_debug: S-memory i = %04d, count = %04d, size = %06d, total_size = %06d, line = %04d, func = %s.\n",
                   i,
                   num,
                   per_size,
                   total_size,
                   g_test_nb.func_list[i].line,
                   g_test_nb.func_list[i].name);
            osDelay(100);
        }

        osDelay(1000);
        ASSERT(0, "S-memory malloc too large!");
    }

    index = test_func_list_add(func, line);
    size = TEST_ALIGN(size);
    for (int i = 0; i < TEST_NODE_CNT; i++) {
        if (g_test_nb.nb[i].p == 0) {
            g_test_nb.nb[i].p = (UINT32)p;
            g_test_nb.nb[i].size = size;
            g_test_nb.nb[i].ind = index;
            g_test_nb.cnt ++;
            g_test_nb.total_size += size;
            break;
        }
    }
}

static void test_del(void *p)
{
    int i;

    for (i = 0; i < TEST_NODE_CNT; i++) {
        if (g_test_nb.nb[i].p == (uint32)p) {
            if (g_test_nb.total_size < g_test_nb.nb[i].size) {
                ASSERT(0, "S-memory total size(0x%x) < nv size(0x%x)! ", g_test_nb.total_size, g_test_nb.nb[i].size);
            }
            (g_test_nb.total_size) -= g_test_nb.nb[i].size;
            (g_test_nb.cnt) --;
            g_test_nb.nb[i].p = 0;
            g_test_nb.nb[i].size = 0;
            g_test_nb.nb[i].ind = 0;
            break;
        }
    }
    if (i == TEST_NODE_CNT) {
        printk(KERN_DEBUG, "_debug:S-memory nb not find p = 0x%x.", (uint32)p);
        /*
        for(int i = 0; i < TEST_NODE_CNT; i++)
        {
            if(g_test_nb.nb[i].p != 0)
            {
                printk(KERN_DEBUG, "_debug:p[%d] = 0x%x.",i,g_test_nb.nb[i].p);
            }
        }
         ASSERT(0,"nb not find the pointer!");
         */
    }
}


static void test_out(void *p, uint8 is_alloc)
{
    if (is_alloc == 1)
        printk(KERN_DEBUG, "_debug: S-memory MALLOC: p = 0x%x,alloc cnt = 0x%x, alloc size = 0x%x.", (uint32)p, g_test_nb.cnt, g_test_nb.total_size);
    else
        printk(KERN_DEBUG, "_debug: S-memory FREE: p = 0x%x,alloc cnt = 0x%x, alloc size = 0x%x.", (uint32)p, g_test_nb.cnt, g_test_nb.total_size);

}

uint8 test_s_alloc_is_enable(void)
{
    if (g_test_nb.cnt >= 1024)
        return 0;
    else
        return 1;
}
#endif
static void s_plug_holes(struct s_heap_mem *mem)
{
    struct s_heap_mem *nmem;
    struct s_heap_mem *pmem;

    RT_ASSERT((rt_uint8_t *)mem >= heap_ptr);
    RT_ASSERT((rt_uint8_t *)mem < (rt_uint8_t *)heap_end);
    RT_ASSERT(mem->used == 0);

    /* plug hole forward */
    nmem = (struct s_heap_mem *)&heap_ptr[mem->next];
    if (mem != nmem &&
        nmem->used == 0 &&
        (rt_uint8_t *)nmem != (rt_uint8_t *)heap_end) {
        /* if mem->next is unused and not end of heap_ptr,
         * combine mem and mem->next
         */
        if (lfree == nmem) {
            lfree = mem;
        }
        mem->next = nmem->next;
        ((struct s_heap_mem *)&heap_ptr[nmem->next])->prev = (rt_uint8_t *)mem - heap_ptr;
    }

    /* plug hole backward */
    pmem = (struct s_heap_mem *)&heap_ptr[mem->prev];
    if (pmem != mem && pmem->used == 0) {
        /* if mem->prev is unused, combine mem and mem->prev */
        if (lfree == mem) {
            lfree = pmem;
        }
        pmem->next = mem->next;
        ((struct s_heap_mem *)&heap_ptr[mem->next])->prev = (rt_uint8_t *)pmem - heap_ptr;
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
void s_system_heap_init(void *begin_addr, void *end_addr)
{
    struct s_heap_mem *mem;
    rt_uint32_t begin_align = RT_ALIGN((rt_uint32_t)begin_addr, RT_ALIGN_SIZE);
    rt_uint32_t end_align = RT_ALIGN_DOWN((rt_uint32_t)end_addr, RT_ALIGN_SIZE);


    /* alignment addr */
    if ((end_align > (2 * SIZEOF_STRUCT_MEM)) &&
        ((end_align - 2 * SIZEOF_STRUCT_MEM) >= begin_align)) {
        /* calculate the aligned memory size */
        mem_size_aligned = end_align - begin_align - 2 * SIZEOF_STRUCT_MEM;
    } else {
        printk(KERN_ERR, "mem init, error begin address 0x%x, and end address 0x%x\n",
               (rt_uint32_t)begin_addr, (rt_uint32_t)end_addr);

        return;
    }

    /* point to begin address of heap */
    heap_ptr = (rt_uint8_t *)begin_align;

    printk(KERN_DEBUG, "mem init, heap begin address 0x%x, size %d\n",
           (rt_uint32_t)heap_ptr, mem_size_aligned);

    /* initialize the start of the heap */
    mem        = (struct s_heap_mem *)heap_ptr;
    mem->magic = HEAP_MAGIC;
    mem->next  = mem_size_aligned + SIZEOF_STRUCT_MEM;
    mem->prev  = 0;
    mem->used  = 0;

    /* initialize the end of the heap */
    heap_end        = (struct s_heap_mem *)&heap_ptr[mem->next];
    heap_end->magic = HEAP_MAGIC;
    heap_end->used  = 1;
    heap_end->next  = mem_size_aligned + SIZEOF_STRUCT_MEM;
    heap_end->prev  = mem_size_aligned + SIZEOF_STRUCT_MEM;

    s_heap_sem = osSemaphoreCreate(osSemaphore(s_heap_sem), 1);

    /* initialize the lowest-free pointer to the start of the heap */
    lfree = (struct s_heap_mem *)heap_ptr;
}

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
void *s_malloc_0(rt_size_t size)
{
    rt_size_t ptr, ptr2;
    struct s_heap_mem *mem, *mem2;

    if (size == 0)
        return RT_NULL;
#if 0
    if (size != RT_ALIGN(size, RT_ALIGN_SIZE))
        printk(KERN_DEBUG, "malloc size %d, but align to %d\n",
               size, RT_ALIGN(size, RT_ALIGN_SIZE));
    else
        printk(KERN_DEBUG, "malloc size %d\n", size);
#endif
    /* alignment size */
    size = RT_ALIGN(size, RT_ALIGN_SIZE);

    if (size > mem_size_aligned) {
        printk(KERN_ERR, "no memory\n");

        return RT_NULL;
    }

    /* every data block must be at least MIN_SIZE_ALIGNED long */
    if (size < MIN_SIZE_ALIGNED)
        size = MIN_SIZE_ALIGNED;

    /* take memory semaphore */
    // test_flag[2] = s_heap_sem;

    //  test_flag[2] = 0xf;
    for (ptr = (rt_uint8_t *)lfree - heap_ptr;
         ptr < mem_size_aligned - size;
         ptr = ((struct s_heap_mem *)&heap_ptr[ptr])->next) {
        mem = (struct s_heap_mem *)&heap_ptr[ptr];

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
                mem2       = (struct s_heap_mem *)&heap_ptr[ptr2];
                mem2->used = 0;
                mem2->next = mem->next;
                mem2->prev = ptr;

                /* and insert it between mem and mem->next */
                mem->next = ptr2;
                mem->used = 1;

                if (mem2->next != mem_size_aligned + SIZEOF_STRUCT_MEM) {
                    ((struct s_heap_mem *)&heap_ptr[mem2->next])->prev = ptr2;
                }
#ifdef RT_MEM_STATS
                used_sram_mem += (size + SIZEOF_STRUCT_MEM);
                if (max_mem < used_sram_mem)
                    max_mem = used_sram_mem;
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
#ifdef RT_MEM_STATS
                used_sram_mem += mem->next - ((rt_uint8_t *)mem - heap_ptr);
                if (max_mem < used_sram_mem)
                    max_mem = used_sram_mem;
#endif
            }
            /* set memory block magic */
            mem->magic = HEAP_MAGIC;

            if (mem == lfree) {
                /* Find next free block after mem and update lowest free pointer */
                while (lfree->used && lfree != heap_end)
                    lfree = (struct s_heap_mem *)&heap_ptr[lfree->next];

                RT_ASSERT(((lfree == heap_end) || (!lfree->used)));
            }

            RT_ASSERT((rt_uint32_t)mem + SIZEOF_STRUCT_MEM + size <= (rt_uint32_t)heap_end);
            RT_ASSERT((rt_uint32_t)((rt_uint8_t *)mem + SIZEOF_STRUCT_MEM) % RT_ALIGN_SIZE == 0);
            RT_ASSERT((((rt_uint32_t)mem) & (RT_ALIGN_SIZE - 1)) == 0);
#if 0
            printk(KERN_DEBUG, "allocate memory at 0x%x, size: %d\n",
                   (rt_uint32_t)((rt_uint8_t *)mem + SIZEOF_STRUCT_MEM),
                   (rt_uint32_t)(mem->next - ((rt_uint8_t *)mem - heap_ptr)));
            printk(KERN_DEBUG, "nts_malloc mem:0x%x magic:0x%x next:0x%x prv:0x%x used:%d\n", mem, mem->magic, mem->next, mem->prev, used_mem);
#endif
            /* return the memory data except mem struct */
            return (rt_uint8_t *)mem + SIZEOF_STRUCT_MEM;
        }
    }


    return RT_NULL;
}


void *s_malloc(rt_size_t size, char *func, unsigned int line)
{
    void *p;
    osSemaphoreWait(s_heap_sem, osWaitForever);
#ifdef DEBUG_S_MEMORY
    if (g_test_is_fst == 1) {
        uint8 *p;
        p = (uint8 *) &g_test_nb;
        memset(p, 0, sizeof(g_test_nb));
        g_test_is_fst = 0;
    }
#endif
    p = s_malloc_0(size);
#ifdef DEBUG_S_MEMORY
    test_add(p, size, func, line);
    test_out(p, 1);
#endif
    osSemaphoreRelease(s_heap_sem);
    return p;
}

//RTM_EXPORT(s_malloc);

/**
 * This function will change the previously allocated memory block.
 *
 * @param rmem pointer to memory allocated by nts_malloc
 * @param newsize the required new size
 *
 * @return the changed memory block address
 */
void *s_realloc(void *rmem, rt_size_t newsize, char *func, unsigned int line)
{
    rt_size_t size;
    rt_size_t ptr, ptr2;
    struct s_heap_mem *mem, *mem2;
    void *nmem;

    /* alignment size */
    newsize = RT_ALIGN(newsize, RT_ALIGN_SIZE);
    if (newsize > mem_size_aligned) {
        printk(KERN_ERR, "realloc: out of memory\n");

        return RT_NULL;
    }

    /* allocate a new memory block */
    if (rmem == RT_NULL)
        return s_malloc(newsize, func, line);

    // test_flag[2] = s_heap_sem;
    osSemaphoreWait(s_heap_sem, osWaitForever);
    //  test_flag[2] = 0xf;

    if ((rt_uint8_t *)rmem < (rt_uint8_t *)heap_ptr ||
        (rt_uint8_t *)rmem >= (rt_uint8_t *)heap_end) {
        /* illegal memory */
        osSemaphoreRelease(s_heap_sem);

        return rmem;
    }

    mem = (struct s_heap_mem *)((rt_uint8_t *)rmem - SIZEOF_STRUCT_MEM);

    ptr = (rt_uint8_t *)mem - heap_ptr;
    size = mem->next - ptr - SIZEOF_STRUCT_MEM;
    if (size == newsize) {
        /* the size is the same as */
        osSemaphoreRelease(s_heap_sem);

        return rmem;
    }

    if (newsize + SIZEOF_STRUCT_MEM + MIN_SIZE < size) {
        /* split memory block */
#ifdef RT_MEM_STATS
        used_sram_mem -= (size - newsize);
#endif

        ptr2 = ptr + SIZEOF_STRUCT_MEM + newsize;
        mem2 = (struct s_heap_mem *)&heap_ptr[ptr2];
        mem2->magic = HEAP_MAGIC;
        mem2->used = 0;
        mem2->next = mem->next;
        mem2->prev = ptr;
        mem->next = ptr2;
        if (mem2->next != mem_size_aligned + SIZEOF_STRUCT_MEM) {
            ((struct s_heap_mem *)&heap_ptr[mem2->next])->prev = ptr2;
        }

        s_plug_holes(mem2);

        osSemaphoreRelease(s_heap_sem);

        return rmem;
    }
    osSemaphoreRelease(s_heap_sem);

    /* expand memory */
    nmem = s_malloc(newsize, func, line);
    if (nmem != RT_NULL) { /* check memory */
        memcpy(nmem, rmem, size < newsize ? size : newsize);
        s_free(rmem);
    }

    return nmem;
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
void *s_calloc(rt_size_t count, rt_size_t size, char *func, unsigned int line)
{
    void *p;

    /* allocate 'count' objects of size 'size' */
    p = s_malloc(count * size, func, line);

    /* zero the memory */
    if (p)
        memset(p, 0, count * size);

    return p;
}

/**
 * This function will release the previously allocated memory block by
 * nts_malloc. The released memory block is taken back to system heap.
 *
 * @param rmem the address of memory which will be released
 */
void s_free_0(void *rmem)
{
    struct s_heap_mem *mem;

    if (rmem == RT_NULL)
        return;
    RT_ASSERT((((rt_uint32_t)rmem) & (RT_ALIGN_SIZE - 1)) == 0);
    RT_ASSERT((rt_uint8_t *)rmem >= (rt_uint8_t *)heap_ptr &&
              (rt_uint8_t *)rmem < (rt_uint8_t *)heap_end);


    if ((rt_uint8_t *)rmem < (rt_uint8_t *)heap_ptr ||
        (rt_uint8_t *)rmem >= (rt_uint8_t *)heap_end) {
        printk(KERN_ERR, "illegal memory\n");

        return;
    }

    /* Get the corresponding struct heap_mem ... */
    mem = (struct s_heap_mem *)((rt_uint8_t *)rmem - SIZEOF_STRUCT_MEM);
#if 0
    printk(KERN_DEBUG, "release memory 0x%x, size: %d used_mem: %d\n",
           (rt_uint32_t)rmem,
           (rt_uint32_t)(mem->next - ((rt_uint8_t *)mem - heap_ptr)),
           used_mem - (mem->next - ((rt_uint8_t *)mem - heap_ptr)));
#endif

    /* protect the heap from concurrent access */
    //  test_flag[2] = s_heap_sem;

    //  test_flag[2] = 0xf;

    /* ... which has to be in a used state ... */
    RT_ASSERT(mem->used);
    RT_ASSERT(mem->magic == HEAP_MAGIC);
    /* ... and is now unused. */
    mem->used  = 0;
    mem->magic = 0;

    if (mem < lfree) {
        /* the newly freed struct is now the lowest */
        lfree = mem;
    }

#ifdef RT_MEM_STATS
    used_sram_mem -= (mem->next - ((rt_uint8_t *)mem - heap_ptr));
#endif

    /* finally, see if prev or next are free also */
    s_plug_holes(mem);

}

void s_free(void *rmem)
{
    osSemaphoreWait(s_heap_sem, osWaitForever);
#ifdef DEBUG_S_MEMORY
    test_del(rmem);
    test_out(rmem, 0);
#endif
    s_free_0(rmem);
    osSemaphoreRelease(s_heap_sem);
}
//RTM_EXPORT(s_free);

#ifdef RT_MEM_STATS
void s_memory_info(rt_uint32_t *total,
                   rt_uint32_t *used,
                   rt_uint32_t *max_used)
{
    if (total != RT_NULL)
        *total = mem_size_aligned;
    if (used  != RT_NULL)
        *used = used_sram_mem;
    if (max_used != RT_NULL)
        *max_used = max_mem;
}

#endif

/*@}*/

#endif /* end of RT_USING_HEAP */
#endif /* end of RT_USING_MEMHEAP_AS_HEAP */



void *s_krealloc(const void *p, size_t new_size, gfp_t flags, char *func, unsigned int line)
{
    struct s_mem_element *mem_p = NULL;
    // void * ret = NULL;
    size_t ks = 0;

    if (new_size == 0) {
        skfree((void *)p);
        return NULL;
    }

    mem_p = (struct s_mem_element *)((size_t)p - offsetof(struct s_mem_element, data));
    if (mem_p->size > new_size)
        return mem_p->data;

    ks = mem_p->size;

    mem_p = s_malloc(new_size + sizeof(struct s_mem_element), func, line);
    if (!mem_p) {
        skfree((void *)p);
        return NULL;
    }
    mem_p->size = new_size;
    memcpy(mem_p->data, p, ks);
    skfree((void *)p);

    return mem_p->data;
}

/**
 * s_kmemdup - duplicate region of memory
 *
 * @src: memory region to duplicate
 * @len: memory region length
 * @gfp: GFP mask to use
 */
void *skmemdup(const void *src, size_t len, gfp_t gfp)
{
    struct s_mem_element *mem_p = NULL;

    mem_p = (struct s_mem_element *)skmalloc((size_t)(len + sizeof(struct s_mem_element)), gfp);
    if (!mem_p)
        return NULL;
    mem_p->size = len;

    memcpy(mem_p->data, src, len);

    return mem_p->data;
}

void *s_kmalloc(size_t size, gfp_t flags, char *func, unsigned int line)
{
    struct s_mem_element *pem = NULL;
    flags = flags;
    size += sizeof(struct s_mem_element);
    pem = (struct s_mem_element *)s_malloc(size, func, line);
    if (pem) {
        //printk(KERN_DEBUG, "rt_kmalloc pem= 0x%x size = %d max:%d used_mem:%d tot:%d \n",
        //          pem, size, max_mem, used_mem, mem_size_aligned);
        pem->size = size - sizeof(struct s_mem_element);
        s_print_mem_dump(pem->data);
        return pem->data;
    } else {
        printk(KERN_ERR, "s rt_kmalloc no memory \n");
        return NULL;
    }
}

void *s_kzalloc(size_t size, gfp_t flags, char *func, unsigned int line)
{
    unsigned char *data = NULL;
    data = s_kmalloc(size, flags, func, size);
    if (data) {
        memset(data, 0, size);
        return data;
    }
    return NULL;
}

int s_kfree(void *mem)
{
    struct s_mem_element *mem_p = NULL;
    uint32_t size = 0;
    mem_p = (struct s_mem_element *)((size_t)mem - offsetof(struct s_mem_element, data));
    size = mem_p->size;
    s_free(mem_p);
//   printk(KERN_DEBUG, "rt_kfree mem = 0x%x mem_p= 0x%x \n",mem,  mem_p);
    return size;
}

void s_print_mem_dump(void *mem)
{
    mem = mem;
    /*
    struct s_heap_mem *hmem = NULL;
    struct s_mem_element* mem_p = NULL;

    mem_p = (struct s_mem_element *)((size_t)mem - offsetof(struct s_mem_element, data));
    hmem = (struct s_heap_mem *)((rt_uint8_t *)mem_p - SIZEOF_STRUCT_MEM);
    */
    //  printk(KERN_DEBUG, "mem mem_p:0x%x mem:0x%x magic:0x%x next:0x%x prv:0x%x used:%d psp = 0x%x \n",mem_p, hmem, hmem->magic,
    //     hmem->next, hmem->prev, hmem->used, rt_get_PSP());
}


