/*
 * Copyright (c) 2004-2005 Sergey Lyubka <valenok@gmail.com>
 * All rights reserved
 *
 * "THE BEER-WARE LICENSE" (Revision 42):
 * Sergey Lyubka wrote this file.  As long as you retain this notice you
 * can do whatever you want with this stuff. If we meet some day, and you think
 * this stuff is worth it, you can buy me a beer in return.
 */

#ifndef DEFS_HEADER_DEFINED
#define	DEFS_HEADER_DEFINED

#include "std_includes.h"
#include "llist.h"
#include "io.h"
#include "md5.h"
#include "shttpd.h"
#include "net.h"
#include "common.h"
#include "opt.h"

#define	NELEMS(ar)	(sizeof(ar) / sizeof(ar[0]))

#ifdef _DEBUG
#define	DBG(x)	do {  } while (0)
#else
#define	DBG(x)
#endif /* DEBUG */

/*
 * Darwin prior to 7.0 and Win32 do not have socklen_t
 */
#ifdef NO_SOCKLEN_T
typedef int socklen_t;
#endif /* NO_SOCKLEN_T */

/*
 * For parsing. This guy represents a substring.
 */

#if !defined(FALSE)
enum {FALSE, TRUE};
#endif /* !FALSE */


/*
 * This guy holds parsed HTTP headers
 */

/*
 * This is used only in embedded configuration. This structure holds a
 * registered URI, associated callback function with callback data.
 * For non-embedded compilation shttpd_callback_t is not defined, so
 * we use union variant to keep the compiler silent.
 */
struct registered_uri {
	struct llhead link;
	const char *uri;
	union variant callback;
	void *callback_data;
};
typedef struct registered_uri registered_uri_t;

/*
 * User may want to handle certain errors. This structure holds the
 * handlers for corresponding error codes.
 */
struct error_handler {
	struct llhead	link;
	int		code;
	union variant	callback;
	void		*callback_data;
};

/* Must go after union variant definition */
// #include "ssl.h"

/*
 * The communication channel
 */


struct stream;

/*
 * IO class descriptor (file, directory, socket, SSL, CGI, etc)
 * These classes are defined in io_*.c files.
 */
struct io_class {
	const char *name;
	int (*io_read)(struct stream *, void *buf, size_t len);
	int (*io_write)(struct stream *, const void *buf, size_t len);
	void (*io_close)(struct stream *);
};

/*
 * SHTTPD context
 */
struct shttpd_ctx {
	struct llhead	list_registered_uris;/* User urls			*/
	struct llhead	list_error_handlers;	/* Embedded error handlers	*/
	struct llhead	list_acl;		/* Access control list		*/
	struct llhead	list_ssi_funcs;	/* SSI callback functions	*/
	struct llhead	list_listeners;	/* Listening sockets		*/
	struct llhead	list_workers;	/* Worker list_workers		*/

	FILE *access_log;	/* Access log stream		*/
	FILE *error_log;	/* Error log stream		*/

	char *options[NUM_OPTIONS];	/* Configurable options		*/
};
typedef struct shttpd_ctx shttpd_ctx_t;

struct listener {
	struct llhead link;
	void *ctx;	/* Context that socket belongs	*/
	int	sock;	/* Listening socket		*/
	int	is_ssl;	/* Should be SSL-ed		*/
};

/* Types of messages that could be sent over the control socket */
enum {CTL_PASS_SOCKET, CTL_WAKEUP};

struct list_acl {
	struct llhead	link;
	uint32_t	ip;		/* IP, in network byte order	*/
	uint32_t	mask;		/* Also in network byte order	*/
	int		flag;		/* Either '+' or '-'		*/
};


extern time_t	_shttpd_current_time;	/* Current UTC time		*/
extern int	_shttpd_tz_offset;	/* Offset from GMT time zone	*/
extern const struct vec _shttpd_known_http_methods[];


#define	IS_TRUE(ctx, opt)	opt_is_true((ctx)->options[opt])

extern const struct io_class	_shttpd_io_file;
extern const struct io_class	_shttpd_io_vfile;
extern const struct io_class	_shttpd_io_socket;
extern const struct io_class	_shttpd_io_ssl;
extern const struct io_class	_shttpd_io_cgi;
extern const struct io_class	_shttpd_io_dir;
extern const struct io_class	_shttpd_io_embedded;
extern const struct io_class	_shttpd_io_ssi;


#define CGI_REPLY	"HTTP/1.1     OK\r\n"
#define	CGI_REPLY_LEN	(sizeof(CGI_REPLY) - 1)

#endif /* DEFS_HEADER_DEFINED */
