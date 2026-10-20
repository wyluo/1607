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

#ifndef DHCPD_CONF_H_
#define DHCPD_CONF_H_

#define DHCPD_MAX_LEASES	        15
#define DEFAULT_START			"192.168.0.2"
#define DEFAULT_END			    "192.168.0.253"
#define DEFAULT_LEASE_TIME		        3600
#define DEFAULT_AUTO_TIME		        3
#define DEFAULT_CONFLICT_TIME	        3600
#define DEFAULT_DECLINE_TIME	        3600
#define DEFAULT_MIN_LEASE_TIME	        60
#define DEFAULT_SNAME			"BES"
#define DEFAULT_BOOT_FILE		""
#define DEFAULT_SERVER_IP       "192.168.0.1"
#define DEFAULT_BOOT_IP			"192.168.0.5"
#define DEFAULT_MASK			"255.255.255.0"
#define DEFAULT_GATEWAY			"192.168.0.1"
#define DEFAULT_DNS			    "168.95.1.1"
#define DEFAULT_DOMAIN			"www.bestechnic.com"
#define DEFAULT_NTPSERVER1    "111.203.6.13" /* IP of: cn.ntp.org.cn */
#define DEFAULT_NTPSERVER2    "203.107.6.88" /* IP of: ntp.aliyun.com */
#define DHCPD_DEBUG

#define _string(s) #s
#define	STR(s)	_string(s)

#endif /* DHCPD_CONF_H_ */
