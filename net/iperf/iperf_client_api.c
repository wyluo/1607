/*
 * iperf, Copyright (c) 2014-2018, The Regents of the University of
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
#include <errno.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include "iperf.h"
#include "iperf_api.h"
#include "iperf_util.h"
#include "iperf_locale.h"
#include "net.h"
#include "timer.h"
#include "net_system.h"

int
iperf_create_streams(struct iperf_test *test)
{
	int i, s;

	struct iperf_stream *sp;

	for (i = 0; i < 1; ++i) {
		if ((s = test->protocol->p_connect(test)) < 0)
			return -1;

		if (test->sender)
			FD_SET(s, &test->write_set);
		else
			FD_SET(s, &test->read_set);
		if (s > test->max_fd)
			test->max_fd = s;

		sp = iperf_new_stream(test, s);
		if (!sp)
			return -1;

		/* Perform the new stream callback */
		if (test->on_new_stream)
			test->on_new_stream(sp);
	}

	return 0;
}

static void
test_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;

	test->timer = NULL;
	test->done = 1;
}

static void
client_stats_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;

	if (test->done)
		return;
	if (test->stats_callback)
		test->stats_callback(test);
}

static void
client_reporter_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;
	if (test->done)
		return;
	if (test->reporter_callback)
		test->reporter_callback(test);
}

static void
client_period_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;
	if (test->done)
		return;
	test->period_done = 1;
}

static int
create_client_timers(struct iperf_test * test)
{
	struct timeval now;
	TimerClientData cd;

	if (iperf_os_get_time(&now) < 0) {
		i_errno = IEINITTEST;
		return -1;
	}
	cd.p = test;
	test->timer = test->stats_timer = test->reporter_timer = test->period_timer = NULL;
	if (test->duration != 0) {
		test->done = 0;
		test->timer = tmr_create(&now, test_timer_proc, cd, (int64_t)((int64_t)( test->duration + test->omit ) * SEC_TO_US), 0);
		if (test->timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}
	if (test->stats_interval != 0) {
		test->stats_timer = tmr_create(&now, client_stats_timer_proc, cd, (int64_t)(test->stats_interval * SEC_TO_US), 1);
		if (test->stats_timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}
	if (test->reporter_interval != 0) {
		test->reporter_timer = tmr_create(&now, client_reporter_timer_proc, cd, (int64_t)(test->reporter_interval * SEC_TO_US), 1);
		if (test->reporter_timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}
	if (test->settings->period && test->settings->period_bytes) {
		test->period_timer = tmr_create(&now, client_period_timer_proc, cd, (int64_t)(test->settings->period * SEC_TO_US), 1);
		if (test->period_timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}
	return 0;
}

static void
client_omit_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_test *test = client_data.p;

	test->omit_timer = NULL;
	test->omitting = 0;
	iperf_reset_stats(test);
	if (test->verbose && test->reporter_interval == 0)
		iperf_printf("%s", report_omit_done);

	/* Reset the timers. */
	if (test->stats_timer != NULL)
		tmr_reset(nowP, test->stats_timer);
	if (test->reporter_timer != NULL)
		tmr_reset(nowP, test->reporter_timer);
}

static int
create_client_omit_timer(struct iperf_test * test)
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
		test->omit_timer = tmr_create(&now, client_omit_timer_proc, cd, test->omit * SEC_TO_US, 0);
		if (test->omit_timer == NULL) {
			i_errno = IEINITTEST;
			return -1;
		}
	}
	return 0;
}

int
iperf_handle_message_client(struct iperf_test *test)
{
	return 0;
}



/* iperf_connect -- client to server connection function */
int
iperf_connect(struct iperf_test *test)
{
	FD_ZERO(&test->read_set);
	FD_ZERO(&test->write_set);

	/*
	 * If we're doing a UDP test and the block size wasn't explicitly
	 * set, then use the known MSS of the control connection to pick
	 * an appropriate default.	If we weren't able to get the
	 * MSS for some reason, then default to something that should
	 * work on non-jumbo-frame Ethernet networks.  The goal is to
	 * pick a reasonable default that is large but should get from
	 * sender to receiver without any IP fragmentation.
	 *
	 * We assume that the control connection is routed the same as the
	 * data packets (thus has the same PMTU).  Also in the case of
	 * --reverse tests, we assume that the MTU is the same in both
	 * directions.	Note that even if the algorithm guesses wrong,
	 * the user always has the option to override.
	 */
	if (test->protocol->id == Pudp) {
		if (test->settings->blksize == 0) {
			test->settings->blksize = DEFAULT_UDP_BLKSIZE;
			if (test->verbose) {
				printf("Setting UDP block size to %d\n", test->settings->blksize);
			}
		}
	}

	if (test->on_connect)
		test->on_connect(test);

	if (iperf_create_streams(test) < 0)
		return -1;

	if (iperf_init_test(test) < 0)
		return -1;
	if (create_client_timers(test) < 0)
		return -1;
	if (create_client_omit_timer(test) < 0)
		return -1;
	if (iperf_create_send_timers(test) < 0)
		return -1;

	if (iperf_set_send_state(test, TEST_RUNNING) != 0) {
		return -1;
	}

	return 0;
}


int
iperf_client_end(struct iperf_test *test)
{
	struct iperf_stream *sp;

	/* Close all stream sockets */
	SLIST_FOREACH(sp, &test->streams, streams) {
		close(sp->socket);
		sp->socket = -1;
	}

	/* show final summary */
	test->reporter_callback(test);

	if (iperf_set_send_state(test, IPERF_DONE) != 0)
		return -1;

	return 0;
}


int
iperf_run_client(struct iperf_test * test)
{
	int startup;
	int result = 0, ret = 0;
	fd_set read_set, write_set;
	struct timeval now;
	struct timeval* timeout = NULL;
	struct iperf_stream *sp;
	bool wait_period_done = false;

	if (test->verbose) {
		iperf_printf(version);
		iflush(test);
	}

	/* Start the client and connect to the server */
	if (iperf_connect(test) < 0) {
		ret = -1;
		goto end;
	}

	startup = 1;
	while (test->state != IPERF_DONE) {
		memcpy(&read_set, &test->read_set, sizeof(fd_set));
		memcpy(&write_set, &test->write_set, sizeof(fd_set));
		iperf_os_get_time(&now);
		timeout = tmr_timeout(&now);
		result = select(test->max_fd + 1, &read_set, &write_set, NULL, timeout);
		if (result < 0 && errno != EINTR) {
			i_errno = IESELECT;
			ret = -1;
			goto end;
		}
		if (result > 0) {
		}

		if (test->state == TEST_RUNNING) {
			/* Is this our first time really running? */
			if (startup) {
				startup = 0;

				// Set non-blocking for non-UDP tests
				if (test->protocol->id != Pudp) {
					SLIST_FOREACH(sp, &test->streams, streams) {
						setnonblocking(sp->socket, 1);
					}
				}
			}

			if (test->settings->period && test->settings->period_bytes) {
				if (test->period_bytes_sent >= test->settings->period_bytes) {
					if (wait_period_done == false) {
						wait_period_done = true;
						net_sysfreq_req(NET_SYSFREQ_USER_NET, HAL_CMU_FREQ_32K);
					}
					if (!test->period_done)
						osDelay(1);
				} else {
					if (wait_period_done == true) {
						wait_period_done = false;
						net_sysfreq_req(NET_SYSFREQ_USER_NET, NET_HIGHEST_FREQ);
					}
				}

				if (test->period_done) {
					test->period_done = 0;
					test->period_bytes_sent = 0;
				}
			}

			// Regular mode. Client sends.
			if (!wait_period_done && iperf_send(test, &write_set) < 0) {
				ret = -1;
				goto end;
			}

			/* Run the timers. */
			iperf_os_get_time(&now);
			tmr_run(&now);

			/* Is the test done yet? */
			if ((!test->omitting) &&
				((test->duration != 0 && test->done) ||
				(test->settings->bytes != 0 && test->bytes_sent >= test->settings->bytes))) {

				// Unset non-blocking for non-UDP tests
				if (test->protocol->id != Pudp) {
					SLIST_FOREACH(sp, &test->streams, streams) {
						setnonblocking(sp->socket, 0);
					}
				}

				/* Yes, done!  Send TEST_END. */
				test->done = 1;
				test->period_bytes_sent = 0;
				test->stats_callback(test);
				if (iperf_set_send_state(test, EXCHANGE_RESULTS) != 0) {
					ret = -1;
					goto end;
				}

				if (test->on_test_finish)
					test->on_test_finish(test);

				if (test->protocol->id == Ptcp) {
					if (iperf_set_send_state(test, DISPLAY_RESULTS) != 0) {
						ret = -1;
						goto end;
					}

					if (iperf_set_send_state(test, TEST_END) != 0) {
						ret = -1;
						goto end;
					}

					iperf_client_end(test);
				} else {
					SLIST_FOREACH(sp, &test->streams, streams) //udp wait server result
						FD_SET(sp->socket, &test->read_set);
				}
			}
		} else if (test->protocol->id==Pudp && test->state == EXCHANGE_RESULTS) {
			test->multisend = 1;
			if (iperf_send(test, &write_set) < 0) {
				ret = -1;
				goto end;
			}
			if (iperf_recv(test, &read_set) < 0) {
				ret = -1;
				goto end;
			}
		} else if (test->protocol->id==Pudp && test->state == DISPLAY_RESULTS) {//recv server result
			if (iperf_set_send_state(test, TEST_END) != 0) {
				ret = -1;
				goto end;
			}

			iperf_client_end(test);
		}
	}

end:
	iperf_printf("\n");
	iperf_printf(report_done);

	iflush(test);

	return ret;
}
