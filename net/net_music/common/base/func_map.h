#ifndef _FUNC_MAP_H_
#define _FUNC_MAP_H_

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

typedef struct {
    const char* name;
    char* desc;
    int level;
    int (*func)(int argc, char* argv[]);
} map_func_item_t; 

typedef void (*do_func_async_finish_callback)(void *param);

#define MAP_FUNC_ITEM_DEF_START(func_name)  \
    map_func_item_t* func_name() {          \
        static map_func_item_t map[64];     \
        static int item_index = 0;          \
        if (item_index == 0) {              \
            memset(map, 0, sizeof(map));

#define MAP_FUNC_ITEM_SET(f, d) map[item_index].name=#f;map[item_index].func=f;map[item_index].desc=d;item_index++
#define MAP_FUNC_ITEM_DEF_END MAP_FUNC_ITEM_SET(NULL, "");}return map;}
#define MAP_FUNC_ITEM_DEF(f, d) extern int f(int argc, char* argv[]);MAP_FUNC_ITEM_SET(f, d);
#define MAP_FUNC_ITEM_SET_LEVEL(f, d, lv) map[item_index].name=#f;map[item_index].func=f;map[item_index].desc=d;map[item_index].level=lv;item_index++
#define MAP_FUNC_ITEM_DEF_LEVEL(f, d, lv) extern int f(int argc, char* argv[]);MAP_FUNC_ITEM_SET_LEVEL(f, d, lv);

#define MAP_FUNC_LEVEL_BASE 0

void show_map_func_help(map_func_item_t* map);
int find_func(map_func_item_t* map, int filter, char* target_str);
int do_func(map_func_item_t* map, int filter, char* param, int argc, char* argv[]);
int do_func_async(map_func_item_t* map, int argc, char* argv[]);
int do_func_async_stack(map_func_item_t* map, int argc, char* argv[], int stack_size);
int do_func_async_stack_callback(map_func_item_t* map, int argc, char* argv[], int stack_size, do_func_async_finish_callback callback, void *param);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif // _FUNC_MAP_H_