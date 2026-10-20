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
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <netdb.h>
#include "iperf.h"
#include "iperf_api.h"
#include "iperf_tcp.h"
#include "net.h"



/* iperf_tcp_recv
 *
 * receives the data for TCP
 */
int
iperf_tcp_recv(struct iperf_stream *sp)
{
	int r;

	r = Nread(sp->socket, sp->buffer, sp->settings->blksize, Ptcp);
	if (r == NET_SOFTERROR)//tcp transmit done
		iperf_set_send_state(sp->test, EXCHANGE_RESULTS);
	if (r < 0)
		return r;


	/* Only count bytes received while we're in the correct state. */
	if (sp->test->state == TEST_RUNNING) {
		sp->result->bytes_received += r;
		sp->result->bytes_received_this_interval += r;
	}
	else {
		if (sp->test->debug)
			printf("Late receive, state = %d\n", sp->test->state);
	}

	return r;
}


/* iperf_tcp_send
 *
 * sends the data for TCP
 */
int
iperf_tcp_send(struct iperf_stream *sp)
{
	int r;

	r = Nwrite(sp->socket, sp->buffer, sp->settings->blksize, Ptcp);

	if (r < 0)
		return r;

	sp->result->bytes_sent += r;
	sp->result->bytes_sent_this_interval += r;

	if (sp->test->debug)
		printf("sent %d bytes of %d, total %lx-%lx \n",
		r, sp->settings->blksize,
		(long unsigned int)(sp->result->bytes_sent>>32), (long unsigned int)(sp->result->bytes_sent&0xffffffff));

	return r;
}


/* iperf_tcp_accept
 *
 * accept a new TCP stream connection
 */
int
iperf_tcp_accept(struct iperf_test * test)
{
	int 	s;
//	signed char rbuf = ACCESS_DENIED;
	socklen_t len;
	struct sockaddr addr;

	len = sizeof(addr);
	if ((s = accept(test->listener, (struct sockaddr *) &addr, &len)) < 0) {
		i_errno = IESTREAMCONNECT;
		return -1;
	}

	//if (Nread(s, cookie, COOKIE_SIZE, Ptcp) < 0) {
		//i_errno = IERECVCOOKIE;
		//return -1;
	//}

	//if (strcmp(test->cookie, cookie) != 0) {
		//if (Nwrite(s, (char*) &rbuf, sizeof(rbuf), Ptcp) < 0) {
			//i_errno = IESENDMESSAGE;
			//return -1;
		//}
		//close(s);
	//}

	return s;
}


/* iperf_tcp_listen
 *
 * start up a listener for TCP stream connections
 */
int
iperf_tcp_listen(struct iperf_test *test)
{
	int s, opt;
//	socklen_t optlen;
	int saved_errno;
//	int rcvbuf_actual, sndbuf_actual;
	struct addrinfo hints, *res;
	char portstr[6];

	//s = test->listener;

	/*
	 * If certain parameters are specified (such as socket buffer
	 * size), then throw away the listening socket (the one for which
	 * we just accepted the control connection) and recreate it with
	 * those parameters.  That way, when new data connections are
	 * set, they'll have all the correct parameters in place.
	 *
	 * It's not clear whether this is a requirement or a convenience.
	 */

	snprintf(portstr, 6, "%d", test->server_port);
	memset(&hints, 0, sizeof(hints));

	/*
	 * If binding to the wildcard address with no explicit address
	 * family specified, then force us to get an AF_INET6 socket.
	 * More details in the comments in netanounce().
	 */
	if (test->settings->domain == AF_UNSPEC && !test->bind_address) {
		i_assert(0);
		iperf_printf("doesn't support IPV6");
	}
	else {
		hints.ai_family = test->settings->domain;
	}


	hints.ai_socktype = SOCK_STREAM;
	//hints.ai_flags = AI_PASSIVE;
	if (getaddrinfo(test->bind_address, portstr, &hints, &res) != 0) {
		i_errno = IESTREAMLISTEN;
		return -1;
	}

	if (!test->bind_address) {
		((struct sockaddr_in *)res->ai_addr)->sin_addr.s_addr = INADDR_ANY;
	}
	if ((s = socket(res->ai_family, SOCK_STREAM, 0)) < 0) {
		freeaddrinfo(res);
		i_errno = IESTREAMLISTEN;
		return -1;
	}

	if (test->settings->socket_bufsize) {
		if ((opt = test->settings->socket_bufsize)) {
			if (setsockopt(s, SOL_SOCKET, SO_RCVBUF, &opt, sizeof(opt)) < 0) {
				saved_errno = errno;
				close(s);
				freeaddrinfo(res);
				errno = saved_errno;
				i_errno = IESETBUF;
				return -1;
			}
			if (setsockopt(s, SOL_SOCKET, SO_SNDBUF, &opt, sizeof(opt)) < 0) {
				saved_errno = errno;
				close(s);
				freeaddrinfo(res);
				errno = saved_errno;
				i_errno = IESETBUF;
				return -1;
			}
		}
	}
	{
		unsigned int rate = test->settings->rate / 8;
		if (rate > 0) {
			if (test->debug) {
				printf("Setting application pacing to %u\n", rate);
			}
		}
	}
#if 0
		opt = 1;
	if (setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
		saved_errno = errno;
		close(s);
		freeaddrinfo(res);
		errno = saved_errno;
		i_errno = IEREUSEADDR;
		return -1;
	}
#endif
	if(test->debug)
		printf("family:%d, port:%d, addr:%x\n", ((struct sockaddr_in *)res->ai_addr)->sin_family,
			ntohs(((struct sockaddr_in *)res->ai_addr)->sin_port),((struct sockaddr_in *)res->ai_addr)->sin_addr.s_addr);
	if (bind(s, (struct sockaddr *) res->ai_addr, res->ai_addrlen) < 0) {
		saved_errno = errno;
		close(s);
		freeaddrinfo(res);
		errno = saved_errno;
		i_errno = IESTREAMLISTEN;
		return -1;
	}
	freeaddrinfo(res);

	if (listen(s, 5) < 0) {
		i_errno = IESTREAMLISTEN;
		return -1;
	}

	test->listener = s;
	/* Read back and verify the sender socket buffer size */
#if 0
	//optlen = sizeof(sndbuf_actual);
	//if (getsockopt(s, SOL_SOCKET, SO_SNDBUF, &sndbuf_actual, &optlen) < 0) {
		//saved_errno = errno;
		//close(s);
		//errno = saved_errno;
		//i_errno = IESETBUF;
		//return -1;
	//}
	if (test->debug) {
		printf("SNDBUF is %u, expecting %u\n", sndbuf_actual, test->settings->socket_bufsize);
	}
	if (test->settings->socket_bufsize && test->settings->socket_bufsize > sndbuf_actual) {
		i_errno = IESETBUF2;
		return -1;
	}

	/* Read back and verify the receiver socket buffer size */
	//optlen = sizeof(rcvbuf_actual);
	//if (getsockopt(s, SOL_SOCKET, SO_RCVBUF, &rcvbuf_actual, &optlen) < 0) {
		//saved_errno = errno;
		//close(s);
		//errno = saved_errno;
		//i_errno = IESETBUF;
		//return -1;
	//}
	if (test->debug) {
		printf("RCVBUF is %u, expecting %u\n", rcvbuf_actual, test->settings->socket_bufsize);
	}
	if (test->settings->socket_bufsize && test->settings->socket_bufsize > rcvbuf_actual) {
		i_errno = IESETBUF2;
		return -1;
	}
#endif

	return s;
}


/* iperf_tcp_connect
 *
 * connect to a TCP stream listener
 * This function is roughly similar to netdial(), and may indeed have
 * been derived from it at some point, but it sets many TCP-specific
 * options between socket creation and connection.
 */
int
iperf_tcp_connect(struct iperf_test *test)
{
    struct addrinfo hints, *server_res;
	char portstr[6];
	int s, opt;
//	socklen_t optlen;
	int saved_errno;
//	int rcvbuf_actual = 0, sndbuf_actual = 0;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = test->settings->domain;
    hints.ai_socktype = SOCK_STREAM;
    snprintf(portstr, sizeof(portstr), "%d", test->server_port);
    if (getaddrinfo(test->server_hostname, portstr, &hints, &server_res) != 0) {
        i_errno = IESTREAMCONNECT;
        return -1;
    }

	if ((s = socket(server_res->ai_family, SOCK_STREAM, 0)) < 0) {
		if (test->bind_address)
		freeaddrinfo(server_res);
		i_errno = IESTREAMCONNECT;
		return -1;
	}

	if ((opt = test->settings->socket_bufsize)) {
		if (setsockopt(s, SOL_SOCKET, SO_RCVBUF, &opt, sizeof(opt)) < 0) {
			saved_errno = errno;
			close(s);
			freeaddrinfo(server_res);
			errno = saved_errno;
			i_errno = IESETBUF;
			return -1;
		}
		if (setsockopt(s, SOL_SOCKET, SO_SNDBUF, &opt, sizeof(opt)) < 0) {
			saved_errno = errno;
			close(s);
			freeaddrinfo(server_res);
			errno = saved_errno;
			i_errno = IESETBUF;
			return -1;
		}
	}
#if 0
	/* Read back and verify the sender socket buffer size */
	//optlen = sizeof(sndbuf_actual);
	//if (getsockopt(s, SOL_SOCKET, SO_SNDBUF, &sndbuf_actual, &optlen) < 0) {
		//saved_errno = errno;
		//close(s);
		//freeaddrinfo(server_res);
		//errno = saved_errno;
		//i_errno = IESETBUF;
		//return -1;
	//}
	if (test->debug) {
		printf("SNDBUF is %u, expecting %u\n", sndbuf_actual, test->settings->socket_bufsize);
	}
	if (test->settings->socket_bufsize && test->settings->socket_bufsize > sndbuf_actual) {
		i_errno = IESETBUF2;
		return -1;
	}

	/* Read back and verify the receiver socket buffer size */
	//optlen = sizeof(rcvbuf_actual);
	//if (getsockopt(s, SOL_SOCKET, SO_RCVBUF, &rcvbuf_actual, &optlen) < 0) {
		//saved_errno = errno;
		//close(s);
		//freeaddrinfo(server_res);
		//errno = saved_errno;
		//i_errno = IESETBUF;
		//return -1;
	//}
	if (test->debug) {
		printf("RCVBUF is %u, expecting %u\n", rcvbuf_actual, test->settings->socket_bufsize);
	}
	if (test->settings->socket_bufsize && test->settings->socket_bufsize > rcvbuf_actual) {
		i_errno = IESETBUF2;
		return -1;
	}
#endif
	if (connect(s, (struct sockaddr *) server_res->ai_addr, server_res->ai_addrlen) < 0) {
		saved_errno = errno;
		close(s);
		freeaddrinfo(server_res);
		errno = saved_errno;
		i_errno = IESTREAMCONNECT;
		return -1;
	}

	freeaddrinfo(server_res);
	return s;
}
