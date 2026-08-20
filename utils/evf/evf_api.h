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

#ifndef __EVFS_API_H__
#define __EVFS_API_H__

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif


// API
int evf_api_prepare(const char *__filename, void *priv);
void *evf_api_fopen(const char *__filename, const char *__modes);
int evf_api_fclose(void *__stream);
size_t evf_api_fread(void *__ptr, size_t __size, size_t __n, void * __stream);
int evf_api_fseek(void *__stream, long int __off, int __whence);
size_t evf_api_fwrite(const void *ptr, size_t size, size_t nmemb, void *__stream);
long evf_api_ftell(void *__stream);
int evf_api_feof(void *__stream);
int evf_api_ferror(void *__stream);

size_t evf_api_fget(void *__ptr, size_t __size, size_t __n, void * __stream);
long evf_api_flength(void *__stream);
unsigned int evf_api_foffset(void *__stream);
const char *evf_api_fname(void *__stream);


enum{
	FILE_ATTR_RDO= 0x01,	/* Read only */
	FILE_ATTR_HID= 0x02,	/* Hidden */
	FILE_ATTR_SYS= 0x04,	/* System */
	FILE_ATTR_DIR= 0x10,	/* Directory */
	FILE_ATTR_ARC= 0x20,	/* Archive */
};
/**folder**/
typedef struct {
	uint32_t fsize;			/* File size */
	uint16_t fdate;			/* Modified date */
	uint16_t ftime;			/* Modified time */
	uint8_t	fattrib;		/* File attribute */
	char buff[512-1];
	const char* altname;	/* Altenative file name */
	const char* fname;		/* Primary file name */
} evf_file_t;
typedef struct{
	uint32_t buf[16];
}evf_dir_t;
int evf_api_opendir (evf_dir_t* dir, const char* path); 					/* Open a directory */
int evf_api_closedir (evf_dir_t* dp);										/* Close an open directory */
int evf_api_readdir (evf_dir_t* dp, evf_file_t* fno);							/* Read a directory item */
int evf_api_findfirst (evf_dir_t* dp, evf_file_t* fno, const char* path, const char* pattern);	/* Find first file */
int evf_api_findnext (evf_dir_t* dp, evf_file_t* fno); 						/* Find next file */
int evf_api_mkdir (const char* path);								/* Create a sub directory */



#ifdef __cplusplus
} // extern "C"
#endif

#endif // __EVFS_H__
