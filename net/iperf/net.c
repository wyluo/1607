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

#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <netdb.h>
#include <string.h>

#include "iperf_util.h"
#include "net.h"
#include "timer.h"

#include "iperf.h"
#include "iperf_api.h"

/*
 * timeout_connect adapted from netcat, via OpenBSD and FreeBSD
 * Copyright (c) 2001 Eric Jackson <ericj@monkey.org>
 */
int
timeout_connect(int s, const struct sockaddr *name, socklen_t namelen,
	int timeout)
{
	int ret= 0;

	if ((ret = connect(s, name, namelen))) {
		ret = -1;
	}

	return (ret);
}


/* make connection to server */
int
netdial(int domain, int proto, char *local, int local_port, char *server, int port, int timeout)
{
	struct addrinfo hints, *local_res, *server_res;
	int s, saved_errno;

	if (local) {
		memset(&hints, 0, sizeof(hints));
		hints.ai_family = domain;
		hints.ai_socktype = proto;
		if (getaddrinfo(local, NULL, &hints, &local_res) != 0)
			return -1;
	}

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = domain;
	hints.ai_socktype = proto;
	if (getaddrinfo(server, NULL, &hints, &server_res) != 0)
		return -1;

	s = socket(server_res->ai_family, proto, 0);
	if (s < 0) {
		if (local)
			freeaddrinfo(local_res);
		freeaddrinfo(server_res);
		return -1;
	}

	/* Bind the local address if given a name (with or without --cport) */
	if (local) {
		if (local_port) {
			struct sockaddr_in *lcladdr;
			lcladdr = (struct sockaddr_in *)local_res->ai_addr;
			lcladdr->sin_port = htons(local_port);
		}

		if (bind(s, (struct sockaddr *) local_res->ai_addr, local_res->ai_addrlen) < 0) {
			saved_errno = errno;
			close(s);
			freeaddrinfo(local_res);
			freeaddrinfo(server_res);
			errno = saved_errno;
				return -1;
		}
		freeaddrinfo(local_res);
	}
	/* No local name, but --cport given */
	else if (local_port) {
		size_t addrlen;
		struct sockaddr lcl;

		/* IPv4 */
		if (server_res->ai_family == AF_INET) {
			struct sockaddr_in *lcladdr = (struct sockaddr_in *) &lcl;
			lcladdr->sin_family = AF_INET;
			lcladdr->sin_port = htons(local_port);
			lcladdr->sin_addr.s_addr = INADDR_ANY;
			addrlen = sizeof(struct sockaddr_in);
		}
		/* Unknown protocol */
		else {
			close(s);
			freeaddrinfo(server_res);
			errno = EAFNOSUPPORT;
				return -1;
		}

		if (bind(s, (struct sockaddr *) &lcl, addrlen) < 0) {
			saved_errno = errno;
			close(s);
			freeaddrinfo(server_res);
			errno = saved_errno;
			return -1;
		}
	}

	((struct sockaddr_in *) server_res->ai_addr)->sin_port = htons(port);
	if (timeout_connect(s, (struct sockaddr *) server_res->ai_addr, server_res->ai_addrlen, timeout) < 0) {
		saved_errno = errno;
		close(s);
		freeaddrinfo(server_res);
		errno = saved_errno;
		return -1;
	}

	freeaddrinfo(server_res);
	return s;
}

int
netannounce(int domain, int proto, char *local, int port)
{
	struct addrinfo hints, *res;
	char portstr[6];
	int s, saved_errno;
	struct ip_mreq imr;

	snprintf(portstr, 6, "%d", port);
	memset(&hints, 0, sizeof(hints));
	/*
	 * If binding to the wildcard address with no explicit address
	 * family specified, then force us to get an AF_INET6 socket.  On
	 * CentOS 6 and MacOS, getaddrinfo(3) with AF_UNSPEC in ai_family,
	 * and ai_flags containing AI_PASSIVE returns a result structure
	 * with ai_family set to AF_INET, with the result that we create
	 * and bind an IPv4 address wildcard address and by default, we
	 * can't accept IPv6 connections.
	 *
	 * On FreeBSD, under the above circumstances, ai_family in the
	 * result structure is set to AF_INET6.
	 */
	hints.ai_family = domain;
	hints.ai_socktype = proto;
	//hints.ai_flags = AI_PASSIVE;
	if (getaddrinfo(local, portstr, &hints, &res) != 0)
		return -1;

	if (!local) {
		((struct sockaddr_in *)res->ai_addr)->sin_addr.s_addr = INADDR_ANY;
	}

	s = socket(res->ai_family, proto, 0);
	if (s < 0) {
		freeaddrinfo(res);
		return -1;
	}
#if 0
	opt = 1;
	if (setsockopt(s, SOL_SOCKET, SO_REUSEADDR,
		   (char *) &opt, sizeof(opt)) < 0) {
		saved_errno = errno;
		close(s);
		freeaddrinfo(res);
		errno = saved_errno;
		return -1;
	}
#endif
	if (bind(s, (struct sockaddr *) res->ai_addr, res->ai_addrlen) < 0) {
		saved_errno = errno;
		close(s);
		freeaddrinfo(res);
		errno = saved_errno;
		return -1;
	}
	if (local) {
        in_addr_t addr = ((struct sockaddr_in *)res->ai_addr)->sin_addr.s_addr;
		#define HTONL(x) ((((x) & (u32_t)0x000000ffUL) << 24) | \
                     (((x) & (u32_t)0x0000ff00UL) <<  8) | \
                     (((x) & (u32_t)0x00ff0000UL) >>  8) | \
                     (((x) & (u32_t)0xff000000UL) >> 24))
		#define ismulticast(addr) ((addr & HTONL(0xf0000000UL)) == HTONL(0xe0000000UL))
		if (ismulticast(addr)) {
			imr.imr_interface.s_addr = htons(INADDR_ANY);
			imr.imr_multiaddr.s_addr = addr;
			if (setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, &imr, sizeof(imr)) < 0) {
				saved_errno = errno;
				close(s);
				freeaddrinfo(res);
				errno = saved_errno;
				return -1;
			}
		}
	}
	freeaddrinfo(res);

	//if (proto == SOCK_STREAM) {
		//if (listen(s, INT_MAX) < 0) {
			//saved_errno = errno;
			//close(s);
			//errno = saved_errno;
			//return -1;
		//}
	//}

	return s;
}


/*******************************************************************/
/* reads 'count' bytes from a socket  */
/********************************************************************/

int
Nread(int fd, char *buf, size_t count, int prot)
{
	register ssize_t r;
	register size_t nleft = count;

	while (nleft > 0) {
		r = read(fd, buf, nleft);
		if (r < 0) {
			if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
				break;
			else {
				return NET_HARDERROR;
			}
		} else if (errno == ENOTCONN) {
			return NET_SOFTERROR;
		} else if (r == 0)
			break;

		nleft -= r;
		buf += r;
	}
	return count - nleft;
}


/*
 *						N W R I T E
 */

int
Nwrite(int fd, const char *buf, size_t count, int prot)
{
	register ssize_t r;
	register size_t nleft = count;

	while (nleft > 0) {
		r = write(fd, buf, nleft);
		if (r < 0) {
			switch (errno) {
			case EINTR:
			case EAGAIN:
#if (EAGAIN != EWOULDBLOCK)
			case EWOULDBLOCK:
#endif
				return count - nleft;

			case ENOBUFS:
				return NET_SOFTERROR;

			default:
				return NET_HARDERROR;
			}
		} else if (r == 0)
			return NET_SOFTERROR;
		nleft -= r;
		buf += r;
	}
	return count;
}


int
setnonblocking(int fd, int nonblocking)
{
	int flags, newflags;

	flags = fcntl(fd, F_GETFL, 0);
	if (flags < 0) {
		perror("fcntl(F_GETFL)");
		return -1;
	}
	if (nonblocking)
		newflags = flags | (int) O_NONBLOCK;
	else
		newflags = flags & ~((int) O_NONBLOCK);
	if (newflags != flags)
		if (fcntl(fd, F_SETFL, newflags) < 0) {
			perror("fcntl(F_SETFL)");
			return -1;
		}
	return 0;
}

/****************************************************************************/

int
getsockdomain(int sock)
{
	struct sockaddr sa;
	socklen_t len = sizeof(sa);

	if (getsockname(sock, (struct sockaddr *)&sa, &len) < 0) {
		return -1;
	}
	return ((struct sockaddr *) &sa)->sa_family;
}
