/*
 * INET		An implementation of the TCP/IP protocol suite for the LINUX
 *		operating system.  INET is implemented using the  BSD Socket
 *		interface as the means of communication with the user level.
 *
 *		Definitions for the IP protocol.
 *
 * Version:	@(#)ip.h	1.0.2	04/28/93
 *
 * Authors:	Fred N. van Kempen, <waltje@uWalt.NL.Mugnet.ORG>
 *
 *		This program is free software; you can redistribute it and/or
 *		modify it under the terms of the GNU General Public License
 *		as published by the Free Software Foundation; either version
 *		2 of the License, or (at your option) any later version.
 */
#ifndef _LINUX_IP_H
#define _LINUX_IP_H
#include "net_defs.h"
#include "byteorder.h"

#define IPTOS_TOS_MASK		0x1E

#ifndef IPTOS_TOS
#define IPTOS_TOS(tos)		((tos)&IPTOS_TOS_MASK)
#endif

#define	IPTOS_LOWDELAY		0x10
#define	IPTOS_THROUGHPUT	0x08
#define	IPTOS_RELIABILITY	0x04

#ifndef IPTOS_MINCOST
#define	IPTOS_MINCOST		0x02
#endif

#ifndef IPTOS_PREC_MASK
#define IPTOS_PREC_MASK		0xE0
#endif

#ifndef IPTOS_PREC
#define IPTOS_PREC(tos)		((tos)&IPTOS_PREC_MASK)
#endif

#define IPTOS_PREC_NETCONTROL           0xe0
#define IPTOS_PREC_INTERNETCONTROL      0xc0
#define IPTOS_PREC_CRITIC_ECP           0xa0
#define IPTOS_PREC_FLASHOVERRIDE        0x80
#define IPTOS_PREC_FLASH                0x60
#define IPTOS_PREC_IMMEDIATE            0x40
#define IPTOS_PREC_PRIORITY             0x20
#define IPTOS_PREC_ROUTINE              0x00


/* IP options */
#define IPOPT_COPY		0x80
#define IPOPT_CLASS_MASK	0x60
#define IPOPT_NUMBER_MASK	0x1f

#define	IPOPT_COPIED(o)		((o)&IPOPT_COPY)
#define	IPOPT_CLASS(o)		((o)&IPOPT_CLASS_MASK)
#define	IPOPT_NUMBER(o)		((o)&IPOPT_NUMBER_MASK)

#define	IPOPT_CONTROL		0x00
#define	IPOPT_RESERVED1		0x20
#define	IPOPT_MEASUREMENT	0x40
#define	IPOPT_RESERVED2		0x60

#define IPOPT_END	(0 |IPOPT_CONTROL)
#define IPOPT_NOOP	(1 |IPOPT_CONTROL)
#define IPOPT_SEC	(2 |IPOPT_CONTROL|IPOPT_COPY)
#define IPOPT_LSRR	(3 |IPOPT_CONTROL|IPOPT_COPY)
#define IPOPT_TIMESTAMP	(4 |IPOPT_MEASUREMENT)
#define IPOPT_CIPSO	(6 |IPOPT_CONTROL|IPOPT_COPY)
#define IPOPT_RR	(7 |IPOPT_CONTROL)
#define IPOPT_SID	(8 |IPOPT_CONTROL|IPOPT_COPY)
#define IPOPT_SSRR	(9 |IPOPT_CONTROL|IPOPT_COPY)
#define IPOPT_RA	(20|IPOPT_CONTROL|IPOPT_COPY)

#define IPVERSION	4
#define MAXTTL		255
#define IPDEFTTL	64

#define IPOPT_OPTVAL 0
#define IPOPT_OLEN   1
#define IPOPT_OFFSET 2
#define IPOPT_MINOFF 4
#define MAX_IPOPTLEN 40
#define IPOPT_NOP IPOPT_NOOP
#define IPOPT_EOL IPOPT_END
#define IPOPT_TS  IPOPT_TIMESTAMP

#define	IPOPT_TS_TSONLY		0		/* timestamps only */
#define	IPOPT_TS_TSANDADDR	1		/* timestamps and addresses */
#define	IPOPT_TS_PRESPEC	3		/* specified modules only */

#define IPV4_BEET_PHMAXLEN 8

struct iphdr {
#if defined(__LITTLE_ENDIAN_BITFIELD)
	__u8	ihl:4,
		version:4;
#elif defined (__BIG_ENDIAN_BITFIELD)
	__u8	version:4,
  		ihl:4;
#else
#error	"Please fix <asm/byteorder.h>"
#endif
	__u8	tos;
	__be16	tot_len;
	__be16	id;
	__be16	frag_off;
	__u8	ttl;
	__u8	protocol;
	__sum16	check;
	__be32	saddr;
	__be32	daddr;
	/*The options start here. */
};

struct ip6hdr {
	__u32	_v_tc_fl;
	__be16	_plen;
	__u8	_nexth;
	__u8	_hoplim;
	__be32	saddr[4];
	__be32	daddr[4];
	/*ipv6 header. */
};

#define OS_HTONL(x) ((((x) & (u32)0x000000ffUL) << 24) | \
                     (((x) & (u32)0x0000ff00UL) <<  8) | \
                     (((x) & (u32)0x00ff0000UL) >>  8) | \
                     (((x) & (u32)0xff000000UL) >> 24))

#if defined(__LITTLE_ENDIAN_BITFIELD)
#define 	ip6h_version(v_tc_fl)	((OS_HTONL(v_tc_fl) >> 28) & 0x0f)
#elif defined (__BIG_ENDIAN_BITFIELD)
#define 	ip6h_version(v_tc_fl)	((v_tc_fl >> 28) & 0x0f)
#else
#error	"Please fix <asm/byteorder.h>"
#endif

#include "skbuff.h"

static inline struct iphdr *ip_hdr(const struct sk_buff *skb)
{
	return (struct iphdr *)skb_network_header(skb);
}

static inline struct iphdr *ipip_hdr(const struct sk_buff *skb)
{
	return (struct iphdr *)skb_transport_header(skb);
}

struct ip_auth_hdr {
	__u8  nexthdr;
	__u8  hdrlen;		/* This one is measured in 32 bit units! */
	__be16 reserved;
	__be32 spi;
	__be32 seq_no;		/* Sequence number */
	__u8  auth_data[0];	/* Variable len but >=4. Mind the 64 bit alignment! */
};

struct ip_esp_hdr {
	__be32 spi;
	__be32 seq_no;		/* Sequence number */
	__u8  enc_data[0];	/* Variable len but >=8. Mind the 64 bit alignment! */
};

struct ip_comp_hdr {
	__u8 nexthdr;
	__u8 flags;
	__be16 cpi;
};

struct ip_beet_phdr {
	__u8 nexthdr;
	__u8 hdrlen;
	__u8 padlen;
	__u8 reserved;
};

struct udphdr {
	__be16	source;
	__be16	dest;
	__be16	len;
	__sum16	check;
};
#if defined(KEY_FRAME_FILTER) || defined(__WIFI_TXRX_KEY_FRAME_DEBUG__)
#define MAC_HAED_LEN	24
#define QOS_MAC_OFFSET	2
#define WSM_PRPTECT_OFF 8

#define ICMP_ER   0    /* echo reply */
#define ICMP_DUR  3    /* destination unreachable */
#define ICMP_SQ   4    /* source quench */
#define ICMP_RD   5    /* redirect */
#define ICMP_ECHO 8    /* echo */

#define ICMP6_TYPE_RS 133    /* Router solicitation */
#define ICMP6_TYPE_RA 134    /* Router advertisement */
#define ICMP6_TYPE_NS 135    /* Neighbor solicitation */
#define ICMP6_TYPE_NA 136    /* Neighbor advertisement */

#define IPPROTO_ICMP  1
#define IPPROTO_ICMP6 58
#endif
#define IPPROTO_UDP   17

#define DHCP_SERVER_PORT  67
#define DHCP_CLIENT_PORT  68
#define DHCP6_SERVER_PORT 547
#define DHCP6_CLIENT_PORT 546

#define DNS_PORT          53

#define DHCP_MAGIC			0x63825363
#define DHCP_ACK      5
#define DHCP_OPTION_MESSAGE_TYPE 53 /* RFC 2132 9.6, important for DHCP */
#define DHCP_OPTION_ROUTERS 3 /* RFC 2132 9.6, important for DHCP */
#define DHCP_OPTION_END 255

#endif	/* _LINUX_IP_H */
