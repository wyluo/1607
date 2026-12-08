/*
 * iperf, Copyright (c) 2014, 2016, 2017, The Regents of the University of
 * California, through Lawrence Berkeley National Laboratory (subject
 * to receipt of any required approvals from the U.S. Dept. of
 * Energy).  All rights reserved.
 *
 * If you have questions about your rights to use or distribute this
 * software, please contact Berkeley Lab's Technology Transfer
 * Department at TTD@lbl.gov.
 *
 * NOTICE.	This software is owned by the U.S. Department of Energy.
 * As such, the U.S. Government has been granted for itself and others
 * acting on its behalf a paid-up, nonexclusive, irrevocable,
 * worldwide license in the Software to reproduce, prepare derivative
 * works, and perform publicly and display publicly.  Beginning five
 * (5) years after the date permission to assert copyright is obtained
 * from the U.S. Department of Energy, and subject to any subsequent
 * five (5) year renewals, the U.S. Government is granted for itself
 * and others acting on its behalf a paid-up, nonexclusive,
 * irrevocable, worldwide license in the Software to reproduce,
 * prepare derivative works, distribute copies to the public, perform
 * publicly and display publicly, and to permit others to do so.
 *
 * This code is distributed under a BSD style license, see the LICENSE
 * file for complete information.
 */
/* iperf_util.c
 *
 * Iperf utility functions
 *
 */

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdarg.h>
#include <sys/types.h>
#include <time.h>
#include <errno.h>

#include "iperf.h"
#include "iperf_api.h"
#include "hal_timer.h"

/*
 * Read entropy from /dev/urandom
 * Errors are fatal.
 * Returns 0 on success.
 */
int readentropy(void *out, size_t outsize)
{
	return 0;
}


/*
 * Fills buffer with repeating pattern (similar to pattern that used in iperf)
 */
void fill_with_repeating_pattern(void *out, size_t outsize)
{
	size_t i;
	int counter = 0;
	char *buf = (char *)out;

	if (!outsize) return;

	for (i = 0; i < outsize; i++) {
		buf[i] = (char)('0' + counter);
		if (counter >= 9)
			counter = 0;
		else
			counter++;
	}
}



/* is_closed
 *
 * Test if the file descriptor fd is closed.
 *
 * Iperf uses this function to test whether a TCP stream socket
 * is closed, because accepting and denying an invalid connection
 * in iperf_tcp_accept is not considered an error.
 */

int
is_closed(int fd)
{
	struct timeval tv;
	fd_set readset;

	FD_ZERO(&readset);
	FD_SET(fd, &readset);
	tv.tv_sec = 0;
	tv.tv_usec = 0;

	if (select(fd+1, &readset, NULL, NULL, &tv) < 0) {
		if (errno == EBADF)
			return 1;
	}
	return 0;
}

int iperf_os_get_time(struct timeval *tv)
{
	static u32 time_ms = 0;
	static struct timeval tmp_tv = {0};
	u32 del_time_ms = abs(osKernelGetTickCount() - time_ms);
	/* init time_ms and tmp_tv */
	if (time_ms == 0 && tmp_tv.tv_sec == 0 && tmp_tv.tv_usec == 0) {
		time_ms = osKernelGetTickCount();
		tv->tv_sec = time_ms / 1000 ;
		tv->tv_usec = (time_ms % 1000) * 1000;
		tmp_tv.tv_sec = tv->tv_sec;
		tmp_tv.tv_usec = tv->tv_usec;
		return 0;
	}

	/* add delta time */
	tv->tv_sec = tmp_tv.tv_sec + (del_time_ms / 1000);
	tv->tv_usec = tmp_tv.tv_usec + (del_time_ms % 1000) * 1000;
	tv->tv_sec += (tv->tv_usec / 1000000);
	tv->tv_usec = tv->tv_usec % 1000000;
	tmp_tv.tv_sec = tv->tv_sec;
	tmp_tv.tv_usec = tv->tv_usec;
	time_ms = osKernelGetTickCount();
	//printf("%s %d %d\n\r", __func__, (int)tv->tv_sec, (int)tv->tv_usec);
	return 0;
}

int client_stays_silent_detect(int *new_round, int select_ret, void *ctx)
{
	uint32_t now, inv;
	int silent = 0;
	struct iperf_test *test = (struct iperf_test *)ctx;

	if (select_ret == 0) {
		// Assume OS Tick = 1ms
		now = osKernelGetTickCount();
		if (*new_round == 1) {
			test->last = now;
			*new_round = 0;
		}
		inv = now - test->last;
		if (inv > 14800) {
			// Receive nothing in 15s
			silent = 1;
			test->total_inv = 0;
		} else if (inv > 800) {
			// Receive nothing in 1s(200 ms margin for timing inaccuracies)
			test->total_inv += inv;
			// Receive nothing in continuous 15s
			if (test->total_inv > 14800) {
				silent = 1;
				test->total_inv = 0;
			}
		}
		test->last = now;
	} else {
		test->total_inv = 0;
		test->last = osKernelGetTickCount();
	}

	return silent;
}

double
timeval_to_double(struct timeval * tv)
{
	double d;

	d = tv->tv_sec + tv->tv_usec / 1000000;

	return d;
}

int
timeval_equals(struct timeval * tv0, struct timeval * tv1)
{
	if ( tv0->tv_sec == tv1->tv_sec && tv0->tv_usec == tv1->tv_usec )
		return 1;
	else
		return 0;
}

double
timeval_diff(struct timeval * tv0, struct timeval * tv1)
{
	double time1, time2;

	time1 = tv0->tv_sec + (tv0->tv_usec / 1000000.0);
	time2 = tv1->tv_sec + (tv1->tv_usec / 1000000.0);

	time1 = time1 - time2;
	if (time1 < 0)
		time1 = -time1;
	return time1;
}


const char *
get_optional_features(void)
{
	static char features[1024];
	unsigned int numfeatures = 0;

	snprintf(features, sizeof(features), "Optional features available: ");

	if (numfeatures == 0) {
		strncat(features, "None",
			sizeof(features) - strlen(features) - 1);
	}

	return features;
}

