#ifndef _VFILE_MAP_H_
#define _VFILE_MAP_H_

#ifdef __cplusplus
extern "C" {
#endif

#define bin_arr(name) static const char name##_arr[] = { name }
#define vfile_map_item(name) {#name, sizeof(name##_arr), name##_arr}

#define VFILE_MAPS_GOLBAL_MAP_ID 0

int vfile_map_is_in_maps(void* in_map);

int vfile_map_get_file_num(void* in_map);
int vfile_map_get_file_num_by_id(int map_id);
int vfile_map_get_map_id(void* in_map);
int vfile_map_get_file_id(const char* file_name, int map_id);
void* vfile_map_get_file(int map_id, int file_id);
int vfile_map_find_file(const char* file_name, int* out_map_id, int* out_file_id);

int vfile_map_insert_map(void* in_map);
void vfile_map_remove_map(void* in_map);

#ifdef __cplusplus
}
#endif

#endif /* _VFILE_MAP_H_ */