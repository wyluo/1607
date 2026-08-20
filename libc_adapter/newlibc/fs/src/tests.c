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

#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <malloc.h>
#include <string.h>

static char buf[256] = {0};
int fs_tests(void)
{
    printf("%s \t ===========<mount test>============ \r\n",__FUNCTION__);
    int ret = mount();
    if (ret < 0)
    {
        printf("%s \t mount failed\r\n",__FUNCTION__);
        return -1;
    }


    printf("%s \t ===========<openfile ca.crt test>============ \r\n",__FUNCTION__);
    FILE *file = fopen ("/ca.crt","r");
    if (file == NULL)
    {
        printf("%s \t fopen failed \r\n",__FUNCTION__);
        return -1;
    }
    printf("%s \t fopen /ca.crt success! fd:%d \r\n",__FUNCTION__,file->_file);

    printf("%s \t ===========<openfile test_suite_aes.cbc.datax test>============ \r\n",__FUNCTION__);
    FILE *file1 = fopen ("/test_suite_aes.cbc.datax","r");
    if (file1 == NULL)
    {
        printf("%s \t fopen failed \r\n",__FUNCTION__);
        return -1;
    }
    printf("%s \t fopen  /test_suite_aes.cbc.datax success! fd:%d \r\n",__FUNCTION__,file->_file);

    printf("%s \t ===========<fstat ca.crt test>============ \r\n",__FUNCTION__);
    struct stat *__sbuf = malloc(sizeof(struct stat));
    memset(__sbuf, 0, sizeof(struct stat));
    fstat(file->_file ,__sbuf);
    printf("%s \t file->_file:%d fstat ca.crt __sbuf.st_size:%ld \r\n",__FUNCTION__, file->_file, __sbuf->st_size);

    printf("%s \t ===========<stat ca.crt test>============ \r\n",__FUNCTION__);
    memset(__sbuf, 0, sizeof(struct stat));
    stat("/ca.crt",__sbuf);
    printf("%s \t stat ca.crt __sbuf.st_size:%ld \r\n",__FUNCTION__, __sbuf->st_size);


    printf("%s \t ===========<fstat test_suite_aes.cbc.datax test>============ \r\n",__FUNCTION__);
    memset(__sbuf, 0, sizeof(struct stat));
    fstat(file1->_file ,__sbuf);
    printf("%s \t file1->_file:%d fstat test_suite_aes.cbc.datax __sbuf.st_size:%ld \r\n",__FUNCTION__, file1->_file, __sbuf->st_size);

    printf("%s \t ===========<stat test_suite_aes.cbc.datax test>============ \r\n",__FUNCTION__);
    memset(__sbuf, 0, sizeof(struct stat));
    stat("/test_suite_aes.cbc.datax",__sbuf);
    printf("%s \t stat test_suite_aes.cbc.datax __sbuf.st_size:%ld \r\n",__FUNCTION__, __sbuf->st_size);

    printf("%s \t ===========<fread ca.crt test>============ \r\n",__FUNCTION__);
    int index = 0;
    while (index < __sbuf->st_size)
    {
        memset(buf, 0 , sizeof(buf));
        size_t buf_count = fread (buf, sizeof(buf)-1, 1, file);

        if (buf_count < 0)
        {
            printf("\r\n%s \t fread failed \r\n",__FUNCTION__);
            break;
        }
        // printf("\r\n%s \t index:%d", __FUNCTION__, index);
        index = index + strlen(buf);
        // printf(" fread strlen(buf):%d index add to %d \r\n", strlen(buf), index);

        printf("%s", buf);
        if (buf_count == 0)
        {
            printf("\r\n%s \t fread ca.crt over \r\n",__FUNCTION__);
            break;
        }
    }

    printf("%s \t ===========<fread test_suite_aes.cbc.datax test>============ \r\n",__FUNCTION__);
    index = 0;
    while (index < __sbuf->st_size)
    {
        memset(buf, 0 , sizeof(buf));
        size_t buf_count = fread (buf, sizeof(buf)-1, 1, file1);

        if (buf_count < 0)
        {
            printf("\r\n%s \t fread failed \r\n",__FUNCTION__);
            break;
        }
        // printf("\r\n%s \t index:%d", __FUNCTION__, index);
        index = index + strlen(buf);
        // printf(" fread strlen(buf):%d index add to %d \r\n", strlen(buf), index);

        // printf("%s", buf);
        if (buf_count == 0)
        {
            printf("\r\n%s \t fread test_suite_aes.cbc.datax over \r\n",__FUNCTION__);
            break;
        }
    }

    free(__sbuf);
    printf("\r\n%s \t ===========<fclose /ca.crt test>============ \r\n",__FUNCTION__);
    fclose(file);

    printf("\r\n%s \t ===========<fclose /test_suite_aes.cbc.datax test>============ \r\n",__FUNCTION__);
    fclose(file1);

    printf("\r\n%s \t ===========<opendir / test>============ \r\n",__FUNCTION__);
    DIR	*dir = opendir("/");
    if (dir == NULL)
    {
        printf("%s \t opendir failed \r\n",__FUNCTION__);
        return -1;
    }

    printf("\r\n%s \t ===========<opendir / test1>============ \r\n",__FUNCTION__);
    DIR	*dir1 = opendir("/");
    if (dir == NULL)
    {
        printf("%s \t opendir1 failed \r\n",__FUNCTION__);
        return -1;
    }

    printf("\r\n%s \t ===========<readdir dir test>============ \r\n",__FUNCTION__);
    struct dirent *dirent = readdir (dir);
    if (dirent != NULL)
        printf("%s \t dirent d_name:%s \r\n",__FUNCTION__, dirent->d_name);

    printf("\r\n%s \t ===========<readdir dir1 test>============ \r\n",__FUNCTION__);
    struct dirent *dirent1 = readdir (dir1);
    if (dirent1 != NULL)
        printf("%s \t dirent d_name:%s \r\n",__FUNCTION__, dirent->d_name);

    printf("\r\n%s \t ===========<closedir dir test>============ \r\n",__FUNCTION__);
    closedir(dir);

    printf("\r\n%s \t ===========<closedir dir1  test>============ \r\n",__FUNCTION__);
    closedir(dir1);
    return 0;
}