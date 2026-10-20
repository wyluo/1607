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

#include "net_defs.h"

#define LIBC_MEMCPY 0
#if 1
void *__RX_CODE mymemcpy(void *dst, const void *src, size_t num)
{
#if LIBC_MEMCPY
	return memcpy(dst, src, num);
#endif
	int offset1 = (4 - ((uint32)dst & 3)) & 3;
	int offset2 = (4 - ((uint32)src & 3)) & 3;

	if (offset1 != offset2)
		return memcpy(dst, src, num);

	int wordnum = num > offset1 ? (num - offset1) / 8 : 0;
	int slice = num > offset1 ? (num - offset1) % 8 : 0;
	char *pdst = (char *)dst;
	char *psrc = (char *)src;
	long long *pintsrc;
	long long *pintdst;

	while (offset1--)
		*pdst++ = *psrc++;
	pintdst = (long long *)pdst;
	pintsrc = (long long *)psrc;
	while (wordnum--)
		*pintdst++ = *pintsrc++;
	pdst = (char *)pintdst;
	psrc = (char *)pintsrc;
	while (slice--)
		*pdst++ = *psrc++;

	return dst;
}
#elif 0
void *__RX_CODE mymemcpy(void *dst, const void *src, size_t num)
{
#if LIBC_MEMCPY
	return memcpy(dst, src, num);
#endif
	int offset1 = (4 - (uint32)dst & 3) & 3;
	int offset2 = (4 - (uint32)src & 3) & 3;

	if (offset1 != offset2)
		return memcpy(dst, src, num);

	int wordnum = num > offset1 ? (num - offset1) / 4 : 0;
	int slice = num > offset1 ? (num - offset1) % 4 : 0;
	char *pdst = (char *)dst;
	char *psrc = (char *)src;
	int *pintsrc;
	int *pintdst;

	while (offset1--)
		*pdst++ = *psrc++;
	pintdst = (int *)pdst;
	pintsrc = (int *)psrc;
	while (wordnum--)
		*pintdst++ = *pintsrc++;
	pdst = (char *)pintdst;
	psrc = (char *)pintsrc;
	while (slice--)
		*pdst++ = *psrc++;

	return dst;
}
#else
void *__RX_CODE mymemcpy(void *dst, const void *src, size_t num)
{
#if LIBC_MEMCPY
	return memcpy(dst, src, num);
#endif
	int   blocknum, wordnum, slice;
	int   *pintsrc, *pintdst;
	char  *pdst = (char *)dst;
	char  *psrc = (char *)src;
	int   offset1 = (uint32)dst & 3;
	int   offset2 = (uint32)src & 3;

	if (offset1 != offset2)
		return memcpy(dst, src, num);

	offset1      = (4 - offset1) & 3;
	slice        = (num - offset1) & 3;
	if (num < 4) {
		blocknum = wordnum = 0;
	} else if (num < 16) {
		blocknum = 0;
		wordnum  = (num - offset1) >> 2;
	} else {
		blocknum = (num - offset1) >> 4;
		wordnum  = (num - offset1 - blocknum * 16) >> 2;
	}

	while (offset1--)
		*pdst++ = *psrc++;
	pintdst = (int *)pdst;
	pintsrc = (int *)psrc;
	while (blocknum--) {
		*pintdst++ = *pintsrc++;
		*pintdst++ = *pintsrc++;
		*pintdst++ = *pintsrc++;
		*pintdst++ = *pintsrc++;
	}
	while (wordnum--)
		*pintdst++ = *pintsrc++;
	pdst = (char *)pintdst;
	psrc = (char *)pintsrc;
	while (slice--)
		*pdst++ = *psrc++;

	return dst;
}
#endif
