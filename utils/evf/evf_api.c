/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#include "evf.h"
#include "evf_api.h"
#include <string.h>
//
int evf_api_prepare(const char *__filename, void *priv){
	return evf_prepare(__filename, priv);
}
void *evf_api_fopen(const char *__filename, const char *__modes){
	return evf_fopen(__filename, __modes);
}
int evf_api_fclose(void *__stream){
	return evf_fclose((evfile_t *)__stream);
}
size_t evf_api_fread(void *__ptr, size_t __size, size_t __n, void * __stream){
	return evf_fread(__ptr,__size,__n,(evfile_t *)__stream);
}
int evf_api_fseek(void *__stream, long int __off, int __whence){
	return evf_fseek((evfile_t *)__stream, __off, __whence);
}
size_t evf_api_fwrite(const void *ptr, size_t size, size_t nmemb, void *__stream){
	return evf_fwrite(ptr,size,nmemb,(evfile_t *)__stream);
}
long evf_api_ftell(void *__stream){
	return evf_ftell((evfile_t *)__stream);
}
int evf_api_feof(void *__stream){
	return evf_feof((evfile_t *)__stream);
}
int evf_api_ferror(void *__stream){
	return evf_ferror((evfile_t *)__stream);
}

size_t evf_api_fget(void *__ptr, size_t __size, size_t __n, void * __stream){
	return evf_fget(__ptr,__size,__n,(evfile_t *)__stream);
}
long evf_api_flength(void *__stream){
	return evf_flength((evfile_t *)__stream);
}
unsigned int evf_api_foffset(void *__stream){
	return evf_foffset((evfile_t *)__stream);
}
#if 0
const char *evf_api_fname(void *__stream){
	return evf_fname((evfile_t *)__stream);
}
#endif
/* Open a directory */
#if FOLDER_OPS
#include "ff.h"
int evf_api_opendir (evf_dir_t* dp, const char* path0){
	const char* path = strchr(path0,':');///skip path prefix
	if(path)path+=1;
	else path = path0;
	return (int)f_opendir((DIR*)dp,path);
}
/* Close an open directory */
int evf_api_closedir (evf_dir_t* dp){	
	return (int)f_closedir((DIR*)dp);
}
/* Read a directory item */
int evf_api_readdir (evf_dir_t* dp, evf_file_t* fno){		
	FILINFO* info = (FILINFO*)fno;
	fno->altname = info->altname;
	fno->fname = info->fname;
	return (int)f_readdir((DIR*)dp,info);	
}
/* Find first file */
int evf_api_findfirst (evf_dir_t* dp, evf_file_t* fno, const char* path0, const char* pattern){
	const char* path = strchr(path0,':');///skip path prefix
	if(path)path+=1;
	else path = path0;
	FILINFO* info = (FILINFO*)fno;
	fno->altname = info->altname;
	fno->fname = info->fname;
	FRESULT res;

	res = f_opendir((DIR*)dp, (const TCHAR*)path);		/* Open the target directory */
	if (res == FR_OK) {
		res = f_readdir((DIR*)dp, info);	/* Find the first item */
	}
	return (int)res;
}
/* Find next file */
int evf_api_findnext (evf_dir_t* dp, evf_file_t* fno){
	FILINFO* info = (FILINFO*)fno;
	fno->altname = info->altname;
	fno->fname = info->fname;
	return (int)f_readdir((DIR*)dp,(FILINFO*)fno);
}
/* Create a sub directory */
int evf_api_mkdir (const char* path0){
	const char* path = strchr(path0,':');///skip path prefix
	if(path)path+=1;
	else path = path0;	
	///
	int rst = (int)f_mkdir(path);
	printf("mkdir(%s)=>%d\n",path,rst);
	return rst;
}
#endif
#if 0
void scanf_folder(const char* lpPath, int(*cb)(const char* fname));
void create_folder(const char* lp);
static int test_folder_scan_cb(const char* filename)
{
	printf("scan... %s\r\n",filename);
	return 0;
}
void folder_api_test(void)
{
	printf("%s...\r\n",__func__);
	//evf_dir_t dir={0};
	//evf_api_opendir(&dir , "/");
	create_folder("dir_test");
	//evf_api_closedir(&dir);
	scanf_folder("/",test_folder_scan_cb);
}#endif
