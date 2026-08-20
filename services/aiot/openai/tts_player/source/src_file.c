// #include "src_file.h"
#include "player_common.h"
#include "src.h"


typedef struct {
    FILE* file;
    int file_size;
    src_ctx* base;
} src_file_ctx;

static long get_file_size(FILE * file_handle) {
    unsigned int current_read_position=ftell( file_handle );
    int file_size;
    fseek( file_handle,0,SEEK_END );
    //获取文件的大小
    file_size=ftell( file_handle );
    //恢复文件原来读取的位置
    fseek( file_handle,current_read_position,SEEK_SET );
    return file_size;
}

void src_file_close(void* handle) {
    if (!handle) return;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    if (ctx->file) {
        fclose(ctx->file);
        ctx->file = NULL;
    }
    free(ctx);
}


void* src_file_open(void* base) { 
    CHECK_RET_RETURN(!base, NULL, "base == NULL");
    src_file_ctx* ctx;
    do {
        ctx = (src_file_ctx *)malloc(sizeof(src_file_ctx));
        CHECK_RET_BREAK(!ctx, "malloc");
        memset(ctx, 0, sizeof(src_file_ctx));
        ctx->base = (src_ctx*)base;
        CHECK_RET_BREAK(!ctx->base->url, "ctx->base->url == NULL");
        if(strncmp(ctx->base->url, "file://", strlen("file://")) == 0) {
            ctx->file = fopen(ctx->base->url + strlen("file://"), "rb");
        } else {
            ctx->file = fopen(ctx->base->url, "rb");
        }
        CHECK_RET_BREAK(!ctx->file, "fopen");
        ctx->file_size = get_file_size(ctx->file);
        return ctx;
    } while(0);

    src_file_close(ctx);
    return NULL;
}


int src_file_read(void* handle, uint8_t* buffer, unsigned int len, unsigned int* real, int* flag) {
    if (!handle) return -1;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    if (!ctx->file) { return -1; }
    *real = 0;
    *flag = 0;
    int ret = fread(buffer, 1, len, ctx->file);
    if (ret >= 0) {
        *real = ret;
    } 
    long pos = ftell(ctx->file);
    if (pos >= ctx->file_size) {
        *flag = 1;
    }
    // dprt("pos %ld", pos);
    return 0;
}

int src_file_peek(void* handle, uint8_t* buffer, unsigned int len, unsigned int* real) {
    if (!handle) return -1;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    *real = 0;
    if (buffer) {
        int ret = fread(buffer, 1, len, ctx->file);
        if (ret >= 0) {
            *real = ret;
            fseek(ctx->file, -ret, SEEK_CUR);
        } 
    }
    return 0;
}

int src_file_seek(void* handle, int pos) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    src_file_ctx* ctx = (src_file_ctx*)handle;
    fseek(ctx->file, pos, SEEK_SET);
    return 0;
}

int src_file_is_eof(void* handle, unsigned int* eof) {
    if (!handle) { return -1; } 
    *eof = 0;
    src_file_ctx* ctx = (src_file_ctx*)handle;
    int cur_pos = ftell(ctx->file);
    if (cur_pos >= ctx->file_size) {
        *eof = 1;
    }
    // dprt("%d %d eof %d",cur_pos, ctx->file_size, *eof);
    return 0;
}

int src_file_filled(void* handle, unsigned int* filled) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    src_file_ctx* ctx = (src_file_ctx*)handle;
    *filled = ctx->file_size;
    return 0;
}


int src_file_ctl(void* handle, SRC_CTL type, void* parambuf, int parambufsize, void* retbuf, int retbufsize) {
    if (!handle) return 0; 
    src_file_ctx* ctx = (src_file_ctx*)handle;
    if (type == SRC_CTL_GET_FILE_LENGTH) {
        memcpy(retbuf, &ctx->file_size, retbufsize);
    } else if (type == SRC_CTL_GET_FILE_POS) {
        int cur_pos = ftell(ctx->file);
        memcpy(retbuf, &cur_pos, retbufsize);
    }
    return 0;
}

src_op_t src_file_op = {
    .open = src_file_open,
    .close = src_file_close,
    .seek = src_file_seek,
    .start = NULL,
    .stop = NULL,
    .read = src_file_read,
    .peek = src_file_peek,
    .ctl = src_file_ctl,
    .filled = src_file_filled,
    .is_eof = src_file_is_eof,
};

