#ifndef _CJSON_FILE_H_
#define _CJSON_FILE_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

int cJSON_file_get(const char *file, const char *key, char *buf, int buflen, int *used);
int cJSON_file_set(const char *file, const char *key, const char *value);
int cJSON_file_remove(const char *file, const char *key);
void cJSON_file_printf(const char *file);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif // _CJSON_FILE_H_