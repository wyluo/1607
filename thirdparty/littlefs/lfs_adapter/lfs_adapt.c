#include <stdio.h>
#include "lfs.h"
#include "lfs_adapt.h"
#include "hal_trace.h"
#include "heap_api.h"

// configuration of the filesystem is provided by this struct
struct lfs_config lfs_cfg = {
    // block device operations
    .read = lfs_block_device_read,
    .prog = lfs_block_device_prog,
    .erase = lfs_block_device_erase,
    .sync = lfs_block_device_sync,
};

static int lfs_block_device_config(struct lfs_config *config)
{
    // block_device_config
    config->read_size = lfs_block_device_get_read_size();
    config->prog_size = lfs_block_device_get_prog_size();
    config->block_size = lfs_block_device_get_block_size();
    config->block_count = lfs_block_device_get_block_count();
    config->block_cycles = lfs_block_device_get_block_cycles();
    config->cache_size = lfs_block_device_get_cache_size();
    config->lookahead_size = lfs_block_device_get_lookahead_size();
    return 0;
}

int lfs_device_open(void)
{
    lfs_block_device_open();
    lfs_block_device_config(&lfs_cfg);

    return 0;
}

int lfs_device_close(void)
{
    // lfs_block_device_close();
    return 0;
}

struct lfs_config *lfs_get_config(void)
{
    return &lfs_cfg;
}

void log_lfs_info(struct lfs_info *info)
{
    TRACE(0, "[name] = [%s]\n", info->name);
    TRACE(0, "[size] = [%d]\n", info->size);
    if (info->type == LFS_TYPE_REG)
        TRACE(0, "[type] = [REG]\n");
    else if (info->type == LFS_TYPE_DIR)
        TRACE(0, "[type] = [DIR]\n");
    else
        TRACE(0, "[type] unknow\n");
}

#define LFS_ERR_LOG(err)                                              \
    do                                                                \
    {                                                                 \
        TRACE(0, "[lfs err]%s:%d, err = %d\n", __func__, __LINE__, err); \
    } while (0)

#define LFS_ERR_CHECK(err)    \
    do                        \
    {                         \
        if (err < 0)          \
        {                     \
            LFS_ERR_LOG(err); \
            return err;       \
        }                     \
    } while (0)

static int lfs_test_example_case(lfs_t *lfs, lfs_file_t *file, struct lfs_config *cfg);
static int lfs_test_root_dir(lfs_t *lfs, lfs_dir_t *dir, struct lfs_config *cfg);
static int lfs_test_dir_creat(lfs_t *lfs, struct lfs_config *cfg);
static int lfs_test_file_creat(lfs_t *lfs, lfs_file_t *file, struct lfs_config *cfg);
static int lfs_test_dir_iterate(lfs_t *lfs, lfs_dir_t *dir, struct lfs_config *cfg, struct lfs_info *info);

int lfs_test(void)
{
    int ret = 0;

#if 0
	lfs_block_device_test();
#endif

    // variables used by the filesystem
    lfs_t test_lfs;
    lfs_file_t test_file;
    lfs_dir_t test_dir;
    struct lfs_info test_info;

    // open lfs block device
    lfs_device_open();

#if 1
    LFS_ERR_CHECK(lfs_format(&test_lfs, &lfs_cfg));
#endif

#if 1
    lfs_test_example_case(&test_lfs, &test_file, &lfs_cfg);
#endif

    ret = lfs_mount(&test_lfs, &lfs_cfg);

    // reformat if we can't mount the filesystem
    // this should only happen on the first boot
    if (ret)
    {
        lfs_format(&test_lfs, &lfs_cfg);
        lfs_mount(&test_lfs, &lfs_cfg);
    }
    lfs_unmount(&test_lfs);

    LFS_ERR_CHECK(lfs_test_root_dir(&test_lfs, &test_dir, &lfs_cfg));
    LFS_ERR_CHECK(lfs_test_dir_creat(&test_lfs, &lfs_cfg));
    LFS_ERR_CHECK(lfs_test_file_creat(&test_lfs, &test_file, &lfs_cfg));
    LFS_ERR_CHECK(lfs_test_dir_iterate(&test_lfs, &test_dir, &lfs_cfg, &test_info));
    //LFS_ERR_CHECK();
    //LFS_ERR_CHECK();
    return 0;
}

static int lfs_test_example_case(lfs_t *lfs, lfs_file_t *file, struct lfs_config *cfg)
{
    // mount the filesystem
    int err = lfs_mount(lfs, cfg);

    // reformat if we can't mount the filesystem
    // this should only happen on the first boot
    if (err)
    {
        lfs_format(lfs, cfg);
        lfs_mount(lfs, cfg);
    }

    // read current count
    uint32_t boot_count = 0;
    lfs_file_open(lfs, file, "boot_count", LFS_O_RDWR | LFS_O_CREAT);
    lfs_file_read(lfs, file, &boot_count, sizeof(boot_count));

    // update boot count
    boot_count += 1;
    lfs_file_rewind(lfs, file);
    lfs_file_write(lfs, file, &boot_count, sizeof(boot_count));

    // remember the storage is not updated until the file is closed successfully
    lfs_file_close(lfs, file);

    // release any resources we were using
    lfs_unmount(lfs);

    // print the boot count
    TRACE(0, "boot_count: %d\n", boot_count);

    return 0;
}

static int lfs_test_root_dir(lfs_t *lfs, lfs_dir_t *dir, struct lfs_config *cfg)
{
    TRACE(0, "\n%s\n", __func__);
    LFS_ERR_CHECK(lfs_mount(lfs, cfg));
    LFS_ERR_CHECK(lfs_dir_open(lfs, dir, "/"));
    LFS_ERR_CHECK(lfs_dir_close(lfs, dir));
    LFS_ERR_CHECK(lfs_unmount(lfs));
    return 0;
}

static int lfs_test_dir_creat(lfs_t *lfs, struct lfs_config *cfg)
{
    TRACE(0, "\n%s\n", __func__);
    LFS_ERR_CHECK(lfs_mount(lfs, cfg));
    LFS_ERR_CHECK(lfs_mkdir(lfs, "potato"));
    LFS_ERR_CHECK(lfs_unmount(lfs));
    return 0;
}

static int lfs_test_file_creat(lfs_t *lfs, lfs_file_t *file, struct lfs_config *cfg)
{
    TRACE(0, "\n%s\n", __func__);
    LFS_ERR_CHECK(lfs_mount(lfs, cfg));
    LFS_ERR_CHECK(lfs_file_open(lfs, file, "burito", LFS_O_CREAT | LFS_O_WRONLY));
    LFS_ERR_CHECK(lfs_file_close(lfs, file));
    LFS_ERR_CHECK(lfs_unmount(lfs));
    return 0;
}

static int lfs_test_dir_iterate(lfs_t *lfs, lfs_dir_t *dir, struct lfs_config *cfg, struct lfs_info *info)
{
    TRACE(0, "\n%s\n", __func__);
    int ret = 0;

    LFS_ERR_CHECK(lfs_mount(lfs, cfg));
    LFS_ERR_CHECK(lfs_dir_open(lfs, dir, "/"));

    while (1)
    {
        ret = lfs_dir_read(lfs, dir, info);
        if (ret <= 0)
        {
            break;
        }
        log_lfs_info(info);
    }

    LFS_ERR_CHECK(lfs_dir_close(lfs, dir));
    LFS_ERR_CHECK(lfs_unmount(lfs));
    return 0;
}

typedef struct __FILE_WRAP_
{
    lfs_t       m_lfs;
    lfs_file_t  m_lfs_file;
}file_t;

static lfs_t g_lfs;
static uint8_t g_lfs_pool[128*sizeof(file_t)];
static heap_handle_t g_lfs_heap = NULL;

int lfs_adapt_init(void)
{
    int ret = 0;

    lfs_block_device_open();
    lfs_block_device_config(&lfs_cfg);

    g_lfs_heap = heap_register(g_lfs_pool, sizeof(g_lfs_pool));
    if(g_lfs_heap == NULL)
    {
        TRACE(0, "couldn't register lfs heap memory");
        return -1;
    }

    ret = lfs_mount(&g_lfs, &lfs_cfg);
    if(ret < 0)
    {
        ret = lfs_format(&g_lfs, &lfs_cfg);
        if(ret < 0)
        {
            TRACE(0, "format littlefs failure: %d", ret);
            return ret;
        }

        ret = lfs_mount(&g_lfs, &lfs_cfg);
        if(ret < 0)
        {
            TRACE(0, "mount littlefs failure: %d", ret);
            return ret;
        }
    }
    TRACE(0, "%s mount littlefs success!!", __FUNCTION__);
    return LFS_ERR_OK;
}

int lfs_adapt_deinit(void)
{
    int ret = lfs_unmount(&g_lfs);
     if(ret < 0)
    {
        TRACE(0, "unmount littlefs failure: %d", ret);
        return ret;
    }

    return LFS_ERR_OK;
}

typedef struct _FILE_MODE_
{
    const char* mode;
    enum lfs_open_flags mode_flags;
}file_mode_t;

static file_mode_t file_mode_map[] = {
    {"r",  LFS_O_RDONLY},
    {"rb",  LFS_O_RDONLY},
    {"r+", LFS_O_RDWR},
    {"w",  LFS_O_TRUNC|LFS_O_WRONLY},
    {"w+", LFS_O_TRUNC|LFS_O_CREAT|LFS_O_RDWR},
    {"a",  LFS_O_CREAT|LFS_O_APPEND|LFS_O_WRONLY},
    {"a+", LFS_O_CREAT|LFS_O_APPEND|LFS_O_WRONLY},
    {"rb+", LFS_O_RDWR},
    {"wb+", LFS_O_TRUNC|LFS_O_CREAT|LFS_O_RDWR}
};

int32_t static find_file_mode(const char* mode)
{
    int ii = 0;
    int total = sizeof(file_mode_map)/sizeof(file_mode_map[0]);
    for(ii=0; ii<total; ii++)
    {
        if(memcmp(mode, file_mode_map[ii].mode, strlen(mode)) == 0)
        {
            break;
        }
    }

    if (ii == total)
    {
        return -1;
    }

    return file_mode_map[ii].mode_flags;
}

FILE *fopen(const char *pathname, const char *mode)
{
    file_t* this_file = NULL;
    int32_t file_mode = -1;
    int32_t ret       = -1;

    do
    {
        this_file = heap_malloc(g_lfs_heap, sizeof(FILE));
        if(this_file == NULL)
        {
            TRACE(0, "couldn't alloc memory for FILE");
            break;
        }

        this_file->m_lfs = g_lfs;

        file_mode = find_file_mode(mode);
        if(file_mode == -1)
        {
            TRACE(0, "don't support this mode %s", mode);
            break;
        }

        ret = lfs_file_open(&this_file->m_lfs, &this_file->m_lfs_file, pathname, file_mode);
        if(ret < 0)
        {
            TRACE(0, "failure to open %s file, result %d", pathname, ret);
            break;
        }
    }while(0);

    if(ret < 0)
    {
        if(this_file)
        {
            heap_free(g_lfs_heap, this_file);
            this_file = NULL;
        }
    }

    return (FILE*)this_file;
}

int fclose(FILE *stream)
{
    file_t* this_file = (file_t*)stream;
    if(this_file == NULL)
    {
        TRACE(0, "invalid file stream");
        return LFS_ERR_BADF;
    }
    int ret = lfs_file_close(&this_file->m_lfs, &this_file->m_lfs_file);

    if(ret < 0)
    {
        TRACE(0, "close file %p failure %d", &this_file->m_lfs_file, ret);
        return ret;
    }
    else
    {
        heap_free(g_lfs_heap, stream);
    }

    return ret;
}

 size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
 {
    file_t* this_file = (file_t*)stream;
    if(this_file == NULL)
    {
        TRACE(0, "invalid file stream");
        return 0;
    }

    lfs_ssize_t ret = lfs_file_read(&this_file->m_lfs, &this_file->m_lfs_file, ptr, size*nmemb);
    if(ret < 0)
    {
        TRACE(0, "read file %p failure %d", &this_file->m_lfs_file, ret);
        return 0;
    }

    return ret;
 }

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream)
{
    file_t* this_file = (file_t*)stream;
    if(this_file == NULL)
    {
        TRACE(0, "invalid file stream");
        return 0;
    }

    lfs_ssize_t ret = lfs_file_write(&this_file->m_lfs, &this_file->m_lfs_file, ptr, size*nmemb);
    if(ret < 0)
    {
        TRACE(0, "write file %p failure %d", &this_file->m_lfs_file, ret);
        return 0;
    }

    return ret;
}

int __wrap_fseek(FILE *stream, long offset, int whence)
{
    file_t* this_file = (file_t*)stream;
    if (stream == NULL)
    {
        return -1;
    }

    int ret = lfs_file_seek(&this_file->m_lfs, &this_file->m_lfs_file, offset, whence);
    if (ret < 0)
    {
        TRACE(0, "write file %p failure %d", &this_file->m_lfs_file, ret);
        return -1;
    }

    return ret;
}

long ftell (FILE * stream)
{
    file_t* this_file = (file_t*)stream;
    if (stream == NULL)
    {
        return -1;
    }
    return lfs_file_tell(&this_file->m_lfs, &this_file->m_lfs_file);
}

lfs_t* lfs_get_glfs(void)
{
    return &g_lfs;
}