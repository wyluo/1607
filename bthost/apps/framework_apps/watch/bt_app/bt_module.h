#ifndef __BT_MODULE_H__
#define __BT_MODULE_H__

#include <bt.h>

typedef bool (*bt_module_init)(bt_instance_t* inst);

typedef void (*bt_module_cleanup)(void);

typedef bool (*bt_app_cmd)(int argc, char** argv);

typedef struct
{
    const char* name;
    bt_app_cmd cmd;
    const char* help;
} bt_app_cmd_t;

typedef struct
{
    const char*         name;
    bt_module_init      init;
    bt_module_cleanup   cleanup;
    bt_app_cmd          process_cmd;
} bt_module_t;


bt_instance_t* module_get_instance();


#endif //__BT_MODULE_H__