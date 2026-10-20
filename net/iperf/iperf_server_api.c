/*
 * iperf, Copyright (c) 2014, 2015, 2016, 2017, The Regents of the University of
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
/* iperf_server_api.c: Functions to be used by an iperf server
*/

#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sched.h>
#include <setjmp.h>

#include "iperf.h"
#include "iperf_api.h"
#include "iperf_udp.h"
#include "iperf_tcp.h"
#include "iperf_util.h"
#include "timer.h"
#include "net.h"
#include "units.h"
#include "iperf_util.h"
#include "iperf_locale.h"


int
iperf_server_init(struct iperf_test *test)
{

	iperf_printf("-----------------------------------------------------------");
	iperf_printf("Server listening on %s, %s port %d",
		test->bind_address?test->bind_address:"local",
		test->protocol->id==Pudp?"UDP":"TCP", test->server_port);

	iperf_printf("-----------------------------------------------------------");

	FD_ZERO(&test->read_set);
	FD_ZERO(&test->write_set);

	return 0;
}


/**************************************************************************/
int
iperf_handle_message_server(struct iperf_test *test)
{
	return 0;
}

static void
server_stats_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;

	if (test->done)
		return;
	if (test->stats_callback)
		test->stats_callback(test);
}

static void
server_reporter_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;

	if (test->done)
		return;
	if (test->reporter_callback)
		test->reporter_callback(test);
}

static int
create_server_timers(struct iperf_test * test)
{
	struct timeval now;
	TimerClientData cd;

	if (iperf_os_get_time(&now) < 0) {
		i_errno = IEINITTEST;
		return -1;
	}
	cd.p = test;
	test->timer = test->stats_timer = test->reporter_timer = NULL;

	test->stats_timer = test->reporter_timer = NULL;
	if (test->stats_interval != 0) {
		test->stats_timer = tmr_create(&now, server_stats_timer_proc, cd, (int64_t)(test->stats_interval * SEC_TO_US), 1);
		if (test->stats_timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}
	if (test->reporter_interval != 0) {
		test->reporter_timer = tmr_create(&now, server_reporter_timer_proc, cd, (int64_t)(test->reporter_interval * SEC_TO_US), 1);
		if (test->reporter_timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}
	return 0;
}

static void
server_omit_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;

	test->omit_timer = NULL;
	test->omitting = 0;
	iperf_reset_stats(test);
	if (test->verbose && test->reporter_interval == 0)
		iperf_printf(report_omit_done);

	/* Reset the timers. */
	if (test->stats_timer != NULL)
		tmr_reset(nowP, test->stats_timer);
	if (test->reporter_timer != NULL)
		tmr_reset(nowP, test->reporter_timer);
}

static int
create_server_omit_timer(struct iperf_test * test)
{
	struct timeval now;
	TimerClientData cd;

	if (test->omit == 0) {
		test->omit_timer = NULL;
		test->omitting = 0;
	} else {
		if (iperf_os_get_time(&now) < 0) {
			i_errno = IEINITTEST;
			return -1;
		}
		test->omitting = 1;
		cd.p = test;
		test->omit_timer = tmr_create(&now, server_omit_timer_proc, cd, test->omit * SEC_TO_US, 0);
		if (test->omit_timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}

	return 0;
}

static void
cleanup_server(struct iperf_test *test)
{

	/* Cancel any remaining timers. */
	if (test->stats_timer != NULL) {
		tmr_cancel(test->stats_timer);
		test->stats_timer = NULL;
	}
	if (test->reporter_timer != NULL) {
		tmr_cancel(test->reporter_timer);
		test->reporter_timer = NULL;
	}
	if (test->omit_timer != NULL) {
		tmr_cancel(test->omit_timer);
		test->omit_timer = NULL;
	}

	if (test->timer != NULL) {
		tmr_cancel(test->timer);
		test->timer = NULL;
	}
}

int
iperf_accept(struct iperf_test *test)
{
	int s;
//	signed char rbuf = ACCESS_DENIED;
//	socklen_t len;
//	struct sockaddr addr;
	struct iperf_stream *sp;


	if (iperf_set_send_state(test, PARAM_EXCHANGE) != 0)
		return -1;
	if (iperf_exchange_parameters(test) < 0)
		return -1;


	if ((s = test->protocol->p_accept(test)) < 0) {
		cleanup_server(test);
		return -1;
	}

	if (test->listener != -1 && test->listener != s) {
		close(test->listener);
		test->listener = s;
	}

	if (test->on_connect)
		test->on_connect(test);
	test->listener = -1;

	if (!is_closed(s)) {
		sp = iperf_new_stream(test, s);
	if (!sp) {
		cleanup_server(test);
		return -1;
	}

	if (test->sender)
		FD_SET(s, &test->write_set);
	else
		FD_SET(s, &test->read_set);
	if (s > test->max_fd)
		test->max_fd = s;

	/*
	 * If the protocol isn't UDP, or even if it is but
	 * we're the receiver, set nonblocking sockets.
	 * We need this to allow a server receiver to
	 * maintain interactivity with the control channel.
	 */
	if (test->protocol->id != Pudp ||
		!test->sender) {
		setnonblocking(s, 1);
	}

	if (test->on_new_stream)
		test->on_new_stream(sp);
	}

	if (iperf_set_send_state(test, TEST_START) != 0) {
		cleanup_server(test);
		return -1;
	}
	if (iperf_init_test(test) < 0) {
		cleanup_server(test);
		return -1;
	}
	if (create_server_timers(test) < 0) {
		cleanup_server(test);
		return -1;
	}
	if (create_server_omit_timer(test) < 0) {
		cleanup_server(test);
		return -1;
	}

	if (iperf_set_send_state(test, TEST_RUNNING) != 0) {
		cleanup_server(test);
		return -1;
	}
	return 0;
}

int
iperf_run_server(struct iperf_test *test)
{
	int result;//, s;
	int silent, new_round = 1;

	fd_set read_set, write_set;
	struct iperf_stream *sp;
	struct timeval now;
	struct timeval* timeout;

	if (test->verbose) {
		iperf_printf(version);
		iflush(test);
	}

	test->state = IPERF_START;
	test->duration = 0;

	if (test->protocol->id == Pudp) {
		test->last = 0;
		test->total_inv = 0;
	}

	// Open socket and listen
	if (iperf_server_init(test) < 0) {
		return -2;
	}

	if (iperf_accept(test) < 0) {
		cleanup_server(test);
		return -2;
	}
	while (test->state != IPERF_DONE) {
		memcpy(&read_set, &test->read_set, sizeof(fd_set));
		memcpy(&write_set, &test->write_set, sizeof(fd_set));

		iperf_os_get_time(&now);
		timeout = tmr_timeout(&now);
		result = select(test->max_fd + 1, &read_set, &write_set, NULL, timeout);

		if (result < 0 && errno != EINTR) {
			cleanup_server(test);
			iflush(test);
			i_errno = IESELECT;
			return -1;
		}

		if (test->protocol->id == Pudp) {
			silent = client_stays_silent_detect(&new_round, result, test);
			if (silent) {
				cleanup_server(test);
				iflush(test);
				i_errno = IESELECT;
				return -1;
			}
		}

		if (result > 0) {
			if (test->state == TEST_RUNNING) {
				// Regular mode. Server receives.
				if (iperf_recv(test, &read_set) < 0) {
					int ret = -1;
					if (test->state == EXCHANGE_RESULTS) {//transmit done
						ret = 0;
					}
					test->done = 1;
					test->stats_callback(test);
					SLIST_FOREACH(sp, &test->streams, streams) {
						FD_CLR(sp->socket, &test->read_set);
						FD_CLR(sp->socket, &test->write_set);
					}
					test->reporter_callback(test);
					//if (iperf_set_send_state(test, EXCHANGE_RESULTS) != 0)
						//return -1;
					//if (iperf_exchange_results(test) < 0)
						//return -1;
					if (iperf_set_send_state(test, DISPLAY_RESULTS) != 0)
						return -1;
					if (test->on_test_finish)
						test->on_test_finish(test);
					if (iperf_set_send_state(test, IPERF_DONE) != 0)
						return -1;
					cleanup_server(test);
					iflush(test);
					iperf_printf(report_done);
					return ret;
				}
			}
		}

		if (result == 0 ||
			(timeout != NULL && timeout->tv_sec == 0 && timeout->tv_usec == 0)) {
			/* Run the timers. */
			iperf_os_get_time(&now);
			tmr_run(&now);
		}
	}
	cleanup_server(test);
	iflush(test);
	iperf_printf(report_done);
	return 0;
}
