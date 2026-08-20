#ifndef _OPENAI_STREAM_CHAT_H_
#define _OPENAI_STREAM_CHAT_H_

void chat_close(void* handle);
void* chat_open(void* buffer_in, void* buffer_out);
int chat_start(void* handle);
void chat_stop(void* handle);
int chat_write(void* handle, char* txt, int txt_len);
int chat_read(void* handle, char* out, int out_len, int* used);

#endif  // _OPENAI_STREAM_CHAT_H_