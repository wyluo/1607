#include <stdio.h>
#include <string.h>
#include "cJSON.h"
#include "hal_trace.h"
#include "cJSON_tool.h"

#ifndef CHECK_RET_BREAK
#define eprt(fmt, args...) TRACE(0, "Err:" fmt, ##args);
#define wprt(fmt, args...) TRACE(0, "Wrn:" fmt, ##args);
#define iprt(fmt, args...) TRACE(0, fmt, ##args);
#define dprt(fmt, args...) TRACE(0, fmt, ##args);
#define CHECK_RET_BREAK(cond, fmt, args...) if(cond){ eprt(fmt, ##args); break;}
#define CHECK_RET_BREAK_I(cond, fmt, args...) if(cond){ iprt(fmt, ##args); break;}
#define CHECK_RET_RETURN(cond, ret, fmt, args...) if(cond){ eprt(fmt, ##args); return ret;}
#define CHECK_RET_RETURN_NULL(cond, fmt, args...) if(cond){ eprt(fmt, ##args); return;}
#endif

//打印
void cJSON_tool_printf(void *object)
{
    CHECK_RET_RETURN_NULL(object == NULL, "input null object");
    char *out = cJSON_Print((cJSON *)object);
    int len = (int)strlen(out);
    int i = 0;
    do {
        printf("%64.64s", out + (i * 64));
        i = i + 1;
        len = len - 64;
    } while (len > 0);
    printf("\n");
    cJSON_free(out);
}

//创建
void *cJSON_tool_create()
{
    void *target = NULL;
    target = (void *)cJSON_CreateObject();
    return target;
}

//销毁
void cJSON_tool_destroy(void *object)
{
    CHECK_RET_RETURN_NULL(object == NULL, "input null object");
    cJSON_Delete((cJSON *)object);
}

//获取1
char *cJSON_tool_get(void *object, const char *key)
{
    CHECK_RET_RETURN(object == NULL, NULL, "input null object");
    CHECK_RET_RETURN(key == NULL, NULL, "input null key");
    cJSON *target = NULL;
    target = cJSON_GetObjectItem((cJSON *)object, key);
    if (target != NULL && cJSON_IsString(target) == true) {
        return target->valuestring;
    } else {
        return NULL;
    }
}

int cJSON_tool_get_num(void *object, const char *key) {
    CHECK_RET_RETURN(object == NULL, NULL, "input null object");
    CHECK_RET_RETURN(key == NULL, NULL, "input null key");
    cJSON* value = cJSON_GetObjectItem(object, key);
    CHECK_RET_RETURN(!value, -1, "cJSON_GetObjectItem");
    return cJSON_GetNumberValue(value);
}

/*
//获取2
int cJSON_tool_get_2(void *object, const char *key, char **value)
{
    CHECK_RET_RETURN(object == NULL, -1, "input null object");
    CHECK_RET_RETURN(key == NULL, -1, "input null key");
    CHECK_RET_RETURN(value == NULL, -1, "input null value");
    cJSON *target = NULL;
    target = cJSON_GetObjectItem((cJSON *)object, key);
    if (target != NULL && cJSON_IsString(target) == true) {
        *value = target->valuestring;
    } else {
        *value = NULL;
    }
    return 0;
}
*/

//设置
int cJSON_tool_set(void *object, const char *key, const char *value)
{
    CHECK_RET_RETURN(object == NULL, -1, "input null object");
    CHECK_RET_RETURN(key == NULL, -1, "input null key");
    CHECK_RET_RETURN(value == NULL, -1, "input null value");
    cJSON *target = NULL;
    target = cJSON_GetObjectItem((cJSON *)object, key);
    //没有符合的目标，需要创建
    if (target == NULL) {
        cJSON_AddItemToObject(object, key, cJSON_CreateString(value));
    }
    //有符合的目标，需要设置
    else {
        cJSON_SetValuestring(target, value);
    }
    return 0;
}

//设置字符串
int cJSON_tool_set_str(void *object, const char *key, const char *value)
{
    CHECK_RET_RETURN(object == NULL, -1, "input null object");
    CHECK_RET_RETURN(key == NULL, -1, "input null key");
    CHECK_RET_RETURN(value == NULL, -1, "input null value");
    cJSON *target = NULL;
    target = cJSON_GetObjectItem((cJSON *)object, key);
    //没有符合的目标，需要创建
    if (target == NULL) {
        cJSON_AddItemToObject(object, key, cJSON_CreateString(value));
    }
    //有符合的目标，需要设置
    else {
        cJSON_SetValuestring(target, value);
    }
    return 0;
}

int cJSON_tool_set_num(void *object, const char *key, int value) {
    CHECK_RET_RETURN(object == NULL, -1, "input null object");
    CHECK_RET_RETURN(key == NULL, -1, "input null key");
    cJSON *target = NULL;
    target = cJSON_GetObjectItem((cJSON *)object, key);
    //没有符合的目标，需要创建
    if (target == NULL) {
        cJSON_AddItemToObject(object, key, cJSON_CreateNumber((double)value));
    }
    //有符合的目标，需要设置
    else {
        cJSON_SetNumberValue(target, value);
    }
    return 0;    
}

//设置数字
int cJSON_tool_set_double(void *object, const char *key, double value)
{
    CHECK_RET_RETURN(object == NULL, -1, "input null object");
    CHECK_RET_RETURN(key == NULL, -1, "input null key");
    cJSON *target = NULL;
    target = cJSON_GetObjectItem((cJSON *)object, key);
    //没有符合的目标，需要创建
    if (target == NULL) {
        cJSON_AddItemToObject(object, key, cJSON_CreateNumber(value));
    }
    //有符合的目标，需要设置
    else {
        cJSON_SetNumberValue(target, value);
    }
    return 0;
}

int cJSON_tool_set_bool(void *object, const char *key, bool value)
{
    CHECK_RET_RETURN(object == NULL, -1, "input null object");
    CHECK_RET_RETURN(key == NULL, -1, "input null key");
    cJSON *target = NULL;
    target = cJSON_GetObjectItem((cJSON *)object, key);
    if (target == NULL) {
        cJSON_AddItemToObject(object, key, cJSON_CreateBool(value));
    }
    else {
        cJSON_SetBoolValue(target, value);
    }
    return 0;
}

//删除
int cJSON_tool_remove(void *object, const char *key)
{
    CHECK_RET_RETURN(object == NULL, -1, "input null object");
    CHECK_RET_RETURN(key == NULL, -1, "input null key");
    cJSON_DeleteItemFromObjectCaseSensitive((cJSON *)object, key);
    return 0;
}
