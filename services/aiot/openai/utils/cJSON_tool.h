#ifndef _CJSON_TOOL_H
#define _CJSON_TOOL_H

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include <stdbool.h>

void *cJSON_tool_create();
void cJSON_tool_destroy(void *object);
char *cJSON_tool_get(void *object, const char *key);
int cJSON_tool_set(void *object, const char *key, const char *value);
int cJSON_tool_get_num(void *object, const char *key);
int cJSON_tool_set_str(void *object, const char *key, const char *value);
int cJSON_tool_set_num(void *object, const char *key, int value);
int cJSON_tool_set_double(void *object, const char *key, double value);
int cJSON_tool_set_bool(void *object, const char *key, bool value);
int cJSON_tool_remove(void *object, const char *key);
void cJSON_tool_printf(void *object);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif // _CJSON_TOOL_H