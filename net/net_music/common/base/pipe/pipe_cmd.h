#ifndef _PIPE_CMD_H_
#define _PIPE_CMD_H_

#include <sys/select.h>
#include <stdint.h>

void pipe_cmd_close(void *handle);
void *pipe_cmd_open(void);
int pipe_cmd_is_recv_exit(void *handle, fd_set *read_set);
int pipe_cmd_send_exit(void *handle);
int pipe_cmd_get_read_fd(void *handle);
int pipe_cmd_sleep(void *handle, uint32_t time_ms);
int pipe_cmd_wakeup(void *handle);

#endif // _PIPE_CMD_H_
