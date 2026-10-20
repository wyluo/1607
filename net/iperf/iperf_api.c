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
 * This code is distributed under a BSD style license, see the LICENSE file
 * for complete information.
 */
#ifndef _GNU_SOURCE
# define _GNU_SOURCE
#endif
#define __USE_GNU


#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <getopt.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <sched.h>
#include <setjmp.h>
#include <stdarg.h>

#include "net.h"
#include "iperf.h"
#include "iperf_api.h"
#include "iperf_udp.h"
#include "iperf_tcp.h"

#include "timer.h"

#include "units.h"
#include "iperf_util.h"
#include "iperf_locale.h"


/* Forwards. */
//static int send_parameters(struct iperf_test *test);
//static int get_parameters(struct iperf_test *test);
static int send_results(struct iperf_test *test);
static int get_results(struct iperf_test *test);
static void print_interval_results(struct iperf_test *test, struct iperf_stream *sp);

/************** Getter routines for some fields inside iperf_test *************/

int
iperf_get_verbose(struct iperf_test *ipt)
{
	return ipt->verbose;
}

int
iperf_get_test_omit(struct iperf_test *ipt)
{
	return ipt->omit;
}

int
iperf_get_test_duration(struct iperf_test *ipt)
{
	return ipt->duration;
}

uint64_t
iperf_get_test_rate(struct iperf_test *ipt)
{
	return ipt->settings->rate;
}

char
iperf_get_test_role(struct iperf_test *ipt)
{
	return ipt->role;
}


int
iperf_get_test_blksize(struct iperf_test *ipt)
{
	return ipt->settings->blksize;
}

int
iperf_get_test_socket_bufsize(struct iperf_test *ipt)
{
	return ipt->settings->socket_bufsize;
}

double
iperf_get_test_reporter_interval(struct iperf_test *ipt)
{
	return ipt->reporter_interval;
}

double
iperf_get_test_stats_interval(struct iperf_test *ipt)
{
	return ipt->stats_interval;
}

int
iperf_get_test_num_streams(struct iperf_test *ipt)
{
	return ipt->num_streams;
}

int
iperf_get_test_server_port(struct iperf_test *ipt)
{
	return ipt->server_port;
}

char*
iperf_get_test_server_hostname(struct iperf_test *ipt)
{
	return ipt->server_hostname;
}

int
iperf_get_test_protocol_id(struct iperf_test *ipt)
{
	return ipt->protocol->id;
}

char
iperf_get_test_unit_format(struct iperf_test *ipt)
{
	return ipt->settings->unit_format;
}

char *
iperf_get_test_bind_address(struct iperf_test *ipt)
{
	return ipt->bind_address;
}


int
iperf_get_test_repetition(struct iperf_test *ipt)
{
	return ipt->repetition;
}

int
iperf_get_test_tos(struct iperf_test *ipt)
{
	return ipt->settings->tos;
}

/************** Setter routines for some fields inside iperf_test *************/

void
iperf_set_verbose(struct iperf_test *ipt, int verbose)
{
	ipt->verbose = verbose;
}

void
iperf_set_test_omit(struct iperf_test *ipt, int omit)
{
	ipt->omit = omit;
}

void
iperf_set_test_duration(struct iperf_test *ipt, int duration)
{
	ipt->duration = duration;
}

void
iperf_set_test_reporter_interval(struct iperf_test *ipt, double reporter_interval)
{
	ipt->reporter_interval = reporter_interval;
}

void
iperf_set_test_stats_interval(struct iperf_test *ipt, double stats_interval)
{
	ipt->stats_interval = stats_interval;
}

void
iperf_set_test_state(struct iperf_test *ipt, signed char state)
{
	ipt->state = state;
}

void
iperf_set_test_blksize(struct iperf_test *ipt, int blksize)
{
	ipt->settings->blksize = blksize;
}

void
iperf_set_test_rate(struct iperf_test *ipt, uint64_t rate)
{
	ipt->settings->rate = rate;
}

void
iperf_set_test_server_port(struct iperf_test *ipt, int srv_port)
{
	ipt->server_port = srv_port;
}

void
iperf_set_test_socket_bufsize(struct iperf_test *ipt, int socket_bufsize)
{
	ipt->settings->socket_bufsize = socket_bufsize;
}

void
iperf_set_test_num_streams(struct iperf_test *ipt, int num_streams)
{
	ipt->num_streams = num_streams;
}

static void
check_sender_has_retransmits(struct iperf_test *ipt)
{
	if (ipt->sender && ipt->protocol->id == Ptcp && has_tcpinfo_retransmits())
		ipt->sender_has_retransmits = 1;
	else
		ipt->sender_has_retransmits = 0;
}

void
iperf_set_test_role(struct iperf_test *ipt, char role)
{
	ipt->role = role;
	if (role == 'c')
		ipt->sender = 1;
	else if (role == 's')
		ipt->sender = 0;

	check_sender_has_retransmits(ipt);
}

void
iperf_set_test_server_hostname(struct iperf_test *ipt, char *server_hostname)
{
	ipt->server_hostname = strdup(server_hostname);
}

void
iperf_set_test_unit_format(struct iperf_test *ipt, char unit_format)
{
	ipt->settings->unit_format = unit_format;
}

void
iperf_set_test_bind_address(struct iperf_test *ipt, char *bnd_address)
{
	ipt->bind_address = strdup(bnd_address);
}

void
iperf_set_test_repetition(struct iperf_test *ipt, int repetition)
{
	ipt->repetition = repetition;
}

void
iperf_set_test_tos(struct iperf_test *ipt, int tos)
{
	ipt->settings->tos = tos;
}

/********************** Get/set test protocol structure ***********************/

struct protocol *
get_protocol(struct iperf_test *test, int prot_id)
{
	struct protocol *prot;

	SLIST_FOREACH(prot, &test->protocols, protocols) {
	if (prot->id == prot_id)
		break;
	}

	if (prot == NULL)
		i_errno = IEPROTOCOL;

	return prot;
}

int
set_protocol(struct iperf_test *test, int prot_id)
{
	struct protocol *prot = NULL;

	SLIST_FOREACH(prot, &test->protocols, protocols) {
		if (prot->id == prot_id) {
			test->protocol = prot;
			check_sender_has_retransmits(test);
			return 0;
		}
	}

	i_errno = IEPROTOCOL;
	return -1;
}


/************************** Iperf callback functions **************************/

void
iperf_on_new_stream(struct iperf_stream *sp)
{
	connect_msg(sp);
	if (sp->test->role == 'c') {
		if (sp->test->protocol->id == Pudp) {
			iperf_udp_init_client_header(sp);
		} else {
			// Some iperf versions retrieve the client_hdr from the payload.
			// To avoid compatibility issues(e.g. TCP RST), clear flags here.
			client_hdr *client = (client_hdr *)sp->buffer;
			client->flags = 0;
		}
	}
}

void
iperf_on_test_start(struct iperf_test *test)
{

	if (test->verbose) {
		if (test->settings->bytes)
			iperf_printf(test_start_bytes, test->protocol->name, test->num_streams, test->settings->blksize, test->omit, test->settings->bytes, test->settings->tos);
		else
			iperf_printf(test_start_time, test->protocol->name, test->num_streams, test->settings->blksize, test->omit, test->duration, test->settings->tos);
	}

}

/* This converts an IPv6 string address from IPv4-mapped format into regular
** old IPv4 format, which is easier on the eyes of network veterans.
**
** If the v6 address is not v4-mapped it is left alone.
*/
/*
static void
mapped_v4_to_regular_v4(char *str)
{
	char *prefix = "::ffff:";
	int prefix_len;

	prefix_len = strlen(prefix);
	if (strncmp(str, prefix, prefix_len) == 0) {
		int str_len = strlen(str);
		memmove(str, str + prefix_len, str_len - prefix_len + 1);
	}
}
*/
void
iperf_on_connect(struct iperf_test *test)
{
	int port;
	struct sockaddr sa;
	struct sockaddr_in *sa_inP;
	socklen_t len;
	char ipr[20];

	if (test->role == 'c') {
		iperf_printf(report_connecting, test->server_hostname, test->server_port);
	} else {
		len = sizeof(sa);
		getpeername(test->listener, (struct sockaddr *) &sa, &len);
		if (getsockdomain(test->listener) == AF_INET) {
			sa_inP = (struct sockaddr_in *) &sa;
			inet_ntoa_r(sa_inP->sin_addr, ipr, sizeof(ipr));
			port = ntohs(sa_inP->sin_port);
		} else {
			i_assert(0);
			iperf_printf("doesn't support IPV6\n");
		}
		iperf_printf(report_accepted, ipr, port);
	}
}

void
iperf_on_test_finish(struct iperf_test *test)
{
//	struct iperf_stream *sp;
	test->reporter_callback(test);
}


/******************************************************************************/

int
iperf_parse_arguments(struct iperf_test *test, int argc, char **argv)
{
/*	static struct option longopts[] =
	{
	{"port", required_argument, NULL, 'p'},
	{"format", required_argument, NULL, 'f'},
	{"interval", required_argument, NULL, 'i'},
	{"one-off", no_argument, NULL, '1'},
	{"server", no_argument, NULL, 's'},
	{"client", required_argument, NULL, 'c'},
	{"udp", no_argument, NULL, 'u'},
	{"bandwidth", required_argument, NULL, 'b'},
	{"time", required_argument, NULL, 't'},
	{"bytes", required_argument, NULL, 'n'},
	{"length", required_argument, NULL, 'l'},
	{"window", required_argument, NULL, 'w'},
	{"bind", required_argument, NULL, 'B'},
	{"tos", required_argument, NULL, 'S'},
	{"help", no_argument, NULL, 'h'},
	{NULL, 0, NULL, 0}
	};*/
	int flag;
	int blksize;
	int server_flag, client_flag, rate_flag, duration_flag;
	char *endptr;

//	char* slash;
//	struct xbind_entry *xbe;
	double farg;

	if (test == NULL) {
		i_errno = IEBADFORMAT;
		return -1;
	}
	blksize = 0;
	server_flag = client_flag = rate_flag = duration_flag = 0;

	optind = 0;
	while ((flag = getopt(argc, argv, "P:N:p:f:i:rsc:ub:t:n:l:B:S:hdV")) != -1) {
	//while ((flag = getopt_long(argc, argv, "p:f:i:1sc:ub:t:n:l:w:B:S:h", longopts, NULL)) != -1) {
		switch (flag) {
		case 'd':
			test->debug = 1;
			break;
		case 'V':
			test->verbose = 1;
			break;
		case 'p':
			test->server_port = atoi(optarg);
			break;
		case 'f':
			if (!optarg) {
				i_errno = IEBADFORMAT;
				return -1;
			}
			test->settings->unit_format = *optarg;
			if (test->settings->unit_format == 'k' ||
				test->settings->unit_format == 'K' ||
				test->settings->unit_format == 'm' ||
				test->settings->unit_format == 'M' ||
				test->settings->unit_format == 'g' ||
				test->settings->unit_format == 'G' ||
				test->settings->unit_format == 't' ||
				test->settings->unit_format == 'T') {
				break;
			}
			else {
				i_errno = IEBADFORMAT;
				return -1;
			}
			break;
		case 'i':
			/* XXX: could potentially want separate stat collection and reporting intervals,
			   but just set them to be the same for now */
			test->stats_interval = test->reporter_interval = atof(optarg);
			if ((test->stats_interval < MIN_INTERVAL || test->stats_interval > MAX_INTERVAL) && test->stats_interval != 0) {
				i_errno = IEINTERVAL;
				return -1;
			}
			break;
		case 'r':
			test->repetition = 1;
			server_flag = 1;
			break;
		case 's':
			if (test->role == 'c') {
				i_errno = IESERVCLIENT;
				return -1;
			}
			iperf_set_test_role(test, 's');
			server_flag = 1;
			break;
		case 'c':
			if (test->role == 's') {
				i_errno = IESERVCLIENT;
				return -1;
			}
			iperf_set_test_role(test, 'c');
			iperf_set_test_server_hostname(test, optarg);
			client_flag = 1;
			break;
		case 'u':
			set_protocol(test, Pudp);
			break;
		case 'b':
			test->settings->rate = (uint64_t)unit_atof_rate(optarg);
			rate_flag = 1;
			client_flag = 1;
			break;
		case 't':
			test->duration = atoi(optarg);
			if (test->duration > MAX_TIME) {
				i_errno = IEDURATION;
				return -1;
			}
			duration_flag = 1;
			client_flag = 1;
			break;
		case 'n':
			test->settings->bytes = unit_atoi(optarg);
			client_flag = 1;
			break;
		case 'l':
			blksize = unit_atoi(optarg);
			break;
		case 'w':
			// XXX: This is a socket buffer, not specific to TCP
			// Do sanity checks as double-precision floating point
			// to avoid possible integer overflows.
			farg = unit_atof(optarg);
			if (farg > (double) MAX_TCP_BUFFER) {
				i_errno = IEBUFSIZE;
				return -1;
			}
			test->settings->socket_bufsize = (int) farg;
			//client_flag = 1;
			break;
		case 'B':
			test->bind_address = strdup(optarg);
			server_flag = 1;
			break;
		case 'S':
			test->settings->tos = strtol(optarg, &endptr, 0);
			if (endptr == optarg ||
				test->settings->tos < 0 ||
				test->settings->tos > 255) {
				i_errno = IEBADTOS;
				return -1;
			}
			break;

		case 'h':
			usage_long();
			return 0;
		case 'P':
			test->settings->period = unit_atoi(optarg);
			break;
		case 'N':
			test->settings->period_bytes = unit_atoi(optarg);
			break;
		default:
			usage_long();
			return -1;
		}
	}
	/* Check flag / role compatibility. */
	if (test->role == 'c' && server_flag) {
		i_errno = IESERVERONLY;
		return -1;
	}
	if (test->role == 's' && client_flag) {
		i_errno = IECLIENTONLY;
		return -1;
	}
	if (test->role == 'c' && test->bind_address) {
		i_errno = IESERVERONLY;
		return -1;
	}
	if (test->protocol->id != Pudp && test->bind_address) {
		i_errno = IENOROLE;
		return -1;
	}

	if (client_flag && server_flag) {
		i_errno = IENOROLE;
		return -1;
	}


	if (blksize == 0) {
		if (test->protocol->id == Pudp)
			blksize = DEFAULT_UDP_BLKSIZE;	/* try to dynamically determine from MSS */
		else if (test->protocol->id == Psctp)
			blksize = DEFAULT_SCTP_BLKSIZE;
		else
			blksize = DEFAULT_TCP_BLKSIZE;
	}
	if ((test->protocol->id != Pudp && blksize <= 0)
		|| blksize > MAX_BLOCKSIZE) {
		i_errno = IEBLOCKSIZE;
		return -1;
	}
	if (test->protocol->id == Pudp &&
		(blksize > 0 &&
		(blksize < MIN_UDP_BLOCKSIZE || blksize > MAX_UDP_BLOCKSIZE))) {
		i_errno = IEUDPBLOCKSIZE;
		return -1;
	}
	test->settings->blksize = blksize;

	if (!rate_flag)
		test->settings->rate = test->protocol->id == Pudp ? UDP_RATE : 0;

	if ((test->settings->bytes != 0) && !duration_flag)
		test->duration = 0;

	/* Disallow specifying multiple test end conditions. The code actually
	** works just fine without this prohibition. As soon as any one of the
	** three possible end conditions is met, the test ends. So this check
	** could be removed if desired.
	*/
	if ((duration_flag && test->settings->bytes != 0)) {
		i_errno = IEENDCONDITIONS;
		return -1;
	}

	/* For subsequent calls to getopt */
#ifdef __APPLE__
	optreset = 1;
#endif
	optind = 0;

	if ((test->role != 'c') && (test->role != 's')) {
		i_errno = IENOROLE;
		return -1;
	}

	return 1;
}

int iperf_parse_hook_param(struct iperf_test *test, int argc, char **argv)
{
    int i = 0;

    if (test == NULL) {
        i_errno = IEBADFORMAT;
        return -1;
    }

    for (i = 0; i < argc; i++) {
        if (strncmp(argv[i], "reg", strlen(argv[i])) == 0) {
            test->hook_enable = 1;
            return 1;
        }
    }
    test->hook_enable = 0;
    return 0;
}

int
iperf_set_send_state(struct iperf_test *test, signed char state)
{
	if (test->debug)
		printf("set state:%d\n", state);
	test->state = state;
	return 0;
}

void
iperf_check_throttle(struct iperf_stream *sp, struct timeval *nowP)
{
	double seconds;
	uint64_t bits_per_second;

	if (sp->test->done)
		return;
	seconds = timeval_diff(&sp->result->start_time_fixed, nowP);
	bits_per_second = (uint64_t)(sp->result->bytes_sent * 8 / seconds);
	if (bits_per_second < sp->test->settings->rate) {
		sp->green_light = 1;
		FD_SET(sp->socket, &sp->test->write_set);
	} else {
		sp->green_light = 0;
		FD_CLR(sp->socket, &sp->test->write_set);
	}
}

int
iperf_send(struct iperf_test *test, fd_set *write_setP)
{
	register int multisend, r, streams_active;
	register struct iperf_stream *sp;
	struct timeval now;

	/* Can we do multisend mode? */
	if (test->settings->rate == 0)
		multisend = test->multisend;
	else
		multisend = 1;	/* nope */

	for (; multisend > 0; --multisend) {
		if (test->settings->rate != 0)
			iperf_os_get_time(&now);
		streams_active = 0;
		SLIST_FOREACH(sp, &test->streams, streams) {
			if ((sp && sp->green_light &&
					(write_setP == NULL || FD_ISSET(sp->socket, write_setP))) ||
					(sp->test->protocol->id==Pudp && test->state == EXCHANGE_RESULTS)) {
				if ((r = sp->snd(sp)) < 0) {
					if (r == NET_SOFTERROR)
						break;
					i_errno = IESTREAMWRITE;
					return r;
				}
				streams_active = 1;
				test->bytes_sent += r;
				if (test->settings->rate != 0)
					iperf_check_throttle(sp, &now);
				if (multisend > 1 && test->settings->bytes != 0 && test->bytes_sent >= test->settings->bytes)
					break;
				if (test->settings->period && test->settings->period_bytes) {
					test->period_bytes_sent += r;
					if (test->period_bytes_sent >= test->settings->period_bytes)
						goto end;
				}
			}
		}
		if (!streams_active)
			break;
	}

end:
	if (write_setP != NULL)
		SLIST_FOREACH(sp, &test->streams, streams)
	if (sp != NULL && sp->socket >= 0 && FD_ISSET(sp->socket, write_setP))
		FD_CLR(sp->socket, write_setP);

	return 0;
}

int
iperf_recv(struct iperf_test *test, fd_set *read_setP)
{
	int r;
	struct iperf_stream *sp;

	SLIST_FOREACH(sp, &test->streams, streams) {
		if (sp && FD_ISSET(sp->socket, read_setP)) {
			if ((r = sp->rcv(sp)) < 0) {
				i_errno = IESTREAMREAD;
				return r;
			}
			test->bytes_sent += r;
			FD_CLR(sp->socket, read_setP);
		}
	}

	return 0;
}

int
iperf_init_test(struct iperf_test *test)
{
	struct timeval now;
	struct iperf_stream *sp;

	if (test->protocol->p_init) {
		if (test->protocol->p_init(test) < 0)
			return -1;
	}

	/* Init each stream. */
	if (iperf_os_get_time(&now) < 0) {
		i_errno = IEINITTEST;
		return -1;
	}
	SLIST_FOREACH(sp, &test->streams, streams) {
		memcpy(&sp->result->start_time, &now, sizeof(now));
		memcpy(&sp->result->start_time_fixed, &now, sizeof(now));
	}

	if (test->on_test_start)
		test->on_test_start(test);

	return 0;
}

static void
send_timer_proc(TimerClientData client_data, struct timeval *nowP)
{
	struct iperf_stream *sp = client_data.p;

	/* All we do here is set or clear the flag saying that this stream may
	** be sent to.	The actual sending gets done in the send proc, after
	** checking the flag.
	*/
	iperf_check_throttle(sp, nowP);
}

int
iperf_create_send_timers(struct iperf_test * test)
{
	struct timeval now;
	struct iperf_stream *sp;
	TimerClientData cd;

	if (iperf_os_get_time(&now) < 0) {
		i_errno = IEINITTEST;
		return -1;
	}
	SLIST_FOREACH(sp, &test->streams, streams) {
		sp->green_light = 1;
		if (test->settings->rate != 0) {
			cd.p = sp;
			sp->send_timer = tmr_create((struct timeval*) 0, send_timer_proc, cd, test->settings->pacing_timer, 1);
			if (sp->send_timer == NULL) {
				i_errno = IEINITTEST;
				return -1;
			}
		}
	}
	return 0;
}

/**
 * iperf_exchange_parameters - handles the param_Exchange part for client
 *
 */

int
iperf_exchange_parameters(struct iperf_test *test)
{
	int s;
//	int32_t err;


	if ((s = test->protocol->p_listen(test)) < 0) {
		if (iperf_set_send_state(test, SERVER_ERROR) != 0)
			return -1;
		return -1;
	}
	// Send the control message to create streams and start the test
	if (iperf_set_send_state(test, CREATE_STREAMS) != 0)
		return -1;


	return 0;
}

/*************************************************************/

int
iperf_exchange_results(struct iperf_test *test)
{
	if (test->role == 'c') {
		/* Send results to server. */
		if (send_results(test) < 0)
			return -1;
		/* Get server results. */
		if (get_results(test) < 0)
			return -1;
	} else {
		/* Get client results. */
		if (get_results(test) < 0)
			return -1;
		/* Send results to client. */
		if (send_results(test) < 0)
			return -1;
	}
	return 0;
}

/*************************************************************/
/*

static int
send_parameters(struct iperf_test *test)
{
	return 0;
}
*/
/*************************************************************/
/*
static int get_parameters(struct iperf_test *test)
{
	return 0;
}
*/
/*************************************************************/

static int
send_results(struct iperf_test *test)
{
	return 0;
}

/*************************************************************/

static int
get_results(struct iperf_test *test)
{
	return 0;
}

/*************************************************************/
/**
 * add_to_interval_list -- adds new interval to the interval_list
 */
void
add_to_interval_list(struct iperf_stream_result * rp, struct iperf_interval_results * new)
{
#if 0
	struct iperf_interval_results *irp;
	irp = (struct iperf_interval_results *) nts_malloc(sizeof(struct iperf_interval_results));
	if (!irp) {
		printf("malloc iperf inerval results fail\n");
		irp = TAILQ_LAST(&rp->interval_results, irlisthead);
		if (irp)
			memcpy(irp, new, offsetof(struct iperf_interval_results, irlistentries));
		return;
	}
	memcpy(irp, new, sizeof(struct iperf_interval_results));
	TAILQ_INSERT_TAIL(&rp->interval_results, irp, irlistentries);
#else
	struct iperf_interval_results *irp = TAILQ_LAST(&rp->interval_results, irlisthead);
	if (irp) {
		memcpy(irp, new, offsetof(struct iperf_interval_results, irlistentries));
		return;
	} else {
		irp = (struct iperf_interval_results *) malloc(sizeof(struct iperf_interval_results));
		if (irp == NULL) {
			printf("malloc iperf inerval results fail\n");
			return;
		}
		memcpy(irp, new, sizeof(struct iperf_interval_results));
		TAILQ_INSERT_TAIL(&rp->interval_results, irp, irlistentries);
		return;
	}
#endif
}


/************************************************************/

/**
 * connect_msg -- displays connection message
 * denoting sender/receiver details
 *
 */

void
connect_msg(struct iperf_stream *sp)
{
	char ipl[20], ipr[20];
	int lport, rport;

	if (getsockdomain(sp->socket) == AF_INET) {
		inet_ntoa_r(((struct sockaddr_in *) &sp->local_addr)->sin_addr, ipl, sizeof(ipl));
		inet_ntoa_r(((struct sockaddr_in *) &sp->remote_addr)->sin_addr, ipr, sizeof(ipr));
		lport = ntohs(((struct sockaddr_in *) &sp->local_addr)->sin_port);
		rport = ntohs(((struct sockaddr_in *) &sp->remote_addr)->sin_port);
	} else {
		i_assert(0);
		iperf_printf("doesn't support IPV6\n");

	}

	iperf_printf(report_connected, sp->socket, ipl, lport, ipr, rport);
}


/**************************************************************************/

struct iperf_test *
iperf_new_test()
{
	struct iperf_test *test;

	test = (struct iperf_test *) malloc(sizeof(struct iperf_test));
	if (!test) {
		i_errno = IENEWTEST;
		return NULL;
	}
	/* initialize everything to zero */
	memset(test, 0, sizeof(struct iperf_test));

	test->settings = (struct iperf_settings *) malloc(sizeof(struct iperf_settings));
	if (!test->settings) {
		free(test);
		i_errno = IENEWTEST;
		return NULL;
	}
	memset(test->settings, 0, sizeof(struct iperf_settings));

	return test;
}

/**************************************************************************/

struct protocol *
protocol_new(void)
{
	struct protocol *proto;

	proto = malloc(sizeof(struct protocol));
	if(!proto) {
		return NULL;
	}
	memset(proto, 0, sizeof(struct protocol));

	return proto;
}

void
protocol_free(struct protocol *proto)
{
	free(proto);
}

/**************************************************************************/
int
iperf_defaults(struct iperf_test *testp)
{
	struct protocol *tcp, *udp;

	if (testp == NULL)
		return -1;
	testp->omit = OMIT;
	testp->duration = DURATION;
	testp->server_port = IPERF_PORT;

	testp->stats_callback = iperf_stats_callback;
	testp->reporter_callback = iperf_reporter_callback;

	testp->stats_interval = testp->reporter_interval = 1;
	testp->num_streams = 1;

	testp->settings->domain = AF_INET;
	testp->settings->unit_format = 'a';
	testp->settings->socket_bufsize = 0;	/* use autotuning */
	testp->settings->blksize = DEFAULT_TCP_BLKSIZE;
	testp->settings->rate = 0;
	testp->settings->pacing_timer = 1000;
	testp->settings->bytes = 0;
	testp->settings->connect_timeout = -1;

	testp->multisend = 10;	/* arbitrary */

	testp->listener = -1;

	/* Set up protocol list */
	SLIST_INIT(&testp->streams);
	SLIST_INIT(&testp->protocols);

	tcp = protocol_new();
	if (!tcp)
	return -1;

	tcp->id = Ptcp;
	tcp->name = "TCP";
	tcp->p_accept = iperf_tcp_accept;
	tcp->p_listen = iperf_tcp_listen;
	tcp->p_connect = iperf_tcp_connect;
	tcp->p_send = iperf_tcp_send;
	tcp->p_recv = iperf_tcp_recv;
	tcp->p_init = NULL;
	SLIST_INSERT_HEAD(&testp->protocols, tcp, protocols);

	udp = protocol_new();
	if (!udp) {
		protocol_free(tcp);
		return -1;
	}

	udp->id = Pudp;
	udp->name = "UDP";
	udp->p_accept = iperf_udp_accept;
	udp->p_listen = iperf_udp_listen;
	udp->p_connect = iperf_udp_connect;
	udp->p_send = iperf_udp_send;
	udp->p_recv = iperf_udp_recv;
	udp->p_init = iperf_udp_init;
	SLIST_INSERT_AFTER(tcp, udp, protocols);

	set_protocol(testp, Ptcp);

	testp->on_new_stream = iperf_on_new_stream;
	testp->on_test_start = iperf_on_test_start;
	testp->on_connect = iperf_on_connect;
	testp->on_test_finish = iperf_on_test_finish;
	return 0;
}


/**************************************************************************/
void
iperf_free_test(struct iperf_test *test)
{
	struct protocol *prot;
	struct iperf_stream *sp;

	/* Free streams */
	while (!SLIST_EMPTY(&test->streams)) {
		sp = SLIST_FIRST(&test->streams);
		SLIST_REMOVE_HEAD(&test->streams, streams);
		iperf_free_stream(sp);
	}
	if (test->listener != -1) {
		//int ret = 
        close(test->listener);
		test->listener = -1;
	}
	//free strdup memory
	if (test->server_hostname)
		free(test->server_hostname);
	if (test->bind_address)
		free(test->bind_address);

	if (test->settings)
		free(test->settings);

	if (test->omit_timer != NULL)
		tmr_cancel(test->omit_timer);
	if (test->timer != NULL)
		tmr_cancel(test->timer);
	if (test->stats_timer != NULL)
		tmr_cancel(test->stats_timer);
	if (test->reporter_timer != NULL)
		tmr_cancel(test->reporter_timer);
	if (test->period_timer != NULL)
		tmr_cancel(test->period_timer);

	/* Free protocol list */
	while (!SLIST_EMPTY(&test->protocols)) {
		prot = SLIST_FIRST(&test->protocols);
		SLIST_REMOVE_HEAD(&test->protocols, protocols);
		free(prot);
	}

	/* XXX: Why are we setting these values to NULL? */
	// test->streams = NULL;
	test->stats_callback = NULL;
	test->reporter_callback = NULL;
	free(test);
	//tmr_destroy();//could not free time, because user my run multiple iperf in the same time.
}


void
iperf_reset_test(struct iperf_test *test)
{
	struct iperf_stream *sp;

	/* Free streams */
	while (!SLIST_EMPTY(&test->streams)) {
		sp = SLIST_FIRST(&test->streams);
		SLIST_REMOVE_HEAD(&test->streams, streams);
		iperf_free_stream(sp);
	}
	if (test->omit_timer != NULL) {
		tmr_cancel(test->omit_timer);
		test->omit_timer = NULL;
	}
	if (test->timer != NULL) {
		tmr_cancel(test->timer);
		test->timer = NULL;
	}
	if (test->stats_timer != NULL) {
		tmr_cancel(test->stats_timer);
		test->stats_timer = NULL;
	}
	if (test->reporter_timer != NULL) {
		tmr_cancel(test->reporter_timer);
		test->reporter_timer = NULL;
	}
	if (test->period_timer != NULL) {
		tmr_cancel(test->period_timer);
		test->period_timer = NULL;
	}
	test->done = 0;

	if (test->listener != -1) {
		//int ret = 
        close(test->listener);
		test->listener = -1;
	}

	SLIST_INIT(&test->streams);

	test->role = 's';
	test->sender = 0;
	test->sender_has_retransmits = 0;
	//set_protocol(test, Ptcp);
	test->omit = OMIT;
	test->duration = DURATION;
	test->state = 0;

	test->bytes_sent = 0;

	FD_ZERO(&test->read_set);
	FD_ZERO(&test->write_set);

	test->num_streams = 1;
	test->settings->socket_bufsize = 0;
	test->settings->blksize = DEFAULT_TCP_BLKSIZE;
	test->settings->rate = 0;
	test->settings->tos = 0;

	test->multisend = 10;	/* arbitrary */

}


/* Reset all of a test's stats back to zero.  Called when the omitting
** period is over.
*/
void
iperf_reset_stats(struct iperf_test *test)
{
	struct timeval now;
	struct iperf_stream *sp;
	struct iperf_stream_result *rp;

	test->bytes_sent = 0;
	iperf_os_get_time(&now);
	SLIST_FOREACH(sp, &test->streams, streams) {
		if (sp != NULL) {
			sp->omitted_packet_count = sp->packet_count;
			sp->omitted_cnt_error = sp->cnt_error;
			sp->omitted_outoforder_packets = sp->outoforder_packets;
			sp->jitter = 0;
			rp = sp->result;
			rp->bytes_sent_omit = rp->bytes_sent;
			rp->bytes_received = 0;
			rp->bytes_sent_this_interval = rp->bytes_received_this_interval = 0;
			if (test->sender && test->sender_has_retransmits) {
				struct iperf_interval_results ir; /* temporary results structure */
				save_tcpinfo(sp, &ir);
				rp->stream_prev_total_retrans = get_total_retransmits(&ir);
			}
			rp->stream_retrans = 0;
			memcpy(&rp->start_time, &now, sizeof(now));
		}
	}
}

/**************************************************************************/

/**
 * Gather statistics during a test.
 * This function works for both the client and server side.
 */
void
iperf_stats_callback(struct iperf_test *test)
{
	struct iperf_stream *sp;
	struct iperf_stream_result *rp = NULL;
	struct iperf_interval_results *irp, temp;

	temp.omitted = test->omitting;
	SLIST_FOREACH(sp, &test->streams, streams) {
		rp = sp->result;
		if (rp == NULL)
			return;
		temp.bytes_transferred = test->sender ? rp->bytes_sent_this_interval : rp->bytes_received_this_interval;

		irp = TAILQ_LAST(&rp->interval_results, irlisthead);
		if (rp == NULL)
			return;
		/* result->end_time contains timestamp of previous interval */
		if ( irp != NULL ) /* not the 1st interval */
			memcpy(&temp.interval_start_time, &rp->end_time, sizeof(struct timeval));
		else /* or use timestamp from beginning */
			memcpy(&temp.interval_start_time, &rp->start_time, sizeof(struct timeval));
		/* now save time of end of this interval */
		iperf_os_get_time(&rp->end_time);
		memcpy(&temp.interval_end_time, &rp->end_time, sizeof(struct timeval));
		temp.interval_duration = (float)timeval_diff(&temp.interval_start_time, &temp.interval_end_time);
		//temp.interval_duration = timeval_diff(&temp.interval_start_time, &temp.interval_end_time);
		if (test->protocol->id == Ptcp) {
			if ( has_tcpinfo()) {
				save_tcpinfo(sp, &temp);
				if (test->sender && test->sender_has_retransmits) {
					//long total_retrans = get_total_retransmits(&temp);
					//temp.interval_retrans = total_retrans - rp->stream_prev_total_retrans;
					//rp->stream_retrans += temp.interval_retrans;
					//rp->stream_prev_total_retrans = total_retrans;

					//temp.snd_cwnd = get_snd_cwnd(&temp);
					//if (temp.snd_cwnd > rp->stream_max_snd_cwnd) {
					//	rp->stream_max_snd_cwnd = temp.snd_cwnd;
					//}

					//temp.rtt = get_rtt(&temp);
					//if (temp.rtt > rp->stream_max_rtt) {
					//	rp->stream_max_rtt = temp.rtt;
					//}
					//if (rp->stream_min_rtt == 0 ||
					//	temp.rtt < rp->stream_min_rtt) {
					//	rp->stream_min_rtt = temp.rtt;
					//}
					//rp->stream_sum_rtt += temp.rtt;
					//rp->stream_count_rtt++;

					//temp.rttvar = get_rttvar(&temp);
					//temp.pmtu = get_pmtu(&temp);
				}
			}
		} else {
			if (irp == NULL) {
				temp.interval_packet_count = sp->packet_count;
				temp.interval_outoforder_packets = sp->outoforder_packets;
				temp.interval_cnt_error = sp->cnt_error;
			} else {
				temp.interval_packet_count = sp->packet_count - irp->packet_count;
				temp.interval_outoforder_packets = sp->outoforder_packets - irp->outoforder_packets;
				temp.interval_cnt_error = sp->cnt_error - irp->cnt_error;
			}
			temp.packet_count = sp->packet_count;
			temp.jitter = sp->jitter;
			temp.outoforder_packets = sp->outoforder_packets;
			temp.cnt_error = sp->cnt_error;
		}
		add_to_interval_list(rp, &temp);
		rp->bytes_sent_this_interval = rp->bytes_received_this_interval = 0;
	}
}

/**
 * Print intermediate results during a test (interval report).
 * Uses print_interval_results to print the results for each stream,
 * then prints an interval summary for all streams in this
 * interval.
 */
static void
iperf_print_intermediate(struct iperf_test *test)
{
	//char ubuf[UNIT_LEN];
	//char nbuf[UNIT_LEN];
	struct iperf_stream *sp = NULL;
	struct iperf_interval_results *irp;
	iperf_size_t bytes = 0;
	//double bandwidth;
	//int retransmits = 0;
	//double start_time, end_time;
	int total_packets = 0, lost_packets = 0;
	double avg_jitter = 0.0;//, lost_percent;

	/*
	 * Due to timing oddities, there can be cases, especially on the
	 * server side, where at the end of a test there is a fairly short
	 * interval with no data transferred.  This could caused by
	 * the control and data flows sharing the same path in the network,
	 * and having the control messages for stopping the test being
	 * queued behind the data packets.
	 *
	 * We'd like to try to omit that last interval when it happens, to
	 * avoid cluttering data and output with useless stuff.
	 * So we're going to try to ignore very short intervals (less than
	 * 10% of the interval time) that have no data.
	 */
	int interval_ok = 0;
	SLIST_FOREACH(sp, &test->streams, streams) {
		irp = TAILQ_LAST(&sp->result->interval_results, irlisthead);
		if (irp) {
			double interval_len = timeval_diff(&irp->interval_start_time,
							   &irp->interval_end_time);
			if (test->debug) {
				printf("interval_len %f bytes_transferred %lx-%lx\n", interval_len,
					(long unsigned int)(irp->bytes_transferred>>32), (long unsigned int)(irp->bytes_transferred&0xffffffff));
			}

			/*
			 * If the interval is at least 10% the normal interval
			 * length, or if there were actual bytes transferrred,
			 * then we want to keep this interval.
			 */
			if (interval_len >= test->stats_interval * 0.10L ||
					irp->bytes_transferred > 0) {
				interval_ok = 1;
				if (test->debug) {
					printf("interval forces keep\n");
				}
			}
		}
	}
	if (!interval_ok) {
		if (test->debug) {
			printf("ignoring short interval with no data\n");
		}
		return;
	}

	SLIST_FOREACH(sp, &test->streams, streams) {
		print_interval_results(test, sp);
		/* sum up all streams */
		irp = TAILQ_LAST(&sp->result->interval_results, irlisthead);
		if (irp == NULL) {
			iperf_err("iperf_print_intermediate error: interval_results is NULL");
			return;
		}
		bytes += irp->bytes_transferred;
		if (test->protocol->id == Ptcp) {
			if (test->sender && test->sender_has_retransmits) {
				//retransmits += irp->interval_retrans;
			}
		} else {
			total_packets += irp->interval_packet_count;
			lost_packets += irp->interval_cnt_error;
			avg_jitter += irp->jitter;
		}
	}

}

/**
 * Print overall summary statistics at the end of a test.
 */
static void
iperf_print_results(struct iperf_test *test)
{

	int total_retransmits = 0;
	int total_packets = 0, lost_packets = 0;
	int sender_packet_count = 0, receiver_packet_count = 0; /* for this stream, this interval */
	int sender_total_packets = 0, receiver_total_packets = 0; /* running total */
	char ubuf[UNIT_LEN];
	char nbuf[UNIT_LEN];
//	char sbuf[UNIT_LEN];
	struct iperf_stream *sp = NULL;
	iperf_size_t bytes_sent, total_sent = 0;
	iperf_size_t bytes_received, total_received = 0;
	double start_time, end_time = 0.0, avg_jitter = 0.0, lost_percent = 0.0;
	double sender_time = 0.0, receiver_time = 0.0;
	double bandwidth;

	/* print final summary for all intervals */

	iperf_printf(report_bw_separator);
	if (test->verbose)
		iperf_printf(report_summary);
	if (test->protocol->id == Ptcp || test->protocol->id == Psctp) {
		if (test->sender_has_retransmits)
			iperf_printf(report_bw_retrans_header);
		else
			iperf_printf(report_bw_header);
	} else
		iperf_printf(report_bw_udp_header);

	start_time = 0.;
	sp = SLIST_FIRST(&test->streams);
	/*
	 * If there is at least one stream, then figure out the length of time
	 * we were running the tests and print out some statistics about
	 * the streams.  It's possible to not have any streams at all
	 * if the client got interrupted before it got to do anything.
	 *
	 * Also note that we try to keep seperate values for the sender
	 * and receiver ending times.  Earlier iperf (3.1 and earlier)
	 * servers didn't send that to the clients, so in this case we fall
	 * back to using the client's ending timestamp.  The fallback is
	 * basically emulating what iperf 3.1 did.
	 */
	if (sp) {
		end_time = timeval_diff(&sp->result->start_time, &sp->result->end_time);
		if (test->sender) {
			sp->result->sender_time = end_time;
			if (sp->result->receiver_time == 0.0L) {
				sp->result->receiver_time = sp->result->sender_time;
			}
		}
		else {
			sp->result->receiver_time = end_time;
			if (sp->result->sender_time == 0.0L) {
				sp->result->sender_time = sp->result->receiver_time;
			}
		}
		sender_time = sp->result->sender_time;
		receiver_time = sp->result->receiver_time;
		SLIST_FOREACH(sp, &test->streams, streams) {
			bytes_sent = sp->result->bytes_sent - sp->result->bytes_sent_omit;
			bytes_received = sp->result->bytes_received;
			total_sent += bytes_sent;
			total_received += bytes_received;

			if (test->sender) {
				sender_packet_count = sp->packet_count;
				receiver_packet_count = sp->peer_packet_count;
			}
			else {
				sender_packet_count = sp->peer_packet_count;
				receiver_packet_count = sp->packet_count;
			}

			if (test->protocol->id == Ptcp || test->protocol->id == Psctp) {
				if (test->sender_has_retransmits) {
					total_retransmits += sp->result->stream_retrans;
				}
			} else {
				/*
				 * Running total of the total number of packets.  Use the sender packet count if we
				 * have it, otherwise use the receiver packet count.
				 */
				int packet_count = sender_packet_count ? sender_packet_count : receiver_packet_count;
				total_packets += (packet_count - sp->omitted_packet_count);
				sender_total_packets += (sender_packet_count - sp->omitted_packet_count);
				receiver_total_packets += (receiver_packet_count - sp->omitted_packet_count);
				lost_packets += (sp->cnt_error - sp->omitted_cnt_error);
				avg_jitter += sp->jitter;
			}

			unit_snprintf(ubuf, UNIT_LEN, (double) bytes_sent, 'A');
			if (sender_time > 0.0L) {
				bandwidth = (double) bytes_sent / (double) sender_time;
			}
			else {
				bandwidth = 0.0;
			}
			unit_snprintf(nbuf, UNIT_LEN, bandwidth, test->settings->unit_format);
			if (test->protocol->id == Ptcp || test->protocol->id == Psctp) {
				if (test->sender_has_retransmits) {
				/* Sender summary, TCP and SCTP with retransmits. */
					if (test->role == 's' && !test->sender) {
						if (test->verbose)
							iperf_printf(report_sender_not_available_format, sp->socket);
					}
					else {
						iperf_printf(report_bw_retrans_format, sp->socket, start_time, sender_time, ubuf, nbuf, sp->result->stream_retrans, report_sender);
					}
				} else {
				/* Sender summary, TCP and SCTP without retransmits. */
					if (test->role == 's' && !test->sender) {
						if (test->verbose)
							iperf_printf(report_sender_not_available_format, sp->socket);
					}
					else {
						iperf_printf(report_bw_format, sp->socket, start_time, sender_time, ubuf, nbuf, report_sender);
					}
				}
			} else {
				/* Sender summary, UDP. */
				if (sender_packet_count - sp->omitted_packet_count > 0) {
					lost_percent = 100.0 * (sp->cnt_error - sp->omitted_cnt_error) / (sender_packet_count - sp->omitted_packet_count);
				}
				else {
					lost_percent = 0.0;
				}
				{
					/*
					 * Due to ordering of messages on the control channel,
					 * the server cannot report on client-side summary
					 * statistics.	If we're the server, omit one set of
					 * summary statistics to avoid giving meaningless
					 * results.
					 */
					if (test->role == 's' && !test->sender) {
						if (test->verbose)
							iperf_printf(report_sender_not_available_format, sp->socket);
					}
					else {
						iperf_printf(report_bw_udp_format, sp->socket, start_time, sender_time, ubuf, nbuf, 0.0L, 0, (sender_packet_count - sp->omitted_packet_count), (double) 0, report_sender);
					}
					if ((sp->outoforder_packets - sp->omitted_outoforder_packets) > 0)
						iperf_printf(report_sum_outoforder, start_time, sender_time, (sp->outoforder_packets - sp->omitted_outoforder_packets));
				}
			}

			unit_snprintf(ubuf, UNIT_LEN, (double) bytes_received, 'A');
			if (receiver_time > 0) {
				bandwidth = (double) bytes_received / (double) receiver_time;
			}
			else {
				bandwidth = 0.0;
			}
			unit_snprintf(nbuf, UNIT_LEN, bandwidth, test->settings->unit_format);
			if (test->protocol->id == Ptcp || test->protocol->id == Psctp) {
				/* Receiver summary, TCP and SCTP */
				if (test->role == 's' && test->sender) {
					if (test->verbose)
						iperf_printf(report_receiver_not_available_format, sp->socket);
				}
				else {
					iperf_printf(report_bw_format, sp->socket, start_time, receiver_time, ubuf, nbuf, report_receiver);
				}
			}
			else {
				/*
				 * Receiver summary, UDP.  Note that JSON was emitted with
				 * the sender summary, so we only deal with human-readable
				 * data here.
				 */
				if (1) {
					if (receiver_packet_count - sp->omitted_packet_count > 0) {
						lost_percent = 100.0 * (sp->cnt_error - sp->omitted_cnt_error) / (receiver_packet_count - sp->omitted_packet_count);
					}
					else {
						lost_percent = 0.0;
					}

					if (test->role == 's' && test->sender) {
						if (test->verbose)
							iperf_printf(report_receiver_not_available_format, sp->socket);
					}
					else {
						iperf_printf(report_bw_udp_format, sp->socket, start_time, receiver_time, ubuf, nbuf, sp->jitter * 1000.0L, (sp->cnt_error - sp->omitted_cnt_error), (receiver_packet_count - sp->omitted_packet_count), lost_percent, report_receiver);
					}
				}
			}
		}
	}

	if (test->verbose) {
		if (test->protocol->id == Ptcp) {
		}
	}
}

/**************************************************************************/

/**
 * Main report-printing callback.
 * Prints results either during a test (interval report only) or
 * after the entire test has been run (last interval report plus
 * overall summary).
 */
void
iperf_reporter_callback(struct iperf_test *test)
{
	switch (test->state) {
	case TEST_RUNNING:
	case STREAM_RUNNING:
		/* print interval results for each stream */
		iperf_print_intermediate(test);
		break;
	case TEST_END:
	case DISPLAY_RESULTS:
		iperf_print_intermediate(test);
		iperf_print_results(test);
		break;
	}

}

/**
 * Print the interval results for one stream.
 * This function needs to know about the overall test so it can determine the
 * context for printing headers, separators, etc.
 */
static void
	print_interval_results(struct iperf_test *test, struct iperf_stream *sp)
{
	char ubuf[UNIT_LEN];
	char nbuf[UNIT_LEN];
	//char cbuf[UNIT_LEN];
	double st = 0., et = 0.;
	struct iperf_interval_results *irp = NULL;
	double bandwidth, lost_percent;

	irp = TAILQ_LAST(&sp->result->interval_results, irlisthead); /* get last entry in linked list */
	if (irp == NULL) {
		iperf_err("print_interval_results error: interval_results is NULL");
		return;
	}
	if (1) {
	/* First stream? */
		if (sp == SLIST_FIRST(&test->streams)) {
			/* It it's the first interval, print the header;
			** else if there's more than one stream, print the separator;
			** else nothing.
			*/
			if (timeval_equals(&sp->result->start_time, &irp->interval_start_time)) {
			if (test->protocol->id == Ptcp || test->protocol->id == Psctp) {
				if (test->sender && test->sender_has_retransmits)
					iperf_printf(report_bw_retrans_cwnd_header);
				else
					iperf_printf(report_bw_header);
			} else {
				if (test->sender)
					iperf_printf(report_bw_udp_sender_header);
				else
					iperf_printf(report_bw_udp_header);
			}
			}
		}
	}

	unit_snprintf(ubuf, UNIT_LEN, (double) (irp->bytes_transferred), 'A');
	if (irp->interval_duration > 0.0) {
		bandwidth = (double) irp->bytes_transferred / (double) irp->interval_duration;
	}
	else {
		bandwidth = 0.0;
	}
	unit_snprintf(nbuf, UNIT_LEN, bandwidth, test->settings->unit_format);

	st = timeval_diff(&sp->result->start_time, &irp->interval_start_time);
	et = timeval_diff(&sp->result->start_time, &irp->interval_end_time);

	if (test->protocol->id == Ptcp || test->protocol->id == Psctp) {
		//if (test->sender && test->sender_has_retransmits) {
			/* Interval, TCP with retransmits. */
			//{
				//unit_snprintf(cbuf, UNIT_LEN, irp->snd_cwnd, 'A');
				//iperf_printf(report_bw_retrans_cwnd_format, sp->socket, st, et, ubuf, nbuf, irp->interval_retrans, cbuf, irp->omitted?report_omitted:"");
			//}
		//} else {
			/* Interval, TCP without retransmits. */
			iperf_printf(report_bw_format, sp->socket, st, et, ubuf, nbuf, irp->omitted?report_omitted:"");
		//}
	} else {
	/* Interval, UDP. */
		if (test->sender) {
			iperf_printf(report_bw_udp_sender_format, sp->socket, st, et, ubuf, nbuf, irp->interval_packet_count, irp->omitted?report_omitted:"");
		} else {
			if (irp->interval_packet_count > 0) {
				lost_percent = 100.0 * irp->interval_cnt_error / irp->interval_packet_count;
			}
			else {
				lost_percent = 0.0;
			}
			iperf_printf(report_bw_udp_format, sp->socket, st, et, ubuf, nbuf, irp->jitter * 1000.0L, irp->interval_cnt_error, irp->interval_packet_count, lost_percent, irp->omitted?report_omitted:"");
		}
	}


}

/**************************************************************************/
void
iperf_free_stream(struct iperf_stream *sp)
{
	struct iperf_interval_results *irp, *nirp;

	/* XXX: need to nts_free interval list too! */
	for (irp = TAILQ_FIRST(&sp->result->interval_results); irp != NULL; irp = nirp) {
		nirp = TAILQ_NEXT(irp, irlistentries);
		free(irp);
	}
	if (sp->buffer != NULL) {
		free(sp->buffer);
		sp->buffer = NULL;
	}
	free(sp->result);
	if (sp->send_timer != NULL)
		tmr_cancel(sp->send_timer);

	if (sp->socket != -1) {
		close(sp->socket);
		sp->socket = -1;
	}
	free(sp);
}

/**************************************************************************/
struct iperf_stream *
iperf_new_stream(struct iperf_test *test, int s)
{
	struct iperf_stream *sp;
	int ret = 0;

	sp = (struct iperf_stream *) malloc(sizeof(struct iperf_stream));
	if (!sp) {
		i_errno = IECREATESTREAM;
		return NULL;
	}

	memset(sp, 0, sizeof(struct iperf_stream));

	sp->test = test;
	sp->settings = test->settings;
	sp->result = (struct iperf_stream_result *) malloc(sizeof(struct iperf_stream_result));
	if (!sp->result) {
		free(sp);
		i_errno = IECREATESTREAM;
		return NULL;
	}

	memset(sp->result, 0, sizeof(struct iperf_stream_result));
	TAILQ_INIT(&sp->result->interval_results);

	sp->buffer = (char *) malloc(test->settings->blksize);
	if (sp->buffer == NULL) {
		i_errno = IECREATESTREAM;
		free(sp->result);
		free(sp);
		return NULL;
	}

	/* Set socket */
	sp->socket = s;

	sp->snd = test->protocol->p_send;
	sp->rcv = test->protocol->p_recv;

	/* Initialize stream */
	//fill_with_repeating_pattern(sp->buffer, test->settings->blksize);
	ret = readentropy(sp->buffer, test->settings->blksize);

	if ((ret < 0) || (iperf_init_stream(sp, test) < 0)) {
		free(sp->buffer);
		free(sp->result);
		free(sp);
		return NULL;
	}
	iperf_add_stream(test, sp);

	return sp;
}

/**************************************************************************/
int
iperf_init_stream(struct iperf_stream *sp, struct iperf_test *test)
{
	socklen_t len;
	int opt;

	len = sizeof(struct sockaddr);
	if (getsockname(sp->socket, (struct sockaddr *) &sp->local_addr, &len) < 0) {
		i_errno = IEINITSTREAM;
		return -1;
	}
	len = sizeof(struct sockaddr);
	if (getpeername(sp->socket, (struct sockaddr *) &sp->remote_addr, &len) < 0) {
		i_errno = IEINITSTREAM;
		return -1;
	}

	/* Set IP TOS */
	if ((opt = test->settings->tos)) {
		if (setsockopt(sp->socket, IPPROTO_IP, IP_TOS, &opt, sizeof(opt)) < 0) {
			i_errno = IESETTOS;
			return -1;
		}
	}

	return 0;
}

/**************************************************************************/
void
iperf_add_stream(struct iperf_test *test, struct iperf_stream *sp)
{
	int i;
	struct iperf_stream *n, *prev;

	if (SLIST_EMPTY(&test->streams)) {
		SLIST_INSERT_HEAD(&test->streams, sp, streams);
		sp->id = 1;
	} else {
		// for (n = test->streams, i = 2; n->next; n = n->next, ++i);
		i = 2;
		SLIST_FOREACH(n, &test->streams, streams) {
			prev = n;
			++i;
		}
		SLIST_INSERT_AFTER(prev, sp, streams);
		sp->id = i;
	}
}


int
iflush(struct iperf_test *test)
{
	struct iperf_stream *sp;

	SLIST_FOREACH(sp, &test->streams, streams) {
		if (sp->buffer != NULL) {
			free(sp->buffer);
			sp->buffer = NULL;
		}
	}

	return 0;
}
