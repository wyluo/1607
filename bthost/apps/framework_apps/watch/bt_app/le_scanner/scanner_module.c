#define LOG_TAG "scanner_cmd"
#include <bt.h>
#include <string.h>
#include "bt_utils/bt_logger.h"
#include "bt_module.h"
#include "scanner.h"


bool scan_cmd_filter_name(int argc, char** argv)
{

    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }
    scanner_filter_name(argv[0]);
    return true;
}

static bt_app_cmd_t g_server_cmds[] =
{
    {"filter_name", scan_cmd_filter_name, "filter_name <name>"},
};

static bool scanner_process_cmd(int argc, char** argv)
{
    if (argc < 1)
    {
        LOG_E("Invalid Parhrpc");
        return false;
    }
    for (int i = 0; i < sizeof(g_server_cmds)/sizeof(g_server_cmds[0]); i++)
    {
        if (strlen(g_server_cmds[i].name) == strlen(argv[0]) && strncmp(g_server_cmds[i].name, argv[0], strlen(argv[0])) == 0)
        {
            if (g_server_cmds[i].cmd)
            {
                g_server_cmds[i].cmd(argc - 1, &argv[1]);
                return true;
            }
        }
    }
    return false;
}

bt_module_t scanner_module =
{
    .name = "scan",
    .init = scanner_init,
    .cleanup = NULL,
    .process_cmd = scanner_process_cmd,
};