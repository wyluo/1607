#ifndef _CJSON_TOOL_H
#define _CJSON_TOOL_H

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include <stdbool.h>

void cJSON_tool_free(void* obj);
void *cJSON_tool_create();
void* cJSON_tool_create_with_str(char* str, int len);
void *cJSON_tool_create_array();
void *cJSON_tool_duplicate_all(void *item);

void cJSON_tool_destroy(void *object);
int cJSON_tool_get_bool(void *object, const char *key);
char *cJSON_tool_get(void *object, const char *key);
int cJSON_tool_get_num(void *object, const char *key);
double cJSON_tool_get_double(void *object, const char *key);
int cJSON_tool_set(void *object, const char *key, const char *value);
int cJSON_tool_set_str(void *object, const char *key, const char *value);
int cJSON_tool_set_num(void *object, const char *key, int value);
int cJSON_tool_set_uint32(void *object, const char *key, uint32_t value);
int cJSON_tool_set_double(void *object, const char *key, double value);
int cJSON_tool_set_bool(void *object, const char *key, bool value);

int cJSON_tool_set_uint64(void *object, const char *key, uint64_t value);
uint64_t cJSON_tool_get_uint64(void *object, const char *key);

int cJSON_tool_remove(void *object, const char *key);
void cJSON_tool_printf(void *object);
char* cJSON_tool_get_data(void *object);
char* cJSON_tool_get_unformatted_data(void *object);
int cJSON_tool_add_item(void *object, const char *key, void *value);
int cJSON_tool_add_item_to_array(void *array, void *value);
int cJSON_tool_add_string_to_array(void *array, char *value);
int cJSON_tool_add_num_to_array(void *array, int value);
int cJSON_tool_add_bool_to_array(void *array, int value);
int cJSON_tool_add_double_to_array(void *array, double value);
/* 0: not found 1: found */
int cJSON_tool_found_key(void *object, const char *key);

int cJSON_tool_get_array_obj(void* object, const char* key, void** array_obj, int capacity_count, int* used);
int cJSON_tool_get_array_count(void* object);
void* cJSON_tool_get_array_item_obj(void* object, int index);
int cJSON_tool_get_array_item_num(void* object, int index);
char* cJSON_tool_get_array_item_string(void* object, int index);
bool cJSON_tool_get_array_item_bool(void* object, int index);
double cJSON_tool_get_array_item_double(void* object, int index);

char* cJSON_tool_get_str_from_value(void* value);  // key:value(string)

int cJSON_tool_obj_is_num(void* object);
int cJSON_tool_obj_is_string(void* object);
int cJSON_tool_obj_is_array(void* object);
int cJSON_tool_obj_is_bool(void* object);
int cJSON_tool_obj_get_value_num(void* object);
char* cJSON_tool_obj_get_value_string(void* object);

void cJSON_tool_printf(void *object);
void cJSON_tool_debug(void* object);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif // _CJSON_TOOL_H
