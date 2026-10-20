
#include "defs.h"

// #include <dirent.h>
// #include <errno.h>
// #include <sys/stat.h>
// #include <sys/types.h>
// #include <fcntl.h>
// #include <stdint.h>
// #include <stdbool.h>
// #include <stdio.h>
// #include <string.h>
// #include <unistd.h>

int test_dir(int argc, char* argv[]) {

    char* path = NULL;
    if(argc < 2){
        path = "/emmc1";
    } else {
        path = argv[1];
    }

    DIR *dir;
    struct dirent *dp;
    if ((dir = opendir(path)) == NULL) {
        printf("opendir %s failed, %s\n", path, strerror(errno));
        return -1;
    }
    while ((dp = readdir(dir)) != NULL) {
        if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0) {
            continue;
        }
        struct stat st_buf = {0};
        char realpath[265];
        snprintf(realpath, sizeof(realpath), "%s/%s", path, dp->d_name);
        if (stat(realpath, &st_buf) != 0) {
            printf("can not access %s\n", realpath);
            closedir(dir);
            return -1;
        }

        if ((st_buf.st_mode & S_IFMT) == S_IFDIR) {
            printf("DIR %s\n", realpath);
        } else {
            printf("FILE %s, %ld bytes\n", realpath, st_buf.st_size);
        }
    }
    closedir(dir);
    return 0;
}

int test_readfile(int argc, char* argv[]) {
    FILE *fp = fopen("/emmc1/web_test.txt","r");
    char buf[100] = {0};
    int ret = fread(buf,1,sizeof(buf),fp);
    if(ret <= 0){ printf("read fail\n"); return -1; }
    printf("buflen,%d buf :%s\n",ret, buf);
    fclose(fp);
    return 0;
}

static char buf[512] = {0};
int test_writefile(int argc, char* argv[]) {
    int i;
    for(i = 0;i < sizeof(buf); i++) {
        buf[i] = i % 0xff;
    }
    FILE *fp = fopen("/emmc1/web_test.txt","w");
    for(i = 0;i < 16 * 1000; i++){
        printf("i %d\n",i);
        int ret = fwrite(buf,1,sizeof(buf),fp);
        if(ret != sizeof("test")){
            printf("fwrite error");
            ret = -1;
            break;
        }
        osDelay(10);
    }
    fclose(fp);
    return 0;
}

int test_stat(int argc, char* argv[]) {
    char *path = NULL;
    if(argc < 2){
        path = "/emmc1";
    } else {
        path = argv[1];
    }

    struct stat st_buf = {0};
    int ret = stat(path, &st_buf);
    if(ret < 0){ printf("stat fail,path %s",path); }
    return ret;
}

int test_mkdir(int argc, char* argv[]) {
    char *path = "/emmc1/test_dir";
    int ret = mkdir(path, 0755);
    if(ret < 0){ printf("mkdir fail,path %s",path); }
    return ret;
}

int test_get_path_info(int argc, char* argv[]) {
    // struct conn cn;
    // memset(&cn, 0, sizeof(cn));
    // struct conn *c = &cn;

    // int ret = get_path_info(c, path, &st);

    return 0;
}