#ifndef _FUNC_MAP_ENV_H_
#define _FUNC_MAP_ENV_H_

int func_map_env_init();
int func_map_env_is_running();
int func_map_env_stop(int argc, char* argv[]);
void func_map_env_set_running();

#endif  // _FUNC_MAP_ENV_H_