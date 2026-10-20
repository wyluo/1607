#ifndef _VFILE_H_
#define _VFILE_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char* file_name;
    int content_length;
    const char* content;
} vfile_t;


void* vfile_open(const char *filename);
void vfile_close(void* handle);
int vfile_length(void* handle, int* length);
int vfile_read(void* handle, unsigned char* buffer, unsigned int wantlen, unsigned int* real);
int vfile_fread(void *ptr, int size, int nmemb, void* handle);
int vfile_read_str_line(void* handle, unsigned char* buffer, unsigned int wantlen, unsigned int* real);
int vfile_seek(void* handle, int offset, int origin);
int vfile_peek(void* handle, unsigned char* buffer, unsigned int wantlen, unsigned int* real);
int vfile_tell(void* handle);


#ifdef __cplusplus
}
#endif


#endif /* _VFILE_H_ */

