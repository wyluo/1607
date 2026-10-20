#ifndef _MALINKER_H_
#define _MALINKER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

int malinker_run(void);
void malinker_stop(void);
void malinker_stop_all(void);
int malinker_set(char *type, void *arg1, void *arg2, void *arg3);
bool malinker_is_running(void);

int malinker_platform_init(void);

#ifdef __cplusplus
}
#endif

#endif // _MALINKER_H_
