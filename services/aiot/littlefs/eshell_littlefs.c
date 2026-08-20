/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */


#include "lfs_vfs.h"
#include "eshell.h"

static void do_mount(int argc, char *argv[])
{
    lfs_vfs_mount();
}


void do_list_all(int argc, char **argv)
{
    if(argc < 2)
    {
        eshell_putstring("Usage:\t ll <file_path> \n");
        return;
    }
    char *path = argv[1];
    char f_type = '-';

    struct lfs_info var_stat;
    if(lfs_vfs_stat(path,&var_stat) == 0)
    {
        if(var_stat.type & LFS_TYPE_REG)
        {
            eshell_putstring("%s\n",path);
        }
        else
        {
            void *dir_ptr = lfs_vfs_opendir(path);
            if(dir_ptr != NULL)
            {
                struct lfs_info info;
                while(lfs_vfs_readdir(dir_ptr,&info) > 0)
                {
                    char f_path[128]={0};
                    memcpy(f_path, path, strlen(path));
                    f_path[strlen(path)] = '/';
                    memcpy(&f_path[strlen(path)+1], info.name, strlen(info.name));
                    struct lfs_info var_sub_stat;
                    if(lfs_vfs_stat(f_path,&var_sub_stat) == 0)
                    {
                            switch(var_sub_stat.type){
                                case LFS_TYPE_DIR :
                                    f_type = 'd';
                                    break;
                                case LFS_TYPE_REG :
                                    f_type = '-';
                                    break;
                            }
                            eshell_putstring("%s%c \n",info.name,(f_type == 'd')?'/':' ');
                    }
                    lfs_vfs_closedir(dir_ptr);
                }
            }
        }
    }
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_FILESYSTEM, "mount", "mount file system", do_mount);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_FILESYSTEM, "ll", "list all files and dirs", do_list_all);
